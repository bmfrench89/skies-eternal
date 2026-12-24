/*
 * playback: the sound manager's playing side: handles, volumes, the six effect
 * slots and the per-frame update.
 *
 * A sound handle is 1 for the background music, 0x10 or 0x11 for a
 * disc stream, and 0x100 plus a MusyX sequence id for a sound effect.
 * The six playback slots (sound_effect_slots) are the sound effects' MusyX sequences;
 * sound_effect_play starts one. The music's sequence is music_sequence_handle, playing track
 * music_track of the track table (sound_tracks); music_queue_request_list and music_queue_request
 * queue music requests and the per-frame update sound_manager_update works through them,
 * loading the track if it must. music_pause_set_aside sets the music aside and
 * music_resume_set_aside brings it back. sound_request_stop_by_id stops any handle, sound_handle_fade_volume fades one.
 * The records are still declared by each function that uses them.
 */

#include "guest.h"
#include <stdarg.h>
#include "sound_records.h"

typedef signed int s32;

typedef unsigned char u8;
typedef unsigned int u32;
typedef unsigned short u16;
typedef signed char s8;
typedef signed short s16;

typedef struct SubsystemCursor {
    int index;
    SoundEffectSlot *entry;
} SubsystemCursor;

typedef struct StreamLookup {
    u32 handle;
    u32 found;
} StreamLookup;


extern u8 audio_stream_right_names[];
extern AudioStreamRequest audio_stream_requests[2];
extern AudioStreamPool audio_stream_pool;
extern u8 reverb_hi_aux[0x1E0];
extern SoundEffectSlot sound_effect_slots[6];
extern SoundTrack sound_tracks[];
extern u8 music_request_set_aside[];
extern MusicRequest music_request_pending;
extern u32 music_request_current[];
extern s32 sound_initialised;
extern u32 audio_stream_fade_channel;
extern u32 audio_stream_fade_frames;
extern u32 audio_stream_channel_handles[2];
extern s32 sound_effect_last_this_frame;
extern u32 music_set_aside_track;
extern u32 music_set_aside_handle;
extern u32 music_track;
extern u32 music_sequence_handle;
extern s32 sound_effect_bank_swap;

extern u32 OSDisableInterrupts(void);
extern void OSRestoreInterrupts(u32 enabled);
extern s32 disc_error_show_until_recovered(void);
extern s32 disc_error_message_for_status(void);
extern s32 words_blocks_equal(const void *left, const void *right, s32 count);
extern void words_copy_block(void *destination, const void *source, u32 length);
extern void sound_track_load_stream(u8 *request, s32 mode);
extern s32 sound_bank_complete_load(void);
extern void fn_8023A8E0(void *file_info);
extern u32 fn_8026DB6C(u32 handle);
extern void fn_8026DB9C(void *handle);
extern void fn_8026DBD4(u32 handle);
extern void fn_8026DC54(void *value);
extern void fn_8026DCE4(int volume, int time, u32 sequence_id, int mode);
extern void fn_8026DE24(void);
extern void fn_8026FED4(u32 handle, u8 first, u8 second, s32 arg3, s32 arg4, s32 arg5);
extern void fn_802717C4(u32 handle);
extern u32 fn_8027BF0C(u16 group, u16 song, u8 *entry, s32 first, s32 second);
extern int fn_8028566C(void *queue);

u32 sound_handle_is_playing(u32 handle);
void sound_sequences_apply_levels(void);
void sound_sequences_scale_master(int value_wide);
void sound_handle_set_volume(void *object, int value);
void sound_handle_stop_fading(u32 object, int mode);
void sound_handle_stop_longest_fade(u32 object);
void sound_handle_fade_volume(u32 object, int value_wide, int mode_wide);
void music_resume_set_aside(void);
void music_pause_set_aside(void);
void music_resume_set_aside_copy(void);
void sound_slots_pause(void);
void music_stop_if_track(int value);
void sound_request_stop_by_id(u32 id);
void sound_slots_stop(void);
void sound_slots_stop_copy(void);
void audio_manager_stream_shutdown(void);
void *sound_effect_play_wrapper(int first, int second, int third);
u8 *sound_effect_play(s32 priority, int index_wide, int variant_wide);
s32 music_queue_request_list(s32 owner, s32 count, ...);
s32 music_queue_request(s32 owner, int kind_wide, int mode_wide);
void sound_manager_update(void);
void sound_manager_empty_stub(void);

/* --- 0x80216F48: whether a sound handle is playing --- */

/* Two of the stream module's translation-unit-local objects (the stream slot
 * pool and the six playback slots); with only two referenced objects retail
 * addresses them by name. */

static inline void lock_pool(AudioStreamPool *pool)
{
    if (pool->lock_depth++ == 0) {
        (*(AudioStreamPool *)&audio_stream_pool).saved_interrupts = OSDisableInterrupts();
    }
}

static inline void unlock_pool(AudioStreamPool *pool)
{
    if (pool->lock_depth != 0) {
        if (--pool->lock_depth == 0) {
            OSRestoreInterrupts((*(AudioStreamPool *)&audio_stream_pool).saved_interrupts);
        }
    }
}

static inline u32 find_stream(u32 id)
{
    u32 i;

    for (i = 0; i < 4; i++) {
        if ((*(AudioStreamPool *)&audio_stream_pool).streams[i].state != 0 && id == (*(AudioStreamPool *)&audio_stream_pool).streams[i].id) {
            return i;
        }
    }
    return 0xFFFFFFFF;
}

/* Whether the stream with this id is playing: looked up under the pool lock;
 * only a used stream with its playing flag set counts. */
static inline s32 stream_playing(u32 id)
{
    u32 found;
    s32 playing;

    playing = 0;
    lock_pool(&(*(AudioStreamPool *)&audio_stream_pool));
    found = find_stream(id);
    if (found != 0xFFFFFFFF) {
        playing = (*(AudioStreamPool *)&audio_stream_pool).streams[found].state && (*(AudioStreamPool *)&audio_stream_pool).streams[found].playing;
    }
    unlock_pool(&(*(AudioStreamPool *)&audio_stream_pool));
    return playing;
}

u32 sound_handle_is_playing(u32 handle)
{
    u32 id;
    u32 result;
    SoundEffectSlot *slot;
    s32 i;

    if (handle == 1) {
        return music_sequence_handle != 0xFFFFFFFF;
    }
    if ((handle & 0xFFFE) == 0x10) {
        id = audio_stream_channel_handles[handle - 0x10];
        result = id != 0xFFFFFFFF;
        if (result) {
            result = stream_playing(id) != 0;
        }
        return result;
    }
    if (handle >= 0x100) {
        slot = sound_effect_slots;
        for (i = 0; i < 6; i++, slot++) {
            if (slot->sequence == handle - 0x100) {
                return fn_8026DB6C(slot->sequence);
            }
        }
    }
    return 0;
}

/* --- 0x80217134: set every playing sequence to its own level --- */

void sound_sequences_apply_levels(void)
{
    SubsystemCursor cursor;

    if (music_sequence_handle != (u32)-1) {
        u8 volume = (u8)((127 * sound_tracks[music_track].level) /
                         0x80);
        fn_8026DCE4(volume, 500, music_sequence_handle, 0);
    }

    cursor.index = 0;
    cursor.entry = ((SoundEffectSlot *)&sound_effect_slots);
    for (; cursor.index < 6; cursor.index++, cursor.entry++) {
        if (cursor.entry->sequence != (u32)-1) {
            u8 volume = (u8)((127 * cursor.entry->volume) / 0x80);
            fn_8026DCE4(volume, 500, cursor.entry->sequence, 0);
        }
    }
}

/* --- 0x802171F0: scale every playing sequence by a master volume --- */

void sound_sequences_scale_master(int value_wide)
{ s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    int normalized = ((int)value + 0x80) / 2;
    int index;

    if (music_sequence_handle != (u32)-1) {
        u8 volume = (u8)((normalized * sound_tracks[music_track].level) / 0x80);
        fn_8026DCE4(volume, 500, music_sequence_handle, 0);
    }

    for (index = 0; index < 6; index++) {
        SoundEffectSlot *entry = &((SoundEffectSlot *)&sound_effect_slots)[index];
        if (entry->sequence != (u32)-1) {
            u8 volume = (u8)((normalized * entry->volume) / 0x80);
            fn_8026DCE4(volume, 500, entry->sequence, 0);
        }
    }
}

/* --- 0x802172C8: set a handle's volume, never low enough to stop it --- */

void sound_handle_set_volume(void *object, int value) {
    if (object != 0) {
        s8 clamped = -126;

        if ((s8)value > -127) {
            clamped = (s8)value;
        }
        ((void (*)(void *, int, int))sound_handle_fade_volume)(object, clamped, 0);
    }
}

/* --- 0x8021730C: stop a handle over a fade time --- */

void sound_handle_stop_fading(u32 object, int mode) {
    if (object == 0) {
        return;
    }

    if (object == 0x10 || object == 0x11) {
        audio_stream_fade_frames = 0x20;
        audio_stream_fade_channel = object - 0x10;
    } else {
        sound_handle_fade_volume(object, -127, mode);
        if (object == 1) {
            music_request_current[1] = 0;
        }
    }
}

/* --- 0x80217380: stop a handle over the longest fade --- */

void sound_handle_stop_longest_fade(u32 object) {
    if (object == 0) {
        return;
    }

    if (object == 0x10 || object == 0x11) {
        audio_stream_fade_frames = 0x20;
        audio_stream_fade_channel = object - 0x10;
    } else {
        sound_handle_fade_volume(object, -127, 1000);
        if (object == 1) {
            music_request_current[1] = 0;
        }
    }
}

/* --- 0x802173F4: fade a handle's volume, stopping it at -127 --- */

void sound_handle_fade_volume(u32 object, int value_wide, int mode_wide)
{ s8 value = (s8)value_wide; s16 mode = (s16)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    int index;
    int normalized = ((int)value + 0x80) / 2;
    u8 should_timeout = value <= -127;

    if (mode > 500) {
        mode = 500;
    }

    if (object == 1) {
        u8 volume = (u8)((normalized * sound_tracks[music_track].level) / 0x80);
        fn_8026DCE4(volume, mode, music_sequence_handle, should_timeout);
    } else if (object >= 0x100) {
        for (index = 0; index < 6; index++) {
            if (object - 0x100 == ((SoundEffectSlot *)&sound_effect_slots)[index].sequence) {
                if (((SoundEffectSlot *)&sound_effect_slots)[index].sequence != music_sequence_handle) {
                    u8 volume = (u8)((normalized * sound_tracks[((SoundEffectSlot *)&sound_effect_slots)[index].track].level) / 0x80);
                    ((SoundEffectSlot *)&sound_effect_slots)[index].volume = volume;
                    fn_8026DCE4(((SoundEffectSlot *)&sound_effect_slots)[index].volume, mode, object - 0x100, should_timeout);
                }

                if (should_timeout == 1) {
                    ((SoundEffectSlot *)&sound_effect_slots)[index].age = 10000;
                }
                break;
            }
        }
    }
}

/* --- 0x80217554: resume the music that was set aside --- */

void music_resume_set_aside(void)
{
    u8 *base = audio_stream_right_names;

    if (music_sequence_handle != (u32)-1) {
        if (music_set_aside_handle != (u32)-1) {
            ((void (*)(void *))fn_8026DBD4)((void *)(__INTPTR_TYPE__)music_set_aside_handle);
            music_set_aside_handle = (u32)-1;
        }
    } else if (music_set_aside_handle != (u32)-1) {
        int sequence_id;
        SoundTrack *entry;
        int index;

        fn_8026DC54((void *)(__INTPTR_TYPE__)music_set_aside_handle);
        words_copy_block(base + 0xBC4, base + 0xB74, 0x28);
        entry = (SoundTrack *)(base + 0x860);
        index = music_set_aside_track;
        entry += index;
        sequence_id = music_set_aside_handle;
        music_track = index;
        music_sequence_handle = sequence_id;
        fn_8026DCE4(entry->level, 500, sequence_id, 0);
        music_set_aside_handle = (u32)-1;
    }
}

/* --- 0x80217608: pause the music and set it aside --- */

void music_pause_set_aside(void) {
    if (music_sequence_handle != (u32)-1) {
        fn_8026DCE4(0, 500, music_sequence_handle, 2);
        fn_8026DB9C((void *)(__INTPTR_TYPE__)music_sequence_handle);
        words_copy_block(music_request_set_aside, music_request_current, 0x28);
        music_set_aside_handle = music_sequence_handle;
        music_set_aside_track = music_track;
        music_request_current[1] = 0;
        music_sequence_handle = (u32)-1;
    }
}

/* --- 0x8021768C: resume the music that was set aside (a retail copy) --- */

void music_resume_set_aside_copy(void)
{
    u8 *base = audio_stream_right_names;

    if (music_sequence_handle != (u32)-1) {
        if (music_set_aside_handle != (u32)-1) {
            ((void (*)(void *))fn_8026DBD4)((void *)(__INTPTR_TYPE__)music_set_aside_handle);
            music_set_aside_handle = (u32)-1;
        }
    } else if (music_set_aside_handle != (u32)-1) {
        SoundTrack *sound_entry;
        int sequence_id;
        int index;

        fn_8026DC54((void *)(__INTPTR_TYPE__)music_set_aside_handle);
        words_copy_block(base + 0xBC4, base + 0xB74, 0x28);
        sound_entry = (SoundTrack *)(base + 0x860);
        index = music_set_aside_track;
        sound_entry += index;
        sequence_id = music_set_aside_handle;
        music_track = index;
        music_sequence_handle = sequence_id;
        fn_8026DCE4(sound_entry->level, 500, sequence_id, 0);
        music_set_aside_handle = (u32)-1;
    }

    {
        SoundEffectSlot *entry;
        int index;

        entry = (SoundEffectSlot *)(base + 0x770);
        index = 0;
        for (; index < 6; index++, entry++) {
            if (entry->state != 0 && entry->sequence != (u32)-1) {
                fn_8026DC54((void *)(__INTPTR_TYPE__)entry->sequence);
                entry->state = 0;
            }
        }
    }
}

/* --- 0x80217790: pause the playing sound slots --- */

/*
 * Departure from the decomp: the
 * playback slots keep their retail 0x14-byte layout, so handle_00 is the u32 MusyX
 * sequence id it is (assigned and compared with -1, passed to MusyX as SND_SEQID),
 * not a pointer, which would move every later field on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Pauses the MusyX sequence of every playback slot whose handle is not the -1
 * sentinel (fn_8026DB9C) and sets the slot's +0x0C word to one.
 */

void sound_slots_pause(void) {
    SoundEffectSlot *entry = ((SoundEffectSlot *)&sound_effect_slots);
    int index;

    for (index = 0; index < 6; index++, entry++) {
        if (entry->sequence != (unsigned int)-1) {
            ((void (*)(unsigned int))fn_8026DB9C)(entry->sequence);
            entry->state = 1;
        }
    }
}

/* --- 0x80217800: stop the music if it is the given track --- */

void music_stop_if_track(int value) {
    if (value == (*(int *)&music_track)) {
        sound_request_stop_by_id(1);
    }
}

/* --- 0x80217830: stop a sound request by id --- */

/*
 * Departure from the decomp (its audited nonmatching source, port/nonmatching): the
 * stream pool keeps its retail layout, so the right_stream/left_stream/channel slots
 * hold guest addresses (guest.h) and musyx_handle is the u32 MusyX stream id it always
 * was, instead of pointers that would move every later field on a 64-bit host. The
 * sound manager's state is one retail block that other units read at retail offsets
 * (config/data_layouts.json, audio_stream_pool).
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Id 1 fades the current sequence (music_sequence_handle) out and clears both request
 * counters. Ids 0x10/0x11 stop the channel's stream and its partners under the
 * pool's nested interrupt lock, then reset the channel key and request record.
 * Ids from 0x100 fade sequence id - 0x100 out (unless it is the current one) and
 * free its playback slot.
 */

static inline void sound_request_stop_by_id_lock_pool(AudioStreamPool *pool)
{
    if (pool->lock_depth++ == 0) {
        audio_stream_pool.saved_interrupts = OSDisableInterrupts();
    }
}

static inline void sound_request_stop_by_id_unlock_pool(AudioStreamPool *pool)
{
    if (pool->lock_depth != 0) {
        if (--pool->lock_depth == 0) {
            OSRestoreInterrupts(audio_stream_pool.saved_interrupts);
        }
    }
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

/*
 * sound_request_stop_by_id: stops a sound request by id.
 *
 * Game: stops music or a streamed sound: id 1 the background music, 0x10/0x11 a stream
 *   channel, 0x100 and up a sequence.
 * In: the id.
 * Out: nothing.
 * Side effects: id 1 fades music_sequence_handle out and clears both request counters; 0x10/0x11
 *   stop the channel's stream and partners under the pool's interrupt lock and reset its key
 *   and record; from 0x100 fades sequence id - 0x100 out (unless it is the current one) and
 *   frees its playback slot.
 * Confirmed: read from code (the port's port/nonmatching source; the development notes);
 *   not traced in a run.
 */
void sound_request_stop_by_id(u32 id)
{
    StreamLookup query;
    u32 channel;
    AudioStream *stream;
    SoundEffectSlot *slot;
    u32 target;
    s32 i;
    AudioStreamPool *pool;

    if (id == 1) {
        if (music_sequence_handle != 0xFFFFFFFF) {
            ((void (*)(u8, u16, u32, u8))fn_8026DCE4)(0, 500, music_sequence_handle, 1);
            music_sequence_handle = 0xFFFFFFFF;
        }
        (*(MusicRequest *)&music_request_current).count = 0;
        music_request_pending.count = 0;
        return;
    }
    if ((id & 0xFFFE) == 0x10) {
        channel = id - 0x10;
        query.handle = audio_stream_channel_handles[channel];
        if (query.handle != 0xFFFFFFFF) {
            pool = &audio_stream_pool;
            sound_request_stop_by_id_lock_pool(pool);
            query.found = find_stream(query.handle);
            if (query.found != 0xFFFFFFFF) {
                stream = &audio_stream_pool.streams[query.found];
                stop_stream(stream);
                if (audio_stream_pool.streams[query.found].right_stream != 0) {
                    stop_stream((AudioStream *)HOST(audio_stream_pool.streams[query.found].right_stream));
                }
                if (audio_stream_pool.streams[query.found].left_stream != 0) {
                    stop_stream((AudioStream *)HOST(audio_stream_pool.streams[query.found].left_stream));
                }
            }
            sound_request_stop_by_id_unlock_pool(pool);
            audio_stream_channel_handles[channel] = 0xFFFFFFFF;
            audio_stream_requests[channel].channels[0].file_name = 0;
        }
        return;
    }
    if (id >= 0x100) {
        target = id - 0x100;
        if (target != music_sequence_handle) {
            ((void (*)(u8, u16, u32, u8))fn_8026DCE4)(0, 100, target, 1);
        }
        slot = sound_effect_slots;
        for (i = 0; i < 6; i++, slot++) {
            if (slot->sequence == target) {
                slot->sequence = 0xFFFFFFFF;
                slot->age = 10000;
                return;
            }
        }
    }
}

/* --- 0x80217B98: stop the playing sound slots --- */

/*
 * Departure from the decomp: the
 * playback slots keep their retail 0x14-byte layout, so handle_00 is the u32 MusyX
 * sequence id it is (assigned and compared with -1, passed to MusyX as SND_SEQID),
 * not a pointer, which would move every later field on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Stops the MusyX sequence of every playback slot whose handle is not the -1
 * sentinel (fn_8026DBD4), unless it is the protected handle music_sequence_handle, then
 * sets the slot's handle to -1 and its +0x08 age to 10000.
 */

void sound_slots_stop(void)
{
    SoundEffectSlot *entry = ((SoundEffectSlot *)&sound_effect_slots);
    int index;

    for (index = 0; index < 6; index++, entry++) {
        if (entry->sequence != (u32)-1) {
            if (entry->sequence != music_sequence_handle) {
                fn_8026DBD4(entry->sequence);
            }
            entry->sequence = (u32)-1;
            entry->age = 10000;
        }
    }
}

/* --- 0x80217C24: stop the playing sound slots --- */

/*
 * Departure from the decomp: the
 * playback slots keep their retail 0x14-byte layout, so handle_00 is the u32 MusyX
 * sequence id it is (assigned and compared with -1, passed to MusyX as SND_SEQID),
 * not a pointer, which would move every later field on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Stops the MusyX sequence of every playback slot whose handle is not the -1
 * sentinel (fn_8026DBD4), unless it is the protected handle music_sequence_handle, then
 * sets the slot's handle to -1 and its +0x08 age to 10000; the same body as
 * sound_slots_stop.
 */

void sound_slots_stop_copy(void)
{
    SoundEffectSlot *entry = ((SoundEffectSlot *)&sound_effect_slots);
    int index;

    for (index = 0; index < 6; index++, entry++) {
        if (entry->sequence != (u32)-1) {
            if (entry->sequence != music_sequence_handle) {
                fn_8026DBD4(entry->sequence);
            }
            entry->sequence = (u32)-1;
            entry->age = 10000;
        }
    }
}

/* --- 0x80217CB0: audio manager stream shutdown --- */

/*
 * Departure from the decomp: the
 * stream pool keeps its retail layout, so the right_stream/left_stream/channel slots
 * hold guest addresses (guest.h) and musyx_handle is the u32 MusyX stream id it always
 * was, instead of pointers that would move every later field on a 64-bit host. The
 * sound manager's state is one retail block that other units read at retail offsets
 * (config/data_layouts.json, audio_stream_pool).
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Once the manager is up (sound_initialised), stops the current sequence and every
 * playing slot's sequence, clears both request counters and resets each slot's
 * age to 10000. Each channel key in audio_stream_channel_handles that is set stops its stream and
 * the stream's partners under the pool's nested interrupt lock, then the key and
 * the channel's request record are reset. Finally calls fn_8026DE24.
 */

static inline void audio_manager_stream_shutdown_lock(void)
{
    if (audio_stream_pool.lock_depth++ == 0) {
        audio_stream_pool.saved_interrupts = OSDisableInterrupts();
    }
}

static inline void audio_manager_stream_shutdown_unlock(void)
{
    if (audio_stream_pool.lock_depth != 0) {
        if (--audio_stream_pool.lock_depth == 0) {
            OSRestoreInterrupts(audio_stream_pool.saved_interrupts);
        }
    }
}

static inline u32 audio_manager_stream_shutdown_find(u32 handle)
{
    u32 i;

    for (i = 0; i < 4; i++) {
        if (audio_stream_pool.streams[i].state != 0 && handle == audio_stream_pool.streams[i].id) {
            return i;
        }
    }
    return 0xFFFFFFFF;
}

static inline void audio_manager_stream_shutdown_stop(AudioStream *stream)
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

void audio_manager_stream_shutdown(void)
{
    s32 i;
    SoundEffectSlot *slot;
    AudioStream *stream;
    s32 j;

    StreamLookup query;

    if (sound_initialised == 0) {
        return;
    }
    if (music_sequence_handle != -1) {
        fn_8026DBD4(music_sequence_handle);
        music_sequence_handle = -1;
    }
    (*(MusicRequest *)&music_request_current).count = 0;
    music_request_pending.count = 0;
    slot = sound_effect_slots;
    for (i = 0; i < 6; i++, slot++) {
        if (slot->sequence != -1) {
            fn_8026DBD4(slot->sequence);
            slot->sequence = -1;
        }
        slot->age = 10000;
    }
    for (j = 0; j < 2; j++) {
        query.handle = audio_stream_channel_handles[j];
        if (query.handle != -1) {
            audio_manager_stream_shutdown_lock();
            query.found = audio_manager_stream_shutdown_find(query.handle);
            if (query.found != 0xFFFFFFFF) {
                stream = &audio_stream_pool.streams[query.found];
                audio_manager_stream_shutdown_stop(stream);
                if (stream->right_stream != 0) {
                    audio_manager_stream_shutdown_stop((AudioStream *)HOST(stream->right_stream));
                }
                if (stream->left_stream != 0) {
                    audio_manager_stream_shutdown_stop((AudioStream *)HOST(stream->left_stream));
                }
            }
            audio_manager_stream_shutdown_unlock();
            audio_stream_channel_handles[j] = -1;
            audio_stream_requests[j].channels[0].file_name = 0;
        }
    }
    fn_8026DE24();
}

/* --- 0x80217FD4: play a sound effect (a wrapper) --- */

void *sound_effect_play_wrapper(int first, int second, int third) {
    return sound_effect_play(first, second, third);
}

/* --- 0x80217FF4: play a sound effect --- */

/*
 * Departure from the decomp: the track table keeps its retail layout, so its table slot holds a guest
 * address (guest.h) and the playback slot's handle_00 is the u32 MusyX sequence id
 * it always was, instead of pointers that would move every later field on a 64-bit
 * host. The sound manager's state is one retail block that other units read at
 * retail offsets (config/data_layouts.json, sound_effect_slots, sound_tracks). The
 * protected handle music_sequence_handle and the MusyX calls take that id as a u32, as their
 * other users declare them. The return stays a pointer-width value: the id + 0x100
 * zero-extended, which callers keep as an int or a pointer and pass back to
 * sound_request_stop_by_id / sound_handle_fade_volume as a u32.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Maps the effect index through the bank mode, refuses a repeat of the last key,
 * waits for the effect's track to load, takes the oldest of the six playback slots
 * (stopping what it played unless that is the protected handle), starts the
 * effect's song from the track's table and times the slot out by priority. Returns
 * the new id + 0x100, or 0 when refused.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/*
 * sound_effect_play: plays a sound effect: sequence k of a loaded bank, on one of six slots.
 *
 * Game: every sound effect in the game (an effect is a MusyX song `first + k` of its bank).
 * In: priority; index_wide, the effect (through the bank mode to a track, 0 to 10);
 *   variant_wide, the sequence k.
 * Out: the new id + 0x100, or 0 when refused (a repeat of the last key).
 * Side effects: waits for the track to load; takes the oldest slot, stopping what it played
 *   unless protected (music_sequence_handle); starts the song (sndSeqPlayEx); re-applies the reverb and
 *   chorus settings; times the slot out by priority.
 * Confirmed: docs/audio.md (how effects map from the Dreamcast; PR #56); the port's mixer
 *   matches Dolphin's DSP output (decision 0006, PR #51). Read from code.
 */
u8 *sound_effect_play(s32 priority, int index_wide, int variant_wide)
{
    s8 index = (s8)index_wide; s8 variant = (s8)variant_wide; /* skies: narrowed on entry, as on PowerPC */
    SoundTrack *track;
    SoundEffectSlot *selected;
    SoundEffectSlot *slot;
    s32 offset;
    s32 best;
    s32 i;
    u32 handle;

    if (index < 0 || variant < 0) {
        return 0;
    }
    switch (sound_effect_bank_swap) {
    case 1:
        if (index == 3) {
            index = 9;
        }
        break;
    case 2:
        if (index == 3) {
            index = 9;
        } else if (index == 7) {
            index = 10;
        }
        break;
    }
    if (sound_effect_last_this_frame == index + (variant << 4)) {
        return 0;
    }
    sound_effect_last_this_frame = index + (variant << 4);
    track = ((SoundTrack *)&sound_tracks);
    track += index;
    if (track->state < 0) {
        if (track->state < -5) {
            return 0;
        }
        sound_track_load_stream(track->name, 0);
        while (sound_bank_complete_load() != 0) {
            if (disc_error_message_for_status() != -1) {
                disc_error_show_until_recovered();
            }
        }
        if (track->state < 0) {
            return 0;
        }
    }
    if (track->kind != 3) {
        while (sound_bank_complete_load() != 0) {
            if (disc_error_message_for_status() != -1) {
                disc_error_show_until_recovered();
            }
        }
    }
    if (track->state < 0) {
        return 0;
    }
    fn_8028566C(reverb_hi_aux);
    offset = *(u16 *)((u8 *)HOST(track->table) + 6 + variant * 2) << 2;
    if (offset < 0x100) {
        return 0;
    }
    best = -10000;
    slot = sound_effect_slots;
    for (i = 0; i < 6; i++, slot++) {
        if (best < ++slot->age) {
            best = slot->age;
            selected = slot;
        }
    }
    if (selected->sequence != 0xFFFFFFFF && selected->sequence != music_sequence_handle) {
        fn_8026DBD4(selected->sequence);
    }
    selected->state = 0;
    handle = fn_8027BF0C(track->group, track->song + variant, (u8 *)HOST(track->table) + offset, 0, 0);
    selected->sequence = handle;
    if (handle == 0xFFFFFFFF) {
        return 0;
    }
    selected->volume = track->level;
    ((void (*)(u8, s32, u32, s32))fn_8026DCE4)(selected->volume, 0, selected->sequence, 0);
    selected->track = index;
    selected->age = (priority <= 0) ? 0 : 5000 - priority * 100;
    return (u8 *)(__UINTPTR_TYPE__)(selected->sequence + 0x100);
}

/* --- 0x802182F4: queue a background-music request list --- */

/*
 * Departure from the decomp: CodeWarrior varargs (__builtin_va_info and
 * __va_arg) replaced by <stdarg.h>; behaviour otherwise as the decomp unit.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * The variadic arguments are (kind, mode) pairs, passed as int, the first pair
 * included. The decomp names the first pair (`s8 kind, s8 mode, ...`), but every
 * caller (battle_game_over_prompt, battle_music_mood_task, encounter_sound_loader) declares `music_queue_request_list(s32, s32,
 * ...)`. PowerPC passes both in registers alike; Apple's arm64 ABI passes variadic
 * arguments on the stack, so a definition that names the pair read it from registers
 * the callers never set (a kind of 0x20 from x2 indexed past
 * the 13-entry track table, and sound_manager_update crashed on its null table). The
 * definition takes the callers' prototype and reads the first pair with va_arg too,
 * narrowing each to s8 as the PowerPC callee did (Decision 0013).
 */

void *memset(void *destination, s32 value, u32 length);

static inline s32 submit_request(MusicRequest *request)
{
    u32 handle;

    handle = music_sequence_handle;
    if (handle != -1) {
        if (request->count > 1) {
            fn_8026DBD4(handle);
            music_sequence_handle = -1;
        } else {
            fn_8026DCE4(0, 500, handle, 1);
        }
        (*(MusicRequest *)&music_request_current).count = 0;
    }
    words_copy_block(&(*(MusicRequest *)&music_request_pending), request, 0x28);
    return 1;
}

/*
 * music_queue_request_list: queues a background-music request list.
 *
 * Game: picks what music plays next: the battle-music mood task (battle_music_mood_task) queues a
 *   transition segment then the mood's loop, and the game-over retry (battle_game_over_prompt) the same
 *   lists; a list's first entry plays once and the rest loop.
 * In: owner; count; then count (kind, variant) pairs, each passed as int and narrowed to s8:
 *   kind is the loaded track (4 is the battle bank), variant the song within it.
 * Out: 1.
 * Side effects: drops a request equal to the current one (clearing the pending count);
 *   otherwise stops the current sequence music_sequence_handle at once (a list) or fades it over
 *   500 ms (one entry) and copies the request into music_request_pending for sound_manager_update to start.
 * Confirmed: the crash after Antonio's scene (PR #41): the named first pair read a kind of
 *   0x20 from x2 and sound_manager_update dereferenced a null table
 *   (the development notes); the request rules from the decomp and the
 *   music handle trace (docs/audio.md, "How the game plays music", PR #56).
 */
s32 music_queue_request_list(s32 owner, s32 count, ...)
{
    s8 kind;
    s8 mode;
    MusicRequest request;
    MusicRequest single;
    va_list arguments;
    s32 i;

    va_start(arguments, count);
    kind = (s8)va_arg(arguments, int);
    mode = (s8)va_arg(arguments, int);

    if (count == 1) {
        memset(&single, 0, 0x28);
        single.count = 1;
        single.position = 0;
        single.entries[0].track = kind;
        single.entries[0].variant = mode;
        va_end(arguments);
        if (single.count == (*(MusicRequest *)&music_request_current).count &&
            words_blocks_equal(single.entries, (*(MusicRequest *)&music_request_current).entries, single.count * 2) != 0) {
            (*(MusicRequest *)&music_request_pending).count = 0;
            return 1;
        }
        return submit_request(&single);
    }
    memset(&request, 0, 0x28);
    request.count = count;
    request.position = kind < 0;
    request.entries[0].track = kind;
    request.entries[0].variant = mode;
    for (i = 1; i < count; i++) {
        request.entries[i].track = va_arg(arguments, int);
        request.entries[i].variant = va_arg(arguments, int);
    }
    va_end(arguments);
    if (request.count == (*(MusicRequest *)&music_request_current).count &&
        words_blocks_equal(request.entries, (*(MusicRequest *)&music_request_current).entries, request.count * 2) != 0) {
        (*(MusicRequest *)&music_request_pending).count = 0;
        return 1;
    }
    return submit_request(&request);
}

/* --- 0x80218570: queue one background-music request --- */

void *memset(void *destination, s32 value, u32 length);

s32 music_queue_request(s32 owner, int kind_wide, int mode_wide) { u8 kind = (u8)kind_wide; u8 mode = (u8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    MusicRequest request;
    u32 handle;

    memset(&request, 0, 0x28);
    request.count = 1;
    request.position = 0;
    request.entries[0].track = kind;
    request.entries[0].variant = mode;
    if (request.count == (*(MusicRequest *)&music_request_current).count &&
        words_blocks_equal(&request.entries[0].track, &(*(MusicRequest *)&music_request_current).entries[0].track, request.count * 2) != 0) {
        (*(MusicRequest *)&music_request_pending).count = 0;
        return 1;
    }
    handle = music_sequence_handle;
    if (handle != -1) {
        if (request.count > 1) {
            fn_8026DBD4(handle);
            music_sequence_handle = -1;
        } else {
            fn_8026DCE4(0, 500, handle, 1);
        }
        (*(MusicRequest *)&music_request_current).count = 0;
    }
    words_copy_block(&(*(MusicRequest *)&music_request_pending), &request, 0x28);
    return 1;
}

/* --- 0x80218678: sound manager per-frame update --- */

/*
 * Departure from the decomp (its audited nonmatching source, port/nonmatching): the
 * stream pool and the track table keep their retail layout, so the stream's
 * right_stream/left_stream/channel slots and the track's table/samples slots
 * hold guest addresses (guest.h), and the stream's musyx_handle is the u32 MusyX
 * stream id it always was, instead of pointers that would move every later field
 * on a 64-bit host. The sound manager's state is one retail block that other units
 * read at retail offsets (config/data_layouts.json, audio_stream_pool, sound_tracks).
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Drops the current sequence (music_sequence_handle) once MusyX reports it finished. With
 * none playing, takes over a pending request list, loads the next entry's track
 * and starts its song, advancing (and looping) the list position. Frees playback
 * slots whose effect has finished, then steps the channel fade: the faded
 * channel's stream and partners get the falling volume, and at zero they are
 * stopped under the pool's nested interrupt lock and the channel's record cleared.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* sound_manager_update: written from the decomp's audited source of 2026-10-02, which had the exact retail size
 * and differed from retail in 30 instruction rows, all register choices. The decomp has since matched the
 * function byte for byte under GC/1.3.2-skies (skiesrebuilt-direct 8ba3dbe, src/matching). The match
 * changed which registers the compiler picks and nothing the function does, so this copy needed no change
 * (compared 2026-11-21).
 */

static inline void sound_manager_update_lock_pool(AudioStreamPool *pool)
{
    if (pool->lock_depth++ == 0) {
        audio_stream_pool.saved_interrupts = OSDisableInterrupts();
    }
}

static inline void sound_manager_update_unlock_pool(AudioStreamPool *pool)
{
    if (pool->lock_depth != 0) {
        if (--pool->lock_depth == 0) {
            OSRestoreInterrupts(audio_stream_pool.saved_interrupts);
        }
    }
}

static inline void set_stream_volume(AudioStream *stream, int volume_wide)
{
    u8 volume = (u8)volume_wide; /* skies: narrowed on entry, as on PowerPC */
    if (stream->state != 0 && stream->stopped == 0) {
        ((void (*)(u32, u8, u8, u8, u8, u8))fn_8026FED4)(stream->musyx_handle, volume, stream->pan, 0, 0, 0);
    }
}

static inline void fade_slot(u32 id, int volume_wide)
{
    u8 volume = (u8)volume_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 found;

    sound_manager_update_lock_pool(&audio_stream_pool);
    found = find_stream(id);
    if (found != 0xFFFFFFFF) {
        set_stream_volume(&audio_stream_pool.streams[found], volume);
        if (audio_stream_pool.streams[found].right_stream != 0) {
            set_stream_volume((AudioStream *)HOST(audio_stream_pool.streams[found].right_stream), volume);
        }
        if (audio_stream_pool.streams[found].left_stream != 0) {
            set_stream_volume((AudioStream *)HOST(audio_stream_pool.streams[found].left_stream), volume);
        }
    }
    sound_manager_update_unlock_pool(&audio_stream_pool);
}

static inline void stop_slot(u32 *slot)
{
    u32 found;
    u32 id;

    id = *slot;

    sound_manager_update_lock_pool(&audio_stream_pool);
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
    sound_manager_update_unlock_pool(&audio_stream_pool);
    *slot = 0xFFFFFFFF;
}

static inline void wait_for_loader(void)
{
    while (sound_bank_complete_load() != 0) {
        if (disc_error_message_for_status() != -1) {
            disc_error_show_until_recovered();
        }
    }
}

/*
 * sound_manager_update: the sound manager's per-frame update.
 *
 * Game: starts the next piece of queued music when the current one ends (a single entry
 *   restarts from the top; a list goes back to its second entry), and fades channel
 *   streams out.
 * In: none (the sound manager's block audio_stream_pool, the track table sound_tracks, the
 *   pending request music_request_pending, the current sequence music_sequence_handle).
 * Out: nothing.
 * Side effects: drops the current sequence once MusyX reports it finished; loads the next
 *   entry's track and starts its song (segment song_0C + variant); frees finished playback
 *   slots; steps the channel fade, stopping the stream and partners at zero.
 * Confirmed: from the decomp and runs with the music handle trace (docs/audio.md, "How the
 *   game plays music", PR #56); it crashed on a null track table after Antonio's scene when
 *   music_queue_request_list misread its arguments (PR #41, the development notes).
 */
void sound_manager_update(void)
{
    SoundTrack *track;
    s32 i;
    s32 variant;
    s32 offset;
    u32 handle;
    s32 index;
    SoundEffectSlot *slot;

    sound_bank_complete_load();
    if (music_sequence_handle != 0xFFFFFFFF && fn_8026DB6C(music_sequence_handle) == 0) {
        fn_8026DBD4(music_sequence_handle);
        music_sequence_handle = 0xFFFFFFFF;
    }
    if (music_sequence_handle == 0xFFFFFFFF) {
        if ((*(MusicRequest *)&music_request_pending).count > 0) {
            words_copy_block(&(*(MusicRequest *)&music_request_current), &(*(MusicRequest *)&music_request_pending), 0x28);
            (*(MusicRequest *)&music_request_pending).count = 0;
        }
        if ((*(MusicRequest *)&music_request_current).count > 0 && (*(MusicRequest *)&music_request_current).position < (*(MusicRequest *)&music_request_current).count) {
            (*(s32 *)&music_track) = (*(MusicRequest *)&music_request_current).entries[(*(MusicRequest *)&music_request_current).position].track;
            track = ((SoundTrack *)&sound_tracks);
            track += (*(s32 *)&music_track);
            if (track->state < 0) {
                if (track->state < -5) {
                    (*(MusicRequest *)&music_request_current).count = 0;
                    return;
                }
                ((void (*)(const char *, void *))sound_track_load_stream)(track->name, 0);
                wait_for_loader();
                if (track->state < 0) {
                    return;
                }
            }
            if (track->kind != 3) {
                wait_for_loader();
            }
            if (track->state < 0) {
                return;
            }
            fn_8028566C(reverb_hi_aux);
            variant = (*(MusicRequest *)&music_request_current).entries[(*(MusicRequest *)&music_request_current).position].variant;
            offset = *(u16 *)((u8 *)HOST(track->table) + 6 + variant * 2) << 2;
            if (offset < 0x100) {
                (*(MusicRequest *)&music_request_current).count = 0;
                return;
            }
            handle = ((u32 (*)(u16, u16, void *, void *, u8))fn_8027BF0C)(track->group, track->song + variant, (u8 *)HOST(track->table) + offset, 0, 0);
            music_sequence_handle = handle;
            if (handle != 0xFFFFFFFF) {
                ((void (*)(u8, u16, u32, u8))fn_8026DCE4)(track->level, 0, handle, 0);
                if (++(*(MusicRequest *)&music_request_current).position >= (*(MusicRequest *)&music_request_current).count) {
                    if ((*(MusicRequest *)&music_request_current).count == 1) {
                        (*(MusicRequest *)&music_request_current).position = 0;
                    } else {
                        (*(MusicRequest *)&music_request_current).position = 1;
                    }
                }
            }
        }
    }

    slot = sound_effect_slots;
    for (i = 0; i < 6; i++, slot++) {
        if (slot->state == 0 && slot->sequence != 0xFFFFFFFF && fn_8026DB6C(slot->sequence) == 0) {
            if (slot->sequence != music_sequence_handle) {
                fn_8026DBD4(slot->sequence);
            }
            slot->sequence = 0xFFFFFFFF;
            slot->age = 10000;
        }
    }

    sound_effect_last_this_frame = 0;
    if ((*(s32 *)&audio_stream_fade_frames) > 0) {
        (*(s32 *)&audio_stream_fade_frames)--;
        handle = audio_stream_channel_handles[(*(s32 *)&audio_stream_fade_channel)];
        if (handle != 0xFFFFFFFF) {
            fade_slot(handle, (*(s32 *)&audio_stream_fade_frames) * 120 / 32);
            if ((*(s32 *)&audio_stream_fade_frames) == 0) {
                index = (*(s32 *)&audio_stream_fade_channel);
                stop_slot(&audio_stream_channel_handles[index]);
                ((AudioStreamRequest *)&audio_stream_requests)[index].channels[0].file_name = 0;
            }
        }
    }
}

/* --- 0x80218D80: empty stub --- */

/* Empty stub. script_cmd_dispatch_bpms_bsms calls it with a path and a 'BPMS'/'BSMS' type, so that
 * resource dispatch does nothing in retail. */
void sound_manager_empty_stub(void) {
}
