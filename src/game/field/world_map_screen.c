/*
 * world_map_screen: the world map screen.
 */

#include "guest.h"
#include "pad_record.h"
#include "field_actor.h"
#include "worldmap_screen_state.h"
#include "worldmap_screen_model.h"
#include "sprite.h"
#include "sprite_line_record.h"
#include "route_curve_key.h"

extern const char *skies_language_text_at(unsigned int address, const char *us);
extern void skies_world_sun(float x, float y, float z);

typedef signed char s8;
typedef signed int s32;
typedef unsigned char u8;
typedef float f32;
typedef unsigned int u32;
typedef signed short s16;
typedef unsigned int skies_size_t;
typedef unsigned short u16;

typedef struct CameraOwner {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
} CameraOwner;

typedef struct ResourceHolder {
    u8 pad_00[0x20];
    GuestPtr resource_20;
} ResourceHolder;

typedef struct ResourceOwner {
    u8 pad_00[4];
    GuestPtr holder_04; /* ResourceHolder[] */
} ResourceOwner;

typedef struct WorldmapScreenStateCreateCameraOwner {
    unsigned char pad_00[0x19];
    unsigned char active_19;
    unsigned char pad_1a[0x0A];
    void *state_24;
} WorldmapScreenStateCreateCameraOwner;

typedef struct WorldmapScreenDrawTween {
    u8 pad_00[0x34];
} WorldmapScreenDrawTween;

typedef struct WorldmapScreenDrawFade {
    WorldmapScreenDrawTween tween_00;
    f32 alpha_34;
    u8 pad_38[0xC];
    s32 count_44;
    u8 pad_48[8];
} WorldmapScreenDrawFade;

typedef struct WorldmapScreenDrawMap {
    s32 route_00;
    u8 pad_004[8];
    s32 x_0C;
    s32 y_10;
    u8 pad_014[8];
    s32 index_1C;
    u8 pad_020[0xC];
    s16 mode_2C;
    u8 pad_02E[2];
    s32 selected_30;
    u8 pad_034[0xC28];
    WorldmapScreenDrawFade fades_C5C[5];
    u8 pad_DEC[4];
    GuestPtr tile_data_DF0;
    GuestPtr icon_data_DF4;
    GuestPtr fade_data_DF8;
} WorldmapScreenDrawMap;

typedef struct StageRecord {
    u16 map_00;
    u16 pad_02;
    const char *model_path_04;
} StageRecord;

typedef struct StageSlot {
    u16 map_00;
    u16 pad_02;
    GuestPtr model_path_04;
} StageSlot;

typedef struct WorldmapScreenInitCameraState {
    s32 mode_00;
    u8 pad_04[8];
    s32 current_x_0C;
    s32 current_y_10;
    s32 row_14;
    s32 zero_18;
    s32 cell_1C;
    s32 edge_flags_20;
    s32 adjusted_x_24;
    s32 adjusted_y_28;
    s16 status_2C;
    s16 status_2E;
    u8 pad_30[6];
    s16 cell_36;
    s16 stage_38;
    s16 category_3A;
    s32 raw_x_3C;
    s32 raw_y_40;
    StageSlot selected_44;
    f32 route_x_4C[5];
    f32 route_y_60[5];
    u8 pad_74[0x2A0];
    u8 active_314[29];
    u8 pad_331[3];
    RouteCurveKey points_334[29];
    u8 pad_41C[0x60];
    u8 map_47C[0x7E0];
} WorldmapScreenInitCameraState;

typedef struct RoutePoint {
    char pad0[0x14];
    float x;
    float y;
} RoutePoint;

typedef struct Map {
    u8 pad_00[0x38];
    signed short mode;
    u8 pad_3A[0x47C - 0x3A];
    u8 cells[][24][28];
} Map;

typedef struct WorldmapHotspotHitTestCamera {
    char pad_00[0x2C];
    s16 mode_2C;
    s16 hover_2E;
    char pad_30[0x2E4];
    u8 flags_314[0x20];
    RouteCurveKey points_334[0x1D];
} WorldmapHotspotHitTestCamera;

typedef struct MapScreenLocationLabelLabel {
    s16 cells;
    const char *text;
} MapScreenLocationLabelLabel;

typedef struct MapScreenLocationLabelMap {
    u8 pad_000[0x334];
    RouteCurveKey points_334[29];
    SpriteLineRecord box_41C;
    SpriteLineRecord line_44C;
    u8 pad_47C[0x8B4];
    f32 box_alpha_D30;
    u8 pad_D34[0x4C];
    f32 text_alpha_D80;
} MapScreenLocationLabelMap;

typedef struct RouteMarkerDrawCoordinatorObject {
    u8 pad_00[8];
    u32 count_08;
    f32 width_0C;
    f32 height_10;
    f32 x_14;
    f32 y_18;
} RouteMarkerDrawCoordinatorObject;

typedef struct RouteMarkerDrawCoordinatorState {
    s32 route_00;
    u8 pad_04[0x10];
    s32 count_14;
    u8 pad_18[8];
    s32 mode_20;
    s32 x_24;
    s32 y_28;
    u8 pad_2C[0xE];
    s16 shifted_3A;
    s32 x_3C;
    s32 y_40;
    u8 pad_44[0x2D0];
    s8 active_314[29];
    u8 pad_331[3];
    RouteCurveKey marks_334[29];
    u8 pad_41C[0x8C4];
    f32 scale_CE0;
    u8 pad_CE4[4];
    f32 offset_CE8;
    u8 pad_CEC[0x10C];
    GuestPtr table_DF8;
} RouteMarkerDrawCoordinatorState;

typedef struct MapScreenIconColumnDrawTable {
    s16 entries[17];
} MapScreenIconColumnDrawTable;

typedef struct MapScreenIconColumnDrawState {
    u8 pad_000[0x1C];
    s32 index_01C;
    u8 pad_020[0x14];
    s16 current_034;
    s16 previous_036;
    u8 pad_038[0xD64];
    WorldmapScreenDrawTween tween_D9C;
    f32 height_DD0;
    u8 pad_DD4[0x0C];
    s32 count_DE0;
    u8 pad_DE4[0x14];
    GuestPtr fade_data_DF8;
} MapScreenIconColumnDrawState;

typedef struct MarkerTable21 {
    s16 values[21];
} MarkerTable21;

typedef struct MarkerSlot {
    u8 index[4];
} MarkerSlot;

typedef struct RouteCameraMarkerGridDrawCameraState {
    u8 pad_000[0x74];
    MarkerSlot slots[12][14];
    u8 pad_314[0xAE4];
    GuestPtr resource_table;
} RouteCameraMarkerGridDrawCameraState;

typedef struct CameraManagerLevel1 {
    u8 pad_00[0x20];
    GuestPtr resource;
} CameraManagerLevel1;

typedef struct RenderContext {
    u32 words[10];
} RenderContext;

typedef struct TextObjectDrawChild {
    u8 pad_00[0x14];
    u32 mode_14;
} TextObjectDrawChild;

typedef struct TextObjectDrawObject {
    u8 pad_00[4];
    GuestPtr child_04; /* TextObjectDrawChild[] */
    u32 count_08;
    u8 pad_0C[8];
    f32 x_14;
    f32 y_18;
} TextObjectDrawObject;

typedef struct RouteRecord {
    f32 input_x;
    f32 input_y;
    f32 values[9];
} RouteRecord;

typedef struct RouteTable {
    u32 header;
    RouteRecord records[7];
} RouteTable;

typedef struct RouteData {
    u8 pad_00[0x10];
    unsigned int records_10 /* guest address: RouteTable * */;
} RouteData;

typedef struct RouteObject {
    u8 pad_00[0x1C8];
    unsigned int data_1C8 /* guest address: RouteData * */;
} RouteObject;

typedef struct RouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    RouteObject *route_24;
} RouteTask;

typedef struct RoutePointsMorphStepList {
    s32 count_00;
    RouteCurveKey points_04[1];
} RoutePointsMorphStepList;

typedef struct RoutePointsMorphStepObject {
    char pad_00[0x20C];
    s32 remaining_20C;
    char pad_210[0x4C];
    unsigned int shape_25C /* guest address: void * */;
    unsigned int current_260 /* guest address: RoutePointsMorphStepList * */;
    unsigned int target_264 /* guest address: RoutePointsMorphStepList * */;
} RoutePointsMorphStepObject;

_Static_assert(__builtin_offsetof(ResourceOwner, holder_04) == 0x04, "the model file's records word is +0x04 (model_data.h)");
_Static_assert(__builtin_offsetof(ResourceHolder, resource_20) == 0x20, "a record's texture list is +0x20 (model_data.h)");
_Static_assert(__builtin_offsetof(WorldmapScreenDrawMap, tile_data_DF0) == 0xDF0, "sprite resources at retail +0xDF0");
_Static_assert(sizeof(WorldmapScreenDrawMap) == 0xDFC, "the world map block is 0xDFC retail bytes");
_Static_assert(__builtin_offsetof(WorldmapScreenInitCameraState, selected_44.model_path_04) == 0x48, "stage model path at retail +0x48");
_Static_assert(__builtin_offsetof(WorldmapScreenInitCameraState, map_47C) == 0x47C, "map tiles at retail +0x47C");
_Static_assert(__builtin_offsetof(CameraManagerLevel1, resource) == 0x20, "a record's texture list is +0x20 (model_data.h)");
_Static_assert(__builtin_offsetof(TextObjectDrawObject, child_04) == 0x04, "a group's entry list is +0x04 (sprite.h)");
_Static_assert(__builtin_offsetof(TextObjectDrawObject, count_08) == 0x08, "a group's entry count is +0x08 (sprite.h)");
_Static_assert(__builtin_offsetof(TextObjectDrawObject, x_14) == 0x14, "a group's origin is +0x14 (sprite.h)");

extern const char worldmap_stage_model_path1[];
extern const char worldmap_stage_model_path2[];
extern const char worldmap_stage_model_path3[];
extern const char worldmap_stage_model_path4[];
extern const char worldmap_stage_model_path5[];
extern const char worldmap_stage_model_path6[];
extern const char worldmap_stage_model_path7[];
extern const char worldmap_stage_model_path8[];
extern const char worldmap_stage_model_path9[];
extern const char worldmap_stage_model_path10[];
extern const char worldmap_stage_model_path11[];
extern const char worldmap_stage_model_path12[];
extern const char worldmap_stage_model_path13[];
extern const char worldmap_stage_model_path14[];
extern const char worldmap_stage_model_path15[];
extern const char worldmap_stage_model_path16[];
extern const char worldmap_stage_model_path17[];
extern const MarkerTable21 worldmap_marker_sprite_indices;
extern const MapScreenIconColumnDrawTable worldmap_icon_rows;
extern const MapScreenIconColumnDrawTable worldmap_icon_columns;
extern const u8 lbl_802B2164[];
extern const char worldmap_screen_path[];
extern const char worldmap_screen_init_path[];
extern StageRecord worldmap_screen_stage_records[];
extern RouteCurveKey worldmap_screen_hotspot_points[3][29];
extern RouteCurveKey worldmap_screen_marker_positions[][29];
extern u8 worldmap_screen_cells_open[12][14];
extern RoutePoint camera_panel0_group0;
extern RoutePoint camera_panel0_group1;
extern RoutePoint camera_panel0_group2;
extern RoutePoint camera_panel0_group3;
extern RoutePoint camera_panel0_group4;
extern s8 script_byte_variables[];
extern u32 event_flag_bits[];
extern f32 worldmap_sprite_rotation;
extern s32 worldmap_screen_open;
extern void *worldmap_screen_map_file;
extern void *worldmap_screen_slot_model;
extern void *worldmap_screen_model;
extern WorldmapScreenState *worldmap_screen_state;
extern CameraOwner *worldmap_screen_node;
extern void *resource_slot0;
extern void *resource_slot1;
extern void *resource_slot2;
extern void *resource_slot3;
extern s32 player_ship_placed;
extern FieldActor *player_actor;
extern s32 screen_fading;
extern void *task_layer0;
extern s32 reset_in_progress;

extern void bytes_clear(void *destination, u32 size);
extern f32 world_wrapped_distance_falloff(s32 x, s32 y, f32 input_x, f32 input_y);
extern void route_task_release(RouteTask *task);
extern void draw_context_reapply_full(void);
extern void draw_context_pop(void *destination);
extern s32 draw_context_push(RenderContext *context);
extern void draw_context_init_default(RenderContext *context);
extern void fade_start_from_black(f32 value);
extern void fade_start_to_black(f32 value);
extern void fade_set_black_now(void);
extern void *file_load_whole(const char *path);
extern void sprite_group_draw_quads_state2_default(TextObjectDrawObject *object, s32 state_flags, u32 mode, u32 flags, f32 value0, f32 value1, f32 value2, f32 value3);
extern void sprite_group_emit_menu_fourth(TextObjectDrawObject *object, s32 depth, u32 state_mode, f32 value0, f32 value1, f32 value2, f32 value3);
extern void sprite_group_emit_to_ring_logo(TextObjectDrawObject *object, s32 state_flags, u32 mode, f32 value0, f32 value1, f32 value2, f32 value3, f32 value4, f32 value5, void *resource);
extern void menu_sprite_model_release(void);
extern void menu_sprite_model_load(void);
extern void *sprite_file_find_group(void *table, s32 index);
extern void sprite_file_index(void *object, void *entry);
extern void sprite_fill_line(SpriteLineRecord *quad, u32 colour, f32 depth, f32 x0, f32 y0, f32 x1, f32 y1, f32 x2, f32 y2);
extern void sprite_fill_box(SpriteLineRecord *quad, u32 colour, f32 depth, f32 x, f32 y, f32 width, f32 height);
extern void sprite_draw_flat_shape(SpriteLineRecord *quad);
extern void sprite_group_draw_marker(SpriteGroup *object, f32 depth, f32 scale, f32 alpha);
extern void sprite_rect_empty_forward(void);
extern int sprite_select_loaded_texture_list(void *resource, int mode);
extern void sprite_group_draw_temporary(void *table, s16 field_04, s16 field_06, s32 draw_flags, s32 stretch, void *resources, f32 value_1, f32 value_2, f32 value_3, f32 value_4);
extern void sprite_group_forward_marker_draw(TextObjectDrawObject *object, s32 flags, u32 mode, u32 draw_flags, void *resource, f32 value0, f32 value1, f32 value2, f32 value3);
extern void stepped_values_advance_four(void *descriptor);
extern void stepped_values_start_four(void *record, u32 duration, s32 delay, f32 start_x, f32 start_y, f32 start_z, f32 start_w, f32 end_x, f32 end_y, f32 end_z, f32 end_w);
extern void stepped_values_start_one(void *record, u32 duration, s32 delay, f32 start, f32 end);
extern void scene_light_set_directional(s32 selector, f32 x, f32 y, f32 z, f32 rx, f32 ry, f32 rz);
extern void scene_light_set_colour(s32 selector, f32 x, f32 y, f32 z);
extern void *model_load_with_textures(void *value);
extern void route_path_fill_scales(void *shape, RouteCurveKey *points, s32 count);
extern void arena_free_list0_clone(void *value);
extern void *arena_allocate_tracked(u32 size);
extern void text_queue_at_position(s16 x, s16 y, const char *text);
extern void text_style_set_depth(f32 depth);
extern f32 text_style_get_depth(void);
extern void text_style_set_colour(s32 colour);
extern void text_colour_stack_pop(s32 amount);
extern void text_colour_stack_push(void);
extern void *archive_member_data(void *archive, s32 index);
extern void *archive_load_whole(const char *path);
extern WorldmapScreenStateCreateCameraOwner *task_create_after_parent(void *manager, void (*callback)(void));
extern void texture_cache_release_list(void *value, s32 mode);
extern void *texture_cache_register_list(void *value);
extern u32 fn_8025A1A4(f32 value);
extern void *memcpy(void *destination, const void *source, u32 size);
extern void *memset(void *destination, int value, skies_size_t size);

s32 worldmap_region_code_at_player(u8 *table);
s32 worldmap_cell_state_at(u8 *table, s32 route, f32 x, f32 y);
void worldmap_screen_task(void);
void worldmap_screen_state_create(void);
void worldmap_screen_draw(void);
s32 worldmap_cursor_move_by_stick(void);
void worldmap_screen_init(void);
void worldmap_points_copy(int mode_wide);
s32 worldmap_cell_state_masked_at(s32 route, f32 x, f32 y);
s32 worldmap_hotspot_hit_test(f32 x, f32 y);
void worldmap_hotspots_refresh(void);
void worldmap_grid_edges_build(void);
void map_screen_location_label(s32 index);
void route_marker_draw_coordinator(void);
s32 map_screen_icon_column_draw(void);
s32 route_camera_marker_grid_draw(void);
f32 text_object_draw(f32 x, f32 y, f32 left, f32 width, f32 height, int flags_wide, TextObjectDrawObject *object, u32 style, u32 mode);
void fld_lightch_task(RouteTask *task);
s32 route_points_morph_step(RoutePointsMorphStepObject *object);

/* --- 0x800ED8C4: region code of the map cell the player is in --- */

/*
 * worldmap_region_code_at_player: region code of the map cell the player is in.
 *
 * Game: turns the player's world x and z into map coordinates for the map mode (three scales),
 *   looks the cell up and translates it through a table of 15 codes.
 * In: the cell table.
 * Out: the code, or -1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 worldmap_region_code_at_player(u8 *table)
{
    s8 codes[15] = {0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x41, 0x42, 0x43,
                    0x44, 0x45, 0x46, 0x47, 0x4A, 0x49, 0x48};
    s32 mode = script_byte_variables[0x30];
    f32 z;
    f32 x;
    f32 x_origin;
    f32 z_origin;
    f32 adjusted;
    f32 scale;
    s32 x_index;
    s32 z_index;
    s32 result;

    switch (mode) {
    case 0:
        scale = 18.0f;
        x_origin = 228.0f;
        z_origin = 372.0f;
        break;
    case 1:
        scale = 28.0f;
        x_origin = 292.0f;
        z_origin = 308.0f;
        break;
    case 2:
        scale = 37.0f;
        x_origin = 260.0f;
        z_origin = 308.0f;
        break;
    default:
        return -1;
    }

    z = player_actor->position.z;
    x = player_actor->position.x;
    adjusted = z;
    if (mode == 2 && z < -4800.0f && z > -7200.0f) {
        adjusted = 7200.0f + (7200.0f + z);
    }

    x_index = (s32)((x_origin - (x / scale - 16.0f)) - 8.0f);
    z_index = (s32)((z_origin - (adjusted / scale - 16.0f)) - 16.0f);

    if (mode == 2) {
        if (x_index < 0x24) {
            x_index = 0x24;
        } else if (x_index > 0x1E4) {
            x_index = 0x1E4;
        }
        if (z_index < 0x34) {
            z_index = 0x34;
        } else if (z_index > 0x1B4) {
            z_index = 0x1B4;
        }
    }

    result = worldmap_cell_state_at(table, mode, (f32)x_index, (f32)z_index);
    if (result < 0 || result >= 16) {
        return -1;
    }
    if (result == 15) {
        return codes[12];
    }
    return codes[result];
}

/* --- 0x800EDAA4: state of a world map cell --- */

/*
 * worldmap_cell_state_at: state of a world map cell.
 *
 * Game: indexes the 28 by 24 plane of the given map; 7 reads as 0 before story stage 14 and 11 as
 *   7 from it.
 * In: table, map, x, y.
 * Out: the state.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 worldmap_cell_state_at(u8 *table, s32 route, f32 x, f32 y)
{
    s32 x_index;
    s32 y_index;
    s32 offset;
    f32 delta;
    s32 value;

    if (x > 0.0f) {
        delta = x - 36.0f;
        x_index = (s32)(delta * 0.0625f);
    } else {
        x_index = 0;
    }

    if (y > 0.0f) {
        delta = y - 53.0f;
        y_index = (s32)(delta * 0.0625f);
    } else {
        y_index = 0;
    }

    if (x_index >= 0x1C) {
        x_index = 0x1B;
    }
    if (y_index >= 0x18) {
        y_index = 0x17;
    }

    offset = route * 0x2A0 + y_index * 0x1C;
    offset += x_index;
    value = table[offset];
    if (script_byte_variables[6] < 0x0E) {
        if (value == 7) {
            value = 0;
        }
    } else if (value == 0x0B) {
        value = 7;
    }

    return value;
}

/* --- 0x800EDB70: the world map screen task --- */

#define WORLDMAP_SCREEN_TASK_MODEL_TEXTURES(model) HOST(((ResourceHolder *)HOST(((ResourceOwner *)(model))->holder_04))->resource_20)

/*
 * Departure from the decomp: the world map
 * block worldmap_screen_state (0xDFC bytes, worldmap_screen_state_create) keeps its retail layout: its other
 * units read it at retail offsets (worldmap_screen_task by raw +0xD4C/+0xD9C), and worldmap_screen_state_create
 * allocates and clears 0xDFC bytes. So its pointer words, the stage model path (+0x48),
 * the archive (+0xDEC) and the three sprite resources (+0xDF0..+0xDF8), are guest
 * addresses (guest.h); the host views had moved them and the words after them, and put
 * +0xDF8 past the block. The stage model file worldmap_screen_model (model_load_with_textures) keeps its
 * retail layout with guest addresses too (model_data.h), so its records word (+0x04)
 * and the first record's texture list (+0x20) are read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * States 0/0xFE initialise the screen (worldmap_screen_init), start the fades, open the stage
 * model, load the map archive and its three sprite resources; states 1..4 run the
 * screen until the selection is made; 5/0xFF release everything and end the task.
 * While running it draws the screen (worldmap_screen_draw).
 */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/* A model file's header (model_data.h): the records at +0x04. */

/* The texture list of a model file's first record. */

void worldmap_screen_task(void)
{
    s16 update;
    s32 state;
    f32 value_20;
    f32 value_28;

    update = 0;
    state = worldmap_screen_node->state_19;

    switch (state) {
    case 0:
    case 0xFE:
        worldmap_screen_init();
        stepped_values_start_one(&worldmap_screen_state->fade, 0x2D, 0,
                    1.0f, 0.5f);
        worldmap_screen_state->fade |= 2;
        worldmap_screen_state->fade |= 4;
        value_20 = -2.0f;
        value_28 = 2.0f;
        stepped_values_start_four(&worldmap_screen_state->fade4_CAC, 0x1E, 0,
                    1.0f, value_20,
                    value_20, value_20,
                    0.75f, value_28,
                    value_28, value_28);
        worldmap_screen_state->fade4_CAC |= 2;
        worldmap_screen_state->fade4_CAC |= 4;
        stepped_values_start_one(&worldmap_screen_state->fade8_CFC, 1, 0,
                    0.0f, 0.0f);
        stepped_values_start_one((u8 *)worldmap_screen_state + 0xD4C, 1, 0,
                    0.0f, 0.0f);
        stepped_values_start_one((u8 *)worldmap_screen_state + 0xD9C, 1, 0,
                    0.0f, 0.0f);
        worldmap_screen_model = model_load_with_textures(HOST(worldmap_screen_state->resource));
        texture_cache_register_list(WORLDMAP_SCREEN_TASK_MODEL_TEXTURES(worldmap_screen_model));
        worldmap_screen_state->archive = GUEST(archive_load_whole(worldmap_screen_path));
        worldmap_screen_state->fade_data_DF0 = GUEST(arena_allocate_tracked(0x14));
        sprite_file_index(HOST(worldmap_screen_state->fade_data_DF0),
                    archive_member_data(HOST(worldmap_screen_state->archive), 0));
        worldmap_screen_state->fade_data_DF4 = GUEST(arena_allocate_tracked(0x14));
        sprite_file_index(HOST(worldmap_screen_state->fade_data_DF4),
                    archive_member_data(HOST(worldmap_screen_state->archive), 1));
        worldmap_screen_state->fade_data = GUEST(arena_allocate_tracked(0x14));
        sprite_file_index(HOST(worldmap_screen_state->fade_data),
                    archive_member_data(HOST(worldmap_screen_state->archive), 2));
        menu_sprite_model_load();
        fade_set_black_now();
        fade_start_from_black(20.0f);
        worldmap_screen_open = 1;
        worldmap_screen_node->state_19 = 1;
        break;
    case 1:
        update = 1;
        if (screen_fading == 1) {
            break;
        }
        worldmap_screen_node->state_19 = 2;
        break;
    case 2:
        update = 1;
        if (worldmap_cursor_move_by_stick() == -1) {
            break;
        }
        worldmap_screen_node->state_19 = 3;
        break;
    case 3:
        update = 1;
        fade_start_to_black(20.0f);
        worldmap_screen_node->state_19 = 4;
        break;
    case 4:
        update = 1;
        if (screen_fading == 1) {
            break;
        }
        worldmap_screen_node->state_19 = 5;
        break;
    case 5:
    case 0xFF:
        if (worldmap_screen_state->fade_data_DF0 != 0) {
            arena_free_list0_clone(HOST(worldmap_screen_state->fade_data_DF0));
            worldmap_screen_state->fade_data_DF0 = 0;
        }
        if (worldmap_screen_state->fade_data_DF4 != 0) {
            arena_free_list0_clone(HOST(worldmap_screen_state->fade_data_DF4));
            worldmap_screen_state->fade_data_DF4 = 0;
        }
        if (worldmap_screen_state->fade_data != 0) {
            arena_free_list0_clone(HOST(worldmap_screen_state->fade_data));
            worldmap_screen_state->fade_data = 0;
        }
        if (worldmap_screen_state->archive != 0) {
            arena_free_list0_clone(HOST(worldmap_screen_state->archive));
            worldmap_screen_state->archive = 0;
        }
        if (worldmap_screen_model != 0) {
            texture_cache_release_list(WORLDMAP_SCREEN_TASK_MODEL_TEXTURES(worldmap_screen_model), 1);
            arena_free_list0_clone(worldmap_screen_model);
            worldmap_screen_model = 0;
        }
        if (worldmap_screen_slot_model != 0) {
            worldmap_screen_slot_model = 0;
        }
        ((void (*)(s16))worldmap_points_copy)(1);
        menu_sprite_model_release();
        worldmap_screen_open = 0;
        worldmap_screen_node->flags_18 |= 0x40;
        worldmap_screen_node = 0;
        break;
    default:
        break;
    }

    if (reset_in_progress != 1 && update == 1) {
        worldmap_screen_draw();
    }
}

/* --- 0x800EDF38: create the world map screen's task and state --- */

/*
 * Departure from the decomp: the model
 * file pointer worldmap_screen_model (worldmap_screen_task, read by text_object_draw) is declared a pointer,
 * where the decomp declared it `int`: its store of 0 cleared only the low 4 of the
 * pointer's 8 host bytes, leaving a stale file's high half non-null.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Creates the task (task_create_after_parent, callback worldmap_screen_task) under task_layer0, gives it a
 * cleared 0xDFC-byte state in slot 0, clears its state byte, publishes the state in
 * worldmap_screen_state and clears worldmap_screen_model.
 */

/*
 * worldmap_screen_state_create: create the world map screen's task and state.
 *
 * Game: creates the task and its zeroed 0xDFC-byte state (worldmap_screen_state).
 * In: none.
 * Out: none.
 * Side effects: allocates.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void worldmap_screen_state_create(void) {
    (*(WorldmapScreenStateCreateCameraOwner * *)&worldmap_screen_node) = task_create_after_parent(task_layer0, worldmap_screen_task);
    (*(WorldmapScreenStateCreateCameraOwner * *)&worldmap_screen_node)->state_24 = ((void * (*)(skies_size_t))arena_allocate_tracked)(0xDFC);
    memset((*(WorldmapScreenStateCreateCameraOwner * *)&worldmap_screen_node)->state_24, 0, 0xDFC);
    (*(WorldmapScreenStateCreateCameraOwner * *)&worldmap_screen_node)->active_19 = 0;
    (*(void * *)&worldmap_screen_state) = (*(WorldmapScreenStateCreateCameraOwner * *)&worldmap_screen_node)->state_24;
    worldmap_screen_model = 0;
}

/* --- 0x800EDFA8: world-map screen draw pass --- */

/*
 * Departure from the decomp: the world map
 * block worldmap_screen_state (0xDFC bytes, worldmap_screen_state_create) keeps its retail layout: its other units
 * read it at retail offsets (worldmap_screen_task by raw +0xD4C/+0xD9C), and worldmap_screen_state_create
 * allocates and clears 0xDFC bytes. So its pointer words, the stage model path
 * (+0x48), the archive (+0xDEC) and the three sprite resources (+0xDF0..+0xDF8), are
 * guest addresses (guest.h); the host views had moved them and the words after them,
 * and put +0xDF8 past the block.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Resolves the hovered route, steps the five fade tweens, draws the tile grid from
 * sprite resource +0xDF0 and the frame, cursor and labels from +0xDF4/+0xDF8.
 */

/* Draws the 8x10 tile grid front to back, returning the depth after the last tile. */
static inline f32 worldmap_screen_draw_draw_tiles(f32 depth)
{
    s16 i;
    s16 j;
    void *object;

    for (i = 0; i < 8; i++) {
        for (j = 0; j < 10; j++) {
            object = sprite_file_find_group(HOST((*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->tile_data_DF0), 0);
            depth = ((f32 (*)(f32, f32, f32, f32, f32, u16, void *, u32, u32))text_object_draw)((f32)(j * 64), (f32)(i * 64), depth, 1.0f, 1.0f, 0xA000, object, 0, -1);
        }
    }
    return depth;
}

void worldmap_screen_draw(void)
{
    s16 i;
    void *object;
    s32 selected;
    f32 y;
    f32 x;
    f32 depth;
    f32 cursor_depth;
    f32 alpha;
    f32 box_alpha;
    f32 text_alpha;

    (*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->index_1C = worldmap_cell_state_masked_at((*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->route_00, (f32)(*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->x_0C, (f32)(*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->y_10);
    for (i = 0; i < 5; i++) {
        stepped_values_advance_four(&(*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->fades_C5C[i]);
    }
    depth = worldmap_screen_draw_draw_tiles(-10000.0f);
    object = sprite_file_find_group(HOST((*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->fade_data_DF8), 0);
    ((f32 (*)(f32, f32, f32, f32, f32, u16, void *, u32, u32))text_object_draw)(0.0f, 0.0f, -8000.0f, 1.0f, 1.0f, 0x2003, object, 0, -1);
    if (route_camera_marker_grid_draw() != 0) {
        object = sprite_file_find_group(HOST((*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->icon_data_DF4), 0);
        depth = ((f32 (*)(f32, f32, f32, f32, f32, u16, void *, u32, u32))text_object_draw)(0.0f, 0.0f, -4000.0f, 1.0f, 1.0f, 1, object, 0, -1);
        object = sprite_file_find_group(HOST((*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->fade_data_DF8), 1);
        ((f32 (*)(f32, f32, f32, f32, f32, u16, void *, u32, u32))text_object_draw)(0.0f, 0.0f, depth, 1.0f, 1.0f, 2, object, 0, -1);
        map_screen_icon_column_draw();
        object = sprite_file_find_group(HOST((*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->fade_data_DF8), 0x22);
        depth = ((f32 (*)(f32, f32, f32, f32, f32, u16, void *, u32, u32))text_object_draw)(0.0f, 0.0f, -2000.0f, 1.0f, 1.0f, 3, object, 2, -1);
        object = sprite_file_find_group(HOST((*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->icon_data_DF4), 1);
        ((f32 (*)(f32, f32, f32, f32, f32, u16, void *, u32, u32))text_object_draw)(0.0f, 0.0f, depth, 1.0f, 1.0f, 1, object, 0, -1);
        route_marker_draw_coordinator();
        selected = worldmap_hotspot_hit_test((f32)(*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->x_0C, (f32)(*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->y_10);
        if (selected != -1) {
            map_screen_location_label(selected);
            (*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->selected_30 = selected;
        } else if ((*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->fades_C5C[2].count_44 > 0) {
            map_screen_location_label((*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->selected_30);
        }
        x = (f32)((*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->x_0C - 0x23);
        y = (f32)((*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->y_10 - 0x1D);
        object = sprite_file_find_group(HOST((*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->fade_data_DF8), 0x26);
        cursor_depth = ((f32 (*)(f32, f32, f32, f32, f32, u16, void *, u32, u32))text_object_draw)(x, y, -100.0f, 1.0f, 1.0f, 0x8002, object, 0, -1);
        x += 15.0f;
        y += 9.0f;
        alpha = (*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->fades_C5C[0].alpha_34;
        object = sprite_file_find_group(HOST((*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->fade_data_DF8), 0x25);
        ((f32 (*)(f32, f32, f32, f32, f32, u16, void *, u32, u32))text_object_draw)(x, y, cursor_depth, 1.0f, alpha, 0x8002, object, 0, -1);
        box_alpha = (*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->fades_C5C[2].alpha_34;
        text_alpha = (*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->fades_C5C[3].alpha_34;
        switch ((*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->mode_2C) {
        case 1:
            stepped_values_start_one(&(*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->fades_C5C[2].tween_00, 6, 0, box_alpha, 0.7f);
            stepped_values_start_one(&(*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->fades_C5C[3].tween_00, 6, 0, text_alpha, 1.0f);
            (*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->mode_2C = 0;
            break;
        case 2:
            stepped_values_start_one(&(*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->fades_C5C[2].tween_00, 6, 0, box_alpha, 0.0f);
            stepped_values_start_one(&(*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->fades_C5C[3].tween_00, 6, 0, text_alpha, 0.0f);
            (*(WorldmapScreenDrawMap * *)&worldmap_screen_state)->mode_2C = 0;
            break;
        }
    }
}

/* --- 0x800EE450: move the world map cursor with the stick --- */

/*
 * worldmap_cursor_move_by_stick: move the world map cursor with the stick.
 *
 * Game: adds a sixteenth of each stick axis, clamped to the map (x 0x24 to 0x1E4, y 0x34 to
 *   0x1B4), unless one of three flags blocks input.
 * In: none.
 * Out: -1 after a move, 0 when blocked.
 * Side effects: writes the state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 worldmap_cursor_move_by_stick(void) {
    if ((pad_record_table[0]->pressed & 0x00001000) != 0 ||
        (pad_record_table[0]->pressed & 0x00000200) != 0 ||
        (pad_record_table[0]->pressed & 0x00000800) != 0) {
        return 0;
    }

    (*(WorldmapScreenState * *)&worldmap_screen_state)->offset_x_0C += pad_record_table[0]->stick_x / 0x10;
    (*(WorldmapScreenState * *)&worldmap_screen_state)->offset_y_10 += pad_record_table[0]->stick_y / 0x10;

    if ((*(WorldmapScreenState * *)&worldmap_screen_state)->offset_y_10 < 0x34) {
        (*(WorldmapScreenState * *)&worldmap_screen_state)->offset_y_10 = 0x34;
    } else if ((*(WorldmapScreenState * *)&worldmap_screen_state)->offset_y_10 > 0x1B4) {
        (*(WorldmapScreenState * *)&worldmap_screen_state)->offset_y_10 = 0x1B4;
    }

    if ((*(WorldmapScreenState * *)&worldmap_screen_state)->offset_x_0C < 0x24) {
        (*(WorldmapScreenState * *)&worldmap_screen_state)->offset_x_0C = 0x24;
    } else if ((*(WorldmapScreenState * *)&worldmap_screen_state)->offset_x_0C > 0x1E4) {
        (*(WorldmapScreenState * *)&worldmap_screen_state)->offset_x_0C = 0x1E4;
    }

    return -1;
}

/* --- 0x800EE51C: world map screen initialisation --- */

/*
 * Departure from the decomp: the world
 * map block worldmap_screen_state (0xDFC bytes, worldmap_screen_state_create) keeps its retail layout: its other
 * units read it at retail offsets (worldmap_screen_task by raw +0xD4C/+0xD9C), and worldmap_screen_state_create
 * allocates and clears 0xDFC bytes. So its pointer words, the stage model path
 * (+0x48), the archive (+0xDEC) and the three sprite resources (+0xDF0..+0xDF8), are
 * guest addresses (guest.h); the host views had moved them and the words after them,
 * and put +0xDF8 past the block.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Here the selected stage record (+0x44) is copied from the host table worldmap_screen_stage_records
 * with its model path as a guest address.
 *
 * Takes the stage from the scenario (script_byte_variables), selects its stage record and
 * category, sets the screen mode and cursor, and lays out the route points, markers
 * and map tiles for the chapter.
 */

/* StageRecord as the map block holds it, at retail layout. */

void worldmap_screen_init(void)
{
    u8 categories[17] = {
        0, 0, 0, 0, 0, 0, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1
    };
    s16 i;
    s16 j;
    s16 bit;
    s32 id;
    s32 mode;
    f32 anchor_x;
    f32 anchor_y;
    f32 scale;
    f32 original_y;
    f32 map_y;
    f32 map_x;

    (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->stage_38 = script_byte_variables[6];
    (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->selected_44.map_00 = worldmap_screen_stage_records[(*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->stage_38].map_00;
    (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->selected_44.pad_02 = worldmap_screen_stage_records[(*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->stage_38].pad_02;
    (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->selected_44.model_path_04 = GUEST(worldmap_screen_stage_records[(*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->stage_38].model_path_04);
    (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->category_3A = categories[(*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->stage_38];
    (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->zero_18 = 0;

    switch (script_byte_variables[0x30]) {
    case 1:
        (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->mode_00 = 2;
        break;
    case 2:
        (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->mode_00 = 3;
        break;
    case 0:
    default:
        (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->mode_00 = 1;
        break;
    }

    worldmap_screen_map_file = file_load_whole(worldmap_screen_init_path);
    memcpy((*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->map_47C, worldmap_screen_map_file, 0x7E0);
    arena_free_list0_clone(worldmap_screen_map_file);

    bit = 0;
    for (i = 11; i >= 0; i--) {
        j = 13;
        while (j >= 0) {
            id = bit + 0x520;
            worldmap_screen_cells_open[i][j] =
                (event_flag_bits[(u32)id >> 5] & (1U << (id & 31))) != 0;
            j--;
            bit++;
        }
    }

    ((void (*)(u16))worldmap_grid_edges_build)((u16)(*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->mode_00);

    worldmap_screen_slot_model = 0;
    if ((*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->category_3A == 0) {
        if (resource_slot0 != 0) {
            worldmap_screen_slot_model = resource_slot0;
        } else if (resource_slot1 != 0) {
            worldmap_screen_slot_model = resource_slot1;
        }
        if (worldmap_screen_slot_model == 0) {
            if (resource_slot2 != 0) {
                worldmap_screen_slot_model = resource_slot2;
            } else if (resource_slot3 != 0) {
                worldmap_screen_slot_model = resource_slot3;
            }
        }
    } else {
        if (resource_slot2 != 0) {
            worldmap_screen_slot_model = resource_slot2;
        } else if (resource_slot3 != 0) {
            worldmap_screen_slot_model = resource_slot3;
        }
        if (worldmap_screen_slot_model == 0) {
            if (resource_slot0 != 0) {
                worldmap_screen_slot_model = resource_slot0;
            } else if (resource_slot1 != 0) {
                worldmap_screen_slot_model = resource_slot1;
            }
        }
    }

    mode = (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->mode_00;
    switch (mode) {
    case 1:
        scale = 18.0f;
        anchor_x = 228.0f;
        anchor_y = 372.0f;
        break;
    case 2:
        scale = 28.0f;
        anchor_x = 292.0f;
        anchor_y = 308.0f;
        break;
    case 3:
        scale = 37.0f;
        anchor_x = 260.0f;
        anchor_y = 308.0f;
        break;
    }

    {
        s16 route;

        route = mode <= 0 ? 0 : (s16)(mode - 1);
        for (i = 0; i < 29; i++) {
            (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->points_334[i].frame =
                worldmap_screen_hotspot_points[route][i].frame + 36.0f;
            (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->points_334[i].value_04 =
                worldmap_screen_hotspot_points[route][i].value_04 + 52.0f;
        }
    }

    worldmap_hotspots_refresh();

    original_y = (*(FieldActor * *)&player_actor)->position.z;
    map_y = original_y;
    map_x = (*(FieldActor * *)&player_actor)->position.x;
    if ((*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->mode_00 == 3 &&
        original_y < -4800.0f && original_y > -7200.0f) {
        map_y = 7200.0f + (7200.0f + original_y);
    }

    (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->raw_x_3C =
        (s32)(anchor_x - (map_x / scale - 16.0f) - 8.0f);
    (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->raw_y_40 =
        (s32)(anchor_y - (map_y / scale - 16.0f) - 16.0f);

    if ((*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->mode_00 == 3) {
        if ((*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->raw_x_3C < 36) {
            (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->raw_x_3C = 36;
        } else if ((*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->raw_x_3C > 484) {
            (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->raw_x_3C = 484;
        }
        if ((*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->raw_y_40 < 52) {
            (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->raw_y_40 = 52;
        } else if ((*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->raw_y_40 > 436) {
            (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->raw_y_40 = 436;
        }
    }

    (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->edge_flags_20 = 0;
    (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->adjusted_x_24 = (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->raw_x_3C;
    (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->adjusted_y_28 = (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->raw_y_40;

    if ((*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->raw_x_3C < 36) {
        (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->adjusted_x_24 = 28;
        (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->edge_flags_20 |= 1;
    } else if ((*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->raw_x_3C > 484) {
        (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->adjusted_x_24 = 476;
        (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->edge_flags_20 |= 2;
    }
    if ((*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->raw_y_40 < 52) {
        (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->adjusted_y_28 = 44;
        (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->edge_flags_20 |= 4;
    } else if ((*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->raw_y_40 > 436) {
        (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->adjusted_y_28 = 428;
        (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->edge_flags_20 |= 8;
    }

    (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->row_14 = (s32)(
        1.0f +
        ((150.0f + (*(FieldActor * *)&player_actor)->position.y) - 0.1f) /
            30.0f);
    if ((*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->row_14 >= 10) {
        (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->row_14 = 10;
    }

    if ((*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->edge_flags_20 == 0) {
        (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->current_x_0C = (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->raw_x_3C;
        (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->current_y_10 = (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->raw_y_40;
    } else {
        (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->current_x_0C = 272;
        (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->current_y_10 = 228;
    }

    ((void (*)(s16))worldmap_points_copy)(0);
    (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->status_2C = 0;
    (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->status_2E = 0;
    (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->cell_1C = worldmap_cell_state_masked_at(
        (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->mode_00,
        (f32)(*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->current_x_0C,
        (f32)(*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->current_y_10);
    (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->cell_36 = (*(WorldmapScreenInitCameraState * *)&worldmap_screen_state)->cell_1C;
    worldmap_sprite_rotation = 0.0f;
}

/* --- 0x800EECA8: copy five map point positions to or from the screen state --- */

/* Mode 0: loads x/y of the five world-map point records into worldmap_screen_state's
   arrays x[5] (+0x4C) and y[5] (+0x60); any other mode stores them back. */
/*
 * worldmap_points_copy: copy five map point positions to or from the screen state.
 *
 * Game: mode 0 reads the x and y of five sprite records into the state; any other mode writes them
 *   back.
 * In: mode (16-bit).
 * Out: none.
 * Side effects: writes the state or the records.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void worldmap_points_copy(int mode_wide) { short mode = (short)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    if (mode == 0) {
        RoutePoint *p0 = &camera_panel0_group0;
        RoutePoint *p1 = &camera_panel0_group1;
        RoutePoint *p2 = &camera_panel0_group2;
        RoutePoint *p3 = &camera_panel0_group3;
        RoutePoint *p4 = &camera_panel0_group4;

        (*(WorldmapScreenState * *)&worldmap_screen_state)->route_x[0] = p0->x;
        (*(WorldmapScreenState * *)&worldmap_screen_state)->route_y[0] = p0->y;
        *(float *)((char *)(*(WorldmapScreenState * *)&worldmap_screen_state) + 0x50) = p1->x;
        *(float *)((char *)(*(WorldmapScreenState * *)&worldmap_screen_state) + 0x64) = p1->y;
        *(float *)((char *)(*(WorldmapScreenState * *)&worldmap_screen_state) + 0x54) = p2->x;
        *(float *)((char *)(*(WorldmapScreenState * *)&worldmap_screen_state) + 0x68) = p2->y;
        *(float *)((char *)(*(WorldmapScreenState * *)&worldmap_screen_state) + 0x58) = p3->x;
        *(float *)((char *)(*(WorldmapScreenState * *)&worldmap_screen_state) + 0x6c) = p3->y;
        *(float *)((char *)(*(WorldmapScreenState * *)&worldmap_screen_state) + 0x5c) = p4->x;
        *(float *)((char *)(*(WorldmapScreenState * *)&worldmap_screen_state) + 0x70) = p4->y;
    } else {
        RoutePoint *p0 = &camera_panel0_group0;
        RoutePoint *p1 = &camera_panel0_group1;
        RoutePoint *p2 = &camera_panel0_group2;
        RoutePoint *p3 = &camera_panel0_group3;
        RoutePoint *p4 = &camera_panel0_group4;

        p0->x = (*(WorldmapScreenState * *)&worldmap_screen_state)->route_x[0];
        p0->y = (*(WorldmapScreenState * *)&worldmap_screen_state)->route_y[0];
        p1->x = *(float *)((char *)(*(WorldmapScreenState * *)&worldmap_screen_state) + 0x50);
        p1->y = *(float *)((char *)(*(WorldmapScreenState * *)&worldmap_screen_state) + 0x64);
        p2->x = *(float *)((char *)(*(WorldmapScreenState * *)&worldmap_screen_state) + 0x54);
        p2->y = *(float *)((char *)(*(WorldmapScreenState * *)&worldmap_screen_state) + 0x68);
        p3->x = *(float *)((char *)(*(WorldmapScreenState * *)&worldmap_screen_state) + 0x58);
        p3->y = *(float *)((char *)(*(WorldmapScreenState * *)&worldmap_screen_state) + 0x6c);
        p4->x = *(float *)((char *)(*(WorldmapScreenState * *)&worldmap_screen_state) + 0x5c);
        p4->y = *(float *)((char *)(*(WorldmapScreenState * *)&worldmap_screen_state) + 0x70);
    }
}

/* --- 0x800EEDD4: state of a world map cell, 12 where the map has none --- */

/*
 * worldmap_cell_state_masked_at: state of a world map cell, 12 where the map has none.
 *
 * Game: as worldmap_cell_state_at for the screen state's planes, after a 12 by 14 mask of which cells exist.
 * In: map, x, y.
 * Out: the state, or 12.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 worldmap_cell_state_masked_at(s32 route, f32 x, f32 y)
{
    s32 x_index;
    s32 y_index;
    f32 delta;
    s32 value;

    route = route <= 0 ? 0 : route - 1;
    if (x > 0.0f) {
        delta = x - 36.0f;
        x_index = (s32)(delta * 0.0625f);
    } else {
        x_index = 0;
    }

    if (y > 0.0f) {
        delta = y - 53.0f;
        y_index = (s32)(delta * 0.0625f);
    } else {
        y_index = 0;
    }

    if (x_index >= 0x1C) {
        x_index = 0x1B;
    }
    if (y_index >= 0x18) {
        y_index = 0x17;
    }

    if (worldmap_screen_cells_open[y_index / 2][x_index / 2] != 0) {
        value = (*(Map * *)&worldmap_screen_state)->cells[route][y_index][x_index];
        if ((*(Map * *)&worldmap_screen_state)->mode < 0x0E) {
            if (value == 7) {
                value = 0;
            }
        } else if (value == 0x0B) {
            value = 7;
        }
    } else {
        value = 12;
    }
    return value;
}

/* --- 0x800EEEEC: find the map hotspot under a point --- */

/*
 * worldmap_hotspot_hit_test: find the map hotspot under a point.
 *
 * Game: tests the point against the 32 by 32 boxes of the 29 hotspots that are enabled and keeps
 *   the hover state.
 * In: x, y.
 * Out: the hotspot, or -1.
 * Side effects: writes the hover state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 worldmap_hotspot_hit_test(f32 x, f32 y)
{
    s32 i;
    s32 state;
    f32 right;
    f32 bottom;
    f32 offset;
    f32 py;
    f32 px;
    f32 left;
    f32 top;

    left = x - 16.0f;
    top = y - 16.0f;
    right = 32.0f + left;
    bottom = 32.0f + top;
    offset = 8.0f;
    for (i = 0; i < 0x1D; i++) {
        px = (*(WorldmapHotspotHitTestCamera * *)&worldmap_screen_state)->points_334[i].frame;
        py = (*(WorldmapHotspotHitTestCamera * *)&worldmap_screen_state)->points_334[i].value_04;
        py -= offset;
        if (px > left && px < right && py > top && py < bottom) {
            state = (*(WorldmapHotspotHitTestCamera * *)&worldmap_screen_state)->flags_314[i];
            if (state == 1) {
                if ((*(WorldmapHotspotHitTestCamera * *)&worldmap_screen_state)->hover_2E != 0) {
                    return i;
                }
                (*(WorldmapHotspotHitTestCamera * *)&worldmap_screen_state)->hover_2E = 1;
                (*(WorldmapHotspotHitTestCamera * *)&worldmap_screen_state)->mode_2C = 1;
                return i;
            }
        }
    }
    if ((*(WorldmapHotspotHitTestCamera * *)&worldmap_screen_state)->hover_2E == 1) {
        (*(WorldmapHotspotHitTestCamera * *)&worldmap_screen_state)->hover_2E = 0;
        (*(WorldmapHotspotHitTestCamera * *)&worldmap_screen_state)->mode_2C = 2;
    }
    return -1;
}

/* --- 0x800EEFB0: work out which map hotspots are enabled --- */

/*
 * worldmap_hotspots_refresh: work out which map hotspots are enabled.
 *
 * Game: a hotspot is on when its flag (0x500 + index) is set and it has a place on the current
 *   page; a few are forced off by the story stage.
 * In: none.
 * Out: none.
 * Side effects: writes the state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void worldmap_hotspots_refresh(void)
{
    s32 page = (*(WorldmapScreenState * *)&worldmap_screen_state)->route;
    f32 (*pair)[2];
    s16 row;
    s32 i;
    u32 id;
    u32 enabled;

    row = page <= 0 ? 0 : (s16)(page - 1);
    pair = ((f32 (*)[0x1D][2])&worldmap_screen_hotspot_points)[row];
    for (i = 0; i < 0x1D; pair++, i++) {
        (*(WorldmapScreenState * *)&worldmap_screen_state)->flags_314[i] = 0;
        id = i + 0x500;
        enabled = event_flag_bits[id >> 5] & (1 << (id & 0x1F));
        enabled = enabled != 0;
        if (enabled) {
            if ((*pair)[0] >= 0.0f && (*pair)[1] >= 0.0f) {
                (*(WorldmapScreenState * *)&worldmap_screen_state)->flags_314[i] = 1;
                if ((*(WorldmapScreenState * *)&worldmap_screen_state)->stage_38 >= 0xF) {
                    if (i == 4) {
                        (*(WorldmapScreenState * *)&worldmap_screen_state)->flags_314[i] = 0;
                    }
                    if (i == 3) {
                        (*(WorldmapScreenState * *)&worldmap_screen_state)->flags_314[i] = 0;
                    }
                } else if (i == 0x1A) {
                    (*(WorldmapScreenState * *)&worldmap_screen_state)->flags_314[i] = 0;
                }
                if (i == 5 && (event_flag_bits[0xC] & 0x08000000)) {
                    (*(WorldmapScreenState * *)&worldmap_screen_state)->flags_314[i] = 0;
                }
            }
        }
    }
}

/* --- 0x800EF0D8: work out the border pieces of the map grid --- */

/* Pass 2: turn one cell's four accumulated neighbour flag bytes into edge kinds. */
static inline void decode_cell_edges(s32 row, s32 col)
{
    u8 fourth;
    u8 third;
    u8 second;
    u8 first;

    switch ((*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][0]) {
    case 1:
        first = 3;
        break;
    case 0x10:
        first = 4;
        break;
    case 0x11:
        if ((*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][1] == 1 && (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][2] == 0x10) {
            first = 2;
        } else if ((*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][1] == 1) {
            if ((*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][2] == 0x12) {
                first = 2;
            } else {
                first = 3;
            }
        } else if ((*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][2] == 0x10) {
            if ((*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][1] == 0x21) {
                first = 2;
            } else {
                first = 4;
            }
        } else {
            first = 5;
        }
        break;
    case 0xFF:
        first = 0;
        break;
    default:
        first = 1;
        break;
    }

    switch ((*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][1]) {
    case 1:
        second = 8;
        break;
    case 0x20:
        second = 9;
        break;
    case 0x21:
        if ((*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][0] == 1 && (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][3] == 0x20) {
            second = 7;
        } else if ((*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][0] == 1) {
            if ((*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][3] == 0x22) {
                second = 7;
            } else {
                second = 8;
            }
        } else if ((*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][3] == 0x20) {
            if ((*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][0] == 0x11) {
                second = 7;
            } else {
                second = 9;
            }
        } else {
            second = 10;
        }
        break;
    case 0xFF:
        second = 0;
        break;
    default:
        second = 6;
        break;
    }

    switch ((*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][2]) {
    case 2:
        third = 13;
        break;
    case 0x10:
        third = 14;
        break;
    case 0x12:
        if ((*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][0] == 0x10 && (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][3] == 2) {
            third = 12;
        } else if ((*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][3] == 2) {
            if ((*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][0] == 0x11) {
                third = 12;
            } else {
                third = 13;
            }
        } else if ((*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][0] == 0x10) {
            if ((*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][3] == 0x22) {
                third = 12;
            } else {
                third = 14;
            }
        } else {
            third = 15;
        }
        break;
    case 0xFF:
        third = 0;
        break;
    default:
        third = 11;
        break;
    }

    switch ((*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][3]) {
    case 2:
        fourth = 18;
        break;
    case 0x20:
        fourth = 19;
        break;
    case 0x22:
        if ((*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][2] == 2 && (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][1] == 0x20) {
            fourth = 17;
        } else if ((*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][2] == 2) {
            if ((*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][1] == 0x21) {
                fourth = 17;
            } else {
                fourth = 18;
            }
        } else if ((*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][1] == 0x20) {
            if ((*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][2] == 0x12) {
                fourth = 17;
            } else {
                fourth = 19;
            }
        } else {
            fourth = 20;
        }
        break;
    case 0xFF:
        fourth = 0;
        break;
    default:
        fourth = 16;
        break;
    }

    if ((*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][0] == 0x11 && (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][1] == 0x21 &&
        (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][2] == 0x12 && (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][3] == 0x22) {
        first = 2;
        second = 7;
        third = 12;
        fourth = 17;
    }
    (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][0] = first;
    (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][1] = second;
    (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][2] = third;
    (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][3] = fourth;
}

/*
 * worldmap_grid_edges_build: work out the border pieces of the map grid.
 *
 * Game: for the 12 by 14 grid marks each cell's four edges by whether its neighbours exist and
 *   decodes them into the pieces to draw.
 * In: none.
 * Out: none.
 * Side effects: writes the state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void worldmap_grid_edges_build(void)
{
    s32 row;
    s32 col;

    for (row = 0; row < 12; row++) {
        for (col = 0; col < 14; col++) {
            if (worldmap_screen_cells_open[row][col] != 0) {
                (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][0] = 0xFF;
                (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][1] = 0xFF;
                (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][2] = 0xFF;
                (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col][3] = 0xFF;
                if (col > 0) {
                    (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col - 1][1] |= 0x20;
                    (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col - 1][3] |= 0x20;
                    if (worldmap_screen_cells_open[row][col - 1] == 0) {
                        if (row > 0) {
                            if (worldmap_screen_cells_open[row - 1][col] != 0) {
                                (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row - 1][col - 1][3] |= 0x20;
                            } else {
                                (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row - 1][col - 1][3] |= 0x22;
                            }
                        }
                        if (row < 11) {
                            if (worldmap_screen_cells_open[row + 1][col] != 0) {
                                (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row + 1][col - 1][1] |= 0x20;
                            } else {
                                (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row + 1][col - 1][1] |= 0x21;
                            }
                        }
                    }
                }
                if (col < 13) {
                    (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col + 1][0] |= 0x10;
                    (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row][col + 1][2] |= 0x10;
                    if (worldmap_screen_cells_open[row][col + 1] == 0) {
                        if (row > 0) {
                            if (worldmap_screen_cells_open[row - 1][col] != 0) {
                                (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row - 1][col + 1][2] |= 0x10;
                            } else {
                                (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row - 1][col + 1][2] |= 0x12;
                            }
                        }
                        if (row < 11) {
                            if (worldmap_screen_cells_open[row + 1][col] != 0) {
                                (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row + 1][col + 1][0] |= 0x10;
                            } else {
                                (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row + 1][col + 1][0] |= 0x11;
                            }
                        }
                    }
                }
                if (row > 0) {
                    (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row - 1][col][2] |= 2;
                    (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row - 1][col][3] |= 2;
                }
                if (row < 11) {
                    (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row + 1][col][0] |= 1;
                    (*(WorldmapScreenState * *)&worldmap_screen_state)->edges[row + 1][col][1] |= 1;
                }
            }
        }
    }

    for (row = 0; row < 12; row++) {
        for (col = 0; col < 14; col++) {
            decode_cell_edges(row, col);
        }
    }
}

/* --- 0x800EF734: Map screen location name label --- */

/* skies: language. Where the US executable holds the 29 names. */
static const u32 location_text_addresses[29] = {
    0x802B1F04, 0x802B1F10, 0x802B1F20, 0x802B1F30, 0x802B1F40, 0x802B1F50, 0x802B1F50, 0x803498A8,
    0x802B1F60, 0x803498B0, 0x802B1F74, 0x803498B8, 0x803498C0, 0x802B1F80, 0x802B1F90, 0x802B1FA0,
    0x802B1FAC, 0x802B1FB8, 0x802B1FCC, 0x802B1FDC, 0x802B1FEC, 0x802B1FFC, 0x802B200C, 0x802B201C,
    0x802B202C, 0x802B203C, 0x802B2050, 0x802B2060, 0x802B206C,
};

/* skies: outside the function that draws them, for skies_worldmap_place_name. */
static const MapScreenLocationLabelLabel location_labels[29] = {
    { 6, "Pirate Isle" },
    { 7, "Shrine Island" },
    { 8, "Sailors' Island" },
    { 7, "Grand Fortress" },
    { 7, "Valuan Capital" },
    { 6, "Maw of Tartas" },
    { 6, "Maw of Tartas" },
    { 4, "Maramba" },
    { 8, "Temple of Pyrynn" },
    { 3, "Nasrad" },
    { 5, "Esparanza" },
    { 4, "Horteka" },
    { 3, "Rixis" },
    { 8, "Moon Stone Mtn." },
    { 7, "King's Hideout" },
    { 4, "Yafutoma" },
    { 6, "Mount Kazai" },
    { 8, "Ryu-kan's Island" },
    { 7, "Tenkou Island" },
    { 8, "Daccat's Island" },
    { 7, "Crescent Isle" },
    { 6, "Ruins of Ice" },
    { 7, "Gordo's Bistro" },
    { 7, "The Dark Rift" },
    { 7, "Dangral Island" },
    { 8, "Ilchymis' Island" },
    { 6, "Valuan Ruins" },
    { 5, "The Vortex" },
    { 8, "Hamachou Island" },
};

/* skies: the map's name for place `index` (0 to 28), in the language that plays: the second screen's
 * chart (src/features/companion/companion_book.c). */
const char *skies_worldmap_place_name(int index);
const char *skies_worldmap_place_name(int index)
{
    return skies_language_text_at(location_text_addresses[index], location_labels[index].text);
}

/* skies: what the US disc's map calls the place, whatever the disc's language. */
const char *skies_worldmap_place_english(int index);
const char *skies_worldmap_place_english(int index)
{
    return location_labels[index].text;
}

void map_screen_location_label(s32 index)
{
    const MapScreenLocationLabelLabel *labels = location_labels; /* skies: the table above */
    MapScreenLocationLabelMap *map;
    s16 text_x;
    s16 text_y;
    s16 left;
    s16 width;
    u32 colour;
    s16 x;
    s16 y;
    u16 right;
    f32 depth;
    f32 saved_depth;

    if (index < 29) {
        map = (*(MapScreenLocationLabelMap * *)&worldmap_screen_state);
        depth = -500.0f;
        colour = (fn_8025A1A4(255.0f * map->box_alpha_D30) << 24) | 0xFFFFFF;
        right = 0;
        if (map->points_334[index].frame > 256.0f) {
            right = 1;
            x = (s16)((map->points_334[index].frame - 128.0f) - 48.0f);
        } else {
            x = (s16)(48.0f + map->points_334[index].frame);
        }
        if (map->points_334[index].value_04 > 128.0f) {
            y = (s16)((map->points_334[index].value_04 - 28.0f) - 32.0f);
        } else {
            y = (s16)(32.0f + map->points_334[index].value_04);
        }
        if (labels[index].cells > 5) {
            if (right == 1) {
                left = x - (labels[index].cells - 5) * 24;
            } else {
                left = x;
            }
            text_x = left + 2;
            width = 128 + (labels[index].cells - 5) * 24;
        } else {
            left = x;
            width = 128;
            text_x = x + (5 - labels[index].cells) * 12 + 2;
        }
        text_y = y + 2;
        sprite_fill_box(&map->box_41C, colour, depth, (f32)left, (f32)y, (f32)width, 28.0f);
        depth += 0.5f;
        if (right) {
            sprite_fill_line(&(*(MapScreenLocationLabelMap * *)&worldmap_screen_state)->line_44C, colour, depth, 4.0f + (*(MapScreenLocationLabelMap * *)&worldmap_screen_state)->points_334[index].frame, (*(MapScreenLocationLabelMap * *)&worldmap_screen_state)->points_334[index].value_04, (f32)(left + width), (f32)y, (f32)(left + width), (f32)(y + 28));
        } else {
            sprite_fill_line(&(*(MapScreenLocationLabelMap * *)&worldmap_screen_state)->line_44C, colour, depth, 4.0f + (*(MapScreenLocationLabelMap * *)&worldmap_screen_state)->points_334[index].frame, (*(MapScreenLocationLabelMap * *)&worldmap_screen_state)->points_334[index].value_04, (f32)left, (f32)y, (f32)left, (f32)(y + 28));
        }
        depth += 10.0f;
        sprite_draw_flat_shape(&(*(MapScreenLocationLabelMap * *)&worldmap_screen_state)->box_41C);
        sprite_draw_flat_shape(&(*(MapScreenLocationLabelMap * *)&worldmap_screen_state)->line_44C);
        colour = (fn_8025A1A4(255.0f * (*(MapScreenLocationLabelMap * *)&worldmap_screen_state)->text_alpha_D80) << 24) | 0x100800;
        saved_depth = text_style_get_depth();
        text_colour_stack_push();
        text_style_set_depth(depth);
        text_style_set_colour(colour);
        text_queue_at_position(text_x, text_y, skies_language_text_at(location_text_addresses[index], labels[index].text)); /* skies: language */
        text_colour_stack_pop(1);
        text_style_set_depth(saved_depth);
    }
}

/* --- 0x800EFAF4: route-marker draw coordinator --- */

#define ROUTE_MARKER_DRAW_COORDINATOR_MODEL_TEXTURES(model) HOST(((ResourceHolder *)HOST((model)->holder_04))->resource_20)

/*
 * Departure from the decomp: the world
 * map block worldmap_screen_state (0xDFC bytes, worldmap_screen_state_create) keeps its retail layout: its other
 * units read it at retail offsets (worldmap_screen_task by raw +0xD4C/+0xD9C), and worldmap_screen_state_create
 * allocates and clears 0xDFC bytes. So its pointer words, the stage model path (+0x48),
 * the archive (+0xDEC) and the three sprite resources (+0xDF0..+0xDF8), are guest
 * addresses (guest.h); the host views had moved them and the words after them, and put
 * +0xDF8 past the block. The stage model file worldmap_screen_model (worldmap_screen_task) keeps its
 * retail layout with guest addresses too (model_data.h), so its records word (+0x04)
 * and the first record's texture list (+0x20) are read through HOST(); the decomp's
 * view read 8 bytes at host +0x08 and 4 at +0x20. The group and that texture list go to
 * sprite_group_draw_temporary as pointers, not s32 words.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Draws the field route map overlay: route markers and their labels, the extra
 * progress icons, the ship cursor, the direction indicator and five fixed frame
 * sprites, all from the sprite resource at +0xDF8.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/* A model file's header (model_data.h): the records at +0x04. */

/* The texture list of a model file's first record. */

/* Same ABI as the text_object_draw / sprite_group_draw_temporary definitions; this unit declares
   the float arguments in its own order (as worldmap_screen_draw does for text_object_draw). */

void route_marker_draw_coordinator(void)
{
    s16 marker_ids[40] = {
        68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87,
        88, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107,
    };
    s16 extra_ids[10] = { 42, 43, 44, 45, 46, 47, 48, 49, 50, 51 };
    f32 route_depth;
    f32 z;
    f32 depth;
    f32 total;
    f32 x;
    f32 y;
    f32 px;
    f32 py;
    u8 *marker;
    f32 cx;
    f32 cy;
    RouteMarkerDrawCoordinatorState *state;
    RouteMarkerDrawCoordinatorObject *object;
    s32 draw;
    s32 i;

    route_depth = -1000.0f;
    depth = -900.0f;
    for (i = 0; i < 29; i++) {
        state = (*(RouteMarkerDrawCoordinatorState * *)&worldmap_screen_state);
        if (state->active_314[i] == 1) {
            x = worldmap_screen_marker_positions[state->route_00 - 1][i].frame;
            y = worldmap_screen_marker_positions[state->route_00 - 1][i].value_04;
            route_depth = ((f32 (*)(f32, f32, f32, f32, f32, u16, void *, u32, u32))text_object_draw)(x, y, route_depth, 1.0f,
                                      1.0f, 0x8002, sprite_file_find_group(HOST(state->table_DF8), marker_ids[i]), 0, -1);
            x = (*(RouteMarkerDrawCoordinatorState * *)&worldmap_screen_state)->marks_334[i].frame;
            y = (*(RouteMarkerDrawCoordinatorState * *)&worldmap_screen_state)->marks_334[i].value_04 - 16.0f;
            depth = ((f32 (*)(f32, f32, f32, f32, f32, u16, void *, u32, u32))text_object_draw)(x, y, depth, 1.0f, 1.0f, 0x8002,
                                sprite_file_find_group(HOST((*(RouteMarkerDrawCoordinatorState * *)&worldmap_screen_state)->table_DF8), 0x27), 0, -1);
        }
    }

    total = depth;
    /* x and y keep the last active marker's position; with no active marker
       they are unassigned. */
    for (i = 0; i < (*(RouteMarkerDrawCoordinatorState * *)&worldmap_screen_state)->count_14; i++) {
        total = ((f32 (*)(f32, f32, f32, f32, f32, u16, void *, u32, u32))text_object_draw)(x, y, total, 1.0f, 1.0f, 2,
                            sprite_file_find_group(HOST((*(RouteMarkerDrawCoordinatorState * *)&worldmap_screen_state)->table_DF8), extra_ids[i]), 0, -1);
    }

    state = (*(RouteMarkerDrawCoordinatorState * *)&worldmap_screen_state);
    px = (f32)(state->x_3C - 16);
    py = (f32)(state->y_40 - 16) + state->offset_CE8;
    if (state->mode_20 == 0) {
        object = sprite_file_find_group(HOST(state->table_DF8), 0x34);
        worldmap_sprite_rotation = (f32)(0xFFFF - (*(FieldActor * *)&player_actor)->angle_u32 % 0xFFFF);
        object->x_14 = px - 12.0f;
        object->y_18 = py - 32.0f;
        sprite_group_draw_temporary(object, (s16)(object->width_0C / 2), (s16)object->height_10, 0, 0,
                    ROUTE_MARKER_DRAW_COORDINATOR_MODEL_TEXTURES((*(ResourceOwner * *)&worldmap_screen_model)), total, worldmap_sprite_rotation, 1.0f,
                    (*(RouteMarkerDrawCoordinatorState * *)&worldmap_screen_state)->scale_CE0);
        total += 0.05f * (f32)object->count_08;
        z = ((f32 (*)(f32, f32, f32, f32, f32, u16, void *, u32, u32))text_object_draw)(px, py, total, 1.0f, 1.0f, 0x8002, sprite_file_find_group(HOST((*(RouteMarkerDrawCoordinatorState * *)&worldmap_screen_state)->table_DF8), 0x43),
                        0, -1);
    } else {
        total = ((f32 (*)(f32, f32, f32, f32, f32, u16, void *, u32, u32))text_object_draw)(513.0f, 287.0f, total, 1.0f, 1.0f, 0x8002,
                            sprite_file_find_group(HOST(state->table_DF8), 0x43), 0, -1);
        z = ((f32 (*)(f32, f32, f32, f32, f32, u16, void *, u32, u32))text_object_draw)(px, py, total, 1.0f, 1.0f, 2, sprite_file_find_group(HOST((*(RouteMarkerDrawCoordinatorState * *)&worldmap_screen_state)->table_DF8), 0x28), 0,
                        -1);
    }

    state = (*(RouteMarkerDrawCoordinatorState * *)&worldmap_screen_state);
    draw = 1;
    switch (state->mode_20) {
    case 1:
        worldmap_sprite_rotation = 16384.0f;
        break;
    case 2:
        worldmap_sprite_rotation = 49152.0f;
        break;
    case 4:
        worldmap_sprite_rotation = 32768.0f;
        break;
    case 8:
        worldmap_sprite_rotation = 0.0f;
        break;
    case 5:
        worldmap_sprite_rotation = 24576.0f;
        break;
    case 9:
        worldmap_sprite_rotation = 8192.0f;
        break;
    case 6:
        worldmap_sprite_rotation = 40960.0f;
        break;
    case 10:
        worldmap_sprite_rotation = 57344.0f;
        break;
    default:
        draw = 0;
        break;
    }
    if (draw == 1) {
        z = ((f32 (*)(f32, f32, f32, f32, f32, u16, void *, u32, u32))text_object_draw)((f32)state->x_24, (f32)state->y_28, z, 1.0f, 1.0f,
                        0xC002, sprite_file_find_group(HOST(state->table_DF8), 0x23), 0, -1);
    }

    marker = ((u8 *)&camera_panel0_group0);
    cx = 500.0f;
    cy = 332.0f;
    if ((*(RouteMarkerDrawCoordinatorState * *)&worldmap_screen_state)->shifted_3A != 0) {
        cx += 8.0f;
        cy += 8.0f;
    }
    z = ((f32 (*)(f32, f32, f32, f32, f32, u16, void *, u32, u32))text_object_draw)(cx, cy, z, 1.0f, 1.0f, 0x8004, marker, 0, -1);
    marker = ((u8 *)&camera_panel0_group1);
    cx = 492.0f;
    cy = 324.0f;
    if ((*(RouteMarkerDrawCoordinatorState * *)&worldmap_screen_state)->shifted_3A != 0) {
        cx += 8.0f;
        cy += 8.0f;
    }
    z = ((f32 (*)(f32, f32, f32, f32, f32, u16, void *, u32, u32))text_object_draw)(cx, cy, z, 1.0f, 1.0f, 0x8004, marker, 0, -1);
    worldmap_sprite_rotation = (f32)(0xFFFF - (s32)(*(FieldActor * *)&player_actor)->angle_u32 % 0xFFFF);
    marker = ((u8 *)&camera_panel0_group2);
    cx = 548.0f;
    cy = 346.0f;
    if ((*(RouteMarkerDrawCoordinatorState * *)&worldmap_screen_state)->shifted_3A != 0) {
        cx += 8.0f;
        cy += 8.0f;
    }
    z = ((f32 (*)(f32, f32, f32, f32, f32, u16, void *, u32, u32))text_object_draw)(cx, cy, z, 1.0f, 1.0f, 0xC004, marker, 0, -1);
    marker = ((u8 *)&camera_panel0_group3);
    cx = 543.0f;
    cy = 340.0f;
    if ((*(RouteMarkerDrawCoordinatorState * *)&worldmap_screen_state)->shifted_3A != 0) {
        cx += 8.0f;
        cy += 8.0f;
    }
    z = ((f32 (*)(f32, f32, f32, f32, f32, u16, void *, u32, u32))text_object_draw)(cx, cy, z, 1.0f, 1.0f, 0xC004, marker, 0, -1);
    marker = ((u8 *)&camera_panel0_group4);
    cx = 547.0f;
    cy = 379.0f;
    if ((*(RouteMarkerDrawCoordinatorState * *)&worldmap_screen_state)->shifted_3A != 0) {
        cx += 8.0f;
        cy += 8.0f;
    }
    ((f32 (*)(f32, f32, f32, f32, f32, u16, void *, u32, u32))text_object_draw)(cx, cy, z, 1.0f, 1.0f, 0x8004, marker, 0, -1);
}

/* --- 0x800F0200: map screen icon column draw --- */

/*
 * Departure from the decomp: the world map
 * block worldmap_screen_state (0xDFC bytes, worldmap_screen_state_create) keeps its retail layout: its other units
 * read it at retail offsets (worldmap_screen_task by raw +0xD4C/+0xD9C), and worldmap_screen_state_create
 * allocates and clears 0xDFC bytes. So its pointer words, the stage model path
 * (+0x48), the archive (+0xDEC) and the three sprite resources (+0xDF0..+0xDF8), are
 * guest addresses (guest.h); the host views had moved them and the words after them,
 * and put +0xDF8 past the block.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Draws the icon column: three fixed icons, the selected row's icon with its slide
 * tween, the previous row's icon and the selected column marker, from the sprite
 * resource at +0xDF8.
 */

s32 map_screen_icon_column_draw(void)
{
    MapScreenIconColumnDrawTable rows;
    MapScreenIconColumnDrawTable columns;
    void *object;
    f32 left;

    rows = worldmap_icon_rows;
    columns = worldmap_icon_columns;
    object = sprite_file_find_group(HOST((*(MapScreenIconColumnDrawState * *)&worldmap_screen_state)->fade_data_DF8), 2);
    left = ((f32 (*)(f32, f32, f32, f32, f32, u16, void *, u32, u32))text_object_draw)(0.0f, 0.0f, -3000.0f, 1.0f, 1.0f, 2, object, 0, -1);
    object = sprite_file_find_group(HOST((*(MapScreenIconColumnDrawState * *)&worldmap_screen_state)->fade_data_DF8), 0x10);
    left = ((f32 (*)(f32, f32, f32, f32, f32, u16, void *, u32, u32))text_object_draw)(0.0f, 0.0f, left, 1.0f, 1.0f, 2, object, 0, -1);
    object = sprite_file_find_group(HOST((*(MapScreenIconColumnDrawState * *)&worldmap_screen_state)->fade_data_DF8), 0x11);
    left = ((f32 (*)(f32, f32, f32, f32, f32, u16, void *, u32, u32))text_object_draw)(0.0f, 0.0f, left, 1.0f, 1.0f, 2, object, 0, -1);
    if ((*(MapScreenIconColumnDrawState * *)&worldmap_screen_state)->index_01C < 0x10) {
        object = sprite_file_find_group(HOST((*(MapScreenIconColumnDrawState * *)&worldmap_screen_state)->fade_data_DF8), rows.entries[(*(MapScreenIconColumnDrawState * *)&worldmap_screen_state)->index_01C]);
        left = ((f32 (*)(f32, f32, f32, f32, f32, u16, void *, u32, u32))text_object_draw)(0.0f, 0.0f, left, 1.0f, 1.0f, 2, object, 0, -1);
        if ((*(MapScreenIconColumnDrawState * *)&worldmap_screen_state)->index_01C != (*(MapScreenIconColumnDrawState * *)&worldmap_screen_state)->previous_036) {
            (*(MapScreenIconColumnDrawState * *)&worldmap_screen_state)->current_034 = (*(MapScreenIconColumnDrawState * *)&worldmap_screen_state)->previous_036;
            (*(MapScreenIconColumnDrawState * *)&worldmap_screen_state)->previous_036 = (*(MapScreenIconColumnDrawState * *)&worldmap_screen_state)->index_01C;
            stepped_values_start_one(&(*(MapScreenIconColumnDrawState * *)&worldmap_screen_state)->tween_D9C, 10, 0, 1.0f, 0.0f);
        }
        if ((*(MapScreenIconColumnDrawState * *)&worldmap_screen_state)->count_DE0 > 0) {
            object = sprite_file_find_group(HOST((*(MapScreenIconColumnDrawState * *)&worldmap_screen_state)->fade_data_DF8), rows.entries[(*(MapScreenIconColumnDrawState * *)&worldmap_screen_state)->current_034]);
            left = ((f32 (*)(f32, f32, f32, f32, f32, u16, void *, u32, u32))text_object_draw)(0.0f, 0.0f, left, 1.0f, (*(MapScreenIconColumnDrawState * *)&worldmap_screen_state)->height_DD0, 2, object, 0, -1);
        }
    }
    if ((*(MapScreenIconColumnDrawState * *)&worldmap_screen_state)->index_01C < 0x10 && (*(MapScreenIconColumnDrawState * *)&worldmap_screen_state)->index_01C != 0xF) {
        object = sprite_file_find_group(HOST((*(MapScreenIconColumnDrawState * *)&worldmap_screen_state)->fade_data_DF8), columns.entries[(*(MapScreenIconColumnDrawState * *)&worldmap_screen_state)->index_01C]);
        ((f32 (*)(f32, f32, f32, f32, f32, u16, void *, u32, u32))text_object_draw)(0.0f, 0.0f, left, 1.0f, 1.0f, 2, object, 0, -1);
    }
    return -1;
}

/* --- 0x800F04C8: draw the route-camera marker grid --- */

/*
 * Departure from the decomp: the
 * world map block worldmap_screen_state (0xDFC bytes, worldmap_screen_state_create) keeps its retail layout: its
 * other units read it at retail offsets (worldmap_screen_task by raw +0xD4C/+0xD9C), and
 * worldmap_screen_state_create allocates and clears 0xDFC bytes. So its pointer words, the stage model
 * path (+0x48), the archive (+0xDEC) and the three sprite resources (+0xDF0..+0xDF8),
 * are guest addresses (guest.h); the host views had moved them and the words after
 * them, and put +0xDF8 past the block. The stage model file worldmap_screen_model (worldmap_screen_task)
 * keeps its retail layout with guest addresses too (model_data.h), so its records word
 * (+0x04) and the first record's texture list (+0x20) are read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Draws the 21 route markers of worldmap_marker_sprite_indices from the sprite resource at +0xDF8, by
 * each route's state.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/* A model file's header (model_data.h): the records at +0x04. */

s32 route_camera_marker_grid_draw(void) {
    RenderContext context;
    MarkerTable21 marker_indices = worldmap_marker_sprite_indices;
    s32 last;
    f32 depth = -6000.0f;
    int row;
    SpriteGroup *marker;

    draw_context_init_default(&context);
    draw_context_push(&context);
    last = sprite_select_loaded_texture_list(HOST(((CameraManagerLevel1 *)HOST((*(WorldmapScreenModel * *)&worldmap_screen_model)->level1_04))->resource), 1);
    if (last != 0) {
        for (row = 0; row < 12; row++) {
            int column;

            for (column = 0; column < 14; column++) {
                if ((*(RouteCameraMarkerGridDrawCameraState * *)&worldmap_screen_state)->slots[row][column].index[0] != 0) {
                    s16 index = marker_indices.values[(*(RouteCameraMarkerGridDrawCameraState * *)&worldmap_screen_state)->slots[row][column].index[0]];
                    marker = sprite_file_find_group(HOST((*(RouteCameraMarkerGridDrawCameraState * *)&worldmap_screen_state)->resource_table), index);
                    marker->origin_x_14 = (f32)(0x24 + (column * 0x20));
                    marker->origin_y_18 = (f32)(0x35 + (row * 0x20));
                    sprite_group_draw_marker(marker, depth, 1.0f, 1.0f);
                    depth += 0.05f * marker->count_08;
                }
                if ((*(RouteCameraMarkerGridDrawCameraState * *)&worldmap_screen_state)->slots[row][column].index[1] != 0) {
                    s16 index = marker_indices.values[(*(RouteCameraMarkerGridDrawCameraState * *)&worldmap_screen_state)->slots[row][column].index[1]];
                    marker = sprite_file_find_group(HOST((*(RouteCameraMarkerGridDrawCameraState * *)&worldmap_screen_state)->resource_table), index);
                    marker->origin_x_14 = (f32)(0x34 + (column * 0x20));
                    marker->origin_y_18 = (f32)(0x35 + (row * 0x20));
                    sprite_group_draw_marker(marker, depth, 1.0f, 1.0f);
                    depth += 0.05f * marker->count_08;
                }
                if ((*(RouteCameraMarkerGridDrawCameraState * *)&worldmap_screen_state)->slots[row][column].index[2] != 0) {
                    s16 index = marker_indices.values[(*(RouteCameraMarkerGridDrawCameraState * *)&worldmap_screen_state)->slots[row][column].index[2]];
                    marker = sprite_file_find_group(HOST((*(RouteCameraMarkerGridDrawCameraState * *)&worldmap_screen_state)->resource_table), index);
                    marker->origin_x_14 = (f32)(0x24 + (column * 0x20));
                    marker->origin_y_18 = (f32)(0x45 + (row * 0x20));
                    sprite_group_draw_marker(marker, depth, 1.0f, 1.0f);
                    depth += 0.05f * marker->count_08;
                }
                if ((*(RouteCameraMarkerGridDrawCameraState * *)&worldmap_screen_state)->slots[row][column].index[3] != 0) {
                    s16 index = marker_indices.values[(*(RouteCameraMarkerGridDrawCameraState * *)&worldmap_screen_state)->slots[row][column].index[3]];
                    marker = sprite_file_find_group(HOST((*(RouteCameraMarkerGridDrawCameraState * *)&worldmap_screen_state)->resource_table), index);
                    marker->origin_x_14 = (f32)(0x34 + (column * 0x20));
                    marker->origin_y_18 = (f32)(0x45 + (row * 0x20));
                    sprite_group_draw_marker(marker, depth, 1.0f, 1.0f);
                    depth += 0.05f * marker->count_08;
                }
            }
        }
        sprite_rect_empty_forward();
    }
    draw_context_pop(0);
    draw_context_reapply_full();
    return last;
}

/* --- 0x800F0860: draw a text object --- */

#define TEXT_OBJECT_DRAW_MODEL_TEXTURES(model) HOST(((ResourceHolder *)HOST((model)->holder_04))->resource_20)

#define FIRST_ENTRY(object) ((TextObjectDrawChild *)HOST((object)->child_04))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the model files
 * worldmap_screen_model (worldmap_screen_task) and worldmap_screen_slot_model (one of resource_slot_load_model's, chosen by
 * worldmap_screen_init) keep their retail layout with guest addresses (model_data.h), so their
 * records word (+0x04) and the first record's texture list (+0x20) are read through
 * HOST(); the decomp's view read 8 bytes at host +0x08 and +0x20. The object is a
 * sprite group in retail layout (sprite.h), so its entry list (+0x04) is a guest address
 * too, read through HOST(); the decomp's view read it as 8 bytes at host +0x08 and
 * moved the count and origin.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * With flag 0x8000 stores x, y as the group's origin; with a mode other than
 * 0xFFFFFFFF writes it into the first entry's colour word for the draw (restored
 * after). Draws by the flags' low byte: 0 sprite_group_draw_quads_state2_default, 1 sprite_group_emit_menu_fourth, 3 sprite_group_forward_marker_draw
 * with worldmap_screen_model's texture list, 4 sprite_group_emit_to_ring_logo with worldmap_screen_slot_model's when it is set,
 * otherwise sprite_group_emit_to_ring_logo with worldmap_screen_model's; the scale is worldmap_sprite_rotation with flag
 * 0x4000. Returns left + 0.05 * the entry count.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* A sprite group (sprite.h, SpriteGroup): the entry list at +0x04 is a guest address. */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/* A model file's header (model_data.h): the records at +0x04. */

/* The texture list of a model file's first record. */
/* The group's first entry. */

f32 text_object_draw(f32 x, f32 y, f32 left, f32 width, f32 height, int flags_wide,
                TextObjectDrawObject *object, u32 style, u32 mode)
{
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 saved;
    f32 scale;
    u32 inverted;

    saved = FIRST_ENTRY(object)->mode_14;
    if ((flags & 0x8000) != 0) {
        object->x_14 = x;
        object->y_18 = y;
    }
    if (mode != 0xFFFFFFFF) {
        FIRST_ENTRY(object)->mode_14 = mode;
    }
    if ((flags & 0x4000) != 0) {
        scale = worldmap_sprite_rotation;
    } else {
        scale = 0.0f;
    }
    inverted = ((flags >> 13) & 1) ^ 1;
    switch (flags & 0xFF) {
    case 0:
        sprite_group_draw_quads_state2_default(object, 0, style, inverted, left, scale, width, height);
        break;
    case 1:
        sprite_group_emit_menu_fourth(object, 0, style, left, scale, width, height);
        break;
    case 3:
        sprite_group_forward_marker_draw(object, 0, style, inverted, TEXT_OBJECT_DRAW_MODEL_TEXTURES((*(ResourceOwner * *)&worldmap_screen_model)),
                    left, scale, width, height);
        break;
    case 4:
        if ((*(ResourceOwner * *)&worldmap_screen_slot_model) != 0) {
            sprite_group_emit_to_ring_logo(object, 0, style, 1.0f, 1.0f, left, scale, width, height,
                        TEXT_OBJECT_DRAW_MODEL_TEXTURES((*(ResourceOwner * *)&worldmap_screen_slot_model)));
        }
        break;
    default:
        sprite_group_emit_to_ring_logo(object, 0, style, 1.0f, 1.0f, left, scale, width, height,
                    TEXT_OBJECT_DRAW_MODEL_TEXTURES((*(ResourceOwner * *)&worldmap_screen_model)));
        break;
    }
    FIRST_ENTRY(object)->mode_14 = saved;
    return left + 0.05f * (f32)object->count_08;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800F0A18: fldLightch: ambient tint and main light blended by region --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void fld_lightch_task(RouteTask *task) {
    RouteRecord *record;
    RouteData *data;
    RouteObject *route;
    FieldActor *globals = (*(FieldActor * *)&player_actor);
    RouteRecord work;
    f32 total;
    f32 weight;
    f32 input_x;
    f32 input_y;
    s32 i;
    s32 j;

    route = task->route_24;
    data = ((RouteData *)skies_host_address(route->data_1C8));
    record = ((RouteTable *)skies_host_address(data->records_10))->records;

    if (globals == 0) {
        return;
    }

    if (task->state_19 != 0xFF && player_ship_placed == 0) {
        return;
    }

    switch (task->state_19) {
    case 1:
        break;
    case 0:
        total = 0.0f;
        input_x = globals->position.x;
        input_y = globals->position.z;
        bytes_clear(&work, sizeof(work));

        for (i = 0; i < 7; i++) {
            weight = world_wrapped_distance_falloff((s32)record->input_x, (s32)record->input_y,
                                 input_x, input_y);
            total += weight;
            for (j = 0; j < 9; j++)
                work.values[j] += weight * record->values[j];
            record++;
        }

        for (j = 0; j < 9; j++)
            work.values[j] /= total;

        scene_light_set_colour(0x7FFFFFFF, work.values[0], work.values[1],
                    work.values[2]);
        scene_light_set_directional(0x7FFFFFFF, work.values[6], work.values[7],
                     work.values[8], work.values[3], work.values[4],
                     work.values[5]);
        { /* skies: the way all seven lights shine together, for a sun that stands still as the ship sails (god_rays.cpp) */
            f32 all[3] = { 0.0f, 0.0f, 0.0f };
            for (i = 1; i <= 7; i++) {
                for (j = 0; j < 3; j++)
                    all[j] += record[-i].values[6 + j];
            }
            skies_world_sun(all[0], all[1], all[2]);
        }

        break;
    case 0xFF:
        route_task_release(task);
        break;
    default:
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800F0C68: move a shape's points a step toward a target list --- */

/*
 * route_points_morph_step: move a shape's points a step toward a target list.
 *
 * Game: moves every point one remaining-th of the way to its target, copies the targets on the
 *   last step, and submits the points to the shape.
 * In: the object.
 * Out: 1 while steps remain.
 * Side effects: writes the object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 route_points_morph_step(RoutePointsMorphStepObject *object)
{
    s32 moved = 0;
    RoutePointsMorphStepList *current;
    s32 remaining = object->remaining_20C;
    RouteCurveKey *point;
    RouteCurveKey *goal;
    f32 divisor;
    s32 n;

    if (remaining > 0) {
        divisor = (f32)remaining;
        current = ((RoutePointsMorphStepList *)skies_host_address(object->current_260));
        goal = ((RoutePointsMorphStepList *)skies_host_address(object->target_264))->points_04;
        point = current->points_04;
        object->remaining_20C = remaining - 1;
        if (remaining - 1 > 0) {
            n = current->count_00;
            moved = 1;
            do {
                n--;
                point->frame = point->frame + (goal->frame - point->frame) / divisor;
                point->value_04 = point->value_04 + (goal->value_04 - point->value_04) / divisor;
                goal++;
                point++;
            } while (n > 0);
        } else {
            n = current->count_00;
            do {
                n--;
                point->frame = goal->frame;
                point->value_04 = goal->value_04;
                goal++;
                point++;
            } while (n > 0);
        }
        route_path_fill_scales(((void *)skies_host_address(object->shape_25C)), current->points_04, current->count_00);
    }
    return moved;
}

StageRecord worldmap_screen_stage_records[17] = {
    { 1, 0, worldmap_stage_model_path1 },
    { 2, 0, worldmap_stage_model_path2 },
    { 2, 0, worldmap_stage_model_path3 },
    { 2, 0, worldmap_stage_model_path4 },
    { 1, 0, worldmap_stage_model_path5 },
    { 1, 0, worldmap_stage_model_path6 },
    { 3, 0, worldmap_stage_model_path7 },
    { 2, 0, worldmap_stage_model_path8 },
    { 3, 0, worldmap_stage_model_path9 },
    { 3, 0, worldmap_stage_model_path10 },
    { 3, 0, worldmap_stage_model_path11 },
    { 3, 0, worldmap_stage_model_path12 },
    { 2, 0, worldmap_stage_model_path13 },
    { 3, 0, worldmap_stage_model_path14 },
    { 3, 0, worldmap_stage_model_path15 },
    { 3, 0, worldmap_stage_model_path16 },
    { 3, 0, worldmap_stage_model_path17 },
};

RouteCurveKey worldmap_screen_hotspot_points[3][29] = {
    {
        { 106.0f, 362.0f },
        { 77.0f, 267.0f },
        { 158.0f, 183.0f },
        { 140.0f, 75.0f },
        { 160.0f, 54.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { 289.0f, 216.0f },
        { 394.0f, 177.0f },
        { 363.0f, 122.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
    },
    {
        { 208.0f, 284.0f },
        { 196.0f, 219.0f },
        { 241.0f, 165.0f },
        { 239.0f, 95.0f },
        { 252.0f, 71.0f },
        { 324.0f, 42.0f },
        { -1.0f, -1.0f },
        { 340.0f, 188.0f },
        { 402.0f, 164.0f },
        { 384.0f, 124.0f },
        { -1.0f, -1.0f },
        { 82.0f, 231.0f },
        { 20.0f, 158.0f },
        { 54.0f, 315.0f },
        { 72.0f, 179.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { 424.0f, 12.0f },
        { 408.0f, 62.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
    },
    {
        { 178.0f, 277.0f },
        { 163.0f, 228.0f },
        { 208.0f, 185.0f },
        { 191.0f, 137.0f },
        { 207.0f, 119.0f },
        { 262.0f, 93.0f },
        { 267.0f, 117.0f },
        { 269.0f, 204.0f },
        { 320.0f, 186.0f },
        { 305.0f, 158.0f },
        { 275.0f, 268.0f },
        { 80.0f, 239.0f },
        { 33.0f, 184.0f },
        { 62.0f, 302.0f },
        { 76.0f, 200.0f },
        { 414.0f, 144.0f },
        { 398.0f, 116.0f },
        { 417.0f, 343.0f },
        { 411.0f, 28.0f },
        { 339.0f, 74.0f },
        { 328.0f, 111.0f },
        { 143.0f, 9.0f },
        { 114.0f, 146.0f },
        { 309.0f, 332.0f },
        { 179.0f, 203.0f },
        { 228.0f, 37.0f },
        { 207.0f, 124.0f },
        { -1.0f, -1.0f },
        { 335.0f, 335.0f },
    },
};

RouteCurveKey worldmap_screen_marker_positions[3][29] = {
    {
        { 155.0f, 384.0f },
        { 89.0f, 289.0f },
        { 168.0f, 206.0f },
        { 129.0f, 96.0f },
        { 187.0f, 74.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { 344.0f, 265.0f },
        { 415.0f, 199.0f },
        { 384.0f, 139.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
    },
    {
        { 220.0f, 308.0f },
        { 208.0f, 243.0f },
        { 254.0f, 189.0f },
        { 251.0f, 150.0f },
        { 264.0f, 94.0f },
        { 319.0f, 67.0f },
        { -1.0f, -1.0f },
        { 371.0f, 243.0f },
        { 416.0f, 193.0f },
        { 397.0f, 150.0f },
        { -1.0f, -1.0f },
        { 110.0f, 258.0f },
        { 47.0f, 183.0f },
        { 70.0f, 340.0f },
        { 106.0f, 204.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { 394.0f, 51.0f },
        { 419.0f, 91.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
        { -1.0f, -1.0f },
    },
    {
        { 189.0f, 306.0f },
        { 211.0f, 277.0f },
        { 227.0f, 217.0f },
        { 194.0f, 188.0f },
        { 220.0f, 148.0f },
        { 275.0f, 120.0f },
        { 292.0f, 169.0f },
        { 291.0f, 259.0f },
        { 340.0f, 240.0f },
        { 335.0f, 185.0f },
        { 292.0f, 324.0f },
        { 109.0f, 293.0f },
        { 51.0f, 208.0f },
        { 80.0f, 359.0f },
        { 104.0f, 229.0f },
        { 420.0f, 202.0f },
        { 426.0f, 141.0f },
        { 418.0f, 399.0f },
        { 416.0f, 83.0f },
        { 343.0f, 100.0f },
        { 347.0f, 142.0f },
        { 148.0f, 66.0f },
        { 116.0f, 174.0f },
        { 323.0f, 354.0f },
        { 185.0f, 235.0f },
        { 254.0f, 64.0f },
        { 220.0f, 148.0f },
        { -1.0f, -1.0f },
        { 359.0f, 388.0f },
    },
};

u8 worldmap_screen_cells_open[12][14] = { 0 };
