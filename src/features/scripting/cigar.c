/*
 * --cigar (docs/restorations.md): Gilder smokes in his introduction, as on the Dreamcast.
 *
 * Legends took the cigar out of the one scene that shows it (me222af20 in
 * field/me222a.sct), in Japan as well as abroad, by deleting script commands and nothing
 * else. Everything they worked on is still on the GameCube discs: the cigar (object 35005,
 * ten vertices and a texture named tabaco, in field/a222af20.mld), Gilder's motion 108, in
 * which he draws on it, and seven smoke effects (field/a222af20_eff.mld). So this needs no
 * Dreamcast disc: it puts the commands back, at the places the Dreamcast script has them.
 * Confirmed: the US disc's scene run with it (2026-12-15, tools/routes/gilder-introduction.*):
 * the cigar, the motion, the smoke and, in the recorded sound, the breath.
 *
 * - Smoke hangs in the cabin (effects 10100, 10001, 10200, 10230) while he talks to his
 *   crew and again when he sits down with Vyse.
 * - The cigar is shown in each cut after the first three; in the close-up it is attached to
 *   node 1075 of his model, and let go at the end of the scene.
 * - In the close-up, between his first and second lines, he draws on it (motion 108) and
 *   blows the smoke out (10902), and it goes on smoking in his hand (10900, 11000, 11002).
 *   His first line then waits for the button by itself, as on the Dreamcast, where Legends
 *   runs it into the second.
 * - The sound of him breathing out (number 8 of the scene's bank, e6f020) plays with it; the
 *   GameCube's bank still has it.
 *
 * The lines are found in the scene's Lua as fs_decompile writes it, each by its function and
 * its start; on a script where one is not there exactly once, nothing is changed.
 */

#include "cigar.h"

#include <stdio.h>
#include <string.h>

typedef enum Place { BEFORE, AFTER, REPLACE } Place;

typedef struct Edit {
    const char *function; /* the entry the line is in */
    const char *line;     /* how the line starts, without its indentation */
    Place place;
    const char *added;    /* lines, each ending in a newline, indented as a function's body */
} Edit;

/* In the order of the script. Two edits of one line are applied in this order. */
static const Edit edits[] = {
    {"me222af20", "notify_record_actors(10010)", BEFORE,
     "  notify_record_actors(10100)\n"
     "  notify_record_actors(10200)\n"
     "  notify_record_actors(10230)\n"
     "  notify_record_actors(10900)\n"
     "  notify_record_actors(10902)\n"
     "  notify_record_actors(11000)\n"
     "  notify_record_actors(11002)\n"
     "  notify_record_actors(10001)\n"},
    /* Smoke in the cabin. */
    {"f20cut1", "camera_set_pose(", AFTER,
     "  queue_type9_tag1({10100})\n"
     "  queue_type9_tag1({10001})\n"},
    {"f20cut1", "later(110, ", BEFORE, "  queue_type9_tag2({10001})\n"},
    {"f20cut1", "return", BEFORE,
     "  go.queue_type9_tag2({10100})\n"
     "  go.queue_type9_tag2({10001})\n"},
    {"f20cut2", "go.camera_fov(60)", BEFORE, "  go.queue_type9_tag1({10200, 10230})\n"},
    {"f20cut3", "camera_set_pose(", BEFORE, "  go.queue_type9_tag1({10200, 10230})\n"},
    {"f20cut3bMES", "return", BEFORE, "  go.queue_type9_tag2({10230})\n"},
    /* The cigar, shown with the people of each cut. */
    {"f20cut4", "create_objects_tag1e(0, 30005, 31500)", BEFORE, "  create_objects_tag1d(0, 35005)\n"},
    {"f20cut5", "go.create_objects_tag1d(0, 30005, 31500)", BEFORE, "  go.create_objects_tag1d(0, 35005)\n"},
    {"f20cut7", "go.create_objects_tag1d(0, 30000, 31002, 31600)", AFTER, "  go.create_objects_tag1d(0, 35005)\n"},
    {"f20cut8", "post_type6_tag1a(30005, 31500)", BEFORE, "  queue_type9_tag1({10100})\n"},
    {"f20cut8", "create_objects_tag1e(0, 31001, ", AFTER, "  create_objects_tag1d(0, 35005)\n"},
    {"f20cut8CAM", "return", BEFORE, "  queue_type9_tag2({10100})\n"},
    /* The close-up. */
    {"f20cut9", "create_objects_tag1e(0, 31001, ", BEFORE, "  create_objects_tag1d(0, 35005)\n"},
    {"f20cut9", "create_objects_tag1e(0, 31001, ", AFTER,
     "  post_type6_tag19(30005, 1075, 35005, -0.3, 0, 0, -5, 0, -30)\n"},
    {"f20cut9", "say(text.MF0200017, unset)", REPLACE,
     "  say(text.MF0200017, 1)\n"
     "  stop_sound_request_from3(var.v54)\n"
     "  sound_effect_priority(1, 6, 8, 1)\n"
     "  var.v54 = var.v14\n"
     "  go.post_object_tag22(30005, 0, -3, 0, 0, 2, 20)\n"
     "  go.post_type6_tag20(30005, 108, none, 1, 15, 0)\n"
     "  wait(20)\n"
     "  face(party.gilder, 6)\n"
     "  wait(20)\n"
     "  queue_type9_tag1({10900})\n"
     "  wait(50)\n"
     "  queue_type9_tag1({10902})\n"
     "  wait(25)\n"
     "  queue_type9_tag2({10902})\n"
     "  face(party.gilder, 1)\n"},
    {"f20cut9", "say(text.MF0200018, ", AFTER,
     "  go.post_type6_tag20(30005, 107, none, 1, 15, 1)\n"
     "  wait(8)\n"
     "  post_object_tag22(30005, 0, -10, 10, 0, none, 6)\n"
     "  face(party.gilder, 6)\n"
     "  wait(1)\n"
     "  face(party.gilder, 11)\n"},
    {"f20cut10_0", "camera_set_pose(", BEFORE,
     "  go.queue_type9_tag2({10900})\n"
     "  go.queue_type9_tag1({11000})\n"},
    {"f20cut10_0", "return", BEFORE, "  go.queue_type9_tag2({11000})\n"},
    {"f20cut10_1", "go.post_object_tag04(31001, ", BEFORE,
     "  go.queue_type9_tag2({10900})\n"
     "  go.queue_type9_tag1({11002})\n"},
    {"f20cut10_1", "return", BEFORE, "  go.queue_type9_tag2({11002})\n"},
    /* Put away. */
    {"f20cutend", "camera_end()", AFTER, "  post_type6_tag1a(30005, 35005)\n"},
    {"f20cutend", "create_event_object(35005)", AFTER,
     "  activate_members(10100)\n"
     "  activate_members(10200)\n"
     "  activate_members(10230)\n"
     "  activate_members(10900)\n"
     "  activate_members(10902)\n"
     "  activate_members(11000)\n"
     "  activate_members(11002)\n"},
};

#define EDITS (sizeof(edits) / sizeof(edits[0]))

static int starts_with(const char *at, const char *end, const char *want) {
    size_t n = strlen(want);
    return (size_t)(end - at) >= n && memcmp(at, want, n) == 0;
}

/* The function's name when [at, end) is the line that opens it ("function NAME()"), copied
 * into `name`; a `local function` too, since no edit is in one and it ends the last. */
static int opens_function(const char *at, const char *end, char *name, size_t size) {
    if (starts_with(at, end, "local ")) {
        at += strlen("local ");
    }
    if (!starts_with(at, end, "function ")) {
        return 0;
    }
    at += strlen("function ");
    size_t n = 0;
    while (at + n < end && at[n] != '(') {
        n++;
    }
    if (n >= size) {
        n = size - 1;
    }
    memcpy(name, at, n);
    name[n] = 0;
    return 1;
}

int skies_cigar_patch(const char *lua, size_t length, FsBuffer *out, char *error, size_t size) {
    const char *limit = lua + length;
    char function[64] = "";
    int found[EDITS] = {0};

    out->length = 0;
    for (const char *at = lua; at < limit;) {
        const char *newline = memchr(at, '\n', (size_t)(limit - at));
        const char *end = newline != NULL ? newline : limit;
        const char *next = newline != NULL ? newline + 1 : limit;
        const char *text = at;
        int replaced = 0;

        if (*at != ' ') {
            opens_function(at, end, function, sizeof(function));
        }
        while (text < end && *text == ' ') {
            text++;
        }
        /* The edits of this line; the script has a few thousand lines and the table 24. */
        int matches[EDITS];
        for (size_t i = 0; i < EDITS; i++) {
            matches[i] = strcmp(edits[i].function, function) == 0 && starts_with(text, end, edits[i].line);
            found[i] += matches[i];
            if (matches[i] && edits[i].place != AFTER) {
                fs_buffer_add(out, edits[i].added, strlen(edits[i].added));
                replaced |= edits[i].place == REPLACE;
            }
        }
        if (!replaced) {
            fs_buffer_add(out, at, (size_t)(next - at));
        }
        for (size_t i = 0; i < EDITS; i++) {
            if (matches[i] && edits[i].place == AFTER) {
                fs_buffer_add(out, edits[i].added, strlen(edits[i].added));
            }
        }
        at = next;
    }
    for (size_t i = 0; i < EDITS; i++) {
        if (found[i] != 1) {
            snprintf(error, size, "%s has the line \"%s\" %d times, not once", edits[i].function, edits[i].line,
                     found[i]);
            return 0;
        }
    }
    return 1;
}
