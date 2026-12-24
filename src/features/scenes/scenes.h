/*
 * The cutscene viewer's list (docs/cutscene-viewer.md): what the launcher's Cutscenes section
 * shows and --scene takes. scene_list.c holds the scenes and draws on nothing else, so the
 * launcher's preview tool builds it too.
 */
#ifndef SKIES_SCENES_H
#define SKIES_SCENES_H

#ifdef __cplusplus
extern "C" {
#endif

/* How a scene is over, besides the script leaving the map or asking for a battle. */
enum { SKIES_SCENE_ENDS_LEAVING = 0, SKIES_SCENE_ENDS_BLACK = 1 };

typedef struct SkiesScene {
    const char *id;     /* what --scene takes */
    const char *title;  /* the launcher's row, in the story's order */
    const char *about;  /* a line under it */
    const char *script; /* the field script that plays it, "me222a.sct" */
    int left;           /* script variable 15: the map the story comes from, number * 10 + letter */
    int seen;           /* the event flag the script sets as the scene starts */
    int set;            /* an event flag the scene needs set, or -1 */
    int party;          /* the party before it, a bit a member (the script may add to it) */
    int ends;           /* SKIES_SCENE_ENDS_* */
    int more;           /* further maps the script leaves for that are still the scene */
} SkiesScene;

int skies_scene_count(void);
const SkiesScene *skies_scene_at(int index);
const SkiesScene *skies_scene_find(const char *id); /* or NULL */

/* Whether the save image `file` (a .gci's bytes after its 0x40-byte header, as retail keeps
 * them) has the event flag set; 0 for a file that is not a save of the game's. */
int skies_scene_flag_in_save(const unsigned char *file, unsigned int length, int flag);

#ifdef __cplusplus
}
#endif
#endif
