/*
 * texture_slot: the texture-scroll slots, shared texture animation for models.
 *
 * A model whose texture animates by stepping its texture coordinates across a grid
 * of frames takes a slot from a manager (0x24-byte slots, reference-counted, keyed
 * by the model and its texture lists): texture_slot_acquire acquires one, building the grid
 * of sample points (texture_slot_sample_grid) and the texture coordinate table, and texture_slot_release
 * releases it. texture_slot_draw_model_with_motion and texture_slot_draw_model draw a model through its slot, moving
 * the texture coordinates to the frame's point first.
 *
 * The slot and its handle still have one type for each function that names their
 * fields differently.
 */

#include "guest.h"

typedef signed int s32;

typedef signed short s16;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned char u8;
typedef float f32;

typedef struct ScrollSlot {
    s32 state_00;
    void *handle_04;
    void *key_08;
    void *resource_0C;
    void *field_10;
    void *resource_14;
    void *field_18;
    u16 field_1C;
    s16 field_1E;
    s16 x_20;
    s16 y_22;
} ScrollSlot;

typedef struct ScrollSlots {
    ScrollSlot *slots_00;
    s16 slot_count_04;
    s16 active_count_06;
} ScrollSlots;

typedef struct GridStep {
    s16 x;
    s16 y;
} GridStep;

typedef struct ScrollTextureList {
    char pad_00[4];
    u32 count_04;
} ScrollTextureList;

typedef struct ScrollSlotFields {
    s32 state_00;
    void *handle_04;
    void *key_08;
    ScrollTextureList *resource_0C;
    void *field_10;
    ScrollTextureList *resource_14;
    void *field_18;
    u16 field_1C;
    s16 field_1E;
    s16 x_20;
    s16 y_22;
} ScrollSlotFields;

typedef struct ScrollSlotsFields {
    ScrollSlotFields *slots_00;
    s16 slot_count_04;
    s16 active_count_06;
} ScrollSlotsFields;

typedef struct TextureName {
    char pad_00[8];
    GuestPtr field_08;
} TextureName;

typedef struct TextureList {
    GuestPtr entries_00;
    u32 count_04;
} TextureList;

typedef struct ScrollSlotBuffers {
    void *handle_00;
    void *key_04;
    void *resource_08;
    void *field_0C;
    void *field_10;
    void *resource_14;
    unsigned short field_18;
    signed short field_1A;
    signed short field_1C;
    signed short field_1E;
} ScrollSlotBuffers;

typedef struct {
    s16 x;
    s16 y;
    int entry;
} Point;

typedef struct {
    char pad[0x10];
    u32 width;
    u32 height;
} Dimensions;

typedef struct {
    char pad[0xC];
    GuestPtr dimensions;
} Image;

typedef struct {
    char pad[8];
    GuestPtr image;
} Entry;

typedef struct {
    GuestPtr entries;
    int count;
} Resource;

typedef struct GridPoint {
    s16 x_00;
    s16 y_02;
    u32 resource_04;
} GridPoint;

typedef struct ScrollHandle {
    void *resource_00;
    void *handle_04;
    TextureList *inner_08;
    void *field_0C;
    TextureList *root_10;
    GridPoint *entries_14;
    s16 limit_18;
    s16 current_1A;
} ScrollHandle;

typedef struct ScrollList {
    GuestPtr entries_00;
    s32 count_04;
} ScrollList;

typedef struct ScrollPoint {
    s16 x_00;
    s16 y_02;
    s32 record_04;
} ScrollPoint;

typedef struct ScrollHandleFields {
    void *handle_00;
    void *key_04;
    ScrollList *resource_08;
    void *field_0C;
    ScrollList *table_10;
    ScrollPoint *entries_14;
    s16 field_18;
    s16 field_1A;
    s16 field_1C;
    s16 field_1E;
} ScrollHandleFields;

_Static_assert(sizeof(TextureName) == 0xC, "texture name records are 12 bytes");
_Static_assert(sizeof(TextureList) == 8, "texture lists are 8 bytes");
_Static_assert(sizeof(Point) == 8, "grid points are 8 bytes (texture_slot_draw_model_with_motion)");
_Static_assert(sizeof(Entry) == 0xC, "texture name records are 12 bytes");
_Static_assert(sizeof(Resource) == 8, "texture lists are 8 bytes");
_Static_assert(__builtin_offsetof(Dimensions, width) == 0x10, "the slot's width is at +0x10");

extern void arena_free_list0_clone(void *value);
extern void *arena_allocate_counted_flagged_list0(s32 heap, s32 size);
extern void *arena_allocate_tracked(s32 size);
extern void model_draw_with_staged_command(u32 kind, u32 handle);
extern void model_draw_with_motions(s32 kind, u32 handle, f32 amount, void *value0, void *value1);
extern void *texcoord_table_build(void *object_tree);
extern void texcoord_table_free(void *handle);
extern void texcoord_table_apply(void *resource, int x_wide, int y_wide);
extern void fn_8024DA8C(void);
extern void render_texture_select_list(void *resource);

void texture_slot_free_allocation(void *allocation);
void *texture_slot_allocate_placeholder(void);
s32 texture_slot_release(void *slot_table, void *slot_handle);
void *texture_slot_acquire(ScrollSlotsFields *manager, void *key, ScrollTextureList *resource, ScrollTextureList *other, GridStep *point);
s32 texture_slot_compare_lists(TextureList *textures, TextureList *other);
void texture_slot_manager_destroy(ScrollSlots *manager);
s32 texture_slot_manager_create(ScrollSlots *manager, s32 count);
void texture_slot_free_buffers(ScrollSlotBuffers *slot);
Point *texture_slot_sample_grid(u16 *count, Resource *resource, int step_x_wide, int step_y_wide);
void texture_slot_draw_model_with_motion(s32 kind, ScrollHandle *object, f32 amount, s32 index, void *value);
void texture_slot_draw_model(s32 kind, ScrollHandleFields *slot, int index_wide);

/* --- 0x801DD95C: free an allocation when there is one --- */

/*
 * Releases an arena allocation (arena_free_list0_clone) when non-null; twin of
 * sprite_arena_release.
 */
void texture_slot_free_allocation(void *allocation) {
    if (allocation != 0) {
        arena_free_list0_clone(allocation);
    }
}

/* --- 0x801DD984: allocate a placeholder handle --- */

/*
 * Allocates the one-byte placeholder handle that field objects keep at
 * +0x1B0 after acquiring a resource slot.
 */
void *texture_slot_allocate_placeholder(void) {
    return arena_allocate_counted_flagged_list0(0x14, 1);
}

/* --- 0x801DD9AC: release a texture-scroll slot --- */

s32 texture_slot_release(void *slot_table, void *slot_handle) {
    ScrollSlots *manager;
    void **handle;
    ScrollSlot *slot;
    ScrollSlot *base;
    s32 result;

    manager = (ScrollSlots *)slot_table;
    handle = (void **)slot_handle;
    result = -1;
    slot = (ScrollSlot *)((char *)handle - 4);
    base = manager->slots_00;
    if ((slot >= base) && (slot < (base + manager->slot_count_04)) &&
        ((((char *)slot - (char *)base) % sizeof(ScrollSlot)) == 0)) {
        if (slot->state_00 > 0) {
            slot->state_00--;
            result = slot->state_00;
            if (result == 0) {
                slot->state_00 = -1;
                if (handle[0] != 0) {
                    texcoord_table_free(handle[0]);
                    handle[0] = 0;
                }
                if (handle[3] != 0) {
                    arena_free_list0_clone(handle[3]);
                    handle[3] = 0;
                }
                if (handle[5] != 0) {
                    arena_free_list0_clone(handle[5]);
                    handle[5] = 0;
                }
                manager->active_count_06--;
            }
        }
    }

    return result;
}

/* --- 0x801DDAB0: acquire a texture-scroll slot --- */

/*
 * Acquires a reference-counted resource slot for (key, other): a live
 * slot with the same key and matching entries is shared, otherwise the
 * first free slot is initialised. Returns &slot->handle_04 or null.
 */
void *texture_slot_acquire(ScrollSlotsFields *manager, void *key, ScrollTextureList *resource,
                  ScrollTextureList *other, GridStep *point) {
    ScrollSlotFields *slot;
    ScrollSlotFields *selected;
    void *result;
    s32 i;
    s32 should_init;

    should_init = 1;
    if (manager->active_count_06 != 0) {
        slot = manager->slots_00;
        selected = 0;
        i = 0;
        while (i < manager->slot_count_04) {
            /* live slot: state_00 is its reference count (-1 = free) */
            if (slot->state_00 > -1) {
                if (key == slot->key_08) {
                    if (texture_slot_compare_lists(slot->resource_14, other) != 0) {
                        slot->state_00++;
                        selected = slot;
                        should_init = 0;
                        break;
                    }
                }
            /* remember the first free slot */
            } else if (selected == 0) {
                selected = slot;
            }
            slot++;
            i++;
        }
    } else {
        selected = manager->slots_00;
    }

    if (selected != 0) {
        if (should_init != 0) {
            if (point != 0) {
                selected->x_20 = point->x;
                selected->y_22 = point->y;
                selected->handle_04 = 0;
                selected->key_08 = key;
                selected->resource_0C = resource;
                selected->resource_14 = other;
                selected->field_18 = 0;
                selected->field_1E = -1;
                selected->field_10 = 0;
                selected->handle_04 = texcoord_table_build((char *)key + 8);
                selected->field_18 = texture_slot_sample_grid(&selected->field_1C, other, selected->x_20, selected->y_22);
            } else {
                selected->handle_04 = 0;
                selected->key_08 = key;
                selected->resource_0C = resource;
                selected->resource_14 = other;
                selected->field_18 = 0;
                selected->field_10 = 0;
                selected->field_18 = 0;
                selected->y_22 = -1;
                selected->x_20 = -1;
                selected->field_1E = -1;
                /* no zero-divisor check (retail) */
                selected->field_1C = other->count_04 / resource->count_04;
            }
            manager->active_count_06++;
            selected->state_00 = 1;
        }
        result = &selected->handle_04;
    } else {
        result = 0;
    }

    return result;
}

/* --- 0x801DDC48: texture list compare --- */

/*
 * Departure from the decomp: the lists are Ninja texture lists in their retail layout on the host (model_data.h;
 * texture_slot_sample_grid, texture_slot_draw_model_with_motion): {entries, count} with the 12-byte entries' guest address,
 * and each entry's +0x08 word the guest address of its texture cache record
 * (render_texture_bind_record_to_entry). The decomp declared the entries and the record words as pointers, so
 * on the host it read the count at +0x08 and stepped 16-byte entries.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Returns 1 when both lists have the same count and every entry pair has an equal,
 * non-zero record word (two empty lists match); otherwise 0.
 */

/* A texture name record (12 bytes): its cache record's guest address at +0x08. */

/* A texture list, retail layout: the entries' guest address and the count. */

/*
 * texture_slot_compare_lists: compares two Ninja texture lists by their texture cache records.
 *
 * Game: tells whether two models' texture lists name the same loaded textures (used by
 *   the field's effect and model set-up; callers not traced further).
 * In: textures, other, the texture lists (retail layout: {entries, count}, 12-byte entries,
 *   each +0x08 word the guest address of its cache record).
 * Out: 1 when both have the same count and every entry pair has an equal, non-zero
 *   record word (two empty lists match); else 0.
 * Side effects: none.
 * Confirmed: the scene load after Antonio's battle crashed in this family; this unit
 *   declared the links as pointers and was fixed with texture_slot_sample_grid (PR #45;
 *   the development notes "A Ninja texture list keeps retail layout wherever it goes").
 */
s32 texture_slot_compare_lists(TextureList *textures, TextureList *other) {
    u32 count;
    TextureName *left;
    TextureName *right;
    u32 value;
    s32 result;

    count = textures->count_04;
    if (count == other->count_04) {
        left = HOST(textures->entries_00);
        result = 1;
        right = HOST(other->entries_00);
        while ((s32)count > 0) {
            value = left->field_08;
            if ((value == 0) || (value != right->field_08)) {
                result = 0;
                break;
            }
            left++;
            right++;
            count--;
        }

        return result;
    }

    return 0;
}

/* --- 0x801DDCA8: destroy the texture-scroll slot manager --- */

/*
 * Destroys a resource-slot manager: releases the handles and buffers of
 * every referenced slot, then frees the slot array and zeroes the manager.
 */
void texture_slot_manager_destroy(ScrollSlots *manager) {
    ScrollSlot *slot;
    s32 count;

    if (manager->active_count_06 != 0) {
        slot = manager->slots_00;
        count = manager->slot_count_04;
        while (count > 0) {
            if (slot->state_00 > 0) {
                if (slot->handle_04 != 0) {
                    texcoord_table_free(slot->handle_04);
                    slot->handle_04 = 0;
                }
                if (slot->field_10 != 0) {
                    arena_free_list0_clone(slot->field_10);
                    slot->field_10 = 0;
                }
                if (slot->field_18 != 0) {
                    arena_free_list0_clone(slot->field_18);
                    slot->field_18 = 0;
                }
            }
            slot++;
            count--;
        }
    }

    arena_free_list0_clone(manager->slots_00);
    manager->slots_00 = 0;
    manager->slot_count_04 = 0;
    manager->active_count_06 = 0;
}

/* --- 0x801DDD74: make a slot manager --- */

/*
 * Creates a resource-slot manager with `count` free 0x24-byte slots.
 * Returns 0 when the allocation fails (counts are then left unchanged).
 */
s32 texture_slot_manager_create(ScrollSlots *manager, s32 count) {
    ScrollSlot *slot;
    s32 i;

    slot = arena_allocate_tracked((s16)count * sizeof(ScrollSlot));
    manager->slots_00 = slot;
    if (slot == 0) {
        return 0;
    }

    for (i = 0; i < (s16)count; i++) {
        slot->state_00 = -1;
        slot++;
    }

    manager->slot_count_04 = count;
    manager->active_count_06 = 0;
    return 1;
}

/* --- 0x801DDE5C: free a slot's buffers --- */

/*
 * Frees the handle and buffers behind a public slot handle (slot + 4)
 * without touching the reference count.
 */
void texture_slot_free_buffers(ScrollSlotBuffers *slot) {
    if (slot->handle_00 != 0) {
        texcoord_table_free(slot->handle_00);
        slot->handle_00 = 0;
    }

    if (slot->field_0C != 0) {
        arena_free_list0_clone(slot->field_0C);
        slot->field_0C = 0;
    }

    if (slot->resource_14 != 0) {
        arena_free_list0_clone(slot->resource_14);
        slot->resource_14 = 0;
    }
}

/* --- 0x801DDECC: fill a slot's buffers from its key, resource and model --- */

/*
 * texture_slot_init_buffers: fill a slot's buffers from its key, resource and model.
 *
 * Game: clears the handle fields, stores the key, resource and model word, sets the frame to -1,
 *   then builds the texture coordinate table from the key (+8) and the sample grid from the
 *   dimensions already at +0x1C and +0x1E. texture_slot_free_buffers releases them. Its caller in
 *   the path followers passes a standalone 0x20-byte block.
 * In: the slot view, the key, the resource, the model word.
 * Out: none.
 * Side effects: allocates the table and the grid.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void texture_slot_init_buffers(ScrollSlotBuffers *slot, void *key, void *resource, void *model) {
    slot->handle_00 = 0;
    slot->key_04 = key;
    slot->resource_08 = resource;
    slot->field_10 = model;
    slot->resource_14 = 0;
    slot->field_1A = -1;
    slot->field_0C = 0;
    slot->handle_00 = texcoord_table_build((char *)key + 8);
    slot->resource_14 = texture_slot_sample_grid(&slot->field_18, model, slot->field_1C, slot->field_1E);
}

/* --- 0x801DDF48: texture sample grid --- */

/*
 * Departure from the decomp: the list is a Ninja texture list, which keeps its retail layout on the host
 * (model_data.h; texture_slot_draw_model_with_motion, render_texture_bind_record_to_entry): {entries, count} with the 12-byte entries'
 * guest address, each entry's +0x08 word the guest address of its 0x18-byte texture
 * cache record, whose +0x0C word is the guest address of its 0x48-byte slot, with the
 * texture's u32 width and height at +0x10 and +0x14 (render_texture_build_new_record, render_texture_setup_and_allocate). The
 * decomp declared the three links as pointers, so on the host it read the count at
 * +0x08, the list's two words as the entries pointer, and 16-byte entries; the scene
 * load after Antonio's battle (field effect setup, route_object_start_texture_animation) crashed on the first.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * For every entry with an image, counts the grid points (one at the edge, then every
 * step from twice the step up to the width and height), allocates that many 8-byte
 * points (arena_allocate_tracked) and fills them row by row with the texture-space coordinates
 * 256 * (k * step_x) / width and 256 * (j * step_y) / height and the entry index.
 * Stores the total in *count and returns the points, or null when there are none or
 * the allocation fails.
 *
 * Its 16-bit parameters are taken as int and narrowed on entry, as the PowerPC callee
 * did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* The texture cache slot (0x48 bytes): its texture's width and height. */

/* The texture cache record (0x18 bytes): its slot's guest address at +0x0C. */

/* A texture name record (12 bytes): its cache record's guest address at +0x08. */

/* A texture list, retail layout: the entries' guest address and the count. */

/*
 * texture_slot_sample_grid: builds a sample grid over a texture list's images.
 *
 * Game: the sample grid of a field effect's texture animation, built during the field
 *   effect set-up (route_object_start_texture_animation) when a scene loads.
 * In: count, out: the number of points; resource, a Ninja texture list (retail layout);
 *   step_x_wide, step_y_wide, the grid steps (narrowed to u16).
 * Out: the points (8 bytes each: texture-space x and y as 256 * coordinate / size, and the
 *   entry index), or null when there are none or the allocation fails.
 * Side effects: allocates the points (arena_allocate_tracked).
 * Confirmed: in a run, the scene load after Antonio's battle crashed here on the list's
 *   links read as pointers (PR #45; the development notes "A Ninja texture list keeps
 *   retail layout wherever it goes").
 */
Point *texture_slot_sample_grid(u16 *count, Resource *resource, int step_x_wide, int step_y_wide)
{
    s16 step_x = (s16)step_x_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 step_y = (s16)step_y_wide;
    Point *result;
    float pos;
    int total;
    Dimensions *dims;
    Entry *cell;
    int index;
    int cols;
    int k;
    int rows;
    int j;
    s16 row;
    Point *out;
    Entry *entry;
    Dimensions *dimensions;
    int x;
    int nx;
    int y;
    int ny;
    int i;
    int dx;
    int dy;
    int first_x;
    int first_y;

    first_x = step_x;
    first_x *= 2;
    dx = step_x;
    first_y = step_y;
    first_y *= 2;
    dy = step_y;
    *count = 0;

    entry = HOST(resource->entries);
    for (i = total = 0; i < resource->count; i++, entry++) {
        if (entry->image) {
            dimensions = HOST(((Image *)HOST(entry->image))->dimensions);
            nx = 1;
            for (x = first_x; x <= (int)dimensions->width; x += dx) {
                nx++;
            }
            ny = 1;
            for (y = first_y; y <= (int)dimensions->height; y += dy) {
                ny++;
            }
            total += ny * nx;
        }
    }
    if (total == 0) {
        return 0;
    }

    result = out = arena_allocate_tracked(total * sizeof(Point));
    if (!result) {
        return 0;
    }
    *count = total;

    cell = HOST(resource->entries);
    for (index = 0; index < resource->count; cell++, index++) {
        if (cell->image) {
            dims = HOST(((Image *)HOST(cell->image))->dimensions);
            cols = 1;
            for (x = first_x; x <= (int)dims->width; x += dx) {
                cols++;
            }
            rows = 1;
            for (y = first_y; y <= (int)dims->height; y += dy) {
                rows++;
            }
            for (j = 0; j < rows; j++) {
                pos = (float)step_y * (float)j;
                row = 256.0f * (pos / (float)dims->height);
                for (k = 0; k < cols; k++) {
                    out->y = row;
                    pos = (float)step_x * (float)k;
                    out->x = 256.0f * (pos / (float)dims->width);
                    out->entry = index;
                    out++;
                }
            }
        }
    }
    return result;
}

/* --- 0x801DE504: draw a model through its texture-animation slot, with a motion --- */

/*
 * Departure from the decomp: the slot (texture_slot_acquire's record, from its +0x04 word) keeps the host view both units
 * declare, but the two texture lists it names keep their retail layout {entries,
 * count} (model_data.h; texture_cache_register_list and the texture cache read them so): the count is
 * read at +0x04 and the entries word is a guest address. So the two-word list this
 * unit builds on its stack for render_texture_select_list is retail-shaped too (as route_object_draw_animated's), and
 * the model handle, a host pointer in the slot, is handed to model_draw_with_motions as the guest
 * address that unit takes (decision 0008); the decomp's u32 parameter truncated it.
 * With neither a frame table nor the inner count (slot +0x10 set), retail passes its
 * uninitialised selection on; here it is the handle and frame 0.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Clamps an out-of-range frame index to zero. With a frame table, selects the
 * index's entry and moves the table's resource to the entry's position when the
 * index changed; otherwise derives the texture offset from the inner count and the
 * index. Builds the selected texture list, makes it current (render_texture_select_list) and draws
 * the handle with the kind, amount and motion (model_draw_with_motions).
 */

/* A texture list, retail layout: the 12-byte entries' guest address and the count. */

/* texture_slot_acquire's slot from its +0x04 word, host view (as both units declare it). */

/*
 * texture_slot_draw_model_with_motion: draws a model through its texture-animation slot, with a motion.
 *
 * Game: texture_slot_draw_model's sibling for animated props that also play a motion (route_object_draw_scroll_slot_motion
 *   when the route object has one): the frame picks the textures, the motion poses the
 *   model.
 * In: kind, the renderer kind; object, texture_slot_acquire's record from its +0x04 word (host
 *   view); amount, the motion frame; index, the texture frame (past the slot's frame count
 *   draws frame 0); value, the motion.
 * Out: nothing.
 * Side effects: as texture_slot_draw_model, then draws through model_draw_with_motions. The port draws nothing for
 *   a slot detached from its freed file (no model; src/game/include/uv_slots.h).
 * Confirmed: read from code; the skip is texture_slot_draw_model's (session 25), applied here because
 *   both draw the same slots.
 */
void texture_slot_draw_model_with_motion(s32 kind, ScrollHandle *object, f32 amount, s32 index, void *value)
{
    GridPoint *entry;
    TextureList *inner;
    TextureList *root;
    s16 frame = (s16)index;
    /* render_texture_select_list keeps a pointer to it until the draw below. */
    TextureList resource;
    void *handle = object->handle_04;
    s32 count = 0;

    if (handle == 0) {
        return; /* skies: a slot detached from its freed file (src/game/include/uv_slots.h) */
    }
    inner = object->inner_08;
    root = object->root_10;
    resource.count_04 = inner->count_04;
    if (frame >= object->limit_18) {
        index = 0;
    }
    if (object->resource_00 != 0) {
        entry = &object->entries_14[(s16)index];
        count = (s32)entry->resource_04;
        if ((s16)index != object->current_1A) {
            object->current_1A = (s16)index;
            texcoord_table_apply(object->resource_00, entry->x_00, entry->y_02);
        }
    } else if (object->field_0C == 0) {
        count = inner->count_04 * (s16)index;
    }
    fn_8024DA8C();
    resource.entries_00 = GUEST((u8 *)HOST(root->entries_00) + count * 0x0C);
    render_texture_select_list(&resource);
    model_draw_with_motions(kind, GUEST(handle), amount, value, 0);
}

/* --- 0x801DE5F8: draw a model through its texture-animation slot --- */

/*
 * Departure from the decomp: as texture_slot_draw_model_with_motion, the slot keeps the host view both units declare, but its
 * two texture lists keep their retail layout {entries, count} (model_data.h): the
 * entries word is a guest address, so the two-word list built on the stack for
 * render_texture_select_list is retail-shaped, and the model handle (a host pointer in the slot) is
 * handed to model_draw_with_staged_command as the guest address that unit takes (decision 0008). With
 * neither a frame table nor the inner count (slot +0x10 set), retail passes its
 * uninitialised handle and record on; here they are the slot's handle and record 0.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * For a non-negative index (clamped to zero past the frame count): with a frame
 * table, selects the index's entry and moves the table's resource to the entry's
 * position when the index changed; otherwise derives the texture offset from the
 * inner count and the index. Makes the selected texture list current (render_texture_select_list)
 * and draws the handle with the kind (model_draw_with_staged_command).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* A texture list, retail layout: the 12-byte entries' guest address and the count. */

/*
 * texture_slot_draw_model: draws a model through its texture-animation slot, without a motion.
 *
 * Game: how a prop with an animated texture is drawn (the Deserted Island beach's
 *   tt17f201 and tt17a221; route objects through route_object_draw_scroll_slot_motion): the frame picks which textures of
 *   the slot's list the model is drawn with.
 * In: kind, the renderer kind for model_draw_with_staged_command; slot, texture_slot_acquire's record from its +0x04
 *   word (host view); index_wide, the animation frame (narrowed to s16; negative draws
 *   nothing, past the slot's frame count draws frame 0).
 * Out: nothing.
 * Side effects: with a frame table, steps its texture coordinates to the frame's grid
 *   point when the frame changed (texcoord_table_apply); makes the frame's slice of the list current
 *   (render_texture_select_list) and draws the model (model_draw_with_staged_command). The port draws nothing for a slot
 *   detached from its freed file (no model; src/game/include/uv_slots.h).
 * Confirmed: session 25 crashed at frame 67356 drawing a detached slot's frame 1 from a
 *   one-texture list; with the skip the replay runs on (the development notes, "A port fix
 *   that detaches ...").
 */
void texture_slot_draw_model(s32 kind, ScrollHandleFields *slot, int index_wide)
{
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    void *handle;
    ScrollList *resource;
    ScrollList *table;
    ScrollPoint *entry;
    /* render_texture_select_list keeps a pointer to it until the draw below. */
    ScrollList cache;
    s32 record;

    if (slot->key_04 == 0) {
        return; /* skies: a slot detached from its freed file (src/game/include/uv_slots.h) */
    }
    if (index >= 0) {
        resource = slot->resource_08;
        table = slot->table_10;
        cache.count_04 = resource->count_04;
        if (index >= slot->field_18) {
            index = 0;
        }
        handle = slot->key_04;
        record = 0;
        if (slot->handle_00 != 0) {
            entry = &slot->entries_14[index];
            record = entry->record_04;
            if (index != slot->field_1A) {
                slot->field_1A = index;
                texcoord_table_apply(slot->handle_00, entry->x_00, entry->y_02);
            }
        } else if (slot->field_0C == 0) {
            record = resource->count_04 * index;
        }
        fn_8024DA8C();
        cache.entries_00 = GUEST((u8 *)HOST(table->entries_00) + record * 0xC);
        render_texture_select_list(&cache);
        model_draw_with_staged_command(kind, GUEST(handle));
    }
}
