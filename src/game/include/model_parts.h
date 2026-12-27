/*
 * A part of a model by its number (fork; docs/modding/enemy-scripts.md, "Phases",
 * self.show_part): 0 is the root, and the others are counted in the order of the tree, a
 * part's children before what comes after it, as a motion counts them. And the way a scene shows
 * or hides one at a frame of its own (docs/modding/models.md, "Parts that come and go").
 */

#ifndef SKIES_MODEL_PARTS_H
#define SKIES_MODEL_PARTS_H

#include <stddef.h>

#include "njobject.h"

#define SKIES_PART_HIDDEN 8u /* NjObject.flags: its model is not drawn, its children are */

/* The part `*left` parts on from `node` in the order of the tree, or NULL when there are not so
 * many; *left is then how many are still to go. */
static inline NjObject *skies_model_part_from(NjObject *node, int *left) {
    for (; node != NULL; node = HOST(node->next)) {
        NjObject *found;
        if ((*left)-- == 0) {
            return node;
        }
        found = skies_model_part_from(HOST(node->child), left);
        if (found != NULL) {
            return found;
        }
    }
    return NULL;
}

static inline NjObject *skies_model_part(NjObject *tree, int number) {
    return number < 0 ? NULL : skies_model_part_from(tree, &number);
}

/* SET COMMAND with this bit of its options and neither of the two that end a turn shows the part
 * `value` of the one who acts, or hides the part `-value`. Only in the scene of a move past the
 * disc's: every other scene is the disc's to read, whatever its bits say. */
#define SKIES_SET_COMMAND_PART 0x00040000u
#define SKIES_FIRST_ADDED_MOVE 309 /* the disc's table has 0 to 308 (tables/tables.lua's moves) */

static inline int skies_set_command_is_part(unsigned int options, int event, int alternate) {
    return (options & (SKIES_SET_COMMAND_PART | 0x30000000u)) == SKIES_SET_COMMAND_PART && event == 0x1D &&
           alternate >= SKIES_FIRST_ADDED_MOVE;
}

#endif
