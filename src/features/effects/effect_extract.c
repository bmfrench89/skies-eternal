/*
 * The battle effect files of the player's disc as Lua, in --extract-scripts and
 * --verify-scripts (decision 0028, docs/effect-scripts.md).
 *
 * Nothing converted from a disc is ever committed: the repository holds this converter,
 * and each player runs it on their own disc. <dir>/retail gains:
 *
 *   effects/bchara/<name>_std.lua   one per command table and action record table in
 *   effects/field/<name>_std.lua    bchara/ and field/ (effect_files.h)
 *   effects/battle/<name>_sst.lua   one per stage archive in battle/
 *
 * Each file is written only when it passed every check of skies_effect_convert: the
 * disc's bytes build back to what the game reads, and the Lua builds to the same bytes.
 * --verify-scripts runs every file under effects/ again against the disc and reports
 * each disc file as unchanged, edited (a mod made in place, which the extraction would
 * replace) or broken; it fails on a broken or missing file.
 */

#include "platform.h"
#include "effect_files.h"
#include "effect_lua.h"
#include "scripting.h"

#include "lua.h"

#include <dolphin/dvd.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::effects"

static void report(int level, const char *message) {
    SkiesLogLevel levels[] = {SKIES_LOG_INFO, SKIES_LOG_WARNING, SKIES_LOG_ERROR};
    skies_log(levels[level < 0 || level > 2 ? 2 : level], MODULE, "%s", message);
}

typedef struct Pass {
    lua_State *L;
    const char *root;
    int verify;
    int files, failed, written, same, edited, missing, other_disc;
    int formats[4];
} Pass;

typedef void (*Visit)(Pass *pass, const char *disc_path, const char *script, const uint8_t *data, size_t length);

/* Every .std and .sst under one of the disc folders that hold them: visits each, or with no
 * `visit` counts them in `files`. `walked` of them are done, for the progress. */
static void walk(Pass *pass, const char *directory, Visit visit, unsigned int *walked, unsigned int *files) {
    DVDDir dir;
    DVDDirEntry entry;
    if (!DVDOpenDir(directory, &dir)) {
        return;
    }
    while (DVDReadDir(&dir, &entry)) {
        char path[512], script[300];
        size_t length;
        unsigned char *data;
        snprintf(path, sizeof(path), "%s/%s", directory, entry.name);
        if (entry.isDir || !skies_effect_script_path(path, script, sizeof(script))) {
            continue;
        }
        if (visit == NULL) {
            (*files)++;
            continue;
        }
        if (!skies_progress((*walked)++, *files)) {
            break;
        }
        data = skies_disc_read_whole(entry.entryNum, &length);
        if (data == NULL) {
            skies_log(SKIES_LOG_ERROR, MODULE, "cannot read %s", path);
            pass->failed++;
            continue;
        }
        visit(pass, path, script, data, length);
        free(data);
    }
    DVDCloseDir(&dir);
}

static void walk_disc(Pass *pass, Visit visit) {
    static const char *const folders[] = {"/bchara", "/field", "/battle"};
    unsigned int walked = 0, files = 0;
    skies_progress_next_walk();
    for (int i = 0; i < 3; i++) {
        walk(pass, folders[i], NULL, &walked, &files);
    }
    for (int i = 0; i < 3; i++) {
        walk(pass, folders[i], visit, &walked, &files);
    }
}

static void extract_one(Pass *pass, const char *disc_path, const char *script, const uint8_t *data, size_t length) {
    char error[700], target[1400], folder[1400];
    SkiesEffectCounts counts;
    char *text = skies_effect_convert(pass->L, disc_path, data, length, &counts, error, sizeof(error));
    FILE *file;
    if (text == NULL && error[0] == 0) {
        return; /* not an effect file */
    }
    pass->files++;
    if (text == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--extract-scripts: %s", error);
        pass->failed++;
        return;
    }
    pass->formats[counts.format]++;
    snprintf(target, sizeof(target), "%s/effects/%s.lua", pass->root, script);
    snprintf(folder, sizeof(folder), "%s", target);
    *strrchr(folder, '/') = 0;
    file = skies_script_make_folders(folder) ? fopen(target, "wb") : NULL;
    if (file == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "cannot write %s", target);
        pass->failed++;
    } else {
        fputs(text, file);
        fclose(file);
        pass->written++;
    }
    free(text);
}

static char *read_text(const char *path, size_t *length) {
    FILE *file = fopen(path, "rb");
    long n;
    char *text;
    if (file == NULL) {
        return NULL;
    }
    fseek(file, 0, SEEK_END);
    n = ftell(file);
    fseek(file, 0, SEEK_SET);
    text = malloc((size_t)n + 1);
    if (text == NULL || fread(text, 1, (size_t)n, file) != (size_t)n) {
        fclose(file);
        free(text);
        return NULL;
    }
    fclose(file);
    text[n] = 0;
    *length = (size_t)n;
    return text;
}

static void verify_one(Pass *pass, const char *disc_path, const char *script, const uint8_t *data, size_t length) {
    char path[1400], name[400], detail[700];
    size_t text_length;
    char *text;
    int from_this_disc, verdict;
    uint8_t *unpacked;
    size_t unpacked_length;

    unpacked = skies_effect_unpack(data, length, &unpacked_length);
    if (unpacked == NULL || skies_effect_classify(unpacked, unpacked_length, disc_path) == 0) {
        free(unpacked);
        return;
    }
    free(unpacked);
    pass->files++;
    snprintf(path, sizeof(path), "%s/effects/%s.lua", pass->root, script);
    snprintf(name, sizeof(name), "effects/%s.lua", script);
    text = read_text(path, &text_length);
    if (text == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--verify-scripts: %s has no Lua (%s)", disc_path, name);
        pass->missing++;
        return;
    }
    verdict = skies_effect_compare(pass->L, name, text, text_length, disc_path, data, length, &from_this_disc, detail,
                                   sizeof(detail));
    free(text);
    if (!from_this_disc && verdict != SKIES_EFFECT_BROKEN) {
        pass->other_disc++;
    }
    switch (verdict) {
    case SKIES_EFFECT_SAME:
        pass->same++;
        break;
    case SKIES_EFFECT_EDITED:
        skies_log(SKIES_LOG_WARNING, MODULE, "--verify-scripts: %s differs from %s (%s)", name, disc_path, detail);
        pass->edited++;
        break;
    default:
        skies_log(SKIES_LOG_ERROR, MODULE, "--verify-scripts: %s: %s", name, detail);
        pass->failed++;
        break;
    }
}

/* files.<folder>.<name> for every file under effects/, so a file can name another. */
static void add_constant(void *context, const char *path, const char *relative) {
    char name[300];
    size_t n = strlen(relative);
    (void)path;
    if (n > 4 && n < sizeof(name)) {
        snprintf(name, sizeof(name), "%.*s", (int)(n - 4), relative);
        skies_script_add_file_constant(context, name);
    }
}

static int start(Pass *pass, const char *root, int verify) {
    char path[1200];
    memset(pass, 0, sizeof(*pass));
    pass->root = root;
    pass->verify = verify;
    skies_script_set_reporter(report);
    pass->L = skies_effect_open();
    if (pass->L == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "Lua does not start");
        return 0;
    }
    snprintf(path, sizeof(path), "%s/effects", root);
    skies_script_list_files(path, ".lua", add_constant, pass->L);
    return 1;
}

int skies_effect_scripts_extract(const char *root) {
    static Pass pass;
    if (!start(&pass, root, 0)) {
        return 0;
    }
    walk_disc(&pass, extract_one);
    skies_script_close(pass.L);
    skies_log(SKIES_LOG_INFO, MODULE,
              "--extract-scripts: %d battle effect files (%d command tables, %d action record tables, %d stage "
              "archives): %d written, each building back to the bytes the game reads; %d failed",
              pass.files, pass.formats[SKIES_EFFECT_COMMANDS], pass.formats[SKIES_EFFECT_ACTIONS],
              pass.formats[SKIES_EFFECT_STAGE], pass.written, pass.failed);
    return pass.failed == 0;
}

int skies_effect_scripts_verify(const char *root) {
    static Pass pass;
    if (!start(&pass, root, 1)) {
        return 0;
    }
    walk_disc(&pass, verify_one);
    skies_script_close(pass.L);
    skies_log(SKIES_LOG_INFO, MODULE,
              "--verify-scripts: %d battle effect files: %d build to what the game reads of the disc's, %d are "
              "edited, %d have no Lua, %d do not run or build; %d name another disc's file",
              pass.files, pass.same, pass.edited, pass.missing, pass.failed, pass.other_disc);
    return pass.failed == 0 && pass.missing == 0;
}
