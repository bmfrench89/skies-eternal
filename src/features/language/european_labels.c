/* The field menu's labels in the European disc's English (docs/european-disc.md, "Limits"). */

#include "language.h"

#include "../../game/include/language_text.h"
#include "../../game/include/sprite.h"

extern void *sprite_file_find_group(SpriteResource *table, u32 index);

/*
 * skies_language_field_menu_labels (port).
 * Game: the stats page's labels are two sprites each, two big letters and the small rest. The European
 *   disc has one layout for its four languages, whose small sprites are 38 wide so that the French
 *   words fit, but its English sheet is packed as tightly as the US one: beside "ile" are the last
 *   letters of "Will", so the page says "Agile ll", and "Quick" and "Hit%" get the edge of the next word.
 * In: `sprites`, field_menu_sprites3, just indexed. Out: nothing.
 * Side effects: the three groups get the US layout's widths. Only for the European disc's own English,
 *   and only where the sprite is the European cut; a language mod may bring a sheet with longer words.
 * Confirmed: both discs' layouts and sheets, read on 2026-12-29, and the stats page before and after, in French
 *   too, against Dolphin (Mac, 44a05319; docs/european-disc.md).
 */
void skies_language_field_menu_labels(void *sprites) {
    static const struct {
        s32 group;
        f32 width;
    } labels[] = {{0x21, 31.0f} /* "t%" */, {0x23, 30.0f} /* "ick" */, {0x27, 23.0f} /* "ile" */};
    u32 i;

    if (!skies_language_european_main_disc() || skies_language_script_value() != SKIES_SCRIPT_ENGLISH ||
        skies_language_is_mod()) {
        return;
    }
    for (i = 0; i < sizeof(labels) / sizeof(labels[0]); i++) {
        SpriteGroup *group = sprite_file_find_group(sprites, labels[i].group);
        SpriteEntry *entry = HOST(group->entries_04);
        SpriteTexture *texture = (SpriteTexture *)HOST(group->textures_00) + entry->texture_00;

        if (group->count_08 == 1 && entry->x1_0C - entry->x0_04 > 37.0f) {
            entry->x1_0C = entry->x0_04 + labels[i].width;
            texture->u1_0C = texture->u0_04 + labels[i].width / 128.0f; /* the sheet, ts000111, is 128 wide */
        }
    }
}
