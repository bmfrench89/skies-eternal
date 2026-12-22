/*
 * The voices: English or Japanese (voices.h, docs/language.md).
 *
 * The Japanese Legends disc (GEAJ8P) is the US game with Japanese text and voices: its
 * scenes ask for the same sound files by the same names (the research thread's comparison
 * of the two discs, 2026-12-14: the 258 field scripts match once their text is set aside,
 * and no sound code differs between the executables). Japanese voices are therefore the
 * Japanese disc's voice files served in place of the US disc's, through the DVD overlay;
 * the game's sound code loads them as it loads the US ones, sizing its buffers by each
 * file's length (sound_track_load_stream, audio_stream_request).
 */

#include "voices.h"

#include "disc_source.h"
#include "platform.h"

#include <stdio.h>
#include <string.h>

#define MODULE "skies::voices"

static char wanted[8] = "en";
static int japanese; /* the Japanese voices play */

void skies_voices_configure(const char *code) { snprintf(wanted, sizeof(wanted), "%s", code != NULL ? code : "en"); }

const char *skies_voices_code(void) { return japanese ? "ja" : "en"; }

void skies_voices_open(void) {
    if (strcmp(wanted, "en") == 0 || wanted[0] == 0) {
        return;
    }
    if (strcmp(wanted, "ja") != 0) {
        skies_log(SKIES_LOG_WARNING, MODULE, "--voices %s: no such voices (en, ja): the English voices play", wanted);
        return;
    }
    if (skies_disc_path(SKIES_DISC_JP)[0] == 0) {
        skies_log(SKIES_LOG_WARNING, MODULE,
                  "--voices ja needs the Japanese disc (--jp-disc <image>): the English voices play");
        return;
    }
    if (skies_disc_get(SKIES_DISC_JP) == NULL) {
        skies_log(SKIES_LOG_WARNING, MODULE, "--voices ja: the Japanese disc could not be used: the English voices play");
        return;
    }
    japanese = 1;
    skies_log(SKIES_LOG_INFO, MODULE, "voices: Japanese, from %s", skies_disc_path(SKIES_DISC_JP));
}

/*
 * Which of the Japanese disc's files the Japanese voices take: everything in /sound/ but the
 * title music. Measured on the two discs (2026-12-14), the 1,799 sound files have the same
 * names on both (the case differs in a few: the US b702xxxx_L.dsp is b702xxxx_l.dsp there,
 * which the overlay's case-blind lookup takes in its stride), and the voices are
 *
 * - the streams: the party's battle lines (141_l.dsp to 661_r.dsp, recorded at 37,800 Hz
 *   where the US ones are 22,050), the scenes' lines (b702xxxx), ko00xx and f71000xx;
 * - the sample banks stv* (battle voices) and cr*, whose sample ids differ from the US
 *   banks'. MusyX numbers samples across every bank loaded at once, and the Japanese stv
 *   and cr ids land on ids the US f7000000, f3 and m banks use, so the banks come from the
 *   Japanese disc together: the rest are the US banks with their samples renumbered (the
 *   same sounds), and the enemy banks (e6*) also carry some sounds at a higher rate.
 *
 * The title and opening music, m01_l.dsp to m04_r.dsp, are the one other difference (the
 * Japanese disc's at 44,100 Hz): music, not voices, so the US disc's play.
 */
static int title_music(const char *name) {
    return (name[0] == 'm' || name[0] == 'M') && name[1] == '0' && name[2] >= '1' && name[2] <= '4' &&
           name[3] == '_' && skies_disc_same_text(name + 5, ".dsp", 5);
}

static int voice_file(const char *path) {
    const char *name = path + 7;
    return skies_disc_same_text(path, "/sound/", 7) && strchr(name, '/') == NULL && !title_music(name);
}

int skies_voices_borrows(const char *path) { return voice_file(path); }

void skies_voices_files(SkiesLanguageFileVisitor visit, void *context) {
    int lent;
    if (!japanese) {
        return;
    }
    lent = skies_disc_files(skies_disc_get(SKIES_DISC_JP), voice_file, visit, context);
    skies_log(SKIES_LOG_INFO, MODULE, "Japanese voices: %d files from the Japanese disc", lent);
}
