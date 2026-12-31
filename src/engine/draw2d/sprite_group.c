/*
 * sprite_group: drawing a sprite group, the unit a menu or HUD screen is made of. A
 * group (sprite.h) is a list of entries, each a rectangle, a colour and a texture
 * record with its UV rectangle; a sprite file holds many groups.
 *
 * There are two ways to draw one. The quad drawers (sprite_group_draw_quads, sprite_group_draw_quads_state,
 * sprite_group_draw_quads_state2) draw its entries at once as textured quads. The emitters
 * (sprite_group_emit_to_ring, sprite_group_emit_to_ring_state, sprite_group_emit_to_ring_state2, sprite_group_emit_to_ring_logo) turn each entry into a sprite
 * record in the sprite ring (sprite_store.c) and draw it with sprite_draw_record, which can
 * scale and rotate. The short functions between them are the same calls with a fixed
 * texture list: the default one, or the list of the menu, party window or battle menu
 * sprite model. sprite_frame_table_build_small and sprite_frame_table_build build the frame table the emitters and
 * sprite_draw_record read. Everything is in the 640x480 screen space.
 *
 * The functions are in retail address order (0x801D4954 to 0x801D65B4) and still
 * carry their address names. A comment that begins "Override for" says what the port
 * changed from the decomp's source.
 */

#include <math.h>

#include "guest.h"
#include "draw_context.h"
#include "sprite.h" /* also s16, u8, s32, u32, f32 */

/* The three quad drawers were built with multiply-add fusing (decision 0013), and the
 * helper they share, sprite_quads_draw, is compiled where it is included: its depth
 * z + step * i fuses. */
#pragma STDC FP_CONTRACT ON
#include "sprite_quads.h"
#pragma STDC FP_CONTRACT OFF

/* The first seven words of a draw context, as sprite_copy_draw_context_head copies them. */
typedef struct DrawContextHead {
    u32 field_00;
    u32 field_04;
    u32 field_08;
    float field_0C;
    float field_10;
    float field_14;
    float field_18;
} DrawContextHead;

/* Set by sprite_group_emit_to_ring_logo around the title logo sprite (docs/title-logo.md). */
extern int skies_sprite_title_logo;

extern u8 title_sprite_data[];
extern u8 static_frame_table[];        /* the static frame table */
extern char default_texture_list;        /* the default texture list */
extern s32 sprite_group_draw_unblended;
extern void *battle_menu_sprites;
extern void *party_window_sprites;

extern void sprite_draw_record(void *sprite, s32 frame, s32 mode, f32 depth);
extern void draw_context_reapply_full(void);
extern f32 screen_depth_map_range(f32 depth);
extern void arena_free_list2(void *object);
extern void arena_free_list0_clone(void *allocation);
extern void *arena_allocate_list2(u32 size);
extern void *arena_allocate_tracked(u32 size);
extern s32 route_transition_is_active(void);
extern void texture_cache_release_list(void *resource, int mode);
extern void texture_cache_register_list(void *resource);
extern void chunk_cpu_set_four_values(f32 *color);

void sprite_arena_release(void* allocation);
DrawContextHead *sprite_copy_draw_context_head(const DrawContextHead *source);
void sprite_group_draw_quads_default(SpriteGroup *list, void *unused4, void *unused5, u32 flags, f32 z, f32 unusedF4, f32 rgb, f32 alpha);
void sprite_group_draw_quads(SpriteGroup *list, void *unused4, void *unused5, SpriteQuadList *resource, u32 flags, f32 unusedF1, f32 unusedF2, f32 z, f32 unusedF4, f32 rgb, f32 alpha, f32 unusedF7);
void sprite_group_draw_quads_state_default(SpriteGroup *list, u32 state_flags, u32 mode, u32 flags, f32 z, f32 unusedF4, f32 rgb, f32 alpha);
void sprite_group_draw_quads_state(SpriteGroup *list, u32 state_flags, u32 mode, SpriteQuadList *resource, u32 flags, f32 unusedF1, f32 unusedF2, f32 z, f32 unusedF4, f32 rgb, f32 alpha, f32 unusedF7);
void sprite_group_draw_quads_state2_default(void *list, u32 state_flags, u32 mode, u32 flags, float depth, float auxiliary, float rgb, float alpha);
void sprite_group_draw_quads_state2(SpriteGroup *list, u32 state_flags, u32 mode, SpriteQuadList *resource, u32 flags, f32 unusedF1, f32 unusedF2, f32 z, f32 unusedF4, f32 rgb, f32 alpha, f32 unusedF7);
void sprite_group_emit_shared_textures(void *group, u32 state_flags, u32 state_mode, f32 depth, f32 angle, f32 rgb, f32 alpha);
void sprite_group_emit_menu(void *group, u32 state_flags, u32 state_mode, f32 depth, f32 angle, f32 rgb, f32 alpha);
void sprite_group_emit_menu_second(void *group, u32 state_flags, u32 state_mode, void *unused, f32 depth, f32 angle, f32 rgb, f32 alpha);
void sprite_group_emit_menu_fourth(void *resource, unsigned int depth, unsigned int state_mode, float value0, float value1, float value2, float value3);
void sprite_group_emit_party_window(void *resource, u32 state_flags, u32 state_mode, f32 value0, f32 value1, f32 value2, f32 value3);
void sprite_group_emit_battle_menu(void *group, u32 state_flags, u32 state_mode, f32 value0, f32 value1, f32 value2, f32 value3);
void sprite_group_emit_to_ring(void *group, u32 state_flags, u32 state_mode, f32 scale_x, f32 scale_y, f32 depth, f32 angle, f32 rgb, f32 alpha, void *draw_arg);
void sprite_group_emit_to_ring_state(void *group, u32 state_flags, u32 state_mode, f32 scale_x, f32 scale_y, f32 depth, f32 angle, f32 rgb, f32 alpha, void *draw_arg);
void sprite_group_emit_to_ring_state2(void *group, u32 state_flags, u32 state_mode, f32 scale_x, f32 scale_y, f32 depth, f32 angle, f32 rgb, f32 alpha, void *draw_arg);
void sprite_group_emit_to_ring_logo(void *group, u32 state_flags, u32 state_mode, f32 scale_x, f32 scale_y, f32 depth, f32 angle, f32 rgb, f32 alpha, void *draw_arg);
u32 sprite_group_can_draw(SpriteGroup *group);
void sprite_frame_table_free(void* object);
void *sprite_frame_table_build_small(SpriteGroup *source);
void *sprite_frame_table_build(SpriteGroup *source);
void packed_colour_to_scaled_floats(u32 color, f32 *out, f32 rgb, f32 alpha);
void packed_colour_scale_bytes(u32 color, u8 *out, f32 rgb, f32 alpha);

/* --- 0x801D4954: release an arena allocation when there is one --- */

/* Releases an arena allocation (arena_free_list0_clone) when non-null. */
void sprite_arena_release(void* allocation) {
    if (allocation != 0) {
        arena_free_list0_clone(allocation);
    }
}

/* --- 0x801D497C: copy the head of a draw context into a new allocation --- */

DrawContextHead *sprite_copy_draw_context_head(const DrawContextHead *source)
{
    DrawContextHead *result = arena_allocate_tracked(sizeof(DrawContextHead));

    result->field_00 = source->field_00;
    result->field_04 = source->field_04;
    result->field_08 = source->field_08;
    result->field_0C = source->field_0C;
    result->field_10 = source->field_10;
    result->field_14 = source->field_14;
    result->field_18 = source->field_18;
    return result;
}

/* --- 0x801D49E4: draw a sprite group as quads, with the default textures --- */

void sprite_group_draw_quads_default(SpriteGroup *list, void *unused4, void *unused5, u32 flags, f32 z, f32 unusedF4, f32 rgb, f32 alpha)
{
    sprite_group_draw_quads(list, unused4, unused5, (SpriteQuadList *)&default_texture_list, flags, 1.0f, 1.0f, z, unusedF4, rgb, alpha, z);
}

/* --- 0x801D4A2C: draw a sprite group as textured quads --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Override for src/matching/fn_801D4A2C.c (draw a sprite group as textured quads): the
 * group keeps its retail layout and the texture list, its name record and cache record
 * are retail records too, so their address words are guest addresses (sprite_quads.h,
 * sprite.h). The decomp's views declared them pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Returns at once in the route-warp transition (route_transition_is_active). Binds the list's texture
 * and draws each entry as a quad at screen_depth_map_range(z + 0.05 * i) (sprite_quads_draw). The
 * second and third arguments and four of the floats are not read.
 */

/*
 * sprite_group_draw_quads: draws a sprite group as textured quads.
 *
 * Game: draws 2D sprite groups such as the battle's screen-capture sprites; does nothing
 *   during the route-warp transition (route_transition_is_active).
 * In: list, the sprite group (retail layout); resource, its texture list (retail layout:
 *   name and cache records reached through guest addresses); flags and the floats for
 *   placement (the second and third arguments and four floats are not read).
 * Out: nothing.
 * Side effects: binds the texture and draws each entry at depth screen_depth_map_range(z + 0.05 * i).
 * Confirmed: in a run, the battle's screen-capture sprites crashed here while it walked the
 *   group and its texture-list chain as host pointers (PR #17; the development notes "A
 *   chain inside retail-layout data holds guest addresses at every link").
 */
void sprite_group_draw_quads(SpriteGroup *list, void *unused4, void *unused5, SpriteQuadList *resource, u32 flags,
                 f32 unusedF1, f32 unusedF2, f32 z, f32 unusedF4, f32 rgb, f32 alpha, f32 unusedF7)
{
    (void)unused4;
    (void)unused5;
    (void)unusedF1;
    (void)unusedF2;
    (void)unusedF4;
    (void)unusedF7;
    if (route_transition_is_active() != 0) {
        return;
    }
    sprite_quads_draw(list, resource, flags, z, 0.05f, rgb, alpha);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801D4C54: draw a sprite group as quads under a render state, with the default textures --- */

void sprite_group_draw_quads_state_default(SpriteGroup *list, u32 state_flags, u32 mode, u32 flags, f32 z, f32 unusedF4, f32 rgb, f32 alpha)
{
    sprite_group_draw_quads_state(list, state_flags, mode, (SpriteQuadList *)&default_texture_list, flags, 1.0f, 1.0f, z, unusedF4, rgb, alpha, z);
}

/* --- 0x801D4C9C: draw a sprite group as textured quads under a render state --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Override for src/matching/fn_801D4C9C.c (draw a sprite group as textured quads under a
 * render state): the group keeps its retail layout and the texture list, its name record
 * and cache record are retail records too, so their address words are guest addresses
 * (sprite_quads.h, sprite.h). The decomp's views declared them pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Returns at once in the route-warp transition (route_transition_is_active). Pushes the current
 * render state (draw_context_init_default) with `state_flags` added and, in mode 1, blend factors
 * 8/10; binds the list's texture and draws each entry as a quad at
 * screen_depth_map_range(z + lbl_8034BDD0 * i) (sprite_quads_draw); then pops the state
 * (draw_context_pop, draw_context_reapply_full). Four of the floats are not read.
 */

/*
 * sprite_group_draw_quads_state: draws a sprite group as textured quads under its own render state.
 *
 * Game: like sprite_group_draw_quads, with extra state flags and, in mode 1, blending (factors 8/10);
 *   used by the battle's screen-capture sprites among others; does nothing during the
 *   route-warp transition.
 * In: list, the sprite group (retail layout); state_flags; mode; resource, its texture
 *   list (retail layout); flags and placement floats (four not read).
 * Out: nothing.
 * Side effects: pushes the render state (draw_context_init_default), draws each entry at
 *   screen_depth_map_range(z + lbl_8034BDD0 * i), pops it (draw_context_pop, draw_context_reapply_full).
 * Confirmed: in a run, the battle's screen-capture sprites crashed here while it walked the
 *   texture-list chain as host pointers (PR #17; the development notes "A chain inside
 *   retail-layout data holds guest addresses at every link").
 */
void sprite_group_draw_quads_state(SpriteGroup *list, u32 state_flags, u32 mode, SpriteQuadList *resource, u32 flags,
                 f32 unusedF1, f32 unusedF2, f32 z, f32 unusedF4, f32 rgb, f32 alpha, f32 unusedF7)
{
    DrawContext state;

    (void)unusedF1;
    (void)unusedF2;
    (void)unusedF4;
    (void)unusedF7;
    if (route_transition_is_active() != 0) {
        return;
    }
    draw_context_init_default(&state);
    state.value |= state_flags;
    if (mode == 1) {
        state.blend_source = 8;
        state.blend_destination = 10;
    }
    draw_context_push(&state);
    sprite_quads_draw(list, resource, flags, z, 0.0001f, rgb, alpha);
    draw_context_pop(0);
    draw_context_reapply_full();
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801D4F0C: draw a sprite group as quads under a render state (second form), with the default textures --- */

void sprite_group_draw_quads_state2_default(void *list, u32 state_flags, u32 mode, u32 flags,
                 float depth, float auxiliary, float rgb, float alpha) {
    sprite_group_draw_quads_state2(list, state_flags, mode, &default_texture_list, flags,
                 1.0f, 1.0f, depth, auxiliary, rgb, alpha,
                 depth);
}

/* --- 0x801D4F54: draw a sprite group as textured quads under a render state (second form) --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Override for src/matching/fn_801D4F54.c (draw a sprite group as textured quads under a
 * render state): the group keeps its retail layout and the texture list, its name record
 * and cache record are retail records too, so their address words are guest addresses
 * (sprite_quads.h, sprite.h). The decomp's views declared them pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Returns at once in the route-warp transition (route_transition_is_active). Pushes the current
 * render state (draw_context_init_default) with `state_flags` added and, in mode 1, blend factors
 * 8/10; binds the list's texture and draws each entry as a quad at
 * screen_depth_map_range(z + lbl_8034BDC4 * i) (sprite_quads_draw); then pops the state
 * (draw_context_pop, draw_context_reapply_full). Four of the floats are not read.
 */

/*
 * sprite_group_draw_quads_state2: draws a sprite group as textured quads under its own render state.
 *
 * Game: draws 2D sprite panels, among them the world map's Z panel (Map / To Bridge / Save,
 *   worldmap_ship_menu_draw through worldmap_ship_menu_task) and the battle's screen-capture sprites.
 * In: list, the sprite group (retail layout, sprite.h); state_flags, ORed into the render
 *   state's +0x08 word; mode (1 sets blend factors 8/10); resource, the texture list
 *   (retail layout; sprite_group_draw_quads_state2_default passes default_texture_list); flags; z, the first depth (each quad
 *   0.05 deeper, lbl_8034BDC4); rgb and alpha scales. Four float arguments are unused.
 * Out: nothing.
 * Side effects: none in the route-warp transition (route_transition_is_active); otherwise pushes a render
 *   state (draw_context_init_default, draw_context_push), binds the texture and draws each entry
 *   (sprite_quads_draw), then pops the state (draw_context_pop) and reapplies the base state
 *   (draw_context_reapply_full).
 * Confirmed: the battle's screen-capture sprites crashed while it walked the chain as host
 *   pointers (PR #17; the development notes "A chain inside retail-layout data holds guest
 *   addresses"); the world map's Z panel crashed at 0x15 in sprite_quads_draw until the
 *   panel's groups were read from the retail image (PR #67; "An override that copies a unit's
 *   pointer-bearing .data into host statics").
 */
void sprite_group_draw_quads_state2(SpriteGroup *list, u32 state_flags, u32 mode, SpriteQuadList *resource, u32 flags,
                 f32 unusedF1, f32 unusedF2, f32 z, f32 unusedF4, f32 rgb, f32 alpha, f32 unusedF7)
{
    DrawContext state;

    (void)unusedF1;
    (void)unusedF2;
    (void)unusedF4;
    (void)unusedF7;
    if (route_transition_is_active() != 0) {
        return;
    }
    draw_context_init_default(&state);
    state.value |= state_flags;
    if (mode == 1) {
        state.blend_source = 8;
        state.blend_destination = 10;
    }
    draw_context_push(&state);
    sprite_quads_draw(list, resource, flags, z, 0.05f, rgb, alpha);
    draw_context_pop(0);
    draw_context_reapply_full();
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801D51C4: emit a sprite group with field_menu_status_model's textures --- */

/*
 * Override for src/matching/fn_801D51C4.c (draw a sprite group with field_menu_status_model's
 * textures): the model file field_menu_status_model (field_menu_load_archive) keeps its retail layout with
 * guest addresses (model_data.h), so its records word (+0x04) and the first record's
 * texture list (+0x20) are read through HOST(); the decomp's view read 8 bytes at host
 * +0x08 and +0x20.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Draws through sprite_group_emit_to_ring_state2 with the model file's texture list, both scales
 * lbl_8034BDC0, and the caller's values (value0 passed again last).
 */

void sprite_group_emit_shared_textures(void *group, u32 state_flags, u32 state_mode, f32 depth, f32 angle, f32 rgb, f32 alpha)
{
    sprite_group_emit_to_ring_state2(group, state_flags, state_mode, 1.0f, 1.0f, depth, angle, rgb, alpha,
                HOST(((SpriteModelRecord *)HOST(field_menu_status_model->records_04))->textures_20));
}

/* --- 0x801D5210: emit a sprite group with the menu textures --- */

/*
 * Override for src/matching/fn_801D5210.c (emit a sprite group with the menu textures):
 * the model file in menu_sprite_model (menu_sprite_model_load or discovery_archive_load) keeps its retail layout
 * with guest addresses (model_data.h), so its records word (+0x04) and the first record's
 * texture list (+0x20) are read through HOST(), as src/game/battle/fn_8000AA58.c reads them;
 * the decomp's 8-byte pointers read the records word at host +0x08 and the list as 8
 * bytes.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Forwards to sprite_group_emit_to_ring with unit scales and the model's texture list as the draw
 * argument.
 */

void sprite_group_emit_menu(void *group, u32 state_flags, u32 state_mode, f32 depth, f32 angle, f32 rgb, f32 alpha)
{
    sprite_group_emit_to_ring(group, state_flags, state_mode, 1.0f, 1.0f, depth, angle, rgb, alpha,
                HOST(((SpriteModelRecord *)HOST(menu_sprite_model->records_04))->textures_20));
}

/* --- 0x801D525C: emit a sprite group with the menu textures (second emitter) --- */

/*
 * Override for src/matching/fn_801D525C.c (emit a sprite group with the menu textures):
 * the model file in menu_sprite_model (menu_sprite_model_load or discovery_archive_load) keeps its retail layout
 * with guest addresses (model_data.h), so its records word (+0x04) and the first record's
 * texture list (+0x20) are read through HOST(), as src/game/battle/fn_8000AA58.c reads them;
 * the decomp's 8-byte pointers read the records word at host +0x08 and the list as 8
 * bytes.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Forwards to sprite_group_emit_to_ring_state with the model's texture list and unit scales.
 */

void sprite_group_emit_menu_second(void *group, u32 state_flags, u32 state_mode, void *unused, f32 depth, f32 angle, f32 rgb, f32 alpha)
{
    sprite_group_emit_to_ring_state(group, state_flags, state_mode, 1.0f, 1.0f, depth, angle, rgb, alpha,
                HOST(((SpriteModelRecord *)HOST(menu_sprite_model->records_04))->textures_20));
}

/* --- 0x801D52A8: emit a sprite group with the menu textures (fourth emitter) --- */

/*
 * Override for src/matching/fn_801D52A8.c (emit a sprite group with the menu textures):
 * the draw mode and render-state flags are 32-bit words, as its callers pass them (the
 * menu payload's +0x7C/+0x80, menu_payload.h) and sprite_group_emit_to_ring_state2 takes them; the decomp
 * declared them `void *`. sprite_group_emit_to_ring_state2 is declared as its definition
 * (src/engine/graphics/fn_801D5A50.c) takes it, six floats then the draw argument; the decomp's
 * seventh float, which the emitter does not read, is dropped. The model file in
 * menu_sprite_model (menu_sprite_model_load or discovery_archive_load) keeps its retail layout with guest addresses
 * (model_data.h), so its records word (+0x04) and the first record's texture list (+0x20)
 * are read through HOST(), as src/game/battle/fn_8000AA58.c reads them; the decomp's 8-byte
 * pointers read the records word at host +0x08 and the list as 8 bytes.
 * Port rule: preserve retail ABI and data assumptions,
 * including the caller-side interleaving of sprite_group_emit_menu_fourth's prototype (defined words-first,
 * kept); Decision 0008 and Decision 0012.
 *
 * Forwards to sprite_group_emit_to_ring_state2 with unit scales, the depth, angle, rgb and alpha, and the
 * model's texture list as the draw argument.
 */

void sprite_group_emit_menu_fourth(void *resource, unsigned int depth, unsigned int state_mode,
                 float value0, float value1, float value2, float value3) {
    sprite_group_emit_to_ring_state2(resource, depth, state_mode,
                1.0f, 1.0f, value0, value1, value2, value3,
                HOST(((SpriteModelRecord *)HOST(menu_sprite_model->records_04))->textures_20));
}

/* --- 0x801D52F4: emit a sprite group with the party window textures --- */

/*
 * Override for src/matching/fn_801D52F4.c (draw a sprite group with the party window
 * textures): the model file keeps its retail layout with guest addresses
 * (model_data.h), so its records word (+0x04) and the first record's texture list
 * (+0x20) are read through HOST().
 * Retail also passes `value0` as a seventh float, which sprite_group_emit_to_ring_logo does not take
 * (src/engine/graphics/fn_801D5DD8.c): on PPC it only fills f8. The host call matches the
 * callee's prototype instead.
 * Port rule: preserve retail ABI and data assumptions ("Caller/callee prototype
 * width mismatches"); Decision 0008.
 *
 * Emits `group` through sprite_group_emit_to_ring_logo with both scales 1 (lbl_8034BDC0), the four given
 * values as depth, angle, rgb and alpha, and the texture list of party_window_sprite_model
 * (/battle/pcwindow.mld, battle_sprites_load).
 */

void sprite_group_emit_party_window(void *resource, u32 state_flags, u32 state_mode,
                 f32 value0, f32 value1, f32 value2, f32 value3) {
    sprite_group_emit_to_ring_logo(resource, state_flags, state_mode,
                1.0f, 1.0f,
                value0, value1, value2, value3,
                HOST(((SpriteModelRecord *)HOST(party_window_sprite_model->records_04))->textures_20));
}

/* Port only (--battle-bar): the same at another size, each picture's top left corner kept. */
void sprite_group_emit_party_window_scaled(void *resource, f32 scale_x, f32 scale_y, f32 depth, f32 bright) {
    sprite_group_emit_to_ring_logo(resource, 0, 0, scale_x, scale_y, depth, 0.0f, bright, 1.0f,
                HOST(((SpriteModelRecord *)HOST(party_window_sprite_model->records_04))->textures_20));
}

/* --- 0x801D5340: emit a sprite group with the battle menu textures --- */

/*
 * Override for src/matching/fn_801D5340.c (draw a sprite group with the battle menu
 * textures): the model file keeps its retail layout with guest addresses
 * (model_data.h), so its records word (+0x04) and the first record's texture list
 * (+0x20) are read through HOST().
 * Retail also passes `value0` as a seventh float, which sprite_group_emit_to_ring_logo does not take
 * (src/engine/graphics/fn_801D5DD8.c): on PPC it only fills f8. The host call matches the
 * callee's prototype instead.
 * Port rule: preserve retail ABI and data assumptions ("Caller/callee prototype
 * width mismatches"); Decision 0008.
 *
 * Emits `group` through sprite_group_emit_to_ring_logo with both scales 1 (lbl_8034BDC0), the four given
 * values as depth, angle, rgb and alpha, and the texture list of battle_menu_sprite_model
 * (/battle/command.mld, battle_sprites_load).
 */

void sprite_group_emit_battle_menu(void *group, u32 state_flags, u32 state_mode,
                 f32 value0, f32 value1, f32 value2, f32 value3)
{
    sprite_group_emit_to_ring_logo(group, state_flags, state_mode,
                1.0f, 1.0f,
                value0, value1, value2, value3,
                HOST(((SpriteModelRecord *)HOST(battle_menu_sprite_model->records_04))->textures_20));
}

/* --- 0x801D538C: emit a sprite group into the sprite ring --- */

/*
 * Override for src/matching/fn_801D538C.c (emit a sprite group into the sprite ring),
 * whole-function asm, written from its C reference and the
 * asm for the clamp and loop details. The group keeps its retail layout (guest
 * addresses read through HOST()); the ring records are the host sprite records
 * sprite_draw_record draws (sprite.h).
 * porting rules: "Assembly-owned replacement boundaries" (sprite_group_emit_to_ring / sprite_group_emit_to_ring_state /
 * sprite_group_emit_to_ring_state2 / sprite_group_emit_to_ring_logo); Decision 0008.
 *
 * Returns at once in the route-warp transition (route_transition_is_active) or for a null group, a
 * group without texture records or entries, or an empty group. Clamps depth to at
 * most -1, rgb to at least 0 and alpha to 0..1 (a NaN takes the bound), builds the
 * frame table (sprite_frame_table_build_small) and converts `angle` (degrees) to s16 units. For each
 * entry i it takes the next of the 2000 ring slots and fills it: position
 * origin + entry corner + the frame's half size, the scales, the angle, `draw_arg`
 * (the texture list) and the frame table; sets the material colour from the entry's
 * ARGB (top byte x alpha, the others x rgb, each / 255, chunk_cpu_set_four_values) and draws it
 * (sprite_draw_record, mode 0x23) at screen_depth_map_range(depth + 0.05 * i). The frame table is
 * freed unless it is the static static_frame_table. `state_flags` and `state_mode` are not
 * read; this variant pushes no render state.
 *
 * Retail reads the colour bytes through the GQR2 u8 fast cast (psq_l), an exact
 * conversion; the angle goes through fctiwz (toward zero, saturating) and the depth
 * step is a fused multiply-add (fmadds), as below.
 */

static s32 to_s32_toward_zero(f32 value)
{
    if (value != value) {
        return (s32)0x80000000u;
    }
    if (value >= 2147483648.0f) {
        return 0x7FFFFFFF;
    }
    if (value < -2147483648.0f) {
        return (s32)0x80000000u;
    }
    return (s32)value;
}

/*
 * sprite_group_emit_to_ring: emits a sprite group into the sprite ring (no render-state push; depth step
 *   0.05).
 *
 * Game: draws a 2D sprite group (menu art, HUD panels, title-path screens) at a scale, angle,
 *   brightness and alpha; nothing during the route-warp transition.
 * In: the group (retail layout); state flags and mode (not read by this variant); scale x/y;
 *   depth; angle in degrees; rgb; alpha; the texture list.
 * Out: nothing.
 * Side effects: builds and frees a frame table (sprite_frame_table_build_small); fills up to the group's entry
 *   count of the 2000 ring slots; sets the material colour (chunk_cpu_set_four_values) and draws each entry
 *   (sprite_draw_record, mode 0x23).
 * Confirmed: written from the decomp's C reference and the asm; the
 *   title path it was written for plays as in Dolphin.
 */
void sprite_group_emit_to_ring(void *group, u32 state_flags, u32 state_mode, f32 scale_x, f32 scale_y, f32 depth, f32 angle,
                 f32 rgb, f32 alpha, void *draw_arg)
{
    SpriteGroup *source = group;
    SpriteFrame *frames;
    s32 angle_word;
    u32 i;

    (void)state_flags;
    (void)state_mode;
    if (route_transition_is_active() != 0) {
        return;
    }
    if (source == 0 || source->textures_00 == 0 || source->entries_04 == 0 || source->count_08 < 1) {
        return;
    }
    if (!(depth <= -1.0f)) {
        depth = -1.0f;
    }
    if (!(rgb >= 0.0f)) {
        rgb = 0.0f;
    }
    if (!(alpha >= 0.0f)) {
        alpha = 0.0f;
    }
    if (!(1.0f >= alpha)) {
        alpha = 1.0f;
    }

    frames = sprite_frame_table_build_small(source);
    angle_word = to_s32_toward_zero(182.04445f * angle);
    for (i = 0; i < source->count_08; i++) {
        SpriteRecord *record;
        SpriteEntry *entry;
        u32 slot;
        u32 color;
        f32 rgba[4];

        slot = (u32)sprite_ring_index + 1;
        sprite_ring_index = (s32)slot;
        if (slot > SPRITE_RING_SLOTS - 1) {
            sprite_ring_index = 0;
        }
        record = (SpriteRecord *)(sprite_ring + (u32)sprite_ring_index * SPRITE_RING_STRIDE);
        record->texture_18 = draw_arg;
        record->angle_14 = angle_word;
        record->scale_x_0C = scale_x;
        record->scale_y_10 = scale_y;
        record->frames_1C = frames;

        entry = (SpriteEntry *)HOST(source->entries_04) + i;
        record->x_00 = (source->origin_x_14 + entry->x0_04) + (f32)frames[i].half_w_04;
        record->y_04 = (source->origin_y_18 + entry->y0_08) + (f32)frames[i].half_h_06;

        color = entry->color_14;
        rgba[0] = alpha * ((f32)(color >> 24) / 255.0f);
        rgba[1] = rgb * ((f32)((color >> 16) & 0xFF) / 255.0f);
        rgba[2] = rgb * ((f32)((color >> 8) & 0xFF) / 255.0f);
        rgba[3] = rgb * ((f32)(color & 0xFF) / 255.0f);
        chunk_cpu_set_four_values(rgba);

        sprite_draw_record(record, (s32)i, 0x23, screen_depth_map_range(__builtin_fmaf(0.05f, (f32)(s32)i, depth)));
    }

    if ((u8 *)frames != static_frame_table) {
        arena_free_list2(frames);
    }
}

/* --- 0x801D56C8: emit a sprite group into the sprite ring under a render state --- */

/*
 * Override for src/matching/fn_801D56C8.c (emit a sprite group into the sprite ring),
 * whole-function asm, written from its C reference and the
 * asm for the clamp and loop details. The group keeps its retail layout (guest
 * addresses read through HOST()); the ring records are the host sprite records
 * sprite_draw_record draws (sprite.h).
 * porting rules: "Assembly-owned replacement boundaries" (sprite_group_emit_to_ring / sprite_group_emit_to_ring_state /
 * sprite_group_emit_to_ring_state2 / sprite_group_emit_to_ring_logo); Decision 0008.
 *
 * Returns at once in the route-warp transition (route_transition_is_active) or for a null group, a
 * group without texture records or entries, or an empty group. Clamps depth to at
 * most -1, rgb to at least 0 and alpha to 0..1 (a NaN takes the bound), builds the
 * frame table (sprite_frame_table_build_small), then pushes a fresh render state (draw_context_init_default) with
 * `state_flags` ORed into its word +0x08 and, when `state_mode` is 1, words
 * +0x1C/+0x20 set to 8/10 (draw_context_push). `angle` (degrees) is converted to s16 units.
 * For each entry i it takes the next of the 2000 ring slots and fills it: position
 * origin + entry corner + the frame's half size, the scales, the angle, `draw_arg`
 * (the texture list) and the frame table; sets the material colour from the entry's
 * ARGB (top byte x alpha, the others x rgb, each / 255, chunk_cpu_set_four_values) and draws it
 * (sprite_draw_record, mode 0x23) at screen_depth_map_range(depth + 0.0001 * i). Afterwards it pops the
 * render state (draw_context_pop), restores the preset (draw_context_reapply_full) and frees the frame
 * table unless it is the static static_frame_table.
 *
 * Retail reads the colour bytes through the GQR2 u8 fast cast (psq_l), an exact
 * conversion; the angle goes through fctiwz (toward zero, saturating) and the depth
 * step is a fused multiply-add (fmadds), as below.
 */

/*
 * sprite_group_emit_to_ring_state: emits a sprite group into the sprite ring under its own render state (depth
 *   step 0.0001).
 *
 * Game: draws a 2D sprite group (menu art, HUD panels, title-path screens) at a scale, angle,
 *   brightness and alpha; nothing during the route-warp transition.
 * In: the group (retail layout); state flags (ORed into the render state's +0x08); state mode
 *   (1 sets +0x1C/+0x20 to 8/10); scale x/y; depth; angle in degrees; rgb; alpha; the texture
 *   list.
 * Out: nothing.
 * Side effects: pushes and pops a render state (draw_context_init_default, draw_context_pop) and restores the
 *   preset (draw_context_reapply_full); builds and frees a frame table; fills ring slots, sets the material
 *   colour and draws each entry (sprite_draw_record, mode 0x23).
 * Confirmed: written from the decomp's C reference and the asm; the
 *   title path it was written for plays as in Dolphin.
 */
void sprite_group_emit_to_ring_state(void *group, u32 state_flags, u32 state_mode, f32 scale_x, f32 scale_y, f32 depth, f32 angle,
                 f32 rgb, f32 alpha, void *draw_arg)
{
    SpriteGroup *source = group;
    SpriteFrame *frames;
    u32 state[10];
    s32 angle_word;
    u32 i;

    if (route_transition_is_active() != 0) {
        return;
    }
    if (source == 0 || source->textures_00 == 0 || source->entries_04 == 0 || source->count_08 < 1) {
        return;
    }
    if (!(depth <= -1.0f)) {
        depth = -1.0f;
    }
    if (!(rgb >= 0.0f)) {
        rgb = 0.0f;
    }
    if (!(alpha >= 0.0f)) {
        alpha = 0.0f;
    }
    if (!(1.0f >= alpha)) {
        alpha = 1.0f;
    }

    frames = sprite_frame_table_build_small(source);
    draw_context_init_default(state);
    state[2] |= state_flags;
    if (state_mode == 1) {
        state[7] = 8;
        state[8] = 10;
    }
    draw_context_push(state);
    angle_word = to_s32_toward_zero(182.04445f * angle);
    for (i = 0; i < source->count_08; i++) {
        SpriteRecord *record;
        SpriteEntry *entry;
        u32 slot;
        u32 color;
        f32 rgba[4];

        slot = (u32)sprite_ring_index + 1;
        sprite_ring_index = (s32)slot;
        if (slot > SPRITE_RING_SLOTS - 1) {
            sprite_ring_index = 0;
        }
        record = (SpriteRecord *)(sprite_ring + (u32)sprite_ring_index * SPRITE_RING_STRIDE);
        record->texture_18 = draw_arg;
        record->angle_14 = angle_word;
        record->scale_x_0C = scale_x;
        record->scale_y_10 = scale_y;
        record->frames_1C = frames;

        entry = (SpriteEntry *)HOST(source->entries_04) + i;
        record->x_00 = (source->origin_x_14 + entry->x0_04) + (f32)frames[i].half_w_04;
        record->y_04 = (source->origin_y_18 + entry->y0_08) + (f32)frames[i].half_h_06;

        color = entry->color_14;
        rgba[0] = alpha * ((f32)(color >> 24) / 255.0f);
        rgba[1] = rgb * ((f32)((color >> 16) & 0xFF) / 255.0f);
        rgba[2] = rgb * ((f32)((color >> 8) & 0xFF) / 255.0f);
        rgba[3] = rgb * ((f32)(color & 0xFF) / 255.0f);
        chunk_cpu_set_four_values(rgba);

        sprite_draw_record(record, (s32)i, 0x23, screen_depth_map_range(__builtin_fmaf(0.0001f, (f32)(s32)i, depth)));
    }

    draw_context_pop(0);
    draw_context_reapply_full();
    if ((u8 *)frames != static_frame_table) {
        arena_free_list2(frames);
    }
}

/* --- 0x801D5A50: emit a sprite group into the sprite ring under a render state (second form) --- */

/*
 * Override for src/matching/fn_801D5A50.c (emit a sprite group into the sprite ring),
 * whole-function asm, written from its C reference and the
 * asm for the clamp and loop details. The group keeps its retail layout (guest
 * addresses read through HOST()); the ring records are the host sprite records
 * sprite_draw_record draws (sprite.h).
 * porting rules: "Assembly-owned replacement boundaries" (sprite_group_emit_to_ring / sprite_group_emit_to_ring_state /
 * sprite_group_emit_to_ring_state2 / sprite_group_emit_to_ring_logo); Decision 0008.
 *
 * Returns at once in the route-warp transition (route_transition_is_active) or for a null group, a
 * group without texture records or entries, or an empty group. Clamps depth to at
 * most -1, rgb to at least 0 and alpha to 0..1 (a NaN takes the bound), builds the
 * frame table (sprite_frame_table_build_small), then pushes a fresh render state (draw_context_init_default) with
 * `state_flags` ORed into its word +0x08 and, when `state_mode` is 1, words
 * +0x1C/+0x20 set to 8/10 (draw_context_push). `angle` (degrees) is converted to s16 units.
 * For each entry i it takes the next of the 2000 ring slots and fills it: position
 * origin + entry corner + the frame's half size, the scales, the angle, `draw_arg`
 * (the texture list) and the frame table; sets the material colour from the entry's
 * ARGB (top byte x alpha, the others x rgb, each / 255, chunk_cpu_set_four_values) and draws it
 * (sprite_draw_record, mode 0x23) at screen_depth_map_range(depth + 0.05 * i). Afterwards it pops the
 * render state (draw_context_pop), restores the preset (draw_context_reapply_full) and frees the frame
 * table unless it is the static static_frame_table.
 *
 * Retail reads the colour bytes through the GQR2 u8 fast cast (psq_l), an exact
 * conversion; the angle goes through fctiwz (toward zero, saturating) and the depth
 * step is a fused multiply-add (fmadds), as below.
 */

/*
 * sprite_group_emit_to_ring_state2: emits a sprite group into the sprite ring under its own render state (depth
 *   step 0.05).
 *
 * Game: draws a 2D sprite group (menu art, HUD panels, title-path screens) at a scale, angle,
 *   brightness and alpha; nothing during the route-warp transition.
 * In: the group (retail layout); state flags (ORed into the render state's +0x08); state mode
 *   (1 sets +0x1C/+0x20 to 8/10); scale x/y; depth; angle in degrees; rgb; alpha; the texture
 *   list.
 * Out: nothing.
 * Side effects: pushes and pops a render state (draw_context_init_default, draw_context_pop) and restores the
 *   preset (draw_context_reapply_full); builds and frees a frame table; fills ring slots, sets the material
 *   colour and draws each entry (sprite_draw_record, mode 0x23).
 * Confirmed: written from the decomp's C reference and the asm; the
 *   title path it was written for plays as in Dolphin.
 */
void sprite_group_emit_to_ring_state2(void *group, u32 state_flags, u32 state_mode, f32 scale_x, f32 scale_y, f32 depth, f32 angle,
                 f32 rgb, f32 alpha, void *draw_arg)
{
    SpriteGroup *source = group;
    SpriteFrame *frames;
    u32 state[10];
    s32 angle_word;
    u32 i;

    if (route_transition_is_active() != 0) {
        return;
    }
    if (source == 0 || source->textures_00 == 0 || source->entries_04 == 0 || source->count_08 < 1) {
        return;
    }
    if (!(depth <= -1.0f)) {
        depth = -1.0f;
    }
    if (!(rgb >= 0.0f)) {
        rgb = 0.0f;
    }
    if (!(alpha >= 0.0f)) {
        alpha = 0.0f;
    }
    if (!(1.0f >= alpha)) {
        alpha = 1.0f;
    }

    frames = sprite_frame_table_build_small(source);
    draw_context_init_default(state);
    state[2] |= state_flags;
    if (state_mode == 1) {
        state[7] = 8;
        state[8] = 10;
    }
    draw_context_push(state);
    angle_word = to_s32_toward_zero(182.04445f * angle);
    for (i = 0; i < source->count_08; i++) {
        SpriteRecord *record;
        SpriteEntry *entry;
        u32 slot;
        u32 color;
        f32 rgba[4];

        slot = (u32)sprite_ring_index + 1;
        sprite_ring_index = (s32)slot;
        if (slot > SPRITE_RING_SLOTS - 1) {
            sprite_ring_index = 0;
        }
        record = (SpriteRecord *)(sprite_ring + (u32)sprite_ring_index * SPRITE_RING_STRIDE);
        record->texture_18 = draw_arg;
        record->angle_14 = angle_word;
        record->scale_x_0C = scale_x;
        record->scale_y_10 = scale_y;
        record->frames_1C = frames;

        entry = (SpriteEntry *)HOST(source->entries_04) + i;
        record->x_00 = (source->origin_x_14 + entry->x0_04) + (f32)frames[i].half_w_04;
        record->y_04 = (source->origin_y_18 + entry->y0_08) + (f32)frames[i].half_h_06;

        color = entry->color_14;
        rgba[0] = alpha * ((f32)(color >> 24) / 255.0f);
        rgba[1] = rgb * ((f32)((color >> 16) & 0xFF) / 255.0f);
        rgba[2] = rgb * ((f32)((color >> 8) & 0xFF) / 255.0f);
        rgba[3] = rgb * ((f32)(color & 0xFF) / 255.0f);
        chunk_cpu_set_four_values(rgba);

        sprite_draw_record(record, (s32)i, 0x23, screen_depth_map_range(__builtin_fmaf(0.05f, (f32)(s32)i, depth)));
    }

    draw_context_pop(0);
    draw_context_reapply_full();
    if ((u8 *)frames != static_frame_table) {
        arena_free_list2(frames);
    }
}

/* --- 0x801D5DD8: emit a sprite group into the sprite ring (the title logo passes through here) --- */

/*
 * Override for src/matching/fn_801D5DD8.c (emit a sprite group into the sprite ring),
 * whole-function asm, written from its C reference and the
 * asm for the clamp and loop details. The group keeps its retail layout (guest
 * addresses read through HOST()); the ring records are the host sprite records
 * sprite_draw_record draws (sprite.h).
 * porting rules: "Assembly-owned replacement boundaries" (sprite_group_emit_to_ring / sprite_group_emit_to_ring_state /
 * sprite_group_emit_to_ring_state2 / sprite_group_emit_to_ring_logo); Decision 0008.
 *
 * Returns at once in the route-warp transition (route_transition_is_active) or for a null group, a
 * group without texture records or entries, or an empty group. Builds the frame table
 * (sprite_frame_table_build_small), then pushes a fresh render state (draw_context_init_default) with `state_flags`
 * ORed into its word +0x08 and, when `state_mode` is 1, words +0x1C/+0x20 set to 8/10
 * (draw_context_push); then clamps depth to at most -1, rgb to at least 0 and alpha to 0..1
 * (a NaN takes the bound). `angle` is already in s16 units and is only truncated to
 * an integer. For each entry i it takes the next of the 2000 ring slots and fills it:
 * position origin + entry corner + the frame's half size, the scales, the angle,
 * `draw_arg` (the texture list) and the frame table; sets the material colour from
 * the entry's ARGB (top byte x alpha, the others x rgb, each / 255, chunk_cpu_set_four_values) and
 * draws it (sprite_draw_record, mode 3 when sprite_group_draw_unblended is 1, else 0x23) at
 * screen_depth_map_range(depth + 0.0001 * i). Afterwards it pops the render state (draw_context_pop),
 * restores the preset (draw_context_reapply_full) and frees the frame table unless it is the static
 * static_frame_table.
 *
 * Retail reads the colour bytes through the GQR2 u8 fast cast (psq_l), an exact
 * conversion; the angle goes through fctiwz (toward zero, saturating) and the depth
 * step is a fused multiply-add (fmadds), as below.
 */

/* The title logo sprite: entry 0 of the title screen's first list (title_sprite_data +0x138,
 * drawn by the title states title_movie_state_advance_or_leave, title_movie_state_run_menu, title_movie_state_fade_list and title_movie_state_restart_music).
 * sprite_draw_record draws it with the Eternal logo while this is set (docs/title-logo.md). */
int skies_sprite_title_logo;

/*
 * sprite_group_emit_to_ring_logo: emits a sprite group into the sprite ring under its own render state, with
 *   the angle already in s16 units (depth step 0.0001).
 *
 * Game: draws a 2D sprite group (menu art, HUD panels, title-path screens); nothing during
 *   the route-warp transition.
 * In: the group (retail layout); state flags and mode; scale x/y; depth; angle (s16 units);
 *   rgb; alpha; the texture list; sprite_group_draw_unblended (1 draws in mode 3 instead of 0x23).
 * Out: nothing.
 * Side effects: pushes and pops a render state and restores the preset; builds and frees a
 *   frame table; fills ring slots, sets the material colour and draws each entry
 *   (sprite_draw_record). Host: flags the title logo sprite (title_sprite_data +0x138, entry 0) so
 *   sprite_draw_record draws the Eternal logo (docs/title-logo.md).
 * Confirmed: written from the decomp's C reference and the asm; the
 *   title path it was written for plays as in Dolphin.
 */
void sprite_group_emit_to_ring_logo(void *group, u32 state_flags, u32 state_mode, f32 scale_x, f32 scale_y, f32 depth, f32 angle,
                 f32 rgb, f32 alpha, void *draw_arg)
{
    SpriteGroup *source = group;
    SpriteFrame *frames;
    u32 state[10];
    s32 angle_word;
    u32 i;

    if (route_transition_is_active() != 0) {
        return;
    }
    if (source == 0 || source->textures_00 == 0 || source->entries_04 == 0 || source->count_08 < 1) {
        return;
    }
    frames = sprite_frame_table_build_small(source);
    draw_context_init_default(state);
    state[2] |= state_flags;
    if (state_mode == 1) {
        state[7] = 8;
        state[8] = 10;
    }
    draw_context_push(state);
    if (!(depth <= -1.0f)) {
        depth = -1.0f;
    }
    if (!(rgb >= 0.0f)) {
        rgb = 0.0f;
    }
    if (!(alpha >= 0.0f)) {
        alpha = 0.0f;
    }
    if (!(1.0f >= alpha)) {
        alpha = 1.0f;
    }

    angle_word = to_s32_toward_zero(angle);
    for (i = 0; i < source->count_08; i++) {
        SpriteRecord *record;
        SpriteEntry *entry;
        u32 slot;
        u32 color;
        f32 rgba[4];
        s32 mode;

        slot = (u32)sprite_ring_index + 1;
        sprite_ring_index = (s32)slot;
        if (slot > SPRITE_RING_SLOTS - 1) {
            sprite_ring_index = 0;
        }
        record = (SpriteRecord *)(sprite_ring + (u32)sprite_ring_index * SPRITE_RING_STRIDE);
        record->texture_18 = draw_arg;
        record->angle_14 = angle_word;
        record->scale_x_0C = scale_x;
        record->scale_y_10 = scale_y;
        record->frames_1C = frames;

        entry = (SpriteEntry *)HOST(source->entries_04) + i;
        record->x_00 = (source->origin_x_14 + entry->x0_04) + (f32)frames[i].half_w_04;
        record->y_04 = (source->origin_y_18 + entry->y0_08) + (f32)frames[i].half_h_06;

        color = entry->color_14;
        rgba[0] = alpha * ((f32)(color >> 24) / 255.0f);
        rgba[1] = rgb * ((f32)((color >> 16) & 0xFF) / 255.0f);
        rgba[2] = rgb * ((f32)((color >> 8) & 0xFF) / 255.0f);
        rgba[3] = rgb * ((f32)(color & 0xFF) / 255.0f);
        chunk_cpu_set_four_values(rgba);

        mode = 0x23;
        if (sprite_group_draw_unblended == 1) {
            mode = 3;
        }
        skies_sprite_title_logo = (u8 *)group == title_sprite_data + 0x138 && i == 0;
        sprite_draw_record(record, (s32)i, mode, screen_depth_map_range(__builtin_fmaf(0.0001f, (f32)(s32)i, depth)));
        skies_sprite_title_logo = 0;
    }

    draw_context_pop(0);
    draw_context_reapply_full();
    if ((u8 *)frames != static_frame_table) {
        arena_free_list2(frames);
    }
}

/* --- 0x801D616C: whether a sprite group can be drawn --- */

/*
 * Override for src/matching/fn_801D616C.c (is a sprite group drawable): the group keeps
 * its retail layout (sprite.h), its texture records and entries (+0x00, +0x04) guest
 * addresses and its count at +0x08. The decomp's view read the two words as one
 * 8-byte pointer, the count as the second and the pad at +0x10 as the count.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Returns 1 when the group, its texture records and its entries are there and it has
 * at least one entry; otherwise 0.
 */

/*
 * sprite_group_can_draw: says whether a sprite group can be drawn.
 *
 * Game: the guard every sprite-group drawer runs first (sprite_group_draw_marker, sprite_group_draw_through_ring,
 *   sprite_group_draw_with_texture_list), on the Map screen's route markers and panels among others.
 * In: group, a sprite group in retail layout (sprite.h): texture records +0x00 and entries
 *   +0x04 as guest addresses, count +0x08.
 * Out: 1 when the group, its texture records and its entries are set and it has at least
 *   one entry; otherwise 0.
 * Side effects: none.
 * Confirmed: opening the Map from Shrine Island's menu crashed in sprite_group_draw_with_texture_list; this and the
 *   other plain-decomp sprite-group units read the group through a host-pointer view and had
 *   never run; after the fix the Map draws as in Dolphin (PR #76; the development notes
 *   "Open every screen a new scene offers before calling it done").
 */
u32 sprite_group_can_draw(SpriteGroup *group)
{
    if (group == 0) return 0;
    if (group->textures_00 == 0) return 0;
    if (group->entries_04 == 0) return 0;
    return group->count_08 >= 1;
}

/* --- 0x801D61C4: free a frame table unless it is the static one --- */

/*
 * Frees an object (arena_free_list2) unless it is the static default object
 * static_frame_table.
 */
void sprite_frame_table_free(void* object) {
    if (object != static_frame_table) {
        arena_free_list2(object);
    }
}

/* --- 0x801D61F4: build a group's frame table, in the static buffer when it is small --- */

/*
 * Override for src/matching/fn_801D61F4.c (build the s16 sprite-frame table, static
 * buffer for small counts), whole-function asm, written from its C reference in
 * the decompiled source. The group keeps its retail layout, so its texture-record and
 * entry words hold guest addresses read through HOST() (sprite.h).
 * porting rules: "Assembly-owned replacement boundaries" (sprite_frame_table_build_small / sprite_frame_table_build)
 * (see the development notes); Decision 0008.
 *
 * Returns a table of `count` 0x14-byte frame records: the static static_frame_table when
 * count <= 15, which sprite_frame_table_free and the emitters recognise and do not free, else a
 * fresh arena_allocate_list2 block (never checked for null, as in retail). For each entry, with
 * its texture record t: w = s16sat(x1 - x0), h = s16sat(y1 - y0), half sizes w / 2 and
 * h / 2 (toward zero), u0..v1 = s16sat(256 * t->u0..v1) and key = (s16)t->key; +0x12
 * is left as it was. Two live tables of 15 or fewer entries share the static buffer.
 *
 * Retail converts the floats through the GQR5 s16 fast cast (psq_st), which truncates
 * toward zero and saturates to the s16 range, as below.
 */

static s16 to_s16(f32 value)
{
    if (!(value > -32768.0f)) {
        return value != value ? 0 : -32768;
    }
    if (value >= 32767.0f) {
        return 32767;
    }
    return (s16)(s32)value;
}

/*
 * sprite_frame_table_build_small: builds a sprite group's s16 frame table, in a static buffer for 15 or fewer
 *   entries.
 *
 * Game: the per-frame sizes and texture coordinates of a 2D sprite group the emitters draw.
 * In: the group (retail layout: texture records and entries as guest addresses).
 * Out: the table of 0x14-byte frame records: static_frame_table for count <= 15 (never freed, and
 *   shared by any two such live tables), else a fresh arena_allocate_list2 block (not checked for
 *   null, as retail).
 * Side effects: writes each record's size, half size, UVs (256 * uv, saturated) and key.
 * Confirmed: written from the decomp's C reference; the title path it
 *   was written for plays as in Dolphin.
 */
void *sprite_frame_table_build_small(SpriteGroup *source)
{
    SpriteFrame *table;
    SpriteFrame *out;
    u32 i;

    if (source->count_08 <= 15) {
        table = (SpriteFrame *)static_frame_table;
    } else {
        table = arena_allocate_list2(source->count_08 * 0x14);
    }
    out = table;
    for (i = 0; i < source->count_08; i++, out++) {
        SpriteEntry *entry = (SpriteEntry *)HOST(source->entries_04) + i;
        SpriteTexture *texture = (SpriteTexture *)HOST(source->textures_00) + entry->texture_00;

        out->w_00 = to_s16(entry->x1_0C - entry->x0_04);
        out->h_02 = to_s16(entry->y1_10 - entry->y0_08);
        out->half_w_04 = out->w_00 / 2;
        out->half_h_06 = out->h_02 / 2;
        out->u0_08 = to_s16(256.0f * texture->u0_04);
        out->v0_0A = to_s16(256.0f * texture->v0_08);
        out->u1_0C = to_s16(256.0f * texture->u1_0C);
        out->v1_0E = to_s16(256.0f * texture->v1_10);
        out->key_10 = (s16)texture->key_00;
    }
    return table;
}

/* --- 0x801D6398: build a group's frame table --- */

/*
 * Override for src/matching/fn_801D6398.c (build the s16 sprite-frame table),
 * whole-function asm, written from its C reference. The
 * group keeps its retail layout, so its texture-record and entry words hold guest
 * addresses read through HOST() (sprite.h).
 * porting rules: "Assembly-owned replacement boundaries" (sprite_frame_table_build_small / sprite_frame_table_build)
 * (see the development notes); Decision 0008.
 *
 * Returns a fresh arena_allocate_list2 block of `count` 0x14-byte frame records (never
 * checked for null, as in retail; sprite_frame_table_build_small is the variant with a static buffer for
 * small counts). Its caller is sprite_group_draw_through_ring, which releases it through sprite_frame_table_free;
 * the decomp's unit declares the group with host pointers, so it has an override of
 * its own (src/engine/graphics/fn_801D81C0.c) that reads the group in the retail layout.
 * For each entry, with its texture record t: w = s16sat(x1 - x0),
 * h = s16sat(y1 - y0), half sizes w / 2 and h / 2 (toward zero),
 * u0..v1 = s16sat(256 * t->u0..v1) and key = (s16)t->key; +0x12 is left as it was.
 *
 * Retail converts the floats through the GQR5 s16 fast cast (psq_st), which truncates
 * toward zero and saturates to the s16 range, as below.
 */

/*
 * sprite_frame_table_build: builds a sprite group's s16 frame table in a fresh block.
 *
 * Game: the frame table of the sprite groups sprite_group_draw_through_ring draws through the sprite ring.
 * In: the group (retail layout: texture records and entries as guest addresses).
 * Out: a fresh arena_allocate_list2 block of 0x14-byte frame records (not checked for null, as
 *   retail), released by sprite_frame_table_free.
 * Side effects: writes each record's size, half size, UVs (256 * uv, saturated) and key.
 * Confirmed: written from the decomp's C reference.
 */
void *sprite_frame_table_build(SpriteGroup *source)
{
    SpriteFrame *table;
    SpriteFrame *out;
    u32 i;

    table = arena_allocate_list2(source->count_08 * 0x14);
    out = table;
    for (i = 0; i < source->count_08; i++, out++) {
        SpriteEntry *entry = (SpriteEntry *)HOST(source->entries_04) + i;
        SpriteTexture *texture = (SpriteTexture *)HOST(source->textures_00) + entry->texture_00;

        out->w_00 = to_s16(entry->x1_0C - entry->x0_04);
        out->h_02 = to_s16(entry->y1_10 - entry->y0_08);
        out->half_w_04 = out->w_00 / 2;
        out->half_h_06 = out->h_02 / 2;
        out->u0_08 = to_s16(256.0f * texture->u0_04);
        out->v0_0A = to_s16(256.0f * texture->v0_08);
        out->u1_0C = to_s16(256.0f * texture->u1_0C);
        out->v1_0E = to_s16(256.0f * texture->v1_10);
        out->key_10 = (s16)texture->key_00;
    }
    return table;
}

/* --- 0x801D6528: a packed colour as four scaled floats --- */

/*
 * Override for src/matching/fn_801D6528.c (packed colour to four scaled floats),
 * whole-function asm, written from its C reference and the
 * arithmetic of the asm.
 * porting rules: "Assembly-owned replacement boundaries" (packed_colour_to_scaled_floats) (see
 * the development notes).
 *
 * The float form of packed_colour_scale_bytes: splits `color` into its bytes, top byte first, and
 * writes out[0] = alpha * (b0 / 255) and out[1..3] = rgb * (b1..b3 / 255), each a
 * single-precision divide then multiply. Retail converts the bytes through the GQR2
 * u8 fast cast (psq_l), an exact conversion, and stores the unscaled values to `out`
 * before rescaling them in place, which has no other observable effect.
 */

void packed_colour_to_scaled_floats(u32 color, f32 *out, f32 rgb, f32 alpha)
{
    out[0] = (f32)(color >> 24);
    out[1] = (f32)((color >> 16) & 0xFF);
    out[2] = (f32)((color >> 8) & 0xFF);
    out[3] = (f32)(color & 0xFF);
    out[0] = alpha * (out[0] / 255.0f);
    out[1] = rgb * (out[1] / 255.0f);
    out[2] = rgb * (out[2] / 255.0f);
    out[3] = rgb * (out[3] / 255.0f);
}

/* --- 0x801D65B4: scale a packed colour's bytes --- */

/*
 * Override for src/matching/fn_801D65B4.c (scale a packed colour's bytes),
 * whole-function asm, written from its C reference.
 * porting rules: "Assembly-owned replacement boundaries" (packed_colour_scale_bytes) (see
 * the development notes).
 *
 * Splits `color` into its bytes, top byte first, and writes exactly four bytes:
 * out[0] = u8sat(b0 * alpha), out[1..3] = u8sat(b1..b3 * rgb). Retail converts
 * through the GQR2 u8 fast casts (psq_l/psq_st): the load is an exact u8 to float
 * conversion, the store truncates toward zero and saturates to 0..255, as below. The
 * scaled floats also pass through a stack array, which has no observable effect.
 */

static u8 to_u8(f32 value)
{
    if (!(value > 0.0f)) {
        return 0;
    }
    if (value >= 255.0f) {
        return 255;
    }
    return (u8)value;
}

/*
 * packed_colour_scale_bytes: scales a packed colour's bytes by an alpha and a brightness.
 *
 * Game: the colour of a party member's HP gauge in the status row (battle_status_draw_member_row) and of the
 *   sprite lists menu_sprites_draw_list_state draws.
 * In: the packed colour (top byte first); the four-byte output; rgb; alpha.
 * Out: nothing.
 * Side effects: out[0] = u8sat(top byte * alpha), out[1..3] = u8sat(byte * rgb), truncating
 *   toward zero.
 * Confirmed: written from the decomp's C reference; not traced on its
 *   own in a run.
 */
void packed_colour_scale_bytes(u32 color, u8 *out, f32 rgb, f32 alpha)
{
    out[0] = to_u8((f32)(color >> 24) * alpha);
    out[1] = to_u8((f32)((color >> 16) & 0xFF) * rgb);
    out[2] = to_u8((f32)((color >> 8) & 0xFF) * rgb);
    out[3] = to_u8((f32)(color & 0xFF) * rgb);
}
