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

/* fld_aster_wall_task (game/field/storm.c, fldAsterWall: the rock fields' pebbles): a multiplier
 * on the ambient light it draws them with, which retail fixes at 1.0 a channel instead
 * of the scene's tint. Retail: white, 1.0. */
extern unsigned int skies_aster_wall_ambient;

/* Not a colour: nonzero while fld_sfilter_task (game/field/sound_emitters.c, the mist strips
 * at the world map's cloud layers) draws its screen-space strip, which is 2D but part of
 * the scene, under the HUD. The --valkyria sketch pass waits until it is drawn
 * (fn_80251F8C, src/features/graphics/cel_shade.cpp). Retail has no such flag; it changes
 * nothing the game draws. */
extern unsigned int skies_scene_overlay;

/* Not 0 while a flat piece of painted sky is drawn that the real clouds go over: its see-through pass writes no depth
 * (scene_render_layered_pass, engine/graphics/draw_command.c). Retail: 0. */
extern int skies_sky_sheet;

/* The sorted lists (engine/graphics/deferred.c): skies_strips_wait is not 0 while the real clouds are painted over the
 * world map's sky and have yet to be this tick. A list filed with skies_list_after_clouds set then waits, and
 * skies_late_lists_draw plays it after the clouds (skies_clouds_now, src/features/graphics/cel_shade.cpp). Retail: 0. */
extern int skies_strips_wait;
extern int skies_list_after_clouds;
extern void skies_late_lists_draw(void);
extern void skies_clouds_now(void);

#endif
