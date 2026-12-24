/*
 * audio_stream: audio streamed from disc (the /sound files).
 *
 * The pool audio_stream_pool holds four stream slots, used in stereo pairs.
 * audio_stream_request requests a stream: it fills one of the two request records
 * (audio_stream_requests) and returns the handle 0x10 or 0x11; audio_stream_open_paired opens the pair
 * of slots and starts the first disc read. audio_stream_dvd_callback is the disc read's
 * callback and audio_stream_transfer_callback the transfer's, and audio_stream_refill_half refills the half of
 * the buffer that has just played. audio_stream_request_by_name, audio_stream_start_request and audio_stream_stop_request are
 * the game's front end: request /sound/<name>, start it, stop it (the current
 * request's handle is audio_stream_current_handle). The slot and pool records are still declared
 * by each function that uses them.
 */

#include "guest.h"
#include "sound_records.h"

typedef signed short s16;

typedef signed int s32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long uptr;

typedef struct AudioStreamRequestHeader {
    u8 pad_00[4];
    u32 offset_04;
    u32 field_08;
    u8 pad_0C[0x10];
    u8 data_1C[0x20];
    u8 pad_3C[0x24];
} AudioStreamRequestHeader;

typedef struct AudioStreamRequestHeaders {
    AudioStreamRequestHeader halves_00[2];
} AudioStreamRequestHeaders;

typedef struct AudioEntry {
    u8 bytes[0x80];
} AudioEntry;

_Static_assert(sizeof(AudioStreamRequestHeader) == 0x60, "header half is 0x60 bytes");
_Static_assert(sizeof(AudioStreamRequestHeaders) == 0xC0, "headers are 0xC0 bytes");
_Static_assert(sizeof(AudioEntry) == 0x80, "stream pool slot keeps its retail size");

extern char audio_stream_right_names[2][0x20];
extern char audio_stream_left_names[2][0x20];
extern u8 audio_stream_requests[];
extern AudioStreamRequestHeaders audio_stream_dsp_headers[2];
extern AudioStreamPool audio_stream_pool;
extern unsigned char music_request_current[];
extern u32 audio_stream_current_handle;
extern u32 audio_stream_fade_channel;
extern u32 audio_stream_fade_frames;
extern u32 audio_stream_channel_next;
extern u32 audio_stream_channel_handles;
extern void *sound_track_loading;

extern int DVDGetDriveStatus(void);
extern u32 OSDisableInterrupts(void);
extern void OSRestoreInterrupts(u32 enabled);
extern s32 disc_error_show_until_recovered(void);
extern s32 disc_error_message_for_status(void);
extern void system_poll_reset_and_disc(s32 reset);
extern void sound_handle_fade_volume(u32 object, int value_wide, void *mode_wide);
extern void sound_request_stop_by_id(unsigned int handle);
extern void *sound_effect_play(int, int, int);
extern void sound_track_load_stream(void* name, int buffer);
extern int sound_bank_complete_load(void);
extern s32 fn_8023A818(char *path, void *file_info);
extern int fn_8023A8E0(void *block);
extern void fn_8023AB88(void *file_info, void *address, u32 length, u32 offset, void (*callback)(void), s32 priority);
extern s32 fn_8023CD10(void *file_info);
extern char *fn_8025F0B0(char *dst, const char *src);
extern u8 *fn_8025F120(u8 *dst, const u8 *src);
extern void fn_8026EEB0(u32 stream_id, u32 first_offset, u32 first_length, u32 second_offset, u32 second_length);
extern void fn_8026F7D8(u32 stream_id, void *values);
extern void fn_8026FED4(u32 handle, u8 first, u8 second, s32 arg3, s32 arg4, s32 arg5);
extern void fn_80270430(u32 stream_id, int value);
extern u32 fn_8027116C(u32 stream_id);
extern void fn_802717C4(u32 handle);
extern void *memcpy(void *dst, const void *src, u32 size);
extern void *memset(void *destination, int value, u32 size);

u32 audio_stream_request(u32 mode, u32 kind, u32 rate, u32 channels, u32 unused4, u32 unused5, u32 unused6, char *name);
u32 audio_stream_request_mode1(u32 kind, u32 rate, u32 channels, u32 unused3, u32 unused4, u32 unused5, const char *path, u32 size);
void *audio_stream_request_mode1_large(u32 kind, u32 rate, u32 channels, u32 unused3, u32 unused4, u32 unused5, const char *path);
int audio_stream_always_ready(void);
void audio_stream_start_by_handle(u32 state);
void audio_stream_dvd_callback(s32 result, void *file_info);
u32 audio_stream_transfer_callback(u32 unused0, u32 position, u32 unused2, u32 length, u32 user);
void audio_stream_refill_half(void *stream);
u32 audio_stream_open_paired(void *owner_a, void *owner_b, int kind_wide);
int audio_stream_configure_slot(void *entry, void *owner, int first_wide, int second_wide);
s32 audio_stream_claim_slot(AudioStream **out);
int sound_track_none_loading(void *unused_argument);
void sound_track_start_loading(void* path);
void sound_track_wait_loads(void);
void audio_stream_stop_request(void *fade_time);
void audio_stream_start_request(void);
void audio_stream_request_by_name(u32 mode, u8 *suffix);
void sound_handle_stop(unsigned int handle);
void *sound_effect_play_kind15(int effect, int sequence);

/* --- 0x802159E0: stream request --- */

/*
 * Departure from the decomp: the stream pool
 * and the stream records keep their retail layout, so the right_stream/left_stream/
 * channel slots and the channel file_name slots hold guest addresses (guest.h) and
 * musyx_handle is the u32 MusyX stream id it always was, instead of pointers that would
 * move every later field on a 64-bit host. The sound manager's state is one retail
 * block that other units read at retail offsets (config/data_layouts.json,
 * audio_stream_requests and audio_stream_pool).
 * Each 0x60-byte header is a DSPADPCM header, big-endian on the disc: the unit reads
 * its nibble count (+0x04, halved into the channel's data length), its sample rate
 * (+0x08, the channel's frequency, which audio_stream_dvd_callback passes to sndStreamFrq) and its
 * eight coefficient pairs (+0x1C, which audio_stream_dvd_callback passes to
 * sndStreamADPCMParameter); the data follows at +0x60. Read natively on a
 * little-endian host, the rate came out 0 and the stream never advanced. The header
 * is put into host order in place as it arrives (plan section 5.3, "Byte order of
 * disc data"): u32 words at +0x00..+0x18 (two u16 at +0x0C), u16 words from +0x1C.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Alternates between the two stream channels (audio_stream_channel_next). It first stops the
 * channel's previous stream and its partners under the pool's nested interrupt lock
 * and resets the channel key, then builds the _L/_R .dsp names from the request name,
 * reads the 0x60-byte header of each file and fills the channel record (name, header
 * fields, half-buffer offset, size 0x60). Returns the channel + 0x10, or 0 when a file
 * does not open.
 */

__declspec(section ".sdata2") extern const char audio_left_channel_suffix[];
__declspec(section ".sdata2") extern const char audio_right_channel_suffix[];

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

static inline void load_half(void *file_info, void *address)
{
    fn_8023AB88(file_info, address, 0x60, 0, 0, 2);
    while (fn_8023CD10(file_info) != 0) {
        system_poll_reset_and_disc(0);
        if (disc_error_message_for_status() != -1) {
            disc_error_show_until_recovered();
        }
    }
    fn_8023A8E0(file_info);
}

/* A DSPADPCM header, big-endian as read from the disc, into host order. */
static inline void header_to_host(AudioStreamRequestHeader *header)
{
    u8 *bytes = (u8 *)header;
    u32 offset;

    for (offset = 0; offset < 0x1C; offset += 4) {
        if (offset == 0x0C) {
            u16 flag = (u16)((bytes[0x0C] << 8) | bytes[0x0D]);
            u16 format = (u16)((bytes[0x0E] << 8) | bytes[0x0F]);
            memcpy(bytes + 0x0C, &flag, 2);
            memcpy(bytes + 0x0E, &format, 2);
        } else {
            u32 word = ((u32)bytes[offset] << 24) | ((u32)bytes[offset + 1] << 16) |
                       ((u32)bytes[offset + 2] << 8) | bytes[offset + 3];
            memcpy(bytes + offset, &word, 4);
        }
    }
    for (offset = 0x1C; offset < sizeof(*header); offset += 2) {
        u16 half = (u16)((bytes[offset] << 8) | bytes[offset + 1]);
        memcpy(bytes + offset, &half, 2);
    }
}

static inline void stop_previous(s32 index)
{
    u32 found;
    AudioStream *stream;
    u32 id;
    u32 *slot = &((u32 *)&audio_stream_channel_handles)[index];

    id = *slot;
    if (id != 0xFFFFFFFF) {
        lock_pool(&audio_stream_pool);
        found = find_stream(id);
        if (found != 0xFFFFFFFF) {
            stream = &audio_stream_pool.streams[found];
            stop_stream(stream);
            stream = (AudioStream *)HOST(audio_stream_pool.streams[found].right_stream);
            if (stream != 0) {
                stop_stream(stream);
            }
            stream = (AudioStream *)HOST(audio_stream_pool.streams[found].left_stream);
            if (stream != 0) {
                stop_stream(stream);
            }
        }
        unlock_pool(&audio_stream_pool);
        *slot = 0xFFFFFFFF;
    }
}

static inline u32 load_streams(s32 index)
{
    AudioStreamRequest *record;
    AudioStreamRequestHeaders *header;
    u8 file_info[0x48];

    record = &((AudioStreamRequest *)&audio_stream_requests)[index];
    record->channels[0].file_name = 0;
    if (fn_8023A818(audio_stream_left_names[index], file_info) == 0) {
        return 0;
    }
    header = &audio_stream_dsp_headers[index];
    load_half(file_info, header);
    header_to_host(&header->halves_00[0]);
    if (fn_8023A818(audio_stream_right_names[index], file_info) == 0) {
        return 0;
    }
    load_half(file_info, &header->halves_00[1]);
    header_to_host(&header->halves_00[1]);
    memcpy(record->channels[0].data_10, header->halves_00[0].data_1C, 0x20);
    record->channels[0].file_name = GUEST(audio_stream_left_names[index]);
    ((AudioStreamRequest *)&audio_stream_requests)[index].channels[0].field_04 = (s16)audio_stream_dsp_headers[index].halves_00[0].field_08;
    ((AudioStreamRequest *)&audio_stream_requests)[index].channels[0].data_length = (audio_stream_dsp_headers[index].halves_00[0].offset_04 >> 1) & ~0x1F;
    ((AudioStreamRequest *)&audio_stream_requests)[index].channels[0].data_offset = 0x60;
    memcpy(record->channels[1].data_10, header->halves_00[1].data_1C, 0x20);
    ((AudioStreamRequest *)&audio_stream_requests)[index].channels[1].file_name = GUEST(audio_stream_right_names[index]);
    ((AudioStreamRequest *)&audio_stream_requests)[index].channels[1].field_04 = (s16)audio_stream_dsp_headers[index].halves_00[1].field_08;
    ((AudioStreamRequest *)&audio_stream_requests)[index].channels[1].data_length = (audio_stream_dsp_headers[index].halves_00[1].offset_04 >> 1) & ~0x1F;
    ((AudioStreamRequest *)&audio_stream_requests)[index].channels[1].data_offset = 0x60;
    return index + 0x10;
}

/*
 * audio_stream_request: requests an audio stream (a stereo .dsp pair).
 *
 * Game: starts a streamed song or sound on the next of the two stream channels: stops that
 *   channel's previous stream, builds the _L/_R .dsp names from the request name and reads
 *   each file's DSPADPCM header.
 * In: mode, kind, rate, channels and three more words (not read here); name, the stream's name (the part before '.'
 *   is used). Reads the stream pool and audio_stream_channel_next (the channel to use, toggled).
 * Out: the channel + 0x10, or 0 when a file does not open.
 * Side effects: stops streams under the pool's interrupt lock, resets the channel key,
 *   fills the channel record (name, length, rate, coefficients, size 0x60), converts each
 *   header to host order.
 * Confirmed: in runs, the sound manager passing the stream's path through a 32-bit integer
 *   crashed here (the development notes "Integer types truncate host addresses"), and
 *   headers read natively gave rate 0, so the stream never advanced (header comment).
 */
u32 audio_stream_request(u32 mode, u32 kind, u32 rate, u32 channels, u32 unused4, u32 unused5, u32 unused6,
                char *name)
{
    s32 index;
    s32 count;
    char *out_right;
    char *out_left;
    char c;
    char *src;

    index = audio_stream_channel_next;
    audio_stream_channel_next = index ^ 1;
    stop_previous(index);
    count = 0;
    out_left = audio_stream_left_names[index];
    out_right = audio_stream_right_names[index];
    src = name;
    while ((c = *src) != 0 && c != '.') {
        *out_left++ = c;
        count++;
        *out_right++ = *src++;
    }
    audio_stream_left_names[index][count - 1] = 0;
    audio_stream_right_names[index][count - 1] = 0;
    fn_8025F0B0(audio_stream_left_names[index], audio_left_channel_suffix);
    fn_8025F0B0(audio_stream_right_names[index], audio_right_channel_suffix);
    return load_streams(index);
}

/* --- 0x80215EA0: request an audio stream in mode 1 --- */

/*
 * Departure from the decomp: the
 * file path is a pointer. Retail takes every argument as a u32 and passes them on to
 * audio_stream_request, which reads the path as `char *`; on a 64-bit host the u32 truncates
 * it. Port rule: preserve retail ABI and data assumptions (see
 * the development notes).
 *
 * Calls audio_stream_request with mode 1 and its own arguments. The last argument (the buffer
 * size its callers pass) goes past what audio_stream_request reads, on the console as here.
 */

u32 audio_stream_request_mode1(u32 kind, u32 rate, u32 channels, u32 unused3, u32 unused4, u32 unused5, const char *path, u32 size)
{
    (void)size;
    return audio_stream_request(1, kind, rate, channels, unused3, unused4, unused5, (char *)path);
}

/* --- 0x80215F14: request an audio stream in mode 1, with a 0x8000-byte buffer --- */

/*
 * Departure from the decomp: the file path is a pointer. Retail takes every argument as a
 * u32 and passes them on to audio_stream_request, which reads the path as `char *`; on a 64-bit
 * host the u32 truncates it (battle_voice_open_stream's voice streams crashed in audio_stream_request on the
 * cut stack address). The handle audio_stream_request returns is its channel + 0x10, a u32;
 * it is widened here explicitly, since ship_pcm_stream_prepare and ending_credits declare the
 * result `void *` and battle_voice_open_stream a u32. As audio_stream_request_mode1. porting rules: "ABI and data
 * assumptions to preserve now".
 *
 * Calls audio_stream_request with mode 1 and its own arguments. The last argument (0x8000, the
 * buffer size) goes past what audio_stream_request reads, on the console as here.
 */

void *audio_stream_request_mode1_large(u32 kind, u32 rate, u32 channels, u32 unused3, u32 unused4, u32 unused5, const char *path)
{
    return (void *)(uptr)audio_stream_request(1, kind, rate, channels, unused3, unused4, unused5, (char *)path);
}

/* --- 0x80215F8C: always-ready stub --- */

/* Resource-ready query stub: always reports ready (1). Callers such as the credits
 * task ending_credits therefore never wait on it. */
int audio_stream_always_ready(void) {
    return 1;
}

/* --- 0x80215F94: start a loaded stream by its handle --- */

void audio_stream_start_by_handle(u32 state) {
    if (state == 0x10 || state == 0x11) {
        u32 index = state - 0x10;
        u32 *slots = &audio_stream_channel_handles;
        u8 *entry;
        u32 *slot = &slots[index];

        if (*slot == (u32)-1) {
            entry = audio_stream_requests + (index * 0x60);

            if (*(u32 *)entry != 0) {
                *slot = audio_stream_open_paired(entry, entry + 0x30, 0x78);
                audio_stream_fade_frames = 0;
                *(u32 *)entry = 0;
            }
        }
    }
}

/* --- 0x80216030: DVD read callback of a sound stream slot --- */

/*
 * Departure from the decomp: the stream pool keeps its retail layout, so the slot's right_stream and left_stream
 * links and its channel record pointer are read as guest addresses (guest.h) instead
 * of through 8-byte pointer loads, which on a 64-bit host would read the neighbouring
 * field too; the stream handle at +0x54 is passed to sndStreamDeactivate as the u32
 * it is, and sndStreamActivate's result is read as a u32, as both are defined.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Finds the pool slot whose file info at +0x18 is the callback's and clears its
 * pending flag at +0x78. A pending release (+0x7C) closes the file and frees the
 * slot. When the command block is idle, a slot in state 2 waits (state 3) until each
 * linked partner has also loaded, then starts the partners and itself (mix, sample
 * rate, ADPCM info, first half-buffer, sndStreamActivate) and refills each through
 * audio_stream_refill_half, unlinking a slot that fails to start; a slot in state 4 reports the
 * half just filled to the stream. Any other block status deactivates and closes the
 * slot and unlinks it from its partners. The DVD bridge (src/sdk/dvd.c) passes
 * the slot's own file info pointer back, so the +0x18 match holds on the host.
 */

void audio_stream_dvd_callback(s32 result, void *file_info)
{
    AudioEntry *base = ((AudioEntry *)&audio_stream_pool);
    u8 *entry;
    u32 index = 0;

    for (index = 0; index < 4; ++index) {
        if (base->bytes + 0x18 == file_info)
            goto found;
        ++base;
    }
    index = 4;

found:

    entry = (u8 *)((AudioEntry *)&audio_stream_pool) + index * 0x80;
    *(u32 *)(entry + 0x78) = 0;

    if (*(s32 *)(entry + 0x7C) != 0) {
        *(s32 *)(entry + 0x7C) = 0;
        fn_8023A8E0(entry + 0x18);
        entry[0] = 0;
    } else if (fn_8023CD10(file_info) == 0) {
        switch (entry[0]) {
        case 2:
        {
            u8 *stream = HOST(*(GuestPtr *)(entry + 8));
            s32 keep;
            if (stream != 0) {
                if (stream[0] != 3) {
                    entry[0] = 3;
                    break;
                }
                fn_8026FED4(*(u32 *)(stream + 0x54), stream[0x14],
                            stream[0x15], 0, 0, 0);
                fn_80270430(*(u32 *)(stream + 0x54),
                            *(unsigned short *)((u8 *)HOST(*(GuestPtr *)(stream + 0x10)) + 0x4));
                fn_8026F7D8(*(u32 *)(stream + 0x54),
                            (u8 *)HOST(*(GuestPtr *)(stream + 0x10)) + 0x10);
                fn_8026EEB0(*(u32 *)(stream + 0x54), 0,
                            *(u32 *)(stream + 0x68) >> 1, 0, 0);
                if (fn_8027116C(*(u32 *)(stream + 0x54)) != 0) {
                    stream[0] = 4;
                    audio_stream_refill_half(stream);
                    keep = 1;
                } else {
                    stream[0] = 0;
                    fn_8023A8E0(stream + 0x18);
                    keep = 0;
                }
                if (keep == 0) {
                    *(u32 *)(entry + 8) = 0;
                }
            }
        }
        /* fall through */
        {
            u8 *stream = HOST(*(GuestPtr *)(entry + 0xC));
            s32 keep;
            if (stream != 0) {
                if (stream[0] != 3) {
                    entry[0] = 3;
                    break;
                }
                fn_8026FED4(*(u32 *)(stream + 0x54), stream[0x14],
                            stream[0x15], 0, 0, 0);
                fn_80270430(*(u32 *)(stream + 0x54),
                            *(unsigned short *)((u8 *)HOST(*(GuestPtr *)(stream + 0x10)) + 0x4));
                fn_8026F7D8(*(u32 *)(stream + 0x54),
                            (u8 *)HOST(*(GuestPtr *)(stream + 0x10)) + 0x10);
                fn_8026EEB0(*(u32 *)(stream + 0x54), 0,
                            *(u32 *)(stream + 0x68) >> 1, 0, 0);
                if (fn_8027116C(*(u32 *)(stream + 0x54)) != 0) {
                    stream[0] = 4;
                    audio_stream_refill_half(stream);
                    keep = 1;
                } else {
                    stream[0] = 0;
                    fn_8023A8E0(stream + 0x18);
                    keep = 0;
                }
                if (keep == 0) {
                    *(u32 *)(entry + 0xC) = 0;
                }
            }
        }
        {
            s32 keep;
            fn_8026FED4(*(u32 *)(entry + 0x54), entry[0x14], entry[0x15], 0, 0, 0);
            fn_80270430(*(u32 *)(entry + 0x54),
                        *(unsigned short *)((u8 *)HOST(*(GuestPtr *)(entry + 0x10)) + 0x4));
            fn_8026F7D8(*(u32 *)(entry + 0x54),
                        (u8 *)HOST(*(GuestPtr *)(entry + 0x10)) + 0x10);
            fn_8026EEB0(*(u32 *)(entry + 0x54), 0,
                        *(u32 *)(entry + 0x68) >> 1, 0, 0);
            if (fn_8027116C(*(u32 *)(entry + 0x54)) != 0) {
                entry[0] = 4;
                audio_stream_refill_half(entry);
                keep = 1;
            } else {
                entry[0] = 0;
                fn_8023A8E0(entry + 0x18);
                keep = 0;
            }
            if (keep == 0) {
                if (*(GuestPtr *)(entry + 8) != 0) {
                    *(u32 *)((u8 *)HOST(*(GuestPtr *)(entry + 8)) + 0xC) = 0;
                }
                if (*(GuestPtr *)(entry + 0xC) != 0) {
                    *(u32 *)((u8 *)HOST(*(GuestPtr *)(entry + 0xC)) + 8) = 0;
                }
            }
            break;
        }
        case 4:
            fn_8026EEB0(*(u32 *)(entry + 0x54),
                         entry[0x6C] != 0 ? 0 : *(u32 *)(entry + 0x68) >> 1,
                         *(u32 *)(entry + 0x68) >> 1, 0, 0);
            break;
        }
    } else {
        if (entry[0] == 4) {
            fn_802717C4(*(u32 *)(entry + 0x54));
        }
        fn_8023A8E0(entry + 0x18);
        entry[0] = 0;
        if (*(GuestPtr *)(entry + 8) != 0) {
            *(u32 *)((u8 *)HOST(*(GuestPtr *)(entry + 8)) + 0xC) = 0;
        }
        if (*(GuestPtr *)(entry + 0xC) != 0) {
            *(u32 *)((u8 *)HOST(*(GuestPtr *)(entry + 0xC)) + 8) = 0;
        }
    }
}

/* --- 0x802163FC: stream slot transfer callback --- */

/*
 * Departure from the decomp: the stream
 * pool keeps its retail layout, so the right_stream/left_stream/channel slots hold
 * guest addresses (guest.h) and musyx_handle is the u32 MusyX stream id it always was,
 * instead of pointers that would move every later field on a 64-bit host. The sound
 * manager's state is one retail block that other units read at retail offsets
 * (config/data_layouts.json, audio_stream_pool). MusyX calls this with its u32 user word,
 * which audio_system_start sets to the stream slot: the parameter is that u32, a guest
 * address, where retail declares a pointer that a 64-bit host would truncate.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * MusyX's update callback for a stream slot. Once the slot's DVD transfer has ended
 * (status not 0, 1 or 2) it stops the slot and its partners under the pool's nested
 * interrupt lock and returns 0. A slot already marked stopped is finalised (closed
 * and freed, or flagged for release while a read is pending) and returns 0. Otherwise
 * it returns 0 until position + length reaches half the sample count, then refills
 * the other half through audio_stream_refill_half and returns half the sample count.
 */

static inline void audio_stream_transfer_callback_lock_pool(AudioStreamPool *pool)
{
    if (pool->lock_depth++ == 0) {
        (*(AudioStreamPool *)&audio_stream_pool).saved_interrupts = OSDisableInterrupts();
    }
}

static inline void audio_stream_transfer_callback_unlock_pool(AudioStreamPool *pool)
{
    if (pool->lock_depth != 0) {
        if (--pool->lock_depth == 0) {
            OSRestoreInterrupts((*(AudioStreamPool *)&audio_stream_pool).saved_interrupts);
        }
    }
}

static inline void audio_stream_transfer_callback_stop_stream(AudioStream *stream)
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

u32 audio_stream_transfer_callback(u32 unused0, u32 position, u32 unused2, u32 length, u32 user)
{
    AudioStream *stream = (AudioStream *)HOST(user);
    s32 status;
    u32 found;
    AudioStream *slot;

    status = fn_8023CD10(stream->file_info);
    if (status != 0 && status != 1 && status != 2) {
        /* The transfer is over: the length argument is reused for the
         * stream id while the slot pool is locked. */
        length = stream->id;
        audio_stream_transfer_callback_lock_pool(&(*(AudioStreamPool *)&audio_stream_pool));
        found = find_stream(length);
        if (found != 0xFFFFFFFF) {
            slot = &(*(AudioStreamPool *)&audio_stream_pool).streams[found];
            audio_stream_transfer_callback_stop_stream(slot);
            if ((*(AudioStreamPool *)&audio_stream_pool).streams[found].right_stream != 0) {
                audio_stream_transfer_callback_stop_stream((AudioStream *)HOST((*(AudioStreamPool *)&audio_stream_pool).streams[found].right_stream));
            }
            if ((*(AudioStreamPool *)&audio_stream_pool).streams[found].left_stream != 0) {
                audio_stream_transfer_callback_stop_stream((AudioStream *)HOST((*(AudioStreamPool *)&audio_stream_pool).streams[found].left_stream));
            }
        }
        audio_stream_transfer_callback_unlock_pool(&(*(AudioStreamPool *)&audio_stream_pool));
        return 0;
    }
    if (stream->stopped != 0) {
        fn_802717C4(stream->musyx_handle);
        if (stream->read_pending == 0) {
            fn_8023A8E0(stream->file_info);
            stream->state = 0;
        } else {
            stream->release_pending = 1;
        }
        return 0;
    }
    if (position + length < stream->buffer_samples >> 1) {
        return 0;
    }
    audio_stream_refill_half(stream);
    return stream->buffer_samples >> 1;
}

/* --- 0x80216744: refill the next half buffer of a stream slot --- */

/*
 * Departure from the decomp: the slot keeps its retail layout in the sound manager's block, so the owner
 * (+0x10) and buffer (+0x60) slots hold guest addresses (guest.h) and the MusyX
 * stream id (+0x54) is read as a u32. Retail reads them as 4-byte pointers.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Picks the half buffer after the one playing, clears what the file no longer fills
 * (and tells MusyX where the data ends), then either reads the next part of the file
 * into it with audio_stream_dvd_callback as the completion, or, at the end, stops the stream and
 * closes the file once no read is pending. Flips the half each call.
 */

void audio_stream_refill_half(void *stream)
{
    u8 *entry = (u8 *)stream;
    u8 *buffer;
    u32 half_size = *(u32 *)(entry + 0x64) >> 1;
    u32 size = half_size;

    if (entry[0x6C] != 0) {
        buffer = (u8 *)HOST(*(GuestPtr *)(entry + 0x60)) + size;
    } else {
        buffer = (u8 *)HOST(*(GuestPtr *)(entry + 0x60));
    }

    if (*(u32 *)(entry + 0x58) + half_size > *(u32 *)(entry + 0x5C)) {
        if (*(u32 *)(entry + 0x5C) > *(u32 *)(entry + 0x58)) {
            half_size = *(u32 *)(entry + 0x5C) - *(u32 *)(entry + 0x58);
            memset(buffer + half_size, 0,
                   (*(u32 *)(entry + 0x64) >> 1) - half_size);
        } else {
            memset(buffer, 0, *(u32 *)(entry + 0x64) >> 1);
            fn_8026EEB0(*(u32 *)(entry + 0x54), entry[0x6C] != 0 ?
                        *(u32 *)(entry + 0x68) >> 1 : 0,
                        *(u32 *)(entry + 0x68) >> 1, 0, 0);
            half_size = 0;
        }
    }

    if (half_size != 0) {
        if (fn_8023CD10(entry + 0x18) == 0) {
            fn_8023AB88(entry + 0x18, buffer, half_size,
                        *(u32 *)((u8 *)HOST(*(GuestPtr *)(entry + 0x10)) + 8) +
                            *(u32 *)(entry + 0x58),
                        audio_stream_dvd_callback, 2);
            *(u32 *)(entry + 0x78) = 1;
            *(u32 *)(entry + 0x58) += half_size;
        }
    } else if (*(s32 *)(entry + 0x70) != 0) {
        *(s32 *)(entry + 0x70) = 0;
    } else {
        fn_802717C4(*(u32 *)(entry + 0x54));
        if (*(s32 *)(entry + 0x78) == 0) {
            fn_8023A8E0(entry + 0x18);
            *(u8 *)entry = 0;
        } else {
            *(u32 *)(entry + 0x7C) = 1;
        }
    }

    entry[0x6C] ^= 1;
}

/* --- 0x802168CC: paired audio stream open --- */

/*
 * Departure from the decomp: the stream pool
 * and the stream records keep their retail layout, so the right_stream/left_stream/
 * channel/buffer slots and the owner record's file_name hold guest addresses
 * (guest.h) instead of pointers that would move every later field on a 64-bit host.
 * The sound manager's state is one retail block that other units read at retail
 * offsets (config/data_layouts.json, audio_stream_requests and audio_stream_pool).
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Opens a stereo pair of streamed-audio slots. A drive status other than 0 or 1
 * returns -1 at once. Under the pool's nested interrupt lock it allocates two slots
 * (on a second failure the first is freed and -1 returned), links them as partners
 * and configures each from its owner record (audio_stream_configure_slot, channel 0 and 0x7F); then,
 * with the lock released, opens both owners' files and starts the first half-buffer
 * read of each with audio_stream_dvd_callback as the callback. Returns the first slot's id.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline void audio_stream_open_paired_lock_pool(AudioStreamPool *pool) {
    if (pool->lock_depth++ == 0) {
        (*(AudioStreamPool *)&audio_stream_pool).saved_interrupts = OSDisableInterrupts();
    }
}

static inline void audio_stream_open_paired_unlock_pool(AudioStreamPool *pool) {
    if (pool->lock_depth != 0) {
        if (--pool->lock_depth == 0) {
            OSRestoreInterrupts((*(AudioStreamPool *)&audio_stream_pool).saved_interrupts);
        }
    }
}

static inline void start_stream_pair(AudioStream **first_slot, AudioStream **second_slot,
                                     void *owner_a, void *owner_b, int kind_wide) {
    u8 kind = (u8)kind_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 length_a;
    u32 length_b;

    (*first_slot)->right_stream = GUEST(*second_slot);
    (*second_slot)->left_stream = GUEST(*first_slot);
    length_a = ((u32 (*)(AudioStream *, void *, u8, u8))audio_stream_configure_slot)(*first_slot, owner_a, kind, 0);
    length_b = ((u32 (*)(AudioStream *, void *, u8, u8))audio_stream_configure_slot)(*second_slot, owner_b, kind, 0x7F);
    audio_stream_open_paired_unlock_pool(&(*(AudioStreamPool *)&audio_stream_pool));
    fn_8023A818(HOST(((AudioStreamChannel *)HOST((*first_slot)->channel))->file_name),
                (*first_slot)->file_info);
    fn_8023A818(HOST(((AudioStreamChannel *)HOST((*second_slot)->channel))->file_name),
                (*second_slot)->file_info);
    fn_8023AB88((*first_slot)->file_info, HOST((*first_slot)->buffer), length_a,
                ((AudioStreamChannel *)HOST((*first_slot)->channel))->data_offset, audio_stream_dvd_callback, 2);
    fn_8023AB88((*second_slot)->file_info, HOST((*second_slot)->buffer), length_b,
                ((AudioStreamChannel *)HOST((*second_slot)->channel))->data_offset, audio_stream_dvd_callback, 2);
}

u32 audio_stream_open_paired(void *owner_a, void *owner_b, int kind_wide) {
    u8 kind = (u8)kind_wide; /* skies: narrowed on entry, as on PowerPC */
    AudioStream *second;
    AudioStream *first;
    u32 id;
    int status;

    status = DVDGetDriveStatus();
    if (status != 0 && status != 1) {
        return 0xFFFFFFFFU;
    }

    audio_stream_open_paired_lock_pool(&(*(AudioStreamPool *)&audio_stream_pool));
    id = audio_stream_claim_slot(&first);
    if (id != 0xFFFFFFFFU) {
        if (audio_stream_claim_slot(&second) != 0xFFFFFFFFU) {
            start_stream_pair(&first, &second, owner_a, owner_b, kind);
            return id;
        }
        id = 0xFFFFFFFFU;
        first->state = 0;
    }
    audio_stream_open_paired_unlock_pool(&(*(AudioStreamPool *)&audio_stream_pool));
    return id;
}

/* --- 0x80216A9C: configure a stream slot from its owner record --- */

/*
 * Departure from the decomp: the slot keeps its retail layout in the sound manager's block, so the
 * owner (+0x10) and buffer (+0x60) slots hold guest addresses (guest.h) and the
 * MusyX stream id (+0x54) is read as a u32. Retail reads and writes them as 4-byte
 * pointers. Port rule: preserve retail ABI and data assumptions (see
 * the development notes).
 *
 * Records the owner and the two channel bytes, resets the transfer flags, sizes the
 * half buffers (0x6280 bytes, 0xE samples per 8 bytes), clears the tail of the first
 * half when the file is shorter than it, marks the slot active and starts the MusyX
 * stream. Returns the bytes the first read transfers.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

int audio_stream_configure_slot(void *entry, void *owner, int first_wide, int second_wide)
{
    u8 first = (u8)first_wide; u8 second = (u8)second_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 *bytes = (u8 *)entry;
    u32 half_size;
    u32 available;

    *(GuestPtr *)(bytes + 0x10) = GUEST(owner);
    bytes[0x14] = first;
    bytes[0x15] = second;
    *(u32 *)(bytes + 0x70) = 1;
    *(u32 *)(bytes + 0x74) = 0;
    *(u32 *)(bytes + 0x7C) = 0;
    *(u32 *)(bytes + 0x78) = 1;
    bytes[0x6C] = 1;

    *(u32 *)(bytes + 0x64) = 0x6280;
    *(u32 *)(bytes + 0x68) = (*(u32 *)(bytes + 0x64) >> 3) * 0xE;
    if (*(u32 *)(bytes + 0x64) > 0x6280) {
        *(u32 *)(bytes + 0x64) = 0x6280;
    }

    half_size = *(u32 *)(bytes + 0x64) >> 1;
    *(u32 *)(bytes + 0x58) = half_size;
    *(u32 *)(bytes + 0x5C) = *(u32 *)((u8 *)HOST(*(GuestPtr *)(bytes + 0x10)) + 0x0C);
    if (*(u32 *)(bytes + 0x5C) < half_size) {
        available = *(u32 *)(bytes + 0x5C);
        memset((u8 *)HOST(*(GuestPtr *)(bytes + 0x60)) + *(u32 *)(bytes + 0x5C), 0,
               half_size - *(u32 *)(bytes + 0x5C));
    } else {
        available = half_size;
    }

    bytes[0] = 2;
    fn_8026FED4(*(u32 *)(bytes + 0x54), bytes[0x14], bytes[0x15], 0, 0, 0);
    return (int)available;
}

/* --- 0x80216B88: claim a free stream slot under a new id --- */

s32 audio_stream_claim_slot(AudioStream **out)
{
    s32 i;
    s32 k;
    u32 id;

    for (i = 0; i < 4; i++) {
        if ((*(AudioStreamPool *)&audio_stream_pool).streams[i].state == 0) {
            do {
                id = (*(AudioStreamPool *)&audio_stream_pool).next++;
                if (id == 0xFFFFFFFF) {
                    id = (*(AudioStreamPool *)&audio_stream_pool).next++;
                }
                for (k = 0; k < 4; k++) {
                    if ((*(AudioStreamPool *)&audio_stream_pool).streams[k].state != 0 && (*(AudioStreamPool *)&audio_stream_pool).streams[k].id == id) {
                        break;
                    }
                }
            } while ((u32)k != 4);
            (*(AudioStreamPool *)&audio_stream_pool).streams[i].state = 1;
            (*(AudioStreamPool *)&audio_stream_pool).streams[i].id = id;
            (*(AudioStreamPool *)&audio_stream_pool).streams[i].right_stream = 0;
            (*(AudioStreamPool *)&audio_stream_pool).streams[i].left_stream = 0;
            *out = &(*(AudioStreamPool *)&audio_stream_pool).streams[i];
            return id;
        }
    }
    return -1;
}

/* --- 0x80216CA4: is no sound track loading? --- */

/*
 * Departure from the decomp: the current
 * track sound_track_loading is a host pointer (sound_track_load_stream stores one), so the whole
 * pointer is tested. Retail reads it as a u32, which on a 64-bit host sees only the
 * low half. Port rule: preserve retail ABI and data assumptions (see
 * the development notes).
 *
 * Returns 1 when sound_track_loading is null, else 0 (retail: cntlzw >> 5).
 */

int sound_track_none_loading(void *unused_argument)
{
    (void)unused_argument;
    return sound_track_loading == 0;
}

/* --- 0x80216CB4: start loading a track by name --- */

/* Start loading the named stream track (sound_track_load_stream) without a caller buffer. */
void sound_track_start_loading(void* path) {
    sound_track_load_stream(path, 0);
}

/* --- 0x80216CD8: wait for the pending track loads --- */

/* Drain pending stream loads: pump disc_error_show_until_recovered until sound_bank_complete_load reports no
 * pending loader. The wait has no timeout. */
void sound_track_wait_loads(void) {
    while (sound_bank_complete_load() != 0) {
        if (disc_error_message_for_status() != -1) {
            disc_error_show_until_recovered();
        }
    }
}

/* --- 0x80216D14: stop the current stream request --- */

/* Stop the current stream request audio_stream_current_handle: a loaded-but-unstarted slot
 * (0x10/0x11) is flagged for release, any other handle is faded out over
 * `duration`; the handle is then cleared. */
void audio_stream_stop_request(void *fade_time) {
    u32 state = audio_stream_current_handle;

    if (state != 0) {
        /* audio_stream_request returns slot + 0x10 for a loaded, not yet started stream. */
        if (state == 0x10 || state == 0x11) {
            audio_stream_fade_frames = 0x20;
            audio_stream_fade_channel = state - 0x10;
        } else {
            /* Value -127 fades out; fade_time is the duration. */
            sound_handle_fade_volume(state, -0x7f, fade_time);
            if (state == 1) {
                *(u32 *)(music_request_current + 4) = 0;
            }
        }
    }

    audio_stream_current_handle = 0;
}

/* --- 0x80216D98: start the loaded stream of the current request --- */

/* Start the loaded stream slot named by audio_stream_current_handle (0x10/0x11): open its two
 * channel records as a stereo pair and record the play id. */
void audio_stream_start_request(void) {
    u32 state = audio_stream_current_handle;

    if (state == 0x10 || state == 0x11) {
        u32 index = state - 0x10;
        u32 *slots = &audio_stream_channel_handles;
        u8 *entry;
        u32 *slot = &slots[index];

        /* Only when the slot is not already playing. */
        if (*slot == (u32)-1) {
            entry = audio_stream_requests + (index * 0x60);

            if (*(u32 *)entry != 0) {
                *slot = audio_stream_open_paired(entry, entry + 0x30, 0x78);
                audio_stream_fade_frames = 0;
                *(u32 *)entry = 0;
            }
        }
    }
}

/* --- 0x80216E38: request the stream /sound/<name> --- */

__declspec(section ".sdata2") extern const u8 audio_stream_path_start[];

/* Request the stream "/sound/<suffix>": mode 0 at 22050 Hz, mode 1 at 44100 Hz.
 * The handle (0 or slot + 0x10) is stored in audio_stream_current_handle. */
void audio_stream_request_by_name(u32 mode, u8 *suffix) {
    u8 path[0x48];

    fn_8025F120(path, audio_stream_path_start);
    /* Unbounded strcat into the 0x48-byte buffer (retail). */
    fn_8025F0B0(path, suffix);

    /* 0x5622 = 22050 Hz, 0xAC44 = 44100 Hz; the ninth argument is not read by audio_stream_request. */
    if (mode == 0) {
        audio_stream_current_handle = ((u32 (*)(u32, u32, u32, u32, u32, u32, u32, u8 *, u32))audio_stream_request)(1, 2, 0x5622, 2, 0, 0, 0, path, 0x4000);
    } else if (mode == 1) {
        audio_stream_current_handle = ((u32 (*)(u32, u32, u32, u32, u32, u32, u32, u8 *, u32))audio_stream_request)(1, 2, 0xAC44, 2, 0, 0, 0, path, 0x100000);
    }
}

/* --- 0x80216EFC: stop a sound handle --- */

/* Stop a sound handle through sound_request_stop_by_id. */
void sound_handle_stop(unsigned int handle) {
    sound_request_stop_by_id(handle);
}

/* --- 0x80216F1C: play a sound effect of kind 15 --- */

/*
 * sound_effect_play_kind15: play a sound effect of kind 15.
 *
 * Game: calls sound_effect_play(0xF, first, second) and returns its handle. The ship battle's
 *   party positions use it with two signed bytes.
 * In: two integers.
 * Out: the sound handle.
 * Side effects: as sound_effect_play.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void *sound_effect_play_kind15(int effect, int sequence) {
    return sound_effect_play(0xF, effect, sequence);
}
