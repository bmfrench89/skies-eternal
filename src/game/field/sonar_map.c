/*
 * sonar_map: the selection screen dispatch and the sonar map screen.
 */

#include "guest.h"
#include "pad_record.h"
#include "game_progress.h"
#include "vec3f.h"
#include "field_actor.h"
#include "field_script_state.h"
#include "sonar_map_data.h"
#include "sonar_map_markers.h"

typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;
typedef unsigned short u16;

typedef struct EsahaitiTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    FieldActor *owner_24;
} EsahaitiTaskTask;

typedef struct EsahaitiTaskStream {
    u8 pad_00[0x24];
    u32 flag;
} EsahaitiTaskStream;

typedef struct EsahaitiTaskOwnerData {
    u8 pad_00[0x10];
    unsigned int stream /* guest address: EsahaitiTaskStream * */;
    u8 pad_14[0x0c];
    unsigned int resource_20 /* guest address: void * */;
} EsahaitiTaskOwnerData;

typedef struct EsahaitiTaskControl {
    u8 field_00;
    u8 flags_01;
    s8 level_02;
    u8 field_03;
    u8 field_04;
} EsahaitiTaskControl;

typedef struct EsahaitiTaskTable {
    s16 values[5];
} EsahaitiTaskTable;

typedef struct EsahaitiTaskConfig {
    u8 pad_000[0x14c];
    EsahaitiTaskTable table0;
    u8 pad_156[2];
    EsahaitiTaskTable table1;
    u8 pad_162[2];
    EsahaitiTaskTable table2;
} EsahaitiTaskConfig;

typedef struct EsahaitiProximityStepNode {
    u8 pad_00[0x24];
    s32 id_24;
    u32 rate_28;
} EsahaitiProximityStepNode;

typedef struct EsahaitiProximityStepInner {
    u8 pad_00[0x10];
    unsigned int node_10 /* guest address: EsahaitiProximityStepNode * */;
    u8 pad_14[0xC];
    unsigned int model_20 /* guest address: void * */;
} EsahaitiProximityStepInner;

typedef struct EsahaitiProximityStepRoute {
    u8 pad_000[0x38];
    Vec3f position_38;
    u8 pad_044[0x184];
    unsigned int inner_1C8 /* guest address: EsahaitiProximityStepInner * */;
    u8 pad_1CC[0x30];
    s16 level_1FC;
    u8 pad_1FE[2];
    s16 frame_200;
    s16 timer_202;
    u8 pad_204[2];
    s16 delay_206;
    u8 pad_208[0x34];
    u32 handle_23C;
    u8 pad_240[0xC];
    f32 distance_24C;
    f32 scale_250;
} EsahaitiProximityStepRoute;

typedef struct EsahaitiProximityStepObject {
    u8 pad_00[0x38];
    Vec3f position_38;
} EsahaitiProximityStepObject;

typedef struct EsahaitiProximityStepEffect {
    f32 scale_00;
    f32 scale_04;
    u8 pad_08[4];
    f32 speed_0C;
    f32 speed_10;
    u32 zero_14;
    void *model_18;
    s16 *frames_1C;
} EsahaitiProximityStepEffect;

typedef struct ScriptedSceneExitTaskTask {
    char pad_00[0x19];
    u8 state_19;
    char pad_1A[0x0A];
    void *object_24;
} ScriptedSceneExitTaskTask;

typedef struct RuntimeObject {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    void *data_24;
} RuntimeObject;

typedef struct Interpolation4Record {
    u32 active;
    f32 start_x;
    f32 start_y;
    f32 start_z;
    f32 start_w;
    f32 end_x;
    f32 end_y;
    f32 end_z;
    f32 end_w;
    f32 step_x;
    f32 step_y;
    f32 step_z;
    f32 step_w;
    f32 current_x;
    f32 current_y;
    f32 current_z;
    f32 current_w;
    u32 duration;
    u32 elapsed;
    s32 delay;
} Interpolation4Record;

typedef struct RuntimeData {
    u32 value_00;
    u8 pad_04[0x06];
    s16 value_0A;
    u8 pad_0C[0x1C98 - 0x0C];
    Interpolation4Record interpolation_1C98;
} RuntimeData;

typedef struct SelectionState {
    s16 selected_00;
    u8 pad_02[0x72];
    s16 selected_74;
} SelectionState;

typedef struct SonarMapTaskStepOwner {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
} SonarMapTaskStepOwner;

typedef struct SonarMapTaskStepTween {
    u8 pad_00[0x50];
} SonarMapTaskStepTween;

typedef struct SonarMapTaskStepSlot {
    u8 active_00;
    u8 pad_01;
    u16 value_02;
} SonarMapTaskStepSlot;

typedef struct SonarMapTaskStepState {
    u8 pad_00[0x0A];
    s16 active_0A;
    u8 pad_0C[0x2058 - 0x0C];
    SonarMapTaskStepTween tweens_2058[8][9];
    u8 pad_36D8[0x4C38 - 0x36D8];
    SonarMapTaskStepSlot slots_4C38[8][9];
} SonarMapTaskStepState;

typedef struct SonarMapTaskStepResource {
    u8 pad_00[0x20];
    GuestPtr table_20;
} SonarMapTaskStepResource;

typedef struct SonarMapTaskStepHandle {
    u8 pad_00[4];
    GuestPtr resource_04; /* SonarMapTaskStepResource[] */
} SonarMapTaskStepHandle;

typedef struct SonarMapLockModeObject {
    u32 flags_00;
    u8 pad_04[0x4C];
} SonarMapLockModeObject;

typedef struct SonarMapLockModeCell {
    u8 flag_00;
    u8 pad_01;
    u16 timer_02;
} SonarMapLockModeCell;

typedef struct SonarMapLockModeState {
    u8 pad_0000[0x0A];
    s16 active_0A;
    s16 mode_0C;
    u8 pad_000E[0x1C86];
    s16 counter_1C94;
    s16 timer_1C96;
    SonarMapLockModeObject cursor_1C98;
    SonarMapLockModeObject frame_1CE8;
    SonarMapLockModeObject items_1D38[10];
    SonarMapLockModeObject grid_2058[8][9];
    u8 pad_36D8[0x1560];
    SonarMapLockModeCell cells_4C38[8][9];
} SonarMapLockModeState;

typedef struct SonarMapLockModeOwner {
    u8 pad_00[0x19];
    u8 state_19;
} SonarMapLockModeOwner;

typedef struct SonarMapLockModeSelection {
    u8 pad_00[2];
    s16 result_02;
    u8 pad_04[4];
    f32 depth_08;
    u8 pad_0C[8];
    u16 count_14;
    u16 index_16;
    u16 slots_18[1];
} SonarMapLockModeSelection;

typedef struct SonarMapLockModeHud {
    u8 pad_00[0x2A];
    u8 count_2A;
} SonarMapLockModeHud;

typedef struct SonarMapSetupState {
    u32 mode_00;
    u8 pad_04[0x4];
    s16 value_08;
    s16 active_0A;
    s16 cursor_0C;
    u8 pad_0E[0x1C96 - 0x0E];
    s16 selection_1C96;
    u8 vector_1C98[0x50];
    SonarMapLockModeObject scalar_1CE8;
    u8 pad_1D38[0x4C38 - 0x1D38];
    u8 slots_4C38[0x120];
} SonarMapSetupState;

typedef struct SonarMapSetupGrid {
    s16 ready_00;
    u8 pad_02[0x12];
    s16 value_14;
    u8 pad_16[0x16];
    u8 cells_2C[8][9];
    s16 value_74;
    u8 pad_76[2];
} SonarMapSetupGrid;

typedef struct SonarMapSetupMarker {
    s16 shown_00;
    u8 pad_02[2];
    s32 row_04;
    s32 column_08;
} SonarMapSetupMarker;

typedef struct SonarMapCursorExploreGrid {
    s16 ready_00;
    u8 pad_02[2];
    s16 row_04;
    s16 column_06;
    u8 pad_08[0x24];
    u8 cells_2C[8][9];
    s16 value_74;
    u8 pad_76[2];
} SonarMapCursorExploreGrid;

typedef struct SonarMapCursorExploreMarker {
    u16 shown_00;
    s32 row_04;
    s32 column_08;
} SonarMapCursorExploreMarker;

typedef struct SonarMapCursorFromPositionInput {
    char pad_00[0x38];
    f32 horizontal_38;
    char pad_3C[0x4];
    f32 vertical_40;
} SonarMapCursorFromPositionInput;

typedef struct SonarMapCursorFromPositionSelection {
    char pad_00[0x4];
    s16 horizontal_04;
    s16 vertical_06;
    char pad_08[0x70];
} SonarMapCursorFromPositionSelection;

typedef struct SonarMapLayoutSpritesSprite {
    s16 shown_00;
    u8 pad_02[0xA];
    f32 value_0C;
    u8 pad_10[0xC];
    f32 value_1C;
    u8 pad_20[4];
    u32 color_24;
    u8 pad_28[0xC];
    f32 u0_34;
    f32 v0_38;
    f32 u1_3C;
    f32 v1_40;
    f32 x_44;
    f32 y_48;
} SonarMapLayoutSpritesSprite;

typedef struct SonarMapLayoutSpritesSprites {
    SonarMapLayoutSpritesSprite frame_000;
    SonarMapLayoutSpritesSprite cursor_04C;
    SonarMapLayoutSpritesSprite marker_098;
    SonarMapLayoutSpritesSprite items_0E4[10];
    SonarMapLayoutSpritesSprite panel_3DC;
    SonarMapLayoutSpritesSprite labels_428[10];
    SonarMapLayoutSpritesSprite cells_720[8][9];
} SonarMapLayoutSpritesSprites;

typedef struct SonarMapLayoutSpritesTween {
    u32 flags_00;
    u8 pad_04[0x30];
    f32 x_34;
    f32 y_38;
    u8 pad_3C[0x14];
} SonarMapLayoutSpritesTween;

typedef struct SonarMapLayoutSpritesSlot {
    u8 active_00;
    u8 pad_01[3];
} SonarMapLayoutSpritesSlot;

typedef struct SonarMapLayoutSpritesState {
    u8 pad_0000[0x1C98];
    SonarMapLayoutSpritesTween vector_1C98;
    SonarMapLayoutSpritesTween scalar_1CE8;
    SonarMapLayoutSpritesTween items_1D38[10];
    SonarMapLayoutSpritesTween cells_2058[8][9];
    SonarMapLayoutSpritesSprite overlays_36D8[8][9];
    SonarMapLayoutSpritesSlot slots_4C38[8][9];
} SonarMapLayoutSpritesState;

typedef struct SonarMapLayoutSpritesGrid {
    s16 ready_00;
    u8 pad_02[2];
    s16 horizontal_04;
    s16 vertical_06;
    u8 pad_08[0xC];
    u16 value_14;
    u16 count_16;
    u16 entries_18[10];
    u8 cells_2C[8][9];
    s16 value_74;
    u8 pad_76[2];
} SonarMapLayoutSpritesGrid;

typedef struct SonarMapSpritesSetupRecord {
    s16 kind_00;
    u8 pad_02[0x0A];
    f32 value_0C;
    u8 pad_10[0x0C];
    f32 alpha_1C;
    u8 pad_20[4];
    u32 color_24;
    u8 pad_28[0x24];
} SonarMapSpritesSetupRecord;

typedef struct SonarMapSpritesSetupPanel {
    SonarMapSpritesSetupRecord frame_000;
    SonarMapSpritesSetupRecord footer_04C;
    SonarMapSpritesSetupRecord header_098;
    SonarMapSpritesSetupRecord tabs_0E4[10];
    SonarMapSpritesSetupRecord cursor_3DC;
    SonarMapSpritesSetupRecord rows_428[9];
    u8 pad_6D4[0x4C];
    SonarMapSpritesSetupRecord cells_720[8][9];
} SonarMapSpritesSetupPanel;

typedef struct SonarMapSpritesSetupState {
    u8 pad_0000[0x1D38];
    SonarMapTaskStepTween row_tweens_1D38[9];
    u8 pad_2008[0x50];
    SonarMapTaskStepTween cell_tweens_2058[8][9];
    SonarMapSpritesSetupRecord icons_36D8[8][9];
} SonarMapSpritesSetupState;

typedef struct SonarMapSpritesSetupRect {
    s16 x;
    s16 y;
    s16 width;
    s16 height;
} SonarMapSpritesSetupRect;

typedef struct SonarMapSpritesSetupSelection {
    u8 pad_00[0x14];
    u16 count_14;
} SonarMapSpritesSetupSelection;

typedef struct SonarMapModeDispatchSelection {
    s16 active_00;
    u8 pad_02[0x02];
    s16 horizontal_04;
    s16 vertical_06;
    u8 pad_08[0x24];
    u8 table_2C[8][9];
    s16 saved_74;
} SonarMapModeDispatchSelection;

typedef struct CellState {
    s8 flags_00;
    u8 pad_01[0x1B];
    f32 field_1C;
    u8 pad_20[0x04];
    s32 status_24;
    u8 pad_28[0x0C];
    f32 field_34;
    f32 field_38;
    f32 field_3C;
    f32 field_40;
    u8 pad_44[0x08];
} CellState;

typedef struct TransitionState {
    u8 bytes[0x50];
} TransitionState;

typedef struct SceneState {
    u8 pad_0000[0x2058];
    TransitionState transitions[8][9];
    CellState cells[8][9];
    struct { u8 flags; u8 pad; u16 delay; } pending[8][9];
} SceneState;

_Static_assert(__builtin_offsetof(SonarMapTaskStepHandle, resource_04) == 0x04, "the model file's records word is +0x04 (model_data.h)");
_Static_assert(__builtin_offsetof(SonarMapTaskStepResource, table_20) == 0x20, "a record's texture list is +0x20 (model_data.h)");

extern EsahaitiTaskConfig esahaiti_tables;
extern char sonar_map_setup_path[];
extern f32 sonar_map_column_edges[8];
extern f32 sonar_map_row_bounds[9];
extern s16 sonar_map_sprite_rects[][4];
extern SonarMapCursorExploreMarker sonar_map_markers[];
extern u8 sonar_map_blocked_cells[][9];
extern s16 sonar_map_cell_event_flags[8][9];
extern u32 sonar_map_bar_colours[10];
extern SonarMapCursorExploreGrid sonar_map_grid;
extern FieldScriptState field_script_state;
extern SonarMapLockModeHud script_byte_variables;
extern u32 event_flag_bits[];
extern s32 scene_exit_fade_frames;
extern void *sonar_pulse_sound;
extern void *sonar_lock_sound_handle;
extern u16 sonar_map_open;
extern SonarMapTaskStepHandle *sonar_map_model;
extern void *sonar_map_sprite_data;
extern RuntimeData *sonar_map_data;
extern SonarMapLockModeOwner *sonar_map_task;
extern s32 fade_wipe_drawing;
extern s32 player_script_held;
extern FieldActor *player_actor;
extern void *task_layer4;
extern s32 reset_in_progress;
extern u32 esahaiti_proximity_initialized;
extern const char sonar_map_lock_entry_name[];
extern const char sonar_map_commit_entry_name[];
extern const char sonar_map_entry_name1[6];
extern const char sonar_map_entry_name2[6];
extern const char sonar_map_entry_name3[6];
extern const char sonar_map_entry_name4[7];

extern void sprite_draw_record(void *sprite, s32 frame, s32 mode, f32 depth);
extern void field_mode_request_leave_flagged(void);
extern void route_task_release(EsahaitiTaskTask *task);
extern s32 script_actor_step(FieldActor *owner);
extern void actor_script_state_free(FieldActor *owner);
extern void actor_script_state_create(EsahaitiTaskTask *task);
extern void fade_start_to_black(f32 value);
extern s32 disc_error_read_latch(void);
extern void rumble_apply_packet(s32 channel, void *packet);
extern s32 rumble_set_duration(s32 channel, s32 duration_steps);
extern void controller_choose_active_pad(void);
extern void plain_sprite_set_offset(SonarMapLayoutSpritesSprite *sprite, f32 x, f32 y);
extern void plain_sprite_set_rectangle(SonarMapLayoutSpritesSprite *sprite, f32 u0, f32 v0, f32 u1, f32 v1);
extern void plain_sprite_set_placement(SonarMapSpritesSetupRecord *record, f32 depth, f32 x, f32 y, f32 width, f32 height, f32 left, f32 top);
extern void plain_sprite_draw(void *table, SonarMapLayoutSpritesSprite *sprite);
extern void stepped_values_advance_four(SonarMapLockModeObject *object);
extern void stepped_values_start_four( Interpolation4Record *record, u32 duration, s32 delay, f32 start_x, f32 start_y, f32 start_z, f32 start_w, f32 end_x, f32 end_y, f32 end_z, f32 end_w );
extern void stepped_values_start_one(SonarMapTaskStepTween *, u32, s32, f32, f32);
extern SonarMapTaskStepHandle *model_load_with_textures(char *name);
extern f32 screen_depth_map_range(f32 value);
extern void arena_free_list0_clone(void *);
extern void *arena_allocate_tracked(s32 size);
extern void *script_entry_select_name(const char *name);
extern void audio_stream_stop_request(s32 value);
extern void audio_manager_stream_shutdown(void);
extern s32 sound_effect_play(s32 first, s32 second, s32 third);
extern RuntimeObject *task_set_task(void *list, void (*callback)(void));
extern s32 texture_cache_release_list(void *, s32);
extern void texture_cache_register_list(void *resource);
extern s32 game_rand(void);
extern f32 geometry_points_distance(Vec3f *from, Vec3f *to);
extern void *memset(void *dst, s32 value, u32 size);

void esahaiti_task(EsahaitiTaskTask *task);
s32 esahaiti_proximity_step(EsahaitiProximityStepObject *object, EsahaitiProximityStepRoute *route);
void scripted_scene_exit_task(ScriptedSceneExitTaskTask *task);
s32 selection_screen_dispatch(s32 value);
void sonar_map_task_step(void);
s32 sonar_map_lock_mode(void);
void sonar_map_setup(void);
s16 sonar_map_cursor_explore(void);
void sonar_map_mark_around_cursor(void);
s16 sonar_map_cursor_from_position(SonarMapCursorFromPositionInput *input);
void sonar_map_layout_sprites(void);
void sonar_map_sprites_setup(void);
void sonar_map_mode_dispatch(void);
void sonar_map_cell_start_transition(int horizontal_wide, int vertical_wide, u32 flags, s32 delay);

/* --- 0x800EAAAC: task of an "esahaiti" spot that signals when the player is near --- */

/* Index 0..4: +0x24C below 2, 4, 7 or 10 times +0x250. */
static inline s16 threshold_index(FieldActor *owner) {
    if (owner->speed_24C < 2.0f * owner->fade_in_rate_250)
        return 0;
    if (owner->speed_24C < 4.0f * owner->fade_in_rate_250)
        return 1;
    if (owner->speed_24C < 7.0f * owner->fade_in_rate_250)
        return 2;
    if (owner->speed_24C < 10.0f * owner->fade_in_rate_250)
        return 3;
    return 4;
}

/* "esahaiti" handler (lbl_802E2888): after a 45-frame wait, emits
   pad rumble pulses (rumble_set_duration/rumble_apply_packet) whose level, duration and period
   depend on the ratio of +0x24C to +0x250, while the route's event flag is clear. */
/*
 * esahaiti_task: task of an "esahaiti" spot that signals when the player is near.
 *
 * Game: waits, then each frame runs esahaiti_proximity_step and submits a five-byte control record for its
 *   level from three tables of five (likely the controller rumble; not confirmed). The name is
 *   the retail string; "esa haichi" reads as "food placement", so this is probably a Cham,
 *   Cupil's food (not confirmed).
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void esahaiti_task(EsahaitiTaskTask *task) {
    FieldActor *owner;
    EsahaitiTaskTable table0;
    EsahaitiTaskTable table1;
    EsahaitiTaskTable table2;
    EsahaitiTaskControl control;
    s16 index0;
    s16 index1;
    s16 index2;
    u8 state;
    u32 flag;

    state = task->state_19;
    /* Tables at +0x14C/+0x158/+0x164 lie in lbl_802B1B70: rumble duration steps {1,2,3,3,0},
       period {10,30,40,40,0}, level {5,3,2,1,0}. */
    table0 = esahaiti_tables.table0;
    table1 = esahaiti_tables.table1;
    table2 = esahaiti_tables.table2;
    owner = task->owner_24;

    switch (state) {
    case 0:
    case 0xFE:
        actor_script_state_create(task);
        task->state_19 = 1;
        owner->delay = 0;
        owner->timer_1FE = 0;
        owner->delay_200 = 0;
        owner->blend_202 = 0;
        owner->threshold = 0;
        owner->sound_a = 0;
        owner->sound_b = 0;
        owner->scroll_u = 0;
        if (((EsahaitiTaskOwnerData *)skies_host_address(owner->input))->resource_20 != 0) {
            texture_cache_register_list(((void *)skies_host_address(((EsahaitiTaskOwnerData *)skies_host_address(owner->input))->resource_20)));
        }
        /* fall through */
    case 1:
        if (player_actor == 0) {
            break;
        }
        script_actor_step(owner);
        esahaiti_proximity_step(player_actor, owner);
        /* 45-frame start-up delay; pinned at 45 below. */
        if (owner->scroll_u++ < 45) {
            break;
        }
        if ((*(u32 *)(((u8 *)&event_flag_bits) + 0x88) & 0x10) != 0 && player_script_held == 0) {
            /* Event flag bit in the event_flag_bits bit array. */
            flag = ((EsahaitiTaskStream *)skies_host_address(((EsahaitiTaskOwnerData *)skies_host_address(owner->input))->stream))->flag + 0xA00;
            {
                u32 active = ((u32 *)((u8 *)&event_flag_bits))[flag >> 5] & (1U << (flag & 31));
                active = (u32)(-active | active) >> 31;
                if (active == 0) {
                    if (owner->sound_a == 0 &&
                        owner->speed_24C < 10.0f * owner->fade_in_rate_250) {
                        control.field_00 = 0;
                        control.flags_01 = 1;
                        index0 = threshold_index(owner);
                        control.level_02 = table2.values[index0];
                        index1 = threshold_index(owner);
                        rumble_set_duration(0, table0.values[index1]);
                        rumble_apply_packet(0, &control);
                    }

                    index2 = threshold_index(owner);
                    if (owner->sound_a++ >= table1.values[index2]) {
                        owner->sound_a = 0;
                    }
                }
            }
        }
        owner->scroll_u = 45;
        break;
    case 2:
    case 0xFF:
        /* Clear the alert byte that esahaiti_proximity_step maintains. */
        ((u8 *)&game_progress)[0xB4D] = 0;
        actor_script_state_free(owner);
        route_task_release(task);
        break;
    default:
        break;
    }
}

/* --- 0x800EAE2C: alert level of an "esahaiti" spot by distance --- */

static inline void esahaiti_proximity_step_alarm(EsahaitiProximityStepRoute *route, s32 limit, s32 modulo, s32 bonus) {
    if (route->timer_202 > limit - route->delay_206 && field_script_state.paused == 0 &&
        player_script_held == 0) {
        route->handle_23C = sound_effect_play(0, 1, 0x26);
        route->timer_202 = 0;
        route->delay_206 = (s16)game_rand() % modulo;
        if (game_rand() % 5 == 0) {
            route->delay_206 = (s16)game_rand() % 20 + bonus;
        }
    }
}

/*
 * esahaiti_proximity_step: alert level of an "esahaiti" spot by distance.
 *
 * Game: nothing once the spot's flag is set; otherwise picks level 1 to 4 by the distance to the
 *   player against 2, 4, 7 and 10 times the spot's scale, at level 1 shows the animated 48 by 48
 *   icon, and sounds its alarm at an interval that shortens with the level.
 * In: the task.
 * Out: the level, 0 when out of range or taken.
 * Side effects: draws; plays sounds; writes globals.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 esahaiti_proximity_step(EsahaitiProximityStepObject *object, EsahaitiProximityStepRoute *route) {
    EsahaitiProximityStepEffect effect;
    s16 limits[15] = {6, 6, 6, 6, 1, 1, 1, 1, 1, 3, 3, 3, 3, 3, 3};
    s16 frames[15][10] = {
        {0x54, 0x54, 0, 0, 0, 0, 0x53, 0x53, 0, 0},
        {0x54, 0x54, 0, 0, 0x54, 0, 0xA7, 0x53, 0, 0},
        {0x54, 0x54, 0, 0, 0, 0, 0x53, 0x53, 0, 0},
        {0x54, 0x54, 0, 0, 0x54, 0, 0xA7, 0x53, 0, 0},
        {0x54, 0x54, 0, 0, 0xA8, 0, 0xFB, 0x53, 0, 0},
        {0x54, 0x54, 0, 0, 0, 0x54, 0x53, 0xA7, 0, 0},
        {0x54, 0x54, 0, 0, 0x54, 0x54, 0xA7, 0xA7, 0, 0},
        {0x54, 0x54, 0, 0, 0xA8, 0x54, 0xFB, 0xA7, 0, 0},
        {0x54, 0x54, 0, 0, 0, 0xA8, 0x53, 0xFB, 0, 0},
        {0x54, 0x54, 0, 0, 0x54, 0xA8, 0xA7, 0xFB, 0, 0},
        {0x54, 0x54, 0, 0, 0xA8, 0xA8, 0xFB, 0xFB, 0, 0},
        {0x54, 0x54, 0, 0, 0x54, 0xA8, 0xA7, 0xFB, 0, 0},
        {0x54, 0x54, 0, 0, 0xA8, 0xA8, 0xFB, 0xFB, 0, 0},
        {0x54, 0x54, 0, 0, 0x54, 0xA8, 0xA7, 0xFB, 0, 0},
        {0x54, 0x54, 0, 0, 0xA8, 0xA8, 0xFB, 0xFB, 0, 0},
    };
    Vec3f from;
    Vec3f to;
    EsahaitiProximityStepNode *node;
    u32 bit;
    s32 flagged;
    f32 scale;
    f32 distance;
    s16 frame;
    s16 level;

    if (esahaiti_proximity_initialized == 0) {
        ((u8 *)&game_progress)[0xB4D] = 0;
        event_flag_bits[0x22] &= ~0x80;
        esahaiti_proximity_initialized = 1;
    }
    node = ((EsahaitiProximityStepNode *)skies_host_address(((EsahaitiProximityStepInner *)skies_host_address(route->inner_1C8))->node_10));
    bit = node->id_24 + 0xA00;
    flagged = event_flag_bits[bit >> 5] & (1 << (bit & 0x1F));
    flagged = flagged != 0;
    if (flagged) {
        return 0;
    }
    scale = (f32)(node->rate_28 / 10);
    from.x = object->position_38.x;
    from.y = object->position_38.y;
    from.z = object->position_38.z;
    to.x = route->position_38.x;
    to.y = route->position_38.y;
    to.z = route->position_38.z;
    distance = geometry_points_distance(&from, &to);
    route->distance_24C = distance;
    route->scale_250 = scale;
    if (distance < 2.0f * scale) {
        ((u8 *)&game_progress)[0xB4D] = 1;
        event_flag_bits[0x22] |= 0x80;
        effect.zero_14 = 0;
        effect.model_18 = ((void *)skies_host_address(((EsahaitiProximityStepInner *)skies_host_address(route->inner_1C8))->model_20));
        effect.speed_0C = 0.5f;
        effect.speed_10 = 0.5f;
        effect.scale_00 = 48.0f;
        effect.scale_04 = 48.0f;
        effect.frames_1C = frames[route->level_1FC];
        frame = route->frame_200++;
        if (frame >= limits[route->level_1FC]) {
            route->frame_200 = 0;
            level = route->level_1FC;
            route->level_1FC = level + 1;
            if (level >= 14) {
                route->level_1FC = 0;
            }
        }
        if (player_script_held == 0) {
            sprite_draw_record(&effect, 0, 0x21, screen_depth_map_range(-1.5f));
        }
        if (route->timer_202 > 30 - route->delay_206 && field_script_state.paused == 0 &&
            player_script_held == 0) {
            route->handle_23C = sound_effect_play(0, 1, 0x26);
            route->timer_202 = 0;
            route->delay_206 = (s16)game_rand() % 20;
        }
    } else if (distance < 4.0f * scale) {
        ((u8 *)&game_progress)[0xB4D] = 2;
        esahaiti_proximity_step_alarm(route, 0x32, 0x19, 0x14);
    } else if (distance < 7.0f * scale) {
        ((u8 *)&game_progress)[0xB4D] = 3;
        esahaiti_proximity_step_alarm(route, 0x46, 0x23, 0x28);
    } else if (distance < 10.0f * scale) {
        ((u8 *)&game_progress)[0xB4D] = 4;
        esahaiti_proximity_step_alarm(route, 0x5A, 0x2D, 0x3C);
    } else {
        return 0;
    }
    if (field_script_state.paused == 0) {
        route->timer_202++;
    } else {
        route->timer_202 = 0;
    }
    return 1;
}

/* --- 0x800EB460: task that plays a script and then leaves the field --- */

/*
 * scripted_scene_exit_task: task that plays a script and then leaves the field.
 *
 * Game: runs the object's script; when it ends, on A or START (or a message window closing) fades
 *   out, and 12 frames later drops the player object and leaves.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void scripted_scene_exit_task(ScriptedSceneExitTaskTask *task)
{
    void *object = task->object_24;

    switch (task->state_19) {
    case 0:
    case 0xFE:
        actor_script_state_create(task);
        scene_exit_fade_frames = 0;
        task->state_19 = 1;
    case 1:
        if (script_actor_step(object) == 0) {
            controller_choose_active_pad();
            if ((pad_record_table[0]->pressed & 0x100) || (pad_record_table[0]->pressed & 0x1000) || disc_error_read_latch() != 0) {
                fade_start_to_black(10.0f);
                audio_stream_stop_request(10);
                task->state_19 = 2;
                fade_wipe_drawing = 0;
            }
        }
        break;
    case 2:
        if (scene_exit_fade_frames > 12) {
            audio_manager_stream_shutdown();
            (*(void * *)&player_actor) = 0;
            field_mode_request_leave_flagged();
        } else {
            scene_exit_fade_frames++;
        }
        break;
    case 3:
    case 0xFF:
        actor_script_state_free(object);
        route_task_release(task);
        break;
    }
}

/* --- 0x800EB58C: dispatch selection-screen creation, close request, and ten-frame motion --- */

/* Dispatch selection-screen creation, close request, and ten-frame motion. */

s32 selection_screen_dispatch(s32 value) {
    RuntimeData *data;
    f32 zero;

    switch (value) {
    case 1:
        (*(RuntimeObject * *)&sonar_map_task) = task_set_task(task_layer4, sonar_map_task_step);
        (*(RuntimeObject * *)&sonar_map_task)->data_24 = arena_allocate_tracked(0x4D58);
        memset((*(RuntimeObject * *)&sonar_map_task)->data_24, 0, 0x4D58);
        (*(RuntimeObject * *)&sonar_map_task)->state_19 = 0;
        sonar_map_data = (*(RuntimeObject * *)&sonar_map_task)->data_24;
        sonar_map_sprite_data = (u8 *)sonar_map_data + 0x10;
        *(u32 *)sonar_map_data = 0;
        sonar_map_open = 1;
        break;
    case 2:
        (*(RuntimeObject * *)&sonar_map_task) = task_set_task(task_layer4, sonar_map_task_step);
        (*(RuntimeObject * *)&sonar_map_task)->data_24 = arena_allocate_tracked(0x4D58);
        memset((*(RuntimeObject * *)&sonar_map_task)->data_24, 0, 0x4D58);
        (*(RuntimeObject * *)&sonar_map_task)->state_19 = 0;
        sonar_map_data = (*(RuntimeObject * *)&sonar_map_task)->data_24;
        sonar_map_sprite_data = (u8 *)sonar_map_data + 0x10;
        *(u32 *)sonar_map_data = 1;
        sonar_map_open = 1;
        break;
    case 3:
        data = sonar_map_data;
        if (data != 0 && (*(SelectionState *)&sonar_map_grid).selected_00 != 0) {
            (*(SelectionState *)&sonar_map_grid).selected_74 = data->value_0A;
            (*(RuntimeObject * *)&sonar_map_task)->state_19 = 3;
            (*(SelectionState *)&sonar_map_grid).selected_00 = 0;
        }
        break;
    case 4:
        data = sonar_map_data;
        zero = 0.0f;
        {
        stepped_values_start_four(&data->interpolation_1C98, 10, 0,
                    data->interpolation_1C98.current_x,
                    data->interpolation_1C98.current_y,
                    zero, zero, zero, -224.0f, zero, zero);
        }
        break;
    case 5:
        data = sonar_map_data;
        zero = 0.0f;
        {
        stepped_values_start_four(&data->interpolation_1C98, 10, 0,
                    data->interpolation_1C98.current_x,
                    data->interpolation_1C98.current_y,
                    zero, zero, 200.0f, -224.0f, zero, zero);
        }
        break;
    }

    return 0;
}

/* --- 0x800EB754: step the sonar map screen's task --- */

#define SONAR_MAP_TASK_STEP_MODEL_TEXTURES(model) HOST(((SonarMapTaskStepResource *)HOST((model)->resource_04))->table_20)

/*
 * Departure from the decomp: the model
 * file sonar_map_model (model_load_with_textures, /field/sonar.mld) keeps its retail layout with guest
 * addresses (model_data.h), so its records word (+0x04) and the first record's texture
 * list (+0x20) are read through HOST(); the decomp's view read 8 bytes at host +0x08
 * and +0x20.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * State 0 sets the screen up (sonar_map_setup, sonar_map_sprites_setup); states 1 and 2 update it
 * (sonar_map_mode_dispatch, sonar_map_lock_mode; result 4 moves to state 3); state 3 resets the active
 * slots' tweens, releases the model file's first-record textures (texture_cache_release_list, mode 1)
 * and frees it; state 4 marks the task finished.
 */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/* A model file's header (model_data.h): the records at +0x04. */

/* The texture list of a model file's first record. */

static inline void sonar_map_task_step_reset(void)
{
    s16 i;
    s16 j;

    for (i = 0; i < 8; i++) {
        for (j = 0; j < 9; j++) {
            if ((*(SonarMapTaskStepState * *)&sonar_map_data)->slots_4C38[i][j].active_00 != 0) {
                (*(SonarMapTaskStepState * *)&sonar_map_data)->slots_4C38[i][j].active_00 = 0;
                (*(SonarMapTaskStepState * *)&sonar_map_data)->slots_4C38[i][j].value_02 = 0;
                stepped_values_start_one(&(*(SonarMapTaskStepState * *)&sonar_map_data)->tweens_2058[i][j], 1, 0, 0.8f, 0.8f);
            }
        }
    }
}

void sonar_map_task_step(void)
{
    s16 result;

    (*(s16 *)&sonar_map_open) = 0;
    switch ((*(SonarMapTaskStepOwner * *)&sonar_map_task)->state_19) {
    case 0:
    case 0xFE:
        sonar_map_setup();
        sonar_map_sprites_setup();
        (*(SonarMapTaskStepOwner * *)&sonar_map_task)->state_19 = 1;
        (*(s16 *)&sonar_map_open) = 1;
        break;
    case 1:
    case 2:
        sonar_map_mode_dispatch();
        result = ((s16 (*)(void))sonar_map_lock_mode)();
        if (result != 2) {
            if (result == 4) {
                (*(SonarMapTaskStepOwner * *)&sonar_map_task)->state_19 = 3;
            }
        }
        (*(s16 *)&sonar_map_open) = 1;
        break;
    case 3:
        (*(SonarMapTaskStepState * *)&sonar_map_data)->active_0A = 0;
        sonar_map_task_step_reset();
        if (sonar_map_model != 0) {
            texture_cache_release_list(SONAR_MAP_TASK_STEP_MODEL_TEXTURES(sonar_map_model), 1);
            arena_free_list0_clone(sonar_map_model);
            sonar_map_model = 0;
        }
        (*(s16 *)&sonar_map_open) = 1;
        (*(SonarMapTaskStepOwner * *)&sonar_map_task)->state_19 = 4;
        break;
    case 4:
    case 0xFF:
        (*(SonarMapTaskStepOwner * *)&sonar_map_task)->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x800EB90C: lock in the chosen mode --- */

static inline s16 any_selected(SonarMapLockModeState *state)
{
    s16 row;
    s16 column;

    for (row = 0; row < 8; row++) {
        for (column = 0; column < 9; column++) {
            if (state->grid_2058[row][column].flags_00 & 1) {
                return 1;
            }
        }
    }
    if (state->counter_1C94 > 0) {
        return 1;
    }
    return 0;
}

static inline void tick_cells(void)
{
    s16 i;
    s16 j;

    for (i = 0; i < 8; i++) {
        for (j = 0; j < 9; j++) {
            if ((*(SonarMapLockModeState * *)&sonar_map_data)->cells_4C38[i][j].timer_02 != 0) {
                (*(SonarMapLockModeState * *)&sonar_map_data)->cells_4C38[i][j].timer_02--;
            } else {
                (*(SonarMapLockModeState * *)&sonar_map_data)->cells_4C38[i][j].flag_00 = 0;
                (*(SonarMapLockModeState * *)&sonar_map_data)->cells_4C38[i][j].timer_02 = 0;
            }
        }
    }
}

/* Lock in the chosen mode; -1 (nothing chosen) falls back to mode 3. */
static inline void commit_mode(int selected_wide)
{ s16 selected = (s16)selected_wide; /* skies: narrowed on entry, as on PowerPC */
    (*(SonarMapLockModeState * *)&sonar_map_data)->active_0A = 1;
    sonar_map_task->state_19 = 2;
    script_entry_select_name(sonar_map_commit_entry_name);
    if (selected == -1) {
        (*(SonarMapLockModeState * *)&sonar_map_data)->mode_0C = 3;
    } else {
        (*(SonarMapLockModeState * *)&sonar_map_data)->mode_0C = selected;
    }
}

s32 sonar_map_lock_mode(void)
{
    s16 result;
    s16 found;
    s16 selected;
    s16 row;
    s16 column;

    if (reset_in_progress == 1) {
        return 4;
    }
    result = 2;
    (*(SonarMapLockModeSelection *)&sonar_map_grid).result_02 = sonar_map_cursor_from_position((*(FieldActor * *)&player_actor));
    if (sonar_map_task->state_19 != 2) {
        if (pad_record_table[0]->pressed & 0x200) {
            if ((*(SonarMapLockModeSelection *)&sonar_map_grid).count_14 != 0) {
                found = any_selected((*(SonarMapLockModeState * *)&sonar_map_data));
                if (found == 0) {
                    sonar_pulse_sound = ((void * (*)(s32, int, int))sound_effect_play)(0xE, 5, 2);
                    (*(SonarMapLockModeSelection *)&sonar_map_grid).slots_18[(*(SonarMapLockModeSelection *)&sonar_map_grid).index_16] = (*(SonarMapLockModeSelection *)&sonar_map_grid).result_02;
                    (*(SonarMapLockModeSelection *)&sonar_map_grid).index_16++;
                    (*(SonarMapLockModeSelection *)&sonar_map_grid).count_14--;
                    script_byte_variables.count_2A = (*(SonarMapLockModeSelection *)&sonar_map_grid).count_14;
                    ((void (*)(SonarMapLockModeObject *, s32, s32, f32, f32))stepped_values_start_one)(&(*(SonarMapLockModeState * *)&sonar_map_data)->items_1D38[(*(SonarMapLockModeSelection *)&sonar_map_grid).count_14], 0xF,
                                0, 1.0f, 0.0f);
                    sonar_map_mark_around_cursor();
                    script_entry_select_name(sonar_map_lock_entry_name);
                }
            }
        } else if (pad_record_table[0]->pressed & 0x100) {
            if ((*(SonarMapLockModeState * *)&sonar_map_data)->cursor_1C98.flags_00 & 1) {
                found = 1;
            } else if ((*(SonarMapLockModeState * *)&sonar_map_data)->active_0A == 1) {
                found = 1;
            } else {
                found = 0;
            }
            if (found == 0) {
                selected = sonar_map_cursor_explore();
                if (selected == -1) {
                    result = 3;
                    commit_mode(selected);
                } else if (selected != -2) {
                    commit_mode(selected);
                }
            }
        }
    }
    stepped_values_advance_four(&(*(SonarMapLockModeState * *)&sonar_map_data)->cursor_1C98);
    stepped_values_advance_four(&(*(SonarMapLockModeState * *)&sonar_map_data)->frame_1CE8);
    for (row = 0; row < 10; row++) {
        stepped_values_advance_four(&(*(SonarMapLockModeState * *)&sonar_map_data)->items_1D38[row]);
    }
    for (row = 0; row < 8; row++) {
        for (column = 0; column < 9; column++) {
            stepped_values_advance_four(&(*(SonarMapLockModeState * *)&sonar_map_data)->grid_2058[row][column]);
        }
    }
    tick_cells();
    (*(SonarMapLockModeSelection *)&sonar_map_grid).depth_08 = (*(FieldActor * *)&player_actor)->position.x;
    (*(SonarMapLockModeSelection *)&sonar_map_grid).depth_08 = (*(FieldActor * *)&player_actor)->position.y;
    (*(SonarMapLockModeSelection *)&sonar_map_grid).depth_08 = (*(FieldActor * *)&player_actor)->position.z;
    sonar_map_layout_sprites();
    if ((*(SonarMapLockModeState * *)&sonar_map_data)->counter_1C94 > 0) {
        (*(SonarMapLockModeState * *)&sonar_map_data)->counter_1C94--;
    }
    if ((*(SonarMapLockModeState * *)&sonar_map_data)->timer_1C96 >= 0) {
        if ((*(SonarMapLockModeState * *)&sonar_map_data)->timer_1C96 == 0) {
            (*(SonarMapLockModeState * *)&sonar_map_data)->timer_1C96 = -1;
            sonar_lock_sound_handle = ((void * (*)(s32, int, int))sound_effect_play)(0xE, 5, 3);
        } else {
            (*(SonarMapLockModeState * *)&sonar_map_data)->timer_1C96--;
        }
    }
    return result;
}

/* --- 0x800EBD20: set up the sonar map --- */

#define SONAR_MAP_SETUP_MODEL_TEXTURES(model) HOST(((SonarMapTaskStepResource *)HOST((model)->resource_04))->table_20)

/*
 * Departure from the decomp: the model file
 * sonar_map_model (model_load_with_textures, /field/sonar.mld) keeps its retail layout with guest
 * addresses (model_data.h), so its records word (+0x04) and the first record's texture
 * list (+0x20) are read through HOST(); the decomp's view read 8 bytes at host +0x08
 * and +0x20.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Loads /field/sonar.mld (sonar_map_setup_path) into sonar_map_model and registers its first
 * record's textures (texture_cache_register_list). In mode 0 it rebuilds the 8x9 grid from the event
 * flags and the three story markers and starts the vector tween; mode 1 only starts the
 * tween. Both then enter mode 2, reset the cursor fields, start the scalar tween and
 * clear the slot table.
 */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/* A model file's header (model_data.h): the records at +0x04. */

/* The texture list of a model file's first record. */

static inline s32 event_flag(u32 bit)
{
    u32 hit = event_flag_bits[bit >> 5] & (1 << (bit & 31));

    hit = hit != 0;
    return hit;
}

/* Sonar map set-up: loads /field/sonar.mld and registers its table. In mode 0
   it rebuilds the 8x9 grid, marking cells whose event flag (sonar_map_cell_event_flags,
   -1 = none) is set and the three story markers (word 0x33 bits 25..27), then
   starts the vector tween; mode 1 only starts the tween. Both then enter
   mode 2, reset the cursor fields, start the scalar tween and clear the
   state's slot table. The first marker test goes through event_flag (bit
   0x679) while the other two mask the loaded word, as in retail. */
void sonar_map_setup(void)
{
    s16 i;
    s16 j;
    u32 story;

    sonar_map_model = model_load_with_textures(sonar_map_setup_path);
    texture_cache_register_list(SONAR_MAP_SETUP_MODEL_TEXTURES(sonar_map_model));
    if ((*(SonarMapSetupState * *)&sonar_map_data)->mode_00 == 0) {
        memset(&(*(SonarMapSetupGrid *)&sonar_map_grid), 0, sizeof(SonarMapSetupGrid));
        for (i = 0; i < 8; i++) {
            for (j = 0; j < 9; j++) {
                if (sonar_map_cell_event_flags[i][j] != -1 && event_flag(sonar_map_cell_event_flags[i][j])) {
                    (*(SonarMapSetupGrid *)&sonar_map_grid).cells_2C[i][j] |= 1;
                }
            }
        }
        (*(SonarMapSetupGrid *)&sonar_map_grid).value_14 = (s8)((u8 *)&script_byte_variables)[0x2A];
        story = event_flag_bits[0x33];
        if (!event_flag(0x679)) {
            ((SonarMapSetupMarker *)&sonar_map_markers)[0].shown_00 = 0;
        } else {
            ((SonarMapSetupMarker *)&sonar_map_markers)[0].shown_00 = 1;
            (*(SonarMapSetupGrid *)&sonar_map_grid).cells_2C[((SonarMapSetupMarker *)&sonar_map_markers)[0].row_04][((SonarMapSetupMarker *)&sonar_map_markers)[0].column_08] |= 0x41;
        }
        if (!(story & 0x04000000)) {
            ((SonarMapSetupMarker *)&sonar_map_markers)[1].shown_00 = 0;
        } else {
            ((SonarMapSetupMarker *)&sonar_map_markers)[1].shown_00 = 1;
            (*(SonarMapSetupGrid *)&sonar_map_grid).cells_2C[((SonarMapSetupMarker *)&sonar_map_markers)[1].row_04][((SonarMapSetupMarker *)&sonar_map_markers)[1].column_08] |= 0x41;
        }
        if (!(story & 0x08000000)) {
            ((SonarMapSetupMarker *)&sonar_map_markers)[2].shown_00 = 0;
        } else {
            ((SonarMapSetupMarker *)&sonar_map_markers)[2].shown_00 = 1;
            (*(SonarMapSetupGrid *)&sonar_map_grid).cells_2C[((SonarMapSetupMarker *)&sonar_map_markers)[2].row_04][((SonarMapSetupMarker *)&sonar_map_markers)[2].column_08] |= 0x41;
        }
        stepped_values_start_four((*(SonarMapSetupState * *)&sonar_map_data)->vector_1C98, 15, 0, 200.0f, -224.0f, 0.0f, 0.0f, 0.0f, -224.0f, 0.0f, 0.0f);
    } else if ((*(SonarMapSetupState * *)&sonar_map_data)->mode_00 == 1) {
        stepped_values_start_four((*(SonarMapSetupState * *)&sonar_map_data)->vector_1C98, 15, 0, 200.0f, -224.0f, 0.0f, 0.0f, 0.0f, -224.0f, 0.0f, 0.0f);
    }
    (*(SonarMapSetupState * *)&sonar_map_data)->mode_00 = 2;
    (*(SonarMapSetupState * *)&sonar_map_data)->value_08 = 0;
    (*(SonarMapSetupState * *)&sonar_map_data)->active_0A = (*(SonarMapSetupGrid *)&sonar_map_grid).value_74;
    (*(SonarMapSetupState * *)&sonar_map_data)->cursor_0C = -1;
    (*(SonarMapSetupState * *)&sonar_map_data)->selection_1C96 = -1;
    stepped_values_start_one(&(*(SonarMapSetupState * *)&sonar_map_data)->scalar_1CE8, 15, 0, 1.0f, 0.25f);
    (*(SonarMapSetupState * *)&sonar_map_data)->scalar_1CE8.flags_00 |= 2;
    (*(SonarMapSetupState * *)&sonar_map_data)->scalar_1CE8.flags_00 |= 4;
    memset((*(SonarMapSetupState * *)&sonar_map_data)->slots_4C38, 0, 0x120);
    (*(SonarMapSetupGrid *)&sonar_map_grid).ready_00 = 1;
}

/* --- 0x800EC040: reveal the sonar map cell under the cursor --- */

static inline s16 is_open(SonarMapCursorExploreGrid *grid)
{
    u32 differs = sonar_map_blocked_cells[grid->row_04][grid->column_06];

    differs = differs != 0x80;
    return differs;
}

/*
 * sonar_map_cursor_explore: reveal the sonar map cell under the cursor.
 *
 * Game: reveals a hidden marker there (returning its index and setting its flag), reports -2 for a
 *   blocked cell, starts the cell's reveal, and sets the cell's story flag (0x686 to 0x6BB) when
 *   it has one.
 * In: none.
 * Out: marker index, -2 or -1.
 * Side effects: writes the grid and flags.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s16 sonar_map_cursor_explore(void)
{
    SonarMapCursorExploreGrid *grid = &sonar_map_grid;
    s16 found = -1;
    SonarMapCursorExploreMarker *marker;
    s16 row;
    s16 column;
    s16 i;
    s16 flag;
    s16 open;

    marker = sonar_map_markers;
    row = grid->row_04;
    column = grid->column_06;
    for (i = 0; i < 3; i++) {
        if (row == marker->row_04 && column == marker->column_08 && marker->shown_00 == 0) {
            marker->shown_00 = 1;
            found = i;
            switch (i) {
            case 0:
                event_flag_bits[0x33] |= 0x02000000U;
                break;
            case 1:
                event_flag_bits[0x33] |= 0x04000000U;
                break;
            case 2:
                event_flag_bits[0x33] |= 0x08000000U;
                break;
            }
        }
        marker++;
    }
    open = is_open(grid);
    if (open == 0) {
        found = -2;
    } else if (sonar_map_grid.cells_2C[grid->row_04][grid->column_06] == 0) {
        sonar_map_cell_start_transition(grid->row_04, grid->column_06, 1, 1);
    } else if (!(sonar_map_grid.cells_2C[grid->row_04][grid->column_06] & 1)) {
        sonar_map_cell_start_transition(grid->row_04, grid->column_06, 2, 1);
    }
    flag = sonar_map_cell_event_flags[grid->row_04][grid->column_06];
    if (flag != -1 && flag >= 0x686 && flag <= 0x6BB) {
        event_flag_bits[(u32)flag >> 5] |= 1 << (flag & 31);
    }
    return found;
}

/* --- 0x800EC210: mark the sonar map cells round the cursor --- */

/*
 * sonar_map_mark_around_cursor: mark the sonar map cells round the cursor.
 *
 * Game: starts a transition on each of the up to nine cells round the cursor, stronger when a
 *   hidden marker is among them.
 * In: none.
 * Out: none.
 * Side effects: writes the grid.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void sonar_map_mark_around_cursor(void)
{
    SonarMapCursorExploreGrid *grid;
    SonarMapMarkers *marker;
    s16 i;
    s16 j;
    s16 k;
    s16 row;
    s16 column;
    s16 near;

    grid = &sonar_map_grid;
    near = 0;
    for (i = 0; i < 3; i++) {
        row = i + (grid->row_04 - 1);
        if (row < 0 || row >= 8) {
            continue;
        }
        for (j = 0; j < 3; j++) {
            marker = ((SonarMapMarkers *)&sonar_map_markers);
            column = j + (grid->column_06 - 1);
            for (k = 0; k < 3; k++) {
                if (row == marker->row && column == marker->column && marker->shown == 0) {
                    near = 1;
                    (*(SonarMapData * *)&sonar_map_data)->selection = 0x5B;
                }
                marker++;
            }
        }
    }
    for (i = 0; i < 3; i++) {
        row = i + (grid->row_04 - 1);
        if (row < 0 || row >= 8) {
            continue;
        }
        for (j = 0; j < 3; j++) {
            column = j + (grid->column_06 - 1);
            if (column < 0 || column >= 9) {
                continue;
            }
            if (sonar_map_grid.cells_2C[row][column] & 3) {
                sonar_map_cell_start_transition(row, column, 2, 0x5B);
            } else if (sonar_map_grid.cells_2C[row][column] & 4) {
                sonar_map_cell_start_transition(row, column, 4, 0x5B);
            } else if (near == 1) {
                sonar_map_cell_start_transition(row, column, 8, 0x5B);
            } else {
                sonar_map_cell_start_transition(row, column, 4, 0x5B);
            }
        }
    }
    (*(SonarMapData * *)&sonar_map_data)->ping = 0x5B;
}

/* --- 0x800EC3EC: find the sonar map cell of a position --- */

/*
 * sonar_map_cursor_from_position: find the sonar map cell of a position.
 *
 * Game: compares x against seven thresholds and y against eight.
 * In: a position record.
 * Out: column + row * 8.
 * Side effects: writes the cursor (sonar_map_grid +4, +6).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s16 sonar_map_cursor_from_position(SonarMapCursorFromPositionInput *input)
{
    s16 horizontal;
    s16 vertical;
    s16 index;

    vertical = 0;
    horizontal = 0;

    for (index = 0; index < 7; index++) {
        if (input->horizontal_38 > sonar_map_column_edges[index]) {
            break;
        }
        horizontal++;
    }

    for (index = 0; index < 8; index++) {
        if (input->vertical_40 > sonar_map_row_bounds[index]) {
            break;
        }
        vertical++;
    }

    (*(SonarMapCursorFromPositionSelection *)&sonar_map_grid).horizontal_04 = horizontal;
    (*(SonarMapCursorFromPositionSelection *)&sonar_map_grid).vertical_06 = vertical;
    return horizontal + vertical * 8;
}

/* --- 0x800EC488: lay out the sonar map screen's sprites --- */

#define SONAR_MAP_LAYOUT_SPRITES_MODEL_TEXTURES(model) HOST(((SonarMapTaskStepResource *)HOST((model)->resource_04))->table_20)

/*
 * Departure from the decomp: the
 * model file sonar_map_model (model_load_with_textures, /field/sonar.mld) keeps its retail layout with
 * guest addresses (model_data.h), so its records word (+0x04) and the first record's
 * texture list (+0x20) are read through HOST(); the decomp's view read 8 bytes at host
 * +0x08 and +0x20.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Places the frame, the panel, the ten item labels, the collected-item markers, every
 * visible sonar cell with its icon and overlay, the pulsing cursor and the selection
 * marker relative to the map origin tween, binding each to the model file's texture
 * list (plain_sprite_draw).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/* A model file's header (model_data.h): the records at +0x04. */

/* The texture list of a model file's first record. */

static inline void sonar_map_layout_sprites_uv(SonarMapLayoutSpritesSprite *sprite, s16 *rect)
{
    plain_sprite_set_rectangle(sprite, rect[0], rect[1], rect[2], rect[3]);
}

/* Picks the cell icon from its flags (2, 1, 4, otherwise the plain icon),
   colours flag-0x40 cells 0xFFFF0000; returns 0 for an empty cell. */
static inline s32 sonar_map_layout_sprites_cell_icon(SonarMapLayoutSpritesSprite *sprite, int flags_wide)
{
    s8 flags = (s8)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    if (flags != 0) {
        if (flags & 2) {
            sonar_map_layout_sprites_uv(sprite, sonar_map_sprite_rects[5]);
        } else if (flags & 1) {
            sonar_map_layout_sprites_uv(sprite, sonar_map_sprite_rects[6]);
        } else if (flags & 4) {
            sonar_map_layout_sprites_uv(sprite, sonar_map_sprite_rects[3]);
        } else {
            sonar_map_layout_sprites_uv(sprite, sonar_map_sprite_rects[2]);
        }
        if (flags & 0x40) {
            sprite->color_24 = 0xFFFF0000;
        }
        return 1;
    }
    return 0;
}

/* Positions a sprite relative to the map origin tween and binds the map
   texture table. */
static inline void sonar_map_layout_sprites_place(SonarMapLayoutSpritesSprite *sprite, f32 x, f32 y)
{
    plain_sprite_set_offset(sprite, x + (*(SonarMapLayoutSpritesState * *)&sonar_map_data)->vector_1C98.x_34, y + (*(SonarMapLayoutSpritesState * *)&sonar_map_data)->vector_1C98.y_38);
    plain_sprite_draw(SONAR_MAP_LAYOUT_SPRITES_MODEL_TEXTURES(sonar_map_model), sprite);
}

/* Sonar map draw (companion of the set-up sonar_map_setup): places the frame and
   panel (panel colour 0xFFFF0000 while the grid value_14 is 0), the ten item
   labels, the collected-item markers (packed cell index: x = index % 8,
   y = index / 8), every visible sonar cell with its flag icon plus any active
   overlay, then the pulsing cursor (alpha 0xFFFF - tick % 0xFFFF) and the
   selection marker. `i` doubles as the horizontal cell index. */
void sonar_map_layout_sprites(void)
{
    SonarMapLayoutSpritesSprite *sprite;
    s16 i;
    s16 vertical;

    sonar_map_layout_sprites_place(&(*(SonarMapLayoutSpritesSprites * *)&sonar_map_sprite_data)->frame_000, 448.0f, 256.0f);
    if ((*(SonarMapLayoutSpritesGrid *)&sonar_map_grid).value_14 == 0) {
        (*(SonarMapLayoutSpritesSprites * *)&sonar_map_sprite_data)->panel_3DC.color_24 = 0xFFFF0000;
    }
    sonar_map_layout_sprites_place(&(*(SonarMapLayoutSpritesSprites * *)&sonar_map_sprite_data)->panel_3DC, 485.0f, 434.0f);

    for (i = 0; i < 10; i++) {
        (*(SonarMapLayoutSpritesSprites * *)&sonar_map_sprite_data)->labels_428[i].value_1C = (*(SonarMapLayoutSpritesState * *)&sonar_map_data)->items_1D38[i].x_34;
        sonar_map_layout_sprites_place(&(*(SonarMapLayoutSpritesSprites * *)&sonar_map_sprite_data)->labels_428[i], (f32)(i * 8 + 0x20B), 437.0f);
    }

    for (i = 0; i < 10; i++) {
        if (i < (*(SonarMapLayoutSpritesGrid *)&sonar_map_grid).count_16) {
            (*(SonarMapLayoutSpritesSprites * *)&sonar_map_sprite_data)->items_0E4[i].shown_00 = 1;
            (*(SonarMapLayoutSpritesSprites * *)&sonar_map_sprite_data)->items_0E4[i].x_44 = ((*(SonarMapLayoutSpritesGrid *)&sonar_map_grid).entries_18[i] % 8) * 18 + 0x1C8;
            (*(SonarMapLayoutSpritesSprites * *)&sonar_map_sprite_data)->items_0E4[i].y_48 = ((*(SonarMapLayoutSpritesGrid *)&sonar_map_grid).entries_18[i] / 8) * 18 + 0xFA;
        }
        sprite = &(*(SonarMapLayoutSpritesSprites * *)&sonar_map_sprite_data)->items_0E4[i];
        sprite->x_44 += (*(SonarMapLayoutSpritesState * *)&sonar_map_data)->vector_1C98.x_34;
        sprite->y_48 += (*(SonarMapLayoutSpritesState * *)&sonar_map_data)->vector_1C98.y_38;
        plain_sprite_draw(SONAR_MAP_LAYOUT_SPRITES_MODEL_TEXTURES(sonar_map_model), sprite);
    }

    for (i = 0; i < 8; i++) {
        for (vertical = 0; vertical < 9; vertical++) {
            if (sonar_map_blocked_cells[i][vertical] != 0x80) {
                if (sonar_map_layout_sprites_cell_icon(&(*(SonarMapLayoutSpritesSprites * *)&sonar_map_sprite_data)->cells_720[i][vertical],
                                          (*(SonarMapLayoutSpritesGrid *)&sonar_map_grid).cells_2C[i][vertical]) == 1) {
                    (*(SonarMapLayoutSpritesSprites * *)&sonar_map_sprite_data)->cells_720[i][vertical].value_1C =
                        (*(SonarMapLayoutSpritesState * *)&sonar_map_data)->cells_2058[i][vertical].x_34;
                    sonar_map_layout_sprites_place(&(*(SonarMapLayoutSpritesSprites * *)&sonar_map_sprite_data)->cells_720[i][vertical], (f32)(i * 18 + 0x1DC),
                                      (f32)(vertical * 18 + 0x10E));
                }
                if ((*(SonarMapLayoutSpritesState * *)&sonar_map_data)->slots_4C38[i][vertical].active_00 != 0) {
                    sonar_map_layout_sprites_place(&(*(SonarMapLayoutSpritesState * *)&sonar_map_data)->overlays_36D8[i][vertical], (f32)(i * 18 + 0x1DC),
                                      (f32)(vertical * 18 + 0x10E));
                }
            }
        }
    }

    (*(SonarMapLayoutSpritesSprites * *)&sonar_map_sprite_data)->cursor_04C.value_0C = 0xFFFF - (*(FieldActor * *)&player_actor)->angle % 0xFFFF;
    sonar_map_layout_sprites_place(&(*(SonarMapLayoutSpritesSprites * *)&sonar_map_sprite_data)->cursor_04C, (f32)((*(SonarMapLayoutSpritesGrid *)&sonar_map_grid).horizontal_04 * 18 + 0x1DC),
                      (f32)((*(SonarMapLayoutSpritesGrid *)&sonar_map_grid).vertical_06 * 18 + 0x10E));
    (*(SonarMapLayoutSpritesSprites * *)&sonar_map_sprite_data)->marker_098.value_1C = (*(SonarMapLayoutSpritesState * *)&sonar_map_data)->scalar_1CE8.x_34;
    sonar_map_layout_sprites_place(&(*(SonarMapLayoutSpritesSprites * *)&sonar_map_sprite_data)->marker_098, (f32)((*(SonarMapLayoutSpritesGrid *)&sonar_map_grid).horizontal_04 * 18 + 0x1C8),
                      (f32)((*(SonarMapLayoutSpritesGrid *)&sonar_map_grid).vertical_06 * 18 + 0xFA));
}

/* --- 0x800ECC5C: lay out the sonar map screen's sprites --- */

/*
 * sonar_map_sprites_setup: lay out the sonar map screen's sprites.
 *
 * Game: the frame, the 8 by 9 grid of icons and of cells, ten tabs, header, cursor, ten row
 *   sprites coloured from a table, and the footer, each a little nearer than the last.
 * In: none.
 * Out: none.
 * Side effects: writes the sprite records.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void sonar_map_sprites_setup(void)
{
    f32 depth;
    s16 row;
    s16 column;

    depth = -8.0f;
    plain_sprite_set_placement(&(*(SonarMapSpritesSetupPanel * *)&sonar_map_sprite_data)->frame_000, depth, ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[8].x, ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[8].y,
                ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[8].width, ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[8].height, 448.0f, 256.0f);
    (*(SonarMapSpritesSetupPanel * *)&sonar_map_sprite_data)->frame_000.alpha_1C = 0.8f;
    for (row = 0; row < 8; row++) {
        for (column = 0; column < 9; column++) {
            depth += 0.02f;
            plain_sprite_set_placement(&(*(SonarMapSpritesSetupState * *)&sonar_map_data)->icons_36D8[row][column], depth, ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[3].x, ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[3].y,
                        ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[3].width, ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[3].height, 476.0f, 270.0f);
            (*(SonarMapSpritesSetupState * *)&sonar_map_data)->icons_36D8[row][column].alpha_1C = 0.0f;
        }
    }
    for (row = 0; row < 8; row++) {
        for (column = 0; column < 9; column++) {
            depth += 0.02f;
            plain_sprite_set_placement(&(*(SonarMapSpritesSetupPanel * *)&sonar_map_sprite_data)->cells_720[row][column], depth, ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[3].x, ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[3].y,
                        ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[3].width, ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[3].height, 476.0f, 270.0f);
            stepped_values_start_one(&(*(SonarMapSpritesSetupState * *)&sonar_map_data)->cell_tweens_2058[row][column], 1, 0, 0.8f, 0.8f);
        }
    }
    for (row = 0; row < 10; row++) {
        depth += 0.02f;
        plain_sprite_set_placement(&(*(SonarMapSpritesSetupPanel * *)&sonar_map_sprite_data)->tabs_0E4[row], depth, ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[1].x, ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[1].y,
                    ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[1].width, ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[1].height, 474.0f, 268.0f);
        (*(SonarMapSpritesSetupPanel * *)&sonar_map_sprite_data)->tabs_0E4[row].kind_00 = 0;
        (*(SonarMapSpritesSetupPanel * *)&sonar_map_sprite_data)->tabs_0E4[row].alpha_1C = 0.8f;
    }
    depth += 0.02f;
    plain_sprite_set_placement(&(*(SonarMapSpritesSetupPanel * *)&sonar_map_sprite_data)->header_098, depth, ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[0].x, ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[0].y,
                ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[0].width, ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[0].height, 474.0f, 268.0f);
    (*(SonarMapSpritesSetupPanel * *)&sonar_map_sprite_data)->header_098.alpha_1C = 0.8f;
    depth += 0.02f;
    plain_sprite_set_placement(&(*(SonarMapSpritesSetupPanel * *)&sonar_map_sprite_data)->cursor_3DC, depth, ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[9].x, ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[9].y,
                ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[9].width, ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[9].height, 485.0f, 434.0f);
    column = 0;
    for (row = 9; row >= 0; row--, column++) {
        depth += 0.02f;
        plain_sprite_set_placement(&(*(SonarMapSpritesSetupPanel * *)&sonar_map_sprite_data)->rows_428[column], depth, ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[7].x, ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[7].y,
                    ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[7].width, ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[7].height, (f32)(row * 8 + 523), 437.0f);
        (*(SonarMapSpritesSetupPanel * *)&sonar_map_sprite_data)->tabs_0E4[row].kind_00 = 0;
        (*(SonarMapSpritesSetupPanel * *)&sonar_map_sprite_data)->tabs_0E4[row].alpha_1C = 0.8f;
        (*(SonarMapSpritesSetupPanel * *)&sonar_map_sprite_data)->rows_428[column].color_24 = sonar_map_bar_colours[column];
        if (column < (*(SonarMapSpritesSetupSelection *)&sonar_map_grid).count_14) {
            stepped_values_start_one(&(*(SonarMapSpritesSetupState * *)&sonar_map_data)->row_tweens_1D38[column], 1, 0, 1.0f, 1.0f);
        } else {
            stepped_values_start_one(&(*(SonarMapSpritesSetupState * *)&sonar_map_data)->row_tweens_1D38[column], 1, 0, 0.0f, 0.0f);
        }
    }
    plain_sprite_set_placement(&(*(SonarMapSpritesSetupPanel * *)&sonar_map_sprite_data)->footer_04C, -3.0f, ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[4].x, ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[4].y,
                ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[4].width, ((SonarMapSpritesSetupRect *)&sonar_map_sprite_rects)[4].height, 476.0f, 270.0f);
    (*(SonarMapSpritesSetupPanel * *)&sonar_map_sprite_data)->footer_04C.alpha_1C = 0.8f;
}

/* --- 0x800ED360: act on the sonar map's current mode --- */

static inline void MarkSelection(void)
{
    s16 horizontal;
    s16 vertical;

    horizontal = (*(SonarMapModeDispatchSelection *)&sonar_map_grid).horizontal_04;
    vertical = (*(SonarMapModeDispatchSelection *)&sonar_map_grid).vertical_06;
    (*(SonarMapModeDispatchSelection *)&sonar_map_grid).table_2C[horizontal][vertical] |= 0x40;
}

/*
 * sonar_map_mode_dispatch: act on the sonar map's current mode.
 *
 * Game: modes 0 and 3 publish the selection, modes 0 to 2 mark the selected cell and reset the
 *   mode; any other mode ends the screen.
 * In: none.
 * Out: none.
 * Side effects: writes the screen state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void sonar_map_mode_dispatch(void)
{
    if ((*(SonarMapData * *)&sonar_map_data)->active != 0 &&
        ((*(u32 *)(((u8 *)&event_flag_bits) + 0xCC)) & 0x80000000U) == 0) {
        switch ((*(SonarMapData * *)&sonar_map_data)->cursor_0C) {
        case 0:
            script_entry_select_name(sonar_map_entry_name1);
            if ((*(SonarMapData * *)&sonar_map_data) != 0 && (*(SonarMapModeDispatchSelection *)&sonar_map_grid).active_00 != 0) {
                (*(SonarMapModeDispatchSelection *)&sonar_map_grid).saved_74 = (*(SonarMapData * *)&sonar_map_data)->active;
                sonar_map_task->state_19 = 3;
                (*(SonarMapModeDispatchSelection *)&sonar_map_grid).active_00 = 0;
            }
            (*(SonarMapData * *)&sonar_map_data)->cursor_0C = -1;
            MarkSelection();
            break;
        case 1:
            script_entry_select_name(sonar_map_entry_name2);
            (*(SonarMapData * *)&sonar_map_data)->cursor_0C = -1;
            MarkSelection();
            break;
        case 2:
            script_entry_select_name(sonar_map_entry_name3);
            (*(SonarMapData * *)&sonar_map_data)->cursor_0C = -1;
            MarkSelection();
            break;
        case 3:
            script_entry_select_name(sonar_map_entry_name4);
            if ((*(SonarMapData * *)&sonar_map_data) != 0 && (*(SonarMapModeDispatchSelection *)&sonar_map_grid).active_00 != 0) {
                (*(SonarMapModeDispatchSelection *)&sonar_map_grid).saved_74 = (*(SonarMapData * *)&sonar_map_data)->active;
                sonar_map_task->state_19 = 3;
                (*(SonarMapModeDispatchSelection *)&sonar_map_grid).active_00 = 0;
            }
            (*(SonarMapData * *)&sonar_map_data)->cursor_0C = -1;
            break;
        default:
            (*(SonarMapData * *)&sonar_map_data)->active = 0;
            sonar_map_task->state_19 = 1;
            break;
        }
    }
}

/* --- 0x800ED530: start a sonar map cell's change --- */

static inline void start_cell_transition(int horizontal_wide, int vertical_wide, u32 flags, s32 delay)
{ s16 horizontal = (s16)horizontal_wide; s16 vertical = (s16)vertical_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 low_flags;
    u32 raw_flags;
    s32 x;
    s32 y;
    signed char cell_flags;
    CellState *cell;
    TransitionState *transition;

    low_flags = (u8)flags;
    raw_flags = flags;

    if ((low_flags & 4) != 0 && ((*(SonarMapModeDispatchSelection *)&sonar_map_grid).table_2C[horizontal][vertical] & 4) != 0) {
        return;
    }
    if ((low_flags & 8) != 0 && ((*(SonarMapModeDispatchSelection *)&sonar_map_grid).table_2C[horizontal][vertical] & 8) != 0) {
        return;
    }
    if ((low_flags & 2) != 0 && ((*(SonarMapModeDispatchSelection *)&sonar_map_grid).table_2C[horizontal][vertical] & 2) != 0) {
        return;
    }

    x = horizontal;
    y = vertical;
    (*(SceneState * *)&sonar_map_data)->pending[x][y].flags = (*(SonarMapModeDispatchSelection *)&sonar_map_grid).table_2C[x][y];
    (*(SceneState * *)&sonar_map_data)->pending[x][y].delay = delay + 16;
    cell = &(*(SceneState * *)&sonar_map_data)->cells[x][y];
    cell_flags = (*(SceneState * *)&sonar_map_data)->pending[x][y].flags;
    if (cell_flags != 0) {
        if ((cell_flags & 2) != 0) {
            plain_sprite_set_rectangle(cell,
                        (f32)((const s16 *)&sonar_map_sprite_rects)[20],
                        (f32)((const s16 *)&sonar_map_sprite_rects)[21],
                        (f32)((const s16 *)&sonar_map_sprite_rects)[22],
                        (f32)((const s16 *)&sonar_map_sprite_rects)[23]);
        } else if ((cell_flags & 1) != 0) {
            plain_sprite_set_rectangle(cell,
                        (f32)((const s16 *)&sonar_map_sprite_rects)[24],
                        (f32)((const s16 *)&sonar_map_sprite_rects)[25],
                        (f32)((const s16 *)&sonar_map_sprite_rects)[26],
                        (f32)((const s16 *)&sonar_map_sprite_rects)[27]);
        } else if ((cell_flags & 4) != 0) {
            plain_sprite_set_rectangle(cell,
                        (f32)((const s16 *)&sonar_map_sprite_rects)[12],
                        (f32)((const s16 *)&sonar_map_sprite_rects)[13],
                        (f32)((const s16 *)&sonar_map_sprite_rects)[14],
                        (f32)((const s16 *)&sonar_map_sprite_rects)[15]);
        } else {
            plain_sprite_set_rectangle(cell,
                        (f32)((const s16 *)&sonar_map_sprite_rects)[8],
                        (f32)((const s16 *)&sonar_map_sprite_rects)[9],
                        (f32)((const s16 *)&sonar_map_sprite_rects)[10],
                        (f32)((const s16 *)&sonar_map_sprite_rects)[11]);
        }

        if ((cell_flags & 0x40) != 0) {
            cell->status_24 = 0xFFFF0000;
        }
    }

    (*(SceneState * *)&sonar_map_data)->cells[x][y].field_1C = 0.8f;
    transition = &(*(SceneState * *)&sonar_map_data)->transitions[x][y];
    (*(SonarMapModeDispatchSelection *)&sonar_map_grid).table_2C[x][y] |= raw_flags;
    stepped_values_start_one(transition, 16, (u16)delay, 0.0f, 0.8f);
}

/*
 * sonar_map_cell_start_transition: start a sonar map cell's change.
 *
 * Game: unless the cell already has the flag, records the old flags and a delay, picks the cell's
 *   picture by the flags, sets the new flags in the grid and starts a 16-frame fade.
 * In: column, row (16-bit), flags, delay.
 * Out: none.
 * Side effects: writes the grid and the cell records.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void sonar_map_cell_start_transition(int horizontal_wide, int vertical_wide, u32 flags, s32 delay)
{ s16 horizontal = (s16)horizontal_wide; s16 vertical = (s16)vertical_wide; /* skies: narrowed on entry, as on PowerPC */
    start_cell_transition(horizontal, vertical, flags, delay);
}

f32 sonar_map_column_edges[8] = {-50.0f, -150.0f, -250.0f, -350.0f, -450.0f, -550.0f, -650.0f, -750.0f};

f32 sonar_map_row_bounds[9] = {1042.0f, 936.0f, 830.0f, 724.0f, 618.0f, 512.0f, 406.0f, 300.0f, 0.0f};

s16 sonar_map_sprite_rects[10][4] = {
    {0x00, 0x00, 0x38, 0x38},
    {0x00, 0x38, 0x38, 0x38},
    {0x00, 0x70, 0x10, 0x10},
    {0x00, 0x80, 0x11, 0x11},
    {0x00, 0x90, 0x10, 0x10},
    {0x10, 0x70, 0x10, 0x10},
    {0x10, 0x80, 0x10, 0x10},
    {0x10, 0x90, 0x10, 0x10},
    {0x40, 0x00, 0xC0, 0xC0},
    {0x40, 0xC0, 0x78, 0x0E},
};

SonarMapCursorExploreMarker sonar_map_markers[3] = {
    {0, 4, 7},
    {0, 1, 4},
    {0, 7, 3},
};

u8 sonar_map_blocked_cells[8][9] = {
    {0x80, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80},
    {0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80},
    {0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x80, 0x80},
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x80, 0x80},
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    {0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    {0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    {0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
};

s16 sonar_map_cell_event_flags[8][9] = {
    {-1, -1, 0x68B, 0x68A, 0x689, 0x688, 0x687, 0x686, -1},
    {-1, 0x691, 0x690, 0x68F, -1, 0x68E, 0x68D, 0x68C, -1},
    {-1, 0x696, 0x695, 0x694, 0x693, 0x692, -1, -1, -1},
    {0x69C, 0x69B, 0x69A, 0x699, 0x698, 0x697, -1, -1, -1},
    {0x6A4, 0x6A3, 0x6A2, 0x6A1, 0x6A0, 0x69F, 0x69E, -1, 0x69D},
    {0x6AC, 0x6AB, -1, 0x6AA, 0x6A9, 0x6A8, 0x6A7, 0x6A6, 0x6A5},
    {-1, 0x6B4, 0x6B3, 0x6B2, 0x6B1, 0x6B0, 0x6AF, 0x6AE, 0x6AD},
    {-1, 0x6BB, 0x6BA, -1, 0x6B9, 0x6B8, 0x6B7, 0x6B6, 0x6B5},
};

u32 sonar_map_bar_colours[10] = {0xFFFF0000, 0xFFFF0000, 0xFFFF8000, 0xFFFF8000, 0xFFFF8080, 0xFFFF8080, 0xFFFFFF80, 0xFFFFFF80, 0xFFFFFFFF, 0xFFFFFFFF};
