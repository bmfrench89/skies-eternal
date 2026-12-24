/*
 * collision_volumes: collision volume lists: one capsule, one box, and the sorted node list..
 */

#include "guest.h"
#include "collision_match_context.h"

typedef signed int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;
typedef unsigned short u16;
typedef signed short s16;

typedef struct Vec3 {
    f32 x;
    f32 y;
    f32 z;
} Vec3;

typedef struct VolumePushCapsuleEndFromBoxBox {
    Vec3 corner[8];
} VolumePushCapsuleEndFromBoxBox;

typedef struct VolumePushCapsuleEndFromBoxPlane {
    Vec3 point;
    Vec3 normal;
} VolumePushCapsuleEndFromBoxPlane;

typedef struct VolumePushCapsuleEndFromBoxEdge {
    Vec3 origin;
    Vec3 direction;
} VolumePushCapsuleEndFromBoxEdge;

typedef struct VolumePushCapsuleEndFromBoxSphere {
    u8 pad_00[0xC];
    Vec3 position;
    f32 radius;
} VolumePushCapsuleEndFromBoxSphere;

typedef struct VolumePushCapsuleEndFromBoxFace {
    u8 pad_00[8];
} VolumePushCapsuleEndFromBoxFace;

typedef struct VolumePushSphereFromBoxSphere {
    Vec3 position;
    f32 radius;
} VolumePushSphereFromBoxSphere;

typedef struct Capsule {
    Vec3 endpoint_a;
    Vec3 endpoint_b;
    f32 radius;
} Capsule;

typedef struct Segment {
    Vec3 endpoint_b;
    Vec3 delta;
} Segment;

typedef struct Sphere {
    Vec3 center;
    f32 radius;
} Sphere;

typedef struct VolumePushSphereFromCapsuleSegment {
    Vec3 start;
    Vec3 end;
    f32 radius;
} VolumePushSphereFromCapsuleSegment;

typedef struct Line {
    Vec3 point;
    Vec3 direction;
} Line;

typedef struct Vec3f {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} Vec3f;

typedef struct CollisionListNewCapsuleVec3u {
    u32 x;
    u32 y;
    u32 z;
} CollisionListNewCapsuleVec3u;

typedef struct CollisionListNewCapsulePair {
    u32 first;
    u32 second;
} CollisionListNewCapsulePair;

typedef struct CollisionListNewCapsuleInput {
    CollisionListNewCapsulePair field_00;
    u32 field_08;
    CollisionListNewCapsulePair field_0c;
    u32 field_14;
    f32 field_18;
} CollisionListNewCapsuleInput;

typedef struct CollisionListNewCapsuleObject {
    u32 field_00;
    u32 field_04;
    u32 field_08;
    s16 field_0c;
    u16 field_0e;
    u32 field_10;
    u32 field_14;
    GuestPtr field_18;
    GuestPtr field_1c;
    GuestPtr field_20;
    u32 field_24;
    u32 field_28;
    u32 field_2c;
    u32 field_30;
    u32 field_34;
    CollisionListNewCapsulePair field_38;
    u32 field_40;
    CollisionListNewCapsulePair field_44;
    u32 field_4c;
    f32 field_50;
    u32 field_54;
    u32 field_58;
    u32 field_5c;
    u32 field_60;
    u32 field_64;
    u32 field_68;
    u32 field_6c;
    Vec3 vector_70;
    Vec3 vector_7c;
    CollisionListNewCapsuleVec3u vector_88;
} CollisionListNewCapsuleObject;

typedef struct CollisionListNewSphereInput {
    CollisionListNewCapsulePair field_00;
    u32 field_08;
    f32 field_0c;
} CollisionListNewSphereInput;

typedef struct CollisionListNewSphereObject {
    u32 field_00;
    u32 field_04;
    u32 field_08;
    s16 field_0c;
    u16 field_0e;
    u32 field_10;
    u32 field_14;
    GuestPtr field_18;
    GuestPtr field_1c;
    GuestPtr field_20;
    u32 field_24;
    u32 field_28;
    u32 field_2c;
    u32 field_30;
    u32 field_34;
    CollisionListNewCapsulePair field_38;
    u32 field_40;
    f32 field_44;
    u32 field_48;
    u32 field_4c;
    u32 field_50;
    u32 field_54;
    Vec3 vector_58;
    Vec3 vector_64;
    CollisionListNewCapsuleVec3u vector_70;
} CollisionListNewSphereObject;

typedef struct CollisionListNewBoxVec3s32 {
    s32 x;
    s32 y;
    s32 z;
} CollisionListNewBoxVec3s32;

typedef struct CollisionListNewBoxRecord {
    u32 first;
    u32 second;
    u32 third;
} CollisionListNewBoxRecord;

typedef struct CollisionListNewBoxDescriptor {
    CollisionListNewBoxRecord records[8];
} CollisionListNewBoxDescriptor;

typedef struct CollisionListNewBoxInput {
    CollisionListNewBoxDescriptor descriptor;
} CollisionListNewBoxInput;

typedef struct CollisionListNewBoxObject {
    u32 field_00;
    u32 field_04;
    u32 field_08;
    s16 field_0c;
    u16 field_0e;
    u32 field_10;
    u32 field_14;
    GuestPtr field_18;
    GuestPtr field_1c;
    GuestPtr field_20;
    u32 field_24;
    u32 field_28;
    u32 field_2c;
    u32 field_30;
    u32 field_34;
    CollisionListNewBoxDescriptor descriptor;
    u8 pad_98[0x60];
    Vec3 vector_f8;
    Vec3 vector_104;
    CollisionListNewBoxVec3s32 vector_110;
} CollisionListNewBoxObject;

typedef struct CollisionShapeTestCapsuleShapeHeader {
    s32 kind_00;
} CollisionShapeTestCapsuleShapeHeader;

typedef struct CollisionShapeTestCapsuleBoxShape {
    s32 kind_00;
    Vec3 points_04[8];
    Vec3 world_points_64[8];
} CollisionShapeTestCapsuleBoxShape;

typedef struct CollisionShapeTestCapsuleSphereShape {
    s32 kind_00;
    Vec3 center_04;
    f32 radius_10;
    Vec3 world_center_14;
    f32 world_radius_20;
} CollisionShapeTestCapsuleSphereShape;

typedef struct CollisionShapeTestCapsuleCapsuleShape {
    s32 kind_00;
    Vec3 start_04;
    Vec3 end_10;
    f32 radius_1C;
    Vec3 world_start_20;
    Vec3 world_end_2C;
    f32 world_radius_38;
} CollisionShapeTestCapsuleCapsuleShape;

typedef struct CollisionListUpdateWorldResourceEntry {
    s32 type;
} CollisionListUpdateWorldResourceEntry;

typedef struct CollisionListUpdateWorldResource {
    u8 pad_00[0x0C];
    s16 count_0C;
    u8 pad_0E[0x0A];
    unsigned int position_18 /* guest address: Vec3 * */;
    unsigned int scale_1C /* guest address: Vec3 * */;
    unsigned int rotation_20 /* guest address: CollisionListNewBoxVec3s32 * */;
    unsigned int position2_24 /* guest address: Vec3 * */;
    unsigned int rotation2_28 /* guest address: CollisionListNewBoxVec3s32 * */;
    u8 pad_2C[0x08];
    CollisionListUpdateWorldResourceEntry entries_34[1];
} CollisionListUpdateWorldResource;

typedef struct RouteResourceNode {
    unsigned char pad_00[0x2C];
    unsigned int prev_2C /* guest address: struct RouteResourceNode * */;
    unsigned int next_30 /* guest address: struct RouteResourceNode * */;
} RouteResourceNode;

typedef struct CollisionSortedNodeInsertRouteResourceNode {
    unsigned char pad_00[0x0E];
    u16 order_0E;
    unsigned char pad_10[0x1C];
    unsigned int prev_2C /* guest address: struct CollisionSortedNodeInsertRouteResourceNode * */;
    unsigned int next_30 /* guest address: struct CollisionSortedNodeInsertRouteResourceNode * */;
} CollisionSortedNodeInsertRouteResourceNode;

typedef struct RouteMatchNode {
    s32 type_00;
    unsigned char pad_04[0x08];
    s16 count_0C;
    unsigned char pad_0E[0x02];
    u32 resource_10;
    unsigned char pad_14[0xB0];
} RouteMatchNode;

typedef struct RouteMatchRoot {
    s32 type_00;
    unsigned char pad_04[0x08];
    s16 count_0C;
    unsigned char pad_0E[0x02];
    u32 resource_10;
    unsigned char pad_14[0x20];
    RouteMatchNode entries_34[1];
} RouteMatchRoot;

_Static_assert(sizeof(CollisionListNewCapsuleInput) == 0x1C, "the capsule template is seven retail words");
_Static_assert(__builtin_offsetof(CollisionListNewCapsuleObject, field_34) == 0x34, "the volume list header keeps its retail 0x34 bytes");
_Static_assert(__builtin_offsetof(CollisionListNewCapsuleObject, vector_70) == 0x70, "the capsule volume keeps its retail 0x3C bytes");
_Static_assert(sizeof(CollisionListNewCapsuleObject) == 0x94, "the object is the retail 0x94-byte block");
_Static_assert(__builtin_offsetof(CollisionListNewSphereObject, field_34) == 0x34, "the volume list header keeps its retail 0x34 bytes");
_Static_assert(__builtin_offsetof(CollisionListNewSphereObject, vector_58) == 0x58, "the sphere volume keeps its retail 0x24 bytes");
_Static_assert(sizeof(CollisionListNewSphereObject) == 0x7C, "the object is the retail 0x7C-byte block");
_Static_assert(__builtin_offsetof(CollisionListNewBoxObject, field_34) == 0x34, "the volume list header keeps its retail 0x34 bytes");
_Static_assert(__builtin_offsetof(CollisionListNewBoxObject, vector_f8) == 0xF8, "the box volume keeps its retail 0xC4 bytes");
_Static_assert(sizeof(CollisionListNewBoxObject) == 0x11C, "the object is the retail 0x11C-byte block");
_Static_assert(__builtin_offsetof(RouteMatchRoot, entries_34) == 0x34, "the volume list header keeps its retail 0x34 bytes");

extern VolumePushCapsuleEndFromBoxFace box_faces_for_sphere[];
extern VolumePushCapsuleEndFromBoxFace box_faces_for_capsule[];
extern CollisionMatchContext collision_match_context;
extern s16 collision_volume_count;
extern void *collision_volume_list_tail;
extern void *collision_volume_list;

extern s32 face_point_in_triangle(f32 u, f32 v, VolumePushCapsuleEndFromBoxFace *face, Vec3 *corners);
extern s32 point_in_quad_xy(f32 u, f32 v, VolumePushCapsuleEndFromBoxFace *face, Vec3 *corners);
extern void arena_free_list0_clone(void *handle);
extern CollisionListNewCapsuleObject *arena_allocate_counted_flagged_list0(s32 count, s32 size);
extern s32 geometry_boxes_intersect(void *target, Vec3 *points);
extern s32 geometry_box_capsule_intersect(Vec3 *points, void *target);
extern s32 geometry_box_sphere_intersect(Vec3 *points, void *target);
extern s32 geometry_capsules_intersect(void *target, Vec3 *capsule);
extern s32 geometry_sphere_capsule_intersect(Vec3 *sphere, void *target);
extern s32 geometry_spheres_intersect(void *target, Vec3 *sphere);
extern void geometry_closest_points_of_lines(Segment *left, Segment *right, Vec3 *left_closest, Vec3 *right_closest);
extern f32 geometry_point_line_distance(Vec3 *point, VolumePushCapsuleEndFromBoxEdge *edge, Vec3 *projected);
extern f32 geometry_point_plane_distance(Vec3 *point, VolumePushCapsuleEndFromBoxPlane *plane, Vec3 *projected);
extern void geometry_three_point_normal(Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *normal);
extern void render_matrix_transform_point(void *matrix, Vec3 *input, Vec3 *output);
extern void render_matrix_rotate_yxz(void *matrix, s32 x, s32 y, s32 z);
extern void render_matrix_scale(void *matrix, f32 x, f32 y, f32 z);
extern void render_matrix_translate(void *matrix, f32 x, f32 y, f32 z);
extern void render_matrix_set_identity(void *matrix);
extern f32 vector_normalise(Vec3 *vector);
extern void *memset(void *destination, s32 value, u32 size);

void volume_push_capsule_end_from_box(Vec3 *result, VolumePushCapsuleEndFromBoxSphere *sphere, VolumePushCapsuleEndFromBoxBox *box);
void volume_push_sphere_from_box(Vec3 *result, VolumePushSphereFromBoxSphere *sphere, VolumePushCapsuleEndFromBoxBox *box);
void box_corners_sort(Vec3 *records);
void volume_push_capsule_from_capsule(Vec3 *out, Capsule *left, Capsule *right);
void volume_push_sphere_from_capsule(Vec3 *out, Sphere *sphere, VolumePushSphereFromCapsuleSegment *segment);
void volume_push_sphere_from_sphere(Vec3f *out, Vec3f *left, Vec3f *right);
void volume_push_box_from_shape(Vec3 *out, void *left, void *right);
void volume_push_out(Vec3 *out, void *left, void *right);
CollisionListNewCapsuleObject *collision_list_new_capsule(CollisionListNewCapsuleInput *input);
CollisionListNewSphereObject *collision_list_new_sphere(CollisionListNewSphereInput *input);
CollisionListNewBoxObject *collision_list_new_box(CollisionListNewBoxInput *input);
void *collision_shape_test_capsule(void *target, void *shape);
void *collision_shape_test_sphere(void *target, void *shape);
void *collision_shape_test_box(void *target, void *shape);
void *collision_shape_to_world(void *matrix, Vec3 *scale, void *shape);
void collision_list_update_world(CollisionListUpdateWorldResource *resource);
void collision_sorted_list_empty(void);
void collision_sorted_node_remove(void *handle);
void collision_list_unlink(RouteResourceNode* node);
void collision_sorted_node_insert(CollisionSortedNodeInsertRouteResourceNode* node);
s32 collision_lists_touch(RouteMatchRoot *left, RouteMatchRoot *right);

/* --- 0x802205E0: push a capsule's end point out of a box --- */

/*
 * volume_push_capsule_end_from_box: push a capsule's end point out of a box.
 *
 * Game: treats the capsule's end and radius as a sphere and does as volume_push_sphere_from_box.
 * In: output, capsule, box corners.
 * Out: the push vector, or the sentinel lbl_8034C594 in each component when they do not overlap.
 * Side effects: writes the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
#pragma STDC FP_CONTRACT ON /* skies: on */
void volume_push_capsule_end_from_box(Vec3 *result, VolumePushCapsuleEndFromBoxSphere *sphere, VolumePushCapsuleEndFromBoxBox *box)
{
    VolumePushCapsuleEndFromBoxBox corners;
    VolumePushCapsuleEndFromBoxPlane planes[4];
    Vec3 projected[4];
    VolumePushCapsuleEndFromBoxEdge edge;
    Vec3 delta;
    f32 distances[4];
    s32 best;
    s32 i;
    s32 vertex;
    f32 zero;
    f32 nearest;

    for (i = 0; i < 8; i++) {
        corners.corner[i] = box->corner[i];
    }
    box_corners_sort(corners.corner);

    best = 0;
    geometry_three_point_normal(&corners.corner[0], &corners.corner[1], &corners.corner[5], &planes[0].normal);
    planes[1].point.x = planes[0].point.x = corners.corner[1].x;
    planes[1].point.y = planes[0].point.y = corners.corner[1].y;
    planes[1].point.z = planes[0].point.z = corners.corner[1].z;
    distances[0] = geometry_point_plane_distance(&sphere->position, &planes[0], &projected[0]);
    if (face_point_in_triangle(projected[0].y, projected[0].z, &box_faces_for_capsule[0], corners.corner) == 0) {
        distances[0] = 65536.0f;
    }

    geometry_three_point_normal(&corners.corner[1], &corners.corner[2], &corners.corner[6], &planes[1].normal);
    distances[1] = geometry_point_plane_distance(&sphere->position, &planes[1], &projected[1]);
    if (point_in_quad_xy(projected[1].x, projected[1].y, &box_faces_for_capsule[1], corners.corner) == 0) {
        distances[1] = 65536.0f;
    }
    if (distances[0] > distances[1]) {
        best = 1;
    }

    geometry_three_point_normal(&corners.corner[2], &corners.corner[3], &corners.corner[7], &planes[2].normal);
    planes[3].point.x = planes[2].point.x = corners.corner[3].x;
    planes[3].point.y = planes[2].point.y = corners.corner[3].y;
    planes[3].point.z = planes[2].point.z = corners.corner[3].z;
    distances[2] = geometry_point_plane_distance(&sphere->position, &planes[2], &projected[2]);
    if (face_point_in_triangle(projected[2].y, projected[2].z, &box_faces_for_capsule[2], corners.corner) == 0) {
        distances[2] = 65536.0f;
    }
    if (distances[best] > distances[2]) {
        best = 2;
    }

    geometry_three_point_normal(&corners.corner[7], &corners.corner[3], &corners.corner[0], &planes[3].normal);
    distances[3] = geometry_point_plane_distance(&sphere->position, &planes[3], &projected[3]);
    if (point_in_quad_xy(projected[3].x, projected[3].y, &box_faces_for_capsule[3], corners.corner) == 0) {
        distances[3] = 65536.0f;
    }
    if (distances[best] > distances[3]) {
        best = 3;
    }

    if (65536.0f != (nearest = distances[best])) {
        if (nearest < sphere->radius) {
            vector_normalise(&planes[best].normal);
            result->x = sphere->radius * planes[best].normal.x - (sphere->position.x - projected[best].x);
            result->y = sphere->radius * planes[best].normal.y - (sphere->position.y - projected[best].y);
            result->z = sphere->radius * planes[best].normal.z - (sphere->position.z - projected[best].z);
        } else {
            result->z = 0.0f;
            result->y = 0.0f;
            result->x = 0.0f;
        }
    } else {
        for (i = 0, vertex = 0; i < 4; i++) {
            edge.origin.x = corners.corner[i + 4].x;
            edge.origin.y = corners.corner[i + 4].y;
            edge.origin.z = corners.corner[i + 4].z;
            edge.direction.x = corners.corner[i].x - corners.corner[i + 4].x;
            edge.direction.y = corners.corner[i].y - corners.corner[i + 4].y;
            edge.direction.z = corners.corner[i].z - corners.corner[i + 4].z;
            distances[i] = geometry_point_line_distance(&sphere->position, &edge, &projected[i]);
            if (distances[i] < distances[vertex]) {
                vertex = i;
            }
        }
        delta.x = sphere->position.x - projected[vertex].x;
        edge.direction.x = delta.x;
        delta.y = sphere->position.y - projected[vertex].y;
        edge.direction.y = delta.y;
        delta.z = sphere->position.z - projected[vertex].z;
        edge.direction.z = delta.z;
        if (0.0f == delta.x && 0.0f == delta.y && 0.0f == delta.z) {
            result->z = 0.0f;
            result->y = 0.0f;
            result->x = 0.0f;
        } else if (distances[vertex] < sphere->radius) {
            vector_normalise(&delta);
            result->x = delta.x * sphere->radius - edge.direction.x;
            result->y = delta.y * sphere->radius - edge.direction.y;
            result->z = delta.z * sphere->radius - edge.direction.z;
        } else {
            result->z = 0.0f;
            result->y = 0.0f;
            result->x = 0.0f;
        }
    }
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x80220B14: push a sphere out of a box --- */

/*
 * volume_push_sphere_from_box: push a sphere out of a box.
 *
 * Game: sorts the corners, measures the sphere's centre against the four side faces and takes the
 *   nearest face it projects onto; with none, the nearest vertical edge. Answers the vector that
 *   moves the sphere a radius clear.
 * In: output, sphere, box corners.
 * Out: the push vector, or the sentinel lbl_8034C594 in each component when they do not overlap.
 * Side effects: writes the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
#pragma STDC FP_CONTRACT ON /* skies: on */
void volume_push_sphere_from_box(Vec3 *result, VolumePushSphereFromBoxSphere *sphere, VolumePushCapsuleEndFromBoxBox *box)
{
    VolumePushCapsuleEndFromBoxBox corners;
    VolumePushCapsuleEndFromBoxPlane planes[4];
    Vec3 projected[4];
    VolumePushCapsuleEndFromBoxEdge edge;
    Vec3 delta;
    f32 distances[4];
    s32 best;
    s32 i;
    s32 vertex;
    f32 zero;
    f32 nearest;

    for (i = 0; i < 8; i++) {
        corners.corner[i] = box->corner[i];
    }
    box_corners_sort(corners.corner);

    best = 0;
    geometry_three_point_normal(&corners.corner[0], &corners.corner[1], &corners.corner[5], &planes[0].normal);
    planes[1].point.x = planes[0].point.x = corners.corner[1].x;
    planes[1].point.y = planes[0].point.y = corners.corner[1].y;
    planes[1].point.z = planes[0].point.z = corners.corner[1].z;
    distances[0] = geometry_point_plane_distance(&sphere->position, &planes[0], &projected[0]);
    if (face_point_in_triangle(projected[0].y, projected[0].z, &box_faces_for_sphere[0], corners.corner) == 0) {
        distances[0] = 65536.0f;
    }

    geometry_three_point_normal(&corners.corner[1], &corners.corner[2], &corners.corner[6], &planes[1].normal);
    distances[1] = geometry_point_plane_distance(&sphere->position, &planes[1], &projected[1]);
    if (point_in_quad_xy(projected[1].x, projected[1].y, &box_faces_for_sphere[1], corners.corner) == 0) {
        distances[1] = 65536.0f;
    }
    if (distances[0] > distances[1]) {
        best = 1;
    }

    geometry_three_point_normal(&corners.corner[2], &corners.corner[3], &corners.corner[7], &planes[2].normal);
    planes[3].point.x = planes[2].point.x = corners.corner[3].x;
    planes[3].point.y = planes[2].point.y = corners.corner[3].y;
    planes[3].point.z = planes[2].point.z = corners.corner[3].z;
    distances[2] = geometry_point_plane_distance(&sphere->position, &planes[2], &projected[2]);
    if (face_point_in_triangle(projected[2].y, projected[2].z, &box_faces_for_sphere[2], corners.corner) == 0) {
        distances[2] = 65536.0f;
    }
    if (distances[best] > distances[2]) {
        best = 2;
    }

    geometry_three_point_normal(&corners.corner[7], &corners.corner[3], &corners.corner[0], &planes[3].normal);
    distances[3] = geometry_point_plane_distance(&sphere->position, &planes[3], &projected[3]);
    if (point_in_quad_xy(projected[3].x, projected[3].y, &box_faces_for_sphere[3], corners.corner) == 0) {
        distances[3] = 65536.0f;
    }
    if (distances[best] > distances[3]) {
        best = 3;
    }

    if (65536.0f != (nearest = distances[best])) {
        if (nearest < sphere->radius) {
            vector_normalise(&planes[best].normal);
            result->x = sphere->radius * planes[best].normal.x - (sphere->position.x - projected[best].x);
            result->y = sphere->radius * planes[best].normal.y - (sphere->position.y - projected[best].y);
            result->z = sphere->radius * planes[best].normal.z - (sphere->position.z - projected[best].z);
        } else {
            result->z = 0.0f;
            result->y = 0.0f;
            result->x = 0.0f;
        }
    } else {
        for (i = 0, vertex = 0; i < 4; i++) {
            edge.origin.x = corners.corner[i + 4].x;
            edge.origin.y = corners.corner[i + 4].y;
            edge.origin.z = corners.corner[i + 4].z;
            edge.direction.x = corners.corner[i].x - corners.corner[i + 4].x;
            edge.direction.y = corners.corner[i].y - corners.corner[i + 4].y;
            edge.direction.z = corners.corner[i].z - corners.corner[i + 4].z;
            distances[i] = geometry_point_line_distance(&sphere->position, &edge, &projected[i]);
            if (distances[i] < distances[vertex]) {
                vertex = i;
            }
        }
        delta.x = sphere->position.x - projected[vertex].x;
        edge.direction.x = delta.x;
        delta.y = sphere->position.y - projected[vertex].y;
        edge.direction.y = delta.y;
        delta.z = sphere->position.z - projected[vertex].z;
        edge.direction.z = delta.z;
        if (0.0f == delta.x && 0.0f == delta.y && 0.0f == delta.z) {
            result->z = 0.0f;
            result->y = 0.0f;
            result->x = 0.0f;
        } else if (distances[vertex] < sphere->radius) {
            vector_normalise(&delta);
            result->x = delta.x * sphere->radius - edge.direction.x;
            result->y = delta.y * sphere->radius - edge.direction.y;
            result->z = delta.z * sphere->radius - edge.direction.z;
        } else {
            result->z = 0.0f;
            result->y = 0.0f;
            result->x = 0.0f;
        }
    }
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x80221048: sort a box's eight corners into the canonical order --- */

#define SWAP_WITH_TEMP(temp, left, right) \
    do { \
        (temp) = *(left); \
        *(left) = *(right); \
        *(right) = (temp); \
    } while (0)

/*
 * box_corners_sort: sort a box's eight corners into the canonical order.
 *
 * Game: by descending y, each half of four by ascending x, then four pair swaps on z, so the faces
 *   can be addressed by index.
 * In: eight points.
 * Out: none.
 * Side effects: reorders the points.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void box_corners_sort(Vec3 *records)
{
    Vec3 temp[7];
    s32 i;
    s32 j;

    for (i = 0; i < 7; i++) {
        for (j = i + 1; j < 8; j++) {
            if (records[i].y < records[j].y) {
                SWAP_WITH_TEMP(temp[6], &records[j], &records[i]);
            }
        }
    }

    for (i = 0; i < 3; i++) {
        for (j = i + 1; j < 4; j++) {
            if (records[i].x > records[j].x) {
                SWAP_WITH_TEMP(temp[0], &records[j], &records[i]);
            }
        }
    }

    for (i = 4; i < 7; i++) {
        for (j = i + 1; j < 8; j++) {
            if (records[i].x > records[j].x) {
                SWAP_WITH_TEMP(temp[1], &records[j], &records[i]);
            }
        }
    }

    if (records[0].z < records[1].z) {
        SWAP_WITH_TEMP(temp[2], &records[1], &records[0]);
    }
    if (records[2].z > records[3].z) {
        SWAP_WITH_TEMP(temp[3], &records[3], &records[2]);
    }
    if (records[4].z < records[5].z) {
        SWAP_WITH_TEMP(temp[4], &records[5], &records[4]);
    }
    if (records[6].z > records[7].z) {
        SWAP_WITH_TEMP(temp[5], &records[7], &records[6]);
    }
}

/* --- 0x80221328: push a capsule out of a capsule --- */

#define SET_POINT_PROJECTS_INSIDE(result, point, capsule, distance, radius_sum) \
    do { \
        if ((distance) <= (radius_sum)) { \
            Vec3 endpoint_b_delta; \
            Vec3 endpoint_a_delta; \
            endpoint_a_delta.x = (capsule)->endpoint_a.x - (point)->x; \
            endpoint_b_delta.x = (capsule)->endpoint_b.x - (point)->x; \
            endpoint_a_delta.y = (capsule)->endpoint_a.y - (point)->y; \
            endpoint_a_delta.z = (capsule)->endpoint_a.z - (point)->z; \
            endpoint_b_delta.y = (capsule)->endpoint_b.y - (point)->y; \
            endpoint_b_delta.z = (capsule)->endpoint_b.z - (point)->z; \
            if (0.0f >= endpoint_a_delta.x * endpoint_b_delta.x && \
                0.0f >= endpoint_a_delta.y * endpoint_b_delta.y && \
                0.0f >= endpoint_a_delta.z * endpoint_b_delta.z) { \
                (result) = 1; \
            } else { \
                (result) = 0; \
            } \
        } else { \
            (result) = 0; \
        } \
    } while (0)

/*
 * volume_push_capsule_from_capsule: push a capsule out of a capsule.
 *
 * Game: projects each capsule's ends on the other's axis and pushes from the nearest end that
 *   lands inside; otherwise from the closest points of the two axes. The push is the radii plus
 *   0.1.
 * In: output, two capsules.
 * Out: the push vector (0 when the points coincide).
 * Side effects: writes the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void volume_push_capsule_from_capsule(Vec3 *out, Capsule *left, Capsule *right)
{
    Segment segments[2];
    Vec3 closest[4];
    Vec3 selected;
    Vec3 delta;
    f32 left_distance_a;
    f32 left_distance_b;
    f32 right_distance_a;
    f32 right_distance_b;
    f32 radius_sum;
    s32 inside_a;
    s32 inside_b;
    s32 choice;

    segments[0].delta.x = left->endpoint_a.x - left->endpoint_b.x;
    segments[0].delta.y = left->endpoint_a.y - left->endpoint_b.y;
    segments[0].delta.z = left->endpoint_a.z - left->endpoint_b.z;
    segments[0].endpoint_b.x = left->endpoint_b.x;
    segments[0].endpoint_b.y = left->endpoint_b.y;
    segments[0].endpoint_b.z = left->endpoint_b.z;

    segments[1].delta.x = right->endpoint_a.x - right->endpoint_b.x;
    segments[1].delta.y = right->endpoint_a.y - right->endpoint_b.y;
    segments[1].delta.z = right->endpoint_a.z - right->endpoint_b.z;
    segments[1].endpoint_b.x = right->endpoint_b.x;
    segments[1].endpoint_b.y = right->endpoint_b.y;
    segments[1].endpoint_b.z = right->endpoint_b.z;

    left_distance_a =
        geometry_point_line_distance(&left->endpoint_a, &segments[1], &closest[0]);
    left_distance_b =
        geometry_point_line_distance(&left->endpoint_b, &segments[1], &closest[1]);
    radius_sum = left->radius + right->radius;

    SET_POINT_PROJECTS_INSIDE(inside_a, &closest[0], right,
                              left_distance_a, radius_sum);
    SET_POINT_PROJECTS_INSIDE(inside_b, &closest[1], right,
                              left_distance_b, radius_sum);
    if (inside_a != 0 || inside_b != 0) {
        if (inside_a != 0 && inside_b != 0) {
            if (left_distance_a > left_distance_b) {
                selected = left->endpoint_b;
                choice = 1;
            } else {
                selected = left->endpoint_a;
                choice = 0;
            }
        } else if (inside_a != 0) {
            selected = left->endpoint_a;
            choice = 0;
        } else {
            selected = left->endpoint_b;
            choice = 1;
        }
        delta.x = selected.x - closest[choice].x;
        delta.y = selected.y - closest[choice].y;
        delta.z = selected.z - closest[choice].z;
        if (delta.x == 0.0f && delta.y == 0.0f && delta.z == 0.0f) {
            out->z = 0.0f;
            out->y = 0.0f;
            out->x = 0.0f;
        } else {
            vector_normalise(&delta);
            radius_sum += 0.1f;
            delta.x *= radius_sum;
            delta.y *= radius_sum;
            delta.z *= radius_sum;
            out->x = closest[choice].x + delta.x - selected.x;
            out->y = closest[choice].y + delta.y - selected.y;
            out->z = closest[choice].z + delta.z - selected.z;
        }
        return;
    }

    right_distance_a =
        geometry_point_line_distance(&right->endpoint_a, &segments[0], &closest[2]);
    right_distance_b =
        geometry_point_line_distance(&right->endpoint_b, &segments[0], &closest[3]);
    SET_POINT_PROJECTS_INSIDE(inside_a, &closest[2], left,
                              right_distance_a, radius_sum);
    SET_POINT_PROJECTS_INSIDE(inside_b, &closest[3], left,
                              right_distance_b, radius_sum);
    if (inside_a != 0 || inside_b != 0) {
        if (inside_a != 0 && inside_b != 0) {
            if (right_distance_a > right_distance_b) {
                selected = right->endpoint_b;
                choice = 3;
            } else {
                selected = right->endpoint_a;
                choice = 2;
            }
        } else if (inside_a != 0) {
            selected = right->endpoint_a;
            choice = 2;
        } else {
            selected = right->endpoint_b;
            choice = 3;
        }
        delta.x = closest[choice].x - selected.x;
        delta.y = closest[choice].y - selected.y;
        delta.z = closest[choice].z - selected.z;
        if (delta.x == 0.0f && delta.y == 0.0f && delta.z == 0.0f) {
            out->z = 0.0f;
            out->y = 0.0f;
            out->x = 0.0f;
        } else {
            vector_normalise(&delta);
            radius_sum += 0.1f;
            delta.x *= radius_sum;
            delta.y *= radius_sum;
            delta.z *= radius_sum;
            out->x = selected.x + delta.x - closest[choice].x;
            out->y = selected.y + delta.y - closest[choice].y;
            out->z = selected.z + delta.z - closest[choice].z;
        }
        return;
    }

    geometry_closest_points_of_lines(&segments[0], &segments[1],
                &closest[0], &closest[1]);
    geometry_point_line_distance(&closest[0], &segments[1], &selected);
    delta.x = closest[0].x - selected.x;
    delta.y = closest[0].y - selected.y;
    delta.z = closest[0].z - selected.z;
    if (delta.x == 0.0f && delta.y == 0.0f && delta.z == 0.0f) {
        out->z = 0.0f;
        out->y = 0.0f;
        out->x = 0.0f;
        return;
    }
    vector_normalise(&delta);
    radius_sum += 0.1f;
    delta.x *= radius_sum;
    delta.y *= radius_sum;
    delta.z *= radius_sum;
    out->x = selected.x + delta.x - closest[0].x;
    out->y = selected.y + delta.y - closest[0].y;
    out->z = selected.z + delta.z - closest[0].z;
}

/* --- 0x80221AAC: push a sphere out of a capsule --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * volume_push_sphere_from_capsule: push a sphere out of a capsule.
 *
 * Game: takes the nearest point of the capsule's axis (clamped to its ends) and pushes the sphere
 *   to the radii plus 0.1 from it.
 * In: output, sphere, capsule.
 * Out: the push vector.
 * Side effects: writes the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void volume_push_sphere_from_capsule(Vec3 *out, Sphere *sphere, VolumePushSphereFromCapsuleSegment *segment)
{
    Line line;
    Vec3 delta;
    Vec3 end_delta;
    Vec3 closest;
    int outside;
    f32 distance;
    f32 start_distance;
    f32 end_distance;

    line.point.x = segment->end.x;
    line.point.y = segment->end.y;
    line.point.z = segment->end.z;
    line.direction.x = segment->start.x - segment->end.x;
    line.direction.y = segment->start.y - segment->end.y;
    line.direction.z = segment->start.z - segment->end.z;
    geometry_point_line_distance(&sphere->center, &line, &closest);

    delta.x = segment->start.x - closest.x;
    delta.y = segment->start.y - closest.y;
    delta.z = segment->start.z - closest.z;
    end_delta.y = segment->end.y - closest.y;
    end_delta.x = segment->end.x - closest.x;
    end_delta.z = segment->end.z - closest.z;
    outside = 0;
    if (0.0f >= delta.y * end_delta.y &&
        0.0f >= delta.x * end_delta.x &&
        0.0f >= delta.z * end_delta.z) {
        outside = 1;
    }
    if (outside == 0) {
        start_distance = delta.z * delta.z +
                         (delta.y * delta.y + delta.x * delta.x);
        end_distance = end_delta.z * end_delta.z +
                       (end_delta.x * end_delta.x +
                        end_delta.y * end_delta.y);
        if (start_distance > end_distance) {
            closest = segment->end;
        } else {
            closest = segment->start;
        }
    }

    delta.x = sphere->center.x - closest.x;
    delta.y = sphere->center.y - closest.y;
    delta.z = sphere->center.z - closest.z;
    if (delta.x == 0.0f && delta.y == 0.0f && delta.z == 0.0f) {
        out->z = 0.0f;
        out->y = 0.0f;
        out->x = 0.0f;
    } else {
        vector_normalise(&delta);
        distance = sphere->radius + segment->radius + 0.1f;
        delta.x *= distance;
        delta.y *= distance;
        delta.z *= distance;
        out->x = closest.x + delta.x - sphere->center.x;
        out->y = closest.y + delta.y - sphere->center.y;
        out->z = closest.z + delta.z - sphere->center.z;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80221D04: push a sphere out of a sphere --- */

/*
 * volume_push_sphere_from_sphere: push a sphere out of a sphere.
 *
 * Game: the vector that puts the first sphere at the radii plus 0.1 from the second.
 * In: output, two spheres.
 * Out: the push vector.
 * Side effects: writes the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void volume_push_sphere_from_sphere(Vec3f *out, Vec3f *left, Vec3f *right)
{
    Vec3f delta;
    f32 scale;

    delta.x = left->x - right->x;
    delta.y = left->y - right->y;
    delta.z = left->z - right->z;

    if (delta.x == 0.0f && delta.y == 0.0f && delta.z == 0.0f) {
        out->z = 0.0f;
        out->y = 0.0f;
        out->x = 0.0f;
    } else {
        vector_normalise(&delta);
        scale = left->w + right->w + 0.1f;
        delta.x *= scale;
        delta.y *= scale;
        delta.z *= scale;
        out->x = right->x + delta.x - left->x;
        out->y = right->y + delta.y - left->y;
        out->z = right->z + delta.z - left->z;
    }
}

/* --- 0x80221E24: push a box out of a sphere or capsule --- */

/*
 * volume_push_box_from_shape: push a box out of a sphere or capsule.
 *
 * Game: runs the sphere or capsule test against the box and reverses the answer (lbl_8034C5A0);
 *   box against box does nothing.
 * In: output, box corners, the other shape.
 * Out: the push vector.
 * Side effects: writes the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void volume_push_box_from_shape(Vec3 *out, void *left, void *right)
{
    switch (*(s32 *)right) {
    case 0:
        break;
    case 1:
        volume_push_sphere_from_box(out, (u8 *)right + 0x14, left);
        out->x *= -1.0f;
        out->y *= -1.0f;
        out->z *= -1.0f;
        break;
    case 2:
        volume_push_capsule_end_from_box(out, (u8 *)right + 0x20, left);
        out->x *= -1.0f;
        out->y *= -1.0f;
        out->z *= -1.0f;
        break;
    }
}

/* --- 0x80221EDC: push one collision shape out of another --- */

/*
 * volume_push_out: push one collision shape out of another.
 *
 * Game: dispatches on the two shapes' kinds (0 box, 1 sphere, 2 capsule) to the matching test. The
 *   camera probes, the ship and the player call it.
 * In: output, two shapes.
 * Out: the push vector.
 * Side effects: writes the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void volume_push_out(Vec3 *out, void *left, void *right)
{
    switch (*(s32 *)left) {
    case 0:
        volume_push_box_from_shape(out, (u8 *)left + 0x64, right);
        break;
    case 1:
        switch (*(s32 *)right) {
        case 0:
            volume_push_sphere_from_box(out, (u8 *)left + 0x14, (u8 *)right + 0x64);
            break;
        case 1:
            volume_push_sphere_from_sphere(out, (u8 *)left + 0x14, (u8 *)right + 0x14);
            break;
        case 2:
            volume_push_sphere_from_capsule(out, (u8 *)left + 0x14, (u8 *)right + 0x20);
            break;
        }
        break;
    case 2:
        switch (*(s32 *)right) {
        case 0:
            volume_push_capsule_end_from_box(out, (u8 *)left + 0x20, (u8 *)right + 0x64);
            break;
        case 1:
            volume_push_sphere_from_capsule(out, (u8 *)right + 0x14, (u8 *)left + 0x20);
            out->x *= -1.0f;
            out->y *= -1.0f;
            out->z *= -1.0f;
            break;
        case 2:
            volume_push_capsule_from_capsule(out, (u8 *)left + 0x20, (u8 *)right + 0x20);
            break;
        }
        break;
    }
}

/* --- 0x80222010: allocate a one-capsule collision volume list --- */

#define COLLISION_LIST_NEW_CAPSULE_POSITION(object) ((Vec3 *)HOST((object)->field_18))

#define COLLISION_LIST_NEW_CAPSULE_SCALE(object) ((Vec3 *)HOST((object)->field_1c))

#define COLLISION_LIST_NEW_CAPSULE_ROTATION(object) ((CollisionListNewCapsuleVec3u *)HOST((object)->field_20))

/*
 * Departure from the decomp: the object is the retail 0x94-byte block it allocates, a collision volume
 * list (a 0x34-byte header at retail offsets, then one 0x3C-byte capsule from +0x34)
 * followed by its own position, scale and rotation vectors, and it keeps that
 * layout, so the header's position, scale and rotation words (+0x18/+0x1C/+0x20) are
 * guest addresses of the object's own vectors (guest.h), stored with GUEST() and read
 * with HOST(). The input's and the capsule's words, which the decomp declares
 * `void *` but only copies, are the capsule's end points and radius (collision_shape_to_world
 * reads them as floats; camera_state_init's template is seven floats), so they are u32.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Allocates the 0x94-byte object, points its transform words at its vectors
 * (position and rotation zero, scale one), sets one volume and key 0xFFFF, copies
 * the capsule's two end points and radius from the input and marks the volume a
 * capsule (kind 2).
 */

CollisionListNewCapsuleObject *collision_list_new_capsule(CollisionListNewCapsuleInput *input) {
    CollisionListNewCapsuleObject *object = arena_allocate_counted_flagged_list0(1, 0x94);

    if (object != 0) {
        object->field_18 = GUEST(&object->vector_70);
        object->field_1c = GUEST(COLLISION_LIST_NEW_CAPSULE_POSITION(object) + 1);
        object->field_20 = GUEST((CollisionListNewCapsuleVec3u *)(COLLISION_LIST_NEW_CAPSULE_SCALE(object) + 1));
        object->field_24 = 0;
        object->field_28 = 0;
        COLLISION_LIST_NEW_CAPSULE_POSITION(object)->z = 0.0f;
        COLLISION_LIST_NEW_CAPSULE_POSITION(object)->y = 0.0f;
        COLLISION_LIST_NEW_CAPSULE_POSITION(object)->x = 0.0f;
        COLLISION_LIST_NEW_CAPSULE_ROTATION(object)->z = 0;
        COLLISION_LIST_NEW_CAPSULE_ROTATION(object)->y = 0;
        COLLISION_LIST_NEW_CAPSULE_ROTATION(object)->x = 0;
        COLLISION_LIST_NEW_CAPSULE_SCALE(object)->z = 1.0f;
        COLLISION_LIST_NEW_CAPSULE_SCALE(object)->y = 1.0f;
        COLLISION_LIST_NEW_CAPSULE_SCALE(object)->x = 1.0f;
        object->field_0c = 1;
        object->field_0e = 0xFFFF;
        object->field_00 = 0;
        object->field_30 = 0;
        object->field_2c = 0;
        object->field_38 = input->field_00;
        object->field_40 = input->field_08;
        object->field_44 = input->field_0c;
        object->field_4c = input->field_14;
        object->field_50 = input->field_18;
        object->field_34 = 2;
    }

    return object;
}

/* --- 0x80222128: allocate a one-sphere collision volume list --- */

#define COLLISION_LIST_NEW_SPHERE_POSITION(object) ((Vec3 *)HOST((object)->field_18))

#define COLLISION_LIST_NEW_SPHERE_SCALE(object) ((Vec3 *)HOST((object)->field_1c))

#define COLLISION_LIST_NEW_SPHERE_ROTATION(object) ((CollisionListNewCapsuleVec3u *)HOST((object)->field_20))

/*
 * Departure from the decomp: the object is the retail 0x7C-byte block it allocates, a collision volume
 * list (a 0x34-byte header at retail offsets, then one 0x24-byte sphere from +0x34)
 * followed by its own position, scale and rotation vectors, and it keeps that
 * layout, so the header's position, scale and rotation words (+0x18/+0x1C/+0x20) are
 * guest addresses of the object's own vectors (guest.h), stored with GUEST() and read
 * with HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Allocates the 0x7C-byte object, points its transform words at its vectors
 * (position and rotation zero, scale one), sets one volume and key 0xFFFF, copies
 * the sphere's centre and radius from the input and marks the volume a sphere
 * (kind 1).
 */

CollisionListNewSphereObject *collision_list_new_sphere(CollisionListNewSphereInput *input)
{
    CollisionListNewSphereObject *object = arena_allocate_counted_flagged_list0(1, 0x7c);

    if (object != 0) {
        object->field_18 = GUEST(&object->vector_58);
        object->field_1c = GUEST(COLLISION_LIST_NEW_SPHERE_POSITION(object) + 1);
        object->field_20 = GUEST((CollisionListNewCapsuleVec3u *)(COLLISION_LIST_NEW_SPHERE_SCALE(object) + 1));
        object->field_24 = 0;
        object->field_28 = 0;
        COLLISION_LIST_NEW_SPHERE_POSITION(object)->z = 0.0f;
        COLLISION_LIST_NEW_SPHERE_POSITION(object)->y = 0.0f;
        COLLISION_LIST_NEW_SPHERE_POSITION(object)->x = 0.0f;
        COLLISION_LIST_NEW_SPHERE_ROTATION(object)->z = 0;
        COLLISION_LIST_NEW_SPHERE_ROTATION(object)->y = 0;
        COLLISION_LIST_NEW_SPHERE_ROTATION(object)->x = 0;
        COLLISION_LIST_NEW_SPHERE_SCALE(object)->z = 1.0f;
        COLLISION_LIST_NEW_SPHERE_SCALE(object)->y = 1.0f;
        COLLISION_LIST_NEW_SPHERE_SCALE(object)->x = 1.0f;
        object->field_0c = 1;
        object->field_0e = 0xFFFF;
        object->field_00 = 0;
        object->field_30 = 0;
        object->field_2c = 0;
        object->field_38 = input->field_00;
        object->field_40 = input->field_08;
        object->field_44 = input->field_0c;
        object->field_34 = 1;
    }

    return object;
}

/* --- 0x80222224: allocate a one-box collision volume list --- */

#define COLLISION_LIST_NEW_BOX_POSITION(object) ((Vec3 *)HOST((object)->field_18))

#define COLLISION_LIST_NEW_BOX_SCALE(object) ((Vec3 *)HOST((object)->field_1c))

#define COLLISION_LIST_NEW_BOX_ROTATION(object) ((CollisionListNewBoxVec3s32 *)HOST((object)->field_20))

/*
 * Departure from the decomp: the object is the retail 0x11C-byte block it allocates, a collision volume
 * list (a 0x34-byte header at retail offsets, then one 0xC4-byte box from +0x34)
 * followed by its own position, scale and rotation vectors, and it keeps that
 * layout, so the header's position, scale and rotation words (+0x18/+0x1C/+0x20) are
 * guest addresses of the object's own vectors (guest.h), stored with GUEST() and read
 * with HOST(). The decomp's 8-byte pointers there moved every later field and wrote
 * past the block on the host.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Allocates and clears the 0x11C-byte object, points its transform words at its
 * vectors (position and rotation zero, scale one), sets one volume and key 0xFFFF,
 * copies the eight 0xC-byte box corners from the input, orders them (box_corners_sort)
 * and marks the volume a box (kind 0).
 */

CollisionListNewBoxObject *collision_list_new_box(CollisionListNewBoxInput *input)
{
    CollisionListNewBoxObject *object = arena_allocate_counted_flagged_list0(1, 0x11c);

    if (object != 0) {
        memset(object, 0, 0x11c);
        object->field_18 = GUEST(&object->vector_f8);
        object->field_1c = GUEST(COLLISION_LIST_NEW_BOX_POSITION(object) + 1);
        object->field_20 = GUEST((CollisionListNewBoxVec3s32 *)(COLLISION_LIST_NEW_BOX_SCALE(object) + 1));
        object->field_24 = 0;
        object->field_28 = 0;
        COLLISION_LIST_NEW_BOX_POSITION(object)->z = 0.0f;
        COLLISION_LIST_NEW_BOX_POSITION(object)->y = 0.0f;
        COLLISION_LIST_NEW_BOX_POSITION(object)->x = 0.0f;
        COLLISION_LIST_NEW_BOX_ROTATION(object)->z = 0;
        COLLISION_LIST_NEW_BOX_ROTATION(object)->y = 0;
        COLLISION_LIST_NEW_BOX_ROTATION(object)->x = 0;
        COLLISION_LIST_NEW_BOX_SCALE(object)->z = 1.0f;
        COLLISION_LIST_NEW_BOX_SCALE(object)->y = 1.0f;
        COLLISION_LIST_NEW_BOX_SCALE(object)->x = 1.0f;
        object->field_0c = 1;
        object->field_0e = 0xFFFF;
        object->field_00 = 0;
        object->field_30 = 0;
        object->field_2c = 0;
        object->descriptor.records[0] = input->descriptor.records[0];
        object->descriptor.records[1] = input->descriptor.records[1];
        object->descriptor.records[2] = input->descriptor.records[2];
        object->descriptor.records[3] = input->descriptor.records[3];
        object->descriptor.records[4] = input->descriptor.records[4];
        object->descriptor.records[5] = input->descriptor.records[5];
        object->descriptor.records[6] = input->descriptor.records[6];
        object->descriptor.records[7] = input->descriptor.records[7];
        box_corners_sort((u32 *)&object->descriptor);
        object->field_34 = 0;
    }

    return object;
}

/* --- 0x802223E4: test a capsule against one shape of a list --- */

/*
 * collision_shape_test_capsule: test a capsule against one shape of a list.
 *
 * Game: by the shape's kind calls the box, sphere or capsule intersection and notes the kind in
 *   collision_match_context +0x18.
 * In: capsule, shape.
 * Out: the next shape in the list, or 0 when they touch.
 * Side effects: writes collision_match_context +0x18.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void *collision_shape_test_capsule(void *target, void *shape)
{
    switch (((CollisionShapeTestCapsuleShapeHeader *)shape)->kind_00) {
    case 0: {
        CollisionShapeTestCapsuleBoxShape *box = (CollisionShapeTestCapsuleBoxShape *)shape;

        *(s32 *)(((u8 *)&collision_match_context) + 0x18) = 0;
        if (geometry_box_capsule_intersect(box->world_points_64, target) != 0) {
            shape = 0;
        } else {
            shape = box + 1;
        }
        break;
    }
    case 1: {
        CollisionShapeTestCapsuleSphereShape *sphere = (CollisionShapeTestCapsuleSphereShape *)shape;

        *(s32 *)(((u8 *)&collision_match_context) + 0x18) = 1;
        if (geometry_sphere_capsule_intersect(&sphere->world_center_14, target) != 0) {
            shape = 0;
        } else {
            shape = sphere + 1;
        }
        break;
    }
    case 2: {
        CollisionShapeTestCapsuleCapsuleShape *capsule = (CollisionShapeTestCapsuleCapsuleShape *)shape;

        *(s32 *)(((u8 *)&collision_match_context) + 0x18) = 2;
        if (geometry_capsules_intersect(target, &capsule->world_start_20) != 0) {
            shape = 0;
        } else {
            shape = capsule + 1;
        }
        break;
    }
    }
    return shape;
}

/* --- 0x802224D4: test a sphere against one shape of a list --- */

/*
 * collision_shape_test_sphere: test a sphere against one shape of a list.
 *
 * Game: by the shape's kind calls the box, sphere or capsule intersection and notes the kind in
 *   collision_match_context +0x18.
 * In: sphere, shape.
 * Out: the next shape in the list, or 0 when they touch.
 * Side effects: writes collision_match_context +0x18.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void *collision_shape_test_sphere(void *target, void *shape)
{
    switch (((CollisionShapeTestCapsuleShapeHeader *)shape)->kind_00) {
    case 0: {
        CollisionShapeTestCapsuleBoxShape *box = (CollisionShapeTestCapsuleBoxShape *)shape;

        *(s32 *)(((u8 *)&collision_match_context) + 0x18) = 0;
        if (geometry_box_sphere_intersect(box->world_points_64, target) != 0) {
            shape = 0;
        } else {
            shape = box + 1;
        }
        break;
    }
    case 1: {
        CollisionShapeTestCapsuleSphereShape *sphere = (CollisionShapeTestCapsuleSphereShape *)shape;

        *(s32 *)(((u8 *)&collision_match_context) + 0x18) = 1;
        if (geometry_spheres_intersect(target, &sphere->world_center_14) != 0) {
            shape = 0;
        } else {
            shape = sphere + 1;
        }
        break;
    }
    case 2: {
        CollisionShapeTestCapsuleCapsuleShape *capsule = (CollisionShapeTestCapsuleCapsuleShape *)shape;

        *(s32 *)(((u8 *)&collision_match_context) + 0x18) = 2;
        if (geometry_sphere_capsule_intersect(target, &capsule->world_start_20) != 0) {
            shape = 0;
        } else {
            shape = capsule + 1;
        }
        break;
    }
    }
    return shape;
}

/* --- 0x802225C0: test a box against one shape of a list --- */

/*
 * collision_shape_test_box: test a box against one shape of a list.
 *
 * Game: by the shape's kind calls the box, sphere or capsule intersection and notes the kind in
 *   collision_match_context +0x18.
 * In: box corners, shape.
 * Out: the next shape in the list, or 0 when they touch.
 * Side effects: writes collision_match_context +0x18.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void *collision_shape_test_box(void *target, void *shape)
{
    switch (((CollisionShapeTestCapsuleShapeHeader *)shape)->kind_00) {
    case 0: {
        CollisionShapeTestCapsuleBoxShape *box = (CollisionShapeTestCapsuleBoxShape *)shape;

        *(s32 *)(((u8 *)&collision_match_context) + 0x18) = 0;
        if (geometry_boxes_intersect(target, box->world_points_64) != 0) {
            shape = 0;
        } else {
            shape = box + 1;
        }
        break;
    }
    case 1: {
        CollisionShapeTestCapsuleSphereShape *sphere = (CollisionShapeTestCapsuleSphereShape *)shape;

        *(s32 *)(((u8 *)&collision_match_context) + 0x18) = 1;
        if (geometry_box_sphere_intersect(target, &sphere->world_center_14) != 0) {
            shape = 0;
        } else {
            shape = sphere + 1;
        }
        break;
    }
    case 2: {
        CollisionShapeTestCapsuleCapsuleShape *capsule = (CollisionShapeTestCapsuleCapsuleShape *)shape;

        *(s32 *)(((u8 *)&collision_match_context) + 0x18) = 2;
        if (geometry_box_capsule_intersect(target, &capsule->world_start_20) != 0) {
            shape = 0;
        } else {
            shape = capsule + 1;
        }
        break;
    }
    }
    return shape;
}

/* --- 0x802226A8: transform one shape of a list into world space --- */

/*
 * collision_shape_to_world: transform one shape of a list into world space.
 *
 * Game: box: eight corners (the scale applied to the matrix first); sphere: centre, radius times
 *   the largest scale; capsule: both ends, radius unscaled.
 * In: matrix, scale or 0, shape.
 * Out: the next shape.
 * Side effects: writes the shape's world fields and, for a box with a scale, the matrix.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void *collision_shape_to_world(void *matrix, Vec3 *scale, void *shape)
{
    switch (((CollisionShapeTestCapsuleShapeHeader *)shape)->kind_00) {
    case 0: {
        CollisionShapeTestCapsuleBoxShape *box = (CollisionShapeTestCapsuleBoxShape *)shape;

        if (scale != 0) {
            render_matrix_scale(matrix, scale->x, scale->y, scale->z);
        }
        render_matrix_transform_point(matrix, &box->points_04[0], &box->world_points_64[0]);
        render_matrix_transform_point(matrix, &box->points_04[1], &box->world_points_64[1]);
        render_matrix_transform_point(matrix, &box->points_04[2], &box->world_points_64[2]);
        render_matrix_transform_point(matrix, &box->points_04[3], &box->world_points_64[3]);
        render_matrix_transform_point(matrix, &box->points_04[4], &box->world_points_64[4]);
        render_matrix_transform_point(matrix, &box->points_04[5], &box->world_points_64[5]);
        render_matrix_transform_point(matrix, &box->points_04[6], &box->world_points_64[6]);
        render_matrix_transform_point(matrix, &box->points_04[7], &box->world_points_64[7]);
        shape = box + 1;
        break;
    }
    case 1: {
        CollisionShapeTestCapsuleSphereShape *sphere = (CollisionShapeTestCapsuleSphereShape *)shape;
        f32 factor;

        render_matrix_transform_point(matrix, &sphere->center_04, &sphere->world_center_14);
        if (scale != 0) {
            factor = scale->x;
            if (factor < scale->y) {
                factor = scale->y;
            }
            if (factor < scale->z) {
                factor = scale->z;
            }
        } else {
            factor = 1.0f;
        }
        sphere->world_radius_20 = sphere->radius_10 * factor;
        shape = sphere + 1;
        break;
    }
    case 2: {
        CollisionShapeTestCapsuleCapsuleShape *capsule = (CollisionShapeTestCapsuleCapsuleShape *)shape;

        render_matrix_transform_point(matrix, &capsule->start_04, &capsule->world_start_20);
        render_matrix_transform_point(matrix, &capsule->end_10, &capsule->world_end_2C);
        capsule->world_radius_38 = capsule->radius_1C;
        shape = capsule + 1;
        break;
    }
    }
    return shape;
}

/* --- 0x80222838: move a collision list's shapes to its owner's pose --- */

/*
 * collision_list_update_world: move a collision list's shapes to its owner's pose.
 *
 * Game: builds a matrix from the list's two optional position and rotation pairs and transforms
 *   every shape (collision_shape_to_world).
 * In: the list.
 * Out: none.
 * Side effects: writes the shapes.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void collision_list_update_world(CollisionListUpdateWorldResource *resource)
{
    u8 matrix[0x40];
    CollisionListUpdateWorldResourceEntry *entry;
    s32 index;

    render_matrix_set_identity(matrix);
    if (resource->position_18 != 0) {
        render_matrix_translate(matrix, ((Vec3 *)skies_host_address(resource->position_18))->x,
                    ((Vec3 *)skies_host_address(resource->position_18))->y, ((Vec3 *)skies_host_address(resource->position_18))->z);
    }
    if (resource->rotation_20 != 0) {
        render_matrix_rotate_yxz(matrix, ((CollisionListNewBoxVec3s32 *)skies_host_address(resource->rotation_20))->x,
                    ((CollisionListNewBoxVec3s32 *)skies_host_address(resource->rotation_20))->y, ((CollisionListNewBoxVec3s32 *)skies_host_address(resource->rotation_20))->z);
    }
    if (resource->position2_24 != 0) {
        render_matrix_translate(matrix, ((Vec3 *)skies_host_address(resource->position2_24))->x,
                    ((Vec3 *)skies_host_address(resource->position2_24))->y, ((Vec3 *)skies_host_address(resource->position2_24))->z);
    }
    if (resource->rotation2_28 != 0) {
        render_matrix_rotate_yxz(matrix, ((CollisionListNewBoxVec3s32 *)skies_host_address(resource->rotation2_28))->x,
                    ((CollisionListNewBoxVec3s32 *)skies_host_address(resource->rotation2_28))->y, ((CollisionListNewBoxVec3s32 *)skies_host_address(resource->rotation2_28))->z);
    }

    entry = resource->entries_34;
    index = 0;
    while (index < resource->count_0C) {
        entry = collision_shape_to_world(matrix, ((Vec3 *)skies_host_address(resource->scale_1C)), entry);
        index++;
    }
}

/* --- 0x8022291C: empty the sorted collision volume list --- */

/*
 * Departure from the decomp: the head and tail (collision_volume_list, collision_volume_list_tail) are pointers, 8 bytes on the host
 * (config/retail_data.json); the decomp declares them u32 here, which would clear
 * only their low halves.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Clears the tail, the head and the count.
 */

/*
 * Empties the sorted node list: tail collision_volume_list_tail, head collision_volume_list,
 * count collision_volume_count (see collision_sorted_node_insert / collision_list_unlink).
 */
void collision_sorted_list_empty(void) {
    collision_volume_list_tail = 0;
    collision_volume_list = 0;
    (*(u16 *)&collision_volume_count) = 0;
}

/* --- 0x80222930: unlinks a node from the sorted node list and frees it --- */

/* Unlinks a node from the sorted node list and frees it. */
void collision_sorted_node_remove(void *handle) {
    collision_list_unlink(handle);
    arena_free_list0_clone(handle);
}

/* --- 0x80222964: take a collision list out of the world's list --- */

/*
 * Removes a node from the doubly linked node list if it is present
 * (head collision_volume_list, tail collision_volume_list_tail, count collision_volume_count). The removed
 * node's own links are left unchanged.
 */
/*
 * collision_list_unlink: take a collision list out of the world's list.
 *
 * Game: unlinks the node from the doubly linked list (head collision_volume_list, tail collision_volume_list_tail, count
 *   collision_volume_count) when it is in it.
 * In: the list, or 0.
 * Out: none.
 * Side effects: writes the links and the count.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void collision_list_unlink(RouteResourceNode* node) {
    RouteResourceNode* iter;
    RouteResourceNode* prev;
    RouteResourceNode* next;

    if (node == 0) {
        return;
    }

    iter = (*(RouteResourceNode* *)&collision_volume_list);
    while (iter != 0) {
        if (node == iter) {
            break;
        }
        iter = ((struct RouteResourceNode *)skies_host_address(iter->next_30));
    }

    if (iter == 0) {
        return;
    }

    collision_volume_count--;
    next = ((struct RouteResourceNode *)skies_host_address(node->next_30));
    prev = ((struct RouteResourceNode *)skies_host_address(node->prev_2C));

    if (next == 0) {
        if (prev == 0) {
            (*(RouteResourceNode* *)&collision_volume_list_tail) = 0;
            (*(RouteResourceNode* *)&collision_volume_list) = 0;
            return;
        }

        (*(RouteResourceNode* *)&collision_volume_list_tail) = prev;
        prev->next_30 = 0;
        return;
    }

    if (prev != 0) {
        prev->next_30 = skies_guest_address(next);
        next->prev_2C = skies_guest_address(prev);
        return;
    }

    (*(RouteResourceNode* *)&collision_volume_list) = next;
    next->prev_2C = 0;
}

/* --- 0x802229F8: inserts a node into the node list in ascending order of its u16 key +0x0E, after existing equal keys --- */

/*
 * Inserts a node into the node list in ascending order of its u16 key
 * +0x0E, after existing equal keys. A node already in the list is ignored.
 */
void collision_sorted_node_insert(CollisionSortedNodeInsertRouteResourceNode* node) {
    CollisionSortedNodeInsertRouteResourceNode* iter;
    CollisionSortedNodeInsertRouteResourceNode* insert_before;
    CollisionSortedNodeInsertRouteResourceNode* prev;
    u32 order;

    if (node == 0) {
        return;
    }

    if (collision_volume_count == 0) {
        (*(CollisionSortedNodeInsertRouteResourceNode* *)&collision_volume_list_tail) = node;
        collision_volume_count = 1;
        (*(CollisionSortedNodeInsertRouteResourceNode* *)&collision_volume_list) = node;
        node->next_30 = 0;
        node->prev_2C = 0;
        return;
    }

    order = node->order_0E;
    /*
     * Retail tests the zero-extended key against 0xFFFFFFFF, so this is always
     * true and the tail-append path at the end is dead.
     */
    if (order + 0x10000 != 0xFFFF) {
        iter = (*(CollisionSortedNodeInsertRouteResourceNode* *)&collision_volume_list);
        insert_before = 0;
        while (iter != 0) {
            if (node == iter) {
                break;
            }
            if (insert_before == 0 && order < iter->order_0E) {
                insert_before = iter;
            }
            iter = ((struct CollisionSortedNodeInsertRouteResourceNode *)skies_host_address(iter->next_30));
        }

        if (iter != 0) {
            return;
        }

        collision_volume_count++;
        if (insert_before == 0) {
            prev = (*(CollisionSortedNodeInsertRouteResourceNode* *)&collision_volume_list_tail);
            node->next_30 = 0;
            node->prev_2C = skies_guest_address(prev);
            prev->next_30 = skies_guest_address(node);
            (*(CollisionSortedNodeInsertRouteResourceNode* *)&collision_volume_list_tail) = node;
            return;
        }

        prev = ((struct CollisionSortedNodeInsertRouteResourceNode *)skies_host_address(insert_before->prev_2C));
        if (prev == 0) {
            node->prev_2C = 0;
            node->next_30 = skies_guest_address(insert_before);
            insert_before->prev_2C = skies_guest_address(node);
            (*(CollisionSortedNodeInsertRouteResourceNode* *)&collision_volume_list) = node;
            return;
        }

        prev->next_30 = skies_guest_address(node);
        insert_before->prev_2C = skies_guest_address(node);
        node->prev_2C = skies_guest_address(prev);
        node->next_30 = skies_guest_address(insert_before);
        return;
    }

    iter = (*(CollisionSortedNodeInsertRouteResourceNode* *)&collision_volume_list_tail);
    prev = iter;
    while (prev != 0) {
        if (node == prev) {
            break;
        }
        prev = ((struct CollisionSortedNodeInsertRouteResourceNode *)skies_host_address(prev->prev_2C));
    }

    if (prev != 0) {
        return;
    }

    collision_volume_count++;
    node->next_30 = 0;
    node->prev_2C = skies_guest_address(iter);
    iter->next_30 = skies_guest_address(node);
    (*(CollisionSortedNodeInsertRouteResourceNode* *)&collision_volume_list_tail) = node;
}

/* --- 0x80222B30: whether two collision volume lists touch --- */

/*
 * Departure from the decomp: the collision volume list collision_list_from_tree allocates keeps its retail layout (a
 * 0x34-byte header at retail offsets, then volumes from +0x34), and its +0x10 word
 * (the u16 mask and id, collision_list_find_touching_mask/collision_list_find_touching_id) is a u32, not a pointer, so the
 * volumes stay at +0x34. The match context collision_match_context keeps its retail 0x24-byte
 * layout (config/data_layouts.json): the shape tests (collision_shape_test_capsule, collision_shape_test_sphere,
 * collision_shape_test_box) store the kind at +0x18, and camera_probe_step_toward, camera_probe_resolve, camera_steer_around_objects,
 * field_ship_push_out_volumes and field_player_volume_push read the matched volumes at +0x10 and +0x1C, so those
 * two words hold the volumes' guest addresses (guest.h), stored with GUEST(), and
 * the copied +0x10 words are u32.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Publishes both lists' +0x10 words and the current volume pair in the match
 * context and tests every volume of the left list against every volume of the right
 * one by the left volume's kind (box collision_shape_test_box, sphere collision_shape_test_sphere, capsule
 * collision_shape_test_capsule), advancing each by its kind's size (0xC4, 0x24, 0x3C). Returns 1 on
 * the first hit, else 0.
 */

s32 collision_lists_touch(RouteMatchRoot *left, RouteMatchRoot *right) {
    RouteMatchNode *left_node;
    s32 left_index;

    left_node = left->entries_34;
    left_index = 0;
    collision_match_context.left_resource = left->resource_10;
    collision_match_context.right_resource = right->resource_10;

    while (left_index < left->count_0C) {
        RouteMatchNode *right_node;
        RouteMatchNode *next_right_node;
        s32 right_index;

        collision_match_context.left_node_10 = GUEST(left_node);
        for (right_node = right->entries_34, right_index = 0;
             right_index < right->count_0C;
             ) {
            collision_match_context.right_node_1C = GUEST(right_node);
            next_right_node = right_node;

            switch (left_node->type_00) {
            case 0:
                next_right_node = collision_shape_test_box((char *)left_node + 0x64, right_node);
                collision_match_context.active_type = 0;
                break;
            case 1:
                next_right_node = collision_shape_test_sphere((char *)left_node + 0x14, right_node);
                collision_match_context.active_type = 1;
                break;
            case 2:
                next_right_node = collision_shape_test_capsule((char *)left_node + 0x20, right_node);
                collision_match_context.active_type = 2;
                break;
            }

            right_node = next_right_node;
            if (next_right_node == 0) {
                return 1;
            }
            right_index++;
        }

        {
        RouteMatchNode *next_left_node = left_node;

        switch (left_node->type_00) {
        case 0:
            next_left_node = (RouteMatchNode *)((char *)left_node + 0xC4);
            break;
        case 1:
            next_left_node = (RouteMatchNode *)((char *)left_node + 0x24);
            break;
        case 2:
            next_left_node = (RouteMatchNode *)((char *)left_node + 0x3C);
            break;
        }
        left_node = next_left_node;
        }
        left_index++;
    }

    return 0;
}
