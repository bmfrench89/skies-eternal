/*
 * route_markers: route markers and their labels, and the map cells the player has visited.
 */

#include "guest.h"
#include "widescreen_pin.h" /* skies: --widescreen edge pins */
#include "pad_record.h"
#include "vec3f.h"
#include "field_actor.h"
#include "camera_view.h"
#include "world_marker_label_state.h"
#include "map_label_sprite_group.h"

typedef unsigned char u8;

typedef signed char s8;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;
typedef signed short s16;

typedef struct RouteMarkerProximityLabelRouteEntry {
    u8 pad_00[0x04];
    const char *text_04;        /* marker_name_label_draw's label; host +0x08 */
    s32 id_08;                  /* host +0x10 */
    u32 flag_0C;                /* host +0x14 */
    f32 threshold_10;           /* host +0x18 */
} RouteMarkerProximityLabelRouteEntry;

typedef struct RouteMarkerProximityLabelRoute {
    u8 pad_00[0x38];
    Vec3f position_38;
    u8 pad_44[0x136];
    u16 id_17A;
    u8 pad_17C[0xDC];
    f32 alpha_258;
} RouteMarkerProximityLabelRoute;

typedef struct MarkerNameLabelDrawLabel {
    char pad_00[0x04];
    const char *text_04;
    s32 id_08;
    char pad_0C[0x08];
} MarkerNameLabelDrawLabel;

typedef struct MarkerNameLabelDrawState {
    char pad_00[0x0C];
    f32 x_0C;
} MarkerNameLabelDrawState;

typedef struct MarkerNameLabelDrawObject {
    char pad_00[0x17A];
    u16 id_17A;
    char pad_17C[0xDC];
    f32 alpha_258;
} MarkerNameLabelDrawObject;

typedef struct MarkerLabelPlaceAndFadeState {
    char pad_00[0x08];
    s8 direction_08;
    char pad_09[0x03];
    f32 depth_0C;
    f32 fade_10;
} MarkerLabelPlaceAndFadeState;

typedef struct MarkerLabelPlaceAndFadeObject {
    char pad_00[0x38];
    Vec3f position_38;
    char pad_44[0x214];
    f32 angle_258;
} MarkerLabelPlaceAndFadeObject;

typedef struct DirectionSource {
    char pad_00[0x38];
    Vec3f direction;
} DirectionSource;

typedef struct MapTextureCopyVisitedTypeData {
    s32 count;
    u32 params[16];
} MapTextureCopyVisitedTypeData;

typedef struct MapTextureCopyVisitedContainer {
    char pad_00[0x10];
    GuestPtr type_data;
} MapTextureCopyVisitedContainer;

typedef struct MapTextureCopyVisitedTexture {
    char pad_00[0xC];
    u32 width;
} MapTextureCopyVisitedTexture;

typedef struct MapTextureCopyVisitedState {
    char pad_000[0x1C8];
    GuestPtr container;
    char pad_1CC[0x70];
    GuestPtr texture;
    char pad_240[0x20];
    GuestPtr dest;
    GuestPtr source;
} MapTextureCopyVisitedState;

typedef struct MapCellsMarkVisitedContainer {
    u8 pad_00[0x10];
    GuestPtr type_data;
} MapCellsMarkVisitedContainer;

typedef struct MapCellsMarkVisitedState {
    u8 pad_00[0x1C8];
    GuestPtr container;
} MapCellsMarkVisitedState;

typedef struct MinimapTaskPixels {
    u8 pad_00[0x0C];
    u32 width_0C;
    u32 height_10;
} MinimapTaskPixels;

typedef struct MinimapTaskImage {
    u32 header_00;
    MinimapTaskPixels pixels_04;
} MinimapTaskImage;

typedef struct MinimapTaskHeader {
    u8 pad_00[0x0C];
    GuestPtr image_0C;
} MinimapTaskHeader;

typedef struct MinimapTaskBuffer {
    u8 pad_00[0x0C];
    u32 *words_0C;
} MinimapTaskBuffer;

typedef struct MinimapTaskPayload {
    u8 pad_00[0x18];
    u32 size_18;
} MinimapTaskPayload;

typedef struct MinimapTaskSlot {
    u8 pad_00[0x0C];
    GuestPtr payload_0C;
} MinimapTaskSlot;

typedef struct MinimapTaskResource {
    u8 pad_00[0x08];
    GuestPtr header_08;
    u8 pad_0C[0x08];
    GuestPtr slot_14;
} MinimapTaskResource;

typedef struct MinimapTaskTable {
    GuestPtr resource_00;
    u32 state_04;
} MinimapTaskTable;

typedef struct MinimapTaskInput {
    u32 frame_00;
    u8 pad_04[0x34];
    s32 value_38;
} MinimapTaskInput;

typedef struct MinimapTaskMid {
    u8 pad_00[0x10];
    GuestPtr input_10;
    u8 pad_14[0x0C];
    GuestPtr table_20;
} MinimapTaskMid;

typedef struct MinimapTaskOwner {
    u8 pad_000[0x17A];
    u16 id_17A;
    u8 pad_17C[0x4C];
    GuestPtr mid_1C8;
    u8 pad_1CC[0x40];
    u32 width_20C;
    u32 size_210;
    u8 pad_214[0x28];
    GuestPtr pixels_23C;
    u8 pad_240[0x1C];
    GuestPtr field_25C;
    GuestPtr front_260;
    GuestPtr back_264;
} MinimapTaskOwner;

typedef struct MinimapTaskObject {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[6];
    f32 priority_20;
    MinimapTaskOwner *owner_24;
} MinimapTaskObject;

typedef struct MinimapTaskGlobal {
    u8 pad_00[0x88];
    u32 flags_88;
} MinimapTaskGlobal;

typedef struct MinimapDestinationSetComponents {
    u32 upper;
    u32 middle;
    u32 masked;
} MinimapDestinationSetComponents;

typedef struct MapDisplaySwitchShipResource {
    u32 pad_00;
    u32 state_04;
} MapDisplaySwitchShipResource;

typedef struct MapDisplaySwitchShipGroup {
    u8 pad_00[0x20];
    GuestPtr resource_20;
} MapDisplaySwitchShipGroup;

typedef struct MapDisplaySwitchShipRoute {
    u8 pad_000[0x1C8];
    GuestPtr group_1C8;
    u8 pad_1CC[0x40];
    u32 field_20C;
    u32 field_210;
    u8 pad_214[0x4C];
    GuestPtr callback_260;
} MapDisplaySwitchShipRoute;

typedef struct MapDisplaySwitchShipShip {
    u8 pad_00[0x24];
    MapDisplaySwitchShipRoute *route_24;
} MapDisplaySwitchShipShip;

_Static_assert(sizeof(RouteMarkerProximityLabelRouteEntry) == 0x20, "a route entry is 0x20 host bytes");
_Static_assert(__builtin_offsetof(MapTextureCopyVisitedContainer, type_data) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(MapTextureCopyVisitedState, container) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(MapTextureCopyVisitedState, texture) == 0x23C, "actor image header slot is retail +0x23C");
_Static_assert(__builtin_offsetof(MapTextureCopyVisitedState, dest) == 0x260, "actor destination image slot is retail +0x260");
_Static_assert(__builtin_offsetof(MapTextureCopyVisitedState, source) == 0x264, "actor source image slot is retail +0x264");
_Static_assert(sizeof(MapTextureCopyVisitedState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(MapCellsMarkVisitedContainer, type_data) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(MapCellsMarkVisitedState, container) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(MapCellsMarkVisitedState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(MinimapTaskTable) == 8, "texture lists are 8 bytes");
_Static_assert(__builtin_offsetof(MinimapTaskResource, slot_14) == 0x14, "the second name record's cache record word is +0x14");
_Static_assert(__builtin_offsetof(MinimapTaskHeader, image_0C) == 0x0C, "cache records keep their slot word at +0x0C");
_Static_assert(__builtin_offsetof(MinimapTaskPayload, size_18) == 0x18, "cache slots keep their buffer size at +0x18");
_Static_assert(__builtin_offsetof(MinimapTaskMid, table_20) == 0x20, "record texture list is retail +0x20");
_Static_assert(__builtin_offsetof(MinimapTaskOwner, id_17A) == 0x17A, "actor id is retail +0x17A");
_Static_assert(__builtin_offsetof(MinimapTaskOwner, mid_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(MinimapTaskOwner, width_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(MinimapTaskOwner, size_210) == 0x210, "actor +0x210 keeps its retail offset");
_Static_assert(__builtin_offsetof(MinimapTaskOwner, pixels_23C) == 0x23C, "actor image header slot is retail +0x23C");
_Static_assert(__builtin_offsetof(MinimapTaskOwner, field_25C) == 0x25C, "actor +0x25C slot is retail");
_Static_assert(__builtin_offsetof(MinimapTaskOwner, front_260) == 0x260, "actor front image slot is retail +0x260");
_Static_assert(__builtin_offsetof(MinimapTaskOwner, back_264) == 0x264, "actor back image slot is retail +0x264");
_Static_assert(sizeof(MinimapTaskOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(MinimapTaskObject, priority_20) == 0x20, "task priority is +0x20 (task.h)");
_Static_assert(__builtin_offsetof(MinimapTaskObject, owner_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(MapDisplaySwitchShipGroup, resource_20) == 0x20, "record texture list is retail +0x20");
_Static_assert(__builtin_offsetof(MapDisplaySwitchShipRoute, group_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(MapDisplaySwitchShipRoute, field_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(MapDisplaySwitchShipRoute, field_210) == 0x210, "actor +0x210 keeps its retail offset");
_Static_assert(__builtin_offsetof(MapDisplaySwitchShipRoute, callback_260) == 0x260, "actor front image slot is retail +0x260");
_Static_assert(sizeof(MapDisplaySwitchShipRoute) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(MapDisplaySwitchShipShip, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");

extern char map_display_switch_ship_message[];
extern MapLabelSpriteGroup map_label_sprite_group;
extern RouteMarkerProximityLabelRouteEntry route_label_entries[];
extern WorldMarkerLabelState world_marker_label_state;
extern MinimapTaskOwner *minimap_slots[10];
extern Vec3f minimap_destination;
extern u32 event_flag_bits[];
extern CameraView camera_view;
extern f32 world_marker_label_radius;
extern s32 marker_label_shown;
extern int minimap_registered_count;
extern s32 minimap_destination_colour;
extern u32 minimap_dirty;
extern MinimapTaskObject *minimap_active_task;
extern u16 ship_map_shown;
extern int minimap_hidden;

/* skies: the map (its owner) minimap_task drew this tick, for the second screen's map
 * (src/features/companion), which takes it once a frame and clears it. The game's own
 * minimap_slots and minimap_active_task can outlive the task: state 0xFF frees it without
 * clearing minimap_active_task, and it unregisters a slot under a narrower test than it
 * registers one. */
void *skies_minimap_drawn;
extern s32 player_input_diverted;
extern FieldActor *player_actor;
extern s32 active_pad_index;

extern double __fabs(double value);
extern void minimap_point_from_world(s32 mode, MapCellsMarkVisitedState *state, f32 *out_x, f32 *out_y, f32 x, f32 y, f32 z);
extern void map_marker_draw_oriented(MinimapTaskOwner *owner, f32 depth);
extern void minimap_layer_draw(MinimapTaskOwner *owner, f32 depth, s32 value);
extern void route_task_release(MinimapTaskObject *self);
extern MapDisplaySwitchShipShip *field_record_spawned_object(u32 id);
extern s32 message_window_is_showing(void);
extern void sprite_group_draw_quads_state_default(MapLabelSpriteGroup *panel, s32 state_flags, s32 mode, s32 flags, f32 a, f32 b, f32 c, f32 alpha);
extern void debug_print_compiled_out(char *format, ...);
extern s32 angle_yaw_of_xz(f32 x, f32 z);
extern s32 angle_pitch_of_vector(const Vec3f *vector);
extern void *words_copy_block(void *destination, void *source, u32 count);
extern void arena_free_list0_clone(void *value);
extern void *arena_allocate_tracked(u32 size);
extern void text_add_debug_line(int x, int y, const char *format, ...);
extern void text_style_set_depth(f32 scale);
extern f32 text_style_get_depth(void);
extern void text_style_set_colour(s32 color);
extern void text_colour_stack_pop(s32 value);
extern void text_colour_stack_push(void);
extern void screen_rect_draw_flat(u32 color, s32 left, s32 top, s32 right, s32 bottom, f32 depth);
extern void script_entry_select_number(int id);
extern s32 texture_cache_release_list(MinimapTaskTable *table, s32 force);
extern s32 texture_cache_register_list(MinimapTaskTable *table);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern void render_matrix_transform_direction(void *matrix, const void *source, void *destination);
extern void render_matrix_project_to_screen(s32 mode, Vec3f *in, f32 *out);
extern void render_matrix_rotate_zyx(void *matrix, s32 x, s32 y, s32 z);
extern f32 vector_length(Vec3f *vector);
extern void vector_add_in_place(Vec3f *a, Vec3f *b);
extern void render_matrix_set_identity(void *matrix);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void render_texture_copy_image_out(s32 index, void *buffer);
extern s32 render_texture_upload_part(s32 index, void *source, u32 width, u32 size);
extern s32 render_texture_select_list(void *resource);

s32 route_marker_proximity_label(RouteMarkerProximityLabelRoute *route);
void marker_name_label_draw(MarkerNameLabelDrawState *state, MarkerNameLabelDrawObject *object);
void marker_label_place_and_fade(MarkerLabelPlaceAndFadeState *state, MarkerLabelPlaceAndFadeObject *object);
s32 directions_within_35_degrees(CameraView *vector, DirectionSource *source);
void minimap_toggle_on_start(void);
void map_texture_copy_visited(MapTextureCopyVisitedState *state);
s32 map_cells_mark_visited(MapCellsMarkVisitedState *state);
void minimap_task(MinimapTaskObject *self);
void minimap_destination_set(const Vec3f *vector, const MinimapDestinationSetComponents *components);
void map_display_switch_ship(u32 id);

/* --- 0x800E126C: route marker proximity check and label display --- */

/*
 * Departure from the decomp: the 36 route entries route_label_entries hold marker_name_label_draw's label text pointer
 * at retail +0x04, which the host layout widens to 8 bytes (0x20-byte host records,
 * config/data_layouts.json), so the entry is declared with that pointer and the id,
 * flag and threshold are read at their host places (+0x10, +0x14, +0x18), where the
 * decomp's padded view read the id from the pointer's high half and the flag and
 * threshold 4 bytes early.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Unless bit 31 of flag word 33 (event_flag_bits) is set: for a route whose id (+0x17A)
 * has an entry, takes the entry's distance threshold, sets the display state (+0x00
 * mode, +0x08 direction) by the target's distance and the directions_within_35_degrees test, and on a
 * hit triggers the route's event (script_entry_select_number) once when the current pad record has
 * flag 0x100; then, if the entry's flag is set, updates the label display
 * (marker_label_place_and_fade) and, when its alpha passes the threshold, shows the label once
 * (marker_name_label_draw).
 */

/* 36-entry route table shared with marker_name_label_draw (label lookup), host layout. */

/* Display state consumed by marker_label_place_and_fade / marker_name_label_draw. */

/* skies: a landing of a mod's island has no row here; its reach and its name are the mod's
 * (src/features/worldmap/mod_islands.h), and its label always shows. */
extern f32 skies_mod_landing_reach(s32 key);
extern const char *skies_mod_landing_name(s32 key);

static inline s32 HasRouteEntry(s32 id)
{
    s32 i;

    for (i = 0; i < 36; i++) {
        if (id == route_label_entries[i].id_08) {
            return 1;
        }
    }
    return skies_mod_landing_name(id) != 0; /* skies: mods' islands; 0 on the console */
}

static inline f32 RouteThreshold(s32 id)
{
    s32 i;

    for (i = 0; i < 36; i++) {
        if (id == route_label_entries[i].id_08) {
            return route_label_entries[i].threshold_10;
        }
    }
    return skies_mod_landing_reach(id); /* skies: mods' islands; 0 on the console */
}

static inline s32 FlagIsSet(u32 flag)
{
    s32 set = event_flag_bits[flag >> 5] & (1U << (flag & 31));
    set = set != 0;
    return set;
}

static inline s32 RouteFlagEnabled(s32 id)
{
    s32 i;

    for (i = 0; i < 36; i++) {
        if (id == route_label_entries[i].id_08) {
            if (FlagIsSet(route_label_entries[i].flag_0C)) {
                return 1;
            }
            return 0;
        }
    }
    return skies_mod_landing_name(id) != 0; /* skies: mods' islands; 0 on the console */
}

static inline s32 IsWithinThreshold(Vec3f *target, RouteMarkerProximityLabelRoute *route)
{
    Vec3f delta;
    Vec3f point;

    delta.x = route->position_38.x;
    delta.y = route->position_38.y;
    delta.z = route->position_38.z;
    point.x = target->x;
    point.y = target->y;
    point.z = target->z;
    vector_add_in_place(&delta, &point);
    return vector_length(&delta) < world_marker_label_radius;
}

static inline s32 ActivateRoute(RouteMarkerProximityLabelRoute *route)
{
    PadRecord *row = pad_record_table[active_pad_index];

    if ((row->pressed & 0x100) != 0 && player_input_diverted == 0) {
        script_entry_select_number(route->id_17A);
        player_input_diverted = 1;
        return 1;
    }
    return 0;
}

static inline s32 RouteIsActive(void)
{
    return marker_label_shown == 1 ? 1 : 0;
}

static inline void UpdateRouteDisplay(RouteMarkerProximityLabelRoute *route)
{
    WorldMarkerLabelState *state = &world_marker_label_state;

    marker_label_place_and_fade(state, route);
    if (!(0.0f >= route->alpha_258)) {
        if (RouteIsActive() != 1) {
            marker_label_shown = 1;
            event_flag_bits[34] |= 0x80;
            marker_name_label_draw(state, route);
        }
    }
}

s32 route_marker_proximity_label(RouteMarkerProximityLabelRoute *route)
{
    CameraView *target;
    s32 result;

    result = 0;
    if ((event_flag_bits[33] & 0x80000000) != 0) {
        return result;
    }

    if (!HasRouteEntry(route->id_17A)) {
        return result;
    }

    target = &camera_view;
    world_marker_label_radius = 175.0f;
    world_marker_label_radius = RouteThreshold(route->id_17A);

    if (IsWithinThreshold(&target->position, route) == 0) {
        world_marker_label_state.direction = -1;
        world_marker_label_state.mode = 2;
    } else if (directions_within_35_degrees(target, route) == 0) {
        world_marker_label_state.direction = -1;
        world_marker_label_state.mode = 2;
    } else {
        world_marker_label_state.direction = 1;
        world_marker_label_state.mode = 1;
        result = ActivateRoute(route);
    }

    if (!RouteFlagEnabled(route->id_17A)) {
        return result;
    }

    UpdateRouteDisplay(route);
    return result;
}

/* --- 0x800E1634: draw the name label of a nearby marker --- */

static inline const char *find_label(int id_wide)
{ u16 id = (u16)id_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 i;

    for (i = 0; i < 0x24; i++) {
        if (id == ((MarkerNameLabelDrawLabel *)&route_label_entries)[i].id_08) {
            return ((MarkerNameLabelDrawLabel *)&route_label_entries)[i].text_04;
        }
    }
    return skies_mod_landing_name(id); /* skies: mods' islands; 0 on the console */
}

/*
 * marker_name_label_draw: draw the name label of a nearby marker.
 *
 * Game: draws the label panel at the state's x with the object's alpha and the name from a table
 *   of 36 ids in dark brown text.
 * In: label state, the object.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void marker_name_label_draw(MarkerNameLabelDrawState *state, MarkerNameLabelDrawObject *object)
{
    f32 saved;
    const char *text;
    f32 x;
    f32 y;
    u32 color;
    s32 alpha;

    map_label_sprite_group.x_14 = state->x_0C;
    sprite_group_draw_quads_state_default(&map_label_sprite_group, 0, 0, 1, -1.3f, 0.0f, 1.0f, object->alpha_258);
    saved = text_style_get_depth();
    text_style_set_depth(-1.2989999f);
    text_colour_stack_push();
    alpha = (s32)(255.0f * object->alpha_258);
    color = 0xFF201008;
    color &= 0x00FFFFFF;
    color |= (u32)alpha << 24;
    text_style_set_colour(color);
    x = 8.0f + map_label_sprite_group.x_14;
    y = 7.0f + map_label_sprite_group.y_18;
    text = find_label(object->id_17A);
    text_add_debug_line((s16)x, (s16)y, text);
    text_colour_stack_pop(1);
    text_style_set_depth(saved);
}

/* --- 0x800E178C: place a marker's label and fade it --- */

/*
 * marker_label_place_and_fade: place a marker's label and fade it.
 *
 * Game: projects the object to the screen for the label's x (clamped 0 to 430) and moves the
 *   object's label alpha by a fifteenth a frame in the state's direction.
 * In: label state, the object.
 * Out: none.
 * Side effects: writes both.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void marker_label_place_and_fade(MarkerLabelPlaceAndFadeState *state, MarkerLabelPlaceAndFadeObject *object)
{
    Vec3f position;
    f32 projected[2];

    position.x = object->position_38.x;
    position.y = object->position_38.y;
    position.z = object->position_38.z;
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_project_to_screen(0, &position, projected);
    render_matrix_pop();
    state->depth_0C = projected[0] - 104.0f;
    if (state->depth_0C > 430.0f) {
        state->depth_0C = 430.0f;
    } else if (state->depth_0C < 0.0f) {
        state->depth_0C = 0.0f;
    }
    state->fade_10 = 0.0f;
    object->angle_258 += (f32)state->direction_08 / 15.0f;
    if (object->angle_258 > 1.0f) {
        object->angle_258 = 1.0f;
    } else if (object->angle_258 < 0.0f) {
        object->angle_258 = 0.0f;
    }
}

/* --- 0x800E1894: whether two directions are within 35 degrees --- */

/*
 * directions_within_35_degrees: whether two directions are within 35 degrees.
 *
 * Game: compares the yaw and the pitch of two vectors, each within 0x18E4 either way.
 * In: a pair of vectors, a direction source.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 directions_within_35_degrees(CameraView *vector, DirectionSource *source) {
    Vec3f transformed;
    Vec3f input;
    Vec3f transformed_copy;
    Vec3f input_copy;
    s32 angle;
    s32 other_angle;
    s32 difference;
    s32 absolute;

    transformed.x = source->direction.x;
    transformed.y = source->direction.y;
    transformed.z = source->direction.z;
    input.x = vector->position.x;
    input.y = vector->position.y;
    input.z = vector->position.z;
    vector_add_in_place(&transformed, &input);

    transformed_copy.x = transformed.x;
    transformed_copy.y = transformed.y;
    transformed_copy.z = transformed.z;
    input_copy.x = vector->offset_0C.x;
    input_copy.y = vector->offset_0C.y;
    input_copy.z = vector->offset_0C.z;

    angle = angle_yaw_of_xz(transformed.x, transformed.z);
    other_angle = angle_yaw_of_xz(input_copy.x, input_copy.z);
    difference = other_angle - angle;
    absolute = (s32)(f32)__fabs((f32)difference);
    if (absolute < 0 || absolute > 0x18E4) {
        if ((0xFFFF - 0x18E4) > absolute || absolute > 0xFFFF) {
            return 0;
        }
    }

    angle = angle_pitch_of_vector(&transformed_copy);
    other_angle = angle_pitch_of_vector(&input_copy);
    difference = other_angle - angle;
    absolute = (s32)(f32)__fabs((f32)difference);
    if (absolute < 0) {
        goto vertical_wrap;
    }
    if (absolute <= 0x18E4) {
        goto vertical_success;
    }
vertical_wrap:
    if ((0xFFFF - 0x18E4) > absolute || absolute > 0xFFFF) {
        goto vertical_failure;
    }
vertical_success:
    return 1;
vertical_failure:
    return 0;
}

/* --- 0x800E1A24: hide or show the minimap on START --- */

/* Called from the field runtime machine's state 8: when enabled
   (minimap_registered_count), inverts minimap_hidden on pad 0's 0x1000 press bit
   (START in the Dolphin PAD layout). */
/*
 * minimap_toggle_on_start: hide or show the minimap on START.
 *
 * Game: when a minimap is registered inverts the hide word (minimap_hidden) on the START press.
 * In: none.
 * Out: none.
 * Side effects: writes minimap_hidden.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void minimap_toggle_on_start(void) {
    PadRecord *row;

    if (minimap_registered_count == 0) {
        return;
    }

    /* Pad record 0; +0x08 holds the pressed-button bits. */
    row = pad_record_table[0];
    if ((row->pressed & 0x1000) == 0) {
        return;
    }

    minimap_hidden = ~minimap_hidden;
}

/* --- 0x800E1A58: copy the visited cells of the map texture --- */

#define MAP_TEXTURE_COPY_VISITED_TYPE_DATA(state) ((MapTextureCopyVisitedTypeData *)HOST(((MapTextureCopyVisitedContainer *)HOST((state)->container))->type_data))

#define TILE_OFFSET(x, y, width) ((x) % 4 + (x) / 4 * 16 + (width) * 4 * ((y) / 4) + (y) % 4 * 4)

/*
 * Departure from the decomp: the map actor (a 0x270-byte payload) keeps its retail layout, so its
 * field record (+0x1C8), image header (+0x23C) and destination/source image (+0x260,
 * +0x264) slots hold guest addresses (guest.h), read through HOST(), as does the
 * record's parameter list (+0x10, model_data.h). The image header is the texture
 * cache slot minimap_task points +0x23C into (all u32 words, retail layout); the
 * images are arena_allocate_tracked blocks.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Copies every enabled cell of the 16x16 map (flag bits in event_flag_bits from
 * parameter 16) from the source image to the destination image, (width / 16) square
 * pixels per cell in the 4x4-tiled 16-bit layout.
 */

/* One flag bit per 16x16 map cell, set by map_cells_mark_visited. */

/* Halfword index of pixel (x, y) in a 4x4-tiled 16-bit texture of the given width. */

/*
 * Copies every enabled cell of the 16x16 map from the source image to the
 * destination image.  The cell flags start at parameter 16 of the state's type
 * data (0 when the list is shorter); each cell covers (width / 16) square pixels.
 */
void map_texture_copy_visited(MapTextureCopyVisitedState *state)
{
    MapTextureCopyVisitedTexture *texture;
    s32 column;
    s32 row;
    s32 x;
    s32 y;
    s32 size;
    u16 *dest;
    u16 *source;
    u32 bit;
    u32 enabled;
    u32 offset;

    texture = (MapTextureCopyVisitedTexture *)HOST(state->texture);
    bit = MAP_TEXTURE_COPY_VISITED_TYPE_DATA(state)->count > 15 ? MAP_TEXTURE_COPY_VISITED_TYPE_DATA(state)->params[15] : 0;
    dest = (u16 *)HOST(state->dest);
    source = (u16 *)HOST(state->source);
    size = texture->width / 16;
    for (row = 0; row < 16; row++) {
        for (column = 0; column < 16; column++) {
            enabled = event_flag_bits[bit >> 5] & (1u << (bit & 31));
            enabled = enabled != 0;
            if (enabled) {
                for (y = 0; y < size; y++) {
                    for (x = 0; x < size; x++) {
                        offset = TILE_OFFSET(column * size + x, row * size + y, texture->width);
                        dest[offset] = source[offset];
                    }
                }
            }
            bit++;
        }
    }
}

/* --- 0x800E1E9C: mark the player's map cells as visited --- */

#define MAP_CELLS_MARK_VISITED_TYPE_DATA(state) ((MapTextureCopyVisitedTypeData *)HOST(((MapCellsMarkVisitedContainer *)HOST((state)->container))->type_data))

#define MAP_CELLS_MARK_VISITED_STATE_PARAM(state, n)                                                   \
    (MAP_CELLS_MARK_VISITED_TYPE_DATA(state)->count > (n) - 1                                         \
         ? MAP_CELLS_MARK_VISITED_TYPE_DATA(state)->params[(n) - 1]                                   \
         : 0)

/*
 * Departure from the decomp: the map actor (a 0x270-byte payload) keeps its retail layout, so its field record
 * slot (+0x1C8) holds a guest address (guest.h), read through HOST(), as does the
 * record's parameter list (+0x10, model_data.h). player_actor stays a host pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Projects the player's position onto the map (minimap_point_from_world with parameter 14),
 * rotates it about the map's centre (parameters 11, 12 and the angle 15), sets the
 * flag bit (from parameter 16) of the cell under each corner of a 6x6 square around
 * it, refreshes the map texture (map_texture_copy_visited) and returns 1.
 */

/* Parameter n (1-based) of the state's type data, or 0 when the list is shorter. */

/* Sets the flag bit of the 16x16 map cell that contains world position (x, z). */
static inline void map_cells_mark_visited_mark_cell(MapCellsMarkVisitedState *state, f32 x, f32 z)
{
    s32 cell_x = (s32)x / 8;
    s32 cell_z = (s32)z / 8;

    if (cell_x < 0) {
        cell_x = 0;
    } else if (cell_x > 15) {
        cell_x = 15;
    }
    if (cell_z < 0) {
        cell_z = 0;
    } else if (cell_z > 15) {
        cell_z = 15;
    }

    event_flag_bits[(cell_x + MAP_CELLS_MARK_VISITED_STATE_PARAM(state, 16) + cell_z * 16) >> 5] |=
        1u << ((cell_x + MAP_CELLS_MARK_VISITED_STATE_PARAM(state, 16) + cell_z * 16) & 31);
}

s32 map_cells_mark_visited(MapCellsMarkVisitedState *state)
{
    Vec3f transformed;
    Vec3f position;
    f32 matrix[4][4];
    f32 x_offset;
    f32 z_offset;
    f32 x;
    f32 z;
    u32 rotation;

    minimap_point_from_world(MAP_CELLS_MARK_VISITED_STATE_PARAM(state, 14), state, &position.x, &position.z, player_actor->position.x,
                player_actor->position.y, player_actor->position.z);

    x_offset = 64.0f + (f32)MAP_CELLS_MARK_VISITED_STATE_PARAM(state, 11);
    z_offset = 64.0f + (f32)MAP_CELLS_MARK_VISITED_STATE_PARAM(state, 12);
    position.x -= x_offset;
    position.y = 0.0f;
    position.z -= z_offset;

    rotation = MAP_CELLS_MARK_VISITED_STATE_PARAM(state, 15);
    render_matrix_set_identity(matrix);
    render_matrix_rotate_zyx(matrix, 0, (s32)(182.04445f * (f32)rotation), 0);
    render_matrix_transform_direction(matrix, &position, &transformed);

    x = transformed.x + x_offset;
    z = transformed.z + z_offset;
    x -= (f32)MAP_CELLS_MARK_VISITED_STATE_PARAM(state, 11);
    z -= (f32)MAP_CELLS_MARK_VISITED_STATE_PARAM(state, 12);

    map_cells_mark_visited_mark_cell(state, 1.0f + x, 1.0f + z);
    map_cells_mark_visited_mark_cell(state, 1.0f + x, z - 5.0f);
    map_cells_mark_visited_mark_cell(state, x - 5.0f, 1.0f + z);
    map_cells_mark_visited_mark_cell(state, x - 5.0f, z - 5.0f);

    map_texture_copy_visited(state);
    return 1;
}

/* --- 0x800E23B0: the field minimap task ("kmap") --- */

#define MID(owner) ((MinimapTaskMid *)HOST((owner)->mid_1C8))

#define TABLE(owner) ((MinimapTaskTable *)HOST(MID(owner)->table_20))

#define INPUT(owner) ((MinimapTaskInput *)HOST(MID(owner)->input_10))

#define ENTRIES(table) ((MinimapTaskResource *)HOST((table)->resource_00))

#define FRONT(owner) ((u32 *)HOST((owner)->front_260))

#define BACK(owner) ((u32 *)HOST((owner)->back_264))

/*
 * Departure from the decomp: the map actor (the
 * task's 0x270-byte payload) keeps its retail layout, so its field record (+0x1C8),
 * image header (+0x23C), +0x25C and front/back image (+0x260, +0x264) slots hold guest
 * addresses (guest.h); the decomp's 8-byte pointers moved +0x20C/+0x210 and every
 * later slot. The record's parameter list (+0x10) and texture list (+0x20) are guest
 * addresses (model_data.h), and so is everything the texture list leads to, which
 * keeps its retail layout (texture_cache_register_list, render_texture_bind_record_to_entry, texture_list_load_gvr): the list's entry
 * word, the 12-byte name records' cache record word (+0x08), and the 0x18-byte cache
 * record's slot word (+0x0C). The image header +0x23C points 4 bytes into the first
 * entry's cache slot (u32 words: width +0x10, height +0x14); the image size is the
 * second entry's slot +0x18. The images are arena_allocate_tracked blocks. The task's slot 0 is
 * at host +0x28 (task.h), and the kmap table minimap_slots and minimap_active_task keep host
 * pointers (config/retail_data.json). minimap_point_from_world is declared and called in its
 * definition's parameter order.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0/0xFE binds the record's textures and, for a list of more than two textures
 * whose image buffer can hold the map, allocates the front and back images, uploads
 * the front one, fills it with its first texel pair, copies the visited cells
 * (map_texture_copy_visited) and uploads it again, then registers the map in minimap_slots ("kmap
 * is too many !!" when full). State 1 waits until the player is on this map (+0x17A);
 * state 2 marks visited cells (map_cells_mark_visited), refreshes the image, draws the map and
 * the player's marker, or drops minimap_active_task when the map is hidden. State 0xFF
 * releases the textures, unregisters the map, frees both images and the task.
 *
 * minimap_task: the field minimap task ("kmap").
 * Game: the minimap at the bottom right of the field, with the player's marker and
 *   the destination dot.
 * In: self, the task (the map actor at +0x24).
 * Out: nothing.
 * Side effects: as above. With --widescreen the destination dot is drawn at the wide
 *   frame's right side with the minimap (minimap_layer_draw and map_marker_draw_oriented pin themselves;
 *   skies_widescreen_pin; port only, off by default).
 * Confirmed: the opening replay's Arcwind Point at 4:3, 16:9 and 21:9;
 *   docs/widescreen.md "Edge pinning".
 */

/* The definition's parameter order: the decomp's float-first order only matched it on
 * ABIs that pass floats and integers in separate registers. */

void minimap_task(MinimapTaskObject *self)
{
    MinimapTaskOwner *owner = self->owner_24;
    s32 size;
    f32 out_y;
    f32 out_x;

    switch (self->state_19) {
    case 0:
    case 0xFE:
        self->priority_20 = -1.0799999f;
        if (TABLE(owner) != 0) {
            MinimapTaskTable *table;
            MinimapTaskPixels *pixels;
            texture_cache_register_list(TABLE(owner));
            pixels = &((MinimapTaskImage *)HOST(((MinimapTaskHeader *)HOST(ENTRIES(TABLE(owner))->header_08))->image_0C))->pixels_04;
            owner->pixels_23C = GUEST(pixels);
            table = TABLE(owner);
            size = ((MinimapTaskPayload *)HOST(((MinimapTaskSlot *)HOST(ENTRIES(table)->slot_14))->payload_0C))->size_18;
            if (table->state_04 > 2) {
                if (size < pixels->width_0C * pixels->height_10 * 2) {
                    owner->front_260 = 0;
                } else {
                    u32 *front;
                    u32 first;
                    u32 second;
                    u32 *cursor;
                    owner->front_260 = GUEST(arena_allocate_tracked(size));
                    render_texture_select_list(TABLE(owner));
                    render_texture_copy_image_out(1, FRONT(owner));
                    owner->size_210 = size;
                    owner->back_264 = GUEST(arena_allocate_tracked(size));
                    words_copy_block(BACK(owner), FRONT(owner), size);
                    size /= 8;
                    front = FRONT(owner);
                    first = front[0];
                    second = front[1];
                    cursor = front;
                    while (size-- > 0) {
                        *cursor++ = first;
                        *cursor++ = second;
                    }
                    map_texture_copy_visited(owner);
                    render_texture_upload_part(1, FRONT(owner), owner->width_20C, owner->size_210);
                }
                {
                    MinimapTaskOwner **slot = minimap_slots;
                    s32 i;
                    for (i = 0; i < 10; slot++, i++) {
                        if (*slot == 0) {
                            minimap_slots[i] = owner;
                            minimap_registered_count++;
                            goto registered;
                        }
                    }
                    debug_print_compiled_out("kmap is too many !!");
                }
            } else {
                owner->field_25C = 0;
            }
        } else {
            owner->field_25C = 0;
            owner->back_264 = 0;
        }
    registered:
        self->state_19 = 1;
        break;
    case 1:
        if (ship_map_shown != owner->id_17A || (*(void * *)&player_actor) == 0) {
            break;
        }
        self->state_19 = 2;
        /* fallthrough */
    case 2:
        if ((*(void * *)&player_actor) != 0 && ((*(MinimapTaskGlobal *)&event_flag_bits).flags_88 & 0x40) == 0 && message_window_is_showing() != 1 && ship_map_shown == owner->id_17A) {
            f32 step;
            for (step = 0.0f; step < 2.0f; step += 1.0f) {
                if (step == 1.0f && owner->back_264 != 0 && owner->front_260 != 0 && map_cells_mark_visited(owner) == 1) {
                    render_texture_select_list(TABLE(owner));
                    render_texture_upload_part(1, FRONT(owner), owner->width_20C, owner->size_210);
                }
                if (minimap_hidden == 0) {
                    minimap_layer_draw(owner, step / 100.0f, (s32)step);
                }
            }
            minimap_active_task = self;
            skies_minimap_drawn = owner; /* skies: the second screen's map */
            if (minimap_hidden == 0) {
                s32 value;
                map_marker_draw_oriented(owner, 0.02f);
                if ((s32)INPUT(owner)->frame_00 > 0xD) {
                    value = INPUT(owner)->value_38;
                } else {
                    value = 0;
                }
                minimap_point_from_world(value, minimap_active_task->owner_24, &out_x, &out_y, minimap_destination.x, minimap_destination.y, minimap_destination.z);
                {
                    const int skies_pin = skies_widescreen_pin(SKIES_PIN_RIGHT); /* skies: --widescreen edge pin, with the minimap */
                    screen_rect_draw_flat(minimap_destination_colour, (s32)(out_x - 2.0f), (s32)(out_y - 2.0f), (s32)(2.0f + out_x), (s32)(2.0f + out_y), 0.55f);
                    skies_widescreen_pin(skies_pin);
                }
            }
        } else if (minimap_active_task == self) {
            minimap_active_task = 0;
        }
        break;
    case 0xFF:
        if (TABLE(owner) != 0) {
            texture_cache_release_list(TABLE(owner), 0);
        }
        if (TABLE(owner)->state_04 > 2 && owner->front_260 != 0) {
            MinimapTaskOwner **slot = minimap_slots;
            s32 i;
            for (i = 0; i < 10; slot++, i++) {
                if (*slot == owner) {
                    minimap_slots[i] = 0;
                    minimap_registered_count--;
                    goto released;
                }
            }
            debug_print_compiled_out("kmap is not found !!");
        }
    released:
        if (owner->front_260 != 0) {
            arena_free_list0_clone(FRONT(owner));
        }
        if (owner->back_264 != 0) {
            arena_free_list0_clone(BACK(owner));
        }
        route_task_release(self);
        break;
    }
}

/* --- 0x800E28D4: set the minimap's destination dot --- */

/*
 * minimap_destination_set: set the minimap's destination dot.
 *
 * Game: stores the world position and packs the dot's colour, and marks the minimap dirty.
 * In: position, three colour words.
 * Out: none.
 * Side effects: writes minimap_destination, minimap_destination_colour and minimap_dirty.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void minimap_destination_set(const Vec3f *vector,
                 const MinimapDestinationSetComponents *components) {
    u32 packed;

    ((f32 *)&minimap_destination)[0] = vector->x;
    ((f32 *)&minimap_destination)[1] = vector->y;
    ((f32 *)&minimap_destination)[2] = vector->z;

    packed = 0xFF000000 |
             ((components->upper & 0xFF) << 16) |
             ((components->middle & 0xFF) << 8) |
             (components->masked & 0x00FF0000);
    minimap_dirty = 1;
    (*(u32 *)&minimap_destination_colour) = packed;
}

/* --- 0x800E2924: switch the map display to a ship's map --- */

#define RESOURCE(route) ((MapDisplaySwitchShipResource *)HOST(((MapDisplaySwitchShipGroup *)HOST((route)->group_1C8))->resource_20))

/*
 * Departure from the decomp: the map actor (the task's 0x270-byte payload) keeps its retail layout, so its field
 * record (+0x1C8) and front image (+0x260) slots hold guest addresses (guest.h), read
 * through HOST(); the decomp's 8-byte pointer moved +0x20C/+0x210 and the image slot.
 * The record's texture list (+0x20) is a guest address (model_data.h); the list keeps
 * its retail {entries, count} layout. The task field_record_spawned_object returns keeps its actor in
 * slot 0, at host +0x28 (task.h), where the declaration puts it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Looks the ship up (field_record_spawned_object; reports a missing one and then dereferences it, as
 * retail does). When its map has more than two textures and a front image, copies the
 * visited cells (map_texture_copy_visited), selects the texture list and uploads the image. Then
 * makes the id the current map (ship_map_shown) and clears minimap_dirty.
 */

void map_display_switch_ship(u32 id) {
    MapDisplaySwitchShipShip *ship;
    MapDisplaySwitchShipRoute *route;

    ship = field_record_spawned_object(id);
    if (ship == 0) {
        debug_print_compiled_out(map_display_switch_ship_message, id);
    }

    route = ship->route_24;
    if (RESOURCE(route)->state_04 > 2 &&
        route->callback_260 != 0) {
        map_texture_copy_visited(route);
        render_texture_select_list(RESOURCE(route));
        render_texture_upload_part(1, HOST(route->callback_260), route->field_20C,
                    route->field_210);
    }

    (*(short *)&ship_map_shown) = id;
    minimap_dirty = 0;
}
