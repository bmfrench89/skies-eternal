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
 * On a script where one of the lines is not there exactly once, nothing is changed
 * (script_edits.h).
 */

#include "cigar.h"

#include "script_edits.h"

/* In the order of the script. */
static const ScriptEdit edits[] = {
    {"me222af20", "notify_record_actors(10010)", EDIT_BEFORE,
     "  notify_record_actors(10100)\n"
     "  notify_record_actors(10200)\n"
     "  notify_record_actors(10230)\n"
     "  notify_record_actors(10900)\n"
     "  notify_record_actors(10902)\n"
     "  notify_record_actors(11000)\n"
     "  notify_record_actors(11002)\n"
     "  notify_record_actors(10001)\n"},
    /* Smoke in the cabin. */
    {"f20cut1", "camera_set_pose(", EDIT_AFTER,
     "  queue_type9_tag1({10100})\n"
     "  queue_type9_tag1({10001})\n"},
    {"f20cut1", "later(110, ", EDIT_BEFORE, "  queue_type9_tag2({10001})\n"},
    {"f20cut1", "return", EDIT_BEFORE,
     "  go.queue_type9_tag2({10100})\n"
     "  go.queue_type9_tag2({10001})\n"},
    {"f20cut2", "go.camera_fov(60)", EDIT_BEFORE, "  go.queue_type9_tag1({10200, 10230})\n"},
    {"f20cut3", "camera_set_pose(", EDIT_BEFORE, "  go.queue_type9_tag1({10200, 10230})\n"},
    {"f20cut3bMES", "return", EDIT_BEFORE, "  go.queue_type9_tag2({10230})\n"},
    /* The cigar, shown with the people of each cut. */
    {"f20cut4", "create_objects_tag1e(0, 30005, 31500)", EDIT_BEFORE, "  create_objects_tag1d(0, 35005)\n"},
    {"f20cut5", "go.create_objects_tag1d(0, 30005, 31500)", EDIT_BEFORE, "  go.create_objects_tag1d(0, 35005)\n"},
    {"f20cut7", "go.create_objects_tag1d(0, 30000, 31002, 31600)", EDIT_AFTER, "  go.create_objects_tag1d(0, 35005)\n"},
    {"f20cut8", "post_type6_tag1a(30005, 31500)", EDIT_BEFORE, "  queue_type9_tag1({10100})\n"},
    {"f20cut8", "create_objects_tag1e(0, 31001, ", EDIT_AFTER, "  create_objects_tag1d(0, 35005)\n"},
    {"f20cut8CAM", "return", EDIT_BEFORE, "  queue_type9_tag2({10100})\n"},
    /* The close-up. */
    {"f20cut9", "create_objects_tag1e(0, 31001, ", EDIT_BEFORE, "  create_objects_tag1d(0, 35005)\n"},
    {"f20cut9", "create_objects_tag1e(0, 31001, ", EDIT_AFTER,
     "  post_type6_tag19(30005, 1075, 35005, -0.3, 0, 0, -5, 0, -30)\n"},
    {"f20cut9", "say(text.MF0200017, unset)", EDIT_REPLACE,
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
    {"f20cut9", "say(text.MF0200018, ", EDIT_AFTER,
     "  go.post_type6_tag20(30005, 107, none, 1, 15, 1)\n"
     "  wait(8)\n"
     "  post_object_tag22(30005, 0, -10, 10, 0, none, 6)\n"
     "  face(party.gilder, 6)\n"
     "  wait(1)\n"
     "  face(party.gilder, 11)\n"},
    {"f20cut10_0", "camera_set_pose(", EDIT_BEFORE,
     "  go.queue_type9_tag2({10900})\n"
     "  go.queue_type9_tag1({11000})\n"},
    {"f20cut10_0", "return", EDIT_BEFORE, "  go.queue_type9_tag2({11000})\n"},
    {"f20cut10_1", "go.post_object_tag04(31001, ", EDIT_BEFORE,
     "  go.queue_type9_tag2({10900})\n"
     "  go.queue_type9_tag1({11002})\n"},
    {"f20cut10_1", "return", EDIT_BEFORE, "  go.queue_type9_tag2({11002})\n"},
    /* Put away. */
    {"f20cutend", "camera_end()", EDIT_AFTER, "  post_type6_tag1a(30005, 35005)\n"},
    {"f20cutend", "create_event_object(35005)", EDIT_AFTER,
     "  activate_members(10100)\n"
     "  activate_members(10200)\n"
     "  activate_members(10230)\n"
     "  activate_members(10900)\n"
     "  activate_members(10902)\n"
     "  activate_members(11000)\n"
     "  activate_members(11002)\n"},
};

int skies_cigar_patch(const char *lua, size_t length, FsBuffer *out, char *error, size_t size) {
    return skies_script_edit(edits, sizeof(edits) / sizeof(edits[0]), lua, length, out, error, size);
}
