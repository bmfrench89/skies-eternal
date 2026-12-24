/*
 * map_trail: the map trail, the field owner table and the result screen block.
 */

#include "guest.h"
#include "widescreen_pin.h" /* skies: --widescreen edge pins */
#include "pad_record.h"
#include "vec3f.h"
#include "field_actor.h"

typedef unsigned char u8;

typedef unsigned int u32;
typedef int s32;
typedef short s16;
typedef float f32;
typedef signed char s8;
typedef unsigned short u16;

typedef struct TypeData {
    s32 type;
    u8 pad_04[0x34];
    s32 value_38;
} TypeData;

typedef struct Container {
    u8 pad_00[0x10];
    GuestPtr type_data;
    u8 pad_14[0x0C];
    GuestPtr resource;
} Container;

typedef struct Route {
    u8 pad_000[0x38];
    f32 value_38;
    f32 value_3C;
    f32 value_40;
    u8 pad_044[0x184];
    GuestPtr container;
    u8 pad_1CC[0x40];
    s32 count_20C;
    s32 index_210;
    u8 pad_214[0x38];
    f32 value_24C;
    f32 value_250;
    u8 pad_254[8];
    GuestPtr points_25C;
} Route;

typedef struct State {
    u8 pad_00[0x19];
    u8 status_19;
    u8 pad_1A[0x0A];
    Route *route_24;
} State;

typedef struct VecTable {
    u8 pad_00[0x38];
    Vec3f points[3];
} VecTable;

typedef struct ExternalObject {
    u8 pad_00[0x24];
    void *value_24;
} ExternalObject;

typedef struct RuntimeState {
    u8 pad_00[0x88];
    u32 flags_88;
} RuntimeState;

typedef struct MinimapPointFromWorldTypeData {
    s32 type;
    char pad_04[0x20];
    s32 value_24;
    s32 value_28;
    s32 value_2C;
    s32 value_30;
    u32 value_34;
} MinimapPointFromWorldTypeData;

typedef struct MinimapPointFromWorldContainer {
    char pad_00[0x10];
    unsigned int type_data /* guest address: MinimapPointFromWorldTypeData * */;
} MinimapPointFromWorldContainer;

typedef struct MinimapPointFromWorldState {
    char pad_00[0x1C8];
    unsigned int container /* guest address: MinimapPointFromWorldContainer * */;
} MinimapPointFromWorldState;

typedef struct MapMarkerDrawOrientedTypeData {
    s32 type;
    u8 pad_04[0x28];
    u32 value_2C;
    u32 value_30;
    u8 pad_34[4];
    u32 value_38;
    u32 value_3C;
} MapMarkerDrawOrientedTypeData;

typedef struct MapMarkerDrawOrientedState {
    u8 pad_00[0x1C8];
    GuestPtr container;
} MapMarkerDrawOrientedState;

typedef struct MapMarkerDrawOrientedRenderCommand {
    f32 x;
    f32 y;
    u8 pad_08[4];
    f32 scale_x;
    f32 scale_y;
    s32 angle;
    void *resource;
    void *callback;
} MapMarkerDrawOrientedRenderCommand;

typedef struct MapMarkerDrawOrientedFrame {
    s16 w_00;
    s16 h_02;
    s16 half_w_04;
    s16 half_h_06;
    s16 u0_08;
    s16 v0_0A;
    s16 u1_0C;
    s16 v1_0E;
    s16 key_10;
    s16 pad_12;
} MapMarkerDrawOrientedFrame;

typedef struct MinimapLayerDrawTypeData {
    s32 type;
    char pad_04[0x28];
    u32 value_2C;
    u32 value_30;
} MinimapLayerDrawTypeData;

typedef struct MinimapLayerDrawContainer {
    char pad_00[0x10];
    unsigned int type_data /* guest address: MinimapLayerDrawTypeData * */;
    char pad_14[0x0C];
    unsigned int resource /* guest address: void * */;
} MinimapLayerDrawContainer;

typedef struct BattleResultsLayoutMember {
    s16 id_00;
    s8 level_02;
    u8 pad_03;
} BattleResultsLayoutMember;

typedef struct BattleResultsLayoutStats {
    s8 job_00;
    u8 bonus_01;
    u8 pad_02[2];
    s32 exp_04;
    s32 next_08;
} BattleResultsLayoutStats;

typedef struct BattleResultsLayoutGrowth {
    s32 progress_00[6];
    s16 step_18[6];
    s8 count_24[6];
    s16 total_2A[6];
    u8 pad_36[2];
} BattleResultsLayoutGrowth;

typedef struct BattleResultsLayoutStatus {
    u8 active_00;
    u8 pad_01;
    u8 mode_02;
    u8 pad_03;
    u16 values_04[9];
    u8 pad_16;
    u8 learned_17;
    u8 pad_18[6];
    s8 list_1E[36];
} BattleResultsLayoutStatus;

typedef struct BattleResultsLayoutSlot {
    s16 current_00;
    s8 shown_02[2];
    s16 kind_04[2];
    s16 widgets_08[2];
    f32 value_0C[2];
} BattleResultsLayoutSlot;

typedef struct BattleResultsLayoutWidget {
    u8 pad_00[4];
    f32 x_04;
    f32 y_08;
    u8 pad_0C[0x60];
} BattleResultsLayoutWidget;

typedef struct BattleResultsLayoutLink {
    s16 target_00;
    s16 value_02;
} BattleResultsLayoutLink;

typedef struct BattleResultsLayoutEvent {
    u8 pad_00[4];
    s16 type_04;
    s16 value_06;
    s16 flags_08;
    s16 value_0A;
} BattleResultsLayoutEvent;

typedef struct BattleResultsLayoutScreen {
    u32 escaped_00;
    u32 state_04;
    u32 done_08;
    s32 count_0C;
    s32 exp_10;
    s32 gold_14;
    s32 total_18;
    s32 remaining_1C;
    s32 bonus_20;
    s32 shown_24;
    BattleResultsLayoutMember members_28[3];
    s8 pending_34[4];
    s8 mode_38[4];
    u8 pad_3C[4];
    s32 timer_40;
    s32 added_44;
    s32 value_48;
    f32 fade_4C;
    BattleResultsLayoutStats stats_50[4];
    BattleResultsLayoutGrowth growth_80[4];
    u8 pad_160[0x60];
    BattleResultsLayoutStatus status_1C0[4];
    BattleResultsLayoutSlot slots_2C8[4];
    f32 values_318[22];
    u8 panels_370[22][0x18];
    BattleResultsLayoutWidget widgets_580[22];
    u8 growth_EC8[4][0x6E];
    BattleResultsLayoutSlot entries_1080[4];
    u8 pad_10D0[0x420];
    s16 event_index_14F0;
    s16 levelled_14F2;
    u8 pad_14F4[2];
    BattleResultsLayoutLink links_14F6[16];
    u8 pad_1536[2];
    BattleResultsLayoutEvent events_1538[16];
} BattleResultsLayoutScreen;

typedef struct BattleResultsLayoutRecord {
    s8 job_00;
    u8 active_01;
    s8 type_02;
    u8 bonus_03;
    s32 exp_04;
    s32 next_08;
    s8 count_0C[6];
    u8 pad_12[2];
    s32 progress_14[6];
    s16 values_2C[9];
    s8 bits_3E[5];
    u8 pad_43;
} BattleResultsLayoutRecord;

typedef struct BattleResultsLayoutConfig {
    s32 exp_00;
    s32 gold_04;
    s32 total_08;
    BattleResultsLayoutMember members_0C[3];
    s16 flags_18;
    u8 pad_1A[2];
    void *tables_1C;
    BattleResultsLayoutRecord records_20[4];
} BattleResultsLayoutConfig;

_Static_assert(__builtin_offsetof(Container, type_data) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(Container, resource) == 0x20, "record texture list is retail +0x20");
_Static_assert(__builtin_offsetof(Route, value_38) == 0x38, "actor position is retail +0x38");
_Static_assert(__builtin_offsetof(Route, container) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(Route, count_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(Route, value_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(Route, points_25C) == 0x25C, "actor point array slot is retail +0x25C");
_Static_assert(sizeof(Route) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(State, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ExternalObject, value_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(Container, resource) == 0x20, "record texture resource is retail +0x20");
_Static_assert(__builtin_offsetof(MapMarkerDrawOrientedState, container) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(MapMarkerDrawOrientedState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(MapMarkerDrawOrientedFrame) == 0x14, "a frame-table record is 0x14 bytes");

extern char battle_results_sprite_path[];
extern MapMarkerDrawOrientedFrame minimap_marker_frame[];
extern void *minimap_slots[];
extern BattleResultsLayoutConfig battle_result;
extern RuntimeState event_flag_bits;
extern int minimap_registered_count;
extern int minimap_dirty;
extern ExternalObject *minimap_active_task;
extern short ship_map_shown;
extern s32 battle_results_music_request;
extern u8* battle_results_state;
extern s32 battle_results_run_state;
extern s32 battle_results_done;
extern VecTable *player_actor;
extern s32 reset_in_progress;

extern void sprite_draw_record(void *sprite, s32 frame, s32 mode, f32 depth);
extern void battle_results_step(void);
extern void route_task_release(State *state);
extern s32 message_window_is_showing(void);
extern f32 player_variant_camera_value(void);
extern s32 player_action_class(void);
extern void panel_record_set_animation_state(BattleResultsLayoutWidget *widget, s32 duration, int delay);
extern void panel_record_start_two_axis(BattleResultsLayoutWidget *widget, s32 duration, s32 mode, f32 first, f32 second);
extern s32 draw_context_pop(void *destination);
extern void sprite_file_release(void* ptr);
extern void sprite_file_load_by_path(void* dst, void* src);
extern f32 screen_depth_map_range(f32 value);
extern void arena_free_list0_clone(void *resource);
extern void *arena_allocate_counted_flagged_list0(s32 count, s32 size);
extern void* arena_allocate_tracked(s32 size);
extern void screen_rect_draw_flat(u32 color, s16 a, s16 b, s16 c, s16 d, f32 value);
extern void route_object_push_draw_context(void *state);
extern void route_object_draw_with_textures(Route *route);
extern void music_stop_if_track(s32 value);
extern void sound_request_stop_by_id(s32 id);
extern s32 music_queue_request(s32 owner, s32 kind_wide, s32 mode_wide);
extern void texture_cache_release_list(void *resource, s32 mode);
extern void texture_cache_register_list(void *resource);
extern u32 fn_8025A1A4(f32 value);
extern void sprite_rect_draw(f32 *values, f32 depth);
extern void sprite_rect_bind_texture_and_colour(s32 value, u32 sentinel);
extern void sprite_rect_empty_stub(void);
extern void sprite_rect_begin(s32 value);
extern void render_matrix_transform_direction(void *matrix, const void *source, void *destination);
extern void render_matrix_rotate_zyx(void *matrix, s32 x, s32 y, s32 z);
extern void render_matrix_set_identity(void *matrix);
extern s32 render_texture_select_list(void *resource);
extern void *memset(void *ptr, s32 value, unsigned int size);

void map_trail_task(State *state);
void minimap_point_from_world(s32 mode, MinimapPointFromWorldState *state, f32 *out_x, f32 *out_y, f32 x, f32 y, f32 z);
void map_marker_draw_oriented(MapMarkerDrawOrientedState *state, f32 depth);
void minimap_layer_draw(MinimapPointFromWorldState *state, f32 depth, s32 value);
void ship_battle_transition_hook_stub(void);
void minimap_clear_dirty_flags(void);
void field_owner_table_reset(void);
void battle_results_run_frame(void);
void battle_results_allocate(void);
void battle_results_layout(void);

/* --- 0x800E29CC: map trail task: the player's last three positions drawn as blinking markers --- */

#define MAP_TRAIL_TASK_CONTAINER(route) ((Container *)HOST((route)->container))

/*
 * Departure from the decomp: the trail actor (the task's 0x270-byte
 * payload) keeps its retail layout, so its field record (+0x1C8) and point array
 * (+0x25C) slots hold guest addresses (guest.h); the decomp's 8-byte record pointer
 * moved +0x20C..+0x250 and the array slot. The record's parameter list (+0x10) and
 * texture list (+0x20) are guest addresses (model_data.h). The point array is a
 * 0x24-byte arena_allocate_counted_flagged_list0 block. The task's slot 0 is at host +0x28 (task.h), as is the
 * map task's (minimap_active_task) whose actor goes to minimap_point_from_world; minimap_point_from_world is declared
 * and called in its definition's parameter order (the decomp's put the floats before
 * the actor, which only matched on ABIs that pass floats and integers in separate
 * registers).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0/0xFE binds the textures, allocates the three-point ring and sets the blink
 * level and step. State 1, while the player and the map task exist and the map is
 * shown, records the player's position into the ring when the pad flag 0x200 is set
 * (player_action_class clear), draws each recorded point on the map (route_object_draw_with_textures, projected by
 * minimap_point_from_world with parameter 14) and bounces the blink level between 0.3 and its
 * maximum. State 0xFF frees the ring, releases the textures and the task.
 *
 * map_trail_task: the map trail task.
 * Game: the three blinking dots on the field minimap where the player last pressed
 *   the map-mark button.
 * In: state, the task (route actor at +0x24).
 * Out: nothing.
 * Side effects: as above. With --widescreen the dots are drawn at the wide frame's
 *   right side with the minimap (skies_widescreen_pin; port only, off by default).
 * Confirmed: read from code; the minimap's pin, docs/widescreen.md "Edge pinning".
 */

/* The definition's parameter order (retail evaluates the floats before the state). */

void map_trail_task(State *state)
{
    Route *route = state->route_24;
    f32 time;
    f32 scale;
    f32 base;
    f32 value1;
    f32 value2;
    s32 i;
    Vec3f *points;

    switch (state->status_19) {
    case 0:
    case 0xFE:
        if (MAP_TRAIL_TASK_CONTAINER(route)->resource != 0) {
            texture_cache_register_list(HOST(MAP_TRAIL_TASK_CONTAINER(route)->resource));
        }
        route->count_20C = 0;
        route->index_210 = 0;
        route->points_25C = GUEST(arena_allocate_counted_flagged_list0(1, 0x24));
        route->value_24C = 1.0f;
        route->value_250 = -0.05f;
        state->status_19 = 1;
        /* fall through */

    case 1:
        if (player_actor == 0 || minimap_active_task == 0 ||
            (event_flag_bits.flags_88 & 0x40) != 0 || message_window_is_showing() == 1) {
            return;
        }
        points = (Vec3f *)HOST(route->points_25C);
        time = player_variant_camera_value();
        if ((pad_record_table[0]->pressed & 0x200) != 0 &&
            player_action_class() == 0) {
            points[route->index_210].x = player_actor->points[0].x;
            points[route->index_210].y = player_actor->points[0].y;
            points[route->index_210].z = player_actor->points[0].z;
            if (++route->index_210 >= 3) {
                route->index_210 = 0;
            }
            if (++route->count_20C > 3) {
                route->count_20C = 3;
            }
        }

        base = 2.0f;
        scale = 255.0f;
        for (i = 0; i < route->count_20C; points++, i++) {
            route->value_38 = points->x;
            route->value_3C = base + (time + points->y);
            route->value_40 = points->z;
            route_object_draw_with_textures(route);
            {
                TypeData *type_data = (TypeData *)HOST(MAP_TRAIL_TASK_CONTAINER(route)->type_data);
                s32 value = type_data->type > 13 ? type_data->value_38 : 0;
                minimap_point_from_world(value, minimap_active_task->value_24, &value2, &value1,
                            route->value_38, route->value_3C, route->value_40);
            }
            {
                u32 color = fn_8025A1A4(scale * route->value_24C);
                const int skies_pin = skies_widescreen_pin(SKIES_PIN_RIGHT); /* skies: --widescreen edge pin, with the minimap */

                screen_rect_draw_flat((color << 24) | 0x00FFFFFF,
                            (s16)(value2 - base), (s16)(value1 - base),
                            (s16)(base + value2), (s16)(base + value1),
                            0.55f);
                skies_widescreen_pin(skies_pin);
            }
        }

        route->value_24C = route->value_24C + route->value_250;
        if (route->value_24C < 0.3f) {
            route->value_24C = 0.3f;
            route->value_250 = -route->value_250;
        } else if (route->value_24C > 1.0f) {
            route->value_24C = 1.0f;
            route->value_250 = -route->value_250;
        }
        break;

    case 0xFF:
        arena_free_list0_clone(HOST(route->points_25C));
        if (MAP_TRAIL_TASK_CONTAINER(route)->resource != 0) {
            texture_cache_release_list(HOST(MAP_TRAIL_TASK_CONTAINER(route)->resource), 0);
        }
        route_task_release(state);
        break;
    default:
        break;
    }
}

/* --- 0x800E2D0C: turn a world position into minimap coordinates --- */

static inline s32 minimap_point_from_world_Add(s32 left, s32 right) {
    return left + right;
}

/*
 * minimap_point_from_world: turn a world position into minimap coordinates.
 *
 * Game: scales the position by the map record's divisor (parameter word 13) and adds the map's
 *   offsets (words 9 to 12); the mode picks which world axes give the map's x and y and their
 *   signs (0 x and z, 1 x and -y, 2 z and -y, 3 and 4 -z and -y).
 * In: mode, the map task's object, two outputs, the position.
 * Out: none.
 * Side effects: writes the outputs.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void minimap_point_from_world(s32 mode, MinimapPointFromWorldState *state, f32 *out_x,
                 f32 *out_y, f32 x, f32 y, f32 z) {
    s32 value;
    s32 previous;
    f32 normalized_y;
    f32 normalized_x;

    if (((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->type > 8) {
        value = ((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->value_24;
    } else {
        value = 0;
    }
    previous = value;
    value = minimap_point_from_world_Add((((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->type > 10
                                ? ((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->value_2C
                                : 0),
                           previous);
    normalized_x = (f32)value;

    if (((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->type > 9) {
        value = ((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->value_28;
    } else {
        value = 0;
    }
    previous = value;
    value = minimap_point_from_world_Add((((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->type > 11
                                ? ((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->value_30
                                : 0),
                           previous);
    normalized_y = (f32)value;

    if (mode == 0) {
        u32 divisor;

        if (((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->type > 12) {
            divisor = ((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->value_34;
        } else {
            divisor = 0;
        }
        *out_x = normalized_x + x / (f32)divisor;

        if (((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->type > 12) {
            divisor = ((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->value_34;
        } else {
            divisor = 0;
        }
        *out_y = normalized_y + z / (f32)divisor;
    } else if (mode == 1) {
        u32 divisor;

        if (((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->type > 12) {
            divisor = ((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->value_34;
        } else {
            divisor = 0;
        }
        *out_x = normalized_x + x / (f32)divisor;

        if (((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->type > 12) {
            divisor = ((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->value_34;
        } else {
            divisor = 0;
        }
        *out_y = normalized_y - y / (f32)divisor;
    } else if (mode == 2) {
        u32 divisor;

        if (((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->type > 12) {
            divisor = ((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->value_34;
        } else {
            divisor = 0;
        }
        *out_x = normalized_x + z / (f32)divisor;

        if (((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->type > 12) {
            divisor = ((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->value_34;
        } else {
            divisor = 0;
        }
        *out_y = normalized_y - y / (f32)divisor;
    } else if (mode == 3) {
        u32 divisor;

        if (((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->type > 12) {
            divisor = ((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->value_34;
        } else {
            divisor = 0;
        }
        *out_x = normalized_x - z / (f32)divisor;

        if (((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->type > 12) {
            divisor = ((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->value_34;
        } else {
            divisor = 0;
        }
        *out_y = normalized_y - y / (f32)divisor;
    } else if (mode == 4) {
        u32 divisor;

        if (((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->type > 12) {
            divisor = ((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->value_34;
        } else {
            divisor = 0;
        }
        *out_x = normalized_x - z / (f32)divisor;

        if (((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->type > 12) {
            divisor = ((MinimapPointFromWorldTypeData *)skies_host_address(((MinimapPointFromWorldContainer *)skies_host_address(state->container))->type_data))->value_34;
        } else {
            divisor = 0;
        }
        *out_y = normalized_y - y / (f32)divisor;
    }
}

/* --- 0x800E3058: draw the oriented map-position marker --- */

#define MAP_MARKER_DRAW_ORIENTED_CONTAINER(state) ((Container *)HOST((state)->container))

#define MAP_MARKER_DRAW_ORIENTED_TYPE_DATA(state) ((MapMarkerDrawOrientedTypeData *)HOST(MAP_MARKER_DRAW_ORIENTED_CONTAINER(state)->type_data))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its field record slot
 * (+0x1C8) is a guest address (guest.h), and so are the record's parameter list
 * (+0x10) and texture resource (+0x20) (model_data.h), all read through HOST().
 * The marker's frame table minimap_marker_frame is declared as the frame record it is, so the
 * retail data puts its halfwords in host order; the decomp's `u8[]` left them
 * big-endian, and the key 2 read as 0x200 bound a texture far past the 3-entry list.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Projects the player's position (player_actor) onto the map with minimap_point_from_world, takes
 * the record's optional offsets (parameter words 11/12), rotation (word 15) and
 * orientation mode (word 14), rotates the point, derives the marker's angle from the
 * player's heading (snapped to +-0x4000 by mode 1..4) and draws the record's texture
 * as a sprite (sprite_draw_record) at depth + offset.
 */

/* The marker's one-frame table, a sprite frame record (sprite.h's SpriteFrame): its
 * halfwords are scalars sprite_draw_record reads, the key at +0x10 included. */

/*
 * map_marker_draw_oriented: draw the minimap's position marker.
 * Game: the arrow on the field minimap that shows where the player is and faces.
 * In: state, the map task's actor; depth.
 * Out: nothing.
 * Side effects: draws the marker sprite as described above. With --widescreen it is
 *   drawn at the wide frame's right side with the minimap (skies_widescreen_pin; port
 *   only, off by default).
 * Confirmed: the opening replay's Arcwind Point at 4:3, 16:9 and 21:9;
 *   docs/widescreen.md "Edge pinning".
 */
void map_marker_draw_oriented(MapMarkerDrawOrientedState *state, f32 depth)
{
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_RIGHT); /* skies: --widescreen edge pin */
    Vec3f transformed;
    Vec3f position;
    MapMarkerDrawOrientedRenderCommand command;
    f32 x_offset;
    f32 z_offset;
    f32 output_x;
    f32 output_y;
    u32 rotation;

    rotation = MAP_MARKER_DRAW_ORIENTED_TYPE_DATA(state)->type > 13
                   ? MAP_MARKER_DRAW_ORIENTED_TYPE_DATA(state)->value_38
                   : 0;

    minimap_point_from_world(rotation, state, &position.x, &position.z, (*(FieldActor * *)&player_actor)->position.x,
                (*(FieldActor * *)&player_actor)->position.y, (*(FieldActor * *)&player_actor)->position.z);

    x_offset = 64.0f + (f32)(MAP_MARKER_DRAW_ORIENTED_TYPE_DATA(state)->type > 10
                                        ? MAP_MARKER_DRAW_ORIENTED_TYPE_DATA(state)->value_2C
                                        : 0);
    z_offset = 64.0f + (f32)(MAP_MARKER_DRAW_ORIENTED_TYPE_DATA(state)->type > 11
                                        ? MAP_MARKER_DRAW_ORIENTED_TYPE_DATA(state)->value_30
                                        : 0);
    position.x -= x_offset;
    position.y = 0.0f;
    position.z -= z_offset;

    if (MAP_MARKER_DRAW_ORIENTED_TYPE_DATA(state)->type > 14) {
        rotation = MAP_MARKER_DRAW_ORIENTED_TYPE_DATA(state)->value_3C;
    } else {
        rotation = 0;
    }

    {
        f32 matrix[4][4];

        render_matrix_set_identity(matrix);
        render_matrix_rotate_zyx(matrix, 0, (s32)(182.04445f * (f32)rotation), 0);
        render_matrix_transform_direction(matrix, &position, &transformed);
    }

    command.angle = 0x8000 - ((*(FieldActor * *)&player_actor)->angle_u32 & 0xFFFF);
    output_x = transformed.x + x_offset;
    output_y = transformed.z + z_offset;
    rotation = MAP_MARKER_DRAW_ORIENTED_TYPE_DATA(state)->type > 14
                   ? MAP_MARKER_DRAW_ORIENTED_TYPE_DATA(state)->value_3C
                   : 0;
    command.angle -= (s32)(182.04445f * (f32)rotation);
    command.angle &= 0xFFFF;

    if ((MAP_MARKER_DRAW_ORIENTED_TYPE_DATA(state)->type > 13 ? MAP_MARKER_DRAW_ORIENTED_TYPE_DATA(state)->value_38
                                                : 0) == 1) {
        if (command.angle < 0x8000) {
            command.angle = 0x4000;
        } else {
            command.angle = -0x4000;
        }
    } else if ((MAP_MARKER_DRAW_ORIENTED_TYPE_DATA(state)->type > 13
                    ? MAP_MARKER_DRAW_ORIENTED_TYPE_DATA(state)->value_38
                    : 0) == 2) {
        if (command.angle >= 0x4000 && command.angle <= 0xC000) {
            command.angle = 0x4000;
        } else {
            command.angle = -0x4000;
        }
    } else if ((MAP_MARKER_DRAW_ORIENTED_TYPE_DATA(state)->type > 13
                    ? MAP_MARKER_DRAW_ORIENTED_TYPE_DATA(state)->value_38
                    : 0) == 3) {
        if (command.angle < 0x8000) {
            command.angle = -0x4000;
        } else {
            command.angle = 0x4000;
        }
    } else if ((MAP_MARKER_DRAW_ORIENTED_TYPE_DATA(state)->type > 13
                    ? MAP_MARKER_DRAW_ORIENTED_TYPE_DATA(state)->value_38
                    : 0) == 4) {
        if (command.angle >= 0x4000 && command.angle <= 0xC000) {
            command.angle = -0x4000;
        } else {
            command.angle = 0x4000;
        }
    }

    command.resource = HOST(MAP_MARKER_DRAW_ORIENTED_CONTAINER(state)->resource);
    command.callback = minimap_marker_frame;
    command.scale_x = 1.0f;
    command.scale_y = 1.0f;
    command.x = output_x;
    command.y = output_y;

    sprite_draw_record(&command, 0, 0x21, screen_depth_map_range(-1.0799999f + depth));
    skies_widescreen_pin(skies_pin);
}

/* --- 0x800E340C: draw one layer of the field minimap --- */

/*
 * minimap_layer_draw: draw the field minimap.
 * Game: the minimap at the bottom right of the field (towns, dungeons), one of its two
 *   layers per call: the map texture as a 128x128 quad at the record's offset
 *   (parameter words 11/12).
 * In: state, the map task's actor; depth, added to the layer's depth; value, the
 *   texture slot (0 back, 1 front).
 * Out: nothing.
 * Side effects: binds the record's texture resource and draws the quad (sprite_rect_draw).
 *   With --widescreen it is drawn at the wide frame's right side
 *   (skies_widescreen_pin; port only, off by default).
 * Confirmed: the opening replay's Arcwind Point (frames 13010-15540) at 4:3, 16:9 and
 *   21:9; docs/widescreen.md "Edge pinning".
 */
void minimap_layer_draw(MinimapPointFromWorldState *state, f32 depth, s32 value) {
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_RIGHT); /* skies: --widescreen edge pin */
    f32 values[8];
    u32 x;
    u32 y;

    route_object_push_draw_context(state);
    render_texture_select_list(((void *)skies_host_address(((MinimapLayerDrawContainer *)skies_host_address(state->container))->resource)));
    sprite_rect_begin(1);
    sprite_rect_bind_texture_and_colour(value, -1);

    if (((MinimapLayerDrawTypeData *)skies_host_address(((MinimapLayerDrawContainer *)skies_host_address(state->container))->type_data))->type > 10) {
        x = ((MinimapLayerDrawTypeData *)skies_host_address(((MinimapLayerDrawContainer *)skies_host_address(state->container))->type_data))->value_2C;
    } else {
        x = 0;
    }
    values[0] = (f32)x;

    if (((MinimapLayerDrawTypeData *)skies_host_address(((MinimapLayerDrawContainer *)skies_host_address(state->container))->type_data))->type > 11) {
        y = ((MinimapLayerDrawTypeData *)skies_host_address(((MinimapLayerDrawContainer *)skies_host_address(state->container))->type_data))->value_30;
    } else {
        y = 0;
    }
    values[1] = (f32)y;

    values[2] = 128.0f + values[0];
    values[3] = 128.0f + values[1];
    values[4] = 0.0f;
    values[5] = 0.0f;
    values[6] = 1.0f;
    values[7] = 1.0f;

    sprite_rect_draw(values, screen_depth_map_range(-1.08f + depth));
    sprite_rect_empty_stub();
    draw_context_pop(0);
    skies_widescreen_pin(skies_pin);
}

/* --- 0x800E3540: empty stub --- */

/* Empty stub, called from ship_field_to_battle_transition_task state 3. */
/*
 * ship_battle_transition_hook_stub: empty stub.
 *
 * Game: does nothing; ship_field_to_battle_transition_task calls it in state 3.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void ship_battle_transition_hook_stub(void) {
}

/* --- 0x800E3544: clear the minimap's two shared words --- */

/* Clears ship_map_shown and the dirty flag minimap_dirty (set by minimap_destination_set);
   part of the field teardown field_mode_teardown. */
/*
 * minimap_clear_dirty_flags: clear the minimap's two shared words.
 *
 * Game: clears ship_map_shown and the dirty flag minimap_dirty (set by minimap_destination_set) when the field
 *   mode is torn down.
 * In: none.
 * Out: none.
 * Side effects: writes both.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void minimap_clear_dirty_flags(void) {
    ship_map_shown = 0;
    minimap_dirty = 0;
}

/* --- 0x800E3554: reset the field owner table --- */

/*
 * Departure from the decomp: minimap_slots
 * holds ten host pointers (config/retail_data.json lays it out at host size); the
 * decomp declares it `int[]`, so the stores would clear only its first half. It is
 * declared as pointers here.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009.
 *
 * See the comment above the function.
 */

/* Zeroes the 10-word block minimap_slots and the globals ship_map_shown,
   minimap_dirty and minimap_registered_count; called from route initialisation
   (field_mode_setup). */
void field_owner_table_reset(void) {
    void **cursor = minimap_slots;

    cursor[0] = 0;
    cursor[1] = 0;
    cursor[2] = 0;
    cursor[3] = 0;
    cursor[4] = 0;
    cursor[5] = 0;
    cursor[6] = 0;
    cursor[7] = 0;
    cursor[8] = 0;
    ship_map_shown = 0;
    minimap_dirty = 0;
    minimap_registered_count = 0;
    cursor[9] = 0;
}

/* --- 0x800E3594: drive the battle results screen --- */

/* Per-frame driver of the result screen (battle_results_layout layout, battle_results_step
   state machine) with its HRS_BEND.BIN resource; state battle_results_run_state, block
   battle_results_state. Sets battle_results_done once torn down. */
/*
 * battle_results_run_frame: drive the battle results screen.
 *
 * Game: state battle_results_run_state: 0 lays the screen out, loads /field/HRS_BEND.BIN and asks for the
 *   results music; 1 runs battle_results_step; 0xFF releases the file, stops the sound, frees the
 *   block and sets the done flag (battle_results_done). The global abort flag (reset_in_progress) goes
 *   straight to 0xFF.
 * In: none.
 * Out: none.
 * Side effects: loads and frees; writes the state and done flag.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void battle_results_run_frame(void) {
    /* Global abort flag: skip straight to teardown. */
    if (reset_in_progress == 1) {
        battle_results_run_state = 0xFF;
    }

    switch (battle_results_run_state) {
        case 0:
        case 0xFE:
            battle_results_layout();
            /* Load "/field/HRS_BEND.BIN"; +0x160C marks it loaded. */
            sprite_file_load_by_path(battle_results_state + 0x15F8, battle_results_sprite_path);
            *(s32*)(battle_results_state + 0x160C) = 1;
            battle_results_run_state = 1;
            music_stop_if_track(4);
            /* Queue a one-entry sound request. */
            battle_results_music_request = music_queue_request(0, 1, 0x12);
            break;
        case 1:
            battle_results_step();
            break;
        case 2:
            battle_results_run_state = 0xFF;
            break;
        /* Teardown. Retail reads +0x160C before the null test below. */
        case 0xFF:
            if (*(s32*)(battle_results_state + 0x160C) == 1) {
                sprite_file_release(battle_results_state + 0x15F8);
                *(s32*)(battle_results_state + 0x160C) = 0;
            }
            sound_request_stop_by_id(1);
            if (battle_results_state != 0) {
                arena_free_list0_clone(battle_results_state);
                battle_results_state = 0;
            }
            /* Done flag, returned by battle_results_run_and_poll. */
            battle_results_done = 1;
            break;
        default:
            battle_results_run_state = 0xFF;
            break;
    }
}

/* --- 0x800E36B0: allocate the battle results screen --- */

void* memset(void* ptr, s32 value, unsigned int size);

/* Allocates and zeroes the 0x1610-byte result screen block battle_results_state and
   resets its state and done flag (called by battle_results_begin). */
/*
 * battle_results_allocate: allocate the battle results screen.
 *
 * Game: allocates and zeroes the 0x1610-byte block (battle_results_state) and resets the driver state and
 *   done flag.
 * In: none.
 * Out: none.
 * Side effects: allocates.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void battle_results_allocate(void) {
    u8* state = arena_allocate_tracked(0x1610);

    battle_results_state = state;
    memset(state, 0, 0x1610);

    battle_results_done = 0;
    battle_results_run_state = 0;
    /* HRS_BEND.BIN loaded flag (already zero after the memset). */
    *(s32*)(battle_results_state + 0x160C) = 0;
}

/* --- 0x800E36F8: lay out the battle results screen --- */

/* Result-screen state; layouts shared with battle_results_step / level_up_flag_pending / battle_results_award_experience / level_up_queue_draw.
 * Field names are hypotheses from those units; widths/offsets follow retail accesses. */

static inline BattleResultsLayoutWidget *slot_widget(BattleResultsLayoutScreen *screen, int i_wide)
{ s16 i = (s16)i_wide; /* skies: narrowed on entry, as on PowerPC */
    return &screen->widgets_580[screen->slots_2C8[i].widgets_08[screen->slots_2C8[i].current_00]];
}

static inline s16 slot_current(BattleResultsLayoutScreen *screen, int i_wide)
{ s16 i = (s16)i_wide; /* skies: narrowed on entry, as on PowerPC */
    return screen->slots_2C8[i].current_00;
}

static inline BattleResultsLayoutWidget *get_widget(int index_wide)
{ s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    return &(*(BattleResultsLayoutScreen * *)&battle_results_state)->widgets_580[index];
}

static inline BattleResultsLayoutSlot *get_slot(int index_wide)
{ s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleResultsLayoutSlot *slot = &(*(BattleResultsLayoutScreen * *)&battle_results_state)->slots_2C8[index];

    return slot;
}

static inline BattleResultsLayoutSlot *get_entry(int index_wide)
{ s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleResultsLayoutSlot *entry = &(*(BattleResultsLayoutScreen * *)&battle_results_state)->entries_1080[index];

    return entry;
}

static inline void push_event(int type_wide, int value_wide)
{ s16 type = (s16)type_wide; s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 index = (*(BattleResultsLayoutScreen * *)&battle_results_state)->event_index_14F0;
    BattleResultsLayoutEvent *event;

    if (index < 0xE) {
        (*(BattleResultsLayoutScreen * *)&battle_results_state)->event_index_14F0 = index + 1;
    } else {
        (*(BattleResultsLayoutScreen * *)&battle_results_state)->event_index_14F0 = 0;
    }
    event = &(*(BattleResultsLayoutScreen * *)&battle_results_state)->events_1538[index];
    event->type_04 = type;
    event->value_06 = value;
    event->flags_08 = 0;
    event->flags_08 |= 1;
    event->value_0A = 0;
}

static inline void show_active_slots(void)
{
    BattleResultsLayoutWidget *widget;
    s32 channel;
    s16 delay;

    for (channel = 0; channel < (*(BattleResultsLayoutScreen * *)&battle_results_state)->count_0C; channel++) {
        if ((*(BattleResultsLayoutScreen * *)&battle_results_state)->status_1C0[channel].active_00 != 0) {
            s16 id;

            widget = slot_widget((*(BattleResultsLayoutScreen * *)&battle_results_state), channel);
            widget->x_04 = 320.0f;
            widget->y_08 = 0.0f;
            panel_record_start_two_axis(widget, 6, -1, 0.0f, 0.0f);
            delay = channel + 10;
            panel_record_set_animation_state(widget, 15, delay);
            (*(BattleResultsLayoutScreen * *)&battle_results_state)->slots_2C8[channel].shown_02[slot_current((*(BattleResultsLayoutScreen * *)&battle_results_state), channel)] = 1;
            id = channel + 16;
            push_event(6, id);
        } else {
            widget = slot_widget((*(BattleResultsLayoutScreen * *)&battle_results_state), channel);
            widget->x_04 = 320.0f;
            widget->y_08 = 0.0f;
            panel_record_start_two_axis(widget, 1, -1, 320.0f, 0.0f);
            panel_record_set_animation_state(widget, 15, 0);
        }
    }
}

/*
 * battle_results_layout: lay out the battle results screen.
 *
 * Game: resets the windows and their slides, fills the members' entries from the party and the
 *   battle's spoils, and awards the experience so the rows know what to show.
 * In: none.
 * Out: none.
 * Side effects: writes the block and the party's records.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void battle_results_layout(void)
{
    f32 defaults[22] = {
        -375.0f, -350.0f, -325.0f, -300.0f, -400.0f, -425.0f, -450.0f, -475.0f,
        -500.0f, -525.0f, -550.0f, -575.0f, -100.0f, -125.0f, -150.0f, -175.0f,
        -200.0f, -225.0f, -250.0f, -275.0f, -600.0f, -650.0f,
    };
    BattleResultsLayoutWidget *widget;
    BattleResultsLayoutSlot *slot;
    BattleResultsLayoutSlot *entry;
    BattleResultsLayoutConfig *config;
    BattleResultsLayoutRecord *record;
    BattleResultsLayoutStats *stats;
    BattleResultsLayoutGrowth *growth;
    BattleResultsLayoutStatus *status;
    s16 i;
    s16 j;
    s16 n;
    s16 delay;

    for (i = 0; i < 22; i++) {
        widget = get_widget(i);
        widget->x_04 = 0.0f;
        widget->y_08 = 0.0f;
        panel_record_start_two_axis(widget, 1, -1, 0.0f, 0.0f);
        panel_record_set_animation_state(widget, 15, 0);
        (*(BattleResultsLayoutScreen * *)&battle_results_state)->values_318[i] = defaults[i];
    }

    widget = &(*(BattleResultsLayoutScreen * *)&battle_results_state)->widgets_580[21];
    widget->x_04 = 0.0f;
    widget->y_08 = 120.0f;
    panel_record_start_two_axis(widget, 1, -1, 0.0f, 120.0f);
    panel_record_set_animation_state(widget, 15, 0);

    for (i = 0; i < 4; i++) {
        slot = get_slot(i);
        memset(slot, 0, sizeof(BattleResultsLayoutSlot));
        slot->widgets_08[slot->current_00] = i + 4;
        slot->kind_04[slot->current_00] = 1;
        slot->value_0C[slot->current_00] = (*(BattleResultsLayoutScreen * *)&battle_results_state)->values_318[i + 4];

        entry = get_entry(i);
        memset(entry, 0, sizeof(BattleResultsLayoutSlot));
        entry->widgets_08[0] = i + 12;
        entry->kind_04[0] = i;
        entry->value_0C[0] = (*(BattleResultsLayoutScreen * *)&battle_results_state)->values_318[i + 12];
        widget = &(*(BattleResultsLayoutScreen * *)&battle_results_state)->widgets_580[i + 12];
        widget->x_04 = -320.0f;
        widget->y_08 = 0.0f;
        panel_record_start_two_axis(widget, 1, -1, -320.0f, 0.0f);
        panel_record_set_animation_state(widget, 15, 0);

        entry->widgets_08[1] = i + 16;
        entry->kind_04[1] = i + 4;
        entry->value_0C[1] = (*(BattleResultsLayoutScreen * *)&battle_results_state)->values_318[i + 16];
        widget = &(*(BattleResultsLayoutScreen * *)&battle_results_state)->widgets_580[i + 16];
        widget->x_04 = -320.0f;
        widget->y_08 = 0.0f;
        panel_record_start_two_axis(widget, 1, -1, -320.0f, 0.0f);
        panel_record_set_animation_state(widget, 15, 0);

        for (j = 0; j < 36; j++) {
            (*(BattleResultsLayoutScreen * *)&battle_results_state)->status_1C0[i].list_1E[j] = -1;
        }
        (*(BattleResultsLayoutScreen * *)&battle_results_state)->status_1C0[i].active_00 = 1;
    }

    (*(BattleResultsLayoutScreen * *)&battle_results_state)->members_28[0].id_00 = -1;
    (*(BattleResultsLayoutScreen * *)&battle_results_state)->members_28[0].level_02 = 0;
    (*(BattleResultsLayoutScreen * *)&battle_results_state)->members_28[1].id_00 = -1;
    (*(BattleResultsLayoutScreen * *)&battle_results_state)->members_28[1].level_02 = 0;
    (*(BattleResultsLayoutScreen * *)&battle_results_state)->members_28[2].id_00 = -1;
    (*(BattleResultsLayoutScreen * *)&battle_results_state)->members_28[2].level_02 = 0;

    for (i = 0; i < 16; i++) {
        (*(BattleResultsLayoutScreen * *)&battle_results_state)->events_1538[i].type_04 = -1;
        (*(BattleResultsLayoutScreen * *)&battle_results_state)->links_14F6[i].target_00 = -1;
        (*(BattleResultsLayoutScreen * *)&battle_results_state)->links_14F6[i].value_02 = 0;
    }

    config = &battle_result;
    if (config->flags_18 & 1) {
        (*(BattleResultsLayoutScreen * *)&battle_results_state)->value_48 = 1;
    } else {
        (*(BattleResultsLayoutScreen * *)&battle_results_state)->value_48 = 0;
    }
    if (config->flags_18 & 2) {
        (*(BattleResultsLayoutScreen * *)&battle_results_state)->escaped_00 = 1;
    } else {
        (*(BattleResultsLayoutScreen * *)&battle_results_state)->escaped_00 = 0;
    }
    (*(BattleResultsLayoutScreen * *)&battle_results_state)->exp_10 = config->exp_00;
    (*(BattleResultsLayoutScreen * *)&battle_results_state)->gold_14 = config->gold_04;
    (*(BattleResultsLayoutScreen * *)&battle_results_state)->total_18 = config->total_08;
    (*(BattleResultsLayoutScreen * *)&battle_results_state)->shown_24 = 0;
    (*(BattleResultsLayoutScreen * *)&battle_results_state)->remaining_1C = (*(BattleResultsLayoutScreen * *)&battle_results_state)->exp_10;
    (*(BattleResultsLayoutScreen * *)&battle_results_state)->bonus_20 = (*(BattleResultsLayoutScreen * *)&battle_results_state)->gold_14;
    (*(BattleResultsLayoutScreen * *)&battle_results_state)->members_28[0].id_00 = config->members_0C[0].id_00;
    (*(BattleResultsLayoutScreen * *)&battle_results_state)->members_28[0].level_02 = config->members_0C[0].level_02;
    (*(BattleResultsLayoutScreen * *)&battle_results_state)->members_28[1].id_00 = config->members_0C[1].id_00;
    (*(BattleResultsLayoutScreen * *)&battle_results_state)->members_28[1].level_02 = config->members_0C[1].level_02;
    (*(BattleResultsLayoutScreen * *)&battle_results_state)->members_28[2].id_00 = config->members_0C[2].id_00;
    (*(BattleResultsLayoutScreen * *)&battle_results_state)->members_28[2].level_02 = config->members_0C[2].level_02;

    for (i = 0; i < 4; i++) {
        record = &config->records_20[i];
        stats = &(*(BattleResultsLayoutScreen * *)&battle_results_state)->stats_50[i];
        status = &(*(BattleResultsLayoutScreen * *)&battle_results_state)->status_1C0[i];
        stats->job_00 = record->job_00;
        if (stats->job_00 >= 0) {
            status->active_00 = record->active_01;
            (*(BattleResultsLayoutScreen * *)&battle_results_state)->count_0C++;
        }
    }

    for (i = 0; i < (*(BattleResultsLayoutScreen * *)&battle_results_state)->count_0C; i++) {
        record = &config->records_20[i];
        stats = &(*(BattleResultsLayoutScreen * *)&battle_results_state)->stats_50[i];
        growth = &(*(BattleResultsLayoutScreen * *)&battle_results_state)->growth_80[i];
        status = &(*(BattleResultsLayoutScreen * *)&battle_results_state)->status_1C0[i];
        stats->bonus_01 = record->bonus_03;
        stats->exp_04 = record->exp_04;
        if (stats->bonus_01 >= 99) {
            stats->next_08 = -1;
        } else {
            stats->next_08 = record->next_08;
        }
        if (status->active_00 != 0) {
            growth->progress_00[0] = record->progress_14[0];
            growth->progress_00[1] = record->progress_14[1];
            growth->progress_00[2] = record->progress_14[2];
            growth->progress_00[3] = record->progress_14[3];
            growth->progress_00[4] = record->progress_14[4];
            growth->progress_00[5] = record->progress_14[5];
            growth->count_24[0] = record->count_0C[0];
            growth->count_24[1] = record->count_0C[1];
            growth->count_24[2] = record->count_0C[2];
            growth->count_24[3] = record->count_0C[3];
            growth->count_24[4] = record->count_0C[4];
            growth->count_24[5] = record->count_0C[5];
            switch (record->type_02) {
            case 0:
                for (j = 0; j < (*(BattleResultsLayoutScreen * *)&battle_results_state)->count_0C; j++) {
                    (*(BattleResultsLayoutScreen * *)&battle_results_state)->growth_80[j].step_18[0]++;
                }
                growth->step_18[0]++;
                break;
            case 1:
                for (j = 0; j < (*(BattleResultsLayoutScreen * *)&battle_results_state)->count_0C; j++) {
                    (*(BattleResultsLayoutScreen * *)&battle_results_state)->growth_80[j].step_18[1]++;
                }
                growth->step_18[1]++;
                break;
            case 2:
                for (j = 0; j < (*(BattleResultsLayoutScreen * *)&battle_results_state)->count_0C; j++) {
                    (*(BattleResultsLayoutScreen * *)&battle_results_state)->growth_80[j].step_18[2]++;
                }
                growth->step_18[2]++;
                break;
            case 3:
                for (j = 0; j < (*(BattleResultsLayoutScreen * *)&battle_results_state)->count_0C; j++) {
                    (*(BattleResultsLayoutScreen * *)&battle_results_state)->growth_80[j].step_18[3]++;
                }
                growth->step_18[3]++;
                break;
            case 4:
                for (j = 0; j < (*(BattleResultsLayoutScreen * *)&battle_results_state)->count_0C; j++) {
                    (*(BattleResultsLayoutScreen * *)&battle_results_state)->growth_80[j].step_18[4]++;
                }
                growth->step_18[4]++;
                break;
            case 5:
                for (j = 0; j < (*(BattleResultsLayoutScreen * *)&battle_results_state)->count_0C; j++) {
                    (*(BattleResultsLayoutScreen * *)&battle_results_state)->growth_80[j].step_18[5]++;
                }
                growth->step_18[5]++;
                break;
            }
            status->values_04[0] = record->values_2C[5];
            status->values_04[1] = record->values_2C[8];
            status->values_04[2] = record->values_2C[6];
            status->values_04[3] = record->values_2C[0];
            status->values_04[4] = record->values_2C[2];
            status->values_04[5] = record->values_2C[1];
            status->values_04[6] = record->values_2C[3];
            status->values_04[7] = record->values_2C[4];
            status->values_04[8] = record->values_2C[7];
            n = 0;
            for (j = 0; j < 36; j++) {
                if ((record->bits_3E[j / 8] >> (j % 8)) & 1) {
                    status->list_1E[n++] = j;
                }
            }
        } else {
            growth->step_18[0] = -1;
            growth->step_18[1] = -1;
            growth->step_18[2] = -1;
            growth->step_18[3] = -1;
            growth->step_18[4] = -1;
            growth->step_18[5] = -1;
        }
    }

    for (i = 0; i < (*(BattleResultsLayoutScreen * *)&battle_results_state)->count_0C; i++) {
        growth = &(*(BattleResultsLayoutScreen * *)&battle_results_state)->growth_80[i];
        if (growth->step_18[0] <= 0 || growth->progress_00[0] < 0) {
            growth->total_2A[0] = -1;
        } else {
            growth->total_2A[0] = 0;
        }
        if (growth->step_18[1] <= 0 || growth->progress_00[1] < 0) {
            growth->total_2A[1] = -1;
        } else {
            growth->total_2A[1] = 0;
        }
        if (growth->step_18[2] <= 0 || growth->progress_00[2] < 0) {
            growth->total_2A[2] = -1;
        } else {
            growth->total_2A[2] = 0;
        }
        if (growth->step_18[3] <= 0 || growth->progress_00[3] < 0) {
            growth->total_2A[3] = -1;
        } else {
            growth->total_2A[3] = 0;
        }
        if (growth->step_18[4] <= 0 || growth->progress_00[4] < 0) {
            growth->total_2A[4] = -1;
        } else {
            growth->total_2A[4] = 0;
        }
        if (growth->step_18[5] <= 0 || growth->progress_00[5] < 0) {
            growth->total_2A[5] = -1;
        } else {
            growth->total_2A[5] = 0;
        }
    }

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 8; j++) {
            if ((*(BattleResultsLayoutScreen * *)&battle_results_state)->status_1C0[i].values_04[j] != 0) {
                (*(BattleResultsLayoutScreen * *)&battle_results_state)->status_1C0[i].mode_02 = 7;
                break;
            }
        }
    }

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 36; j++) {
            if ((*(BattleResultsLayoutScreen * *)&battle_results_state)->status_1C0[i].list_1E[j] >= 0) {
                (*(BattleResultsLayoutScreen * *)&battle_results_state)->status_1C0[i].learned_17++;
            }
        }
    }

    widget = &(*(BattleResultsLayoutScreen * *)&battle_results_state)->widgets_580[20];
    widget->x_04 = 0.0f;
    widget->y_08 = -120.0f;
    panel_record_start_two_axis(widget, 8, -1, 0.0f, 0.0f);
    panel_record_set_animation_state(widget, 15, 10);
    push_event(6, 18);

    for (i = 0; i < (*(BattleResultsLayoutScreen * *)&battle_results_state)->count_0C; i++) {
        widget = get_widget(i);
        widget->x_04 = -320.0f;
        widget->y_08 = 0.0f;
        panel_record_start_two_axis(widget, 6, -1, 0.0f, 0.0f);
        delay = i + 10;
        panel_record_set_animation_state(widget, 15, delay);
        push_event(4, i + 16);
    }

    if ((*(BattleResultsLayoutScreen * *)&battle_results_state)->total_18 <= 0) {
        show_active_slots();
    } else {
        for (i = 0; i < (*(BattleResultsLayoutScreen * *)&battle_results_state)->count_0C; i++) {
            widget = slot_widget((*(BattleResultsLayoutScreen * *)&battle_results_state), i);
            widget->x_04 = 320.0f;
            widget->y_08 = 0.0f;
            panel_record_start_two_axis(widget, 1, -1, 320.0f, 0.0f);
            panel_record_set_animation_state(widget, 15, 0);
        }
    }

    (*(BattleResultsLayoutScreen * *)&battle_results_state)->timer_40 = 0;
    (*(BattleResultsLayoutScreen * *)&battle_results_state)->added_44 = 0;
    (*(BattleResultsLayoutScreen * *)&battle_results_state)->fade_4C = 0.0f;
}
