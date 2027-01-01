/*
 * The player's own volumes (--music-volume, --effects-volume; docs/audio.md, "Volume"): how loud
 * the music is, and how loud everything else, in percent of what the game makes.
 *
 * They are laid on where the host DSP mixes each voice (src/host/dsp.c) and where the Dreamcast
 * soundtrack is mixed (dc_music.c), not through MusyX's faders, which the game moves for its own
 * fades. So nothing the game or a save state holds changes, a fade still ends where it did, and a
 * new volume is heard at once.
 *
 * MusyX can't tell the two apart: it has a fader for music and one for effects, but this game plays
 * every effect as a sequence too (sound_effect_play), so all of it is music to MusyX. What a voice
 * belongs to is read from the tables instead:
 *
 * - a stream's voice (musyx_stream.h) belongs to the file the sound manager streams: /sound/m0N is
 *   music (the title's m02, the ending's m04), anything else a voice or a scene's sound;
 * - any other voice plays a note of one of the eight sequences. MusyX gives each a volume group of
 *   its own (23 and up, seqStartPlay), and the sequence's arrangement lies in the bank it came from
 *   (sound_tracks), whose name says what it is: m02xx to m04xx are the songs
 *   (sound_track_index_from_name), the rest effects.
 */

#include "../../game/include/guest.h"
#include "../../game/include/musyx_dspctrl_types.h"
#include "../../game/include/musyx_sequence_types.h"
#include "../../game/include/musyx_stream.h"
#include "../../game/include/musyx_synth_voice_full_types.h"
#include "../../game/include/sound_records.h"

#include "platform.h"

#include <stdint.h>

#define MODULE "skies::volume"
#define FULL 32768
#define STEP (FULL / 40) /* the most a volume moves in a sound frame (5 ms): a fifth of a second from silent to full */
#define FIRST_SEQUENCE_GROUP 23
#define SEQUENCES 8
#define TRACKS 11

extern DspVoice *lbl_80347D8C;               /* the DSP's voices, each with its parameter block */
extern MusyxSynthVoice *lbl_80347CB0;        /* MusyX's, by the same index */
extern u8 lbl_8032B388[];                    /* synthInfo: how many there are is at +0x210 */
extern SoundTrack sound_tracks[];
extern AudioStreamPool audio_stream_pool;
extern AudioStreamRequest audio_stream_requests[2];
extern char audio_stream_left_names[2][0x20];

enum { MUSIC, EFFECTS, KINDS };
static int wanted[KINDS] = {FULL, FULL}, gains[KINDS] = {FULL, FULL};

/* A percent as a gain: its square, as MusyX and the Dreamcast's driver take a volume, so that half sounds about half as loud. */
static int gain_of(int percent) { return FULL * percent / 100 * percent / 100; }

int skies_volume_set(int music, int effects) {
    if (music < 0 || music > 100 || effects < 0 || effects > 100) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--music-volume %d, --effects-volume %d: expected a percent, 0 to 100", music,
                  effects);
        return 0;
    }
    wanted[MUSIC] = gain_of(music);
    wanted[EFFECTS] = gain_of(effects);
    return 1;
}

/* Once a sound frame: each gain goes toward what is asked for in small steps, which don't click. */
void skies_volume_frame(void) {
    for (int kind = 0; kind < KINDS; kind++) {
        const int off = wanted[kind] - gains[kind];
        gains[kind] += off > STEP ? STEP : off < -STEP ? -STEP : off;
    }
}

int skies_volume_music(void) { return gains[MUSIC]; }
int skies_volume_turned_down(void) { return gains[MUSIC] != FULL || gains[EFFECTS] != FULL; }

/* Whether a file of /sound is a song: m0 and a number. (The m5 banks are effects.) */
static int is_song(const char *path) {
    const char *name = path;
    for (; *path != '\0'; path++) {
        if (*path == '/') {
            name = path + 1;
        }
    }
    return (name[0] == 'm' || name[0] == 'M') && name[1] == '0';
}

static int stream_kind(const StreamInfo *info) {
    for (int i = 0; i < 4; i++) {
        const AudioStream *stream = &audio_stream_pool.streams[i];
        if (stream->state != 0 && stream->musyx_handle == info->streamId && stream->channel != 0) {
            /* The channel's own file_name is cleared as the stream starts; the name stays in its buffer. */
            const int request = HOST(stream->channel) >= (void *)&audio_stream_requests[1];
            return is_song(audio_stream_left_names[request]) ? MUSIC : EFFECTS;
        }
    }
    return EFFECTS;
}

static int sequence_kind(const SequenceInstance *sequence) {
    const uintptr_t at = (uintptr_t)sequence->arrangement;
    const SoundTrack *bank = NULL;
    uintptr_t start = 0;
    for (int i = 0; i < TRACKS; i++) {
        const SoundTrack *track = &sound_tracks[i];
        if (track->state >= 0 && track->table != 0) {
            const uintptr_t table = (uintptr_t)HOST(track->table);
            if (table <= at && table >= start) { /* the bank it lies in is the last that starts before it */
                start = table;
                bank = track;
            }
        }
    }
    return bank != NULL && is_song(bank->name) ? MUSIC : EFFECTS;
}

static int voice_kind(u32 voice) {
    for (int i = 0; i < 64; i++) {
        /* 1 starting, 2 playing; 3 is one without a voice now, which still names the last it had. */
        if ((lbl_8032C730[i].state == 1 || lbl_8032C730[i].state == 2) && lbl_8032C730[i].voice == voice) {
            return stream_kind(&lbl_8032C730[i]);
        }
    }
    {
        const u32 sequence = (u32)lbl_80347CB0[voice].prefix.volumeGroup - FIRST_SEQUENCE_GROUP;
        return sequence < SEQUENCES ? sequence_kind(&lbl_8031ED08[sequence]) : EFFECTS;
    }
}

/*
 * skies_volume_voice (port; the host DSP, for each voice of each sound frame).
 * Game: none.
 * In: the voice's parameter block.
 * Out: its gain in 32768ths, FULL for all of them while both volumes are 100%.
 * Side effects: none.
 */
int skies_volume_voice(const void *parameter_block) {
    if (gains[MUSIC] == gains[EFFECTS]) {
        return gains[MUSIC];
    }
    for (u32 voice = 0; voice < lbl_8032B388[0x210]; voice++) {
        if ((const void *)lbl_80347D8C[voice].parameter_block == parameter_block) {
            return gains[voice_kind(voice)];
        }
    }
    return gains[EFFECTS];
}
