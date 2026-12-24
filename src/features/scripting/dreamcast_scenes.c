/*
 * --dreamcast-scenes (docs/restorations.md): two scenes Legends toned down, as on the
 * Dreamcast. As with the cigar (cigar.c), Legends, in Japan too, deleted script commands and
 * left what they worked on, so neither needs a Dreamcast disc. The commands and their places
 * are the Japanese Dreamcast script's.
 *
 * Ramirez before the last battle (l18cut10 to l18cut13 of field/me131i.sct): he grips his
 * sword until his hand bleeds, then flings the blood away.
 * - Effect 10010 is the blood on the hand and the drops that fall from it. It starts as he
 *   says he will kill them.
 * - Effect 10011 is the blood he flings, three ticks into the next cut, where 10010 stops.
 * - Both are still in field/a131il18_efe.mld, the same as the Dreamcast's, textures and all
 *   (compared 2026-12-22).
 *
 * The Nasr merchant (M04010 of field/me018a.sct): he greets Vyse with a gesture (motion 50),
 * talks with his hands (15) while the shop is open, and ends it with another (55). Legends
 * has him in motion 10 from the start. His model still has all four. His goodbye (motion 60)
 * is in both versions.
 *
 * His first word is "Salaam!" in Japanese, in Legends too. The US text has "Ah, welcome,
 * welcome!", which becomes "Salaam! Welcome, welcome!". Any other text is left as it is.
 */

#include "dreamcast_scenes.h"

#include "script_edits.h"

#include <stdlib.h>
#include <string.h>

#define COUNT(edits) (sizeof(edits) / sizeof((edits)[0]))

static const ScriptEdit ramirez[] = {
    {"l18cut10", "go.notify_record_actors(10012)", EDIT_BEFORE,
     "  go.notify_record_actors(10010)\n"
     "  go.notify_record_actors(10011)\n"},
    {"l18cut10", "go.notify_record_actors(10013)", EDIT_AFTER, "  queue_type9_tag1({10010})\n"},
    {"l18cut11", "queue_type9_tag1({10012})", EDIT_BEFORE,
     "  go.later(3, function() queue_type9_tag1({10011}) end)\n"
     "  go.later(3, function() queue_type9_tag2({10010}) end)\n"
     "  go.later(3, function() activate_members(10010) end)\n"},
    {"l18cut13", "queue_type9_tag2({10012})", EDIT_BEFORE, "  queue_type9_tag2({10011})\n"},
    {"l18cut13", "activate_members(10012)", EDIT_BEFORE, "  activate_members(10011)\n"},
};

static const ScriptEdit merchant[] = {
    {"M04010", "post_type6_tag12(3013, 10, ", EDIT_REPLACE, ""},
    {"M04010", "camera_effect2(3013, ", EDIT_AFTER,
     "  post_type6_tag20(3013, 50, none, 1.6700001, 0, 0)\n"
     "  post_type6_tag20(3013, 15, none, 1.6700001, 0, 1)\n"},
    {"M04010", "camera_effect_end(0)", EDIT_BEFORE,
     "  post_type6_tag20(3013, 55, none, 1.6700001, 0, 0)\n"
     "  post_type6_tag12(3013, 10, none, 1.6700001)\n"},
};

/* The US text, and what takes its place. A space is byte 0x7F in the scripts' text. */
static const char greeting[] = "Ah,\x7Fwelcome,\x7Fwelcome!";
static const char salaam[] = "Salaam!\x7FWelcome,\x7Fwelcome!";

static void say_salaam(FsMessages *messages) {
    FsMessage *m = fs_messages_find(messages, "M07130000");
    char speaker[64];
    size_t at = m != NULL ? fs_speaker_split(m->text, m->length, speaker, sizeof(speaker)) : 0;
    const size_t old = sizeof(greeting) - 1;
    FsBuffer text = {0};

    if (at == 0 || m->length - at < old || memcmp(m->text + at, greeting, old) != 0) {
        return;
    }
    fs_buffer_add(&text, (const char *)m->text, at);
    fs_buffer_add(&text, salaam, sizeof(salaam) - 1);
    fs_buffer_add(&text, (const char *)m->text + at + old, m->length - at - old);
    free(m->text);
    m->text = (uint8_t *)text.data;
    m->length = text.length;
}

int skies_ramirez_patch(const char *lua, size_t length, FsBuffer *out, char *error, size_t size) {
    return skies_script_edit(ramirez, COUNT(ramirez), lua, length, out, error, size);
}

int skies_merchant_patch(const char *lua, size_t length, FsMessages *messages, FsBuffer *out, char *error,
                         size_t size) {
    if (!skies_script_edit(merchant, COUNT(merchant), lua, length, out, error, size)) {
        return 0;
    }
    say_salaam(messages);
    return 1;
}
