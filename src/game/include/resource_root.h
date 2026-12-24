/*
 * The menu screens' resource root menu_resource_root. menu_resource_root_load fills it from
 * "/field/save_hrs.mll" and menu_resource_root_release releases it; menu_texture_table_set and menu_texture_table_release set
 * and release word 4. Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * On the console it is ten 32-bit words. Its writers declare every word a pointer, so
 * on the host it is ten host pointers (config/retail_data.json: 0x28 retail bytes,
 * 0x50 host bytes), and the retail word at byte offset 4k is slots[k]:
 *
 *   word 0 (+0x00)       the model file model_load_register_textures relocated (model_data.h)
 *   word 1 (+0x04)       never written
 *   word 2 (+0x08)       the texture list of that file's first record (record +0x20)
 *   word 3 (+0x0C)       the texture list default_texture_list
 *   word 4 (+0x10)       the texture table menu_texture_list (menu_texture_table_set)
 *   words 5-8 (+0x14..)  four 0x14-byte sprite resources (sprite.h), one per archive entry 0-3
 *   word 9 (+0x24)       the archive
 *
 * The text and sprite list helpers menu_sprites_draw_run and menu_sprites_draw_placed_list take an entry list. All
 * 28 decomp callers pass `menu_resource_root + 8`: the retail address of word 2, computed
 * as a byte offset. An item's entry slot 0, 1 or 2 is then word 2, 3 or 4. On the host
 * that byte address falls inside slots[1], so the helpers map it back to the retail
 * word it names (resource_root_entries). An override that passes the root's entries
 * passes the same retail byte address (RESOURCE_ROOT_AT).
 *
 * Plain C types only: the units that include this declare their own typedefs.
 */

#ifndef SKIES_OVERRIDE_RESOURCE_ROOT_H
#define SKIES_OVERRIDE_RESOURCE_ROOT_H

#define RESOURCE_ROOT_WORDS 10

typedef struct ResourceRoot {
    void *slots[RESOURCE_ROOT_WORDS];
} ResourceRoot;

_Static_assert(sizeof(ResourceRoot) == 0x50, "menu_resource_root is ten host pointers (config/retail_data.json)");

extern ResourceRoot menu_resource_root;

/* The retail word at byte offset `offset`. */
#define RESOURCE_ROOT_WORD(offset) (menu_resource_root.slots[(offset) / 4])

/* The root's address plus a retail byte offset, as the decomp's callers form it. */
#define RESOURCE_ROOT_AT(offset) ((void *)((unsigned char *)&menu_resource_root + (offset)))

/* An entry list as the helpers receive it: an address inside the root names the
 * retail word at that byte offset; any other address is a host pointer array. */
static inline void **resource_root_entries(void *entries)
{
    __UINTPTR_TYPE__ offset = (__UINTPTR_TYPE__)entries - (__UINTPTR_TYPE__)&menu_resource_root;

    if (offset < RESOURCE_ROOT_WORDS * 4 && offset % 4 == 0) {
        return &menu_resource_root.slots[offset / 4];
    }
    return (void **)entries;
}

#endif
