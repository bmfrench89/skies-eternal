/*
 * The Dreamcast soundtrack (decision 0018): with --dreamcast-music <dir>, the songs the
 * game starts play from recordings of the Dreamcast's own sound driver instead of
 * MusyX sequences, one recording per bank song (tools/dcaudio).
 *
 * The game's music logic stays the game's. It starts, stops, fades, pauses and polls
 * sequences only through seven MusyX calls (docs/audio.md, "How the game plays music"),
 * and the prelude points the game's calls to them here (SKIES_MUSYX_UNIT keeps MusyX's
 * own units on the real ones). A song the directory has a recording for gets a handle
 * of its own, which the other six calls recognise; anything else goes to MusyX as it
 * always did. So the sound manager (sound_manager_update) chains a battle's segments, repeats a
 * song that ended and fades between areas exactly as it does for the GameCube music.
 *
 * - sndSeqPlayEx (fn_8027BF0C): the song is found in the sound manager's track table
 *   (sound_tracks): the track whose group is the request's and whose first song
 *   (song_0C) is at or below it names the bank, and the song's offset from song_0C is
 *   the segment, as sound_manager_update computes it. The recording is <dir>/<bank>_<segment>.flac.
 * - sndSeqGetValid (fn_8026DB6C) turns false when the recording reaches the end of the
 *   sequence (manifest "end_frames"), which is where MusyX's sequence ends and the game
 *   starts the next piece. The notes' release tail after that point keeps playing under
 *   the next piece, as the console's voices keep releasing after their sequence ends.
 * - sndSeqStop (fn_8026DBD4) stops a recording that is still in its music with a short
 *   fade, and lets one already in its tail finish.
 * - sndSeqVolume (fn_8026DCE4) ramps the recording's gain to volume/127 over the time
 *   given, as MusyX's master fader does (synth.c SetupFader), then stops or pauses it
 *   for the STOP and PAUSE modes. sndSeqPause and sndSeqContinue hold and resume it.
 * - sndSeqSetMidiCtrl14 (fn_8026DD4C) changes part of a playing song. On the world map
 *   the game fades tracks 10 to 17 of the field music by the ship's distance to a few
 *   points (field_ambience_task; music_field_song_handle gives it the background music's handle for an
 *   m02xx song), sending controller 7 with 0 to 127. Those songs come as stems
 *   (manifest "layers": the song without its layer tracks, and each layer track alone
 *   at volume "layer_level"), played in lockstep: the value sets that stem's gain to
 *   (value / layer_level)^2, ramped over LAYER_RAMP_FRAMES, which is how both MusyX and
 *   the Dreamcast driver turn a channel volume into amplitude (measured, docs/audio.md).
 *   A track the song has no stem for gets nothing, as on the GameCube, where M0231
 *   answers on 12 to 15 and not 16 or 17 (M0233 has stems for 10 to 15). The stems start silent: the sequences start
 *   those tracks at volume 0 or 1. Any other change, or one to a song without stems,
 *   moves the handle to the MusyX sequence of the same song, started then, and every
 *   later call on the handle goes to that sequence.
 *
 * The recordings are 16-bit stereo PCM at 44.1 kHz, the Dreamcast's rate, in FLAC files
 * (<name>.flac, decoded with dr_flac), or WAV files from an older dcaudio. They play on
 * a second stream on the audio output's device, so they are not resampled to the
 * MusyX mix's 32 kHz; each AI buffer (5 ms) advances them by 220.5 frames, so they keep
 * the game's time under --fast as well. With --dump-audio they are also written to
 * <file>.dreamcast.wav, next to the MusyX dump.
 *
 * The directory holds manifest.json, written by tools/dcaudio: for each recording its
 * length ("frames"), where its music ends ("end_frames") and whether the sequence
 * never ends by itself ("loops": the recording then never ends, and repeats from
 * "loop_start_frames"). A Dreamcast transition segment that parks on a long rest
 * instead of ending ("held") is cut at the end of its phrase, so it ends there.
 * The two boss banks' segments repeat on the Dreamcast's driver but must end for the game
 * to go on to the next one: boss_segments has where, whatever the manifest says.
 * The new game's opening scene (Fina's flight and Alfonso's ship, map me201) is timed to
 * the GameCube's m0372; the Dreamcast's plays it 1.6% faster, about 1.7 s ahead by the
 * scene's end, so the launcher's import renders it at the GameCube's tempo ("tempo_ms").
 * With --gamecube-intro-music the scene keeps the GameCube's song on MusyX instead
 * (docs/audio.md, "The opening's song").
 *
 * Everything runs on the game thread.
 */

#include "platform.h"
#include "../savestate/save_state.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL_audio.h>

/* dr_flac (public domain, or MIT No Attribution), compiled here and private to this file. */
#define DR_FLAC_IMPLEMENTATION
#define DRFLAC_API static
#define DR_FLAC_NO_OGG
#if defined(__clang__) || defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include <dr_flac.h>
#if defined(__clang__) || defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

#define MODULE "skies::dcmusic"
#define RATE 44100
#define AI_RATE 32000
#define MAX_SONGS 512
#define MAX_VOICES 8
#define MAX_HANDLES 32
#define HANDLE_BASE 0x7E000000u /* MusyX's ids count up from 0, with bit 31 a flag */
#define STOP_FADE_FRAMES (RATE / 100) /* 10 ms, to stop without a click */
#define LOOP_FADE_FRAMES (RATE / 50)  /* 20 ms across a loop's jump */
#define MIX_FRAMES 512
#define MAX_LAYERS 6
#define LAYER_RAMP_FRAMES (RATE / 100) /* 10 ms between a layer's levels */
#define SEGMENT_FADE_FRAMES (RATE / 50) /* 20 ms out of a boss segment, into the next */
#define SEGMENT_CUT_FRAMES (RATE / 200) /* 5 ms where the file stops at the segment's end */

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;

/* --------------------------------------------------------------------------- */
/* MusyX, as its units define it (after the widen transform) */

extern u32 fn_8027BF0C(int group, int song, void *arrangement, void *parameters, int studio);
extern int fn_8026DB6C(u32 handle);
extern void fn_8026DB9C(void *handle);
extern void fn_8026DBD4(void *handle);
extern void fn_8026DC54(void *handle);
extern void fn_8026DCE4(int volume, int time, u32 handle, int mode);
extern int fn_8026DD4C(u32 handle, int channel, int controller, int value);

enum { SEQVOL_CONTINUE = 0, SEQVOL_STOP = 1, SEQVOL_PAUSE = 2, SEQVOL_MODEMASK = 0xF };

/* The sound manager's track table: retail layout, guest addresses in the pointer
 * slots (src/engine/sound/fn_80218678.c). */
typedef struct Track {
    u32 table_00;
    u32 samples_04;
    u32 group_08;
    u32 song_0C;
    int32_t state_10;
    char name_14[0x20];
    int32_t kind_34;
    u8 level_38;
    u8 pad_39[3];
} Track;
_Static_assert(sizeof(Track) == 0x3C, "track is 0x3C bytes");
extern Track sound_tracks[11];

/* --------------------------------------------------------------------------- */
/* State */

typedef struct Song {
    char name[24]; /* m0231_0 */
    u32 frames;
    u32 end_frames;
    u32 loop_start;
    int loops;
    int loop_missed; /* "loop_found" false: dcaudio found no loop, and the file is the whole render */
    int segment; /* one of boss_segments: fades out at the end of its frames */
    int tempo_ms; /* dcaudio --tempo: the beat it was rendered at, or 0 for the disc's own */
    int musyx; /* moved to MusyX by a MIDI controller change */
    int layer_count;
    int layer_level;
    int layer_channel[MAX_LAYERS];
    char layer_name[MAX_LAYERS][32];
} Song;

/* A recording, read from its start or from a frame sought: a FLAC file, or a WAV's
 * samples from byte `data` on. */
typedef struct Recording {
    drflac *flac;
    FILE *wav;
    long data;
    u32 frames;
    u32 at; /* the frame the next read starts at */
} Recording;

/* One file the voice reads: the song, or one of its layers. */
typedef struct Stream {
    Recording file;
    Recording lead; /* a looping song's: reads the frames leading to its loop start */
    float gain; /* a layer's: from the game's controller 7, ramped */
    float target;
    float step;
    u32 ramp_left;
} Stream;

typedef struct Voice {
    int used;
    Song *song;
    Stream streams[1 + MAX_LAYERS]; /* the song, then its layers */
    int stream_count;
    u32 frames; /* in the file */
    u32 cross;  /* frames cross-faded into the loop start before the jump */
    u32 position;
    int ended; /* past end_frames: the game sees it as finished */
    int paused;
    float gain;
    float target;
    float step; /* per frame, while fading */
    u32 fade_left;
    int fade_mode;
    int detached; /* no handle: plays out its tail, or its stop fade, and goes */
} Voice;

typedef struct Handle {
    u32 id;
    Voice *voice;     /* a recording */
    u32 musyx;        /* or the MusyX sequence it moved to, else 0xFFFFFFFF */
    Song *song;
    int group;
    int number;
    void *arrangement;
    void *parameters;
    int studio;
    int volume;
} Handle;

static char *music_dir;
static int gamecube_intro; /* --gamecube-intro-music */
static int songs_wanted;   /* new songs play from the folder; off, one playing goes on to its end */
static Song songs[MAX_SONGS];
static int song_count;
static Voice voices[MAX_VOICES];
static Handle handles[MAX_HANDLES];
static u32 next_handle;
static unsigned long long rate_carry;

static SDL_AudioStream *stream;
static int stream_tried;

static FILE *dump_file;
static unsigned long long dump_frames;

/* --------------------------------------------------------------------------- */
/* manifest.json */

static const char *skip_space(const char *p) {
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') {
        p++;
    }
    return p;
}

/* A JSON string at p (after the quote is checked); copies at most size-1 bytes. */
static const char *read_string(const char *p, char *out, size_t size) {
    size_t n = 0;
    if (*p != '"') {
        return NULL;
    }
    for (p++; *p != '\0' && *p != '"'; p++) {
        if (*p == '\\' && p[1] != '\0') {
            p++;
        }
        if (n + 1 < size) {
            out[n++] = *p;
        }
    }
    out[n] = '\0';
    return *p == '"' ? p + 1 : NULL;
}

/* Skips one JSON value: a string, a number, a literal, or a nested object or array. */
static const char *skip_value(const char *p) {
    int depth = 0;
    p = skip_space(p);
    while (*p != '\0') {
        if (*p == '"') {
            char scratch[2];
            p = read_string(p, scratch, sizeof(scratch));
            if (p == NULL) {
                return NULL;
            }
            if (depth == 0) {
                return p;
            }
            continue;
        }
        if (*p == '{' || *p == '[') {
            depth++;
        } else if (*p == '}' || *p == ']') {
            if (depth == 0) {
                return p;
            }
            if (--depth == 0) {
                return p + 1;
            }
        } else if (depth == 0 && (*p == ',' || *p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) {
            return p;
        }
        p++;
    }
    return depth == 0 ? p : NULL;
}

/* A song's "layers": {"12": "m0231_0_t12", ...}, MIDI channel to stem file. */
static const char *read_layers(const char *p, Song *song) {
    if (*p != '{') {
        return NULL;
    }
    p = skip_space(p + 1);
    while (*p != '}') {
        char channel[8];
        char name[32];
        p = read_string(p, channel, sizeof(channel));
        if (p == NULL) {
            return NULL;
        }
        p = skip_space(p);
        if (*p != ':') {
            return NULL;
        }
        p = read_string(skip_space(p + 1), name, sizeof(name));
        if (p == NULL) {
            return NULL;
        }
        if (song->layer_count < MAX_LAYERS) {
            song->layer_channel[song->layer_count] = atoi(channel);
            strcpy(song->layer_name[song->layer_count], name);
            song->layer_count++;
        }
        p = skip_space(p);
        if (*p == ',') {
            p = skip_space(p + 1);
        } else if (*p != '}') {
            return NULL;
        }
    }
    return p + 1;
}

/* One song's object: {"frames":N,"end_frames":M,"loops":true,"loop_start_frames":L},
 * for a song in stems "layers" and "layer_level", and for one rendered at another tempo
 * "tempo_ms". */
static const char *read_song(const char *p, Song *song) {
    p = skip_space(p);
    if (*p != '{') {
        return NULL;
    }
    p = skip_space(p + 1);
    while (*p != '}') {
        char key[32];
        p = read_string(p, key, sizeof(key));
        if (p == NULL) {
            return NULL;
        }
        p = skip_space(p);
        if (*p != ':') {
            return NULL;
        }
        p = skip_space(p + 1);
        if (strcmp(key, "frames") == 0 || strcmp(key, "end_frames") == 0 || strcmp(key, "loop_start_frames") == 0) {
            char *end;
            unsigned long value = strtoul(p, &end, 10);
            if (end == p) {
                return NULL;
            }
            if (key[0] == 'f') {
                song->frames = (u32)value;
            } else if (key[0] == 'e') {
                song->end_frames = (u32)value;
            } else {
                song->loop_start = (u32)value;
            }
            p = end;
        } else if (strcmp(key, "loops") == 0) {
            song->loops = strncmp(p, "true", 4) == 0;
            p = skip_value(p);
        } else if (strcmp(key, "loop_found") == 0) {
            song->loop_missed = strncmp(p, "false", 5) == 0;
            p = skip_value(p);
        } else if (strcmp(key, "layer_level") == 0 || strcmp(key, "tempo_ms") == 0) {
            char *end;
            int value = (int)strtol(p, &end, 10);
            if (key[0] == 'l') {
                song->layer_level = value;
            } else {
                song->tempo_ms = value;
            }
            p = end == p ? NULL : end;
        } else if (strcmp(key, "layers") == 0) {
            p = read_layers(p, song);
        } else {
            p = skip_value(p);
        }
        if (p == NULL) {
            return NULL;
        }
        p = skip_space(p);
        if (*p == ',') {
            p = skip_space(p + 1);
        } else if (*p != '}') {
            return NULL;
        }
    }
    return p + 1;
}

/* Reads manifest.json's "songs" object into songs[]. */
static int read_manifest(const char *text) {
    const char *p = strstr(text, "\"songs\"");
    if (p == NULL) {
        return 0;
    }
    p = skip_space(p + 7);
    if (*p != ':') {
        return 0;
    }
    p = skip_space(p + 1);
    if (*p != '{') {
        return 0;
    }
    p = skip_space(p + 1);
    while (*p != '}') {
        Song song;
        memset(&song, 0, sizeof(song));
        p = read_string(p, song.name, sizeof(song.name));
        if (p == NULL) {
            return 0;
        }
        p = skip_space(p);
        if (*p != ':') {
            return 0;
        }
        p = read_song(p + 1, &song);
        if (p == NULL) {
            return 0;
        }
        if (song.end_frames == 0 || song.end_frames > song.frames) {
            song.end_frames = song.frames;
        }
        if (song.loop_start >= song.frames) {
            song.loop_start = 0;
        }
        if (song.frames > 0 && song_count < MAX_SONGS) {
            songs[song_count++] = song;
        }
        p = skip_space(p);
        if (*p == ',') {
            p = skip_space(p + 1);
        } else if (*p != '}') {
            return 0;
        }
    }
    return 1;
}

/*
 * Where one pass of each boss segment ends. The game plays the banks m0460 and m0462 as
 * lists of segments (battle_music_mood_task: 0 to 3 round and round while the fight is
 * even, say) and goes on to the next when one ends. Every GameCube sequence of the two
 * ends; the Dreamcast's driver starts these over instead, and dcaudio's manifest has them
 * as loops (m0462_5 as ending after six passes), so the first segment of a list played for
 * the whole fight. `end` is the frame at which the driver's pass count (port 0's status
 * word 6) first goes up, 0.5 to 1% before the GameCube sequence's end, as its tempo is.
 * `tail` is how long the recording goes on after it: the driver waits 3.5 s before the
 * second pass of m0460's 1 to 3, so their notes ring out; the others go straight into the
 * second pass (or the file ends there: 6 and 7). The rest of m0460 (4, 5, 8 to 13) ends in
 * the manifest already. docs/audio.md, "Boss segments".
 */
static const struct {
    const char *name;
    u32 end;
    u32 tail;
} boss_segments[] = {
    {"m0460_0", 876224, SEGMENT_FADE_FRAMES},  {"m0460_1", 584320, 150000},
    {"m0460_2", 584320, 150000},               {"m0460_3", 584320, 150000},
    {"m0460_6", 584256, SEGMENT_FADE_FRAMES},  {"m0460_7", 584256, SEGMENT_FADE_FRAMES},
    {"m0462_0", 273472, SEGMENT_FADE_FRAMES},  {"m0462_1", 273472, SEGMENT_FADE_FRAMES},
    {"m0462_2", 546752, SEGMENT_FADE_FRAMES},  {"m0462_3", 273472, SEGMENT_FADE_FRAMES},
    {"m0462_4", 273472, SEGMENT_FADE_FRAMES},  {"m0462_5", 546752, SEGMENT_FADE_FRAMES},
    {"m0462_6", 546688, SEGMENT_FADE_FRAMES},  {"m0462_7", 546752, SEGMENT_FADE_FRAMES},
    {"m0462_8", 546688, SEGMENT_FADE_FRAMES},  {"m0462_9", 546688, SEGMENT_FADE_FRAMES},
    {"m0462_10", 546752, SEGMENT_FADE_FRAMES}, {"m0462_11", 546752, SEGMENT_FADE_FRAMES},
    {"m0462_12", 1161088, SEGMENT_FADE_FRAMES}, {"m0462_13", 273472, SEGMENT_FADE_FRAMES},
    {"m0462_14", 546752, SEGMENT_FADE_FRAMES},
};

/* Ends `song` after one pass if it is one of boss_segments. */
static void end_boss_segment(Song *song) {
    size_t i;
    for (i = 0; i < sizeof(boss_segments) / sizeof(boss_segments[0]); i++) {
        if (strcmp(song->name, boss_segments[i].name) == 0 && song->frames >= boss_segments[i].end) {
            u32 frames = boss_segments[i].end + boss_segments[i].tail;
            song->frames = frames < song->frames ? frames : song->frames;
            song->end_frames = boss_segments[i].end;
            song->loops = 0;
            song->segment = 1;
            return;
        }
    }
}

/*
 * Where eight long songs loop. dcaudio found no loop in them until 2026-12-23
 * ("loop_found" false: two passes don't fit its render, or don't sound alike enough), so
 * a folder from before plays the whole 360 s render and starts again from the top. `end`
 * is the driver's first jump back and `start` one pass before it, by its pass count.
 * docs/audio.md, "The loops, checked".
 */
static const struct {
    const char *name;
    u32 start;
    u32 end;
} missed_loops[] = {
    {"m0243_0", 962560, 5160576},  {"m0254_0", 1191104, 9327552}, {"m0255_0", 1408, 10584192},
    {"m0310_0", 1294848, 9388224}, {"m0314_0", 239552, 4447616},  {"m0325_0", 314560, 3687680},
    {"m0381_0", 976896, 3798976},  {"m0465_0", 411840, 4802304},
};

/* Gives `song` its loop if the folder's manifest has none for it. */
static void set_missed_loop(Song *song) {
    size_t i;
    for (i = 0; i < sizeof(missed_loops) / sizeof(missed_loops[0]); i++) {
        if (song->loop_missed && strcmp(song->name, missed_loops[i].name) == 0 &&
            song->frames >= missed_loops[i].end) {
            song->frames = song->end_frames = missed_loops[i].end;
            song->loop_start = missed_loops[i].start;
            return;
        }
    }
}

int skies_dc_music_configure(const char *dir) {
    char path[1024];
    FILE *file;
    long size;
    char *text;
    int ok;

    songs_wanted = dir != NULL;
    if (dir == NULL || (music_dir != NULL && strcmp(music_dir, dir) == 0)) {
        return 1;
    }
    if (music_dir != NULL) {
        skies_log(SKIES_LOG_WARNING, MODULE, "--dreamcast-music: %s from the next start", dir); /* songs[] is in use */
        return 1;
    }
    snprintf(path, sizeof(path), "%s/manifest.json", dir);
    file = fopen(path, "rb");
    if (file == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--dreamcast-music: no %s (tools/dcaudio writes it)", path);
        return 0;
    }
    fseek(file, 0, SEEK_END);
    size = ftell(file);
    fseek(file, 0, SEEK_SET);
    text = malloc((size_t)size + 1);
    ok = text != NULL && fread(text, 1, (size_t)size, file) == (size_t)size;
    fclose(file);
    if (ok) {
        text[size] = '\0';
        ok = read_manifest(text);
    }
    free(text);
    if (!ok) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--dreamcast-music: cannot read %s", path);
        return 0;
    }
    music_dir = malloc(strlen(dir) + 1);
    strcpy(music_dir, dir);
    skies_log(SKIES_LOG_INFO, MODULE, "Dreamcast music: %d recordings in %s", song_count, dir);
    for (int i = 0; i < song_count; i++) {
        end_boss_segment(&songs[i]);
        set_missed_loop(&songs[i]);
        /* The launcher's import renders the opening's song at the GameCube's tempo since
         * 1.4.2 (docs/audio.md, "The opening's song"); a folder from before has it at the
         * disc's own, which runs ahead of the scene's cuts. */
        if (strcmp(songs[i].name, "m0372_0") == 0 && songs[i].tempo_ms == 0) {
            skies_log(SKIES_LOG_WARNING, MODULE,
                      "Dreamcast music: m0372_0, the opening's song, is at the Dreamcast's own tempo and runs up to "
                      "1.7 s ahead of the scene (this folder was made before 1.4.2): import the Dreamcast music "
                      "again in the launcher, or re-render it with dcaudio --only M0372 --tempo m0372_0=734, or "
                      "keep the GameCube's song there with --gamecube-intro-music");
        }
    }
    return 1;
}

/*
 * skies_dc_music_gamecube_intro (port; --gamecube-intro-music).
 * Game: the new game's opening scene (map me201, the only field script that names M0372)
 *   plays m0372 at the GameCube's tempo, so the music meets the scene's cuts as on the
 *   GameCube; the Dreamcast music goes on from the next song (m0305 aboard Alfonso's ship).
 * In: none.
 * Out: none.
 * Side effects: from now on, skies_music_seq_play hands the opening's songs to MusyX.
 * Confirmed: opening-second-battle.txt runs with and without it (docs/audio.md, "The
 *   opening's song").
 */
void skies_dc_music_gamecube_intro(int on) {
    gamecube_intro = on;
}

/* Whether `song` is the opening's song and --gamecube-intro-music keeps it on MusyX. */
static int gamecube_song(const Song *song) {
    return gamecube_intro && strcmp(song->name, "m0372_0") == 0;
}

/* --------------------------------------------------------------------------- */
/* Recordings */

static u32 le32(const unsigned char *at) {
    return (u32)at[0] | (u32)at[1] << 8 | (u32)at[2] << 16 | (u32)at[3] << 24;
}

/* Opens a 16-bit stereo 44.1 kHz WAV; *data is the samples' offset, *frames their count. */
static FILE *open_wav(const char *path, long *data, u32 *frames) {
    unsigned char header[12];
    unsigned char chunk[8];
    unsigned char format[16];
    int have_format = 0;
    FILE *file = fopen(path, "rb");

    if (file == NULL) {
        return NULL;
    }
    if (fread(header, 1, 12, file) != 12 || memcmp(header, "RIFF", 4) != 0 || memcmp(header + 8, "WAVE", 4) != 0) {
        fclose(file);
        return NULL;
    }
    while (fread(chunk, 1, 8, file) == 8) {
        u32 size = le32(chunk + 4);
        if (memcmp(chunk, "fmt ", 4) == 0 && size >= 16) {
            if (fread(format, 1, 16, file) != 16) {
                break;
            }
            have_format = 1;
            fseek(file, (long)(size - 16 + (size & 1)), SEEK_CUR);
        } else if (memcmp(chunk, "data", 4) == 0) {
            if (!have_format || format[0] != 1 || format[2] != 2 || le32(format + 4) != RATE || format[14] != 16) {
                break;
            }
            *data = ftell(file);
            *frames = size / 4;
            return file;
        } else {
            fseek(file, (long)(size + (size & 1)), SEEK_CUR);
        }
    }
    fclose(file);
    return NULL;
}

/* Opens <dir>/<name>.flac, or <name>.wav, 16-bit stereo 44.1 kHz; 0 if neither is. */
static int recording_open(Recording *recording, const char *name, char *path, size_t path_size) {
    memset(recording, 0, sizeof(*recording));
    snprintf(path, path_size, "%s/%s.flac", music_dir, name);
    recording->flac = drflac_open_file(path, NULL);
    if (recording->flac != NULL) {
        if (recording->flac->channels == 2 && recording->flac->sampleRate == RATE &&
            recording->flac->bitsPerSample == 16 && recording->flac->totalPCMFrameCount <= 0xFFFFFFFFu) {
            recording->frames = (u32)recording->flac->totalPCMFrameCount;
            return 1;
        }
        drflac_close(recording->flac);
        recording->flac = NULL;
        return 0;
    }
    snprintf(path, path_size, "%s/%s.wav", music_dir, name);
    recording->wav = open_wav(path, &recording->data, &recording->frames);
    if (recording->wav == NULL) {
        snprintf(path, path_size, "%s/%s.flac", music_dir, name);
        return 0;
    }
    return 1;
}

static void recording_close(Recording *recording) {
    if (recording->flac != NULL) {
        drflac_close(recording->flac);
    }
    if (recording->wav != NULL) {
        fclose(recording->wav);
    }
    memset(recording, 0, sizeof(*recording));
}

/* Reads up to `count` frames (count <= MIX_FRAMES) as host-order stereo samples. */
static u32 recording_read(Recording *recording, int16_t *out, u32 count) {
    u32 got;
    if (recording->flac != NULL) {
        got = (u32)drflac_read_pcm_frames_s16(recording->flac, count, out);
    } else {
        unsigned char bytes[MIX_FRAMES * 4];
        u32 i;
        got = recording->wav != NULL ? (u32)fread(bytes, 4, count, recording->wav) : 0;
        for (i = 0; i < got * 2; i++) {
            out[i] = (int16_t)(bytes[i * 2] | bytes[i * 2 + 1] << 8);
        }
    }
    recording->at += got;
    return got;
}

/* Moves to `frame`. A FLAC goes a short way forward by decoding (a silent layer keeps
 * pace with its song that way), and further through its seek table. */
static void recording_seek(Recording *recording, u32 frame) {
    if (frame == recording->at) {
        return;
    }
    if (recording->wav != NULL) {
        fseek(recording->wav, recording->data + (long)frame * 4, SEEK_SET);
        recording->at = frame;
        return;
    }
    if (recording->flac == NULL) {
        return;
    }
    if (frame > recording->at && frame - recording->at <= 2 * MIX_FRAMES * 8) {
        int16_t skipped[MIX_FRAMES * 2];
        while (recording->at < frame) {
            u32 count = frame - recording->at < MIX_FRAMES ? frame - recording->at : MIX_FRAMES;
            if (recording_read(recording, skipped, count) != count) {
                break;
            }
        }
        return;
    }
    if (drflac_seek_to_pcm_frame(recording->flac, frame)) {
        recording->at = frame;
    }
}

static Song *find_song(const char *name) {
    int i;
    for (i = 0; i < song_count; i++) {
        if (strcmp(songs[i].name, name) == 0) {
            return &songs[i];
        }
    }
    return NULL;
}

/* The bank and segment of MusyX song `number` in `group`, from the track table, as
 * <bank>_<segment>; 0 if no loaded track holds it. */
static int song_name(int group, int number, char *out, size_t size) {
    int i;
    for (i = 0; i < 11; i++) {
        const Track *track = &sound_tracks[i];
        const char *base;
        char bank[16];
        size_t n = 0;
        if (track->state_10 < 0 || (int)track->group_08 != group || number < (int)track->song_0C ||
            number - (int)track->song_0C > 15) {
            continue;
        }
        base = strrchr(track->name_14, '/');
        base = base != NULL ? base + 1 : track->name_14;
        while (base[n] != '\0' && base[n] != '.' && n + 1 < sizeof(bank) && n < sizeof(track->name_14)) {
            char c = base[n];
            bank[n] = c >= 'A' && c <= 'Z' ? (char)(c - 'A' + 'a') : c;
            n++;
        }
        bank[n] = '\0';
        snprintf(out, size, "%s_%d", bank, number - (int)track->song_0C);
        return 1;
    }
    return 0;
}

static void voice_free(Voice *voice) {
    int i;
    for (i = 0; i < voice->stream_count; i++) {
        recording_close(&voice->streams[i].file);
        recording_close(&voice->streams[i].lead);
    }
    for (i = 0; i < MAX_HANDLES; i++) {
        if (handles[i].voice == voice) {
            handles[i].voice = NULL;
        }
    }
    memset(voice, 0, sizeof(*voice));
}

static Voice *voice_start(Song *song) {
    char path[1024];
    Voice *voice = NULL;
    Recording file;
    int i;

    if (!recording_open(&file, song->name, path, sizeof(path))) {
        skies_log(SKIES_LOG_WARNING, MODULE, "cannot play %s (16-bit stereo 44.1 kHz FLAC or WAV)", path);
        return NULL;
    }
    for (i = 0; i < MAX_VOICES && voice == NULL; i++) {
        if (!voices[i].used) {
            voice = &voices[i];
        }
    }
    for (i = 0; i < MAX_VOICES && voice == NULL; i++) {
        if (voices[i].detached) {
            voice = &voices[i]; /* a tail playing out gives way */
        }
    }
    if (voice == NULL) {
        recording_close(&file);
        skies_log(SKIES_LOG_WARNING, MODULE, "no free voice for %s", song->name);
        return NULL;
    }
    if (voice->used) {
        voice_free(voice);
    }
    voice->used = 1;
    voice->song = song;
    voice->streams[0].file = file;
    voice->streams[0].gain = voice->streams[0].target = 1.0f;
    voice->stream_count = 1;
    voice->frames = file.frames < song->frames ? file.frames : song->frames;
    voice->gain = voice->target = 1.0f;
    for (i = 0; i < song->layer_count; i++) {
        char layer_path[1024];
        Stream *layer = &voice->streams[voice->stream_count];
        if (!recording_open(&layer->file, song->layer_name[i], layer_path, sizeof(layer_path)) ||
            layer->file.frames < voice->frames) {
            skies_log(SKIES_LOG_WARNING, MODULE, "cannot play %s with %s", layer_path, song->name);
            recording_close(&layer->file);
            voice_free(voice);
            return NULL;
        }
        voice->stream_count++; /* silent until the game raises its track */
    }
    if (song->loops && song->loop_start < voice->frames) {
        /* The passes repeat the notes, not the waveform (the AICA's LFOs run free),
         * so the jump back is cross-faded: over the last LOOP_FADE_FRAMES before the
         * end, the frames leading up to the loop start fade in, and the jump lands
         * where they leave off. */
        u32 cross = LOOP_FADE_FRAMES;
        if (cross > song->loop_start) {
            cross = song->loop_start;
        }
        if (cross > voice->frames - song->loop_start) {
            cross = voice->frames - song->loop_start;
        }
        if (cross > 0) {
            int ok = 1;
            for (i = 0; i < voice->stream_count; i++) {
                char lead_path[1024];
                ok &= recording_open(&voice->streams[i].lead, i == 0 ? song->name : song->layer_name[i - 1],
                                     lead_path, sizeof(lead_path));
            }
            if (ok) {
                voice->cross = cross;
            }
        }
    }
    return voice;
}

/* Ramps the gain to `target` over `frames`; mode says what happens at the end. */
static void voice_fade(Voice *voice, float target, u32 frames, int mode) {
    voice->target = target;
    voice->fade_mode = mode;
    if (frames == 0) {
        voice->gain = target;
        voice->fade_left = 0;
        voice->step = 0.0f;
        if (mode == SEQVOL_STOP) {
            voice_free(voice);
        } else if (mode == SEQVOL_PAUSE) {
            voice->paused = 1;
        }
        return;
    }
    voice->fade_left = frames;
    voice->step = (target - voice->gain) / (float)frames;
}

/* Reads `count` frames of stream `index` at the voice's position into out (stereo
 * float), cross-fading the frames leading to the loop start in when crossing.
 * Returns the frames read. */
static u32 stream_read(Voice *voice, int index, u32 count, int crossing, u32 cross_start, float *out) {
    Stream *stream = &voice->streams[index];
    int16_t samples[MIX_FRAMES * 2];
    int16_t lead[MIX_FRAMES * 2];
    u32 got;
    u32 i;
    recording_seek(&stream->file, voice->position);
    got = recording_read(&stream->file, samples, count);
    if (crossing) {
        u32 back = voice->song->loop_start - voice->cross + (voice->position - cross_start);
        recording_seek(&stream->lead, back);
        if (recording_read(&stream->lead, lead, got) != got) {
            crossing = 0;
        }
    }
    for (i = 0; i < got; i++) {
        float left = (float)samples[i * 2];
        float right = (float)samples[i * 2 + 1];
        if (crossing) {
            float a = ((float)(voice->position + i - cross_start) + 0.5f) / (float)voice->cross;
            left = left * (1.0f - a) + (float)lead[i * 2] * a;
            right = right * (1.0f - a) + (float)lead[i * 2 + 1] * a;
        }
        out[i * 2] = left;
        out[i * 2 + 1] = right;
    }
    return got;
}

/* Mixes `frames` frames of the voice into mix; frees it when it is done. */
static void voice_mix(Voice *voice, int32_t *mix, u32 frames) {
    float sum[MIX_FRAMES * 2];
    float part[MIX_FRAMES * 2];
    u32 done = 0;

    while (done < frames && voice->used) {
        u32 count = frames - done;
        u32 cross_start;
        int crossing;
        u32 got;
        u32 i;
        int k;
        if (voice->paused) {
            return;
        }
        if (voice->position >= voice->frames) {
            if (voice->song->loops && voice->song->loop_start < voice->frames) {
                voice->position = voice->song->loop_start; /* each stream seeks there on its next read */
            } else {
                voice_free(voice);
                return;
            }
        }
        if (count > voice->frames - voice->position) {
            count = voice->frames - voice->position;
        }
        if (count > MIX_FRAMES) {
            count = MIX_FRAMES;
        }
        cross_start = voice->frames - voice->cross;
        if (voice->cross > 0 && voice->position < cross_start && voice->position + count > cross_start) {
            count = cross_start - voice->position;
        }
        crossing = voice->cross > 0 && voice->position >= cross_start;
        got = stream_read(voice, 0, count, crossing, cross_start, sum);
        if (got == 0) {
            voice_free(voice);
            return;
        }
        /* the layers, each at its own gain, read in step with the song */
        for (k = 1; k < voice->stream_count; k++) {
            Stream *layer = &voice->streams[k];
            u32 read;
            if (layer->gain == 0.0f && layer->ramp_left == 0) {
                continue; /* it catches up on its next read */
            }
            read = stream_read(voice, k, got, crossing, cross_start, part);
            for (i = 0; i < read; i++) {
                sum[i * 2] += part[i * 2] * layer->gain;
                sum[i * 2 + 1] += part[i * 2 + 1] * layer->gain;
                if (layer->ramp_left > 0) {
                    layer->gain += layer->step;
                    if (--layer->ramp_left == 0) {
                        layer->gain = layer->target;
                    }
                }
            }
        }
        if (voice->song->segment) {
            u32 fade = voice->frames >= voice->song->end_frames + SEGMENT_FADE_FRAMES ? SEGMENT_FADE_FRAMES
                                                                                      : SEGMENT_CUT_FRAMES;
            for (i = 0; i < got; i++) {
                u32 left = voice->frames - (voice->position + i);
                if (left < fade) {
                    sum[i * 2] *= (float)left / (float)fade;
                    sum[i * 2 + 1] *= (float)left / (float)fade;
                }
            }
        }
        for (i = 0; i < got; i++) {
            mix[(done + i) * 2] += (int32_t)(sum[i * 2] * voice->gain);
            mix[(done + i) * 2 + 1] += (int32_t)(sum[i * 2 + 1] * voice->gain);
            if (voice->fade_left > 0) {
                voice->gain += voice->step;
                if (--voice->fade_left == 0) {
                    voice->gain = voice->target;
                    if (voice->fade_mode == SEQVOL_STOP) {
                        voice_free(voice);
                        return;
                    }
                    if (voice->fade_mode == SEQVOL_PAUSE) {
                        voice->paused = 1;
                        voice->position += i + 1;
                        return;
                    }
                }
            }
        }
        voice->position += got;
        done += got;
        if (!voice->song->loops && voice->position >= voice->song->end_frames) {
            voice->ended = 1;
        }
    }
}

/* Sets a layer's gain from the game's controller 7 value for its track; 0 if the song
 * has no stems. A track without a stem gets nothing. */
static int voice_layer_volume(Voice *voice, int channel, int value) {
    Song *song = voice->song;
    float level;
    int i;
    if (song->layer_count == 0) {
        return 0;
    }
    level = (float)(value < 0 ? 0 : value) / (float)(song->layer_level > 0 ? song->layer_level : 127);
    for (i = 0; i < song->layer_count && i + 1 < voice->stream_count; i++) {
        if (song->layer_channel[i] == channel) {
            Stream *layer = &voice->streams[i + 1];
            if ((layer->target == 0.0f) != (level == 0.0f)) {
                skies_log(SKIES_LOG_DEBUG, MODULE, "%s track %d %s (%d)", song->name, channel,
                          level == 0.0f ? "silent" : "audible", value);
            }
            layer->target = level * level;
            layer->ramp_left = LAYER_RAMP_FRAMES;
            layer->step = (layer->target - layer->gain) / (float)LAYER_RAMP_FRAMES;
        }
    }
    return 1;
}

/* --------------------------------------------------------------------------- */
/* Handles */

static Handle *find_handle(uintptr_t id) {
    int i;
    if ((u32)id < HANDLE_BASE || (u32)id >= HANDLE_BASE + 0x01000000u) {
        return NULL;
    }
    for (i = 0; i < MAX_HANDLES; i++) {
        if (handles[i].id == (u32)id) {
            return &handles[i];
        }
    }
    return NULL;
}

static void handle_free(Handle *handle) {
    if (handle->voice != NULL) {
        handle->voice->detached = 1;
    }
    memset(handle, 0, sizeof(*handle));
}

static Handle *handle_new(void) {
    int i;
    for (i = 0; i < MAX_HANDLES; i++) {
        if (handles[i].id == 0) {
            handles[i].id = HANDLE_BASE + (next_handle++ & 0x00FFFFFFu);
            handles[i].musyx = 0xFFFFFFFFu;
            handles[i].volume = 127;
            return &handles[i];
        }
    }
    /* The game polls and stops every sequence it starts, so this means a leak. */
    skies_log(SKIES_LOG_WARNING, MODULE, "out of handles; reusing the oldest");
    handle_free(&handles[0]);
    return handle_new();
}

/* A handle whose voice has gone (ended and played out, or stopped) is finished. */
static int handle_valid(Handle *handle) {
    if (handle->musyx != 0xFFFFFFFFu) {
        return fn_8026DB6C(handle->musyx);
    }
    return handle->voice != NULL && !handle->voice->ended;
}

/* --------------------------------------------------------------------------- */
/* The calls the prelude sends here. Narrow parameters are taken at full width and
 * narrowed, and handles at pointer width, as callers declare them both ways. */

/*
 * skies_music_seq_play (port; stands in for sndSeqPlayEx, fn_8027BF0C, decision 0018).
 * Game: every song the game starts: the background music (sound_manager_update), a
 *   scene's, a battle's.
 * In: the MusyX song (group, number) and its arrangement, parameters and studio; the
 *   sound manager's track table (sound_tracks) names its bank and segment.
 * Out: a handle of the Dreamcast music's own (HANDLE_BASE and up) for a song the folder
 *   has a recording of, else MusyX's sequence handle.
 * Side effects: starts the recording on a voice, or the MusyX sequence. A song a MIDI
 *   change moved to MusyX, and with --gamecube-intro-music the opening's (gamecube_song),
 *   start on MusyX.
 * Confirmed: Mac runs of the opening and the sound test with --dreamcast-music
 *   (docs/audio.md, "Dreamcast music").
 */
uintptr_t skies_music_seq_play(uintptr_t group, uintptr_t number, void *arrangement, void *parameters,
                               uintptr_t studio) {
    char name[40];
    Song *song;
    Voice *voice;
    Handle *handle;

    if (music_dir == NULL || !songs_wanted || !song_name((u16)group, (u16)number, name, sizeof(name)) ||
        (song = find_song(name)) == NULL || song->musyx) {
        return fn_8027BF0C((u16)group, (u16)number, arrangement, parameters, (u8)studio);
    }
    if (gamecube_song(song)) {
        skies_log(SKIES_LOG_DEBUG, MODULE, "frame %u: %s plays from MusyX (--gamecube-intro-music)", skies_vi_frames(),
                  song->name);
        return fn_8027BF0C((u16)group, (u16)number, arrangement, parameters, (u8)studio);
    }
    if ((voice = voice_start(song)) == NULL) {
        return fn_8027BF0C((u16)group, (u16)number, arrangement, parameters, (u8)studio);
    }
    handle = handle_new();
    handle->voice = voice;
    handle->song = song;
    handle->group = (u16)group;
    handle->number = (u16)number;
    handle->arrangement = arrangement;
    handle->parameters = parameters;
    handle->studio = (u8)studio;
    skies_log(SKIES_LOG_DEBUG, MODULE, "frame %u: playing %s as 0x%08X", skies_vi_frames(), song->name, handle->id);
    return handle->id;
}

int skies_music_seq_get_valid(uintptr_t id) {
    Handle *handle = find_handle(id);
    if (handle == NULL) {
        return fn_8026DB6C((u32)id);
    }
    return handle_valid(handle);
}

void skies_music_seq_stop(uintptr_t id) {
    Handle *handle = find_handle(id);
    if (handle != NULL) {
        skies_log(SKIES_LOG_DEBUG, MODULE, "frame %u: stop %s (0x%08X)", skies_vi_frames(), handle->song->name, handle->id);
    }
    if (handle == NULL) {
        fn_8026DBD4((void *)(uintptr_t)(u32)id);
        return;
    }
    if (handle->musyx != 0xFFFFFFFFu) {
        fn_8026DBD4((void *)(uintptr_t)handle->musyx);
    } else if (handle->voice != NULL && !handle->voice->ended) {
        voice_fade(handle->voice, 0.0f, STOP_FADE_FRAMES, SEQVOL_STOP);
    }
    handle_free(handle);
}

void skies_music_seq_pause(uintptr_t id) {
    Handle *handle = find_handle(id);
    if (handle != NULL) {
        skies_log(SKIES_LOG_DEBUG, MODULE, "frame %u: pause %s (0x%08X)", skies_vi_frames(), handle->song->name, handle->id);
    }
    if (handle == NULL) {
        fn_8026DB9C((void *)(uintptr_t)(u32)id);
    } else if (handle->musyx != 0xFFFFFFFFu) {
        fn_8026DB9C((void *)(uintptr_t)handle->musyx);
    } else if (handle->voice != NULL) {
        handle->voice->paused = 1;
    }
}

void skies_music_seq_continue(uintptr_t id) {
    Handle *handle = find_handle(id);
    if (handle != NULL) {
        skies_log(SKIES_LOG_DEBUG, MODULE, "frame %u: continue %s (0x%08X)", skies_vi_frames(), handle->song->name, handle->id);
    }
    if (handle == NULL) {
        fn_8026DC54((void *)(uintptr_t)(u32)id);
    } else if (handle->musyx != 0xFFFFFFFFu) {
        fn_8026DC54((void *)(uintptr_t)handle->musyx);
    } else if (handle->voice != NULL) {
        handle->voice->paused = 0;
    }
}

void skies_music_seq_volume(uintptr_t volume, uintptr_t time, uintptr_t id, uintptr_t mode) {
    Handle *handle = find_handle(id);
    if (handle != NULL) {
        skies_log(SKIES_LOG_DEBUG, MODULE, "frame %u: volume %s (0x%08X) to %u over %u ms, mode %u", skies_vi_frames(),
                  handle->song->name, handle->id, (unsigned)(u8)volume, (unsigned)(u16)time, (unsigned)(u8)mode);
    }
    if (handle == NULL) {
        fn_8026DCE4((u8)volume, (u16)time, (u32)id, (u8)mode);
        return;
    }
    handle->volume = (u8)volume;
    if (handle->musyx != 0xFFFFFFFFu) {
        fn_8026DCE4((u8)volume, (u16)time, handle->musyx, (u8)mode);
    } else if (handle->voice != NULL) {
        int seqmode = (u8)mode & SEQVOL_MODEMASK;
        voice_fade(handle->voice, (float)(u8)volume / 127.0f, (u32)((unsigned long long)(u16)time * RATE / 1000),
                   seqmode == SEQVOL_STOP || seqmode == SEQVOL_PAUSE ? seqmode : SEQVOL_CONTINUE);
    }
}

int skies_music_seq_set_midi_ctrl14(uintptr_t id, uintptr_t channel, uintptr_t controller, uintptr_t value) {
    Handle *handle = find_handle(id);
    if (handle == NULL) {
        return fn_8026DD4C((u32)id, (u8)channel, (u8)controller, (u16)value);
    }
    if (handle->musyx == 0xFFFFFFFFu && handle->voice != NULL && (u8)controller == 7 &&
        voice_layer_volume(handle->voice, (u8)channel, (int)(u16)value)) {
        return 1;
    }
    if (handle->musyx == 0xFFFFFFFFu) {
        /* A recording cannot change one track; the song plays from MusyX instead. */
        Song *song = handle->song;
        if (!song->musyx) {
            skies_log(SKIES_LOG_INFO, MODULE, "%s changes tracks as it plays; it stays on MusyX", song->name);
            song->musyx = 1;
        }
        if (handle->voice != NULL) {
            voice_free(handle->voice);
        }
        handle->musyx = fn_8027BF0C(handle->group, handle->number, handle->arrangement, handle->parameters,
                                    handle->studio);
        if (handle->musyx == 0xFFFFFFFFu) {
            handle_free(handle);
            return 0;
        }
        fn_8026DCE4(handle->volume, 0, handle->musyx, SEQVOL_CONTINUE);
    }
    return fn_8026DD4C(handle->musyx, (u8)channel, (u8)controller, (u16)value);
}

/* --------------------------------------------------------------------------- */
/* Output */

static void put_u32(unsigned char *at, u32 value) {
    at[0] = (unsigned char)value;
    at[1] = (unsigned char)(value >> 8);
    at[2] = (unsigned char)(value >> 16);
    at[3] = (unsigned char)(value >> 24);
}

static void dump_header(void) {
    unsigned char header[44];
    u32 data = (u32)(dump_frames * 4 > 0xFFFFFF00ull ? 0xFFFFFF00ull : dump_frames * 4);
    long position = ftell(dump_file);
    memcpy(header, "RIFF", 4);
    put_u32(header + 4, 36 + data);
    memcpy(header + 8, "WAVEfmt ", 8);
    put_u32(header + 16, 16);
    header[20] = 1;
    header[21] = 0;
    header[22] = 2;
    header[23] = 0;
    put_u32(header + 24, RATE);
    put_u32(header + 28, RATE * 4);
    header[32] = 4;
    header[33] = 0;
    header[34] = 16;
    header[35] = 0;
    memcpy(header + 36, "data", 4);
    put_u32(header + 40, data);
    fseek(dump_file, 0, SEEK_SET);
    fwrite(header, 1, sizeof(header), dump_file);
    if (position > 0) {
        fseek(dump_file, position, SEEK_SET);
    }
}

void skies_dc_music_dump_start(const char *path) {
    char name[1024];
    size_t length;
    if (music_dir == NULL || dump_file != NULL) {
        return;
    }
    length = strlen(path);
    if (length > 4 && strcmp(path + length - 4, ".wav") == 0) {
        length -= 4;
    }
    snprintf(name, sizeof(name), "%.*s.dreamcast.wav", (int)length, path);
    dump_file = fopen(name, "wb");
    if (dump_file == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "cannot write %s", name);
        return;
    }
    dump_frames = 0;
    dump_header();
    skies_log(SKIES_LOG_INFO, MODULE, "recording the Dreamcast music to %s", name);
}

void skies_dc_music_dump_close(void) {
    if (dump_file == NULL) {
        return;
    }
    dump_header();
    fclose(dump_file);
    dump_file = NULL;
}

static void stream_open(void) {
    SDL_AudioSpec spec;
    unsigned int device = skies_audio_output_device();
    if (device == 0) {
        return; /* none, or not yet: a muted game opens it once it is to be heard */
    }
    stream_tried = 1;
    spec.format = SDL_AUDIO_S16;
    spec.channels = 2;
    spec.freq = RATE;
    stream = SDL_CreateAudioStream(&spec, NULL);
    if (stream == NULL || !SDL_BindAudioStream((SDL_AudioDeviceID)device, stream)) {
        skies_log(SKIES_LOG_WARNING, MODULE, "no output for the Dreamcast music: %s", SDL_GetError());
        if (stream != NULL) {
            SDL_DestroyAudioStream(stream);
            stream = NULL;
        }
    }
}

void skies_dc_music_advance(unsigned int ai_frames, int play, float ratio) {
    int32_t mix[MIX_FRAMES * 2];
    short out[MIX_FRAMES * 2];
    unsigned long long total;
    u32 frames;
    u32 i;
    int v;

    if (music_dir == NULL) {
        return;
    }
    total = rate_carry + (unsigned long long)ai_frames * RATE;
    frames = (u32)(total / AI_RATE);
    rate_carry = total % AI_RATE;
    if (!stream_tried) {
        stream_open();
    }
    while (frames > 0) {
        u32 count = frames > MIX_FRAMES ? MIX_FRAMES : frames;
        memset(mix, 0, sizeof(int32_t) * count * 2);
        for (v = 0; v < MAX_VOICES; v++) {
            if (voices[v].used) {
                voice_mix(&voices[v], mix, count);
            }
        }
        for (i = 0; i < count * 2; i++) {
            int32_t s = (int32_t)((int64_t)mix[i] * skies_volume_music() >> 15); /* --music-volume */
            out[i] = (short)(s > 32767 ? 32767 : s < -32768 ? -32768 : s);
        }
        if (stream != NULL && play) {
            SDL_PutAudioStreamData(stream, out, (int)(count * 4));
        }
        if (dump_file != NULL) {
            unsigned char bytes[MIX_FRAMES * 4];
            for (i = 0; i < count * 2; i++) {
                bytes[i * 2] = (unsigned char)out[i];
                bytes[i * 2 + 1] = (unsigned char)((unsigned short)out[i] >> 8);
            }
            fwrite(bytes, 4, count, dump_file);
            dump_frames += count;
            if (dump_frames % RATE < count) {
                dump_header();
            }
        }
        frames -= count;
    }
    if (stream != NULL) {
        SDL_SetAudioStreamFrequencyRatio(stream, ratio);
    }
}

/* --------------------------------------------------------------------------- */
/* Save states (src/features/savestate): what plays, by the recordings' names. A load opens them
 * again; each stream seeks to the voice's place on its next read. */

typedef struct SavedStream {
    float gain, target, step;
    u32 ramp_left;
} SavedStream;

typedef struct SavedVoice {
    char song[24];
    SavedStream streams[1 + MAX_LAYERS];
    u32 position, fade_left;
    int ended, paused, fade_mode, detached;
    float gain, target, step;
} SavedVoice;

typedef struct SavedHandle {
    Handle handle;
    char song[24];
    int voice; /* its place, or -1 */
} SavedHandle;

static void save_voice(const Voice *voice, SavedVoice *saved) {
    int i;
    memset(saved, 0, sizeof(*saved));
    if (!voice->used) {
        return;
    }
    snprintf(saved->song, sizeof(saved->song), "%s", voice->song->name);
    for (i = 0; i < voice->stream_count; i++) {
        const Stream *from = &voice->streams[i];
        saved->streams[i] = (SavedStream){from->gain, from->target, from->step, from->ramp_left};
    }
    saved->position = voice->position;
    saved->fade_left = voice->fade_left;
    saved->ended = voice->ended;
    saved->paused = voice->paused;
    saved->fade_mode = voice->fade_mode;
    saved->detached = voice->detached;
    saved->gain = voice->gain;
    saved->target = voice->target;
    saved->step = voice->step;
}

/* NULL when the folder has no such recording: its handles are then finished, and the game starts
 * what comes next. */
static Voice *load_voice(const SavedVoice *saved) {
    Song *song = saved->song[0] != '\0' ? find_song(saved->song) : NULL;
    Voice *voice = song != NULL ? voice_start(song) : NULL;
    int i;
    if (voice == NULL) {
        return NULL;
    }
    for (i = 0; i < voice->stream_count; i++) {
        Stream *to = &voice->streams[i];
        to->gain = saved->streams[i].gain;
        to->target = saved->streams[i].target;
        to->step = saved->streams[i].step;
        to->ramp_left = saved->streams[i].ramp_left;
    }
    voice->position = saved->position < voice->frames ? saved->position : voice->frames;
    voice->fade_left = saved->fade_left;
    voice->ended = saved->ended;
    voice->paused = saved->paused;
    voice->fade_mode = saved->fade_mode;
    voice->gain = saved->gain;
    voice->target = saved->target;
    voice->step = saved->step;
    return voice;
}

void skies_state_dc_music(SkiesState *state) {
    SavedVoice saved_voices[MAX_VOICES];
    SavedHandle saved_handles[MAX_HANDLES];
    Voice *started[MAX_VOICES];
    int i;

    for (i = 0; i < MAX_VOICES && !skies_state_loading(state); i++) {
        save_voice(&voices[i], &saved_voices[i]);
    }
    for (i = 0; i < MAX_HANDLES && !skies_state_loading(state); i++) {
        memset(&saved_handles[i], 0, sizeof(saved_handles[i]));
        saved_handles[i].handle = handles[i];
        saved_handles[i].voice = handles[i].voice != NULL ? (int)(handles[i].voice - voices) : -1;
        if (handles[i].song != NULL) {
            snprintf(saved_handles[i].song, sizeof(saved_handles[i].song), "%s", handles[i].song->name);
        }
    }
    skies_state_local(state, "Dreamcast voices", saved_voices, sizeof(saved_voices));
    skies_state_local(state, "Dreamcast handles", saved_handles, sizeof(saved_handles));
    SKIES_STATE_VALUE(state, next_handle);
    SKIES_STATE_VALUE(state, rate_carry);
    if (!skies_state_loading(state)) {
        return;
    }
    for (i = 0; i < MAX_VOICES; i++) {
        voice_free(&voices[i]);
    }
    for (i = 0; i < MAX_VOICES; i++) {
        started[i] = load_voice(&saved_voices[i]);
    }
    for (i = 0; i < MAX_VOICES; i++) {
        if (started[i] != NULL) {
            started[i]->detached = saved_voices[i].detached; /* last: a detached one gives way to a new one */
        }
    }
    for (i = 0; i < MAX_HANDLES; i++) {
        const SavedHandle *saved = &saved_handles[i];
        Song *song = saved->song[0] != '\0' ? find_song(saved->song) : NULL;
        memset(&handles[i], 0, sizeof(handles[i]));
        if (saved->handle.id == 0 || song == NULL) {
            continue; /* no such handle: to the game its song is over */
        }
        handles[i] = saved->handle;
        handles[i].song = song;
        handles[i].voice = saved->voice >= 0 && saved->voice < MAX_VOICES ? started[saved->voice] : NULL;
        handles[i].arrangement = skies_state_pointer(state, saved->handle.arrangement);
        handles[i].parameters = skies_state_pointer(state, saved->handle.parameters);
    }
    if (stream != NULL) {
        SDL_ClearAudioStream(stream); /* what was mixed before the load */
    }
}
