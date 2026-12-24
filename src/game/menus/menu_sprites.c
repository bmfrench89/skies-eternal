/*
 * menu_sprites: menu sprite lists, the menu resource root and the saved field view.
 */

#include "guest.h"
#include "resource_root.h"
#include "vec3f.h"

typedef unsigned int u32;

typedef unsigned short u16;
typedef unsigned char u8;
typedef float f32;
typedef signed int s32;

typedef struct Source {
    u32 texture;
    f32 u0,v0,u1,v1;
} Source;

typedef struct Model {
    u32 source;
    f32 x0,y0,x1,y1;
    u32 color;
    u8 rest[0x1c];
} Model;

typedef struct List {
    GuestPtr sources; /* Source[] */
    GuestPtr models;  /* Model[] */
    u32 count;
    u8 unknown[8];
    f32 x,y;
} List;

typedef struct Texture {
    u8 pad[0xc];
    GuestPtr data; /* u32 key */
} Texture;

typedef struct TextureEntry {
    u32 unknown[2];
    GuestPtr texture; /* Texture */
} TextureEntry;

typedef struct Resource {
    GuestPtr entries; /* TextureEntry[] */
} Resource;

typedef struct Event {
    List *list;
    f32 z,rgb,alpha;
    Resource *resource;
    u32 color_source;
    u16 flags;
} Event;

typedef struct Packet {
    u8 *output;
    Source *source;
    Model *model;
    f32 x,y,z;
    u32 color;
} Packet;

typedef struct Context {
    u32 a,b,flags;
    u8 unknown[0x10];
    u32 mode,operation,other;
} Context;

typedef struct MenuSpritesDrawPlacedListVec2f {
    f32 x;
    f32 y;
} MenuSpritesDrawPlacedListVec2f;

typedef struct MenuSpritesDrawPlacedListEntry {
    u16 kind_00;
    u16 mode_02;
    f32 x_04;
    f32 y_08;
    f32 z_0C;
    u16 slot_10;
    u16 flags_12;
} MenuSpritesDrawPlacedListEntry;

typedef struct MenuSpritesDrawRunItem {
    u16 table_00;
    u16 index_02;
    f32 x_04;
    f32 y_08;
    f32 z_0C;
    u16 slot_10;
    u16 kind_12;
} MenuSpritesDrawRunItem;

typedef struct MenuSpritesDrawModelsAtList {
    GuestPtr sources; /* Source[] */
    GuestPtr models;  /* Model[] */
    u32 count;
} MenuSpritesDrawModelsAtList;

typedef struct MenuSpritesDrawListScaledRotatedEvent {
    MenuSpritesDrawModelsAtList *list;
    Resource *resource;
    u32 color_source;
    f32 x,y,z,rgb,alpha;
    f32 scale,angle;
    u16 flags;
    u16 kind;
} MenuSpritesDrawListScaledRotatedEvent;

typedef struct MenuSpriteQuadFillScaledOutput {
    float field_00;
    float field_04;
    float field_08;
    float field_0C;
    float field_10;
    u32 field_14;
    float field_18;
    float field_1C;
    float field_20;
    float field_24;
    float field_28;
    u32 field_2C;
    float field_30;
    float field_34;
    float field_38;
    float field_3C;
    float field_40;
    u32 field_44;
    float field_48;
    float field_4C;
    float field_50;
    float field_54;
    float field_58;
    u32 field_5C;
} MenuSpriteQuadFillScaledOutput;

typedef struct MenuSpriteQuadFillScaledSource {
    u32 field_00;
    float field_04;
    float field_08;
    float field_0C;
    float field_10;
} MenuSpriteQuadFillScaledSource;

typedef struct MenuSpriteQuadFillScaledEvent {
    MenuSpriteQuadFillScaledOutput *output;
    MenuSpriteQuadFillScaledSource *input;
    MenuSpriteQuadFillScaledSource *source;
    float x;
    float y;
    float z;
    u32 color;
} MenuSpriteQuadFillScaledEvent;

typedef struct MenuSpritesDrawListAtEvent {
    MenuSpritesDrawModelsAtList *list;
    f32 z,rgb,alpha;
    Resource *resource;
    u32 color_source;
    u16 flags;
} MenuSpritesDrawListAtEvent;

typedef struct MenuResourceRootReleaseRecord {
    char pad_00[0x20];
    GuestPtr textures_20;
} MenuResourceRootReleaseRecord;

typedef struct MenuResourceRootReleaseModel {
    char pad_00[4];
    GuestPtr records_04;
} MenuResourceRootReleaseModel;

typedef struct MenuSaveFieldViewContext {
    u8 pad0[8];
    u32 flags;
    u8 padC[0x10];
    u32 kind;
    u32 mode;
    u32 value_24;
} MenuSaveFieldViewContext;

typedef struct RouteObject RouteObject;
typedef struct RouteTask {
    u8 pad_00[0x24];
    RouteObject *route_24;
} RouteTask;

typedef struct RouteBackref {
    u8 pad_00[0x38];
    unsigned int task_38 /* guest address: RouteTask * */;
    u8 active_3C;
} RouteBackref;

typedef struct RouteObject {
    u8 pad_00[0x1BC];
    unsigned int resource_1BC /* guest address: void * */;
    u8 pad_1C0[0x8];
    unsigned int backref_1C8 /* guest address: RouteBackref * */;
} RouteObject;

typedef struct MenuReleaseRouteTasksRouteBackref {
    u8 pad_00[0x38];
    GuestPtr task_38;
    u8 active_3C;
} MenuReleaseRouteTasksRouteBackref;

typedef struct MenuReleaseRouteTasksRouteObject {
    u8 pad_00[0x1BC];
    GuestPtr resource_1BC;
    u8 pad_1C0[0x8];
    GuestPtr backref_1C8;
} MenuReleaseRouteTasksRouteObject;

_Static_assert(__builtin_offsetof(List, count) == 0x08, "a sprite group's count is retail +0x08 (sprite.h)");
_Static_assert(__builtin_offsetof(List, x) == 0x14, "a sprite group's origin is retail +0x14 (sprite.h)");
_Static_assert(sizeof(TextureEntry) == 0xC, "texture name records are 12 bytes (sprite_quads.h)");
_Static_assert(__builtin_offsetof(Texture, data) == 0x0C, "a cache record's slot is retail +0x0C (sprite_quads.h)");
_Static_assert(__builtin_offsetof(MenuSpritesDrawModelsAtList, count) == 0x08, "a sprite group's count is retail +0x08 (sprite.h)");
_Static_assert(__builtin_offsetof(MenuResourceRootReleaseModel, records_04) == 0x04, "the model file's records word is +0x04 (model_data.h)");
_Static_assert(__builtin_offsetof(MenuResourceRootReleaseRecord, textures_20) == 0x20, "a record's texture list is +0x20 (model_data.h)");
_Static_assert(sizeof(MenuSaveFieldViewContext) == 0x28, "draw_context_fill_defaults fills 0x28 bytes");
_Static_assert(__builtin_offsetof(RouteTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(MenuReleaseRouteTasksRouteBackref, task_38) == 0x38, "record task slot is retail +0x38");
_Static_assert(__builtin_offsetof(MenuReleaseRouteTasksRouteObject, resource_1BC) == 0x1BC, "actor resource slot is retail +0x1BC");
_Static_assert(__builtin_offsetof(MenuReleaseRouteTasksRouteObject, backref_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(MenuReleaseRouteTasksRouteObject) <= 0x270, "the actor payload is 0x270 bytes");

extern Vec3f menu_length_vector;
extern u8 menu_sprite_output[];
extern void *default_texture_list;

extern void draw_context_reapply_full(void);
extern void draw_context_pop(int);
extern void draw_context_push(Context *);
extern void draw_context_init_default(Context *);
extern void packed_colour_scale_bytes(u32,u8 *,f32,f32);
extern void *sprite_file_find_group(void *handle, s32 mode);
extern void sprite_file_release_table(void *resource);
extern void sprite_file_index(void *entry, void *descriptor);
extern void *model_load_register_textures(void *resource);
extern void *model_load_with_textures(char *name);
extern float screen_depth_map_range(float value);
extern void words_copy_block(void *destination, void *source, int size);
extern void *arena_allocate_or_move_list0(void *resource, int size);
extern void arena_free_list0(void *resource);
extern void arena_free_list0_clone(void *resource);
extern void *arena_allocate_list0(s32 size);
extern void *arena_allocate_tracked(int size);
extern int archive_total_size(void *resource);
extern int archive_member_size(void *resource, int index);
extern void *archive_member_data(void *resource, int index);
extern void *archive_load_whole(const char *path);
extern void collision_list_unlink(void *resource);
extern int task_release(RouteTask *task);
extern void *task_is_linked(RouteTask *task);
extern void texture_cache_release_list(void *resource, int mode);
extern void texture_cache_register_list(void *value);
extern void camera_restore_view(void);
extern void camera_save_view(void);
extern void camera_capture_target(void);
extern void primitive_textured_strip_2d(void *,u32,u32);
extern void render_matrix_transform_point(void *matrix, Vec3f *input, Vec3f *output);
extern void render_matrix_rotate_zyx(void *matrix, u32 x, u32 y, u32 z);
extern void render_matrix_set_identity(void *matrix);
extern int render_texture_bind_by_key(u32);
extern int render_texture_select_list(void *);

void menu_sprites_draw_list_at_origin(Event *event);
void menu_sprites_draw_placed_list(void **owners, MenuSpritesDrawPlacedListEntry *entries, s32 unused, f32 dx, f32 dy, f32 dz, MenuSpritesDrawPlacedListVec2f *offset, int index_wide);
s32 menu_sprites_draw_run(void **entries, MenuSpritesDrawRunItem *items, s32 count, MenuSpritesDrawPlacedListVec2f *origin, f32 z, f32 scale_x, f32 scale_y);
int menu_sprites_draw_models_at(MenuSpritesDrawModelsAtList *list, Resource *resource, u32 flags, f32 x, f32 y, f32 z, f32 rgb, f32 alpha);
s32 menu_sprites_draw_list_state(MenuSpritesDrawModelsAtList *list, Resource *resource, int flags_wide, f32 x, f32 y, f32 z, f32 rgb, f32 alpha);
u32 menu_sprites_draw_list_scaled_rotated(MenuSpritesDrawListScaledRotatedEvent *event);
void menu_sprite_quad_fill_scaled(MenuSpriteQuadFillScaledEvent *event, float x_scale, float y_scale, int mode);
void menu_sprites_draw_list_at(MenuSpritesDrawListAtEvent *event, const f32 *position);
void menu_sprites_draw_list_at_state(MenuSpritesDrawListAtEvent *event, const f32 *position);
void menu_sprite_quad_fill(MenuSpriteQuadFillScaledOutput *output, float x, float y, float z, MenuSpriteQuadFillScaledSource *input, MenuSpriteQuadFillScaledSource *source, u32 color);
void menu_sprite_quad_set_uvs(MenuSpriteQuadFillScaledOutput *output, MenuSpriteQuadFillScaledSource *source, int mode_wide);
void menu_resource_root_release(void *object);
void menu_resource_root_load(void *descriptor);
void *menu_load_model_with_textures(char *name);
void menu_restore_field_view(void);
void menu_save_field_view(void);
void menu_free_optional_block(void *resource);
void **menu_allocate_pointer_array(s32 count);
void menu_release_route_task(RouteTask *task);
void menu_release_route_tasks(RouteTask **tasks, s32 count);
void menu_rotate_length_vector(u32 *angles, Vec3f *vector_out, f32 length);

/* --- 0x801C4074: draw a sprite list at its origin --- */

#define MODELS(list) ((Model *)HOST((list)->models))

#define SOURCES(list) ((Source *)HOST((list)->sources))

#define TEXTURE_KEY(resource, index) \
    (*(u32 *)HOST(((Texture *)HOST(((TextureEntry *)HOST((resource)->entries))[index].texture))->data))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the list
 * is a sprite group sprite_file_find_group returns, at retail layout (src/game/include/sprite.h), so its
 * texture records and entries words (+0x00, +0x04) are guest addresses, read through
 * HOST(); the decomp's view declared them pointers, which moved the count to host +0x10
 * and the origin to host +0x1C/+0x20. The texture list, its name records and the cache's
 * records keep their retail layout too (sprite_quads.h), so the name records (+0x00),
 * cache record (+0x08) and slot (+0x0C) are guest addresses and the slot's first word is
 * the u32 key render_texture_bind_by_key binds.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * See the comment above the function.
 */

/*
 * Draws every model of event->list as a textured quad at the list's x/y,
 * stepping depth by 0.05 per model. Flags 2/4 push a temporary render state;
 * flag 1 is passed to the vertex submit.
 */
void menu_sprites_draw_list_at_origin(Event *event) {
    Context context;
    u8 bytes[4];
    u32 original;
    int i;
    void *output;
    Source *source;
    Model *model;
    f32 z;
    if(event->list==0)return;
    if(event->flags&6) {
    draw_context_init_default(&context);
    context.flags|=(event->flags>>2)&1;
    if(event->flags&2){context.mode=8;context.operation=10;}
    draw_context_push(&context);
    }
    render_texture_select_list(event->resource);
    output=menu_sprite_output;
    for(i=0;(u32)i<event->list->count;i++) {
    /* lbl_8034BBD4 = 0.05f depth step per model. */
    z=0.05f*(f32)i+event->z;
    model=&MODELS(event->list)[i];
    source=&SOURCES(event->list)[model->source];
    original=model->color;
    /* Retail quirk: these scaled bytes are unused; the unscaled colour is drawn. */
    packed_colour_scale_bytes(original,bytes,event->rgb,event->alpha);
    ((void (*)(void *, f32, f32, f32, Source *, Model *, u32))menu_sprite_quad_fill)(output,event->list->x,event->list->y,z,source,model,model->color);
    render_texture_bind_by_key(TEXTURE_KEY(event->resource, source->texture));
    primitive_textured_strip_2d(output,4,event->flags&1);
    model->color=original;
    }
    if(event->flags&6){draw_context_pop(0);draw_context_reapply_full();}
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801C4228: draw one placed sprite list --- */

#define HANDLE(kind) RESOURCE_ROOT_WORD(0x14 + 4 * (kind))

/*
 * Departure from the decomp: the resource
 * root menu_resource_root is ten host pointers (resource_root.h), so the entry's sprite
 * resource is root word 5 + kind, where the decomp's `char pad[0x14]; void *[]` view
 * read host +0x18 (word 3); and the owner list every caller passes, the root's retail
 * address + 8, is mapped to root word 2 (resource_root_entries), where on the host it
 * fell inside word 1.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Draws entry `index` of the table: its kind's group `mode` (sprite_file_find_group) with its
 * slot's texture list and its flags, at the offset plus the entry's position, depth
 * entry z + dx, colour scales dy and dz (menu_sprites_draw_list_state).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Root words 5-8: the four sprite resources. */

void menu_sprites_draw_placed_list(void **owners, MenuSpritesDrawPlacedListEntry *entries, s32 unused, f32 dx, f32 dy, f32 dz, MenuSpritesDrawPlacedListVec2f *offset, int index_wide)
{
    u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    MenuSpritesDrawPlacedListEntry *entry = &entries[index];
    void *handle;

    owners = resource_root_entries(owners);
    handle = sprite_file_find_group(HANDLE(entry->kind_00), entry->mode_02);
    ((s32 (*)(void *, void *, u16, f32, f32, f32, f32, f32))menu_sprites_draw_list_state)(handle, owners[entry->slot_10], (u16)entry->flags_12, offset->x + entry->x_04,
                offset->y + entry->y_08, entry->z_0C + dx, dy, dz);
}

/*
 * menu_sprites_draw_placed_glyph: one quad of a placed sprite list, moved (port only).
 *
 * Game: none; --save-files (decision 0032) draws file numbers past retail's from the
 *   quads of retail's (save_display_draw_slot_row_text).
 * In: as menu_sprites_draw_placed_list for entry `index`, plus from_x, the x its group's
 *   quad starts at (a quad's x0), and to_x, where to draw it instead.
 * Out: none.
 * Side effects: draws that one quad as menu_sprites_draw_placed_list draws the group
 *   (menu_sprites_draw_list_state with a one-quad list); nothing when no quad starts at
 *   from_x.
 * Confirmed: in runs, the save list's #08 to #98 drawn with retail's glyphs (2026-11-20).
 */
void menu_sprites_draw_placed_glyph(void **owners, MenuSpritesDrawPlacedListEntry *entries, int index, f32 from_x, f32 to_x,
                                    f32 dx, f32 dy, f32 dz, MenuSpritesDrawPlacedListVec2f *offset)
{
    MenuSpritesDrawPlacedListEntry *entry = &entries[index];
    List *group;
    List one;
    u32 i;

    owners = resource_root_entries(owners);
    group = (List *)sprite_file_find_group(HANDLE(entry->kind_00), entry->mode_02);
    for (i = 0; i < group->count; i++) {
        if (MODELS(group)[i].x0 == from_x) {
            one.sources = group->sources;
            one.models = group->models + i * (u32)sizeof(Model);
            one.count = 1;
            ((s32 (*)(void *, void *, u16, f32, f32, f32, f32, f32))menu_sprites_draw_list_state)(
                &one, owners[entry->slot_10], (u16)entry->flags_12, offset->x + entry->x_04 + (to_x - from_x),
                offset->y + entry->y_08, entry->z_0C + dx, dy, dz);
            return;
        }
    }
}

/* --- 0x801C4308: draw a run of menu sprites --- */

#define TABLE(index) RESOURCE_ROOT_WORD(0x14 + 4 * (index))

/*
 * Departure from the decomp: sprite_file_find_group
 * returns a host pointer (src/engine/graphics/fn_801D68C4.c), which the decomp declared u32 and
 * truncated, so the sprite group is kept as a pointer and passed to menu_sprites_draw_models_at as the
 * list it draws. The resource root menu_resource_root is ten host pointers (resource_root.h):
 * an item's table is root word 5 + table, where the decomp's `u8 pad[0x14]; void *[]`
 * view read host +0x18 (word 3); and the entry list every caller passes, the root's
 * retail address + 8, is mapped to root word 2 (resource_root_entries), where on the
 * host it fell inside word 1.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Pushes the render state, draws the items from last to first, each its table's group at
 * the origin plus its offset with its slot's texture list (menu_sprites_draw_models_at), pops the state
 * and returns the total entry count drawn.
 */

/* Root words 5-8: the four sprite resources. */

/* menu_sprites_draw_models_at is not yet sourced; its parameter list is read off this call site
 * (r3 text handle, r4 entry, r5 kind, f1..f5 position and scales). */

/*
 * menu_sprites_draw_run: draws a run of text or icon sprites from a resource entry list.
 *
 * Game: the menus' sprite labels and icons (used by the shop and discovery windows, e.g.
 *   shop_paged_item_list_task's frame entries and menu_panel_draw_anchor_marker's marker).
 * In: entries (the resource root's entry list: every caller passes menu_resource_root + 8); items and
 *   count (each a table, an entry and an offset); origin; z; scale_x, scale_y.
 * Out: the total number of entries drawn.
 * Side effects: pushes and pops the render state; draws through menu_sprites_draw_models_at.
 * Confirmed: read from code; the layout pass's follow-ups found its callers passing arguments in
 *   another order than its definition. Override since the
 *   milestone 2 import (PR #44).
 */
s32 menu_sprites_draw_run(void **entries, MenuSpritesDrawRunItem *items, s32 count, MenuSpritesDrawPlacedListVec2f *origin, f32 z, f32 scale_x, f32 scale_y)
{
    Context context;
    u32 i;
    s32 total;
    void *text;
    f32 depth;
    void *entry;
    u16 kind;

    entries = resource_root_entries(entries);
    total = 0;
    draw_context_init_default(&context);
    draw_context_push(&context);
    items += count;
    for (i = 0; i < (u32)count; i++) {
        items--;
        text = sprite_file_find_group(TABLE(items->table_00), items->index_02);
        depth = items->z_0C + z;
        kind = items->kind_12;
        entry = entries[items->slot_10];
        total += ((s32 (*)(void *, void *, int, f32, f32, f32, f32, f32))menu_sprites_draw_models_at)(text, entry, kind, origin->x + items->x_04, origin->y + items->y_08, depth, scale_x, scale_y);
    }
    draw_context_pop(0);
    draw_context_reapply_full();
    return total;
}

/* --- 0x801C441C: draw a sprite list's models at a position --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the list is a sprite group sprite_file_find_group returns, at retail layout (src/game/include/sprite.h),
 * so its texture records and entries words (+0x00, +0x04) are guest addresses, read
 * through HOST(); the decomp's view declared them pointers, which moved the count to
 * host +0x10. The texture list, its name records and the cache's records keep their
 * retail layout too (sprite_quads.h), so the name records (+0x00), cache record (+0x08)
 * and slot (+0x0C) are guest addresses and the slot's first word is the u32 key
 * render_texture_bind_by_key binds.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Binds the texture list, then draws every entry of the group at (x, y, z + 0.05 i)
 * with its colour scaled by rgb and alpha (packed_colour_scale_bytes), binding each entry's texture;
 * returns the entry count (0 for a null group).
 */

int menu_sprites_draw_models_at(MenuSpritesDrawModelsAtList *list, Resource *resource, u32 flags, f32 x, f32 y, f32 z, f32 rgb,
                f32 alpha) {
    u8 bytes[4];
    u32 color;
    u32 old_color;
    int i;
    u8 *output;
    Source *source;
    Model *model;
    if (list != 0) {
        render_texture_select_list(resource);
        output = menu_sprite_output;
        for (i = 0; (u32)i < list->count; i++) {
            model = &MODELS(list)[i];
            old_color = model->color;
            source = &SOURCES(list)[model->source];
            packed_colour_scale_bytes(old_color, bytes, rgb, alpha);
            color = ((u32)bytes[0] << 24) + ((u32)bytes[1] << 16) + ((u32)bytes[2] << 8) + bytes[3];
            menu_sprite_quad_fill(output, x, y, z + 0.05f * (f32)i, source, model, color);
            render_texture_bind_by_key(TEXTURE_KEY(resource, source->texture));
            primitive_textured_strip_2d(output, 4, flags & 1);
            model->color = old_color;
        }
        return list->count;
    }
    return 0; /* the null list, as (int)list read */
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801C45D4: draw a sprite list under a render state --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the
 * list is a sprite group sprite_file_find_group returns, at retail layout (src/game/include/sprite.h), so
 * its texture records and entries words (+0x00, +0x04) are guest addresses, read through
 * HOST(); the decomp's view declared them pointers, which moved the count to host +0x10.
 * The texture list, its name records and the cache's records keep their retail layout
 * too (sprite_quads.h), so the name records (+0x00), cache record (+0x08) and slot
 * (+0x0C) are guest addresses and the slot's first word is the u32 key render_texture_bind_by_key
 * binds.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * See the comment above the function.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/*
 * Draws every model of a sprite list at (x, y, z + 0.05 * i) with colours
 * scaled by rgb/alpha; returns the list count (0 for a null list).
 * Flags 2/4 push a temporary render state; flag 1 goes to the vertex submit.
 */
s32 menu_sprites_draw_list_state(MenuSpritesDrawModelsAtList *list, Resource *resource, int flags_wide, f32 x, f32 y, f32 z, f32 rgb, f32 alpha) {
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    Context context;
    u8 bytes[4];
    u32 original;
    int blend;
    int i;
    void *output;
    Source *source;
    Model *model;
    if(list!=0) {
    blend=flags&6;
    if(blend) {
    draw_context_init_default(&context);
    /* Flag 4 sets bit 0 of the render-state flags; flag 2 selects mode 8/op 10. */
    context.flags|=(flags>>2)&1;
    if(flags&2){context.mode=8;context.operation=10;}
    draw_context_push(&context);
    }
    render_texture_select_list(resource);
    output=menu_sprite_output;
    for(i=0;(u32)i<list->count;i++) {
    model=&MODELS(list)[i];
    source=&SOURCES(list)[model->source];
    original=model->color;
    packed_colour_scale_bytes(original,bytes,rgb,alpha);
    ((void (*)(void *, f32, f32, f32, Source *, Model *, u32))menu_sprite_quad_fill)(output,x,y,0.05f*(f32)i+z,source,model,((u32)bytes[0]<<24)+((u32)bytes[1]<<16)+((u32)bytes[2]<<8)+bytes[3]);
    render_texture_bind_by_key(TEXTURE_KEY(resource, source->texture));
    primitive_textured_strip_2d(output,4,flags&1);
    model->color=original;
    }
    if(blend){draw_context_pop(0);draw_context_reapply_full();}
    return list->count;
    }
    return 0; /* the null list, as (s32)list read */
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801C47E4: draw a sprite list scaled and rotated --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the
 * list is a sprite group sprite_file_find_group returns, at retail layout (src/game/include/sprite.h), so
 * its texture records and entries words (+0x00, +0x04) are guest addresses, read through
 * HOST(); the decomp's view declared them pointers, which moved the count to host +0x10.
 * The texture list, its name records and the cache's records keep their retail layout
 * too (sprite_quads.h), so the name records (+0x00), cache record (+0x08) and slot
 * (+0x0C) are guest addresses and the slot's first word is the u32 key render_texture_bind_by_key
 * binds. The null-list path, which leaves the event's address in r3 on the console,
 * returns 0; no caller reads it.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * See the comment above the function.
 */

static inline u32 pack(const u8 *bytes) {
    return ((u32)bytes[0]<<24)+((u32)bytes[1]<<16)+((u32)bytes[2]<<8)+bytes[3];
}
/*
 * Draws every model of event->list through the scaled/rotated quad builder
 * menu_sprite_quad_fill_scaled; flag 8 uses event->color_source scaled by rgb/alpha instead of
 * each model's colour. Returns the list count.
 */
u32 menu_sprites_draw_list_scaled_rotated(MenuSpritesDrawListScaledRotatedEvent *event) {
    Context context;
    u8 bytes[4];
    Packet packet;
    int i;
    if(event->list!=0) {
    if(event->flags&6) {
    draw_context_init_default(&context);
    context.flags|=(event->flags>>2)&1;
    if(event->flags&2){context.mode=8;context.operation=10;}
    draw_context_push(&context);
    }
    render_texture_select_list(event->resource);
    packet.output=menu_sprite_output;
    for(i=0;(u32)i<event->list->count;i++) {
    packet.x=event->x;
    packet.y=event->y;
    packet.z=0.05f*(f32)i+event->z;
    packet.model=&MODELS(event->list)[i];
    packet.source=&SOURCES(event->list)[packet.model->source];
    /* Flag 8: event colour scaled by rgb/alpha; otherwise the model colour. */
    if(event->flags&8) {
    packet.color=packet.model->color;
    packed_colour_scale_bytes(event->color_source,bytes,event->rgb,event->alpha);
    packet.color=pack(bytes);
    } else {
    packet.color=packet.model->color;
    }
    ((void (*)(Packet *, f32, f32, int))menu_sprite_quad_fill_scaled)(&packet,event->scale,event->angle,(u8)event->kind);
    render_texture_bind_by_key(TEXTURE_KEY(event->resource, packet.source->texture));
    primitive_textured_strip_2d(packet.output,4,event->flags&1);
    }
    if(event->flags&6){draw_context_pop(0);draw_context_reapply_full();}
    /* Retail has no return value on the null-list path (r3 = event). */
    return event->list->count;
    }
    return 0; /* no caller reads it on this path */
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801C4A04: fill a menu sprite quad, scaled --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * menu_sprite_quad_fill_scaled: fill a menu sprite quad, scaled.
 *
 * Game: builds the four corners of one menu sprite from its rectangle, with the right and bottom
 *   edges scaled.
 * In: event (position, depth, colour, the source rectangle, the output quad and the UV record),
 *   x_scale, y_scale, mode (the flip).
 * Out: none.
 * Side effects: writes the quad's four vertices (position, depth through screen_depth_map_range,
 *   colour) and its texture coordinates (menu_sprite_quad_set_uvs).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void menu_sprite_quad_fill_scaled(MenuSpriteQuadFillScaledEvent *event, float x_scale, float y_scale,
                 int mode) {
    float z = screen_depth_map_range(event->z);

    event->output->field_00 = event->x + event->source->field_04;
    event->output->field_04 = event->y + event->source->field_08;
    event->output->field_08 = z;
    event->output->field_14 = event->color;

    event->output->field_30 = event->source->field_0C * x_scale + event->x;
    event->output->field_34 = event->y + event->source->field_08;
    event->output->field_38 = z;
    event->output->field_44 = event->color;

    event->output->field_48 = event->source->field_0C * x_scale + event->x;
    event->output->field_4C = event->source->field_10 * y_scale + event->y;
    event->output->field_50 = z;
    event->output->field_5C = event->color;

    event->output->field_18 = event->x + event->source->field_04;
    event->output->field_1C = event->source->field_10 * y_scale + event->y;
    event->output->field_20 = z;
    event->output->field_2C = event->color;

    menu_sprite_quad_set_uvs(event->output, event->input, mode);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801C4B88: draw a sprite list at a position --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the list
 * is a sprite group sprite_file_find_group returns, at retail layout (src/game/include/sprite.h), so its
 * texture records and entries words (+0x00, +0x04) are guest addresses, read through
 * HOST(); the decomp's view declared them pointers, which moved the count to host +0x10.
 * The texture list, its name records and the cache's records keep their retail layout
 * too (sprite_quads.h), so the name records (+0x00), cache record (+0x08) and slot
 * (+0x0C) are guest addresses and the slot's first word is the u32 key render_texture_bind_by_key
 * binds.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Binds the event's texture list, then draws every entry of the group at the position
 * and depth event z + 0.05 i, its colour scaled by the event's rgb and alpha, binding
 * each entry's texture.
 */

void menu_sprites_draw_list_at(MenuSpritesDrawListAtEvent *event, const f32 *position) {
    u8 bytes[4];
    u32 original;
    int i;
    void *output;
    Source *source;
    Model *model;
    u32 color;
    f32 z;
    if(event->list==0)return;
    render_texture_select_list(event->resource);
    output=menu_sprite_output;
    for(i=0;(u32)i<event->list->count;i++) {
    z=0.05f*(f32)i+event->z;
    model=&MODELS(event->list)[i];
    source=&SOURCES(event->list)[model->source];
    original=model->color;
    packed_colour_scale_bytes(original,bytes,event->rgb,event->alpha);
    color=pack(bytes);
    ((void (*)(void *, f32, f32, f32, Source *, Model *, u32))menu_sprite_quad_fill)(output,position[0],position[1],z,source,model,color);
    render_texture_bind_by_key(TEXTURE_KEY(event->resource, source->texture));
    primitive_textured_strip_2d(output,4,event->flags&1);
    model->color=original;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801C4D00: draw a sprite list at a position under a render state --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the list is a sprite group sprite_file_find_group returns, at retail layout
 * (src/game/include/sprite.h), so its texture records and entries words (+0x00, +0x04) are
 * guest addresses, read through HOST(); the decomp's view declared them pointers, which
 * moved the count to host +0x10. The texture list, its name records and the cache's
 * records keep their retail layout too (sprite_quads.h), so the name records (+0x00),
 * cache record (+0x08) and slot (+0x0C) are guest addresses and the slot's first word is
 * the u32 key render_texture_bind_by_key binds.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Like menu_sprites_draw_list_at, under a render state pushed for event flags 2/4; flag 8 tints
 * every entry with the event's colour instead of its own.
 */

void menu_sprites_draw_list_at_state(MenuSpritesDrawListAtEvent *event, const f32 *position) {
    Context context;
    u8 bytes[4];
    u32 original;
    int i;
    void *output;
    Source *source;
    Model *model;
    u32 color;
    f32 z;
    if(event->list==0)return;
    if(event->flags&6) {
    draw_context_init_default(&context);
    context.flags|=(event->flags>>2)&1;
    if(event->flags&2){context.mode=8;context.operation=10;}
    draw_context_push(&context);
    }
    render_texture_select_list(event->resource);
    output=menu_sprite_output;
    for(i=0;(u32)i<event->list->count;i++) {
    z=0.05f*(f32)i+event->z;
    model=&MODELS(event->list)[i];
    source=&SOURCES(event->list)[model->source];
    original=model->color;
    if(event->flags&8) {
    packed_colour_scale_bytes(event->color_source,bytes,event->rgb,event->alpha);
    color=pack(bytes);
    } else {
    packed_colour_scale_bytes(original,bytes,event->rgb,event->alpha);
    color=pack(bytes);
    }
    ((void (*)(void *, f32, f32, f32, Source *, Model *, u32))menu_sprite_quad_fill)(output,position[0],position[1],z,source,model,color);
    render_texture_bind_by_key(TEXTURE_KEY(event->resource, source->texture));
    primitive_textured_strip_2d(output,4,event->flags&1);
    model->color=original;
    }
    if(event->flags&6){draw_context_pop(0);draw_context_reapply_full();}
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801C4F24: fill a menu sprite quad --- */

/*
 * menu_sprite_quad_fill: fill a menu sprite quad.
 *
 * Game: builds the four corners of one menu sprite from its rectangle at a position, unflipped.
 * In: output (the quad), x, y, z, input (the UV rectangle), source (the screen rectangle), color.
 * Out: none.
 * Side effects: writes the quad's four vertices and its texture coordinates (menu_sprite_quad_set_uvs, mode 0).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void menu_sprite_quad_fill(MenuSpriteQuadFillScaledOutput *output, float x, float y, float z,
                 MenuSpriteQuadFillScaledSource *input, MenuSpriteQuadFillScaledSource *source,
                 u32 color) {
    z = screen_depth_map_range(z);

    output->field_00 = x + source->field_04;
    output->field_04 = y + source->field_08;
    output->field_08 = z;
    output->field_14 = color;

    output->field_30 = x + source->field_0C;
    output->field_34 = y + source->field_08;
    output->field_38 = z;
    output->field_44 = color;

    output->field_48 = x + source->field_0C;
    output->field_4C = y + source->field_10;
    output->field_50 = z;
    output->field_5C = color;

    output->field_18 = x + source->field_04;
    output->field_1C = y + source->field_10;
    output->field_20 = z;
    output->field_2C = color;

    menu_sprite_quad_set_uvs(output, input, 0);
}

/* --- 0x801C5030: set a menu sprite quad's texture coordinates --- */

/*
 * menu_sprite_quad_set_uvs: set a menu sprite quad's texture coordinates.
 *
 * Game: gives the four corners their texture coordinates from one rectangle: mode 0 as is, 1 to 3
 *   the three other orientations (the rectangle's corners rotated a quarter turn at a time).
 *   Modes from 4 up change nothing.
 * In: output (the quad), source (the rectangle at +4..+0x10), mode.
 * Out: none.
 * Side effects: writes the eight coordinates.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the
 *   orientations are read from the assignments, not seen on screen
 */
void menu_sprite_quad_set_uvs(MenuSpriteQuadFillScaledOutput *output, MenuSpriteQuadFillScaledSource *source,
                 int mode_wide) { u8 mode = (u8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    switch (mode) {
    case 0:
        output->field_0C = source->field_04;
        output->field_10 = source->field_08;
        output->field_3C = source->field_0C;
        output->field_40 = source->field_08;
        output->field_54 = source->field_0C;
        output->field_58 = source->field_10;
        output->field_24 = source->field_04;
        output->field_28 = source->field_10;
        return;
    case 1:
        output->field_0C = source->field_0C;
        output->field_10 = source->field_08;
        output->field_3C = source->field_0C;
        output->field_40 = source->field_10;
        output->field_54 = source->field_04;
        output->field_58 = source->field_10;
        output->field_24 = source->field_04;
        output->field_28 = source->field_08;
        return;
    case 2:
        output->field_0C = source->field_0C;
        output->field_10 = source->field_10;
        output->field_3C = source->field_04;
        output->field_40 = source->field_10;
        output->field_54 = source->field_04;
        output->field_58 = source->field_08;
        output->field_24 = source->field_0C;
        output->field_28 = source->field_08;
        return;
    case 3:
        output->field_0C = source->field_04;
        output->field_10 = source->field_10;
        output->field_3C = source->field_04;
        output->field_40 = source->field_08;
        output->field_54 = source->field_0C;
        output->field_58 = source->field_08;
        output->field_24 = source->field_0C;
        output->field_28 = source->field_10;
        return;
    default:
        return;
    }
}

/* --- 0x801C516C: release the menu resource root --- */

#define SLOT(index) RESOURCE_ROOT_WORD(0x14 + 4 * (index))

/*
 * Departure from the decomp: the root
 * menu_resource_root is ten host pointers (resource_root.h), which its declared fields already
 * give. The model file in word 0 keeps its retail layout with guest addresses
 * (model_data.h), so its records word (+0x04) and the first record's texture list
 * (+0x20) are read through HOST(); the decomp's view declared them pointers, reading
 * host +0x08 and 8 bytes at +0x20.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Releases and frees each set sprite resource (words 5-8, sprite_file_release_table), releases the
 * model file's textures (texture_cache_release_list, mode 1) and frees it (word 0), and frees the
 * archive (word 9), clearing each word. The argument is unused.
 */

/* Root words 5-8: the four sprite resources. */

void menu_resource_root_release(void *object) {
    MenuResourceRootReleaseModel *model;
    int index;

    for (index = 0; index < 4; index++) {
        if (SLOT(index) != 0) {
            sprite_file_release_table(SLOT(index));
            arena_free_list0_clone(SLOT(index));
            SLOT(index) = 0;
        }
    }

    model = RESOURCE_ROOT_WORD(0x00);
    texture_cache_release_list(HOST(((MenuResourceRootReleaseRecord *)HOST(model->records_04))->textures_20), 1);
    arena_free_list0_clone(RESOURCE_ROOT_WORD(0x00));
    RESOURCE_ROOT_WORD(0x00) = 0;
    arena_free_list0_clone(RESOURCE_ROOT_WORD(0x24));
    RESOURCE_ROOT_WORD(0x24) = 0;
}

/* --- 0x801C5228: load the menu resource root --- */

#define MODEL_TEXTURES(model) \
    HOST(((MenuResourceRootReleaseRecord *)HOST(((MenuResourceRootReleaseModel *)(model))->records_04))->textures_20)

/*
 * Departure from the decomp: the root
 * menu_resource_root is ten host pointers (resource_root.h), which its declared fields already
 * give. The model file model_load_register_textures returns keeps its retail layout with guest addresses
 * (model_data.h), so its records word (+0x04) and the first record's texture list
 * (+0x20) are read through HOST(); the decomp's view declared them pointers, reading
 * host +0x08 and 8 bytes at +0x20.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Opens the archive `descriptor` (word 9), copies its entry 4 into a new block, shrinks
 * the archive by that size, registers and relocates the copy as a model file (word 0),
 * registers the textures of its first record's texture list and stores that list in
 * word 2, stores the texture list default_texture_list in word 3, and indexes archive entries
 * 0-3 into four new 0x14-byte sprite resources (words 5-8).
 */

/* The texture list of the model file's first record. */

void menu_resource_root_load(void *descriptor) {
    int index;
    void *entry;
    void *descriptor_entry;
    void *slot_descriptor;
    int size;
    int total;

    RESOURCE_ROOT_WORD(0x24) = archive_load_whole(descriptor);
    size = archive_member_size(RESOURCE_ROOT_WORD(0x24), 4);
    total = archive_total_size(RESOURCE_ROOT_WORD(0x24));
    entry = arena_allocate_tracked(size);
    descriptor_entry = archive_member_data(RESOURCE_ROOT_WORD(0x24), 4);
    words_copy_block(entry, descriptor_entry, size);
    RESOURCE_ROOT_WORD(0x24) =
        arena_allocate_or_move_list0(RESOURCE_ROOT_WORD(0x24), total - size);
    RESOURCE_ROOT_WORD(0x00) = model_load_register_textures(entry);
    texture_cache_register_list(MODEL_TEXTURES(RESOURCE_ROOT_WORD(0x00)));
    RESOURCE_ROOT_WORD(0x08) = MODEL_TEXTURES(RESOURCE_ROOT_WORD(0x00));
    RESOURCE_ROOT_WORD(0x0C) = &default_texture_list;

    for (index = 0; index < 4; index++) {
        RESOURCE_ROOT_WORD(0x14 + 4 * index) = arena_allocate_tracked(0x14);
        slot_descriptor =
            archive_member_data(RESOURCE_ROOT_WORD(0x24), index);
        sprite_file_index(RESOURCE_ROOT_WORD(0x14 + 4 * index), slot_descriptor);
    }
}

/* --- 0x801C5348: load a model with its textures for a menu --- */

/*
 * menu_load_model_with_textures: load a model with its textures for a menu.
 *
 * Game: a wrapper the ending uses: loads a named model and its textures.
 * In: name.
 * Out: the model (model_load_with_textures).
 * Side effects: loads files.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void *menu_load_model_with_textures(char *name) {
    return model_load_with_textures(name);
}

/* --- 0x801C5368: restore the field view after a menu --- */

/*
 * Pops the render state, applies the display preset, restores the live view
 * record camera_view from the saved 0x20-byte block camera_saved_view
 * (camera_restore_view) and captures the camera target.
 * Closing counterpart of menu_save_field_view.
 */
/*
 * menu_restore_field_view: restore the field view after a menu.
 *
 * Game: closing counterpart of menu_save_field_view: when a full-screen menu (the card menu after
 *   a save, the shop) closes, puts the renderer and the camera back as the field had them.
 * In: none.
 * Out: none.
 * Side effects: pops the draw context, reapplies it in full, restores the live view record
 *   (camera_restore_view) and captures the camera target.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void menu_restore_field_view(void) {
    draw_context_pop(0);
    draw_context_reapply_full();
    camera_restore_view();
    camera_capture_target();
}

/* --- 0x801C5398: save the field view as a menu opens --- */

/*
 * Departure from the decomp: the render-state record on its stack is the 0x28 bytes draw_context_fill_defaults
 * fills (flags, identifier, a word, four floats and three words up to +0x24), where the
 * decomp declared 0x24 bytes and draw_context_fill_defaults's last store went past it (ASan
 * stack-buffer-overflow at fn_801CAD3C.c:31 when the save menu opened). On the console
 * the store landed in the caller's frame padding.
 * porting rules: "Retail bugs the port must handle".
 *
 * Saves the live view record camera_view into camera_saved_view (camera_save_view), captures
 * the camera target (camera_capture_target), and pushes a default render state (draw_context_init_default
 * defaults, draw_context_push push).
 */

/*
 * menu_save_field_view: saves the field's view and pushes a default render state as a menu opens.
 *
 * Game: runs when a full-screen menu takes over from the field: the card (save) menu's state
 *   0 (save_menu_state0) and the shop screen (shop_screen_task_step), so the field's camera and view can
 *   be put back when the menu closes (inferred from the saved record).
 * In: none. Reads the live view record camera_view and the camera target.
 * Out: nothing.
 * Side effects: copies camera_view into camera_saved_view (camera_save_view); captures the camera
 *   target (camera_capture_target); fills a stack render-state record with mode 0 defaults
 *   (draw_context_init_default -> draw_context_fill_defaults) and pushes it (draw_context_push).
 * Confirmed: ASan run of the save route (opening-antonio-save.txt, frame ~25775): the record
 *   was declared 0x24 bytes and draw_context_fill_defaults's last store overflowed it (PR #46;
 *   the development notes "A stack record a callee fills can be larger"); the sweep of
 *   every draw_context_init_default/draw_context_fill_defaults caller followed (PR #70).
 */
void menu_save_field_view(void) {
    MenuSaveFieldViewContext context;

    camera_save_view();
    camera_capture_target();
    draw_context_init_default(&context);
    draw_context_push(&context);
}

/* --- 0x801C53CC: free an optional arena block --- */

/*
 * menu_free_optional_block: free an optional arena block.
 *
 * Game: frees a block if there is one.
 * In: resource (a list 0 arena block, or null).
 * Out: none.
 * Side effects: arena_free_list0.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void menu_free_optional_block(void *resource) {
    if (resource != 0) {
        arena_free_list0(resource);
    }
}

/* --- 0x801C53F4: allocates an array of `count` null pointers from the fixed arena --- */

/*
 * Allocates an array of `count` null pointers from the fixed arena; returns
 * null for count <= 0 or allocation failure. Drained by menu_release_route_tasks.
 */
void **menu_allocate_pointer_array(s32 count) {
    void **items;
    s32 i;

    items = 0;
    if (count > 0) {
        items = arena_allocate_list0(count * (s32)sizeof(void *));
        if (items != 0) {
            for (i = 0; i < count; i++) {
                items[i] = 0;
            }
        }
    }

    return items;
}

/* --- 0x801C54BC: releases a live route task --- */

/*
 * Releases a live route task: clears the controller's back-reference when it
 * points at this task, releases the task (task_release) and, when that returns
 * 0, unlinks and frees the route's resource at +0x1BC.
 */
void menu_release_route_task(RouteTask *task) {
    RouteObject *route;
    int has_backref;

    if (task_is_linked(task) != 0) {
        route = task->route_24;
        has_backref = 0;
        if (route != 0 && route->backref_1C8 != 0) {
            has_backref = 1;
        }

        if (has_backref && task == ((RouteTask *)skies_host_address(((RouteBackref *)skies_host_address(route->backref_1C8))->task_38))) {
            ((RouteBackref *)skies_host_address(route->backref_1C8))->task_38 = 0;
            ((RouteBackref *)skies_host_address(task->route_24->backref_1C8))->active_3C = 0;
        }

        /* route_24 is not null-checked on this path (the test above allowed null). */
        if (task_release(task) == 0) {
            route = task->route_24;
            if (route->resource_1BC != 0) {
                collision_list_unlink(((void *)skies_host_address(route->resource_1BC)));
                arena_free_list0(((void *)skies_host_address(route->resource_1BC)));
                route->resource_1BC = 0;
            }
        }
    }
}

/* --- 0x801C5570: release every route task of an array --- */

#define BACKREF(route) ((MenuReleaseRouteTasksRouteBackref *)HOST((route)->backref_1C8))

/*
 * Departure from the decomp: the actor
 * (the task's 0x270-byte payload) keeps its retail layout, so its resource (+0x1BC)
 * and field record (+0x1C8) slots hold guest addresses (guest.h); so does the
 * record's task slot (+0x38, model_data.h), compared with the task through HOST().
 * The task's slot 0 is at host +0x28 (task.h), where the decomp's declaration puts it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Applies the menu_release_route_task release to every non-null task of an array; the array
 * itself is neither cleared nor freed.
 */

/*
 * Applies the menu_release_route_task release to every non-null task of an array; the
 * array itself is neither cleared nor freed.
 */
void menu_release_route_tasks(RouteTask **tasks, s32 count) {
    RouteTask **cursor;
    RouteTask *task;
    MenuReleaseRouteTasksRouteObject *route;
    s32 i;
    int has_backref;

    if (tasks != 0) {
        cursor = tasks;
        for (i = 0; i < count; i++) {
            task = *cursor;
            if (task != 0 && task_is_linked(task) != 0) {
                route = task->route_24;
                has_backref = 0;
                if (route != 0 && route->backref_1C8 != 0) {
                    has_backref = 1;
                }

                if (has_backref && task == (RouteTask *)HOST(BACKREF(route)->task_38)) {
                    BACKREF(route)->task_38 = 0;
                    BACKREF(task->route_24)->active_3C = 0;
                }

                if (task_release(task) == 0) {
                    route = task->route_24;
                    if (route->resource_1BC != 0) {
                        collision_list_unlink(HOST(route->resource_1BC));
                        arena_free_list0(HOST(route->resource_1BC));
                        route->resource_1BC = 0;
                    }
                }
            }
            cursor++;
        }
    }
}

/* --- 0x801C5670: rotates the vector (0, 0, length) by the three angle words at angles and writes the result to vector_out --- */

/*
 * Rotates the vector (0, 0, length) by the three angle words at angles and
 * writes the result to vector_out. The length is left in the shared global
 * menu_length_vector.z.
 */
void menu_rotate_length_vector(u32 *angles, Vec3f *vector_out, f32 length) {
    u8 matrix[0x3C];
    Vec3f output;
    Vec3f input;
    Vec3f *global;
    u32 word0;
    u32 word1;
    u32 word2;

    if (vector_out != 0 && angles != 0) {
        global = &menu_length_vector;
        global->z = length;
        word2 = angles[2];
        word1 = angles[1];
        word0 = angles[0];

        /* Always-true guards from an inlined helper. */
        if (global != 0 && &output != 0) {
            render_matrix_set_identity(matrix);
            render_matrix_rotate_zyx(matrix, word0, word1, word2);

            if (matrix != 0) {
                global = &menu_length_vector;
                if (global != 0 && &output != 0) {
                    input.x = global->x;
                    input.y = global->y;
                    input.z = global->z;
                    render_matrix_transform_point(matrix, &input, &output);
                }
            }
        }

        vector_out->x = output.x;
        vector_out->y = output.y;
        vector_out->z = output.z;
    }
}
