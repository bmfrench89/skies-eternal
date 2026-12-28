/*
 * Lip sync (--lip-sync <dir>, docs/lip-sync.md): while a character's line types out in the
 * dialog box, their face swaps between the expression the scene chose and a painted
 * open-mouth version of it, in time with the text. Off by default; the console never
 * moves a mouth (docs/game/faces.md).
 *
 * How the game draws a face: every face is one painted texture with the eyes and mouth in
 * it, named tkCCCVVV for party member CCC (000 Vyse, 001 Aika, 002 Fina, 003 Drachma, 004
 * Enrique, 005 Gilder) and expression VVV, and mostly tcNNNNVV for other characters. An
 * event script changes an expression by copying another entry over the face entry of the
 * actor's texture list (script_cmd_copy_model_vector), once per line. Nothing changes while the text types.
 *
 * What this adds: <dir> holds, for each face that has one, an open-mouth painting named
 * after the game's texture and its size, <name>_<w>x<h>.png (tk000192_128x128.png), at
 * any resolution. tools/textures/mouths.py paints them on the user's machine from their
 * own disc (and texture pack); nothing is committed. The dialog box (message_window_task_step) reports
 * each step: the speaker's name as shown, whether the text is typing, and the last
 * character shown, which sets the rhythm: the mouth opens on a vowel and closes after a
 * few frames. The model texture bind (material_bind_list_texture) asks skies_lip_sync_bind about each
 * texture; for a face of the speaker that has art, on the frames the mouth is open, it
 * binds the art instead. A face without art stays as the game draws it.
 *
 * Speakers: the dialog box names the speaker in text, between Shift-JIS brackets
 * (0x8173 "Vyse" 0x8174; in a European language, 0xAB and 0xBB), with no link to an
 * actor, so a name is matched to the first characters of its face textures' names. A character can have more than one face set:
 * the party's field faces are tkCCCVVV, but event models (the deck scenes of the opening)
 * carry an htCCCVVV set. The party is built in; <dir>/speakers.txt adds or overrides
 * names, one per line: the name as shown, then whitespace, then the prefixes, separated
 * by commas ("Alfonso tc9001"). A prefix also matches a character's textures that
 * aren't faces (Alfonso's tc900110 is a jewel); only names with art are ever swapped.
 *
 * SKIES_LIP_SYNC holds the tunables: open=<frames>,closed=<frames> (4 and 3 by default),
 * log=1 for a line per change of speaker and mouth, and learn=<file> to find other
 * characters' faces: it appends a row for each line a named speaker starts and for each
 * expression a scene sets (script_cmd_copy_model_vector, with the actor's whole expression list), which
 * tools/textures/speakers.py pairs up into speakers.txt and the faces to paint. Put it
 * last: the file name runs to the end of the setting.
 */

#include "../savestate/save_state.h"
#include "platform.h"
#include "../language/language.h"
#include "../language/language_mod.h"
#include "../../game/include/guest.h"
#include "../../game/include/render_texture.h"

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::lipsync"

/* The SDK's GXInitTexObj as the game calls it (src/sdk/gx_objects.c): a game texture
 * object is the game's storage, tagged to an aurora object there. The game's texture
 * headers define their own GXTexObj, so aurora's GX header (and its enum names) can't be
 * included here; the value is aurora's (dolphin/gx/GXEnum.h). */
extern void fn_8024FDD0(void *game, void *image, int width, int height, int format, int wrap_s, int wrap_t,
                        int mipmap);
enum { TF_RGBA8_PC = 0x46 };

typedef struct Speaker {
    char name[48];   /* as the dialog box shows it */
    char prefix[48]; /* the starts of the speaker's texture names, comma-separated */
} Speaker;

#define SPEAKER_MAX 256
static Speaker speakers[SPEAKER_MAX];
static int speaker_count;

static const char *const party[][2] = {
    {"Vyse", "tk000,ht000"},    {"Aika", "tk001,ht001"},   {"Fina", "tk002,ht002"},
    {"Drachma", "tk003,ht003"}, {"Enrique", "tk004,ht004"}, {"Gilder", "tk005,ht005"},
};

/* A face's art, loaded when its speaker first talks and kept (least recently used out). */
typedef struct Art {
    char name[16];           /* the game's texture name */
    unsigned int width;      /* the game texture's size, which the file name carries */
    unsigned int height;
    int missing;             /* no file: the face stays as the game draws it */
    unsigned char *pixels;   /* RGBA rows, one level */
    unsigned int art_width;
    unsigned int art_height;
    unsigned int used;
} Art;

#define ART_MAX 96          /* names tried, with or without a file */
#define ART_LOADED_MAX 32   /* of which kept in memory, about 1.4 MB each at 512 */
static Art arts[ART_MAX];
static unsigned int art_clock;

int skies_lip_sync_enabled;
static char art_dir[1024];

static unsigned int open_frames = 4;
static unsigned int closed_frames = 3;
static int log_changes;
static FILE *learn_file;
static int was_typing;

/* The dialog box's last report. */
static int current = -1;          /* the speaker, -1 for none or a name not in the table */
static int talking;
static int mouth_open;
static unsigned int mouth_frames; /* frames in the current mouth state */
static unsigned int note_frame;
static int noted;

/* ------------------------------------------------------------------------- */
/* Speakers */

static void add_speaker(const char *name, const char *prefix) {
    Speaker *s = NULL;
    for (int i = 0; i < speaker_count; i++) {
        if (strcmp(speakers[i].name, name) == 0) {
            s = &speakers[i];
            break;
        }
    }
    if (s == NULL) {
        if (speaker_count == SPEAKER_MAX) {
            skies_log(SKIES_LOG_WARNING, MODULE, "speakers.txt: more than %d speakers; %s left out", SPEAKER_MAX,
                      name);
            return;
        }
        s = &speakers[speaker_count++];
    }
    snprintf(s->name, sizeof(s->name), "%s", name);
    snprintf(s->prefix, sizeof(s->prefix), "%s", prefix);
    for (char *c = s->name; *c != '\0'; c++) {
        if (*c == ' ') {
            *c = 0x7F; /* the dialog box writes a space in a name as 0x7F ("De Loco") */
        }
    }
}

/* <dir>/speakers.txt: "<name as shown> <prefix>[,<prefix>...]" per line; # starts a
 * comment. The prefixes are the last word, so a name may have spaces (written as a space
 * or as the box's own 0x7F). */
static int read_speakers(void) {
    char path[1100];
    char line[256];
    FILE *file;
    int count = 0;

    snprintf(path, sizeof(path), "%s/speakers.txt", art_dir);
    file = fopen(path, "r");
    if (file == NULL) {
        return -1;
    }
    while (fgets(line, sizeof(line), file) != NULL) {
        char *hash = strchr(line, '#');
        char *end;
        char *prefix;
        if (hash != NULL) {
            *hash = '\0';
        }
        end = line + strlen(line);
        while (end > line && isspace((unsigned char)end[-1])) {
            *--end = '\0';
        }
        prefix = end;
        while (prefix > line && !isspace((unsigned char)prefix[-1])) {
            prefix--;
        }
        if (prefix == line || *prefix == '\0') {
            continue; /* a blank line, or a name with no prefix */
        }
        end = prefix;
        while (end > line && isspace((unsigned char)end[-1])) {
            *--end = '\0';
        }
        add_speaker(line, prefix);
        count++;
    }
    fclose(file);
    return count;
}

void skies_lip_sync_enable(const char *dir) {
    const char *tunables = getenv("SKIES_LIP_SYNC");
    int read;

    if (dir == NULL) {
        skies_lip_sync_enabled = 0;
        return;
    }
    if (strcmp(art_dir, dir) == 0) {
        skies_lip_sync_enabled = 1; /* turned off and on again: all of it is read */
        return;
    }
    snprintf(art_dir, sizeof(art_dir), "%s", dir);
    for (size_t i = 0; i < sizeof(party) / sizeof(party[0]); i++) {
        add_speaker(party[i][0], party[i][1]);
    }
    read = read_speakers();
    if (tunables != NULL) {
        const char *p;
        if ((p = strstr(tunables, "open=")) != NULL && atoi(p + 5) > 0) {
            open_frames = (unsigned int)atoi(p + 5);
        }
        if ((p = strstr(tunables, "closed=")) != NULL && atoi(p + 7) > 0) {
            closed_frames = (unsigned int)atoi(p + 7);
        }
        if ((p = strstr(tunables, "log=")) != NULL) {
            log_changes = atoi(p + 4);
        }
        if ((p = strstr(tunables, "learn=")) != NULL && p[6] != '\0') {
            learn_file = fopen(p + 6, "a");
            if (learn_file == NULL) {
                skies_log(SKIES_LOG_WARNING, MODULE, "learn: cannot open %s", p + 6);
            }
        }
    }
    skies_lip_sync_enabled = 1;
    skies_log(SKIES_LOG_INFO, MODULE, "lip sync: open-mouth art from %s; %d speakers (%s)", art_dir, speaker_count,
              read < 0 ? "the party; no speakers.txt" : "the party and speakers.txt");
}

/* ------------------------------------------------------------------------- */
/* The dialog box */

/* Whether a texture name starts with one of a speaker's prefixes. */
static int speaker_texture(const Speaker *speaker, const char *name) {
    const char *prefix = speaker->prefix;
    while (*prefix != '\0') {
        size_t length = strcspn(prefix, ",");
        if (length > 0 && strncmp(name, prefix, length) == 0) {
            return 1;
        }
        prefix += length;
        if (*prefix == ',') {
            prefix++;
        }
    }
    return 0;
}

static int is_vowel(unsigned int character) {
    if (skies_language_is_mod()) {
        return skies_letter_sound(skies_text_page_unicode(character)) == SKIES_SOUND_VOWEL;
    }
    return character != 0 && character < 0x80 && strchr("aeiouyAEIOUY", (int)character) != NULL;
}

static int is_letter(unsigned int character) {
    if (skies_language_is_mod()) {
        return skies_letter_sound(skies_text_page_unicode(character)) != SKIES_SOUND_NONE;
    }
    return character < 0x80 && isalpha((int)character);
}

/*
 * Called by the dialog box (message_window_task_step, src/engine/text/message_window.c) after each step
 * that types text: the speaker's name as shown ("" for none), whether characters are
 * still being revealed, and the last character shown (a Shift-JIS code, 0 for none).
 * Sets the mouth for this frame's draws.
 */
void skies_lip_sync_note(const char *speaker, int typing, unsigned int character) {
    int who = -1;
    int was_open = mouth_open;
    int was_current = current;

    if (speaker != NULL) {
        /* Past the opening bracket: a double-byte Shift-JIS character, or the European
         * text's single byte (decision 0046). */
        if (skies_language_text_encoding() != SKIES_TEXT_SHIFT_JIS) {
            speaker += (unsigned char)speaker[0] == 0xAB;
        } else {
            while ((unsigned char)speaker[0] >= 0x80 && speaker[1] != '\0') {
                speaker += 2;
            }
        }
        if (skies_language_is_mod()) {
            /* The art is found by the English name, which a language mod may have changed. */
            const char *close = strchr(speaker, 0xBB);
            const char *english = skies_language_mod_speaker(speaker, close != NULL ? (size_t)(close - speaker)
                                                                                    : strlen(speaker));
            speaker = english != NULL ? english : speaker;
        }
        for (int s = 0; s < speaker_count && speaker[0] != '\0'; s++) {
            size_t length = strlen(speakers[s].name);
            /* The name, then the end or the closing bracket. */
            if (strncmp(speaker, speakers[s].name, length) == 0 &&
                (speaker[length] == '\0' || (unsigned char)speaker[length] == 0xBB ||
                 (skies_language_text_encoding() == SKIES_TEXT_SHIFT_JIS &&
                  (unsigned char)speaker[length] >= 0x80))) {
                who = s;
                break;
            }
        }
    }
    note_frame = skies_vi_frames();
    noted = 1;
    if (learn_file != NULL && typing && !was_typing && speaker != NULL && speaker[0] != '\0') {
        /* A line starts: the name as shown, up to its closing bracket. */
        size_t length = 0;
        while (speaker[length] != '\0' && (unsigned char)speaker[length] != 0xBB &&
               (skies_language_text_encoding() != SKIES_TEXT_SHIFT_JIS || (unsigned char)speaker[length] < 0x80) &&
               length < 64) {
            length++;
        }
        fprintf(learn_file, "line\t%u\t%.*s\n", note_frame, (int)length, speaker);
        fflush(learn_file);
    }
    was_typing = typing;
    talking = typing && who >= 0;
    if (!talking) {
        current = who;
        mouth_open = 0;
        mouth_frames = 0;
    } else {
        if (who != current) {
            mouth_open = 0;
            mouth_frames = closed_frames;
        }
        current = who;
        mouth_frames++;
        if (mouth_open) {
            /* Hold it open a few frames, longer through a run of vowels. */
            if (mouth_frames >= open_frames && (!is_vowel(character) || mouth_frames >= 2 * open_frames)) {
                mouth_open = 0;
                mouth_frames = 0;
            }
        } else if (mouth_frames >= closed_frames &&
                   (is_vowel(character) ||
                    (mouth_frames >= 2 * closed_frames && is_letter(character)))) {
            mouth_open = 1;
            mouth_frames = 0;
        }
    }
    if (log_changes && (mouth_open != was_open || current != was_current)) {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s %s", note_frame,
                  current >= 0 ? speakers[current].name : "(nobody)", mouth_open ? "open" : "closed");
    }
}

/*
 * Called by script command 3 (script_cmd_copy_model_vector, src/game/field/script_targets.c) after it sets
 * an expression, when learn= is on: the actor's expression list (count 12-byte texture
 * name records, retail layout) and the face entry now shown. Appends one row: the frame,
 * the face shown, and every name in the list.
 */
void skies_lip_sync_expression(const void *entries, unsigned int count, const void *face) {
    const TextureName *list = (const TextureName *)entries;
    const TextureName *shown = (const TextureName *)face;
    const char *name;

    if (learn_file == NULL || list == NULL || shown == NULL) {
        return;
    }
    name = (const char *)HOST(shown->name_00);
    fprintf(learn_file, "expression\t%u\t%.15s\t", skies_vi_frames(), name != NULL ? name : "");
    for (unsigned int i = 0; i < count && i < 256; i++) {
        name = (const char *)HOST(list[i].name_00);
        fprintf(learn_file, "%s%.15s", i == 0 ? "" : ",", name != NULL ? name : "");
    }
    fputc('\n', learn_file);
    fflush(learn_file);
}

/* ------------------------------------------------------------------------- */
/* The art */

static unsigned char *read_file(const char *path, unsigned long *size) {
    FILE *file = fopen(path, "rb");
    unsigned char *bytes;
    long length;

    if (file == NULL) {
        return NULL;
    }
    if (fseek(file, 0, SEEK_END) != 0 || (length = ftell(file)) <= 0 || fseek(file, 0, SEEK_SET) != 0 ||
        (bytes = malloc((size_t)length)) == NULL) {
        fclose(file);
        return NULL;
    }
    if (fread(bytes, 1, (size_t)length, file) != (size_t)length) {
        free(bytes);
        fclose(file);
        return NULL;
    }
    fclose(file);
    *size = (unsigned long)length;
    return bytes;
}

static void unload_oldest(void) {
    int loaded = 0;
    Art *oldest = NULL;
    for (int i = 0; i < ART_MAX; i++) {
        if (arts[i].pixels != NULL) {
            loaded++;
            if (oldest == NULL || arts[i].used < oldest->used) {
                oldest = &arts[i];
            }
        }
    }
    if (loaded >= ART_LOADED_MAX && oldest != NULL) {
        free(oldest->pixels);
        oldest->pixels = NULL;
        oldest->name[0] = '\0'; /* forget it: it loads again if it shows again */
    }
}

/* The art for a face, loading it the first time; NULL when there is none. */
static Art *art_for(const char *name, unsigned int width, unsigned int height) {
    Art *slot = NULL;
    char path[1200];
    unsigned char *png;
    unsigned char *pixels;
    unsigned long size = 0;
    unsigned int art_width = 0;
    unsigned int art_height = 0;

    for (int i = 0; i < ART_MAX; i++) {
        Art *a = &arts[i];
        if (a->name[0] != '\0' && a->width == width && a->height == height && strcmp(a->name, name) == 0) {
            a->used = ++art_clock;
            return a->missing ? NULL : a;
        }
        if (slot == NULL || a->name[0] == '\0' || (slot->name[0] != '\0' && a->used < slot->used)) {
            slot = a;
        }
    }
    unload_oldest();
    if (slot->name[0] != '\0') {
        /* Reuse the least recently used slot (it may be the one unload_oldest just freed). */
        free(slot->pixels);
    }
    memset(slot, 0, sizeof(*slot));
    snprintf(slot->name, sizeof(slot->name), "%s", name);
    slot->width = width;
    slot->height = height;
    slot->used = ++art_clock;
    slot->missing = 1;

    snprintf(path, sizeof(path), "%s/%s_%ux%u.png", art_dir, name, width, height);
    png = read_file(path, &size);
    if (png == NULL) {
        if (log_changes) {
            skies_log(SKIES_LOG_INFO, MODULE, "no open-mouth art for %s_%ux%u", name, width, height);
        }
        return NULL;
    }
    pixels = skies_png_rgba(png, size, &art_width, &art_height);
    free(png);
    if (pixels == NULL) {
        skies_log(SKIES_LOG_WARNING, MODULE, "%s: not a PNG it can read; %s stays as drawn", path, name);
        return NULL;
    }
    slot->pixels = pixels;
    slot->art_width = art_width;
    slot->art_height = art_height;
    slot->missing = 0;
    if (log_changes) {
        skies_log(SKIES_LOG_INFO, MODULE, "loaded %s (%ux%u)", path, art_width, art_height);
    }
    return slot;
}

/*
 * Called by the model texture bind (material_bind_list_texture, src/engine/render/material.c) for each
 * texture it binds while lip sync is on. For a face of the speaker that has art, on a
 * frame the mouth is open, initialises the game texture object with the art
 * (GX_TF_RGBA8_PC, the game's wrap, one level) and returns 1; the caller goes on to set
 * the game's own LOD and filters and loads it. One level, as aurora loads a pack image
 * without mip sidecars, so the open frame is filtered like the pack's closed one (a mip
 * chain here made the eyes flicker softer at a distance on every open frame). Returns 0
 * otherwise, and the game binds its own texture. While the speaker talks, their faces' art is loaded on the
 * closed frames too, so the first open frame doesn't wait for a file.
 */
int skies_lip_sync_bind(const TextureName *name, const TextureImage *image, void *object, int wrap_s, int wrap_t) {
    const char *texture_name;
    const Speaker *speaker;
    Art *art;
    unsigned int frame = skies_vi_frames();

    if (!noted || !talking || current < 0 || frame - note_frame > 1) {
        return 0;
    }
    speaker = &speakers[current];
    texture_name = (const char *)HOST(name->name_00);
    if (texture_name == NULL || !speaker_texture(speaker, texture_name) ||
        strlen(texture_name) >= sizeof(arts[0].name)) {
        return 0;
    }
    art = art_for(texture_name, image->width_0C, image->height_10);
    if (art == NULL || !mouth_open) {
        return 0;
    }
    fn_8024FDD0(object, art->pixels, (int)art->art_width, (int)art->art_height, TF_RGBA8_PC, wrap_s, wrap_t, 0);
    return 1;
}

/* Save states (src/features/savestate): who is talking, and the mouth. */
void skies_state_lip_sync(SkiesState *state) {
    SKIES_STATE_VALUE(state, was_typing);
    SKIES_STATE_VALUE(state, current);
    SKIES_STATE_VALUE(state, talking);
    SKIES_STATE_VALUE(state, mouth_open);
    SKIES_STATE_VALUE(state, mouth_frames);
    SKIES_STATE_VALUE(state, note_frame);
    SKIES_STATE_VALUE(state, noted);
}
