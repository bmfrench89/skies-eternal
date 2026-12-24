/*
 * track: the track table, the sound banks MusyX plays from.
 *
 * A track is a sound bank file loaded into one of the eleven entries of
 * sound_tracks; sound_track_index_from_name picks the entry from the file's name. sound_track_load_stream starts loading one (the loading track
 * is sound_track_loading), sound_bank_complete_load finishes the load and gives the bank to MusyX,
 * and sound_track_release releases one. audio_stream_pump_queue pumps the disc stream queue.
 */

#include "guest.h"
#include "musyx_data.h"
#include "sound_records.h"
#include "sound_track_loading.h"

typedef signed int s32;

typedef unsigned char u8;
typedef unsigned int u32;
typedef signed char s8;
typedef unsigned short u16;

typedef struct SoundTrackLoadStreamFile {
    u8 pad_00[0x34];
    u32 length_34;
    u8 pad_38[4];
} SoundTrackLoadStreamFile;

typedef struct SoundBankCompleteLoadHeader {
    u16 first_00;
    u16 second_02;
    u16 third_04;
} SoundBankCompleteLoadHeader;

_Static_assert(sizeof(SoundTrackLoadStreamFile) == 0x3C, "file record is 0x3C bytes");

extern AudioStreamRequest audio_stream_requests[2];
extern AudioStreamPool audio_stream_pool;
extern SoundEffectSlot sound_effect_slots[6];
extern SoundTrackLoadStreamFile sound_track_samples_file;
extern SoundTrackLoadStreamFile sound_track_table_file;
extern SoundTrack sound_tracks[];
extern MusicRequest music_request_current;
extern volatile s32 heap_current_index;
extern int sound_heap;
extern u32 audio_stream_channel_handles;
extern s32 music_set_aside_track;
extern u32 music_set_aside_handle;
extern int music_track;
extern u32 music_sequence_handle;
extern s32 sound_effect_bank_swap;
extern SoundTrackLoading *sound_track_loading;
extern s32 sound_track_loaded_count;

extern u32 OSDisableInterrupts(void);
extern void OSRestoreInterrupts(u32 enabled);
extern void heap_free(int heap_index, void *allocation);
extern void *heap_allocate_zeroed(int heap_index, u32 size);
extern int disc_error_show_until_recovered(void);
extern int disc_error_message_for_status(void);
extern void arena_free_list0_clone(void *buffer);
extern void *arena_allocate_tracked(u32 size);
extern s32 fn_8023A818(char *path, void *file_info);
extern void fn_8023A8E0(void *file_info);
extern s32 fn_8023AB88(void *file_info, void *address, u32 length, u32 offset, void (*callback)(void), s32 priority);
extern void fn_8023D088(void *file_info);
extern int fn_8025CB24(char *destination, const char *format, ...);
extern char *fn_8025F120(char *dst, const char *src);
extern void fn_8026DBD4(u32 handle);
extern void fn_8026FED4(u32 handle, u8 first, u8 second, s32 arg3, s32 arg4, s32 arg5);
extern void fn_802717C4(u32 handle);
extern void fn_8027B758(u8 *entry, u16 id, void *buffer, u8 *third, u8 *first);
extern void fn_8027BA84(void);

void sound_track_load_and_wait(void* name, void* buffer, int size);
int music_field_song_handle(void);
void audio_stream_pump_queue(void);
void sound_track_release_until(int index);
void sound_bank_load_and_wait(char *path);
void sound_track_load_stream(const char *name, void *buffer);
s32 sound_track_release(s32 mode);
int sound_track_index_from_name(s8 *path);
void sound_track_load_callback_bit1(s32 enabled, void *value);
void sound_track_load_callback_bit0(s32 enabled, void *value);
s32 sound_bank_complete_load(void);

/* --- 0x80218D84: load a track by name and wait for it --- */

/* Load the named stream track synchronously: submit it through sound_track_load_stream, then
 * pump disc_error_show_until_recovered until no loader is pending. size is not read by the callee. */
void sound_track_load_and_wait(void* name, void* buffer, int size) {
    ((void (*)(void *, void *, int))sound_track_load_stream)(name, buffer, size);

    while (sound_bank_complete_load() != 0) {
        if (disc_error_message_for_status() != -1) {
            disc_error_show_until_recovered();
        }
    }
}

/* --- 0x80218DC4: the background music's handle while a field song plays --- */

/* Return the protected stream handle music_sequence_handle while sound table entry 2 is the
 * current one (music_track), otherwise -1. */
int music_field_song_handle(void) {
    int result = -1;

    if (music_track == 2) {
        result = (*(int *)&music_sequence_handle);
    }

    return result;
}

/* --- 0x80218DDC: pump the audio stream queue --- */

/*
 * Departure from the decomp: the
 * stream pool keeps its retail layout, so the right_stream/left_stream/channel slots
 * hold guest addresses (guest.h) and musyx_handle is the u32 MusyX stream id it always
 * was, instead of pointers that would move every later field on a 64-bit host. The
 * sound manager's state is one retail block that other units read at retail offsets
 * (config/data_layouts.json, audio_stream_pool).
 * Port rule: preserve retail ABI and data assumptions.
 *
 * With no requests counted, stops the current sequence (music_sequence_handle). While
 * sound_track_loaded_count is above 3, releases loaded tracks through sound_track_release(0) until it
 * returns 0. Then stops both channels' streams and their partners under the pool's
 * nested interrupt lock, resetting each channel key and its record's active flag.
 */

static inline void lock_pool(AudioStreamPool *pool)
{
    if (pool->lock_depth++ == 0) {
        audio_stream_pool.saved_interrupts = OSDisableInterrupts();
    }
}

static inline void unlock_pool(AudioStreamPool *pool)
{
    if (pool->lock_depth != 0) {
        if (--pool->lock_depth == 0) {
            OSRestoreInterrupts(audio_stream_pool.saved_interrupts);
        }
    }
}

static inline u32 find_stream(u32 id)
{
    u32 i;

    for (i = 0; i < 4; i++) {
        if (audio_stream_pool.streams[i].state != 0 && id == audio_stream_pool.streams[i].id) {
            return i;
        }
    }
    return 0xFFFFFFFF;
}

static inline void stop_stream(AudioStream *stream)
{
    if (stream->state != 0 && stream->stopped == 0) {
        fn_8026FED4(stream->musyx_handle, 0, stream->pan, 0, 0, 0);
        stream->stopped = 1;
        fn_802717C4(stream->musyx_handle);
        if (stream->read_pending == 0) {
            fn_8023A8E0(stream->file_info);
            stream->state = 0;
        } else {
            stream->release_pending = 1;
        }
    }
}

static inline void stop_slot(u32 *slot)
{
    u32 found;
    u32 id;

    id = *slot;

    lock_pool(&audio_stream_pool);
    found = find_stream(id);
    if (found != 0xFFFFFFFF) {
        stop_stream(&audio_stream_pool.streams[found]);
        if (audio_stream_pool.streams[found].right_stream != 0) {
            stop_stream((AudioStream *)HOST(audio_stream_pool.streams[found].right_stream));
        }
        if (audio_stream_pool.streams[found].left_stream != 0) {
            stop_stream((AudioStream *)HOST(audio_stream_pool.streams[found].left_stream));
        }
    }
    unlock_pool(&audio_stream_pool);
    *slot = 0xFFFFFFFF;
}

void audio_stream_pump_queue(void)
{
    if (music_request_current.count == 0 && music_sequence_handle != 0xFFFFFFFF) {
        fn_8026DBD4(music_sequence_handle);
        music_sequence_handle = 0xFFFFFFFF;
    }
    do {
        if (sound_track_loaded_count <= 3) {
            break;
        }
    } while (sound_track_release(0) > 0);
    stop_slot(&audio_stream_channel_handles);
    audio_stream_requests[0].channels[0].file_name = 0;
    stop_slot(&audio_stream_channel_handles + 1);
    audio_stream_requests[1].channels[0].file_name = 0;
}

/* --- 0x80219324: release tracks until the given one is released --- */

void sound_track_release_until(int index)
{
    if (sound_tracks[index].state >= 0) {
        while (sound_track_release(1) != index) {
        }
    }
}

/* --- 0x80219378: load a sound bank and wait for it --- */

void sound_bank_load_and_wait(char *path) {
    ((void (*)(char *, int))sound_track_load_stream)(path, 0);

    while (sound_bank_complete_load() != 0) {
        if (disc_error_message_for_status() != -1) {
            disc_error_show_until_recovered();
        }
    }
}

/* --- 0x802193BC: load a stream track by name --- */

/*
 * Departure from the decomp: the track
 * table keeps its retail layout, so its table and samples slots hold guest
 * addresses (guest.h) instead of pointers, which would move every later field on a
 * 64-bit host. The sound manager's state is one retail block that other units read
 * at retail offsets (config/data_layouts.json, sound_tracks). The two file records
 * stay retail-sized DVDFileInfos (src/sdk/dvd.c mirrors their length at +0x34).
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Copies the name up to its first '.', resolves its kind and bank mode, waits for
 * pending stream work and stops the protected handle when no request is counted.
 * A track already loaded under the same name is reused (freeing the caller's
 * buffer); otherwise the track is released and reserved for the name, its
 * "<name>.info" table is read into heap memory and its samples come from the
 * caller's buffer or "<name>.samp". When either part is missing, whatever loaded
 * is cancelled and freed.
 */

__declspec(section ".sdata2") extern const char sound_track_load_stream_format[];
__declspec(section ".sdata2") extern const char sound_track_suffix_a[];
__declspec(section ".sdata2") extern const char sound_track_suffix_b[];

static inline s32 compare_names(const char *name, const char *other)
{
    s32 lower;
    s32 a;
    s32 b;

    while (*name != 0) {
        lower = 0;
        if (*other >= 'a' && *other <= 'z') {
            lower = 1;
        }
        a = *other;
        if (lower) {
            a -= 0x20;
        }
        lower = 0;
        if (*name >= 'a' && *name <= 'z') {
            lower = 1;
        }
        b = *name;
        if (lower) {
            b -= 0x20;
        }
        if (b != a) {
            return -1;
        }
        name++;
        other++;
    }
    return 0;
}

void sound_track_load_stream(const char *name, void *buffer)
{
    SoundTrack *track;
    SoundTrack *current;
    void *table;
    SoundTrackLoadStreamFile *info;
    SoundTrackLoadStreamFile *file;
    void *samples;
    u32 size;
    u32 size2;
    s32 kind;
    char *out;
    s32 i;
    s32 result;
    char local[0x40];
    char path_a[0x40];
    char path_b[0x40];

    for (i = 0, out = local; i < 63; i++) {
        if (name[i] == '.' || name[i] == 0) {
            break;
        }
        *out++ = name[i];
    }
    *out = 0;
    kind = sound_track_index_from_name(local);
    if (kind == 3 || (kind == 7 && sound_effect_bank_swap == 2)) {
        sound_effect_bank_swap = 0;
    } else if (kind == 9) {
        sound_effect_bank_swap = 1;
    } else if (kind == 10) {
        sound_effect_bank_swap = 2;
    } else if (kind == 11) {
        kind = 9;
        sound_effect_bank_swap = 2;
    }
    while (sound_bank_complete_load() != 0) {
        if (disc_error_message_for_status() != -1) {
            disc_error_show_until_recovered();
        }
    }
    if (music_request_current.count == 0 && music_sequence_handle != 0xFFFFFFFF) {
        fn_8026DBD4(music_sequence_handle);
        music_sequence_handle = 0xFFFFFFFF;
    }
    track = &((SoundTrack *)&sound_tracks)[kind];
    if (track->state >= 0) {
        result = compare_names(local, track->name);
        if (result == 0) {
            if (buffer != 0) {
                arena_free_list0_clone(buffer);
            }
            return;
        }
        do {
            sound_track_release(1);
        } while (track->state >= 0);
    }
    (*(SoundTrack * *)&sound_track_loading) = track;
    fn_8025F120(track->name, local);
    track->kind = (buffer != 0) ? 2 : 0;
    file = &sound_track_table_file;
    table = 0;
    fn_8025CB24(path_a, sound_track_load_stream_format, local, sound_track_suffix_a);
    if (fn_8023A818(path_a, file) != 0 && file->length_34 != 0) {
        size = (file->length_34 + 0x1F) & ~0x1F;
        table = heap_allocate_zeroed(sound_heap, size);
        if (table != 0 && fn_8023AB88(file, table, size, 0, sound_track_load_callback_bit0, 2) == 0) {
            table = 0;
        }
    }
    track->table = GUEST(table);
    if (buffer != 0) {
        samples = buffer;
    } else {
        info = &sound_track_samples_file;
        samples = 0;
        fn_8025CB24(path_b, sound_track_load_stream_format, local, sound_track_suffix_b);
        if (fn_8023A818(path_b, info) != 0 && info->length_34 != 0) {
            size2 = (info->length_34 + 0x1F) & ~0x1F;
            samples = arena_allocate_tracked(size2);
            if (samples != 0 && fn_8023AB88(info, samples, size2, 0, sound_track_load_callback_bit1, 2) == 0) {
                samples = 0;
            }
        }
    }
    track->samples = GUEST(samples);
    current = (*(SoundTrack * *)&sound_track_loading);
    if (current->state > -2) {
        current->state = -2;
    } else {
        current->state--;
    }
    if (track->table == 0 || track->samples == 0) {
        (*(SoundTrack * *)&sound_track_loading) = 0;
        if (track->table != 0) {
            fn_8023D088(&sound_track_table_file);
            heap_free(sound_heap, HOST(track->table));
        }
        if (track->samples != 0) {
            fn_8023D088(&sound_track_samples_file);
            arena_free_list0_clone(HOST(track->samples));
        }
    }
}

/* --- 0x80219834: release a loaded sound track --- */

/*
 * Departure from the decomp: the track
 * table keeps its retail layout, so its table slot holds a guest address
 * (guest.h) instead of a pointer, which would move every later field on a 64-bit
 * host. The sound manager's state is one retail block that other units read at
 * retail offsets (config/data_layouts.json, sound_tracks).
 * Port rule: preserve retail ABI and data assumptions.
 */

s32 sound_track_release(s32 mode)
{
    SoundTrack *track;
    SoundEffectSlot *slot;
    s32 id;
    s32 i;
    s32 j;

    i = 0;
    track = ((SoundTrack *)&sound_tracks);
    id = --sound_track_loaded_count;
    for (i = 0; i < 11; i++, track++) {
        if (track->state == id) {
            if (music_sequence_handle != -1 && music_track == i) {
                if (mode == 0) {
                    sound_track_loaded_count++;
                    return -1;
                }
                fn_8026DBD4(music_sequence_handle);
                music_sequence_handle = -1;
                (*(MusicRequest *)&music_request_current).count = 0;
            }
            if (music_set_aside_handle != -1 && music_set_aside_track == i) {
                if (mode == 0) {
                    sound_track_loaded_count++;
                    return -1;
                }
                fn_8026DBD4(music_set_aside_handle);
                music_set_aside_handle = -1;
            }
            slot = sound_effect_slots;
            for (j = 0; j < 6; j++, slot++) {
                if (slot->track == i) {
                    if (slot->sequence != music_sequence_handle) {
                        fn_8026DBD4(slot->sequence);
                    }
                    slot->sequence = -1;
                    slot->age = 10000;
                }
            }
            fn_8027BA84();
            heap_free(sound_heap, HOST(track->table));
            track->state = -1;
            return i;
        }
    }
    return -1;
}

/* --- 0x80219998: a track's table index and kind from its file name --- */

int sound_track_index_from_name(s8 *path)
{
    s8 *last = path;
    int index = 0;
    s8 kind = 0x7f;

    while (*path != '\0') {
        if (*path++ == '/') {
            last = path;
        }
    }

    switch (*last) {
    case 't':
        index = 0;
        break;
    case 'S':
    case 's':
        if (*(last + 1) == '1') {
            index = 1;
            kind = 0x78;
        } else {
            index = 9;
        }
        break;
    case 'M':
    case 'm':
        if (*(last + 1) == '5') {
            index = 5;
            break;
        }
        if (*(last + 2) >= '2' && *(last + 2) <= '4') {
            index = *(last + 2) - '0';
            kind = 0x64;
        }
        break;
    case 'E':
    case 'e':
        index = 6;
        break;
    case 'C':
    case 'c':
    {
        unsigned int matched = __cntlzw(0x30 - *(last + 2));
        matched = (matched >> 5) + 10;
        index = matched;
        break;
    }
    case 'B':
    case 'b':
        index = 7;
        break;
    case 'F':
    case 'f':
        index = (*(last + 1) == '3') ? 3 : 7;
        break;
    case 'K':
    case 'k':
        if (*(last + 1) == '8') {
            index = 8;
        }
        break;
    default:
        break;
    }

    ((SoundTrack *)&sound_tracks)[index].level = kind;
    return index;
}

/* --- 0x80219ACC: load callback: flag the loading track (bit 1) --- */

void sound_track_load_callback_bit1(s32 enabled, void *value) {
    fn_8023A8E0(value);
    if (sound_track_loading != 0) {
        sound_track_loading->flags_34 |= enabled > 0 ? 2 : 0x12;
    }
}

/* --- 0x80219B24: load callback: flag the loading track (bit 0) --- */

void sound_track_load_callback_bit0(s32 enabled, void *value) {
    fn_8023A8E0(value);
    if (sound_track_loading != 0) {
        sound_track_loading->flags_34 |= enabled > 0 ? 1 : 0x11;
    }
}

/* --- 0x80219B7C: complete a sound bank load --- */

/*
 * Departure from the decomp: the track keeps its retail layout, so its header_00 and buffer_04 slots
 * hold guest addresses (guest.h) instead of pointers, which would move every later
 * field on a 64-bit host (config/data_layouts.json, sound_tracks). The loaded bank
 * is big-endian and MusyX, compiled for the host, reads it natively, so it is put
 * in host order here, once, before the push (src/game/include/musyx_data.h; plan section
 * 5.3, "Byte order of disc data"); the reads of the group id and first song id then
 * read it natively.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * With no pending load it returns 0; while the bank or its samples are still being
 * read it returns 1. A failed read frees both and clears the pending load. Otherwise
 * the bank's first three halfwords, scaled by four, locate the MusyX pool, project
 * and sample directory; the first group's id and first song id are kept in the
 * track, the group is pushed with the samples (sndPushGroup, fn_8027B758), the sample
 * buffer is freed, and the track takes the next load serial.
 */

/* The bank's file record (sound_track_load_stream): the DVD bridge mirrors its length at +0x34,
 * and closing the file leaves it there. */

/*
 * sound_bank_complete_load: completes a sound bank load and pushes it to MusyX.
 *
 * Game: makes a newly loaded set of sounds (a .info and .samp pair) playable.
 * In: none (the pending track, sound_tracks).
 * Out: 0 with no pending load, 1 while still reading.
 * Side effects: puts the bank in host byte order once (musyx_data.h); pushes the group with
 *   its samples (sndPushGroup, fn_8027B758); frees the sample buffer; gives the track the next
 *   load serial.
 * Confirmed: docs/audio.md (the .info layout: pool, project and sample directory offsets);
 *   sound plays as in Dolphin (decision 0006, PR #51). Read from code.
 */
s32 sound_bank_complete_load(void)
{
    SoundTrackLoading *loader;
    SoundBankCompleteLoadHeader *table;
    u8 *header;
    u8 *first;
    u8 *entry;
    u8 *third;
    s32 offset;
    s32 serial;

    loader = (*(SoundTrackLoading * *)&sound_track_loading);
    if (loader == 0) {
        return 0;
    }
    if ((loader->flags_34_s32 & 3) != 3) {
        return 1;
    }
    if (loader->flags_34_s32 & 0x10) {
        heap_free(heap_current_index, HOST(loader->header_00));
        arena_free_list0_clone(HOST(loader->buffer));
        (*(SoundTrackLoading * *)&sound_track_loading) = 0;
        return 0;
    }
    table = (SoundBankCompleteLoadHeader *)HOST(loader->header_00);
    header = (u8 *)table;
    /* Host: the bank in host order before anything reads it. sound_track_load_stream read it
     * through sound_track_table_file and nothing has reopened that record since (it waits
     * for this function first). */
    skies_musyx_bank_to_host(header, sound_track_table_file.length_34);
    first = header + table->first_00 * 4;
    third = header + table->third_04 * 4;
    entry = header + table->second_02 * 4;
    /* Retail reads GROUP_DATA.id as big-endian bytes entry[4], entry[5], and the
     * first MIDISETUP.songId (at the group's midiSetupOff, +0x24) as bytes
     * entry[offset], entry[offset + 1]. Both are u16 fields, now in host order. */
    loader->id_08 = *(u16 *)(entry + 4);
    offset = *(s32 *)(entry + 0x24);
    loader->kind = *(u16 *)(entry + offset);
    fn_8027B758(entry, loader->id_08, HOST(loader->buffer), third, first);
    arena_free_list0_clone(HOST(loader->buffer));
    serial = sound_track_loaded_count++;
    loader->serial = serial;
    (*(SoundTrackLoading * *)&sound_track_loading) = 0;
    return 0;
}
