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
 * sky and have yet to be this tick: 1 over the world map, 2 on the Little Jack's map and 3 on the fleet's after the Draco, in the fields. A list filed with
 * skies_list_after_clouds set then waits, and skies_late_lists_draw plays it after the clouds (skies_clouds_now,
 * src/features/graphics/cel_shade.cpp). Retail: 0. */
extern int skies_strips_wait;
extern int skies_list_after_clouds;
extern void skies_late_lists_draw(void);
extern void skies_clouds_now(void);
extern void skies_real_clouds_before_sorted(void); /* src/features/graphics/real_clouds.cpp */
/* A battle under an open sky, whose glows and trails write no depth, or a burning fleet's (the same file): whether they are to wait for the
 * clouds this tick; whether the next one is drawn in its turn all the same, the game's sky being still to come, or a room's windows; and
 * whether the list just recorded writes no depth and is no sky's. */
extern int skies_effects_wait(void);
extern int skies_effects_in_turn(void);
extern int skies_list_over_clouds(void);
/* In a field under the open sky: whether this tick's clouds are still to come when its sorted lists are played, and whether the list just
 * recorded has no draw that writes depth and no sky. Such a list is then played after the clouds (the same file). */
extern int skies_lists_wait_for_clouds(void);
extern int skies_list_writes_no_depth(void);
/* Whether map 247's mist round the camera is left out where it would be drawn after the clouds: with weather, which it would lie pale over. */
extern int skies_mist_left_out(void);
extern int skies_scene_added_light(void);     /* scene.c */
extern int skies_list_texture_grey(unsigned int index); /* material.c */
extern int skies_clouds_laid(void); /* the tick has had its clouds (cel_shade.cpp) */
/* Whether a strip, by four of its corners in the view, is one of the sheets of mist right round the camera of map 247: 630 to 2,180 across at 290
 * to 730. Drawn after the clouds they lay pale over a storm and its rain (tick 6180). Its smoke and fire are less wide than they are far off, or
 * 1,560 and more away, as Bluheim's glow is (2,280 and more). */
static inline int skies_mist_round_camera(const float at[4][3]) {
    const float most = 1.6f; /* across, against how far off it is */
    const float near_by = 1000.0f;
    float away = 0.0f, across = 0.0f;
    for (int i = 0; i < 3; i++) {
        const float middle = (at[0][i] + at[1][i] + at[2][i] + at[3][i]) * 0.25f;
        away += middle * middle;
    }
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < i; j++) {
            const float x = at[i][0] - at[j][0], y = at[i][1] - at[j][1], z = at[i][2] - at[j][2];
            const float d = x * x + y * y + z * z;
            across = d > across ? d : across;
        }
    }
    return away < near_by * near_by && across > most * most * away;
}
/* Not 0 while a flat piece of painted sky is drawn that the real clouds go over: its see-through pass writes no depth
 * (scene_render_layered_pass, engine/graphics/draw_command.c). Retail: 0. */
extern int skies_sky_sheet;
#define SKIES_STRIP_OF_RIBBON 0x10000000 /* the port's own bit in such a strip's flags (effect_quad_draw_world); retail's 0 */

/* Not 0 once the player is in a house of a town this tick: its front has gone, or its doorway says so (gate_threshold_task and
 * route_gate_task, game/field/route_loader.c). The real clouds' weather then keeps out of the room, and takes it back to 0
 * (src/features/graphics/real_clouds.cpp). Retail: 0. */
extern int skies_player_indoors;

/* What a battle's stage did since the last tick's clouds: SKIES_STAGE_RAN once one of its models had its turn, SKIES_STAGE_SHOWS once one
 * was not wholly faded out (battle_model_fade_channel_step, game/battle/stage_effects.c; battle_stage_backdrop_motion and
 * battle_stage_foreground_motion, game/battle/pieces.c). A stage that ran and doesn't show has made way for a spell's own surroundings,
 * and the real clouds' weather keeps out of those; they take it back to 0 (src/features/graphics/real_clouds.cpp). Retail: 0. */
#define SKIES_STAGE_RAN 1u
#define SKIES_STAGE_SHOWS 2u
extern unsigned int skies_battle_stage;

/* Not a colour: nonzero while fld_sfilter_task (game/field/sound_emitters.c, the mist strips
 * at the world map's cloud layers) draws its screen-space strip, which is 2D but part of
 * the scene, under the HUD. The --valkyria sketch pass waits until it is drawn
 * (fn_80251F8C, src/features/graphics/cel_shade.cpp). Retail has no such flag; it changes
 * nothing the game draws. */
extern unsigned int skies_scene_overlay;

#endif
