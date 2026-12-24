/*
 * collision_push: pushing an actor out of walls, and the ground under a position.
 */

#include "guest.h"
#include "vec3f.h"
#include "field_actor.h"
#include "floor_mesh_id_pair.h"

typedef unsigned char u8;

typedef unsigned short u16;
typedef signed short s16;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;
typedef signed char s8;

typedef struct CollisionQuery {
    u8 reserved_00[0x24];
    u16 flags_24;
    u8 reserved_26[2];
    u32 field_28;
    s16 field_2C;
    s16 field_2E;
    u16 field_30;
} CollisionQuery;

typedef struct RouteObject {
    u8 reserved_00[0x38];
    Vec3f position_38;
    u8 reserved_44[0x88];
    Vec3f direction_CC;
    Vec3f direction_D8;
    u8 reserved_E4[0xD4];
    GuestPtr collision_1B8;
} RouteObject;

typedef struct CollisionState {
    u8 pad_00[0x28];
    s32 field_28;
    s16 field_2C;
    s16 field_2E;
    u16 field_30;
} CollisionState;

typedef struct ActorSeatOnGroundThreePointRouteObject {
    u8 pad_00[0x38];
    Vec3f position_38;
    u8 pad_44[0x88];
    Vec3f direction_CC;
    Vec3f offset_D8;
    u8 pad_E4[0xD4];
    unsigned int collision_1B8 /* guest address: CollisionState * */;
} ActorSeatOnGroundThreePointRouteObject;

typedef struct CollisionCandidate {
    u8 pad_00[0x24];
    u16 flags_24;
    u8 pad_26[0xA];
    u16 field_30;
    u16 pad_32;
} CollisionCandidate;

typedef struct ThresholdEntry {
    f32 value;
    u8 pad_04[0x1C];
} ThresholdEntry;

typedef struct CollisionPushFloorOpenCollisionCandidate {
    unsigned char reserved_00[0x24];
    u16 flags_24;
} CollisionPushFloorOpenCollisionCandidate;

typedef struct ShipClassBarrierTestCollisionCandidate {
    u8 pad_00[0x24];
    u16 flags_24;
} ShipClassBarrierTestCollisionCandidate;

typedef struct CollisionEntry {
    f32 value_00;
    u32 flags_04;
    u8 pad_08[0x18];
} CollisionEntry;

typedef struct CollisionPushScanCoreTriangle {
    Vec3f points[3];
} CollisionPushScanCoreTriangle;

typedef struct CollisionPushScanCoreState {
    CollisionPushScanCoreTriangle triangle_00;
    u8 pad_24[4];
    u32 key_28;
    s16 pool_index_2C;
    s16 resource_index_2E;
    u16 flags_30;
    u16 pad_32;
} CollisionPushScanCoreState;

typedef s32 (*CollisionPushScanCoreCallback)(s32 hit, Vec3f *probe, f32 y, CollisionPushScanCoreState *state);

typedef void (*Callback)(void);

typedef struct FieldShipPushAxesObject {
    u8 pad_000[0x44];
    Vec3f rotation_044;
    u8 pad_050[0x7c];
    Vec3f axis_0cc;
    Vec3f axis_0d8;
} FieldShipPushAxesObject;

typedef struct LandingSpotFindCollisionState LandingSpotFindCollisionState;

typedef struct RouteResource {
    u8 pad_00[0x18];
    GuestPtr position_18;
} RouteResource;

typedef struct FieldShipSettlePositionRouteOwner {
    u8 pad_000[0x1B8];
    GuestPtr collision_1B8;
    GuestPtr resource_1BC;
} FieldShipSettlePositionRouteOwner;

typedef struct {
    unsigned char pad[0x2C];
    float field_2C;
    unsigned char pad_30[0x74];
} PlayerVariantCameraValueUnkEntry;

typedef struct PlayerVariantFootprintEntry {
    unsigned char field_00[0x24];
    unsigned char pad_24[0x10];
    unsigned char field_34[0x60];
    unsigned char pad_94[0x10];
} PlayerVariantFootprintEntry;

typedef struct PlayerVariantFootprintResourceInput {
    unsigned char pad_00[0x4];
    u32 field_04;
} PlayerVariantFootprintResourceInput;

typedef struct PlayerVariantFootprintResource {
    unsigned char pad_00[0x8];
    u32 field_08;
    unsigned char pad_0C[0x4];
    u16 field_10;
    u16 field_12;
    unsigned char pad_14[0x4];
    unsigned int field_18 /* guest address: f32 * */;
    unsigned char pad_1C[0x4];
    unsigned int field_20 /* guest address: u32 * */;
} PlayerVariantFootprintResource;

_Static_assert(__builtin_offsetof(RouteObject, direction_CC) == 0xCC, "actor +0xCC keeps its retail offset");
_Static_assert(__builtin_offsetof(RouteObject, collision_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(sizeof(RouteObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(CollisionCandidate) == 0x34, "ground_floor_named_mesh copies its whole 0x34-byte state");
_Static_assert(__builtin_offsetof(RouteResource, position_18) == 0x18, "the volume list header keeps its retail offsets");
_Static_assert(__builtin_offsetof(FieldShipSettlePositionRouteOwner, collision_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(FieldShipSettlePositionRouteOwner, resource_1BC) == 0x1BC, "actor model descriptor is retail +0x1BC");
_Static_assert(sizeof(FieldShipSettlePositionRouteOwner) <= 0x270, "the actor payload is 0x270 bytes");

extern ThresholdEntry bridge_ship_records[];
extern PlayerVariantCameraValueUnkEntry player_variant_records[];
extern unsigned char player_box_template[];
extern unsigned char player_floor_probe_offsets[];
extern FloorMeshIdPair floor_mesh_id_pair;
extern s32 angle_undefined_flags[];
extern s8 script_byte_variables[];
extern u8 party_route[];
extern int field_puzzle_look_gate;
extern u32 player_change_id;
extern u16 ship_slide_surface_flags;
extern FieldActor *player_actor;

extern double __fabs(double value);
extern s32 angle_step_toward_scaled(s32 value, s32 current, s32 minimum, s32 maximum);
extern s32 angle_difference_wrapped(s32 first, s32 second);
extern void triangle_edge_segment(CollisionPushScanCoreState *state, s32 index, Vec3f *points);
extern s32 triangle_move_crossed_edge(Vec3f *result, Vec3f *start, Vec3f *end, Vec3f points[3]);
extern void matrix_transform_point(Vec3f *destination, const Vec3f *source, s32 transform);
extern void rotation_scaled_fixed_vector(Vec3f *destination, const s32 rotation[2], s32 z, f32 scale);
extern s32 direction_roll_of_vector(const Vec3f *source, const Vec3f *direction);
extern void rotation_turn_fixed_pair_reversed(Vec3f *first, Vec3f *second, Vec3f *rotation);
extern s32 angle_yaw_of_xz(f32 x, f32 z);
extern s32 angle_pitch_of_vector(const Vec3f *vector);
extern void angle_pitch_and_yaw_of_vector(s32 rotation[3], const Vec3f *direction);
extern void words_copy_block(void *dst, const void *src, s32 size);
extern void arena_free_list0(void *resource);
extern PlayerVariantFootprintResource *collision_list_new_box(void *input);
extern void collision_list_update_world(RouteResource *resource);
extern void collision_list_unlink(PlayerVariantFootprintResource *resource);
extern void *collision_list_find_touching(u32 flags, void *resource);
extern s32 ground_probe_linked(Vec3f *hit, const Vec3f *start, const Vec3f *end, CollisionQuery *query);
extern s32 ground_probe_segment(Vec3f *, const Vec3f *, const Vec3f *, CollisionState *);
extern s32 ground_floor_position(Vec3f *position, CollisionPushScanCoreState *state);
extern s32 ground_floor_named_mesh(Vec3f *position, CollisionCandidate *candidate, s32 limit, s32 resource_id);
extern void ground_probe_state_init(s32 first, int second, void *record);
extern void geometry_three_point_normal(const Vec3f *, const Vec3f *, const Vec3f *, Vec3f *);
extern f32 angle_cosine_16bit(s32 angle);
extern f32 angle_sine_16bit(s32 angle);
extern f32 math_signed_sqrt(double value);
extern f32 vector_dot_product(Vec3f *first, Vec3f *second);
extern void vector_cross_product(Vec3f *first, Vec3f *second, Vec3f *out);
extern f32 vector_normalise(Vec3f *);

s32 actor_push_out_walls(RouteObject *object, s32 angle, const s32 rotation[3]);
s32 actor_seat_on_ground_three_point(ActorSeatOnGroundThreePointRouteObject *object, s32 angle, const s32 rotation[3]);
s32 actor_surface_move(u8 *object, s32 angle_offset, f32 scale);
s32 field_ship_may_hold(FieldActor *object);
s32 collision_push_floor_open(s32 active, void *unused, f32 position, CollisionPushFloorOpenCollisionCandidate *candidate);
s32 collision_push_floor_blocked(s32 active, void *unused, f32 position, CollisionPushFloorOpenCollisionCandidate *candidate);
s32 ship_class_barrier_test(s32 active, Vec3f *position, f32 y, ShipClassBarrierTestCollisionCandidate *candidate);
s32 collision_push_scan_core(Vec3f *out, Vec3f *start, Vec3f *end, CollisionPushScanCoreState *record, CollisionPushScanCoreCallback accept, CollisionPushScanCoreCallback accept_back);
s32 collision_push_scan(void* first, void* second, void* third, void* fourth);
s32 collision_push_scan_swapped(void* first, void* second, void* third, void* fourth);
s32 field_ship_push_axes(Vec3f *position, FieldShipPushAxesObject *object);
s32 landing_spot_find(Vec3f *position, Vec3f *current, Vec3f *direction, LandingSpotFindCollisionState *collision);
s32 sky_surface_probe(Vec3f *position, u16 *surface_flags, CollisionCandidate *candidate);
s32 field_ship_retry_position(Vec3f *position, Vec3f *direction, LandingSpotFindCollisionState *collision);
s32 field_ship_settle_position(FieldShipSettlePositionRouteOwner *owner, Vec3f *current, Vec3f *direction);
void player_action_gate_set(int value);
float player_variant_camera_value(void);
void player_variant_footprint(s32 index);
s32 player_variant_index(void);

/* --- 0x80114138: push an actor out of walls on three segments --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its
 * collision slot (+0x1B8, the ground_probe_state_new collision state) is a guest address
 * (guest.h), read through HOST(); the decomp read it as an 8-byte host pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Probes the forward and reverse offset segments (the angle - 0x4000 rotation) and
 * then the scaled +0xCC segment with a query that carries the collision state's
 * selectors (ground_probe_linked). A hit whose flags have 0x4800 moves the position by
 * hit - target. Returns whether any hit moved it.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

s32 actor_push_out_walls(RouteObject *object, s32 angle, const s32 rotation[3])
{
    Vec3f base;
    Vec3f target;
    Vec3f hit;
    Vec3f offset;
    CollisionQuery query;
    f32 dx;
    f32 dy;
    f32 dz;
    s32 count;

    rotation_scaled_fixed_vector(&offset, rotation, angle - 0x4000, 4.0f);

    dx = 4.0f * object->direction_D8.x;
    dy = 4.0f * object->direction_D8.y;
    dz = 4.0f * object->direction_D8.z;
    base.x = object->position_38.x + dx;
    base.y = object->position_38.y + dy;
    base.z = object->position_38.z + dz;
    target.x = base.x + offset.x;
    target.y = base.y + offset.y;
    target.z = base.z + offset.z;
    count = 0;

    query.field_28 = *(u32 *)((u8 *)HOST(object->collision_1B8) + 0x28);
    query.field_2C = *(s16 *)((u8 *)HOST(object->collision_1B8) + 0x2C);
    query.field_2E = *(s16 *)((u8 *)HOST(object->collision_1B8) + 0x2E);
    query.field_30 = *(u16 *)((u8 *)HOST(object->collision_1B8) + 0x30);
    if (ground_probe_linked(&hit, &base, &target, &query) != 0 &&
        (query.flags_24 & 0x4800) == 0x4800) {
        count = 1;
        object->position_38.x += hit.x - target.x;
        object->position_38.y += hit.y - target.y;
        object->position_38.z += hit.z - target.z;
        base.x = object->position_38.x + dx;
        base.y = object->position_38.y + dy;
        base.z = object->position_38.z + dz;
    }

    target.x = base.x - offset.x;
    target.y = base.y - offset.y;
    target.z = base.z - offset.z;
    query.field_28 = *(u32 *)((u8 *)HOST(object->collision_1B8) + 0x28);
    query.field_2C = *(s16 *)((u8 *)HOST(object->collision_1B8) + 0x2C);
    query.field_2E = *(s16 *)((u8 *)HOST(object->collision_1B8) + 0x2E);
    query.field_30 = *(u16 *)((u8 *)HOST(object->collision_1B8) + 0x30);
    if (ground_probe_linked(&hit, &base, &target, &query) != 0 &&
        (query.flags_24 & 0x4800) == 0x4800) {
        count += 1;
        object->position_38.x += hit.x - target.x;
        object->position_38.y += hit.y - target.y;
        object->position_38.z += hit.z - target.z;
        base.x = object->position_38.x + dx;
        base.y = object->position_38.y + dy;
        base.z = object->position_38.z + dz;
    }

    target.x = base.x + 6.0f * object->direction_CC.x;
    target.y = base.y + 6.0f * object->direction_CC.y;
    target.z = base.z + 6.0f * object->direction_CC.z;
    query.field_28 = *(u32 *)((u8 *)HOST(object->collision_1B8) + 0x28);
    query.field_2C = *(s16 *)((u8 *)HOST(object->collision_1B8) + 0x2C);
    query.field_2E = *(s16 *)((u8 *)HOST(object->collision_1B8) + 0x2E);
    query.field_30 = *(u16 *)((u8 *)HOST(object->collision_1B8) + 0x30);
    if (ground_probe_linked(&hit, &base, &target, &query) != 0 &&
        (query.flags_24 & 0x4800) == 0x4800) {
        count += 1;
        object->position_38.x += hit.x - target.x;
        object->position_38.y += hit.y - target.y;
        object->position_38.z += hit.z - target.z;
    }

    return count != 0;
}

/* --- 0x801144A4: seat an actor on the ground by three probes --- */

/*
 * actor_seat_on_ground_three_point: seat an actor on the ground by three probes.
 *
 * Game: probes the ground under three points six units around the actor (at the heading +60, -60
 *   and +180 degrees), along its up vector (+0xD8); when all three hit, makes their plane's
 *   normal the new up vector and re-probes under the centre to set the position (+0x38).
 * In: actor, heading angle, rotation.
 * Out: the last probe's answer; 0 when a probe missed.
 * Side effects: writes the up vector and position.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 actor_seat_on_ground_three_point(ActorSeatOnGroundThreePointRouteObject *object, s32 angle, const s32 rotation[3])
{
    Vec3f hits[3];
    Vec3f rotated[3];
    CollisionState collision;
    Vec3f first;
    Vec3f second;
    s32 result;
    f32 dx, dy, dz;
    f32 sx, sy, sz;

    rotation_scaled_fixed_vector(&rotated[0], rotation, angle + 0x2AAA, 6.0f);
    rotation_scaled_fixed_vector(&rotated[1], rotation, angle - 0x2AAA, 6.0f);
    rotation_scaled_fixed_vector(&rotated[2], rotation, angle + 0x8000, 6.0f);
    dx = 4.0f * object->offset_D8.x;
    dy = 4.0f * object->offset_D8.y;
    dz = 4.0f * object->offset_D8.z;
    sx = 8.0f * object->offset_D8.x;
    sy = 8.0f * object->offset_D8.y;
    sz = 8.0f * object->offset_D8.z;
    first.x = dx + (object->position_38.x + rotated[0].x);
    first.y = dy + (object->position_38.y + rotated[0].y);
    first.z = dz + (object->position_38.z + rotated[0].z);
    second.x = first.x - sx;
    second.y = first.y - sy;
    second.z = first.z - sz;
    collision.field_28 = ((CollisionState *)skies_host_address(object->collision_1B8))->field_28;
    collision.field_2C = ((CollisionState *)skies_host_address(object->collision_1B8))->field_2C;
    collision.field_2E = ((CollisionState *)skies_host_address(object->collision_1B8))->field_2E;
    collision.field_30 = ((CollisionState *)skies_host_address(object->collision_1B8))->field_30;
    result = ground_probe_segment(&hits[0], &first, &second, &collision);
    if (result != 0) {
        first.x = dx + (object->position_38.x + rotated[1].x);
        first.y = dy + (object->position_38.y + rotated[1].y);
        first.z = dz + (object->position_38.z + rotated[1].z);
        second.x = first.x - sx;
        second.y = first.y - sy;
        second.z = first.z - sz;
        collision.field_28 = ((CollisionState *)skies_host_address(object->collision_1B8))->field_28;
        collision.field_2C = ((CollisionState *)skies_host_address(object->collision_1B8))->field_2C;
        collision.field_2E = ((CollisionState *)skies_host_address(object->collision_1B8))->field_2E;
        collision.field_30 = ((CollisionState *)skies_host_address(object->collision_1B8))->field_30;
        result = ground_probe_segment(&hits[1], &first, &second, &collision);
        if (result != 0) {
            first.x = dx + (object->position_38.x + rotated[2].x);
            first.y = dy + (object->position_38.y + rotated[2].y);
            first.z = dz + (object->position_38.z + rotated[2].z);
            second.x = first.x - sx;
            second.y = first.y - sy;
            second.z = first.z - sz;
            collision.field_28 = ((CollisionState *)skies_host_address(object->collision_1B8))->field_28;
            collision.field_2C = ((CollisionState *)skies_host_address(object->collision_1B8))->field_2C;
            collision.field_2E = ((CollisionState *)skies_host_address(object->collision_1B8))->field_2E;
            collision.field_30 = ((CollisionState *)skies_host_address(object->collision_1B8))->field_30;
            result = ground_probe_segment(&hits[2], &first, &second, &collision);
            if (result != 0) {
                geometry_three_point_normal(&hits[0], &hits[1], &hits[2], &object->offset_D8);
                vector_normalise(&object->offset_D8);
                first.x = object->position_38.x + dx;
                first.y = object->position_38.y + dy;
                first.z = object->position_38.z + dz;
                second.x = first.x - sx;
                second.y = first.y - sy;
                second.z = first.z - sz;
                return ground_probe_segment(&object->position_38, &first, &second,
                                   ((CollisionState *)skies_host_address(object->collision_1B8)));
            }
        }
    }
    return 0;
}

/* --- 0x801147E8: move an actor along the surface it stands on --- */

/*
 * actor_surface_move: move an actor along the surface it stands on.
 *
 * Game: turns the forward vector (+0xCC) by an angle within the surface, moves the position by
 *   forward * distance, seats the actor (actor_seat_on_ground_three_point) and, when
 *   actor_push_out_walls moved it, seats it again.
 * In: actor, angle offset, distance.
 * Out: the seat's answer.
 * Side effects: writes the actor.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
#pragma STDC FP_CONTRACT ON /* skies: on */
s32 actor_surface_move(u8 *object, s32 angle_offset, f32 scale)
{
    s32 rotation[3];
    s32 angle;
    s32 result;

    angle = direction_roll_of_vector((Vec3f *)(object + 0xCC),
                        (Vec3f *)(object + 0xD8));
    angle += angle_offset;
    angle_pitch_and_yaw_of_vector(rotation, (Vec3f *)(object + 0xD8));
    rotation_scaled_fixed_vector((Vec3f *)(object + 0xCC), rotation, angle, 1.0f);

    if (0.0f != scale) {
        ((Vec3f *)(object + 0x38))->x +=
            ((Vec3f *)(object + 0xCC))->x * scale;
        ((Vec3f *)(object + 0x38))->y +=
            ((Vec3f *)(object + 0xCC))->y * scale;
        ((Vec3f *)(object + 0x38))->z +=
            ((Vec3f *)(object + 0xCC))->z * scale;
    }

    result = actor_seat_on_ground_three_point(object, angle, rotation);
    angle = direction_roll_of_vector((Vec3f *)(object + 0xCC),
                        (Vec3f *)(object + 0xD8));
    angle_pitch_and_yaw_of_vector(rotation, (Vec3f *)(object + 0xD8));
    rotation_scaled_fixed_vector((Vec3f *)(object + 0xCC), rotation, angle, 1.0f);

    if (actor_push_out_walls(object, angle, rotation) != 0) {
        result = actor_seat_on_ground_three_point(object, angle, rotation);
        angle = direction_roll_of_vector((Vec3f *)(object + 0xCC),
                            (Vec3f *)(object + 0xD8));
        angle_pitch_and_yaw_of_vector(rotation, (Vec3f *)(object + 0xD8));
        rotation_scaled_fixed_vector((Vec3f *)(object + 0xCC), rotation, angle,
                    1.0f);
    }

    return result;
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x80114950: may the ship hold this position --- */

/*
 * Departure from the decomp: the actor (a
 * 0x270-byte payload) keeps its retail layout, so its +0x1BC model descriptor slot is
 * a guest address (guest.h).
 * collision_list_find_touching returns the touching list (a pointer; the decomp declared u32), so it
 * is tested as a pointer rather than truncated to 32 bits.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Returns nonzero when the ground below the actor (sky_surface_probe) is found, no obstacle
 * blocks the way down (ship_class_barrier_test), the drop is within the current altitude band's
 * limit and the model does not overlap a 0x4800 object (collision_list_find_touching).
 */

/* skies: sky_surface_probe has ground_floor_named_mesh copy its whole 0x34-byte state into it. */

/*
 * field_ship_may_hold: decides whether the world-map ship may hold a new position.
 *
 * Game: what stops Little Jack: each frame the route update asks this about the moved ship,
 *   and a refusal puts it back (it stops, or slides along a wall). On the world map the ship
 *   cannot climb above 150 or sink below -150 unless its class allows it.
 * In: object, the ship actor (position, +0x1BC volume list); the ship class
 *   bridge_ship_records[script_byte_variables[6]] (reach, pass bits).
 * Out: nonzero when a sky surface above or below is found (sky_surface_probe), the class may
 *   pass it (ship_class_barrier_test), it is within half the class's reach vertically and the ship's
 *   volume overlaps no 0x4800 volume (collision_list_find_touching); else 0.
 * Side effects: none beyond the queries.
 * Confirmed: the port's skyto planner asks it about points the ship is not at
 *   (src/devtools/skynav.c), and the ship stopped against a wall at (2157, 2138) (PR #88;
 *   docs/game/world-map.md, "What stops the ship"; docs/autopilot.md). ASan found its
 *   candidate local 2 bytes short (PR #46).
 */
s32 field_ship_may_hold(FieldActor *object)
{
    Vec3f position;
    CollisionCandidate candidate;
    s32 result;

    position.x = object->position.x;
    position.y = object->position.y;
    position.z = object->position.z;
    candidate.field_30 = 4;

    result = sky_surface_probe(&position, 0, &candidate);
    if (result != 0) {
        if (ship_class_barrier_test(1, &object->position,
                        object->position.y, &candidate) != 0) {
            result = 0;
        } else {
            s8 index = script_byte_variables[6];
            f32 difference = object->position.y - position.y;
            f32 distance = __fabs(difference);
            f32 limit = bridge_ship_records[index].value;

            if (distance > limit * 0.5f) {
                result = 0;
            } else if (collision_list_find_touching(0x4800, HOST(object->resource)) != 0) {
                result = 0;
            }
        }
    }

    return result;
}

/* --- 0x80114A44: push scan test: the floor here can be stood on --- */

/*
 * collision_push_floor_open: push scan test: the floor here can be stood on.
 *
 * Game: answers 0 without a floor; otherwise 1 unless the floor is at most lbl_80349E00 above and
 *   its attribute type (bits 8 to 14 of +0x24, with bit 15) is 1, 3 or 30, or 5 or 7 at or above
 *   lbl_80349E04.
 * In: hit, unused, height, floor record.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 collision_push_floor_open(s32 active, void *unused, f32 position,
                 CollisionPushFloorOpenCollisionCandidate *candidate)
{
    u16 flags;
    u16 type;
    s32 result;

    if (active != 0) {
        result = 1;
        if (150.0f >= position) {
            flags = candidate->flags_24;
            if (flags & 0x8000) {
                type = (flags >> 8) & 0x7F;
                switch (type) {
                case 1:
                case 3:
                case 30:
                    result = 0;
                    break;
                case 5:
                case 7:
                    if (-150.0f <= position) {
                        result = 0;
                    }
                    break;
                default:
                    goto done;
                }
            }
        }
        return result;
    }

    result = 0;
done:
    return result;
}

/* --- 0x80114AB8: push scan test: the floor here blocks --- */

/*
 * collision_push_floor_blocked: push scan test: the floor here blocks.
 *
 * Game: the complement of collision_push_floor_open for a floor that exists: 1 for attribute types
 *   1, 3 and 30, or 5 and 7 at or above lbl_80349E04.
 * In: hit, unused, height, floor record.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 collision_push_floor_blocked(s32 active, void *unused, f32 position,
                 CollisionPushFloorOpenCollisionCandidate *candidate)
{
    u16 flags;
    u16 type;
    s32 result;

    result = 0;
    if (active != 0 && 150.0f >= position) {
        flags = candidate->flags_24;
        if (flags & 0x8000) {
            type = (flags >> 8) & 0x7F;
            switch (type) {
            case 1:
            case 3:
            case 30:
                result = 1;
                break;
            case 5:
            case 7:
                if (-150.0f <= position) {
                    result = 1;
                }
                break;
            }
        }
    }

    return result;
}

/* --- 0x80114B24: ship class barrier test --- */

s32 ship_class_barrier_test(s32 active, Vec3f *position, f32 y,
                ShipClassBarrierTestCollisionCandidate *candidate)
{
    CollisionEntry *entry;
    u16 flags;
    u32 type;
    f32 difference;
    s32 result;

    result = 0;
    if (active == 0) {
        flags = candidate->flags_24;
        if ((flags & 0x1800) == 0x1800) {
            return 1;
        }

        difference = position->y - y;
        if (0.0f > difference) {
            difference = -difference;
        }
        if (8.0f <= difference) {
            result = 1;
        }
        return result;
    }

    flags = candidate->flags_24;
    entry = &((CollisionEntry *)&bridge_ship_records)[(s8)script_byte_variables[6]];
    if (flags & 0x8000) {
        type = (flags >> 8) & 0x7F;
        switch (type) {
        case 1:
        case 30:
            if ((entry->flags_04 & 1) == 0) {
                result = 1;
            }
            break;
        case 3:
            if ((entry->flags_04 & 2) == 0) {
                result = 1;
            } else if (150.0f >= position->y) {
                result = 1;
            }
            break;
        case 5:
            if ((entry->flags_04 & 4) == 0) {
                result = 1;
            }
            break;
        case 7:
            if ((entry->flags_04 & 8) == 0) {
                result = 1;
            }
            break;
        }
    }

    if (*(s32 *)(party_route + 4) == 0x63) {
        if ((entry->flags_04 & 0x10) == 0 &&
            150.0f < position->y) {
            result = 1;
        }
        if ((entry->flags_04 & 0x20) == 0 &&
            -150.0f > position->y) {
            result = 1;
        }
    }

    return result;
}

/* --- 0x80114C84: find where a blocked move can stop --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

static inline void collision_push_scan_core_copy(Vec3f *to, Vec3f *from)
{
    to->x = from->x;
    to->y = from->y;
    to->z = from->z;
}

/*
 * collision_push_scan_core: find where a blocked move can stop.
 *
 * Game: when the floor at the end of a move is not accepted, walks back from the crossed triangle
 *   edge in up to five steps along the move's direction, testing the floor at each with the two
 *   callbacks, and answers the last edge point.
 * In: output, start, end, floor record, two test callbacks.
 * Out: 1 with a point, 0 when the end was fine or nothing was found.
 * Side effects: writes the output and the record's edge.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 collision_push_scan_core(Vec3f *out, Vec3f *start, Vec3f *end, CollisionPushScanCoreState *record,
                CollisionPushScanCoreCallback accept, CollisionPushScanCoreCallback accept_back)
{
    Vec3f probe;
    Vec3f position;
    CollisionPushScanCoreState state;
    s32 hit;
    s32 count;
    s32 index;
    f32 dx;
    f32 dz;
    f32 length;
    f32 limit;
    f32 ex;
    f32 ez;

    state.key_28 = record->key_28;
    state.pool_index_2C = record->pool_index_2C;
    state.resource_index_2E = record->resource_index_2E;
    state.flags_30 = record->flags_30;
    probe.x = end->x;
    position.x = probe.x;
    probe.y = end->y;
    position.y = probe.y;
    probe.z = end->z;
    position.z = probe.z;
    hit = ground_floor_position(&probe, &state);
    if (accept(hit, &probe, start->y, &state) == 0) {
        return 0;
    }

    count = 5;
    dx = (end->x - start->x) / 5.0f;
    dz = (end->z - start->z) / 5.0f;
    length = dx * dx + dz * dz;
    if (1.0f < length) {
        length = math_signed_sqrt(length);
        dx /= length;
        dz /= length;
    }

    if (hit != 0) {
        if (state.key_28 == record->key_28) {
            dx = -dx;
            limit = 0.0f;
            dz = -dz;
            do {
                index = triangle_move_crossed_edge(&position, start, end, state.triangle_00.points);
                triangle_edge_segment(record, index, state.triangle_00.points);
                probe.x = position.x + dx;
                probe.y = start->y;
                probe.z = position.z + dz;
                ez = probe.z - start->z;
                ex = probe.x - start->x;
                if (limit <= ex * dx + ez * dz) {
                    break;
                }
                state.key_28 = record->key_28;
                state.pool_index_2C = record->pool_index_2C;
                state.resource_index_2E = record->resource_index_2E;
                state.flags_30 = record->flags_30;
                hit = ground_floor_position(&probe, &state);
                if (accept_back(hit, &probe, start->y, &state) != 0) {
                    break;
                }
            } while (--count > 0);
        } else {
            limit = 0.0f;
            state.triangle_00.points[0] = record->triangle_00.points[0];
            state.triangle_00.points[1] = record->triangle_00.points[1];
            state.triangle_00.points[2] = record->triangle_00.points[2];
            do {
                index = triangle_move_crossed_edge(&position, end, start, state.triangle_00.points);
                triangle_edge_segment(record, index, state.triangle_00.points);
                probe.x = position.x + dx;
                probe.y = start->y;
                probe.z = position.z + dz;
                ez = probe.z - end->z;
                ex = probe.x - end->x;
                if (limit <= ex * dx + ez * dz) {
                    break;
                }
                state.key_28 = record->key_28;
                state.pool_index_2C = record->pool_index_2C;
                state.resource_index_2E = record->resource_index_2E;
                state.flags_30 = record->flags_30;
                hit = ground_floor_position(&probe, &state);
                if (accept(hit, &probe, start->y, &state) != 0) {
                    break;
                }
            } while (--count > 0);
        }
    } else {
        limit = 0.0f;
        state.triangle_00.points[0] = record->triangle_00.points[0];
        state.triangle_00.points[1] = record->triangle_00.points[1];
        state.triangle_00.points[2] = record->triangle_00.points[2];
        do {
            index = triangle_move_crossed_edge(&position, end, start, state.triangle_00.points);
            triangle_edge_segment(record, index, state.triangle_00.points);
            probe.x = position.x + dx;
            probe.y = start->y;
            probe.z = position.z + dz;
            ez = probe.z - end->z;
            ex = probe.x - end->x;
            if (limit <= ex * dx + ez * dz) {
                break;
            }
            state.key_28 = record->key_28;
            state.pool_index_2C = record->pool_index_2C;
            state.resource_index_2E = record->resource_index_2E;
            state.flags_30 = record->flags_30;
            hit = ground_floor_position(&probe, &state);
            if (accept(hit, &probe, start->y, &state) != 0) {
                break;
            }
        } while (--count > 0);
    }
    if (count != 0) {
        collision_push_scan_core_copy(out, &position);
        return 1;
    }
    return 0;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801150DC: collision push-out scan (collision_push_scan_core) with accept callbacks collision_push_floor_open then collision_push_floor_blocked --- */

/*
 * collision_push_scan: the push-out scan with the open-floor test first.
 *
 * Game: one of the ship's push-out probes (player_ship.c): collision_push_scan_core between
 *   two points with collision_push_floor_open then collision_push_floor_blocked as the tests.
 * In: output point, start, end, floor record.
 * Out: collision_push_scan_core's result: 1 with a point, 0 when nothing was found.
 * Side effects: as collision_push_scan_core.
 * Confirmed: retail tail-calls collision_push_scan_core, so its r3 is the result, and the
 *   ship's callers test it. The copy was declared void and returned it only while the host
 *   compiler made the same tail call; it returns it outright since the function trace build
 *   (the development notes, "Host runtime and aurora"; 2026-11-16).
 */
s32 collision_push_scan(void* first, void* second, void* third, void* fourth) {
    return ((s32 (*)(void *, void *, void *, void *, Callback, Callback))collision_push_scan_core)(first, second, third, fourth, collision_push_floor_open, collision_push_floor_blocked);
}

/* --- 0x8011510C: collision push-out scan (collision_push_scan_core) with the accept callbacks swapped (collision_push_floor_blocked, collision_push_floor_open) --- */

/*
 * collision_push_scan_swapped: the push-out scan with the blocked-floor test first.
 *
 * Game: as collision_push_scan with the tests swapped (collision_push_floor_blocked, then
 *   collision_push_floor_open), for the ship's other probe direction.
 * In: output point, start, end, floor record.
 * Out: collision_push_scan_core's result: 1 with a point, 0 when nothing was found.
 * Side effects: as collision_push_scan_core.
 * Confirmed: as collision_push_scan (retail's tail call; 2026-11-16).
 */
s32 collision_push_scan_swapped(void* first, void* second, void* third, void* fourth) {
    return ((s32 (*)(void *, void *, void *, void *, Callback, Callback))collision_push_scan_core)(first, second, third, fourth, collision_push_floor_blocked, collision_push_floor_open);
}

/* --- 0x8011513C: push the ship out along its axes --- */

#define BUILD_BOUNDS()                                                        \
    do {                                                                      \
        probe_start.x = position->x - half.x;                                 \
        probe_start.y = position->y - half.y;                                 \
        probe_start.z = position->z - half.z;                                 \
        probe_end.x = position->x + half.x;                                   \
        probe_end.y = position->y + half.y;                                   \
        probe_end.z = position->z + half.z;                                   \
    } while (0)

#define BUILD_REVERSED_BOUNDS()                                               \
    do {                                                                      \
        probe_start.x = position->x + half.x;                                 \
        probe_start.y = position->y + half.y;                                 \
        probe_start.z = position->z + half.z;                                 \
        probe_end.x = position->x - half.x;                                   \
        probe_end.y = position->y - half.y;                                   \
        probe_end.z = position->z - half.z;                                   \
    } while (0)

#define TRY_PLUS_SIDE(mark_side, comparison, first_bound, second_bound)       \
    do {                                                                      \
        if (ground_probe_segment(&hit, first_bound, second_bound, query) != 0) {        \
            delta.x = hit.x - (position->x + extent.x);                       \
            delta.y = hit.y - (position->y + extent.y);                       \
            delta.z = hit.z - (position->z + extent.z);                       \
            if (0.0f > vector_dot_product(&delta, comparison)) {             \
                position->x = hit.x - extent.x;                               \
                position->y = hit.y - extent.y;                               \
                position->z = hit.z - extent.z;                               \
                if (mark_side) {                                              \
                    side_resolved = 1;                                        \
                }                                                             \
                resolved = 1;                                                 \
            }                                                                 \
        }                                                                     \
    } while (0)

#define TRY_MINUS_SIDE(mark_side, comparison, first_bound, second_bound)      \
    do {                                                                      \
        if (side_resolved == 0) {                                             \
            if (ground_probe_segment(&hit, first_bound, second_bound, query) != 0) {    \
                delta.x = position->x - extent.x - hit.x;                     \
                delta.y = position->y - extent.y - hit.y;                     \
                delta.z = position->z - extent.z - hit.z;                     \
                if (0.0f > vector_dot_product(&delta, comparison)) {         \
                    position->x = hit.x + extent.x;                           \
                    position->y = hit.y + extent.y;                           \
                    position->z = hit.z + extent.z;                           \
                    if (mark_side) {                                          \
                        side_resolved = 1;                                    \
                    }                                                         \
                    resolved = 1;                                             \
                }                                                             \
            }                                                                 \
        }                                                                     \
    } while (0)

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

s32 field_ship_push_axes(Vec3f *position, FieldShipPushAxesObject *object)
{
    u8 query[0x40];
    Vec3f probe_start;
    Vec3f probe_end;
    Vec3f hit;
    Vec3f delta;
    Vec3f extent;
    Vec3f half;
    f32 extent_scale;
    f32 half_scale;
    s32 resolved;
    s32 side_resolved;
    u32 resource_id;

    resource_id = floor_mesh_id_pair.resource_id;
    if (resource_id >= 0xffff) {
        return 0;
    }

    ground_probe_state_init(0, (u16)resource_id, query);
    rotation_turn_fixed_pair_reversed(&object->axis_0cc, &object->axis_0d8,
                &object->rotation_044);
    vector_cross_product(&object->axis_0cc, &object->axis_0d8, &extent);
    vector_normalise(&extent);

    extent_scale = ((f32 *)&bridge_ship_records)[(s32)script_byte_variables[6] * 8];
    half_scale = 2.0f * extent_scale + 4.0f;
    extent_scale += 2.0f;
    side_resolved = 0;
    resolved = 0;

    half.x = extent.x * half_scale;
    half.y = extent.y * half_scale;
    half.z = extent.z * half_scale;
    extent.x *= extent_scale;
    extent.y *= extent_scale;
    extent.z *= extent_scale;
    BUILD_BOUNDS();
    TRY_PLUS_SIDE(1, &extent, &probe_start, &probe_end);
    TRY_MINUS_SIDE(0, &extent, &probe_end, &probe_start);

    half.x = object->axis_0d8.x * half_scale;
    half.y = object->axis_0d8.y * half_scale;
    half.z = object->axis_0d8.z * half_scale;
    extent.x = object->axis_0d8.x * extent_scale;
    extent.y = object->axis_0d8.y * extent_scale;
    extent.z = object->axis_0d8.z * extent_scale;
    side_resolved = 0;
    BUILD_REVERSED_BOUNDS();
    TRY_MINUS_SIDE(1, &extent, &probe_start, &probe_end);
    if (side_resolved == 0) {
        TRY_PLUS_SIDE(0, &extent, &probe_end, &probe_start);
    }

    half.x = object->axis_0cc.x * half_scale;
    half.y = object->axis_0cc.y * half_scale;
    half.z = object->axis_0cc.z * half_scale;
    extent.x = object->axis_0cc.x * extent_scale;
    extent.y = object->axis_0cc.y * extent_scale;
    extent.z = object->axis_0cc.z * extent_scale;
    side_resolved = 0;
    BUILD_BOUNDS();
    TRY_PLUS_SIDE(1, &extent, &probe_start, &probe_end);
    TRY_MINUS_SIDE(0, &half, &probe_end, &probe_start);

    return resolved;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801157E4: find a free landing spot around a point --- */

/*
 * Departure from the decomp: the player's actor (player_actor, a 0x270-byte payload) keeps its retail layout, so
 * its +0x1BC model descriptor slot is a guest address (guest.h). The descriptor is a
 * collision volume list (collision_list_from_tree), which keeps its retail layout (collision_list_update_world,
 * collision_list_new_box), so its +0x18 position word is a guest address. Retail points that
 * word at a stack candidate for the probes and restores it; a host stack address has
 * no guest address, so for each overlap test (collision_list_update_world, collision_list_find_touching) the
 * candidate is copied into the vector the word already names (the actor's position)
 * and that vector's value is restored right after it. Code that reads the actor's
 * position directly during the test (a touched list's callback) sees the
 * candidate.
 * collision_list_find_touching returns the touching list (a pointer; the decomp declared u32), so it
 * is tested as a pointer rather than truncated to 32 bits.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Unless disabled (angle_undefined_flags[1]), samples up to 15 pairs of points on an arc
 * around `direction` (towards `current`), returning 1 with the first that has ground
 * (field_ship_retry_position) and where the player's model overlaps no 0x4800 object.
 */

s32 landing_spot_find(Vec3f *position, Vec3f *current, Vec3f *direction,
                LandingSpotFindCollisionState *collision)
{
    Vec3f offset;
    Vec3f candidate;
    f32 vertical;
    f32 distance;
    f32 scale;
    s32 result;
    s32 angle;
    s32 current_angle;
    s32 sample;
    RouteResource *resource;
    Vec3f *target;
    Vec3f saved_position;
    u32 touched;

    result = 0;
    offset.x = current->x - direction->x;
    offset.y = current->y - direction->y;
    offset.z = current->z - direction->z;
    vertical = offset.y;

    angle = angle_yaw_of_xz(offset.x, offset.z);
    if (angle_undefined_flags[1] == 0) {
        distance = math_signed_sqrt(offset.x * offset.x + offset.z * offset.z);
        scale = 0.4f * distance;
        distance = -distance;

        resource = (RouteResource *)HOST(player_actor->resource);
        target = (Vec3f *)HOST(resource->position_18);
        saved_position = *target;

        sample = 1;
        current_angle = 0x400;
        while (sample < 0x10) {
            offset.x = scale * angle_sine_16bit(current_angle);
            offset.z = angle_cosine_16bit(current_angle);
            offset.y = offset.z * vertical;
            offset.z *= distance;
            matrix_transform_point(&offset, &offset, angle);
            candidate.x = offset.x + direction->x;
            candidate.y = offset.y + direction->y;
            candidate.z = offset.z + direction->z;

            result = field_ship_retry_position(&candidate, direction, collision);
            if (result != 0) {
                *target = candidate;
                collision_list_update_world(resource);
                touched = collision_list_find_touching(0x4800, resource) != 0;
                *target = saved_position;
                if (touched == 0) {
                    break;
                }
            }

            offset.x = scale * angle_sine_16bit(-current_angle);
            offset.z = distance * angle_cosine_16bit(-current_angle);
            matrix_transform_point(&offset, &offset, angle);
            candidate.x = offset.x + direction->x;
            candidate.y = offset.y + direction->y;
            candidate.z = offset.z + direction->z;

            result = field_ship_retry_position(&candidate, direction, collision);
            if (result != 0) {
                *target = candidate;
                collision_list_update_world(resource);
                touched = collision_list_find_touching(0x4800, resource) != 0;
                *target = saved_position;
                if (touched != 0) {
                    result = 0;
                } else {
                    break;
                }
            }

            sample += 1;
            current_angle += 0x400;
        }

        if (result != 0) {
            position->x = candidate.x;
            position->y = candidate.y;
            position->z = candidate.z;
        }
    }

    return result;
}

/* --- 0x80115A4C: sky surface above or below --- */

/*
 * Departure from the decomp: ground_floor_named_mesh copies its whole 0x34-byte query state into
 * the candidate on a hit, where the decomp's local `second_candidate` declares only
 * 0x32 bytes (up to +0x30). On the console the copy's last halfword lands in the next
 * stack word; on the host ASan stopped it (stack-buffer-overflow, world map, frame
 * ~34500). The candidate is declared at its full 0x34 bytes.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Queries the first resource (floor_mesh_id_pair[0]) into `candidate` and the second
 * (floor_mesh_id_pair[1]) into a local; with both hits keeps the nearer height, and raises
 * the position to the chosen ground, reporting its surface flags.
 */

/*
 * sky_surface_probe: finds the sky surface straight above or below a position.
 *
 * Game: the first part of the world-map ship's position test: without a surface in either
 *   collision resource the ship may not move there.
 * In: position; surface_flags (out); candidate (out, the 0x34-byte query state); the two
 *   keyed collision resources floor_mesh_id_pair[0] and [1].
 * Out: 1 when a surface was found, else 0.
 * Side effects: raises the position to the nearer surface, writes its flags and the hit's
 *   query state.
 * Confirmed: ASan stopped the world map at ~34500 on ground_floor_named_mesh's 0x34-byte copy into a
 *   0x32-byte local (PR #46; the development notes, "A callee that copies a whole record";
 *   docs/game/world-map.md, "What stops the ship").
 */
s32 sky_surface_probe(Vec3f *position, u16 *surface_flags,
                 CollisionCandidate *candidate)
{
    CollisionCandidate second_candidate;
    Vec3f first_position;
    Vec3f second_position;
    s32 hits;
    s32 result;
    f32 near_distance;
    f32 far_distance;
    double near_value;
    double far_value;

    result = 1;
    first_position.x = position->x;
    first_position.y = position->y;
    first_position.z = position->z;
    hits = ground_floor_named_mesh(&first_position, candidate, 0xffff,
                       (u16)((u32 *)&floor_mesh_id_pair)[0]) != 0;

    second_position.x = position->x;
    second_position.y = position->y;
    second_position.z = position->z;
    second_candidate.field_30 = 4;
    if (ground_floor_named_mesh(&second_position, &second_candidate, 0xffff,
                    (u16)((u32 *)&floor_mesh_id_pair)[1]) != 0) {
        hits |= 2;
    }

    if (hits == 3) {
        near_value = __fabs(second_position.y - position->y);
        far_value = __fabs(first_position.y - position->y);
        near_distance = near_value;
        far_distance = far_value;
        if (far_distance > near_distance) {
            hits = 2;
        } else {
            hits = 1;
        }
    }

    if (hits == 1) {
        if (first_position.y > position->y) {
            position->y = first_position.y;
            if (surface_flags != 0) {
                *surface_flags = candidate->flags_24;
            }
        }
    } else if (hits == 2) {
        if (second_position.y < position->y) {
            position->y = second_position.y;
            if (surface_flags != 0) {
                *surface_flags = second_candidate.flags_24;
            }
        }
    } else {
        result = 0;
    }

    return result;
}

/* --- 0x80115BBC: ship position retry and slope check --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

s32 field_ship_retry_position(Vec3f *position, Vec3f *direction, LandingSpotFindCollisionState *collision)
{
    f32 vertical_distance;
    Vec3f original_delta;
    Vec3f working;
    Vec3f hit_delta;
    u16 surface_flags;
    Vec3f current;
    s32 hit_angle;
    s32 result;
    s32 attempts;
    s32 current_angle;
    s32 angle_difference;
    f32 hit_length_squared;
    f32 current_length_squared;
    f32 current_length;
    f32 scale;

    current.x = working.x = position->x;
    attempts = 2;
    current.y = working.y = position->y;
    current.z = working.z = position->z;
    do {
        result = sky_surface_probe(&working, &surface_flags, collision);
        if (attempts >= 2 && working.y != current.y) {
            hit_delta.x = working.x - direction->x;
            hit_delta.y = working.y - direction->y;
            hit_delta.z = working.z - direction->z;
            hit_angle = angle_pitch_of_vector(&hit_delta);

            original_delta.x = current.x - direction->x;
            original_delta.y = current.y - direction->y;
            original_delta.z = current.z - direction->z;
            if (current.y != direction->y) {
                current_angle = angle_pitch_of_vector(&original_delta);
            } else {
                current_angle = 0;
            }

            angle_difference = angle_difference_wrapped(current_angle, hit_angle);
            if (angle_difference < 0) {
                angle_difference = -(unsigned int)angle_difference;
            }

            if (angle_difference < 0xf00) {
                current_length_squared =
                    original_delta.x * original_delta.x +
                    original_delta.y * original_delta.y +
                    original_delta.z * original_delta.z;
                hit_length_squared = hit_delta.x * hit_delta.x +
                                     hit_delta.y * hit_delta.y +
                                     hit_delta.z * hit_delta.z;
                if (hit_length_squared > current_length_squared) {
                    current_length = math_signed_sqrt(current_length_squared);
                    scale = current_length /
                            math_signed_sqrt(hit_length_squared);
                    result = 0;
                    current.x = hit_delta.x * scale + direction->x;
                    working.x = current.x;
                    current.y = hit_delta.y * scale + direction->y;
                    working.y = current.y;
                    current.z = hit_delta.z * scale + direction->z;
                    working.z = current.z;
                }
                ship_slide_surface_flags = surface_flags;
            } else {
                result = 0;
                attempts = 1;
            }
        } else {
            attempts = 1;
        }

        if (result != 0) {
            break;
        }
        attempts--;
    } while (attempts > 0);

    if (result != 0) {
        f32 direction_y;
        s32 angle;

        f32 delta_x = position->x - direction->x;
        double distance_y;
        f32 vertical_delta;
        direction_y = direction->y;
        vertical_delta = working.y;
        vertical_delta -= direction_y;
        hit_delta.x = delta_x;
        distance_y = __fabs(vertical_delta);
        hit_delta.y = position->y - direction_y;
        vertical_distance = distance_y;
        hit_delta.z = position->z - direction->z;
        angle = angle_pitch_of_vector(&hit_delta);
        if ((s16)angle < 0) {
            angle = angle_step_toward_scaled(0x4000, -angle, 0x800, 1);
        } else {
            angle = angle_step_toward_scaled(0x4000, angle, 0x800, 1);
        }

        if (vertical_distance >
                bridge_ship_records[(s32)script_byte_variables[6]].value *
                    angle_sine_16bit(angle) ||
            ship_class_barrier_test(1, &working, direction->y, collision) != 0) {
            result = 0;
        }
    }

    position->x = working.x;
    position->y = working.y;
    position->z = working.z;
    return result;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80115EAC: settle the ship's new position --- */

#define COLLISION(owner) ((LandingSpotFindCollisionState *)HOST((owner)->collision_1B8))

#define DESCRIPTOR(owner) ((RouteResource *)HOST((owner)->resource_1BC))

/*
 * Departure from the decomp: the actor
 * (a 0x270-byte payload) keeps its retail layout, so its +0x1B8 collision and +0x1BC
 * model descriptor slots are guest addresses (guest.h). The descriptor is a collision
 * volume list (collision_list_from_tree), which keeps its retail layout (collision_list_update_world,
 * collision_list_new_box), so its +0x18 position word is a guest address. Retail points that
 * word at a stack position for the overlap test and restores it; a host stack
 * address has no guest address, so the position is copied into the vector the word
 * already names (the actor's position, which `current` aliases) for the test, and
 * that vector's value is saved and restored instead. Code that reads the actor's
 * position directly during the test (a touched list's callback) sees the
 * candidate.
 * collision_list_find_touching returns the touching list (a pointer; the decomp declared u32), so it
 * is tested as a pointer rather than truncated to 32 bits.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Takes `current` when it has ground and the model there overlaps no 0x4800 object,
 * else a free spot around it (landing_spot_find), else the ground under `direction` at the
 * current height, else `direction` itself; writes the result back to `current` and
 * returns whether ground was found.
 */

/*
 * field_ship_settle_position: settles the world-map ship's new position against walls and solid volumes.
 *
 * Game: part of what pushes Little Jack out of walls before the position test, which is
 *   why a refused move can still slide the ship sideways.
 * In: owner, the ship actor (+0x1B8 collision, +0x1BC volume list); current, the position
 *   (updated); direction, the fallback position.
 * Out: whether ground was found.
 * Side effects: writes the chosen spot to current: current itself, a free spot around it
 *   (landing_spot_find), the ground under direction, or direction.
 * Confirmed: read from code; named in the ship's route update (PR #88;
 *   docs/game/world-map.md, "What stops the ship").
 */
s32 field_ship_settle_position(FieldShipSettlePositionRouteOwner *owner, Vec3f *current, Vec3f *direction)
{
    Vec3f position;
    Vec3f *target;
    Vec3f saved_position;
    s32 result;

    ship_slide_surface_flags = 0;
    position.x = current->x;
    position.y = current->y;
    position.z = current->z;

    result = field_ship_retry_position(&position, direction, COLLISION(owner));
    if (result != 0) {
        target = (Vec3f *)HOST(DESCRIPTOR(owner)->position_18);
        saved_position = *target;

        *target = position;
        collision_list_update_world(DESCRIPTOR(owner));
        if (collision_list_find_touching(0x4800, DESCRIPTOR(owner)) != 0) {
            result = 0;
        }
        *target = saved_position;
    }

    if (result == 0) {
        result = landing_spot_find(&position, current, direction,
                             COLLISION(owner));
    }

    if (result == 0) {
        if (current->y != direction->y) {
            position.x = direction->x;
            position.z = direction->z;
            position.y = current->y;
            result = field_ship_retry_position(&position, direction,
                                 COLLISION(owner));
            if (result != 0) {
                current->x = position.x;
                current->y = position.y;
                current->z = position.z;
            } else {
                current->x = direction->x;
                current->y = direction->y;
                current->z = direction->z;
            }
        } else {
            current->x = direction->x;
            current->y = direction->y;
            current->z = direction->z;
        }
    } else {
        current->x = position.x;
        current->y = position.y;
        current->z = position.z;
    }

    return result;
}

/* --- 0x80116020: set the gate on the player's 0x800 button action --- */

/* Set the field_puzzle_look_gate gate; player_act_update ignores its controller-0x800 action while it is non-zero. */
/*
 * player_action_gate_set: set the gate on the player's 0x800 button action.
 *
 * Game: stores the value in field_puzzle_look_gate; while it is nonzero player_act_update ignores that action. The
 *   puzzle controller sets it.
 * In: the value.
 * Out: none.
 * Side effects: writes field_puzzle_look_gate.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void player_action_gate_set(int value) {
    field_puzzle_look_gate = value;
}

/* --- 0x80116028: float +0x2C of the current player variant --- */

/* Return the float at +0x2C of the current player-variant entry (player_variant_records). */
/*
 * player_variant_camera_value: float +0x2C of the current player variant.
 *
 * Game: answers player_variant_records[player_variant_index()] +0x2C, which the camera set-ups and the map
 *   trail read.
 * In: none.
 * Out: the float.
 * Side effects: as player_variant_index.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what the
 *   value measures is not worked out
 */
float player_variant_camera_value(void) {
    return player_variant_records[player_variant_index()].field_2C;
}

/* --- 0x8011605C: player footprint and volume from the variant table --- */

/*
 * Rebuild the player's +0x1C0 resource from variant entry player_variant_records[index]
 * and place it at the player's position.
 */
void player_variant_footprint(s32 index) {
    PlayerVariantFootprintEntry *entry = &((PlayerVariantFootprintEntry *)&player_variant_records)[index];

    /* Entry header (0x24 bytes). */
    words_copy_block(player_floor_probe_offsets, entry, 0x24);

    if ((*(FieldActor * *)&player_actor)->resource_1C0 != 0) {
        collision_list_unlink(((PlayerVariantFootprintResource *)skies_host_address((*(FieldActor * *)&player_actor)->resource_1C0)));
        arena_free_list0(((PlayerVariantFootprintResource *)skies_host_address((*(FieldActor * *)&player_actor)->resource_1C0)));
        (*(FieldActor * *)&player_actor)->resource_1C0 = 0;
    }

    /* 0x60-byte resource descriptor; the new resource is not null-checked. */
    words_copy_block(player_box_template, entry->field_34, 0x60);
    (*(FieldActor * *)&player_actor)->resource_1C0 = skies_guest_address(collision_list_new_box(player_box_template));
    ((PlayerVariantFootprintResource *)skies_host_address((*(FieldActor * *)&player_actor)->resource_1C0))->field_10 = 0x8000;
    ((PlayerVariantFootprintResource *)skies_host_address((*(FieldActor * *)&player_actor)->resource_1C0))->field_12 = 0x2F;
    ((PlayerVariantFootprintResource *)skies_host_address((*(FieldActor * *)&player_actor)->resource_1C0))->field_08 = ((PlayerVariantFootprintResourceInput *)skies_host_address((*(FieldActor * *)&player_actor)->input))->field_04;
    ((f32 *)skies_host_address(((PlayerVariantFootprintResource *)skies_host_address((*(FieldActor * *)&player_actor)->resource_1C0))->field_18))[0] = (*(FieldActor * *)&player_actor)->position.x;
    ((f32 *)skies_host_address(((PlayerVariantFootprintResource *)skies_host_address((*(FieldActor * *)&player_actor)->resource_1C0))->field_18))[1] = (*(FieldActor * *)&player_actor)->position.y;
    ((f32 *)skies_host_address(((PlayerVariantFootprintResource *)skies_host_address((*(FieldActor * *)&player_actor)->resource_1C0))->field_18))[2] = (*(FieldActor * *)&player_actor)->position.z;
    ((u32 *)skies_host_address(((PlayerVariantFootprintResource *)skies_host_address((*(FieldActor * *)&player_actor)->resource_1C0))->field_20))[0] = (*(FieldActor * *)&player_actor)->angle_x;
    ((u32 *)skies_host_address(((PlayerVariantFootprintResource *)skies_host_address((*(FieldActor * *)&player_actor)->resource_1C0))->field_20))[1] = (*(FieldActor * *)&player_actor)->angle_u32;
    ((u32 *)skies_host_address(((PlayerVariantFootprintResource *)skies_host_address((*(FieldActor * *)&player_actor)->resource_1C0))->field_20))[2] = (*(FieldActor * *)&player_actor)->angle_z;
    collision_list_update_world(((PlayerVariantFootprintResource *)skies_host_address((*(FieldActor * *)&player_actor)->resource_1C0)));
}

/* --- 0x801161B4: index of the current player variant --- */

/*
 * Map the changed-player id player_change_id to a variant index 0..4 for
 * player_variant_records and mirror it into script_byte_variables[0x10].
 */
/*
 * player_variant_index: index of the current player variant.
 *
 * Game: maps the changed-player id player_change_id (50100 to 50500 in hundreds, or 0) to 0 to 4 and
 *   mirrors it in script_byte_variables +0x10.
 * In: none.
 * Out: 0 to 4.
 * Side effects: writes script_byte_variables +0x10.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 player_variant_index(void) {
    s32 index;
    u32 value = player_change_id;

    /* Ids 0xC3B4..0xC544 (50100..50500) step by 100. */
    if (value == 0 || value == 0xC3B4) {
        index = 0;
    } else if (value == 0xC418) {
        index = 1;
    } else if (value == 0xC47C) {
        index = 2;
    } else if (value == 0xC4E0) {
        index = 3;
    } else if (value == 0xC544) {
        index = 4;
    } else {
        index = 0;
    }

    /* Always true. */
    if (index != -1) {
        ((u8 *)&script_byte_variables)[0x10] = index;
    }

    return index;
}
