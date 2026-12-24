/*
 * --start-scene <scene> (docs/start-scene.md): starts the game in a scene of the field, with
 * no logos, demo, title or menus, for trying a map or a script out. The map editor's Play
 * uses it (tools/mods/soa_editor_play.py). Off by default.
 *
 * The title's first demo is where the game first leaves the title for the field
 * (title_leave_with_script_9730 and _9724, src/game/menus/title_front.c). With a scene
 * chosen, those start a new game there instead: title_start_chosen_scene, which takes the
 * name from here once, so the title works as usual if the game comes back to it.
 */

#include "platform.h"

#include <dolphin/dvd.h>

#include <stdio.h>

#define MODULE "skies::startscene"

static char stage[16]; /* "me002a.sct", as the field scripts name a scene; empty when not asked for */

/* "me002a", "ME002A" or "me002a.sct": the number is 0 to 599 (warp_head_name_parse). */
int skies_start_scene_configure(const char *name) {
    char part, end[8] = "";
    unsigned int number;
    int fields;

    if ((name[0] != 'm' && name[0] != 'M') || (name[1] != 'e' && name[1] != 'E')) {
        return 0;
    }
    for (fields = 2; fields < 5; fields++) {
        if (name[fields] < '0' || name[fields] > '9') {
            return 0;
        }
    }
    number = (unsigned int)((name[2] - '0') * 100 + (name[3] - '0') * 10 + (name[4] - '0'));
    part = name[5] >= 'A' && name[5] <= 'Z' ? (char)(name[5] - 'A' + 'a') : name[5];
    if (number > 599 || part < 'a' || part > 'z') {
        return 0;
    }
    snprintf(end, sizeof(end), "%s", name + 6);
    if (end[0] != 0 && !(end[0] == '.' && (end[1] | 0x20) == 's' && (end[2] | 0x20) == 'c' &&
                         (end[3] | 0x20) == 't' && end[4] == 0)) {
        return 0;
    }
    snprintf(stage, sizeof(stage), "me%03u%c.sct", number, part);
    return 1;
}

int skies_start_scene_pending(void) { return stage[0] != 0; }

/* The scene's name, once; NULL when there is none, or the disc and the mods lack a file of it
 * (the game would crash loading it), and the title then goes on as usual. */
char *skies_start_scene_take(void) {
    static char taken[16];
    char script[32], map[32];

    if (stage[0] == 0) {
        return NULL;
    }
    snprintf(taken, sizeof(taken), "%s", stage);
    stage[0] = 0;
    snprintf(script, sizeof(script), "/field/%s", taken);
    snprintf(map, sizeof(map), "/field/a%.4s.mld", taken + 2);
    if (DVDConvertPathToEntrynum(script) < 0 || DVDConvertPathToEntrynum(map) < 0) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--start-scene %.6s: no %s; the title instead", taken,
                  DVDConvertPathToEntrynum(script) < 0 ? script + 1 : map + 1);
        return NULL;
    }
    skies_log(SKIES_LOG_INFO, MODULE, "starting a new game in %.6s, with Vyse in the party", taken);
    return taken;
}
