#include "harness.h"
#include "task.h"
/* ---- a real stage, loaded and drawn by the battle's own code (court=200), with the owner at the world's (0, 0, 30) */
#include <dolphin/dvd.h>
#include "battle_setup.h"
extern BattleSetup battle_setup;
extern char battle_stage_buffer0_format[], battle_stage_buffer1_format[], battle_stage_model_format[];
extern char battle_shared_model_directory[], battle_shared_model_name[], battle_character_loader_format[5];
extern void *battle_stage_kind_callbacks[], *stage_light_task_callbacks[];
extern u8 battle_stage_vertex_strides[];
extern void battle_stage_draw_fixed_mode(void *), battle_stage_draw_collision_faded(void *),
    battle_stage_draw_animated(void *), battle_stage_draw_faded(void *);
extern void battle_light_task_type2(void *), battle_descriptor_task_type3_empty(void),
    battle_descriptor_task_type1_empty(void), battle_descriptor_task_type0_empty(void);
extern void battle_stage_heading_task(void *), battle_effect_quad_step_atlas(void *),
    battle_stage_sine_bob_task(void *), battle_stage_step_task(void *), battle_stage_rotation_task(void *),
    battle_stage_delayed_motion_task(void *), battle_object_glide_task(void *);
extern void battle_stage_load_models_and_buffers(void), battle_board_build_collision_grid(void);

void harness_stage_names(void) {
    static const u8 strides[0x14] = {4, 8, 3, 4, 4, 4, 4, 4, 4, 6, 7, 7, 7, 7, 7, 7};
    strcpy(battle_stage_buffer0_format, "s%03d.sml");
    strcpy(battle_stage_buffer1_format, "s%03d.sst");
    strcpy(battle_stage_model_format, "s%02d%02d.mld");
    strcpy(battle_shared_model_directory, "/harness/");
    strcpy(battle_shared_model_name, "stsicon.mld");
    strcpy(battle_character_loader_format, "%s%s");
    memcpy(battle_stage_vertex_strides, strides, sizeof strides);
    battle_stage_kind_callbacks[0] = battle_stage_draw_fixed_mode;
    battle_stage_kind_callbacks[1] = battle_stage_draw_collision_faded;
    battle_stage_kind_callbacks[2] = battle_stage_draw_animated;
    battle_stage_kind_callbacks[3] = battle_stage_draw_faded;
    battle_stage_kind_callbacks[5] = battle_stage_delayed_motion_task;
    battle_stage_kind_callbacks[6] = battle_stage_rotation_task;
    battle_stage_kind_callbacks[7] = battle_stage_step_task;
    battle_stage_kind_callbacks[8] = battle_stage_sine_bob_task;
    battle_stage_kind_callbacks[9] = battle_effect_quad_step_atlas;
    battle_stage_kind_callbacks[10] = battle_stage_heading_task;
    battle_stage_kind_callbacks[11] = battle_object_glide_task;
    stage_light_task_callbacks[0] = battle_descriptor_task_type0_empty;
    stage_light_task_callbacks[1] = battle_descriptor_task_type1_empty;
    stage_light_task_callbacks[2] = battle_light_task_type2;
    stage_light_task_callbacks[3] = battle_descriptor_task_type3_empty;
}
