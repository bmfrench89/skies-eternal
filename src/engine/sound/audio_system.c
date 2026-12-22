/*
 * audio_system: starting and shutting down the audio system.
 *
 * audio_system_start starts MusyX (with the allocation hooks audio_system_allocate_hook and
 * audio_system_free_hook) and sets up the sound manager's records; audio_system_shutdown shuts it
 * down.
 */

#include "guest.h"
#include "sound_records.h"

typedef signed int s32;

typedef unsigned int u32;
typedef unsigned char u8;
typedef float f32;

typedef struct AudioSystemStartPair {
    void *(*first)(u32 size);
    void (*second)(void *block);
} AudioSystemStartPair;

typedef struct AudioSystemStartReverb {
    u8 pad_000[0x1C4];
    u8 enabled_1C4;
    u8 pad_1C5[3];
    f32 value_1C8;
    f32 value_1CC;
    f32 value_1D0;
    f32 value_1D4;
    f32 value_1D8;
    f32 value_1DC;
} AudioSystemStartReverb;

typedef struct AudioSystemStartChorus {
    u8 pad_00[0x90];
    s32 value_90;
    s32 value_94;
    s32 value_98;
} AudioSystemStartChorus;

_Static_assert(sizeof(AudioSystemStartReverb) == 0x1E0, "reverb keeps its retail size");
_Static_assert(sizeof(AudioSystemStartChorus) == 0x9C, "chorus keeps its retail size");

extern char audio_system_start_path[];
extern u8 audio_stream_right_names[];
extern AudioStreamPool audio_stream_pool;
extern AudioSystemStartChorus chorus_aux;
extern AudioSystemStartReverb reverb_hi_aux;
extern SoundEffectSlot sound_effect_slots[6];
extern SoundTrack sound_tracks[11];
extern u8 aram_alloc_stack[];
extern MusicRequest music_request_pending;
extern MusicRequest music_request_current;
extern int heap_current_index;
extern s32 sound_initialised;
extern int sound_heap;
extern s32 audio_stream_fade_frames;
extern s32 audio_stream_channel_next;
extern s32 audio_stream_channel_handles[2];
extern s32 sound_effect_last_this_frame;
extern s32 music_set_aside_handle;
extern s32 music_sequence_handle;
extern void *sound_track_loading;
extern s32 sound_track_loaded_count;

extern void heap_free(int heap_index, void *allocation);
extern void *heap_allocate_zeroed(s32 heap, u32 size);
extern s32 disc_error_show_until_recovered(void);
extern s32 disc_error_message_for_status(void);
extern void audio_stream_transfer_callback(void);
extern void audio_manager_stream_shutdown(void);
extern void sound_track_load_stream(const char *name, void *buffer);
extern s32 sound_bank_complete_load(void);
extern void fn_80241AB4(s32 mode);
extern void fn_802420F4(void *buffer, u32 size);
extern void fn_80243C04(void);
extern void fn_8026DE58(u32 arg0, u32 arg1, u32 arg2);
extern void fn_8026DFA4(u8 studio, void *aux_a, void *user_a, u8 midi_a, unsigned int sequence_a, void *aux_b, void *user_b, u8 midi_b, unsigned int sequence_b);
extern u32 fn_8026F33C(int priority, void *buffer, u32 samples, u32 frequency, int volume, int pan, int surroundPan, int auxiliaryA, int auxiliaryB, int studio, u32 flags, void (*updateFunction)(void), u32 user, void *adpcmParameters);
extern void fn_80270A98(u32 handle);
extern void fn_8027BA84(void);
extern s32 fn_8028134C(u32 arg0, u32 arg1, u32 arg2, u32 arg3, u32 arg4, u32 arg5);
extern void fn_80281464(void);
extern void fn_802843E8(AudioSystemStartPair *pair);
extern void fn_80285610(void);
extern void fn_802856C4(void *reverb);
extern void fn_80285704(void *record);
extern void fn_80286A04(void);
extern s32 fn_80286CC0(void *chorus);
extern int fn_80286EC0(void **record);

void audio_system_shutdown(void);
void audio_system_start(void);
void audio_system_free_hook(void *block);
void *audio_system_allocate_hook(u32 size);

/* --- 0x80219C84: shut down the audio system --- */

/*
 * Departure from the decomp: the sound
 * manager's block keeps its retail layout, so the stream buffer at +0x60 and the
 * track table at +0x00 are 4-byte guest addresses (guest.h) read back as pointers,
 * and the stream handle at +0x54 is the u32 MusyX stream id, where retail reads
 * each slot as a pointer and a 64-bit host would read 8 bytes.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * When the audio system is up (sound_initialised), it releases the reverb and chorus
 * work areas, clears the auxiliary effect callbacks, shuts down managed playback
 * (audio_manager_stream_shutdown), frees the four MusyX streams and their buffers, pops the group
 * and frees the table of each loaded track, shuts MusyX down and clears the flag.
 */

void audio_system_shutdown(void)
{
    u8 *base = audio_stream_right_names;
    u32 i;
    s32 j;
    u8 *resource;
    u8 *entry;

    if (sound_initialised != 0) {
        fn_80285704(base + 0x590);
        fn_80286EC0((void **)(base + 0x4F4));
        fn_8026DFA4(0, 0, 0, 0xFF, 0, 0, 0, 0xFF, 0);
        audio_manager_stream_shutdown();

        i = 0;
        resource = base + 0x2C0;
        for (; i < 4; i++) {
            fn_80270A98(*(u32 *)(resource + 0x54));
            heap_free(heap_current_index, HOST(*(GuestPtr *)(resource + 0x60)));
            resource += 0x80;
        }

        j = 0;
        entry = base + 0x860;
        for (; j < 11; j++) {
            if (*(s32 *)(entry + 0x10) >= 0) {
                fn_8027BA84();
                heap_free(sound_heap, HOST(*(GuestPtr *)entry));
            }
            entry += 0x3C;
        }

        fn_80281464();
        sound_initialised = 0;
    }
}

/* --- 0x80219D78: start the audio system --- */

/*
 * Departure from the decomp: the stream
 * pool keeps its retail layout, so each stream's buffer slot holds a guest address
 * (guest.h) instead of a pointer, which would move every later field on a 64-bit
 * host, and the stream handed to MusyX as the u32 user word is its guest address.
 * The hook pair is typed as the host pair fn_802843E8 copies, and the heap index
 * heap_current_index is the 4-byte word it is (config/data_layouts.json). fn_8026F33C's
 * 8-bit parameters are declared int, as its widened definition takes them (Decision 0013).
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Starts the audio hardware and MusyX, installs the allocation hooks, sets up the
 * reverb and chorus effects, allocates four 0x6280-byte stream buffers from the
 * current heap and allocates a MusyX stream on each, resets the stream, track and
 * playback-slot state, then loads the first sound file and waits for the loader.
 */

/* Its 8-bit parameters as the widened definition takes them: arm64 macOS packs narrow
   arguments passed on the stack (auxiliaryB, studio), so the types must agree (decision 0013). */

/*
 * audio_system_start: starts the audio system.
 *
 * Game: sound start-up at boot: one ReverbHI (3.5 s) on aux A and one chorus on aux B for
 *   everything (docs/audio.md).
 * In: none.
 * Out: nothing.
 * Side effects: starts the audio hardware and MusyX; installs the allocation hooks; sets up
 *   reverb and chorus; allocates four 0x6280-byte stream buffers and a MusyX stream on each;
 *   resets streams, tracks and slots; loads the first sound file and waits.
 * Confirmed: docs/audio.md; the title stream matches Dolphin's DSP dump (decision 0006,
 *   PR #51). Read from code.
 */
void audio_system_start(void)
{
    AudioSystemStartPair pair = { audio_system_allocate_hook, audio_system_free_hook };
    u32 n;
    s32 i;
    AudioStream *stream;

    fn_802420F4(aram_alloc_stack, 0x20);
    fn_80243C04();
    fn_80241AB4(0);
    fn_802843E8(&pair);
    fn_8028134C(0x40, 0x3C, 4, 1, 0, 0x800000);
    reverb_hi_aux.enabled_1C4 = 0;
    reverb_hi_aux.value_1D0 = 3.5f;
    reverb_hi_aux.value_1D8 = 0.0f;
    reverb_hi_aux.value_1D4 = 0.5f;
    reverb_hi_aux.value_1C8 = 0.5f;
    reverb_hi_aux.value_1DC = 0.0f;
    reverb_hi_aux.value_1CC = 0.8f;
    fn_802856C4(&reverb_hi_aux);
    chorus_aux.value_90 = 0xF;
    chorus_aux.value_94 = 0;
    chorus_aux.value_98 = 0x1F4;
    fn_80286CC0(&chorus_aux);
    fn_8026DFA4(0, fn_80285610, &reverb_hi_aux, 0xFF, 0, fn_80286A04, &chorus_aux, 0xFF, 0);
    fn_8026DE58(0x7F, 0, 0xFF);
    stream = audio_stream_pool.streams;
    for (n = 0; n < 4; n++, stream++) {
        stream->state = 0;
        stream->buffer = GUEST(heap_allocate_zeroed(heap_current_index, 0x6280));
        stream->buffer_size = 0x6280;
        stream->buffer_samples = 0xAC60;
        stream->musyx_handle = fn_8026F33C(0xFF, HOST(stream->buffer), stream->buffer_samples, 0xAC44, 0, 0x40, 0, 0, 0, 0, 0x30001, audio_stream_transfer_callback, GUEST(stream), 0);
    }
    audio_stream_pool.next = 0;
    audio_stream_channel_handles[0] = -1;
    audio_stream_pool.lock_depth = 0;
    audio_stream_channel_handles[1] = -1;
    audio_stream_fade_frames = 0;
    audio_stream_channel_next = 0;
    for (i = 0; i < 11; i++) {
        sound_tracks[i].state = -6;
    }
    sound_track_loaded_count = 0;
    sound_track_loading = 0;
    music_sequence_handle = -1;
    music_set_aside_handle = -1;
    music_request_current.count = 0;
    music_request_pending.count = 0;
    for (i = 0; i < 6; i++) {
        sound_effect_slots[i].sequence = -1;
        sound_effect_slots[i].age = 10000;
    }
    sound_effect_last_this_frame = 0;
    sound_initialised = 1;
    sound_track_load_stream(audio_system_start_path, 0);
    while (sound_bank_complete_load() != 0) {
        if (disc_error_message_for_status() != -1) {
            disc_error_show_until_recovered();
        }
    }
}

/* --- 0x8021A044: audio free hook, the second of the pair audio_system_start installs through fn_802843E8 --- */

/*
 * Departure from the decomp: the block is a pointer. Retail takes
 * it as an int, which loses the upper half on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Frees the block to the heap whose index is heap_current_index.
 */

void audio_system_free_hook(void *block)
{
    heap_free(heap_current_index, block);
}

/* --- 0x8021A06C: audio allocation hook, the first of the pair audio_system_start installs through fn_802843E8 --- */

/*
 * Departure from the decomp: returns the block. Retail
 * declares it void and leaves the allocation in r3, which a host build cannot rely
 * on; the size stays a u32 and the result a full pointer.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Allocates zero-filled from the heap whose index is heap_current_index.
 */

void *audio_system_allocate_hook(u32 size)
{
    return heap_allocate_zeroed(heap_current_index, size);
}
