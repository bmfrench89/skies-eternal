/*
 * Colours a host feature can set for what retail draws in a fixed colour. Each holds
 * retail's value (white) unless a feature sets it, so with no feature on every frame is
 * the retail one. Set by --day-night on the world map (src/features/worldmap/day_night.c,
 * the development notes, "Step 2 results"; Endymion, 2026-11-15). RGB, 0xRRGGBB.
 */
#ifndef SKIES_LOOK_HOOKS_H
#define SKIES_LOOK_HOOKS_H

/* chunk_draw_send_strips (engine/graphics/chunk_draw.c): multiplies the vertex colour of the
 * translucent lit models drawn through chunk_draw_model_two_sided, the world map's storm walls among
 * them. Retail: white, no change. */
extern unsigned int skies_lit_model_tint;

/* fld_sfilter_task (game/field/sound_emitters.c): the colour of the kind 101 mist strip, the
 * lower one on the world map. Retail: white, 0xFFFFFF. */
extern unsigned int skies_lower_mist_colour;

/* The same task: how bright it draws its strips' colours, every kind, in 256ths; and footprint_quad_task
 * (game/field/path_followers.c) its quads, the puffs of a cloud bank. Retail: 256, no change. Set by
 * --weather (src/features/worldmap/weather.cpp), whose storm they would else stay white in. */
extern unsigned int skies_mist_shade;

/* fld_aster_wall_task (game/field/storm.c, fldAsterWall: the rock fields' pebbles): a multiplier
 * on the ambient light it draws them with, which retail fixes at 1.0 a channel instead
 * of the scene's tint. Retail: white, 1.0. */
extern unsigned int skies_aster_wall_ambient;

/* fld_storm1_wall_task (game/field/storm.c, fldStorm1: the world map's cloud walls): not 0 while the real
 * clouds may draw a wall in place of its sheets (src/features/graphics/cloud_walls.cpp). It then hands
 * over the root of its model, its place and the middle of the ship's map cell, and draws the sheets only
 * when that answers 0. fld_sfilter_task (game/field/sound_emitters.c) then leaves out the painted cloud it
 * lays over the picture while the ship is in a wall. 2: the clouds paint over the walls' sheets wherever sky is behind
 * and grow no bank (a handheld), so the sheets are left out everywhere, and the painted cloud is drawn as strongly as
 * skies_wall_mist says, in 256ths. Retail: 0. */
extern int skies_cloud_walls_on;
extern unsigned int skies_wall_mist;
extern int skies_cloud_wall(const void *tree, const float *position, const float *cell);

/* The chunk model drawers (engine/render/chunk_cpu.c), in the passes of see-through strips: not 0 while the real
 * clouds draw lamps' beams (src/features/graphics/light_beams.cpp). A model about to be drawn is then shown to it,
 * and left out when it answers 1. Retail: 0. */
extern int skies_light_beams_on;
extern int skies_light_beam(const void *model);

/* The sorted lists (engine/graphics/deferred.c): skies_strips_wait is not 0 while the real clouds are painted over the
 * sky and have yet to be this tick: 1 over the world map, 2 on the Little Jack's map in the fields. A list filed with
 * skies_list_after_clouds set then waits, and skies_late_lists_draw plays it after the clouds (skies_clouds_now,
 * src/features/graphics/cel_shade.cpp). Retail: 0. */
extern int skies_strips_wait;
extern int skies_list_after_clouds;
extern void skies_late_lists_draw(void);
extern void skies_clouds_now(void);
extern void skies_real_clouds_before_sorted(void); /* src/features/graphics/real_clouds.cpp */
/* Not 0 while a flat piece of painted sky is drawn that the real clouds go over: its see-through pass writes no depth
 * (scene_render_layered_pass, engine/graphics/draw_command.c). Retail: 0. */
extern int skies_sky_sheet;
#define SKIES_STRIP_OF_RIBBON 0x10000000 /* the port's own bit in such a strip's flags (effect_quad_draw_world); retail's 0 */

/* Not 0 once the player is in a house of a town this tick: its front has gone, or its doorway says so (gate_threshold_task and
 * route_gate_task, game/field/route_loader.c). The real clouds' weather then keeps out of the room, and takes it back to 0
 * (src/features/graphics/real_clouds.cpp). Retail: 0. */
extern int skies_player_indoors;

/* Not a colour: nonzero while fld_sfilter_task (game/field/sound_emitters.c, the mist strips
 * at the world map's cloud layers) draws its screen-space strip, which is 2D but part of
 * the scene, under the HUD. The --valkyria sketch pass waits until it is drawn
 * (fn_80251F8C, src/features/graphics/cel_shade.cpp). Retail has no such flag; it changes
 * nothing the game draws. */
extern unsigned int skies_scene_overlay;

#endif
