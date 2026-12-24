/*
 * The scenes the cutscene viewer plays (docs/cutscene-viewer.md). Each entry's map, variable 15
 * and flags are the conditions its script's `loop` entry tests before it plays the scene, read
 * from the scripts with tools/scripting/fieldscript.py.
 */
#include "scenes.h"

#include <stddef.h>
#include <string.h>

enum { VYSE = 1 << 0, AIKA = 1 << 1, FINA = 1 << 2 };

static const SkiesScene scenes[] = {
    /* me201aa02. Ends asking for the first battle. With flag 0x40E clear, the script first asks about
     * the controller's rumble (when flag 0xB2C, which controller_read_pads keeps set while pad 0 can
     * rumble, is set), then puts Vyse and Aika in the party (me201aa00); with it set it does neither. */
    {"opening", "A girl in the moonlight", "The opening: a small ship over the clouds, and the Valuans behind it.",
     "me201a.sct", 0, 0x001, 0x40E, VYSE | AIKA, SKIES_SCENE_ENDS_LEAVING, 0},
    /* me109ad06, from the world map (99a). It fades to black once, at its end, then hands back control. */
    {"pyrynn", "The Temple of Pyrynn", "The crew and their new guide reach the great temple in the desert.",
     "me109a.sct", 990, 0x09B, -1, VYSE | AIKA | FINA, SKIES_SCENE_ENDS_BLACK, 0},
    /* me222af20, from Nasr's 17a. Gilder joins in it. */
    {"gilder", "Gilder's introduction", "Vyse wakes aboard the Claudia and meets her captain.",
     "me222a.sct", 170, 0x10D, -1, VYSE, SKIES_SCENE_ENDS_LEAVING, 0},
    /* me249al01, from the world map (99a), then me250al02 (variable 15 = 249a), the attack on Valua. */
    {"rains", "The Rains of Destruction", "What the old world did to itself.",
     "me249a.sct", 990, 0x226, -1, VYSE | AIKA | FINA, SKIES_SCENE_ENDS_LEAVING, 1},
    /* me131il18, from 131g. Flag 0x40B picks the battle it ends in; with none it fades to black. */
    {"ramirez", "Ramirez's answer", "Before the last battle. The end of the story: finish the game first.",
     "me131i.sct", 1317, 0x237, 0x40B, VYSE | AIKA | FINA, SKIES_SCENE_ENDS_LEAVING, 0},
};

int skies_scene_count(void) { return (int)(sizeof(scenes) / sizeof(scenes[0])); }

const SkiesScene *skies_scene_at(int index) {
    return index >= 0 && index < skies_scene_count() ? &scenes[index] : NULL;
}

const SkiesScene *skies_scene_find(const char *id) {
    int i;

    for (i = 0; id != NULL && i < skies_scene_count(); i++) {
        if (strcmp(scenes[i].id, id) == 0) {
            return &scenes[i];
        }
    }
    return NULL;
}

/* The save file's layout is save_data.c's: the image at 0x1440, its event flag words at +0x2370. */
int skies_scene_flag_in_save(const unsigned char *file, unsigned int length, int flag) {
    const unsigned char *word;

    if (length < 0x6000 || flag < 0 || flag >= 0xD58 * 8 || memcmp(file + 0x1440, "EA_LEGEND", 9) != 0) {
        return 0;
    }
    word = file + 0x1440 + 0x2370 + (flag >> 5) * 4; /* big-endian */
    return word[3 - ((flag & 31) >> 3)] >> (flag & 7) & 1;
}
