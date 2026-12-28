/*
 * ship_routes: ship route tasks: the guarded ship, the manship follower, steering towards the player.
 */

#include "guest.h"
#include "vec3f.h"
#include "field_actor.h"

typedef signed int s32;
typedef signed char s8;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef float f32;
typedef double f64;
typedef signed short s16;

typedef struct PathData {
    s32 word_00;
    u8 pad_04[0x0C];
    s32 type_10;
    u8 pad_14[0x14];
    u32 scale_28;
    u8 pad_2C[0x0C];
    u32 base_38;
    s32 points_3C[1];
} PathData;

typedef struct RouteTable {
    s32 word_00;
    u8 pad_04[0x0C];
    u32 path_10;
    u8 pad_14[0x10];
    s32 mode_24;
    u32 scale_28;
    u8 pad_2C[0x0C];
    u32 base_38;
    s32 points_3C[1];
} RouteTable;

typedef struct Auxiliary {
    s32 count_00;
    u8 pad_04[4];
    s32 value_08;
} Auxiliary;

typedef struct Owner {
    u8 pad_00[0x10];
    GuestPtr table_10;
    u8 pad_14[8];
    GuestPtr auxiliary_1C;
} Owner;

typedef struct RouteGuard {
    s32 word_00;
} RouteGuard;

typedef struct State {
    u8 pad_000[8];
    s32 enabled_008;
    f32 scalars_00C[2];
    u8 pad_014[0x18];
    s32 field_02C;
    u8 pad_030[8];
    Vec3f position_038;
    s32 angles_044[3];
    u8 pad_050[0x9C];
    s32 field_0EC;
    u8 pad_0F0[0x10];
    GuestPtr resource_100;
    u8 pad_104[0xB8];
    GuestPtr handle_1BC;
    u8 pad_1C0[8];
    GuestPtr owner_1C8;
    u8 pad_1CC[0x20];
    u8 saved_blob_1EC[0x24];
    s32 waypoint_210;
    s32 direction_214;
    s32 table_index_218;
    u8 saved_state_21C;
    u8 pad_21D[0x0F];
    s32 saved_angles_22C[3];
    u8 pad_238[4];
    Vec3f saved_position_23C;
    u8 pad_248[4];
    Vec3f velocity_24C;
    u8 pad_258[4];
    GuestPtr snapshot_25C;
    GuestPtr route_guard_260;
} State;

typedef struct Task {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    State *payload_24;
} Task;

typedef struct SignedCursorShipRouteTaskState {
    u8 pad_000[8];
    s32 enabled_008;
    f32 scalars_00C[2];
    u8 pad_014[0x18];
    s32 field_02C;
    u8 pad_030[8];
    Vec3f position_038;
    s32 angles_044[3];
    u8 pad_050[0x9C];
    s32 field_0EC;
    u8 pad_0F0[0x10];
    GuestPtr resource_100;
    u8 pad_104[0x72];
    u16 flags_176;
    u8 pad_178[2];
    u16 id_17A;
    u8 pad_17C[0x40];
    GuestPtr handle_1BC;
    u8 pad_1C0[8];
    GuestPtr owner_1C8;
    u8 pad_1CC[0x20];
    u8 saved_blob_1EC[0x10];
    s16 cursor_lower_1FC;
    s16 cursor_1FE;
    u8 saved_blob_200[0x10];
    s32 waypoint_210;
    s32 direction_214;
    s32 table_index_218;
    u8 saved_state_21C;
    u8 pad_21D[0x0F];
    s32 saved_angles_22C[3];
    u8 pad_238[4];
    Vec3f saved_position_23C;
    u8 pad_248[4];
    Vec3f velocity_24C;
    u8 pad_258[4];
    GuestPtr snapshot_25C;
} SignedCursorShipRouteTaskState;

typedef struct SignedCursorShipRouteTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[6];
    f32 field_20;
    SignedCursorShipRouteTaskState *payload_24;
} SignedCursorShipRouteTaskTask;

typedef struct OwnerLink3 {
    s32 value_00;
} OwnerLink3;

typedef struct OwnerLink2 {
    u8 pad_00[0x0C];
    GuestPtr link_0C;
} OwnerLink2;

typedef struct OwnerLink1 {
    u8 pad_00[8];
    GuestPtr link_08;
} OwnerLink1;

typedef struct OwnerRoot {
    GuestPtr link_00;
} OwnerRoot;

typedef struct PursuerShipTaskOwner {
    u8 pad_00[4];
    u32 resource_04;
    u8 pad_08[8];
    GuestPtr table_10;
    u8 pad_14[8];
    GuestPtr auxiliary_1C;
    GuestPtr root_20;
} PursuerShipTaskOwner;

typedef struct PursuerShipTaskState {
    u8 pad_000[8];
    s32 enabled_008;
    f32 scalars_00C[2];
    u8 pad_014[0x18];
    s32 field_02C;
    u8 pad_030[8];
    Vec3f position_038;
    s32 angles_044[3];
    u8 pad_050[0x9C];
    s32 field_0EC;
    u8 pad_0F0[0x10];
    GuestPtr resource_100;
    u8 pad_104[0xB8];
    GuestPtr handle_1BC;
    u8 pad_1C0[8];
    GuestPtr owner_1C8;
    u8 pad_1CC[0x20];
    u8 saved_blob_1EC[0x24];
    s32 waypoint_210;
    s32 direction_214;
    s32 table_index_218;
    u8 saved_state_21C;
    u8 pad_21D[0x0F];
    s32 saved_angles_22C[3];
    u8 pad_238[4];
    Vec3f saved_position_23C;
    u8 pad_248[4];
    Vec3f velocity_24C;
    f32 field_258;
    GuestPtr snapshot_25C;
} PursuerShipTaskState;

typedef struct PursuerShipTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    PursuerShipTaskState *payload_24;
} PursuerShipTaskTask;

typedef struct RouteEntry {
    u32 word_00;
    u32 relative_04;
    u32 bit_selector_08;
    u32 byte_index_0C;
} RouteEntry;

typedef struct RestartingShipRouteTaskOwner {
    u8 pad_00[0x10];
    GuestPtr table_10;
    u8 pad_14[8];
    GuestPtr auxiliary_1C;
    u8 pad_20[0x34];
    f32 field_54;
} RestartingShipRouteTaskOwner;

typedef struct SixStateShipRouteTaskState {
    u8 pad_000[8];
    s32 enabled_008;
    f32 scalars_00C[2];
    u8 pad_014[0x18];
    s32 field_02C;
    u8 pad_030[8];
    Vec3f position_038;
    s32 angles_044[3];
    u8 pad_050[0x9C];
    s32 field_0EC;
    u8 pad_0F0[0x10];
    GuestPtr resource_100;
    u8 pad_104[0xB8];
    GuestPtr handle_1BC;
    u8 pad_1C0[8];
    GuestPtr owner_1C8;
    u8 pad_1CC[0x20];
    u8 saved_blob_1EC[0x24];
    s32 waypoint_210;
    s32 direction_214;
    s32 table_index_218;
    u8 saved_state_21C;
    u8 pad_21D[0x0F];
    s32 saved_angles_22C[3];
    u8 pad_238[4];
    Vec3f saved_position_23C;
    u8 pad_248[4];
    Vec3f velocity_24C;
    u8 pad_258[4];
    GuestPtr snapshot_25C;
} SixStateShipRouteTaskState;

typedef struct SixStateShipRouteTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    SixStateShipRouteTaskState *payload_24;
} SixStateShipRouteTaskTask;

typedef struct RouteCounterAdvanceInGroupTableOwner {
    unsigned char pad_00[0x10];
    unsigned int values_10 /* guest address: u32 * */;
} RouteCounterAdvanceInGroupTableOwner;

typedef struct FieldShipAimAtWaypointConfig {
    unsigned char pad_00[0x2C];
    u32 field_2C;
    s32 field_30;
    s32 field_34;
    unsigned char pad_38[0x04];
    s32 points_3C[1];
} FieldShipAimAtWaypointConfig;

typedef struct FieldShipAimAtWaypointOwner {
    unsigned char pad_00[0x10];
    GuestPtr field_10;
} FieldShipAimAtWaypointOwner;

typedef struct FieldShipAimAtWaypointObj {
    unsigned char pad_00[0x38];
    Vec3f position;
    s32 angle_44;
    s32 angle_48;
    s32 field_4C;
    unsigned char pad_50[0x178];
    GuestPtr owner_1C8;
    unsigned char pad_1CC[0x40];
    s32 angle_20C;
    s32 point_index_210;
    unsigned char pad_214[0x38];
    Vec3f direction_24C;
} FieldShipAimAtWaypointObj;

typedef struct PursuerSteerTowardShipConfig {
    unsigned char pad_00[0x2C];
    u32 field_2C;
    s32 field_30;
    s32 field_34;
} PursuerSteerTowardShipConfig;

typedef struct PursuerSteerTowardShipObj {
    unsigned char pad_00[0x38];
    Vec3f position;
    s32 angle_44;
    s32 angle_48;
    s32 field_4C;
    unsigned char pad_50[0x178];
    GuestPtr owner_1C8;
    unsigned char pad_1CC[0x40];
    s32 angle_20C;
    unsigned char pad_210[0x3C];
    Vec3f direction_24C;
} PursuerSteerTowardShipObj;

typedef struct FieldShipSteerWaypointsObj {
    unsigned char pad_00[0x38];
    Vec3f position;
    s32 angle_44;
    s32 angle_48;
    s32 field_4C;
    unsigned char pad_50[0x178];
    GuestPtr owner_1C8;
    unsigned char pad_1CC[0x40];
    s32 angle_20C;
    s32 waypoint_index;
    unsigned char pad_214[0x38];
    Vec3f direction_24C;
} FieldShipSteerWaypointsObj;

_Static_assert(__builtin_offsetof(RouteTable, path_10) == 0x10, "parameter word 3 is at +0x10");
_Static_assert(__builtin_offsetof(RouteTable, mode_24) == 0x24, "parameter word 8 is at +0x24");
_Static_assert(__builtin_offsetof(RouteTable, points_3C) == 0x3C, "parameter points start at +0x3C");
_Static_assert(__builtin_offsetof(Owner, table_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(Owner, auxiliary_1C) == 0x1C, "record chunk list is retail +0x1C");
_Static_assert(__builtin_offsetof(State, field_0EC) == 0x0EC, "actor +0xEC keeps its retail offset");
_Static_assert(__builtin_offsetof(State, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(State, handle_1BC) == 0x1BC, "actor descriptor slot is retail +0x1BC");
_Static_assert(__builtin_offsetof(State, owner_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(State, saved_blob_1EC) == 0x1EC, "actor saved block is retail +0x1EC");
_Static_assert(__builtin_offsetof(State, waypoint_210) == 0x210, "actor +0x210 keeps its retail offset");
_Static_assert(__builtin_offsetof(State, saved_state_21C) == 0x21C, "actor +0x21C keeps its retail offset");
_Static_assert(__builtin_offsetof(State, velocity_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(State, snapshot_25C) == 0x25C, "actor snapshot slot is retail +0x25C");
_Static_assert(__builtin_offsetof(State, route_guard_260) == 0x260, "actor guard slot is retail +0x260");
_Static_assert(sizeof(State) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Task, state_19) == 0x19, "task state stays at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(Task, payload_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(SignedCursorShipRouteTaskState, field_0EC) == 0x0EC, "actor +0xEC keeps its retail offset");
_Static_assert(__builtin_offsetof(SignedCursorShipRouteTaskState, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(SignedCursorShipRouteTaskState, id_17A) == 0x17A, "actor id stays at retail +0x17A");
_Static_assert(__builtin_offsetof(SignedCursorShipRouteTaskState, flags_176) == 0x176, "actor +0x176 keeps its retail offset");
_Static_assert(__builtin_offsetof(SignedCursorShipRouteTaskState, handle_1BC) == 0x1BC, "actor descriptor slot is retail +0x1BC");
_Static_assert(__builtin_offsetof(SignedCursorShipRouteTaskState, owner_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(SignedCursorShipRouteTaskState, saved_blob_1EC) == 0x1EC, "actor saved block is retail +0x1EC");
_Static_assert(__builtin_offsetof(SignedCursorShipRouteTaskState, cursor_1FE) == 0x1FE, "actor +0x1FE keeps its retail offset");
_Static_assert(__builtin_offsetof(SignedCursorShipRouteTaskState, waypoint_210) == 0x210, "actor +0x210 keeps its retail offset");
_Static_assert(__builtin_offsetof(SignedCursorShipRouteTaskState, saved_state_21C) == 0x21C, "actor +0x21C keeps its retail offset");
_Static_assert(__builtin_offsetof(SignedCursorShipRouteTaskState, velocity_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(SignedCursorShipRouteTaskState, snapshot_25C) == 0x25C, "actor snapshot slot is retail +0x25C");
_Static_assert(sizeof(SignedCursorShipRouteTaskState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(SignedCursorShipRouteTaskTask, state_19) == 0x19, "task state stays at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(SignedCursorShipRouteTaskTask, field_20) == 0x20, "task priority stays at +0x20 (task.h)");
_Static_assert(__builtin_offsetof(SignedCursorShipRouteTaskTask, payload_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(sizeof(OwnerLink2) == 0x10, "texture cache view ends at retail +0x10");
_Static_assert(sizeof(OwnerLink1) == 0xC, "texture name records are 12 bytes");
_Static_assert(__builtin_offsetof(PursuerShipTaskOwner, table_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(PursuerShipTaskOwner, auxiliary_1C) == 0x1C, "record chunk list is retail +0x1C");
_Static_assert(__builtin_offsetof(PursuerShipTaskOwner, root_20) == 0x20, "record texture list is retail +0x20");
_Static_assert(__builtin_offsetof(PursuerShipTaskState, field_0EC) == 0x0EC, "actor +0xEC keeps its retail offset");
_Static_assert(__builtin_offsetof(PursuerShipTaskState, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(PursuerShipTaskState, handle_1BC) == 0x1BC, "actor descriptor slot is retail +0x1BC");
_Static_assert(__builtin_offsetof(PursuerShipTaskState, owner_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(PursuerShipTaskState, saved_blob_1EC) == 0x1EC, "actor saved block is retail +0x1EC");
_Static_assert(__builtin_offsetof(PursuerShipTaskState, waypoint_210) == 0x210, "actor +0x210 keeps its retail offset");
_Static_assert(__builtin_offsetof(PursuerShipTaskState, saved_state_21C) == 0x21C, "actor +0x21C keeps its retail offset");
_Static_assert(__builtin_offsetof(PursuerShipTaskState, velocity_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(PursuerShipTaskState, snapshot_25C) == 0x25C, "actor snapshot slot is retail +0x25C");
_Static_assert(sizeof(PursuerShipTaskState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(PursuerShipTaskTask, state_19) == 0x19, "task state stays at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(PursuerShipTaskTask, payload_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(RestartingShipRouteTaskOwner, table_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(RestartingShipRouteTaskOwner, auxiliary_1C) == 0x1C, "record chunk list is retail +0x1C");
_Static_assert(__builtin_offsetof(RestartingShipRouteTaskOwner, field_54) == 0x54, "record rotation y is retail +0x54");
_Static_assert(__builtin_offsetof(SixStateShipRouteTaskState, field_0EC) == 0x0EC, "actor +0xEC keeps its retail offset");
_Static_assert(__builtin_offsetof(SixStateShipRouteTaskState, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(SixStateShipRouteTaskState, handle_1BC) == 0x1BC, "actor descriptor slot is retail +0x1BC");
_Static_assert(__builtin_offsetof(SixStateShipRouteTaskState, owner_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(SixStateShipRouteTaskState, saved_blob_1EC) == 0x1EC, "actor saved block is retail +0x1EC");
_Static_assert(__builtin_offsetof(SixStateShipRouteTaskState, waypoint_210) == 0x210, "actor +0x210 keeps its retail offset");
_Static_assert(__builtin_offsetof(SixStateShipRouteTaskState, saved_state_21C) == 0x21C, "actor +0x21C keeps its retail offset");
_Static_assert(__builtin_offsetof(SixStateShipRouteTaskState, velocity_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(SixStateShipRouteTaskState, snapshot_25C) == 0x25C, "actor snapshot slot is retail +0x25C");
_Static_assert(sizeof(SixStateShipRouteTaskState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(SixStateShipRouteTaskTask, state_19) == 0x19, "task state stays at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(SixStateShipRouteTaskTask, payload_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(FieldShipAimAtWaypointOwner, field_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(FieldShipAimAtWaypointObj, owner_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(FieldShipAimAtWaypointObj, angle_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(FieldShipAimAtWaypointObj, point_index_210) == 0x210, "actor +0x210 keeps its retail offset");
_Static_assert(__builtin_offsetof(FieldShipAimAtWaypointObj, direction_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(sizeof(FieldShipAimAtWaypointObj) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(PursuerSteerTowardShipObj, owner_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(PursuerSteerTowardShipObj, angle_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(PursuerSteerTowardShipObj, direction_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(sizeof(PursuerSteerTowardShipObj) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(FieldShipSteerWaypointsObj, owner_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(FieldShipSteerWaypointsObj, angle_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(FieldShipSteerWaypointsObj, waypoint_index) == 0x210, "actor +0x210 keeps its retail offset");
_Static_assert(__builtin_offsetof(FieldShipSteerWaypointsObj, direction_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(sizeof(FieldShipSteerWaypointsObj) <= 0x270, "the actor payload is 0x270 bytes");

extern const char guarded_ship_route_message[];
extern const char pursuer_ship_message1[];
extern const char pursuer_ship_message2[];
extern const char restarting_ship_route_message[];
extern const char six_state_ship_route_message[];
extern s32 sound_category_distances[];
extern s8 script_byte_variables[];
extern u32 event_flag_bits[];
extern f32 fog_near;
extern f32 fog_far;
extern void *pursuer_ship_marker_texture;
extern s32 discovery_box_inside_flags;
extern s32 pursuer_sound_timer;
extern s32 pursuer_marker_phase;
extern void (*field_ship_steer)(PursuerShipTaskState *state);
extern u32 route_ship_contact_active;
extern s32 pursuer_ship_marker_angle;
extern s32 player_ship_placed;
extern s32 player_input_diverted;
extern PursuerShipTaskState *player_actor;
extern f32 view_near;

extern void manship_record_store_or_release(u16 id, void *snapshot);
extern s32 manship_record_was_new(void);
extern void *manship_record_load(State *state, s32 size);
extern void route_task_release(Task *task);
extern s32 script_actor_step(State *state);
extern void actor_script_state_free(State *state);
extern void actor_script_state_create(Task *task);
extern s32 actor_poll_sync_record(State *state);
extern void clip_planes_pop(void);
extern void clip_planes_push(void);
extern void debug_print_compiled_out(const char *format, ...);
/* Port (--weather, src/features/worldmap/weather.cpp): whether a ship the game holds still for being over 1,200 units
 * off is near enough to be seen with the weather's longer sight, so that it is drawn where it waits. */
extern int skies_weather_far_ship(const f32 *position);
extern void route_object_draw_with_textures(State *state);
extern void *script_entry_select_number(u32 value);
extern s32 script_entry_test_number(u32 value);
extern void sound_effect_play(s32 first, s32 second, s32 third);
extern void collision_list_update_world(void *handle);
extern void texture_cache_release_list(void *resource, s32 mode);
extern void texture_cache_register_list(void *resource);
extern f64 fn_80262990(double value);
extern f64 fn_802629B0(double first, double second);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern f32 angle_cosine_16bit(s32 angle);
extern f32 angle_sine_16bit(s32 angle);
extern f32 math_signed_sqrt(double value);
extern void render_matrix_transform_direction(s32 matrix, Vec3f *src, Vec3f *dst);
extern f32 vector_dot_product(Vec3f *first, Vec3f *second);
extern void render_matrix_rotate_about_axis(s32 matrix, Vec3f *axis, s32 angle);
extern void render_matrix_set_identity(s32 matrix);
extern f32 vector_normalise(Vec3f *vector);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void view_set_near_far(f32 first, f32 second);
extern void *memcpy(void *destination, const void *source, u32 size);

void guarded_ship_route_task(Task *task);
void signed_cursor_ship_route_task(SignedCursorShipRouteTaskTask *task);
void pursuer_ship_task(PursuerShipTaskTask *task);
void restarting_ship_route_task(PursuerShipTaskTask *task);
void six_state_ship_route_task(SixStateShipRouteTaskTask *task);
s32 route_counter_advance_in_group(FieldActor *state);
void field_ship_aim_at_waypoint(FieldShipAimAtWaypointObj *obj);
void pursuer_steer_toward_ship(PursuerSteerTowardShipObj *obj);
void field_ship_steer_waypoints(FieldShipSteerWaypointsObj *obj);
void sound_category_nearest_distance(s32 category, f32 distance);

/* --- 0x800F9D58: the guarded ship route task --- */

#define OWNER(state) ((Owner *)HOST((state)->owner_1C8))

#define TABLE(state) ((RouteTable *)HOST(OWNER(state)->table_10))

#define AUXILIARY(state) ((Auxiliary *)HOST(OWNER(state)->auxiliary_1C))

#define HANDLE(state) HOST((state)->handle_1BC)

#define SNAPSHOT(state) HOST((state)->snapshot_25C)

#define MAX_VALUE(first, second) ((first) > (second) ? (first) : (second))

#define UPDATE_PROXIMITY(state, blocked)                                      \
    do {                                                                      \
        s32 category = (s32)TABLE(state)->path_10;                            \
        State *target = (*(State * *)&player_actor);                                         \
        if (target == 0) {                                                    \
            (blocked) = 1;                                                    \
        } else {                                                              \
            Vec3f delta;                                                       \
            f32 other;                                                        \
            delta.x = (state)->position_038.x - target->position_038.x;       \
            if (delta.x < 0.0f) delta.x = -delta.x;                          \
            delta.y = (state)->position_038.y - target->position_038.y;       \
            if (delta.y < 0.0f) delta.y = -delta.y;                          \
            delta.z = (state)->position_038.z - target->position_038.z;       \
            if (delta.z < 0.0f) delta.z = -delta.z;                          \
            other = 16800.0f - delta.x;                                  \
            delta.x = delta.x < other ? delta.x : other;                     \
            other = 14400.0f - delta.z;                                  \
            delta.z = delta.z < other ? delta.z : other;                     \
            if (delta.x > 1200.0f || delta.z > 1200.0f) {           \
                (blocked) = 1;                                                \
            } else {                                                          \
                sound_category_nearest_distance(category,                                         \
                    MAX_VALUE(delta.x, MAX_VALUE(delta.y, delta.z)));         \
                (blocked) = 0;                                                \
            }                                                                 \
        }                                                                     \
    } while (0)

/*
 * Departure from the decomp: the actor (the task's
 * 0x270-byte payload) keeps its retail layout, so its texture list (+0x100),
 * descriptor (+0x1BC), field record (+0x1C8), snapshot (+0x25C) and guard (+0x260) slots hold guest
 * addresses (guest.h), read through HOST(), and the id, saved block (+0x1EC..+0x25B,
 * copied as retail's 0x70 bytes), cursors and vectors stay at their retail offsets.
 * In the record, the parameter list (+0x10), chunk list (+0x1C) are guest
 * addresses (model_data.h); parameter word 3 (+0x10 of the list) is a u32
 * category, not the pointer the decomp declares, which moved the later words.
 * The task's state and slot 0 (host +0x28) are where the host header (task.h) has
 * them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Kills itself when the guard is set or the route's event flag is already used.
 * State 0 registers the texture list, creates the script state and restores the saved
 * block (manship_record_load) or starts on the path by its mode; states 1..3 accelerate,
 * cruise and brake along the path points while the player is near (sound_category_nearest_distance); 4
 * idles; 0xFF saves the block (manship_record_store_or_release), releases the textures and destroys the
 * task.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
void guarded_ship_route_task(Task *task)
{
    State *state = task->payload_24;

    if (((RouteGuard *)HOST(state->route_guard_260))->word_00 != 0) {
        task->state_19 = 0xFF;
    }
    clip_planes_push();
    fog_near = view_near;
    fog_far = -1200.0f;
    view_set_near_far(view_near, -1200.0f);

    switch (task->state_19) {
    case 0: {
        RouteTable *table;
        u32 *cursor;
        u32 *words;
        u32 cursor_value;
        u32 table_word;
        u32 upper_bound;

        {
            u32 *route_words = (u32 *)TABLE(state);
            u32 selector = route_words[route_words[0]];
            u32 route_used = event_flag_bits[selector >> 5] &
                (1U << (selector & 31));

            route_used = !!route_used;
            if (route_used != 0) {
                route_task_release(task);
                clip_planes_pop();
                goto done;
            }
        }
        state->saved_blob_1EC[0] = 1;
        texture_cache_register_list(HOST(state->resource_100));
        state->scalars_00C[0] = -1100.0f;
        state->scalars_00C[1] = -1200.0f;
        state->enabled_008 = 1;
        state->field_02C = 1;
        actor_script_state_create(task);

        state->field_0EC =
            AUXILIARY(state)->count_00 > 1
                ? AUXILIARY(state)->value_08
                : 0;

        state->snapshot_25C = GUEST(manship_record_load(state, 0x70));
        if (manship_record_was_new() != 0) {
            table = TABLE(state);
            switch (table->mode_24) {
            case 0:
                task->state_19 = 4;
                state->saved_state_21C = 4;
                if (state->handle_1BC != 0) {
                    collision_list_update_world(HANDLE(state));
                }
                route_object_draw_with_textures(state);
                clip_planes_pop();
                goto done;
            case 1:
            case 2:
                state->position_038.x = (f32)table->points_3C[0];
                state->position_038.y = (f32)table->points_3C[1];
                state->position_038.z = (f32)table->points_3C[2];
                state->waypoint_210 = 1;
                state->table_index_218 =
                    TABLE(state)->base_38 * 3 + 14;
                words = (u32 *)TABLE(state);
                cursor = words + state->table_index_218;
                table_word = words[0];
                cursor++;
                cursor_value = cursor[0];
                upper_bound = state->table_index_218 + cursor_value + 2;
                if (table_word < upper_bound) {
                    debug_print_compiled_out(guarded_ship_route_message);
                }
                state->velocity_24C.x = (f32)(0.01 *
                    (f64)angle_cosine_16bit(state->angles_044[1] - 0x4000));
                state->velocity_24C.z = (f32)(0.01 *
                    (f64)-angle_sine_16bit(state->angles_044[1] - 0x4000));
                field_ship_aim_at_waypoint(state);
                task->state_19 = 1;
                state->saved_state_21C = 1;
                break;
            default:
                break;
            }
        } else {
            memcpy(state->saved_blob_1EC, SNAPSHOT(state), 0x70);
            memcpy(&state->position_038, &state->saved_position_23C, 0x0C);
            memcpy(state->angles_044, state->saved_angles_22C, 0x0C);
            task->state_19 = state->saved_state_21C;
            goto common;
        }
        /* fall through */
    }

    case 1: {
        RouteTable *table;
        Vec3f direction;
        f32 distance;
        f32 speed;
        f32 threshold;
        s32 blocked;
        s32 point_index;
        s32 *points;

        UPDATE_PROXIMITY(state, blocked);
        if (blocked != 0) {
            if (script_actor_step(state) == 0 && skies_weather_far_ship(&state->position_038.x)) {
                route_object_draw_with_textures(state); /* skies */
            }
            goto common;
        }
        if (script_actor_step(state) != 0) {
            goto common;
        }

        point_index = state->waypoint_210 * 3;
        table = TABLE(state);
        points = table->points_3C;
        threshold = 0.01f * (f32)table->scale_28;
        speed = 0.0f;
        distance = math_signed_sqrt(
            (state->position_038.x - (f32)points[point_index]) *
            (state->position_038.x - (f32)points[point_index]) +
            (state->position_038.y - (f32)points[point_index + 1]) *
            (state->position_038.y - (f32)points[point_index + 1]) +
            (state->position_038.z - (f32)points[point_index + 2]) *
            (state->position_038.z - (f32)points[point_index + 2]));
        memcpy(&direction, &state->velocity_24C, 0x0C);
        if (direction.x != 0.0f || direction.y != 0.0f ||
            direction.z != 0.0f) {
            f32 acceleration;

            speed = vector_normalise(&direction);
            if (speed >= threshold) {
                task->state_19 = 2;
                state->saved_state_21C = 2;
            } else {
                acceleration = 0.01f;
                state->velocity_24C.x += acceleration * direction.x;
                state->velocity_24C.y += acceleration * direction.y;
                state->velocity_24C.z += acceleration * direction.z;
            }
            field_ship_steer_waypoints(state);
        } else {
            state->velocity_24C.x = (f32)(0.01 *
                (f64)angle_cosine_16bit(state->angles_044[1] - 0x4000));
            state->velocity_24C.z = (f32)(0.01 *
                (f64)-angle_sine_16bit(state->angles_044[1] - 0x4000));
            field_ship_aim_at_waypoint(state);
        }
        if (speed >= distance) {
            if (route_counter_advance_in_group(state) != 0) {
                task->state_19 = 3;
                state->saved_state_21C = 3;
            } else {
                task->state_19 = 2;
                state->saved_state_21C = 2;
            }
        }
        if (state->handle_1BC != 0) {
            collision_list_update_world(HANDLE(state));
        }
        route_object_draw_with_textures(state);
        goto common;
    }

    case 2: {
        RouteTable *table;
        Vec3f direction;
        f32 distance;
        f32 speed;
        s32 blocked;
        s32 point_index;
        s32 *points;

        UPDATE_PROXIMITY(state, blocked);
        if (blocked != 0) {
            if (script_actor_step(state) == 0 && skies_weather_far_ship(&state->position_038.x)) {
                route_object_draw_with_textures(state); /* skies */
            }
            goto common;
        }
        if (script_actor_step(state) != 0) {
            goto common;
        }
        point_index = state->waypoint_210 * 3;
        table = TABLE(state);
        points = table->points_3C;
        distance = math_signed_sqrt(
            (state->position_038.x - (f32)points[point_index]) *
            (state->position_038.x - (f32)points[point_index]) +
            (state->position_038.y - (f32)points[point_index + 1]) *
            (state->position_038.y - (f32)points[point_index + 1]) +
            (state->position_038.z - (f32)points[point_index + 2]) *
            (state->position_038.z - (f32)points[point_index + 2]));
        memcpy(&direction, &state->velocity_24C, 0x0C);
        speed = vector_normalise(&direction);
        field_ship_steer_waypoints(state);
        if (speed >= distance && route_counter_advance_in_group(state) != 0) {
            task->state_19 = 3;
            state->saved_state_21C = 3;
        }
        if (state->handle_1BC != 0) {
            collision_list_update_world(HANDLE(state));
        }
        route_object_draw_with_textures(state);
        goto common;
    }

    case 3: {
        RouteTable *table;
        Vec3f direction;
        f32 distance;
        f32 speed;
        f32 threshold;
        s32 blocked;
        s32 point_index;
        s32 *points;

        UPDATE_PROXIMITY(state, blocked);
        if (blocked != 0) {
            if (script_actor_step(state) == 0 && skies_weather_far_ship(&state->position_038.x)) {
                route_object_draw_with_textures(state); /* skies */
            }
            goto common;
        }
        if (script_actor_step(state) != 0) {
            goto common;
        }
        point_index = state->waypoint_210 * 3;
        table = TABLE(state);
        points = table->points_3C;
        distance = math_signed_sqrt(
            (state->position_038.x - (f32)points[point_index]) *
            (state->position_038.x - (f32)points[point_index]) +
            (state->position_038.y - (f32)points[point_index + 1]) *
            (state->position_038.y - (f32)points[point_index + 1]) +
            (state->position_038.z - (f32)points[point_index + 2]) *
            (state->position_038.z - (f32)points[point_index + 2]));
        memcpy(&direction, &state->velocity_24C, 0x0C);
        if (distance > 0.1f) {
            speed = vector_normalise(&direction);
            threshold = 30.0f * speed;
            if (threshold > distance) {
                f32 scale = distance / threshold;
                state->velocity_24C.x *= scale;
                state->velocity_24C.y *= scale;
                state->velocity_24C.z *= scale;
            }
        } else {
            route_counter_advance_in_group(state);
            task->state_19 = 1;
            state->saved_state_21C = 1;
        }
        field_ship_steer_waypoints(state);
        if (state->handle_1BC != 0) {
            collision_list_update_world(HANDLE(state));
        }
        route_object_draw_with_textures(state);
        goto common;
    }

    case 4: {
        s32 blocked;

        UPDATE_PROXIMITY(state, blocked);
        if (blocked != 0) {
            if (script_actor_step(state) == 0 && skies_weather_far_ship(&state->position_038.x)) {
                route_object_draw_with_textures(state); /* skies */
            }
            goto common;
        }
        if (script_actor_step(state) != 0) {
            goto common;
        }
        if (state->handle_1BC != 0) {
            collision_list_update_world(HANDLE(state));
        }
        route_object_draw_with_textures(state);
        goto common;
    }

    case 0xFF:
        if ((s8)state->saved_blob_1EC[0] != 0) {
            memcpy(state->saved_angles_22C, state->angles_044, 0x0C);
            memcpy(&state->saved_position_23C, &state->position_038, 0x0C);
            memcpy(SNAPSHOT(state), state->saved_blob_1EC, 0x70);
            manship_record_store_or_release(*(u16 *)((u8 *)state + 0x17A), SNAPSHOT(state));
            actor_script_state_free(state);
            texture_cache_release_list(HOST(state->resource_100), 0);
        }
        route_task_release(task);
        break;
    }

common:
    if (task->state_19 != 0xFF && actor_poll_sync_record(state) == 2) {
        task->state_19 = 0xFF;
    }
    clip_planes_pop();

done:
    return;
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x800FA9EC: the ship route task with a signed route cursor --- */

#define SIGNED_CURSOR_SHIP_ROUTE_TASK_UPDATE_PROXIMITY(state, blocked)                                      \
    do {                                                                      \
        s32 category = (s32)TABLE(state)->path_10;                            \
        SignedCursorShipRouteTaskState *target = (*(SignedCursorShipRouteTaskState * *)&player_actor);                                         \
        if (target == 0) {                                                    \
            (blocked) = 1;                                                    \
        } else {                                                              \
            Vec3f delta;                                                       \
            f32 other;                                                        \
            delta.x = (state)->position_038.x - target->position_038.x;       \
            if (delta.x < 0.0f) delta.x = -delta.x;                          \
            delta.y = (state)->position_038.y - target->position_038.y;       \
            if (delta.y < 0.0f) delta.y = -delta.y;                          \
            delta.z = (state)->position_038.z - target->position_038.z;       \
            if (delta.z < 0.0f) delta.z = -delta.z;                          \
            other = 16800.0f - delta.x;                                  \
            delta.x = delta.x < other ? delta.x : other;                     \
            other = 14400.0f - delta.z;                                  \
            delta.z = delta.z < other ? delta.z : other;                     \
            if (delta.x > 1200.0f || delta.z > 1200.0f) {           \
                (blocked) = 1;                                                \
            } else {                                                          \
                sound_category_nearest_distance(category,                                         \
                    MAX_VALUE(delta.x, MAX_VALUE(delta.y, delta.z)));         \
                (blocked) = 0;                                                \
            }                                                                 \
        }                                                                     \
    } while (0)

/*
 * Departure from the decomp: the actor (the task's
 * 0x270-byte payload) keeps its retail layout, so its texture list (+0x100),
 * descriptor (+0x1BC), field record (+0x1C8), snapshot (+0x25C) slots hold guest
 * addresses (guest.h), read through HOST(), and the id, saved block (+0x1EC..+0x25B,
 * copied as retail's 0x70 bytes), cursors and vectors stay at their retail offsets.
 * In the record, the parameter list (+0x10), chunk list (+0x1C) are guest
 * addresses (model_data.h); parameter word 3 (+0x10 of the list) is a u32
 * category, not the pointer the decomp declares, which moved the later words.
 * The task's state, priority and slot 0 (host +0x28) are where the host header (task.h) has
 * them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * SignedCursorShipRouteTaskState 0 registers the texture list, creates the script state and restores the saved
 * block (manship_record_load) or starts on the path by its mode; states 1..4 accelerate, cap,
 * brake and idle along the path points while the player is near; 0xFF saves the
 * block and releases the textures. Its common tail decodes the signed route cursor
 * (+0x1FE), skips used route bits and raises the nearby flag when the player is inside
 * the route word's box; completion clears the task's priority word.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
void signed_cursor_ship_route_task(SignedCursorShipRouteTaskTask *task)
{
    SignedCursorShipRouteTaskState *state = task->payload_24;

    clip_planes_push();
    fog_near = view_near;
    fog_far = -1200.0f;
    view_set_near_far(view_near, -1200.0f);

    switch (task->state_19) {
    case 0: {
        RouteTable *table;
        u32 *cursor;
        u32 *words;
        u32 cursor_value;

        texture_cache_register_list(HOST(state->resource_100));
        state->scalars_00C[0] = -1100.0f;
        state->scalars_00C[1] = -1200.0f;
        state->enabled_008 = 1;
        state->field_02C = 1;
        state->flags_176 |= 0x1000;
        task->field_20 = -60000.0f;
        actor_script_state_create(task);

        state->field_0EC =
            AUXILIARY(state)->count_00 > 1
                ? AUXILIARY(state)->value_08
                : 0;

        state->snapshot_25C = GUEST(manship_record_load(state, 0x70));
        if (manship_record_was_new() != 0) {
            table = TABLE(state);
            switch (table->mode_24) {
            case 0:
                task->state_19 = 4;
                state->saved_state_21C = 4;
                if (state->handle_1BC != 0) {
                    collision_list_update_world(HANDLE(state));
                }
                route_object_draw_with_textures(state);
                clip_planes_pop();
                goto done;
            case 1:
            case 2:
                state->position_038.x = (f32)table->points_3C[0];
                state->position_038.y = (f32)table->points_3C[1];
                state->position_038.z = (f32)table->points_3C[2];
                state->waypoint_210 = 1;
                state->table_index_218 =
                    TABLE(state)->base_38 * 3 + 14;
                words = (u32 *)TABLE(state);
                cursor = words + state->table_index_218;
                cursor++;
                cursor_value = cursor[0];
                state->cursor_1FE =
                    state->table_index_218 + cursor_value + 3;
                state->cursor_lower_1FC = state->cursor_1FE - 15;
                state->velocity_24C.x = (f32)(0.01 *
                    (f64)angle_cosine_16bit(state->angles_044[1] - 0x4000));
                state->velocity_24C.z = (f32)(0.01 *
                    (f64)-angle_sine_16bit(state->angles_044[1] - 0x4000));
                field_ship_aim_at_waypoint(state);
                task->state_19 = 1;
                state->saved_state_21C = 1;
                break;
            default:
                break;
            }
        } else {
            memcpy(state->saved_blob_1EC, SNAPSHOT(state), 0x70);
            memcpy(&state->position_038, &state->saved_position_23C, 0x0C);
            memcpy(state->angles_044, state->saved_angles_22C, 0x0C);
            task->state_19 = state->saved_state_21C;
            goto common;
        }
        /* fall through */
    }

    case 1: {
        RouteTable *table;
        Vec3f direction;
        f32 distance;
        f32 speed;
        f32 threshold;
        s32 blocked;
        s32 point_index;
        s32 *points;

        SIGNED_CURSOR_SHIP_ROUTE_TASK_UPDATE_PROXIMITY(state, blocked);
        if (blocked != 0) {
            if (script_actor_step(state) == 0 && skies_weather_far_ship(&state->position_038.x)) {
                route_object_draw_with_textures(state); /* skies */
            }
            goto common;
        }
        if (script_actor_step(state) != 0) {
            goto common;
        }

        point_index = state->waypoint_210 * 3;
        table = TABLE(state);
        points = table->points_3C;
        threshold = 0.01f * (f32)table->scale_28;
        speed = 0.0f;
        distance = math_signed_sqrt(
            (state->position_038.x - (f32)points[point_index]) *
            (state->position_038.x - (f32)points[point_index]) +
            (state->position_038.y - (f32)points[point_index + 1]) *
            (state->position_038.y - (f32)points[point_index + 1]) +
            (state->position_038.z - (f32)points[point_index + 2]) *
            (state->position_038.z - (f32)points[point_index + 2]));
        memcpy(&direction, &state->velocity_24C, 0x0C);
        if (direction.x != 0.0f || direction.y != 0.0f ||
            direction.z != 0.0f) {
            f32 acceleration;

            speed = vector_normalise(&direction);
            if (speed >= threshold) {
                task->state_19 = 2;
                state->saved_state_21C = 2;
            } else {
                acceleration = 0.01f;
                state->velocity_24C.x += acceleration * direction.x;
                state->velocity_24C.y += acceleration * direction.y;
                state->velocity_24C.z += acceleration * direction.z;
            }
            field_ship_steer_waypoints(state);
        } else {
            state->velocity_24C.x = (f32)(0.01 *
                (f64)angle_cosine_16bit(state->angles_044[1] - 0x4000));
            state->velocity_24C.z = (f32)(0.01 *
                (f64)-angle_sine_16bit(state->angles_044[1] - 0x4000));
            field_ship_aim_at_waypoint(state);
        }
        if (speed >= distance) {
            if (route_counter_advance_in_group(state) != 0) {
                task->state_19 = 3;
                state->saved_state_21C = 3;
            } else {
                task->state_19 = 2;
                state->saved_state_21C = 2;
            }
        }
        if (state->handle_1BC != 0) {
            collision_list_update_world(HANDLE(state));
        }
        route_object_draw_with_textures(state);
        goto common;
    }

    case 2: {
        RouteTable *table;
        Vec3f direction;
        f32 distance;
        f32 speed;
        s32 blocked;
        s32 point_index;
        s32 *points;

        SIGNED_CURSOR_SHIP_ROUTE_TASK_UPDATE_PROXIMITY(state, blocked);
        if (blocked != 0) {
            if (script_actor_step(state) == 0 && skies_weather_far_ship(&state->position_038.x)) {
                route_object_draw_with_textures(state); /* skies */
            }
            goto common;
        }
        if (script_actor_step(state) != 0) {
            goto common;
        }
        point_index = state->waypoint_210 * 3;
        table = TABLE(state);
        points = table->points_3C;
        distance = math_signed_sqrt(
            (state->position_038.x - (f32)points[point_index]) *
            (state->position_038.x - (f32)points[point_index]) +
            (state->position_038.y - (f32)points[point_index + 1]) *
            (state->position_038.y - (f32)points[point_index + 1]) +
            (state->position_038.z - (f32)points[point_index + 2]) *
            (state->position_038.z - (f32)points[point_index + 2]));
        memcpy(&direction, &state->velocity_24C, 0x0C);
        speed = vector_normalise(&direction);
        field_ship_steer_waypoints(state);
        if (speed >= distance && route_counter_advance_in_group(state) != 0) {
            task->state_19 = 3;
            state->saved_state_21C = 3;
        }
        if (state->handle_1BC != 0) {
            collision_list_update_world(HANDLE(state));
        }
        route_object_draw_with_textures(state);
        goto common;
    }

    case 3: {
        RouteTable *table;
        Vec3f direction;
        f32 distance;
        f32 speed;
        f32 threshold;
        s32 blocked;
        s32 point_index;
        s32 *points;

        SIGNED_CURSOR_SHIP_ROUTE_TASK_UPDATE_PROXIMITY(state, blocked);
        if (blocked != 0) {
            if (script_actor_step(state) == 0 && skies_weather_far_ship(&state->position_038.x)) {
                route_object_draw_with_textures(state); /* skies */
            }
            goto common;
        }
        if (script_actor_step(state) != 0) {
            goto common;
        }
        point_index = state->waypoint_210 * 3;
        table = TABLE(state);
        points = table->points_3C;
        distance = math_signed_sqrt(
            (state->position_038.x - (f32)points[point_index]) *
            (state->position_038.x - (f32)points[point_index]) +
            (state->position_038.y - (f32)points[point_index + 1]) *
            (state->position_038.y - (f32)points[point_index + 1]) +
            (state->position_038.z - (f32)points[point_index + 2]) *
            (state->position_038.z - (f32)points[point_index + 2]));
        memcpy(&direction, &state->velocity_24C, 0x0C);
        if (distance > 0.1f) {
            speed = vector_normalise(&direction);
            threshold = 30.0f * speed;
            if (threshold > distance) {
                f32 scale = distance / threshold;
                state->velocity_24C.x *= scale;
                state->velocity_24C.y *= scale;
                state->velocity_24C.z *= scale;
            }
        } else {
            route_counter_advance_in_group(state);
            task->state_19 = 1;
            state->saved_state_21C = 1;
        }
        field_ship_steer_waypoints(state);
        if (state->handle_1BC != 0) {
            collision_list_update_world(HANDLE(state));
        }
        route_object_draw_with_textures(state);
        goto common;
    }

    case 4: {
        s32 blocked;

        SIGNED_CURSOR_SHIP_ROUTE_TASK_UPDATE_PROXIMITY(state, blocked);
        if (blocked != 0) {
            if (script_actor_step(state) == 0 && skies_weather_far_ship(&state->position_038.x)) {
                route_object_draw_with_textures(state); /* skies */
            }
            goto common;
        }
        if (script_actor_step(state) != 0) {
            goto common;
        }
        if (state->handle_1BC != 0) {
            collision_list_update_world(HANDLE(state));
        }
        route_object_draw_with_textures(state);
        goto common;
    }

    case 0xFF:
        memcpy(state->saved_angles_22C, state->angles_044, 0x0C);
        memcpy(&state->saved_position_23C, &state->position_038, 0x0C);
        memcpy(SNAPSHOT(state), state->saved_blob_1EC, 0x70);
        manship_record_store_or_release(state->id_17A, SNAPSHOT(state));
        actor_script_state_free(state);
        texture_cache_release_list(HOST(state->resource_100), 0);
        route_task_release(task);
        break;
    }

common:
    clip_planes_pop();
    {
        u32 *route_words = (u32 *)TABLE(state);
        s32 cursor = state->cursor_1FE;
        u32 route_word = route_words[cursor] + 0xB54;
        u32 used = event_flag_bits[route_word >> 5] &
            (1U << (route_word & 31));

        used = !!used;

        if (used == 0) {
            SignedCursorShipRouteTaskState *target = (*(SignedCursorShipRouteTaskState * *)&player_actor);
            f32 radius = (f32)(u32)route_words[cursor - 1];

            if (target == 0) {
                goto done;
            }
            if (state->position_038.x + radius > target->position_038.x &&
                state->position_038.x - radius < target->position_038.x &&
                state->position_038.z + radius > target->position_038.z &&
                state->position_038.z - radius < target->position_038.z &&
                state->position_038.y + radius > target->position_038.y &&
                state->position_038.y - radius < target->position_038.y) {
                discovery_box_inside_flags |= 1;
            }
        }
    }
    if (task->state_19 != 0xFF && actor_poll_sync_record(state) == 2) {
        task->state_19 = 0xFF;
        task->field_20 = 0.0f;
    }

done:
    return;
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x800FB6F4: a pursuer: hunts the ship inside its territory and starts its script on contact --- */

#define PURSUER_SHIP_TASK_UPDATE_PROXIMITY(state, blocked)                                      \
    do {                                                                      \
        s32 category = (s32)TABLE(state)->path_10;                            \
        PursuerShipTaskState *target = player_actor;                                         \
        if (target == 0) {                                                    \
            (blocked) = 1;                                                    \
        } else {                                                              \
            Vec3f delta;                                                       \
            f32 other;                                                        \
            delta.x = (state)->position_038.x - target->position_038.x;       \
            if (delta.x < 0.0f) delta.x = -delta.x;                          \
            delta.y = (state)->position_038.y - target->position_038.y;       \
            if (delta.y < 0.0f) delta.y = -delta.y;                          \
            delta.z = (state)->position_038.z - target->position_038.z;       \
            if (delta.z < 0.0f) delta.z = -delta.z;                          \
            other = 16800.0f - delta.x;                                  \
            delta.x = delta.x < other ? delta.x : other;                     \
            other = 14400.0f - delta.z;                                  \
            delta.z = delta.z < other ? delta.z : other;                     \
            if (delta.x > 1200.0f || delta.z > 1200.0f) {           \
                (blocked) = 1;                                                \
            } else {                                                          \
                sound_category_nearest_distance(category,                                         \
                    MAX_VALUE(delta.x, MAX_VALUE(delta.y, delta.z)));         \
                (blocked) = 0;                                                \
            }                                                                 \
        }                                                                     \
    } while (0)

#define PURSUER_SHIP_TASK_OWNER(state) ((PursuerShipTaskOwner *)HOST((state)->owner_1C8))

#define ABS_VALUE(value) ((value) < 0.0f ? -(value) : (value))

#define ROUTE_X_PERIOD 16800.0f

#define ROUTE_Z_PERIOD 14400.0f

/*
 * Departure from the decomp: the actor (the task's
 * 0x270-byte payload) keeps its retail layout, so its texture list (+0x100),
 * descriptor (+0x1BC), field record (+0x1C8), snapshot (+0x25C) slots hold guest
 * addresses (guest.h), read through HOST(), and the id, saved block (+0x1EC..+0x25B,
 * copied as retail's 0x70 bytes), cursors and vectors stay at their retail offsets.
 * In the record, the parameter list (+0x10), chunk list (+0x1C) and texture list (+0x20) are guest
 * addresses (model_data.h) and +0x04 is the u32 key script_entry_test_number/script_entry_select_number take (declared
 * here as their definitions are, where the decomp passed an 8-byte pointer); parameter word 3 (+0x10 of the list) is a u32
 * category, not the pointer the decomp declares, which moved the later words. The texture list's entries, name records and cache records hold guest addresses as the
 * texture overrides read them (render_texture_bind_current_list); field_ship_steer is a host function
 * pointer (config/retail_data.json). pursuer_ship_marker_texture is laid out as the void * camera_angle_panel_display
 * declares: the texture key published there is widened into the whole pointer (sign
 * kept, so camera_angle_panel_display's -1 test and the key render_texture_bind_by_key takes read back), where the
 * decomp stored 4 bytes as an s32.
 * The task's state and slot 0 (host +0x28) are where the host header (task.h) has
 * them.
 * The SDK's atan2 is declared with the double parameters the bridge defines
 * (decision 0013).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Stops when the route's event flag is set. Near the route's end it switches the
 * movement hook to pursuer_steer_toward_ship, starts the record's script once in range, plays the
 * proximity sound and publishes the bearing and the texture's value; elsewhere it
 * uses field_ship_steer_waypoints. PursuerShipTaskState 0 registers the textures, creates the script state and
 * restores the saved block or starts on the path; states 1..3 move along the path; 5
 * waits for the player to leave; 0xFF saves the block (when there is one), releases
 * the textures and destroys the task.
 */

/* The route table is a count-prefixed word array: words[0] is the index of
 * the last word, and the tail holds the route flag, trigger distances and
 * the end point. */
static inline u32 *route_table_words(PursuerShipTaskState *state)
{
    return (u32 *)TABLE(state);
}

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
void pursuer_ship_task(PursuerShipTaskTask *task)
{
    PursuerShipTaskState *state = task->payload_24;
    u32 *words = route_table_words(state);
    u32 end_index = words[0];
    u32 route_word = words[end_index - 5];
    u32 route_used;
    f32 distance;
    f32 offset_x;
    f32 offset_z;

    route_used = event_flag_bits[route_word >> 5] &
        (1U << (route_word & 31));
    route_used = (u32)(-route_used | route_used) >> 31;
    if (route_used != 0) {
        task->state_19 = 0xFF;
    } else {
        f32 route_y;
        Vec3f delta;
        f32 other;

        if (player_actor == 0) {
            return;
        }
        if (task->state_19 != 0xFF && player_ship_placed == 0) {
            return;
        }

        /* The route point's x/z are read into the offset variables, which
         * then receive the wrapped distances (retail keeps the converted
         * route z in f29, the register of the z offset). */
        offset_x = (f32)(s32)words[end_index - 2];
        route_y = (f32)(s32)words[end_index - 1];
        offset_z = (f32)(s32)words[end_index];

        delta.x = player_actor->position_038.x - offset_x;
        if (delta.x < 0.0f) {
            delta.x = -delta.x;
        }
        delta.z = player_actor->position_038.z - offset_z;
        if (delta.z < 0.0f) {
            delta.z = -delta.z;
        }
        other = ROUTE_X_PERIOD - delta.x;
        delta.x = delta.x < other ? delta.x : other;
        offset_x = delta.x;
        other = ROUTE_Z_PERIOD - delta.z;
        delta.z = delta.z < other ? delta.z : other;
        offset_z = delta.z;
        delta.y = player_actor->position_038.y - route_y;
        if (delta.y < 0.0f) {
            delta.y = -delta.y;
        }
        delta.x = MAX_VALUE(delta.x, MAX_VALUE(delta.y, delta.z));

        if (delta.x < (f32)words[end_index - 4]) {
            field_ship_steer = pursuer_steer_toward_ship;

            offset_x = player_actor->position_038.x -
                state->position_038.x;
            if (offset_x < -8400.0f) {
                offset_x += 16800.0f;
            } else if (offset_x > 8400.0f) {
                offset_x -= 16800.0f;
            }
            offset_z = player_actor->position_038.z -
                state->position_038.z;
            if (offset_z < -7200.0f) {
                offset_z += 14400.0f;
            } else if (offset_z > 7200.0f) {
                offset_z -= 14400.0f;
            }
            /* ABS_VALUE evaluates the difference once per operand; retail
             * computes it into the distance register and negates in place. */
            distance = ABS_VALUE(player_actor->position_038.y - state->position_038.y);
            distance = MAX_VALUE(ABS_VALUE(offset_x),
                MAX_VALUE(ABS_VALUE(distance),
                    ABS_VALUE(offset_z)));

            if (task->state_19 > 1 && task->state_19 < 5 &&
                (event_flag_bits[34] & 0x8000) == 0) {
                u32 *current_words = route_table_words(state);
                if (distance < (f32)current_words[current_words[0] - 3] &&
                    player_input_diverted == 0) {
                    player_input_diverted = 1;
                    if (script_entry_test_number(PURSUER_SHIP_TASK_OWNER(state)->resource_04) != 0) {
                        state->field_258 = 1.0f;
                        route_ship_contact_active = 1;
                        script_entry_select_number(PURSUER_SHIP_TASK_OWNER(state)->resource_04);
                    } else {
                        debug_print_compiled_out(pursuer_ship_message1);
                    }
                }

                pursuer_sound_timer++;
                if ((f32)(pursuer_sound_timer * 7) > distance) {
                    pursuer_sound_timer = 0;
                    sound_effect_play(8, 5, 14);
                }

                pursuer_marker_phase++;
                switch (pursuer_marker_phase) {
                case 1:
                case 2: {
                    s32 angle;
                    s32 stationary = 0;
                    if (0.0f == offset_z && 0.0f == offset_x) {
                        stationary = 1;
                    }
                    if (stationary != 0) {
                        angle = 0;
                    } else {
                        angle = (s32)(10430.378f *
                            (f32)fn_802629B0(offset_x, offset_z));
                    }
                    angle = player_actor->angles_044[1] - angle + 0x4000;
                    if (task->state_19 != 0) {
                        pursuer_ship_marker_texture = (void *)(__INTPTR_TYPE__)((OwnerLink3 *)HOST(
                            ((OwnerLink2 *)HOST(((OwnerLink1 *)HOST(((OwnerRoot *)HOST(
                                PURSUER_SHIP_TASK_OWNER(state)->root_20))->link_00))->link_08))->link_0C))->value_00;
                        pursuer_ship_marker_angle = angle;
                    }
                    break;
                }
                case 4:
                    pursuer_marker_phase = 0;
                    break;
                default:
                    break;
                }
            }
        } else {
            field_ship_steer = field_ship_steer_waypoints;
        }
    }

    clip_planes_push();
    fog_near = view_near;
    fog_far = -1200.0f;
    view_set_near_far(view_near, -1200.0f);

    switch (task->state_19) {
    case 0: {
        RouteTable *table;
        u32 *cursor;
        u32 *words;
        u32 cursor_value;
        u32 table_word;
        u32 upper_bound;

        if (state->resource_100 != 0) {
            texture_cache_register_list(HOST(state->resource_100));
        }
        if (PURSUER_SHIP_TASK_OWNER(state)->root_20 != 0) {
            texture_cache_register_list(HOST(PURSUER_SHIP_TASK_OWNER(state)->root_20));
        }
        state->scalars_00C[0] = -1100.0f;
        state->scalars_00C[1] = -1200.0f;
        state->enabled_008 = 1;
        state->field_02C = 1;
        actor_script_state_create(task);

        state->field_0EC =
            AUXILIARY(state)->count_00 > 1
                ? AUXILIARY(state)->value_08
                : 0;

        state->snapshot_25C = GUEST(manship_record_load(state, 0x70));
        if (manship_record_was_new() != 0) {
            table = TABLE(state);
            switch (table->mode_24) {
            case 0:
                task->state_19 = 4;
                state->saved_state_21C = 4;
                if (state->handle_1BC != 0) {
                    collision_list_update_world(HANDLE(state));
                }
                route_object_draw_with_textures(state);
                clip_planes_pop();
                return;
            case 1:
            case 2:
                state->position_038.x = (f32)table->points_3C[0];
                state->position_038.y = (f32)table->points_3C[1];
                state->position_038.z = (f32)table->points_3C[2];
                state->waypoint_210 = 1;
                state->table_index_218 =
                    TABLE(state)->base_38 * 3 + 14;
                words = (u32 *)TABLE(state);
                cursor = words + state->table_index_218;
                table_word = words[0];
                cursor++;
                cursor_value = cursor[0];
                upper_bound = state->table_index_218 + cursor_value + 7;
                if (table_word != upper_bound) {
                    debug_print_compiled_out(pursuer_ship_message2);
                }
                state->velocity_24C.x = (f32)(0.01 *
                    (f64)angle_cosine_16bit(state->angles_044[1] - 0x4000));
                state->velocity_24C.z = (f32)(0.01 *
                    (f64)-angle_sine_16bit(state->angles_044[1] - 0x4000));
                field_ship_aim_at_waypoint(state);
                task->state_19 = 1;
                state->saved_state_21C = 1;
                break;
            default:
                break;
            }
        } else {
            memcpy(state->saved_blob_1EC, SNAPSHOT(state), 0x70);
            memcpy(&state->position_038, &state->saved_position_23C, 0x0C);
            memcpy(state->angles_044, state->saved_angles_22C, 0x0C);
            if (route_ship_contact_active != 0) {
                task->state_19 = 5;
            } else {
                task->state_19 = state->saved_state_21C;
            }
            break;
        }
        /* fall through */
    }

    case 1: {
        RouteTable *table;
        Vec3f direction;
        f32 distance;
        f32 speed;
        f32 threshold;
        s32 blocked;
        s32 point_index;
        s32 *points;

        PURSUER_SHIP_TASK_UPDATE_PROXIMITY(state, blocked);
        if (blocked != 0) {
            if (script_actor_step(state) == 0 && skies_weather_far_ship(&state->position_038.x)) {
                route_object_draw_with_textures(state); /* skies */
            }
            break;
        }
        if (script_actor_step(state) != 0) {
            break;
        }

        point_index = state->waypoint_210 * 3;
        table = TABLE(state);
        points = table->points_3C;
        threshold = 0.01f * (f32)table->scale_28;
        speed = 0.0f;
        distance = math_signed_sqrt(
            (state->position_038.x - (f32)points[point_index]) *
            (state->position_038.x - (f32)points[point_index]) +
            (state->position_038.y - (f32)points[point_index + 1]) *
            (state->position_038.y - (f32)points[point_index + 1]) +
            (state->position_038.z - (f32)points[point_index + 2]) *
            (state->position_038.z - (f32)points[point_index + 2]));
        memcpy(&direction, &state->velocity_24C, 0x0C);
        if (direction.x != 0.0f || direction.y != 0.0f ||
            direction.z != 0.0f) {
            f32 acceleration;

            speed = vector_normalise(&direction);
            if (speed >= threshold) {
                task->state_19 = 2;
                state->saved_state_21C = 2;
            } else {
                acceleration = 0.01f;
                state->velocity_24C.x += acceleration * direction.x;
                state->velocity_24C.y += acceleration * direction.y;
                state->velocity_24C.z += acceleration * direction.z;
            }
            field_ship_steer(state);
        } else {
            state->velocity_24C.x = (f32)(0.01 *
                (f64)angle_cosine_16bit(state->angles_044[1] - 0x4000));
            state->velocity_24C.z = (f32)(0.01 *
                (f64)-angle_sine_16bit(state->angles_044[1] - 0x4000));
            field_ship_aim_at_waypoint(state);
        }
        if (speed >= distance) {
            if (route_counter_advance_in_group(state) != 0) {
                task->state_19 = 3;
                state->saved_state_21C = 3;
            } else {
                task->state_19 = 2;
                state->saved_state_21C = 2;
            }
        }
        if (state->handle_1BC != 0) {
            collision_list_update_world(HANDLE(state));
        }
        route_object_draw_with_textures(state);
        break;
    }

    case 2: {
        RouteTable *table;
        Vec3f direction;
        f32 distance;
        f32 speed;
        s32 blocked;
        s32 point_index;
        s32 *points;

        PURSUER_SHIP_TASK_UPDATE_PROXIMITY(state, blocked);
        if (blocked != 0) {
            if (script_actor_step(state) == 0 && skies_weather_far_ship(&state->position_038.x)) {
                route_object_draw_with_textures(state); /* skies */
            }
            break;
        }
        if (script_actor_step(state) != 0) {
            break;
        }
        point_index = state->waypoint_210 * 3;
        table = TABLE(state);
        points = table->points_3C;
        distance = math_signed_sqrt(
            (state->position_038.x - (f32)points[point_index]) *
            (state->position_038.x - (f32)points[point_index]) +
            (state->position_038.y - (f32)points[point_index + 1]) *
            (state->position_038.y - (f32)points[point_index + 1]) +
            (state->position_038.z - (f32)points[point_index + 2]) *
            (state->position_038.z - (f32)points[point_index + 2]));
        memcpy(&direction, &state->velocity_24C, 0x0C);
        speed = vector_normalise(&direction);
        field_ship_steer(state);
        if (speed >= distance && route_counter_advance_in_group(state) != 0) {
            task->state_19 = 3;
            state->saved_state_21C = 3;
        }
        if (state->handle_1BC != 0) {
            collision_list_update_world(HANDLE(state));
        }
        route_object_draw_with_textures(state);
        break;
    }

    case 3: {
        RouteTable *table;
        Vec3f direction;
        f32 distance;
        f32 speed;
        f32 threshold;
        s32 blocked;
        s32 point_index;
        s32 *points;

        PURSUER_SHIP_TASK_UPDATE_PROXIMITY(state, blocked);
        if (blocked != 0) {
            if (script_actor_step(state) == 0 && skies_weather_far_ship(&state->position_038.x)) {
                route_object_draw_with_textures(state); /* skies */
            }
            break;
        }
        if (script_actor_step(state) != 0) {
            break;
        }
        point_index = state->waypoint_210 * 3;
        table = TABLE(state);
        points = table->points_3C;
        distance = math_signed_sqrt(
            (state->position_038.x - (f32)points[point_index]) *
            (state->position_038.x - (f32)points[point_index]) +
            (state->position_038.y - (f32)points[point_index + 1]) *
            (state->position_038.y - (f32)points[point_index + 1]) +
            (state->position_038.z - (f32)points[point_index + 2]) *
            (state->position_038.z - (f32)points[point_index + 2]));
        memcpy(&direction, &state->velocity_24C, 0x0C);
        if (distance > 0.1f) {
            speed = vector_normalise(&direction);
            threshold = 30.0f * speed;
            if (threshold > distance) {
                f32 scale = distance / threshold;
                state->velocity_24C.x *= scale;
                state->velocity_24C.y *= scale;
                state->velocity_24C.z *= scale;
            }
        } else {
            route_counter_advance_in_group(state);
            task->state_19 = 1;
            state->saved_state_21C = 1;
        }
        field_ship_steer(state);
        if (state->handle_1BC != 0) {
            collision_list_update_world(HANDLE(state));
        }
        route_object_draw_with_textures(state);
        break;
    }

    case 4: {
        s32 blocked;

        PURSUER_SHIP_TASK_UPDATE_PROXIMITY(state, blocked);
        if (blocked != 0) {
            if (script_actor_step(state) == 0 && skies_weather_far_ship(&state->position_038.x)) {
                route_object_draw_with_textures(state); /* skies */
            }
            break;
        }
        if (script_actor_step(state) != 0) {
            break;
        }
        if (state->handle_1BC != 0) {
            collision_list_update_world(HANDLE(state));
        }
        route_object_draw_with_textures(state);
        break;
    }

    case 5:
        script_actor_step(state);
        if (offset_x > 1500.0f ||
            offset_z > 1500.0f) {
            state->field_258 = 0.0f;
            route_ship_contact_active = 0;
            task->state_19 = state->saved_state_21C;
        }
        break;

    case 0xFF:
        memcpy(state->saved_angles_22C, state->angles_044, 0x0C);
        memcpy(&state->saved_position_23C, &state->position_038, 0x0C);
        if (state->snapshot_25C != 0) {
            memcpy(SNAPSHOT(state), state->saved_blob_1EC, 0x70);
            manship_record_store_or_release(*(u16 *)((u8 *)state + 0x17A), SNAPSHOT(state));
        }
        actor_script_state_free(state);
        if (state->resource_100 != 0) {
            texture_cache_release_list(HOST(state->resource_100), 0);
        }
        if (PURSUER_SHIP_TASK_OWNER(state)->root_20 != 0) {
            texture_cache_release_list(HOST(PURSUER_SHIP_TASK_OWNER(state)->root_20), 0);
        }
        route_task_release(task);
        break;
    }

    if (task->state_19 != 0xFF && actor_poll_sync_record(state) == 2) {
        task->state_19 = 0xFF;
    }
    clip_planes_pop();

}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x800FC8EC: the ship route task with restarts --- */

#define RESTARTING_SHIP_ROUTE_TASK_UPDATE_PROXIMITY(state, blocked)                                      \
    do {                                                                      \
        s32 category = (s32)TABLE(state)->path_10;                            \
        PursuerShipTaskState *target = player_actor;                                         \
        if (target == 0) {                                                    \
            (blocked) = 1;                                                    \
        } else {                                                              \
            Vec3f delta;                                                       \
            f32 other;                                                        \
            delta.x = (state)->position_038.x - target->position_038.x;       \
            if (delta.x < 0.0f) delta.x = -delta.x;                          \
            delta.y = (state)->position_038.y - target->position_038.y;       \
            if (delta.y < 0.0f) delta.y = -delta.y;                          \
            delta.z = (state)->position_038.z - target->position_038.z;       \
            if (delta.z < 0.0f) delta.z = -delta.z;                          \
            other = 16800.0f - delta.x;                                  \
            delta.x = delta.x < other ? delta.x : other;                     \
            other = 14400.0f - delta.z;                                  \
            delta.z = delta.z < other ? delta.z : other;                     \
            if (delta.x > 1200.0f || delta.z > 1200.0f) {           \
                (blocked) = 1;                                                \
            } else {                                                          \
                sound_category_nearest_distance(category,                                         \
                    MAX_VALUE(delta.x, MAX_VALUE(delta.y, delta.z)));         \
                (blocked) = 0;                                                \
            }                                                                 \
        }                                                                     \
    } while (0)

#define RESTARTING_SHIP_ROUTE_TASK_OWNER(state) ((RestartingShipRouteTaskOwner *)HOST((state)->owner_1C8))

/*
 * Departure from the decomp: the actor (the task's
 * 0x270-byte payload) keeps its retail layout, so its texture list (+0x100),
 * descriptor (+0x1BC), field record (+0x1C8), snapshot (+0x25C) slots hold guest
 * addresses (guest.h), read through HOST(), and the id, saved block (+0x1EC..+0x25B,
 * copied as retail's 0x70 bytes), cursors and vectors stay at their retail offsets.
 * In the record, the parameter list (+0x10), chunk list (+0x1C) are guest
 * addresses (model_data.h), and its rotation stays at retail +0x54; parameter word 3 (+0x10 of the list) is a u32
 * category, not the pointer the decomp declares, which moved the later words.
 * The task's state and slot 0 (host +0x28) are where the host header (task.h) has
 * them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * PursuerShipTaskState 0 registers the texture list, creates the script state and restores the saved
 * block or starts on the path; states 1..3 accelerate, cruise and brake along the path
 * points while the player is near; at the route's end it marks the route bit and,
 * after a 30-tick window, restarts at the first point with the record's heading and
 * advances the record's retry counter; 0xFF saves the block, releases the textures
 * and destroys the task.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
void restarting_ship_route_task(PursuerShipTaskTask *task)
{
    PursuerShipTaskState *state = task->payload_24;
    u32 table_index = state->table_index_218;
    u32 *table_words = (u32 *)TABLE(state);
    u32 entry_index = (table_words + table_index)[1];
    RouteEntry *entry;
    u32 bit_selector;
    u32 byte_index;

    entry_index += table_index;
    entry = (RouteEntry *)(table_words + entry_index);
    bit_selector = entry->bit_selector_08;
    byte_index = entry->byte_index_0C;

    clip_planes_push();
    fog_near = view_near;
    fog_far = -1200.0f;
    view_set_near_far(view_near, -1200.0f);

    switch (task->state_19) {
    case 0: {
        u32 *cursor;
        u32 *words;
        u32 cursor_value;
        u32 table_word;
        u32 upper_bound;

        texture_cache_register_list(HOST(state->resource_100));
        state->scalars_00C[0] = -1100.0f;
        state->scalars_00C[1] = -1200.0f;
        state->enabled_008 = 1;
        state->field_02C = 1;
        actor_script_state_create(task);

        state->field_0EC =
            AUXILIARY(state)->count_00 > 1
                ? AUXILIARY(state)->value_08
                : 0;

        state->snapshot_25C = GUEST(manship_record_load(state, 0x70));
        if (manship_record_was_new() != 0) {
            state->waypoint_210 = 1;
            state->table_index_218 =
                TABLE(state)->base_38 * 3 + 14;
            words = (u32 *)TABLE(state);
            cursor = words + state->table_index_218;
            table_word = words[0];
            cursor++;
            cursor_value = cursor[0];
            upper_bound = state->table_index_218 + cursor_value + 3;
            if (table_word < upper_bound) {
                debug_print_compiled_out(restarting_ship_route_message);
            }
            task->state_19 = 4;
            state->saved_state_21C = 4;
            if (state->handle_1BC != 0) {
                collision_list_update_world(HANDLE(state));
            }
            state->velocity_24C.x = (f32)(0.01 *
                (f64)angle_cosine_16bit(state->angles_044[1] - 0x4000));
            state->velocity_24C.z = (f32)(0.01 *
                (f64)-angle_sine_16bit(state->angles_044[1] - 0x4000));
            field_ship_aim_at_waypoint(state);
            route_object_draw_with_textures(state);
            clip_planes_pop();
            goto done;
        } else {
            memcpy(state->saved_blob_1EC, SNAPSHOT(state), 0x70);
            memcpy(&state->position_038, &state->saved_position_23C, 0x0C);
            memcpy(state->angles_044, state->saved_angles_22C, 0x0C);
            task->state_19 = state->saved_state_21C;
            goto common;
        }
        /* fall through */
    }

    case 1: {
        RouteTable *table;
        Vec3f direction;
        f32 distance;
        f32 speed;
        f32 threshold;
        s32 blocked;
        s32 point_index;
        s32 *points;

        RESTARTING_SHIP_ROUTE_TASK_UPDATE_PROXIMITY(state, blocked);
        if (blocked != 0) {
            if (script_actor_step(state) == 0 && skies_weather_far_ship(&state->position_038.x)) {
                route_object_draw_with_textures(state); /* skies */
            }
            goto common;
        }
        if (script_actor_step(state) != 0) {
            goto common;
        }

        point_index = state->waypoint_210 * 3;
        table = TABLE(state);
        points = table->points_3C;
        threshold = 0.01f * (f32)table->scale_28;
        speed = 0.0f;
        distance = math_signed_sqrt(
            (state->position_038.x - (f32)points[point_index]) *
            (state->position_038.x - (f32)points[point_index]) +
            (state->position_038.y - (f32)points[point_index + 1]) *
            (state->position_038.y - (f32)points[point_index + 1]) +
            (state->position_038.z - (f32)points[point_index + 2]) *
            (state->position_038.z - (f32)points[point_index + 2]));
        memcpy(&direction, &state->velocity_24C, 0x0C);
        if (direction.x != 0.0f || direction.y != 0.0f ||
            direction.z != 0.0f) {
            f32 acceleration;

            speed = vector_normalise(&direction);
            if (speed >= threshold) {
                task->state_19 = 2;
                state->saved_state_21C = 2;
            } else {
                acceleration = 0.01f;
                state->velocity_24C.x += acceleration * direction.x;
                state->velocity_24C.y += acceleration * direction.y;
                state->velocity_24C.z += acceleration * direction.z;
            }
            field_ship_steer_waypoints(state);
        } else {
            state->velocity_24C.x = (f32)(0.01 *
                (f64)angle_cosine_16bit(state->angles_044[1] - 0x4000));
            state->velocity_24C.z = (f32)(0.01 *
                (f64)-angle_sine_16bit(state->angles_044[1] - 0x4000));
            field_ship_aim_at_waypoint(state);
        }
        if (speed >= distance) {
            if (route_counter_advance_in_group(state) != 0) {
                task->state_19 = 3;
                state->saved_state_21C = 3;
            } else {
                task->state_19 = 2;
                state->saved_state_21C = 2;
            }
        }
        if (state->handle_1BC != 0) {
            collision_list_update_world(HANDLE(state));
        }
        route_object_draw_with_textures(state);
        goto common;
    }

    case 2: {
        RouteTable *table;
        Vec3f direction;
        f32 distance;
        f32 speed;
        s32 blocked;
        s32 point_index;
        s32 *points;

        RESTARTING_SHIP_ROUTE_TASK_UPDATE_PROXIMITY(state, blocked);
        if (blocked != 0) {
            if (script_actor_step(state) == 0 && skies_weather_far_ship(&state->position_038.x)) {
                route_object_draw_with_textures(state); /* skies */
            }
            goto common;
        }
        if (script_actor_step(state) != 0) {
            goto common;
        }
        point_index = state->waypoint_210 * 3;
        table = TABLE(state);
        points = table->points_3C;
        distance = math_signed_sqrt(
            (state->position_038.x - (f32)points[point_index]) *
            (state->position_038.x - (f32)points[point_index]) +
            (state->position_038.y - (f32)points[point_index + 1]) *
            (state->position_038.y - (f32)points[point_index + 1]) +
            (state->position_038.z - (f32)points[point_index + 2]) *
            (state->position_038.z - (f32)points[point_index + 2]));
        memcpy(&direction, &state->velocity_24C, 0x0C);
        speed = vector_normalise(&direction);
        field_ship_steer_waypoints(state);
        if (speed >= distance && route_counter_advance_in_group(state) != 0) {
            task->state_19 = 3;
            state->saved_state_21C = 3;
        }
        if (state->handle_1BC != 0) {
            collision_list_update_world(HANDLE(state));
        }
        route_object_draw_with_textures(state);
        goto common;
    }

    case 3: {
        RouteTable *table;
        Vec3f direction;
        f32 distance;
        f32 speed;
        f32 threshold;
        s32 blocked;
        s32 point_index;
        s32 *points;

        RESTARTING_SHIP_ROUTE_TASK_UPDATE_PROXIMITY(state, blocked);
        if (blocked != 0) {
            if (script_actor_step(state) == 0 && skies_weather_far_ship(&state->position_038.x)) {
                route_object_draw_with_textures(state); /* skies */
            }
            goto common;
        }
        if (script_actor_step(state) != 0) {
            goto common;
        }
        point_index = state->waypoint_210 * 3;
        table = TABLE(state);
        points = table->points_3C;
        distance = math_signed_sqrt(
            (state->position_038.x - (f32)points[point_index]) *
            (state->position_038.x - (f32)points[point_index]) +
            (state->position_038.y - (f32)points[point_index + 1]) *
            (state->position_038.y - (f32)points[point_index + 1]) +
            (state->position_038.z - (f32)points[point_index + 2]) *
            (state->position_038.z - (f32)points[point_index + 2]));
        memcpy(&direction, &state->velocity_24C, 0x0C);
        if (distance > 0.2f) {
            speed = vector_normalise(&direction);
            threshold = 10.0f * speed;
            if (threshold > distance) {
                f32 scale = distance / threshold;
                state->velocity_24C.x *= scale;
                state->velocity_24C.y *= scale;
                state->velocity_24C.z *= scale;
            }
        } else {
            route_counter_advance_in_group(state);
            route_counter_advance_in_group(state);
            event_flag_bits[bit_selector >> 5] |=
                1U << (bit_selector & 31);
            script_byte_variables[byte_index] = 0;
            state->field_258 = 0.0f;
            route_ship_contact_active = 0;
            task->state_19 = 4;
            state->saved_state_21C = 4;
        }
        field_ship_steer_waypoints(state);
        if (state->handle_1BC != 0) {
            collision_list_update_world(HANDLE(state));
        }
        route_object_draw_with_textures(state);
        goto common;
    }

    case 4: {
        s32 blocked;
        s32 status;

        if (script_actor_step(state) != 0) {
            goto common;
        }
        RESTARTING_SHIP_ROUTE_TASK_UPDATE_PROXIMITY(state, blocked);
        if (blocked != 0) {
            if (skies_weather_far_ship(&state->position_038.x)) {
                route_object_draw_with_textures(state); /* skies */
            }
            goto common;
        }
        status = actor_poll_sync_record(state);
        switch (status) {
        case 2: {
            RouteTable *table = TABLE(task->payload_24);

            state->position_038.x = (f32)table->points_3C[0];
            state->position_038.y = (f32)table->points_3C[1];
            state->position_038.z = (f32)table->points_3C[2];
            state->angles_044[1] =
                (s32)(182.04445f * RESTARTING_SHIP_ROUTE_TASK_OWNER(state)->field_54);
            state->velocity_24C.x = (f32)(0.01 *
                (f64)angle_cosine_16bit(state->angles_044[1] - 0x4000));
            state->velocity_24C.z = (f32)(0.01 *
                (f64)-angle_sine_16bit(state->angles_044[1] - 0x4000));
            field_ship_aim_at_waypoint(state);
            break;
        }
        case 1:
            task->state_19 = 1;
            break;
        default:
            if (script_byte_variables[byte_index] < 200) {
                state->field_258 += 1.0f;
                route_ship_contact_active = route_ship_contact_active + 1;
            }
            if (route_ship_contact_active > 30U) {
                route_ship_contact_active = 0;
                script_byte_variables[byte_index]++;
            }
            break;
        }
        if (state->handle_1BC != 0) {
            collision_list_update_world(HANDLE(state));
        }
        route_object_draw_with_textures(state);
        goto common;
    }

    case 0xFF:
        memcpy(state->saved_angles_22C, state->angles_044, 0x0C);
        memcpy(&state->saved_position_23C, &state->position_038, 0x0C);
        memcpy(SNAPSHOT(state), state->saved_blob_1EC, 0x70);
        manship_record_store_or_release(*(u16 *)((u8 *)state + 0x17A), SNAPSHOT(state));
        actor_script_state_free(state);
        texture_cache_release_list(HOST(state->resource_100), 0);
        route_task_release(task);
        break;
    }

common:
    if (task->state_19 != 0xFF && actor_poll_sync_record(state) == 2) {
        task->state_19 = 0xFF;
    }
    clip_planes_pop();

done:
    return;
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x800FD63C: a six-state ship route task --- */

#define SIX_STATE_SHIP_ROUTE_TASK_UPDATE_PROXIMITY(state, blocked)                                      \
    do {                                                                      \
        s32 category = (s32)TABLE(state)->path_10;                            \
        SixStateShipRouteTaskState *target = (*(SixStateShipRouteTaskState * *)&player_actor);                                         \
        if (target == 0) {                                                    \
            (blocked) = 1;                                                    \
        } else {                                                              \
            Vec3f delta;                                                       \
            f32 other;                                                        \
            delta.x = (state)->position_038.x - target->position_038.x;       \
            if (delta.x < 0.0f) delta.x = -delta.x;                          \
            delta.y = (state)->position_038.y - target->position_038.y;       \
            if (delta.y < 0.0f) delta.y = -delta.y;                          \
            delta.z = (state)->position_038.z - target->position_038.z;       \
            if (delta.z < 0.0f) delta.z = -delta.z;                          \
            other = 16800.0f - delta.x;                                  \
            delta.x = delta.x < other ? delta.x : other;                     \
            other = 14400.0f - delta.z;                                  \
            delta.z = delta.z < other ? delta.z : other;                     \
            if (delta.x > 1200.0f || delta.z > 1200.0f) {           \
                (blocked) = 1;                                                \
            } else {                                                          \
                sound_category_nearest_distance(category,                                         \
                    MAX_VALUE(delta.x, MAX_VALUE(delta.y, delta.z)));         \
                (blocked) = 0;                                                \
            }                                                                 \
        }                                                                     \
    } while (0)

/*
 * Departure from the decomp: the actor (the task's
 * 0x270-byte payload) keeps its retail layout, so its texture list (+0x100),
 * descriptor (+0x1BC), field record (+0x1C8), snapshot (+0x25C) slots hold guest
 * addresses (guest.h), read through HOST(), and the id, saved block (+0x1EC..+0x25B,
 * copied as retail's 0x70 bytes), cursors and vectors stay at their retail offsets.
 * In the record, the parameter list (+0x10), chunk list (+0x1C) are guest
 * addresses (model_data.h); parameter word 3 (+0x10 of the list) is a u32
 * category, not the pointer the decomp declares, which moved the later words.
 * The task's state and slot 0 (host +0x28) are where the host header (task.h) has
 * them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * SixStateShipRouteTaskState 0 registers the texture list, creates the script state and restores the saved
 * block or starts on the path; states 1..4 advance the signed waypoint coordinates,
 * accelerate or cap the velocity and mirror the task state; 0xFF saves the block,
 * releases the textures and destroys the task.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
void six_state_ship_route_task(SixStateShipRouteTaskTask *task)
{
    SixStateShipRouteTaskState *state = task->payload_24;

    clip_planes_push();
    fog_near = view_near;
    fog_far = -1200.0f;
    view_set_near_far(view_near, -1200.0f);

    switch (task->state_19) {
    case 0: {
        RouteTable *table;
        u32 *cursor;
        u32 *words;
        u32 cursor_value;
        u32 table_word;
        u32 upper_bound;

        texture_cache_register_list(HOST(state->resource_100));
        state->scalars_00C[0] = -1100.0f;
        state->scalars_00C[1] = -1200.0f;
        state->enabled_008 = 1;
        state->field_02C = 1;
        actor_script_state_create(task);

        state->field_0EC =
            AUXILIARY(state)->count_00 > 1
                ? AUXILIARY(state)->value_08
                : 0;

        state->snapshot_25C = GUEST(manship_record_load(state, 0x70));
        if (manship_record_was_new() != 0) {
            table = TABLE(state);
            switch (table->mode_24) {
            case 0:
                task->state_19 = 4;
                state->saved_state_21C = 4;
                if (state->handle_1BC != 0) {
                    collision_list_update_world(HANDLE(state));
                }
                route_object_draw_with_textures(state);
                clip_planes_pop();
                goto done;
            case 1:
            case 2:
                state->position_038.x = (f32)table->points_3C[0];
                state->position_038.y = (f32)table->points_3C[1];
                state->position_038.z = (f32)table->points_3C[2];
                state->waypoint_210 = 1;
                state->table_index_218 =
                    TABLE(state)->base_38 * 3 + 14;
                words = (u32 *)TABLE(state);
                cursor = words + state->table_index_218;
                table_word = words[0];
                cursor++;
                cursor_value = cursor[0];
                upper_bound = state->table_index_218 + cursor_value + 1;
                if (table_word < upper_bound) {
                    debug_print_compiled_out(six_state_ship_route_message);
                }
                state->velocity_24C.x = (f32)(0.01 *
                    (f64)angle_cosine_16bit(state->angles_044[1] - 0x4000));
                state->velocity_24C.z = (f32)(0.01 *
                    (f64)-angle_sine_16bit(state->angles_044[1] - 0x4000));
                field_ship_aim_at_waypoint(state);
                task->state_19 = 1;
                state->saved_state_21C = 1;
                break;
            default:
                break;
            }
        } else {
            memcpy(state->saved_blob_1EC, SNAPSHOT(state), 0x70);
            memcpy(&state->position_038, &state->saved_position_23C, 0x0C);
            memcpy(state->angles_044, state->saved_angles_22C, 0x0C);
            task->state_19 = state->saved_state_21C;
            goto common;
        }
        /* fall through */
    }

    case 1: {
        RouteTable *table;
        Vec3f direction;
        f32 distance;
        f32 speed;
        f32 threshold;
        s32 blocked;
        s32 point_index;
        s32 *points;

        SIX_STATE_SHIP_ROUTE_TASK_UPDATE_PROXIMITY(state, blocked);
        if (blocked != 0) {
            if (script_actor_step(state) == 0 && skies_weather_far_ship(&state->position_038.x)) {
                route_object_draw_with_textures(state); /* skies */
            }
            goto common;
        }
        if (script_actor_step(state) != 0) {
            goto common;
        }

        point_index = state->waypoint_210 * 3;
        table = TABLE(state);
        points = table->points_3C;
        threshold = 0.01f * (f32)table->scale_28;
        speed = 0.0f;
        distance = math_signed_sqrt(
            (state->position_038.x - (f32)points[point_index]) *
            (state->position_038.x - (f32)points[point_index]) +
            (state->position_038.y - (f32)points[point_index + 1]) *
            (state->position_038.y - (f32)points[point_index + 1]) +
            (state->position_038.z - (f32)points[point_index + 2]) *
            (state->position_038.z - (f32)points[point_index + 2]));
        memcpy(&direction, &state->velocity_24C, 0x0C);
        if (direction.x != 0.0f || direction.y != 0.0f ||
            direction.z != 0.0f) {
            f32 acceleration;

            speed = vector_normalise(&direction);
            if (speed >= threshold) {
                task->state_19 = 2;
                state->saved_state_21C = 2;
            } else {
                acceleration = 0.01f;
                state->velocity_24C.x += acceleration * direction.x;
                state->velocity_24C.y += acceleration * direction.y;
                state->velocity_24C.z += acceleration * direction.z;
            }
            field_ship_steer_waypoints(state);
        } else {
            state->velocity_24C.x = (f32)(0.01 *
                (f64)angle_cosine_16bit(state->angles_044[1] - 0x4000));
            state->velocity_24C.z = (f32)(0.01 *
                (f64)-angle_sine_16bit(state->angles_044[1] - 0x4000));
            field_ship_aim_at_waypoint(state);
        }
        if (speed >= distance) {
            if (route_counter_advance_in_group(state) != 0) {
                task->state_19 = 3;
                state->saved_state_21C = 3;
            } else {
                task->state_19 = 2;
                state->saved_state_21C = 2;
            }
        }
        if (state->handle_1BC != 0) {
            collision_list_update_world(HANDLE(state));
        }
        route_object_draw_with_textures(state);
        goto common;
    }

    case 2: {
        RouteTable *table;
        Vec3f direction;
        f32 distance;
        f32 speed;
        s32 blocked;
        s32 point_index;
        s32 *points;

        SIX_STATE_SHIP_ROUTE_TASK_UPDATE_PROXIMITY(state, blocked);
        if (blocked != 0) {
            if (script_actor_step(state) == 0 && skies_weather_far_ship(&state->position_038.x)) {
                route_object_draw_with_textures(state); /* skies */
            }
            goto common;
        }
        if (script_actor_step(state) != 0) {
            goto common;
        }
        point_index = state->waypoint_210 * 3;
        table = TABLE(state);
        points = table->points_3C;
        distance = math_signed_sqrt(
            (state->position_038.x - (f32)points[point_index]) *
            (state->position_038.x - (f32)points[point_index]) +
            (state->position_038.y - (f32)points[point_index + 1]) *
            (state->position_038.y - (f32)points[point_index + 1]) +
            (state->position_038.z - (f32)points[point_index + 2]) *
            (state->position_038.z - (f32)points[point_index + 2]));
        memcpy(&direction, &state->velocity_24C, 0x0C);
        speed = vector_normalise(&direction);
        field_ship_steer_waypoints(state);
        if (speed >= distance && route_counter_advance_in_group(state) != 0) {
            task->state_19 = 3;
            state->saved_state_21C = 3;
        }
        if (state->handle_1BC != 0) {
            collision_list_update_world(HANDLE(state));
        }
        route_object_draw_with_textures(state);
        goto common;
    }

    case 3: {
        RouteTable *table;
        Vec3f direction;
        f32 distance;
        f32 speed;
        f32 threshold;
        s32 blocked;
        s32 point_index;
        s32 *points;

        SIX_STATE_SHIP_ROUTE_TASK_UPDATE_PROXIMITY(state, blocked);
        if (blocked != 0) {
            if (script_actor_step(state) == 0 && skies_weather_far_ship(&state->position_038.x)) {
                route_object_draw_with_textures(state); /* skies */
            }
            goto common;
        }
        if (script_actor_step(state) != 0) {
            goto common;
        }
        point_index = state->waypoint_210 * 3;
        table = TABLE(state);
        points = table->points_3C;
        distance = math_signed_sqrt(
            (state->position_038.x - (f32)points[point_index]) *
            (state->position_038.x - (f32)points[point_index]) +
            (state->position_038.y - (f32)points[point_index + 1]) *
            (state->position_038.y - (f32)points[point_index + 1]) +
            (state->position_038.z - (f32)points[point_index + 2]) *
            (state->position_038.z - (f32)points[point_index + 2]));
        memcpy(&direction, &state->velocity_24C, 0x0C);
        if (distance > 0.1f) {
            speed = vector_normalise(&direction);
            threshold = 30.0f * speed;
            if (threshold > distance) {
                f32 scale = distance / threshold;
                state->velocity_24C.x *= scale;
                state->velocity_24C.y *= scale;
                state->velocity_24C.z *= scale;
            }
        } else {
            route_counter_advance_in_group(state);
            task->state_19 = 1;
            state->saved_state_21C = 1;
        }
        field_ship_steer_waypoints(state);
        if (state->handle_1BC != 0) {
            collision_list_update_world(HANDLE(state));
        }
        route_object_draw_with_textures(state);
        goto common;
    }

    case 4: {
        s32 blocked;

        SIX_STATE_SHIP_ROUTE_TASK_UPDATE_PROXIMITY(state, blocked);
        if (blocked != 0) {
            if (script_actor_step(state) == 0 && skies_weather_far_ship(&state->position_038.x)) {
                route_object_draw_with_textures(state); /* skies */
            }
            goto common;
        }
        if (script_actor_step(state) != 0) {
            goto common;
        }
        if (state->handle_1BC != 0) {
            collision_list_update_world(HANDLE(state));
        }
        route_object_draw_with_textures(state);
        goto common;
    }

    case 0xFF:
        memcpy(state->saved_angles_22C, state->angles_044, 0x0C);
        memcpy(&state->saved_position_23C, &state->position_038, 0x0C);
        memcpy(SNAPSHOT(state), state->saved_blob_1EC, 0x70);
        manship_record_store_or_release(*(u16 *)((u8 *)state + 0x17A), SNAPSHOT(state));
        actor_script_state_free(state);
        texture_cache_release_list(HOST(state->resource_100), 0);
        route_task_release(task);
        break;
    }

common:
    if (task->state_19 != 0xFF && actor_poll_sync_record(state) == 2) {
        task->state_19 = 0xFF;
    }
    clip_planes_pop();

done:
    return;
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x800FE254: advance a route counter and test its group --- */

/*
 * route_counter_advance_in_group: advance a route counter and test its group.
 *
 * Game: steps a counter back and forth or wrapping (table entry 9) under a limit (entry 14) and
 *   reports whether the new value is in the selected group of the owner's table.
 * In: the state.
 * Out: 1 or 0.
 * Side effects: writes the counter.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 route_counter_advance_in_group(FieldActor *state)
{
    RouteCounterAdvanceInGroupTableOwner *owner;
    u32 *values;
    s32 i;
    s32 base;
    s32 count;
    s32 next;

    owner = ((RouteCounterAdvanceInGroupTableOwner *)skies_host_address(state->input));
    base = state->anim_frame_218 + 1;
    values = ((u32 *)skies_host_address(owner->values_10));
    count = values[base];

    if (values[9] == 1) {
        if (state->direction != 0) {
            if (state->delay_210 == 0) {
                state->direction = 0;
                state->delay_210 = 1;
            } else {
                state->delay_210--;
            }
        } else {
            next = state->delay_210 + 1;
            if ((u32)next == values[14]) {
                state->direction = 1;
                state->delay_210--;
            } else {
                state->delay_210 = next;
            }
        }
    } else {
        next = state->delay_210 + 1;
        if ((u32)next < values[14]) {
            state->delay_210 = next;
        } else {
            state->delay_210 = 0;
        }
    }

    for (i = 0; i < count; i++) {
        if ((u32)state->delay_210 ==
            ((u32 *)skies_host_address(((RouteCounterAdvanceInGroupTableOwner *)skies_host_address(state->input))->values_10))[base + i + 1]) {
            return 1;
        }
    }
    return 0;
}

/* --- 0x800FE354: aim a ship at its current waypoint --- */

#define FIELD_SHIP_AIM_AT_WAYPOINT_CONFIG(obj) ((FieldShipAimAtWaypointConfig *)HOST(((FieldShipAimAtWaypointOwner *)HOST((obj)->owner_1C8))->field_10))

/*
 * Departure from the decomp: the actor (a
 * 0x270-byte payload) keeps its retail layout, so its field record slot (+0x1C8) is a
 * guest address (guest.h), and so is the record's parameter list (+0x10,
 * model_data.h), read through HOST(); the angle, waypoint and direction words after
 * the slot stay at their retail offsets.
 * The SDK's acos and atan2 are declared with the double parameters the bridge
 * defines (decision 0013).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Unless bit 0x8000 of event_flag_bits + 0x88 is set, rotates the object's direction
 * vector towards its current waypoint (the parameter points from +0x3C, indexed by
 * +0x210) by the angle between them.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
void field_ship_aim_at_waypoint(FieldShipAimAtWaypointObj *obj) {
    Vec3f delta;
    Vec3f axis;
    f32 length;
    f32 product;
    f32 angle_f;
    s32 limit;
    s32 neg_limit;
    s32 angle;
    s32 no_heading;
    FieldShipAimAtWaypointConfig *config;
    s32 *points;
    s32 offset;

    config = FIELD_SHIP_AIM_AT_WAYPOINT_CONFIG(obj);
    offset = obj->point_index_210 * 3;
    limit = (s32)(1.82 * ((f64)config->field_2C));
    neg_limit = -limit;
    points = config->points_3C;

    if ((*(u32 *)(((unsigned char *)&event_flag_bits) + 0x88) & 0x8000) == 0) {
        delta.x = (f32)points[offset] - obj->position.x;
        delta.y = (f32)points[offset + 1] - obj->position.y;
        delta.z = (f32)points[offset + 2] - obj->position.z;

        axis.x = (obj->direction_24C.y * delta.z) -
                 (obj->direction_24C.z * delta.y);
        axis.y = (obj->direction_24C.z * delta.x) -
                 (obj->direction_24C.x * delta.z);
        axis.z = (obj->direction_24C.x * delta.y) -
                 (obj->direction_24C.y * delta.x);

        if (0.0f != axis.x || 0.0f != axis.y || 0.0f != axis.z) {
            length = math_signed_sqrt((delta.x * delta.x) +
                                 (delta.y * delta.y) +
                                 (delta.z * delta.z));
            product = math_signed_sqrt(
                (obj->direction_24C.x * obj->direction_24C.x) +
                (obj->direction_24C.y * obj->direction_24C.y) +
                (obj->direction_24C.z * obj->direction_24C.z));
            product *= length;
            angle_f = vector_dot_product(&obj->direction_24C, &delta) /
                      product;
            angle = (s32)(10430.381f * (f32)fn_80262990(angle_f));

            if (angle > 0) {
                while (angle >= 0x8000) {
                    angle -= 0x10000;
                }
            } else {
                while (angle < -0x8000) {
                    angle += 0x10000;
                }
            }

            vector_normalise(&axis);
            render_matrix_push();
            light_bank1_to_view_space();
            light_bank2_to_view_space();
            render_matrix_set_identity(0);

            if (angle > limit) {
                render_matrix_rotate_about_axis(0, &axis, limit);
            } else if (angle < neg_limit) {
                render_matrix_rotate_about_axis(0, &axis, neg_limit);
            } else {
                render_matrix_rotate_about_axis(0, &axis, angle);
            }

            render_matrix_transform_direction(0, &obj->direction_24C, &obj->direction_24C);
            render_matrix_pop();
        }

        obj->angle_44 = -(s32)(182.04445f * (200.0f * obj->direction_24C.y));

        if (obj->angle_44 > 0x2000) {
            obj->angle_44 = 0x2000;
        } else if (obj->angle_44 < -0x2000) {
            obj->angle_44 = -0x2000;
        }

        no_heading = 0;
        if (0.0f == obj->direction_24C.x &&
            0.0f == obj->direction_24C.z) {
            no_heading = 1;
        }
        if (no_heading != 0) {
            angle = 0;
        } else {
            angle = (s32)(10430.378f *
                          (f32)fn_802629B0(obj->direction_24C.z,
                                          obj->direction_24C.x));
        }
        angle = 0x4000 - angle;
        obj->angle_48 = angle;
        obj->angle_20C = angle;
    }
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x800FE688: steer a pursuer toward the ship with a turn limit --- */

#define PURSUER_STEER_TOWARD_SHIP_CONFIG(obj) ((PursuerSteerTowardShipConfig *)HOST(((FieldShipAimAtWaypointOwner *)HOST((obj)->owner_1C8))->field_10))

/*
 * Departure from the decomp: the actor (a
 * 0x270-byte payload) keeps its retail layout, so its field record slot (+0x1C8) is a
 * guest address (guest.h), and so is the record's parameter list (+0x10,
 * model_data.h), read through HOST(); the angle, waypoint and direction words after
 * the slot stay at their retail offsets.
 * The SDK's acos and atan2 are declared with the double parameters the bridge
 * defines (decision 0013).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * The mover callback that follows the player (player_actor): turns the object's
 * direction towards the player within the turn limit of parameter word 11, moves
 * it, and smooths its pitch, heading and bank by parameter words 12/13.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
/* Mover callback (field_ship_route_saved_task/pursuer_ship_task): turns the heading +0x24C toward
   the player by at most the configured limit, moves the object, then eases
   pitch, sets yaw and filters bank. */
void pursuer_steer_toward_ship(PursuerSteerTowardShipObj *obj) {
    Vec3f delta;
    Vec3f axis;
    f32 length;
    f32 product;
    f32 angle_f;
    s32 limit;
    s32 neg_limit;
    s32 angle;
    s32 target_pitch;
    s32 difference;
    s32 no_heading;

    /* 1.82 ~ 182.04/100: config +0x2C to 16-bit angle units. */
    limit = (s32)(1.82 *
                  ((f64)PURSUER_STEER_TOWARD_SHIP_CONFIG(obj)->field_2C));
    neg_limit = -limit;

    if ((*(u32 *)(((unsigned char *)&event_flag_bits) + 0x88) & 0x8000) == 0 &&
        (*(PursuerSteerTowardShipObj * *)&player_actor) != 0 && player_ship_placed != 0) {
        delta.x = (*(PursuerSteerTowardShipObj * *)&player_actor)->position.x - obj->position.x;
        delta.y = (*(PursuerSteerTowardShipObj * *)&player_actor)->position.y - obj->position.y;
        delta.z = (*(PursuerSteerTowardShipObj * *)&player_actor)->position.z - obj->position.z;

        axis.x = (obj->direction_24C.y * delta.z) -
                 (obj->direction_24C.z * delta.y);
        axis.y = (obj->direction_24C.z * delta.x) -
                 (obj->direction_24C.x * delta.z);
        axis.z = (obj->direction_24C.x * delta.y) -
                 (obj->direction_24C.y * delta.x);

        if (0.0f != axis.x || 0.0f != axis.y || 0.0f != axis.z) {
            length = math_signed_sqrt((delta.x * delta.x) +
                                 (delta.y * delta.y) +
                                 (delta.z * delta.z));
            product = math_signed_sqrt(
                (obj->direction_24C.x * obj->direction_24C.x) +
                (obj->direction_24C.y * obj->direction_24C.y) +
                (obj->direction_24C.z * obj->direction_24C.z));
            product *= length;
            angle_f = vector_dot_product(&obj->direction_24C, &delta) /
                      product;
            /* acos of the normalised dot product; 10430.38 = 65536/(2*pi). */
            angle = (s32)(10430.381f * (f32)fn_80262990(angle_f));

            if (angle > 0) {
                while (angle >= 0x8000) {
                    angle -= 0x10000;
                }
            } else {
                while (angle < -0x8000) {
                    angle += 0x10000;
                }
            }

            vector_normalise(&axis);
            render_matrix_push();
            light_bank1_to_view_space();
            light_bank2_to_view_space();
            render_matrix_set_identity(0);

            if (angle > limit) {
                render_matrix_rotate_about_axis(0, &axis, limit);
            } else if (angle < neg_limit) {
                render_matrix_rotate_about_axis(0, &axis, neg_limit);
            } else {
                render_matrix_rotate_about_axis(0, &axis, angle);
            }

            render_matrix_transform_direction(0, &obj->direction_24C, &obj->direction_24C);
            render_matrix_pop();
        }

        obj->position.x += obj->direction_24C.x;
        obj->position.y += obj->direction_24C.y;
        obj->position.z += obj->direction_24C.z;

        target_pitch = (s32)(182.04445f *
                             (200.0f * obj->direction_24C.y));
        obj->angle_44 = (s32)((f32)obj->angle_44 +
                              (((f32)-target_pitch - (f32)obj->angle_44) /
                               5.0f));

        /* Pitch clamp: 0x1555 = 30 degrees. */
        if (obj->angle_44 > 0x1555) {
            obj->angle_44 = 0x1555;
        } else if (obj->angle_44 < -0x1555) {
            obj->angle_44 = -0x1555;
        }

        no_heading = 0;
        if (0.0f == obj->direction_24C.x &&
            0.0f == obj->direction_24C.z) {
            no_heading = 1;
        }
        if (no_heading != 0) {
            angle = 0;
        } else {
            angle = (s32)(10430.378f *
                          (f32)fn_802629B0(obj->direction_24C.z,
                                          obj->direction_24C.x));
        }
        obj->angle_48 = 0x4000 - angle;

        /* Bank filter mode from config +0x34; +0x30 is the gain. */
        switch (PURSUER_STEER_TOWARD_SHIP_CONFIG(obj)->field_34) {
        case 1:
            difference = obj->angle_48 - obj->angle_20C;
            if (difference > 0) {
                while (difference >= 0x8000) {
                    difference -= 0x10000;
                }
            } else {
                while (difference < -0x8000) {
                    difference += 0x10000;
                }
            }
            difference *= PURSUER_STEER_TOWARD_SHIP_CONFIG(obj)->field_30;
            obj->field_4C = (difference +
                             (obj->field_4C * 7)) >> 3;
            obj->angle_20C = obj->angle_48;
            break;
        case 2:
            difference = obj->angle_20C - obj->angle_48;
            if (difference > 0) {
                while (difference >= 0x8000) {
                    difference -= 0x10000;
                }
            } else {
                while (difference < -0x8000) {
                    difference += 0x10000;
                }
            }
            difference *= PURSUER_STEER_TOWARD_SHIP_CONFIG(obj)->field_30;
            obj->field_4C = (difference +
                             (obj->field_4C * 3)) >> 2;
            obj->angle_20C = obj->angle_48;
            break;
        }
    }
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x800FEAF4: steer a ship along its waypoints --- */

#define FIELD_SHIP_STEER_WAYPOINTS_CONFIG(obj) ((PursuerSteerTowardShipConfig *)HOST(((FieldShipAimAtWaypointOwner *)HOST((obj)->owner_1C8))->field_10))

/*
 * Departure from the decomp: the actor (a
 * 0x270-byte payload) keeps its retail layout, so its field record slot (+0x1C8) is a
 * guest address (guest.h), and so is the record's parameter list (+0x10,
 * model_data.h), read through HOST(); the angle, waypoint and direction words after
 * the slot stay at their retail offsets.
 * The SDK's acos and atan2 are declared with the double parameters the bridge
 * defines (decision 0013).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * The mover callback that follows the waypoints: turns the object's direction
 * towards its current waypoint (the parameter points from +0x3C, indexed by +0x210)
 * within the turn limit of parameter word 11, moves it, and smooths its pitch,
 * heading and bank by parameter words 12/13.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
void field_ship_steer_waypoints(FieldShipSteerWaypointsObj *obj) {
    Vec3f delta;
    Vec3f axis;
    f32 length;
    f32 product;
    f32 angle_f;
    s32 limit;
    s32 neg_limit;
    s32 angle;
    s32 target_pitch;
    s32 difference;
    s32 no_heading;
    PursuerSteerTowardShipConfig *config;
    s32 *waypoints;
    s32 waypoint_component;

    config = FIELD_SHIP_STEER_WAYPOINTS_CONFIG(obj);
    waypoints = (s32 *)((unsigned char *)config + 0x3C);
    waypoint_component = obj->waypoint_index * 3;
    limit = (s32)(1.82 *
                  ((f64)config->field_2C));
    neg_limit = -limit;

    if ((*(u32 *)(((unsigned char *)&event_flag_bits) + 0x88) & 0x8000) == 0) {
        delta.x = (f32)waypoints[waypoint_component + 0] - obj->position.x;
        delta.y = (f32)waypoints[waypoint_component + 1] - obj->position.y;
        delta.z = (f32)waypoints[waypoint_component + 2] - obj->position.z;

        axis.x = (obj->direction_24C.y * delta.z) -
                 (obj->direction_24C.z * delta.y);
        axis.y = (obj->direction_24C.z * delta.x) -
                 (obj->direction_24C.x * delta.z);
        axis.z = (obj->direction_24C.x * delta.y) -
                 (obj->direction_24C.y * delta.x);

        if (0.0f != axis.x || 0.0f != axis.y || 0.0f != axis.z) {
            length = math_signed_sqrt((delta.x * delta.x) +
                                 (delta.y * delta.y) +
                                 (delta.z * delta.z));
            product = math_signed_sqrt(
                (obj->direction_24C.x * obj->direction_24C.x) +
                (obj->direction_24C.y * obj->direction_24C.y) +
                (obj->direction_24C.z * obj->direction_24C.z));
            product *= length;
            angle_f = vector_dot_product(&obj->direction_24C, &delta) /
                      product;
            angle = (s32)(10430.381f * (f32)fn_80262990(angle_f));

            if (angle > 0) {
                while (angle >= 0x8000) {
                    angle -= 0x10000;
                }
            } else {
                while (angle < -0x8000) {
                    angle += 0x10000;
                }
            }

            vector_normalise(&axis);
            render_matrix_push();
            light_bank1_to_view_space();
            light_bank2_to_view_space();
            render_matrix_set_identity(0);

            if (angle > limit) {
                render_matrix_rotate_about_axis(0, &axis, limit);
            } else if (angle < neg_limit) {
                render_matrix_rotate_about_axis(0, &axis, neg_limit);
            } else {
                render_matrix_rotate_about_axis(0, &axis, angle);
            }

            render_matrix_transform_direction(0, &obj->direction_24C, &obj->direction_24C);
            render_matrix_pop();
        }

        obj->position.x += obj->direction_24C.x;
        obj->position.y += obj->direction_24C.y;
        obj->position.z += obj->direction_24C.z;

        target_pitch = (s32)(182.04445f *
                             (200.0f * obj->direction_24C.y));
        obj->angle_44 = (s32)((f32)obj->angle_44 +
                              (((f32)-target_pitch - (f32)obj->angle_44) /
                               5.0f));

        if (obj->angle_44 > 0x1555) {
            obj->angle_44 = 0x1555;
        } else if (obj->angle_44 < -0x1555) {
            obj->angle_44 = -0x1555;
        }

        no_heading = 0;
        if (0.0f == obj->direction_24C.x &&
            0.0f == obj->direction_24C.z) {
            no_heading = 1;
        }
        if (no_heading != 0) {
            angle = 0;
        } else {
            angle = (s32)(10430.378f *
                          (f32)fn_802629B0(obj->direction_24C.z,
                                          obj->direction_24C.x));
        }
        obj->angle_48 = 0x4000 - angle;

        switch (FIELD_SHIP_STEER_WAYPOINTS_CONFIG(obj)->field_34) {
        case 1:
            difference = obj->angle_48 - obj->angle_20C;
            if (difference > 0) {
                while (difference >= 0x8000) {
                    difference -= 0x10000;
                }
            } else {
                while (difference < -0x8000) {
                    difference += 0x10000;
                }
            }
            difference *= FIELD_SHIP_STEER_WAYPOINTS_CONFIG(obj)->field_30;
            obj->field_4C = (difference +
                             (obj->field_4C * 7)) >> 3;
            obj->angle_20C = obj->angle_48;
            break;
        case 2:
            difference = obj->angle_20C - obj->angle_48;
            if (difference > 0) {
                while (difference >= 0x8000) {
                    difference -= 0x10000;
                }
            } else {
                while (difference < -0x8000) {
                    difference += 0x10000;
                }
            }
            difference *= FIELD_SHIP_STEER_WAYPOINTS_CONFIG(obj)->field_30;
            obj->field_4C = (difference +
                             (obj->field_4C * 3)) >> 2;
            obj->angle_20C = obj->angle_48;
            break;
        }
    }
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x800FEF9C: keeps the nearest distance per sound category --- */

/* Keeps the nearest distance per sound category: categories 3, 4 and 20..24
   map to sound_category_distances[0..6], which field_ambience_task reads and resets to 1000
   each frame. */
void sound_category_nearest_distance(s32 category, f32 distance) {
    switch (category) {
    case 3:
        if ((f32)sound_category_distances[0] < distance) {
            distance = (f32)sound_category_distances[0];
        }
        sound_category_distances[0] = (s32)distance;
        break;
    case 4:
        if ((f32)sound_category_distances[1] < distance) {
            distance = (f32)sound_category_distances[1];
        }
        sound_category_distances[1] = (s32)distance;
        break;
    case 20:
        if ((f32)sound_category_distances[2] < distance) {
            distance = (f32)sound_category_distances[2];
        }
        sound_category_distances[2] = (s32)distance;
        break;
    case 21:
        if ((f32)sound_category_distances[3] < distance) {
            distance = (f32)sound_category_distances[3];
        }
        sound_category_distances[3] = (s32)distance;
        break;
    case 22:
        if ((f32)sound_category_distances[4] < distance) {
            distance = (f32)sound_category_distances[4];
        }
        sound_category_distances[4] = (s32)distance;
        break;
    case 23:
        if ((f32)sound_category_distances[5] < distance) {
            distance = (f32)sound_category_distances[5];
        }
        sound_category_distances[5] = (s32)distance;
        break;
    case 24:
        if ((f32)sound_category_distances[6] < distance) {
            distance = (f32)sound_category_distances[6];
        }
        sound_category_distances[6] = (s32)distance;
        break;
    default:
        return;
    }
}
