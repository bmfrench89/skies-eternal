/*
 * geometry: intersection tests and distances between simple shapes.
 *
 * Pure arithmetic on points, lines, planes, spheres, capsules and boxes (a box is its
 * eight corners): no globals but constants, no drawing. Collision and the camera call
 * these. Most were built by retail with multiply-add fusing, which their pragmas keep.
 *
 * The functions are in retail address order (0x8028BBCC to 0x80290918) and still carry
 * their address names.
 */

#include "msl_sqrtf.h"
#include "vec3f.h"

typedef unsigned int u32;
typedef signed int s32;
typedef float f32;

typedef struct Vec2 {
    f32 x;
    f32 y;
} Vec2;

typedef float Point[3];

typedef struct Sphere {
    Vec3f center;
    f32 radius;
} Sphere;

/* A segment with a radius. */
typedef struct Capsule {
    Vec3f start;
    Vec3f end;
    f32 radius;
} Capsule;

typedef struct Line {
    Vec3f point;
    Vec3f direction;
} Line;

typedef struct Plane {
    Vec3f point;
    Vec3f normal;
} Plane;

typedef struct Triangle {
    Vec3f vertices[3];
} Triangle;

/* A box's faces as corner numbers, each face's neighbours, and the order to walk a face's edges. */
typedef struct FaceTable {
    int index[6][4];
} FaceTable;

typedef struct EdgeCycle {
    int index[5];
} EdgeCycle;

typedef struct BoxTopology {
    FaceTable faces, adjacent;
    EdgeCycle cycle;
} BoxTopology;

/* Six box faces as corner numbers, each face's neighbouring faces, and the closed
 * four-edge walk. (Retail's box-capsule and box-sphere files each had a copy.) */
static const BoxTopology box_topology = {
    {{{0, 1, 2, 3}, {4, 7, 6, 5}, {0, 3, 7, 4}, {2, 1, 5, 6}, {0, 4, 5, 1}, {3, 2, 6, 7}}},
    {{{4, 3, 5, 2}, {2, 5, 3, 4}, {0, 5, 1, 4}, {0, 4, 1, 5}, {2, 1, 3, 0}, {0, 3, 1, 2}}},
    {{0, 1, 2, 3, 0}}
};

extern double __fabs(double value);
extern s32 geometry_boxes_overlap_aligned(const Vec3f *, const Vec3f *, const Vec3f *, const Vec3f *);
extern f32 math_signed_reciprocal_sqrt(double value);
extern void *block_copy_words(void *dst, const void *src, u32 count);

s32 geometry_triangles_overlap_2d(const Vec2 *a, const Vec2 *b);
f32 geometry_point_line_distance(const Vec3f *point, const Line *line, Vec3f *out);
f32 geometry_points_distance(const Vec3f *first, const Vec3f *second);
f32 geometry_point_plane_distance(const Vec3f *point, const Plane *plane, Vec3f *out);
f32 geometry_planes_meeting_line(const Plane *first, const Plane *second, Line *out);
void geometry_bounds_of_eight_points(const Vec3f *points, Vec3f *minimum, Vec3f *maximum);
void geometry_bounds_of_capsule(const Capsule *capsule, Vec3f *lower, Vec3f *upper);
void geometry_bounds_of_sphere(const Sphere *sphere, Vec3f *minimum, Vec3f *maximum);
int geometry_directions_parallel(const f32 *a, const f32 *b);
int geometry_planes_perpendicular(const Plane *first, const Plane *second);
int geometry_planes_parallel(const Plane *first, const Plane *second);

/* --- 0x8028BBCC: whether two axis-aligned boxes overlap --- */

s32 geometry_boxes_overlap_aligned(
    const Vec3f *minimumA, const Vec3f *maximumA,
    const Vec3f *minimumB, const Vec3f *maximumB)
{
    if (maximumA->x < minimumB->x) {
        return 0;
    }
    if (minimumA->x > maximumB->x) {
        return 0;
    }
    if (maximumA->y < minimumB->y) {
        return 0;
    }
    if (minimumA->y > maximumB->y) {
        return 0;
    }
    if (maximumA->z < minimumB->z) {
        return 0;
    }
    return !(minimumA->z > maximumB->z);
}

/* --- 0x8028BC64: which axis planes two quads overlap in --- */

/* Tests two quads (four Vec3 corners each) for overlap in the three axis planes:
   bit 4 = xy, bit 2 = xz, bit 1 = yz, each through the 2D quad test geometry_triangles_overlap_2d. */
u32 geometry_quads_overlap_planes(const Vec3f *__restrict first, const Vec3f *__restrict second) {
    Vec2 first_plane[4];
    Vec2 second_plane[4];
    u32 result = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        first_plane[i].x = first[i].x;
        first_plane[i].y = first[i].y;
        second_plane[i].x = second[i].x;
        second_plane[i].y = second[i].y;
    }
    if (geometry_triangles_overlap_2d(first_plane, second_plane) != 0) {
        result |= 4;
    }

    for (i = 0; i < 4; i++) {
        first_plane[i].x = first[i].x;
        first_plane[i].y = first[i].z;
        second_plane[i].x = second[i].x;
        second_plane[i].y = second[i].z;
    }
    if (geometry_triangles_overlap_2d(first_plane, second_plane) != 0) {
        result |= 2;
    }

    for (i = 0; i < 4; i++) {
        first_plane[i].x = first[i].y;
        first_plane[i].y = first[i].z;
        second_plane[i].x = second[i].y;
        second_plane[i].y = second[i].z;
    }
    if (geometry_triangles_overlap_2d(first_plane, second_plane) != 0) {
        result |= 1;
    }
    return result;
}

/* --- 0x8028BE90: whether two quads intersect --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/* Overlap test for two quads (four Vec3 corners each) in the three axis planes. In each plane every
   edge of `first` (closing edge 3->0 first) is tested against every edge of `second`: each edge is a
   line (slope/intercept, or a vertical line at `line_*` when the u coordinates agree within 0.025),
   the two lines are intersected unless parallel, and the crossing counts when it lies on both
   segments (distance sum within 0.025 of the segment length). A plane overlaps when an edge pair
   crosses or when geometry_triangles_overlap_2d reports one projected quad inside the other; the quads overlap when all
   three planes do. The xz test uses the function's own working set; the xy and yz tests each run in
   a block with their own copy of it. */
s32 geometry_quads_intersect(const Vec3f *__restrict first, const Vec3f *__restrict second)
{
    Vec2 flat_first[4];
    Vec2 flat_second[4];
    s32 hit_xy = 0;
    s32 hit_xz = 0;
    s32 hit_yz = 0;
    s32 inside_xy;
    s32 inside_xz;
    s32 inside_yz;
    s32 result;
    s32 i;
    s32 j;
    f32 prev_v;
    f32 cur_v;
    f32 other_u;
    f32 cur_u;
    f32 other_v;
    f32 prev_u;
    f32 next_v;
    f32 length_a;
    f32 next_u;

    /* xy plane */
    {
        f32 xy_slope_a;
        f32 xy_length_a;
        f32 xy_next_v;
        f32 xy_next_u;
        f32 xy_other_v;
        f32 xy_other_u;
        f32 xy_intercept_a;
        f32 xy_cross_u;
        f32 xy_cross_v;
        f32 xy_slope_b;
        f32 xy_intercept_b;
        f32 xy_line_b;
        f32 xy_d0;
        f32 xy_d1;
        f32 xy_d2;
        f32 xy_prev_u;
        f32 xy_prev_v;
        f32 xy_cur_u;
        f32 xy_cur_v;
        f32 xy_line_a;
        s32 xy_vertical_a;
        s32 xy_vertical_b;
        s32 xy_parallel;
        s32 xy_on_a;
        s32 xy_on_b;

        xy_prev_u = first[3].x;
        xy_prev_v = first[3].y;
        for (i = 0; i < 4; i++) {
            xy_cur_u = first[i].x;
            xy_cur_v = first[i].y;
            if (xy_prev_u < xy_cur_u - 0.025f || xy_prev_u > 0.025f + xy_cur_u) {
                xy_vertical_a = 0;
                xy_slope_a = (xy_cur_v - xy_prev_v) / (xy_cur_u - xy_prev_u);
                xy_intercept_a = xy_prev_v - xy_slope_a * xy_prev_u;
            } else {
                xy_line_a = xy_prev_u;
                xy_vertical_a = 1;
            }
            {
                f32 du2 = (xy_prev_u - xy_cur_u) * (xy_prev_u - xy_cur_u);
                f32 dv2 = (xy_prev_v - xy_cur_v) * (xy_prev_v - xy_cur_v);

                xy_length_a = du2 + dv2;
            }
            xy_other_u = second[3].x;
            xy_other_v = second[3].y;
            for (j = 0; j < 4; j++) {
                xy_next_u = second[j].x;
                xy_next_v = second[j].y;
                xy_parallel = 0;
                if (xy_other_u < xy_next_u - 0.025f || xy_other_u > 0.025f + xy_next_u) {
                    xy_vertical_b = 0;
                    xy_slope_b = (xy_next_v - xy_other_v) / (xy_next_u - xy_other_u);
                    xy_intercept_b = xy_other_v - xy_slope_b * xy_other_u;
                } else {
                    xy_line_b = xy_other_u;
                    xy_vertical_b = 1;
                }
                if (xy_vertical_a == 0 && xy_vertical_b == 0) {
                    if (xy_slope_a < xy_slope_b - 0.025f || xy_slope_a > 0.025f + xy_slope_b) {
                        xy_cross_u = (xy_intercept_b - xy_intercept_a) / (xy_slope_a - xy_slope_b);
                        xy_cross_v = xy_slope_a * xy_cross_u + xy_intercept_a;
                    } else {
                        xy_parallel = 1;
                    }
                } else if (xy_vertical_b == 0) {
                    xy_cross_u = xy_line_a;
                    xy_cross_v = xy_slope_b * xy_cross_u + xy_intercept_b;
                } else if (xy_vertical_a == 0) {
                    xy_cross_u = xy_line_b;
                    xy_cross_v = xy_slope_a * xy_line_b + xy_intercept_a;
                } else {
                    xy_parallel = 1;
                }
                if (xy_parallel == 0) {
                    xy_on_a = 0;
                    xy_on_b = 0;
                    xy_d0 = sqrtf((xy_prev_u - xy_cross_u) * (xy_prev_u - xy_cross_u) + (xy_prev_v - xy_cross_v) * (xy_prev_v - xy_cross_v));
                    xy_d1 = sqrtf((xy_cur_u - xy_cross_u) * (xy_cur_u - xy_cross_u) + (xy_cur_v - xy_cross_v) * (xy_cur_v - xy_cross_v));
                    xy_d2 = sqrtf(xy_length_a);
                    if (0.025f + xy_d2 >= xy_d0 + xy_d1 - 0.025f) {
                        xy_on_a = 1;
                    }
                    xy_d0 = sqrtf((xy_other_u - xy_cross_u) * (xy_other_u - xy_cross_u) + (xy_other_v - xy_cross_v) * (xy_other_v - xy_cross_v));
                    xy_d1 = sqrtf((xy_next_u - xy_cross_u) * (xy_next_u - xy_cross_u) + (xy_next_v - xy_cross_v) * (xy_next_v - xy_cross_v));
                    xy_d2 = sqrtf((xy_other_u - xy_next_u) * (xy_other_u - xy_next_u) + (xy_other_v - xy_next_v) * (xy_other_v - xy_next_v));
                    if (0.025f + xy_d2 >= xy_d0 + xy_d1 - 0.025f) {
                        xy_on_b = 1;
                    }
                    if (xy_on_a != 0 && xy_on_b != 0) {
                        hit_xy = 1;
                        break;
                    }
                }
                xy_other_u = xy_next_u;
                xy_other_v = xy_next_v;
            }
            if (hit_xy != 0) {
                break;
            }
            xy_prev_u = xy_cur_u;
            xy_prev_v = xy_cur_v;
        }
    }
    /* xz plane */
    {
        f32 slope_a;
        f32 intercept_a;
        f32 line_a;
        f32 d0;
        f32 d1;
        f32 d2;
        f32 cross_u;
        f32 cross_v;
        f32 slope_b;
        f32 intercept_b;
        f32 line_b;
        s32 vertical_a;
        s32 vertical_b;
        s32 parallel;
        s32 on_a;
        s32 on_b;

        prev_u = first[3].x;
        prev_v = first[3].z;
        for (i = 0; i < 4; i++) {
            cur_u = first[i].x;
            cur_v = first[i].z;
            if (prev_u < cur_u - 0.025f || prev_u > 0.025f + cur_u) {
                vertical_a = 0;
                slope_a = (cur_v - prev_v) / (cur_u - prev_u);
                intercept_a = prev_v - slope_a * prev_u;
            } else {
                line_a = prev_u;
                vertical_a = 1;
            }
            {
                f32 du2 = (prev_u - cur_u) * (prev_u - cur_u);
                f32 dv2 = (prev_v - cur_v) * (prev_v - cur_v);

                length_a = du2 + dv2;
            }
            other_u = second[3].x;
            other_v = second[3].z;
            for (j = 0; j < 4; j++) {
                next_u = second[j].x;
                next_v = second[j].z;
                parallel = 0;
                if (other_u < next_u - 0.025f || other_u > 0.025f + next_u) {
                    vertical_b = 0;
                    slope_b = (next_v - other_v) / (next_u - other_u);
                    intercept_b = other_v - slope_b * other_u;
                } else {
                    line_b = other_u;
                    vertical_b = 1;
                }
                if (vertical_a == 0 && vertical_b == 0) {
                    if (slope_a < slope_b - 0.025f || slope_a > 0.025f + slope_b) {
                        cross_u = (intercept_b - intercept_a) / (slope_a - slope_b);
                        cross_v = slope_a * cross_u + intercept_a;
                    } else {
                        parallel = 1;
                    }
                } else if (vertical_b == 0) {
                    cross_u = line_a;
                    cross_v = slope_b * cross_u + intercept_b;
                } else if (vertical_a == 0) {
                    cross_u = line_b;
                    cross_v = slope_a * line_b + intercept_a;
                } else {
                    parallel = 1;
                }
                if (parallel == 0) {
                    on_a = 0;
                    on_b = 0;
                    d0 = sqrtf((prev_u - cross_u) * (prev_u - cross_u) + (prev_v - cross_v) * (prev_v - cross_v));
                    d1 = sqrtf((cur_u - cross_u) * (cur_u - cross_u) + (cur_v - cross_v) * (cur_v - cross_v));
                    d2 = sqrtf(length_a);
                    if (0.025f + d2 >= d0 + d1 - 0.025f) {
                        on_a = 1;
                    }
                    d0 = sqrtf((other_u - cross_u) * (other_u - cross_u) + (other_v - cross_v) * (other_v - cross_v));
                    d1 = sqrtf((next_u - cross_u) * (next_u - cross_u) + (next_v - cross_v) * (next_v - cross_v));
                    d2 = sqrtf((other_u - next_u) * (other_u - next_u) + (other_v - next_v) * (other_v - next_v));
                    if (0.025f + d2 >= d0 + d1 - 0.025f) {
                        on_b = 1;
                    }
                    if (on_a != 0 && on_b != 0) {
                        hit_xz = 1;
                        break;
                    }
                }
                other_u = next_u;
                other_v = next_v;
            }
            if (hit_xz != 0) {
                break;
            }
            prev_u = cur_u;
            prev_v = cur_v;
        }
    }
    /* yz plane */
    {
        f32 yz_length_a;
        f32 yz_prev_u;
        f32 yz_prev_v;
        f32 yz_cur_u;
        f32 yz_cur_v;
        f32 yz_slope_a;
        f32 yz_intercept_a;
        f32 yz_line_a;
        f32 yz_other_u;
        f32 yz_other_v;
        f32 yz_next_u;
        f32 yz_next_v;
        f32 yz_d0;
        f32 yz_d1;
        f32 yz_d2;
        f32 yz_cross_u;
        f32 yz_cross_v;
        f32 yz_slope_b;
        f32 yz_intercept_b;
        f32 yz_line_b;
        s32 yz_vertical_a;
        s32 yz_vertical_b;
        s32 yz_parallel;
        s32 yz_on_a;
        s32 yz_on_b;

        yz_prev_u = first[3].y;
        yz_prev_v = first[3].z;
        for (i = 0; i < 4; i++) {
            yz_cur_u = first[i].y;
            yz_cur_v = first[i].z;
            if (yz_prev_u < yz_cur_u - 0.025f || yz_prev_u > 0.025f + yz_cur_u) {
                yz_vertical_a = 0;
                yz_slope_a = (yz_cur_v - yz_prev_v) / (yz_cur_u - yz_prev_u);
                yz_intercept_a = yz_prev_v - yz_slope_a * yz_prev_u;
            } else {
                yz_line_a = yz_prev_u;
                yz_vertical_a = 1;
            }
            {
                f32 du2 = (yz_prev_u - yz_cur_u) * (yz_prev_u - yz_cur_u);
                f32 dv2 = (yz_prev_v - yz_cur_v) * (yz_prev_v - yz_cur_v);

                yz_length_a = du2 + dv2;
            }
            yz_other_u = second[3].y;
            yz_other_v = second[3].z;
            for (j = 0; j < 4; j++) {
                yz_next_u = second[j].y;
                yz_next_v = second[j].z;
                yz_parallel = 0;
                if (yz_other_u < yz_next_u - 0.025f || yz_other_u > 0.025f + yz_next_u) {
                    yz_vertical_b = 0;
                    yz_slope_b = (yz_next_v - yz_other_v) / (yz_next_u - yz_other_u);
                    yz_intercept_b = yz_other_v - yz_slope_b * yz_other_u;
                } else {
                    yz_line_b = yz_other_u;
                    yz_vertical_b = 1;
                }
                if (yz_vertical_a == 0 && yz_vertical_b == 0) {
                    if (yz_slope_a < yz_slope_b - 0.025f || yz_slope_a > 0.025f + yz_slope_b) {
                        yz_cross_u = (yz_intercept_b - yz_intercept_a) / (yz_slope_a - yz_slope_b);
                        yz_cross_v = yz_slope_a * yz_cross_u + yz_intercept_a;
                    } else {
                        yz_parallel = 1;
                    }
                } else if (yz_vertical_b == 0) {
                    yz_cross_u = yz_line_a;
                    yz_cross_v = yz_slope_b * yz_cross_u + yz_intercept_b;
                } else if (yz_vertical_a == 0) {
                    yz_cross_u = yz_line_b;
                    yz_cross_v = yz_slope_a * yz_line_b + yz_intercept_a;
                } else {
                    yz_parallel = 1;
                }
                if (yz_parallel == 0) {
                    yz_on_a = 0;
                    yz_on_b = 0;
                    yz_d0 = sqrtf((yz_prev_u - yz_cross_u) * (yz_prev_u - yz_cross_u) + (yz_prev_v - yz_cross_v) * (yz_prev_v - yz_cross_v));
                    yz_d1 = sqrtf((yz_cur_u - yz_cross_u) * (yz_cur_u - yz_cross_u) + (yz_cur_v - yz_cross_v) * (yz_cur_v - yz_cross_v));
                    yz_d2 = sqrtf(yz_length_a);
                    if (0.025f + yz_d2 >= yz_d0 + yz_d1 - 0.025f) {
                        yz_on_a = 1;
                    }
                    yz_d0 = sqrtf((yz_other_u - yz_cross_u) * (yz_other_u - yz_cross_u) + (yz_other_v - yz_cross_v) * (yz_other_v - yz_cross_v));
                    yz_d1 = sqrtf((yz_next_u - yz_cross_u) * (yz_next_u - yz_cross_u) + (yz_next_v - yz_cross_v) * (yz_next_v - yz_cross_v));
                    yz_d2 = sqrtf((yz_other_u - yz_next_u) * (yz_other_u - yz_next_u) + (yz_other_v - yz_next_v) * (yz_other_v - yz_next_v));
                    if (0.025f + yz_d2 >= yz_d0 + yz_d1 - 0.025f) {
                        yz_on_b = 1;
                    }
                    if (yz_on_a != 0 && yz_on_b != 0) {
                        hit_yz = 1;
                        break;
                    }
                }
                yz_other_u = yz_next_u;
                yz_other_v = yz_next_v;
            }
            if (hit_yz != 0) {
                break;
            }
            yz_prev_u = yz_cur_u;
            yz_prev_v = yz_cur_v;
        }
    }

    /* containment in each plane */
    for (i = 0; i < 4; i++) {
        flat_first[i].x = first[i].x;
        flat_first[i].y = first[i].y;
        flat_second[i].x = second[i].x;
        flat_second[i].y = second[i].y;
    }
    inside_xy = geometry_triangles_overlap_2d(flat_first, flat_second);
    for (i = 0; i < 4; i++) {
        flat_first[i].x = first[i].x;
        flat_first[i].y = first[i].z;
        flat_second[i].x = second[i].x;
        flat_second[i].y = second[i].z;
    }
    inside_xz = geometry_triangles_overlap_2d(flat_first, flat_second);
    for (i = 0; i < 4; i++) {
        flat_first[i].x = first[i].y;
        flat_first[i].y = first[i].z;
        flat_second[i].x = second[i].y;
        flat_second[i].y = second[i].z;
    }
    inside_yz = geometry_triangles_overlap_2d(flat_first, flat_second);
    result = 0;
    if ((hit_xy != 0 || inside_xy != 0) && (hit_xz != 0 || inside_xz != 0) && (hit_yz != 0 || inside_yz != 0)) {
        result = 1;
    }
    return result;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8028CF20: whether two 2D triangles overlap --- */

/* Coefficients needed to normalize the point's distance from line ab. */
static inline f32 project_to_line(const Vec2 *a, const Vec2 *b, const Vec2 *c, f32 *normal_squared)
{
    f32 la, lb, lc;
    double width;
    double absolute;
    f32 distance;

    width = __fabs(a->x - b->x);
    if ((f32)width < 0.025f) {
        la = 1.0f;
        lb = 0.0f;
        lc = -a->x;
    } else {
        la = b->y - a->y;
        lb = -(b->x - a->x);
        lc = -a->x * la - a->y * lb;
    }
    absolute = __fabs(lc + (la * c->x + lb * c->y));
    distance = (f32)absolute;
    *normal_squared = la * la + lb * lb;
    return distance;
}

/* Area = half the base length times the perpendicular height. */
static inline f32 triangle_area(const Vec2 *a, const Vec2 *b, const Vec2 *c)
{
    f32 normal_squared;
    f32 distance;
    f32 height;
    f32 area;
    f32 xx, yy, length;

    distance = project_to_line(a, b, c, &normal_squared);
    height = distance / sqrtf(normal_squared);
    xx = (a->x - b->x) * (a->x - b->x);
    yy = (a->y - b->y) * (a->y - b->y);
    length = xx + yy;
    area = 0.5f * (height * sqrtf(length));
    return area;
}

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
s32 geometry_triangles_overlap_2d(const Vec2 *a, const Vec2 *b)
{
    const Vec2 *inner;
    const Vec2 *outer;
    f32 area_a;
    f32 area_b;
    f32 outer_area;
    s32 i;

    area_a = triangle_area(&a[0], &a[1], &a[2]) + triangle_area(&a[0], &a[2], &a[3]);
    area_b = triangle_area(&b[0], &b[1], &b[2]) + triangle_area(&b[0], &b[2], &b[3]);
    if (area_a < area_b) {
        outer_area = area_b;
        inner = a;
        outer = b;
    } else {
        outer_area = area_a;
        inner = b;
        outer = a;
    }
    for (i = 0; i < 4; i++) {
        const Vec2 *p = &inner[i];

        if (triangle_area(p, &outer[3], &outer[0]) +
                (triangle_area(p, &outer[2], &outer[3]) +
                 (triangle_area(p, &outer[0], &outer[1]) + triangle_area(p, &outer[1], &outer[2]))) <
            1.025f * outer_area) {
            return 1;
        }
    }
    return 0;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8028DAE4: whether two boxes intersect --- */

static inline void get_face(Vec3f *quad, const Point *points, const s32 *face)
{
    quad[0].x = points[face[0]][0];
    quad[0].y = points[face[0]][1];
    quad[0].z = points[face[0]][2];
    quad[1].x = points[face[1]][0];
    quad[1].y = points[face[1]][1];
    quad[1].z = points[face[1]][2];
    quad[2].x = points[face[2]][0];
    quad[2].y = points[face[2]][1];
    quad[2].z = points[face[2]][2];
    quad[3].x = points[face[3]][0];
    quad[3].y = points[face[3]][1];
    quad[3].z = points[face[3]][2];
}

s32 geometry_boxes_intersect(const Point *__restrict first, const Point *__restrict second)
{
    s32 i, j;
    s32 mask = 0;
    Vec3f minimumA, maximumA, minimumB, maximumB;
    geometry_bounds_of_eight_points((const Vec3f *)first, &minimumA, &maximumA);
    geometry_bounds_of_eight_points((const Vec3f *)second, &minimumB, &maximumB);
    if (geometry_boxes_overlap_aligned(&minimumA, &maximumA, &minimumB, &maximumB)) {
        s32 faces[6][4] = {
            {0,1,2,3}, {4,5,6,7}, {0,3,7,4},
            {2,1,5,6}, {0,4,5,1}, {3,2,6,7}
        };
        for (i = 0; i < 6; ++i) {
            Vec3f quadA[4];
            get_face(quadA, first, faces[i]);
            for (j = 0; j < 6; ++j) {
                Vec3f quadB[4];
                get_face(quadB, second, faces[j]);
                if (geometry_quads_intersect(quadA, quadB)) return 1;
                mask |= geometry_quads_overlap_planes(quadA, quadB);
                if (mask == 7) return 1;
            }
        }
        return 0;
    }
    return 0;
}

/* --- 0x8028DD5C: whether a box and a capsule intersect --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

#define COPY(d,a) do { (d).x=(a).x; (d).y=(a).y; (d).z=(a).z; } while (0)
#define DOT(a,b) ((a).x*(b).x+(a).y*(b).y+(a).z*(b).z)
#define SUB(d,a,b) do { (d).x=(a).x-(b).x; (d).y=(a).y-(b).y; (d).z=(a).z-(b).z; } while (0)
#define SCALE(d,a,s) do { (d).x=(a).x*(s); (d).y=(a).y*(s); (d).z=(a).z*(s); } while (0)
#define SAME(a,b) ((float)__fabs((a).x-(b).x)<=0.025f && (float)__fabs((a).y-(b).y)<=0.025f && (float)__fabs((a).z-(b).z)<=0.025f)
/* Distance between two points from separately rounded component squares. */
#define DISTANCE(result,offset,p,q) do { (offset).x=((p).x-(q).x)*((p).x-(q).x); (offset).y=((p).y-(q).y)*((p).y-(q).y); (offset).z=((p).z-(q).z)*((p).z-(q).z); (result)=sqrtf((offset).x+(offset).y+(offset).z); } while (0)

int geometry_box_capsule_intersect(const Vec3f *points, const Capsule *capsule)
{
    const EdgeCycle *cycle_source=&box_topology.cycle;
    const BoxTopology *topology=&box_topology;
    Vec3f box_min, box_max, capsule_min, capsule_max;
    geometry_bounds_of_eight_points(points,&box_min,&box_max);
    geometry_bounds_of_capsule(capsule,&capsule_min,&capsule_max);
    if (geometry_boxes_overlap_aligned(&box_min,&box_max,&capsule_min,&capsule_max)) {
        FaceTable faces=topology->faces;
        Vec3f normals[6];
        FaceTable adjacent=topology->adjacent;
        int start_outside=1, end_outside=1;
        int start_near=0, end_near=0, start_aligned=0, end_aligned=0;
        float start_sum=0.0f, end_sum=0.0f;
        float length;
        Vec3f axis;
        float inverse;
        int face;
        length=geometry_points_distance(&capsule->start,&capsule->end);
        SUB(axis,capsule->end,capsule->start);
        inverse=1.0f/sqrtf(DOT(axis,axis));
        SCALE(axis,axis,inverse);
        for (face=0;face<6;face++) {
            const Vec3f *a=&points[faces.index[face][0]];
            const Vec3f *c=&points[faces.index[face][2]];
            const Vec3f *b=&points[faces.index[face][1]];
            Vec3f *n=&normals[face];
            float inverse;
            n->x=-((b->y-a->y)*(c->z-a->z)-(b->z-a->z)*(c->y-a->y));
            n->y=-((b->z-a->z)*(c->x-a->x)-(b->x-a->x)*(c->z-a->z));
            n->z=-((b->x-a->x)*(c->y-a->y)-(b->y-a->y)*(c->x-a->x));
            inverse=1.0f/sqrtf(n->x*n->x+n->y*n->y+n->z*n->z);
            n->x*=inverse;
            n->y*=inverse;
            n->z*=inverse;
        }
        for (face=0;face<6;face++) {
            const Vec3f *normal=&normals[face];
            double magnitude;
            int face_valid=1, inside_hits=0, end_hits=0, aligned_edges=0;
            magnitude=__fabs(DOT(axis,*normal));
            if ((float)magnitude>0.025f) {
                Vec3f point;
                float plane_constant, parameter;
                Vec3f hit;
                Vec3f start_offset, end_offset;
                float start_distance, end_distance;
                float start_x, start_y, start_z;
                double error;
                float length_error;
                int edge;
                COPY(point,points[faces.index[face][0]]);
                start_x=capsule->start.x;
                start_y=capsule->start.y;
                start_z=capsule->start.z;
                plane_constant=-DOT(*normal,point);
                parameter=-(plane_constant+(start_x*normal->x+start_y*normal->y+start_z*normal->z))/DOT(axis,*normal);
                hit.x=axis.x*parameter+start_x;
                hit.y=axis.y*parameter+start_y;
                hit.z=axis.z*parameter+start_z;
                start_offset.x=(hit.x-start_x)*(hit.x-start_x);
                start_offset.y=(hit.y-start_y)*(hit.y-start_y);
                start_offset.z=(hit.z-start_z)*(hit.z-start_z);
                start_distance=sqrtf(start_offset.x+start_offset.y+start_offset.z);
                DISTANCE(end_distance,end_offset,hit,capsule->end);
                error=__fabs(start_distance+end_distance-length);
                length_error=(float)error;
                for (edge=0;edge<4;edge++) {
                    EdgeCycle cycle=*cycle_source;
                    int first=cycle.index[edge];
                    int next=cycle.index[edge+1];
                    float start_y, start_x, start_z;
                    float end_x, end_y, end_z;
                    Vec3f direction, from_start, closest;
                    float dx, dy, dz;
                    float t, inverse;
                    float error_x, error_y, error_z;
                    start_y=points[faces.index[face][first]].y;
                    start_x=points[faces.index[face][first]].x;
                    start_z=points[faces.index[face][first]].z;
                    end_x=points[faces.index[face][next]].x;
                    end_y=points[faces.index[face][next]].y;
                    end_z=points[faces.index[face][next]].z;
                    from_start.x=hit.x-start_x;
                    from_start.y=hit.y-start_y;
                    from_start.z=hit.z-start_z;
                    direction.x=start_x-end_x;
                    direction.y=start_y-end_y;
                    direction.z=start_z-end_z;
                    t=DOT(direction,from_start)/DOT(direction,direction);
                    closest.x=direction.x*t+start_x;
                    closest.y=direction.y*t+start_y;
                    closest.z=direction.z*t+start_z;
                    dx=closest.x-hit.x;
                    dy=closest.y-hit.y;
                    dz=closest.z-hit.z;
                    inverse=1.0f/sqrtf(dx*dx+dy*dy+dz*dz);
                    dx*=inverse;
                    dy*=inverse;
                    dz*=inverse;
                    error_x=(float)__fabs(normals[adjacent.index[face][first]].x-dx);
                    error_y=(float)__fabs(normals[adjacent.index[face][first]].y-dy);
                    error_z=(float)__fabs(normals[adjacent.index[face][first]].z-dz);
                    if (error_x<=0.025f && error_y<=0.025f && error_z<=0.025f
                        && (start_distance<=capsule->radius || end_distance<=capsule->radius || length_error<=0.025f)) {
                        face_valid &= 1; /* retail 0x8028E418: clrlwi r4,r4,31 */
                        aligned_edges++;
                    } else {
                        float start_gap, end_gap, edge_length, near, reach;
                        Vec3f start_offset, end_offset, edge_offset;
                        face_valid=0;
                        DISTANCE(start_gap,start_offset,points[faces.index[face][first]],closest);
                        DISTANCE(end_gap,end_offset,points[faces.index[face][next]],closest);
                        {
                            const Vec3f *end_point=&points[faces.index[face][next]];
                            const Vec3f *start_point=&points[faces.index[face][first]];
                            DISTANCE(edge_length,edge_offset,*start_point,*end_point);
                        }
                        near=start_distance<end_distance ? start_distance : end_distance;
                        reach=sqrtf(capsule->radius*capsule->radius-near*near);
                        if (edge_length+0.025f>=start_gap+end_gap-0.025f) {
                            Vec3f hit_offset;
                            float hit_gap;
                            DISTANCE(hit_gap,hit_offset,hit,closest);
                            if (hit_gap<reach) inside_hits++;
                        } else {
                            Vec3f start_offset, end_offset;
                            float start_reach, end_reach;
                            DISTANCE(start_reach,start_offset,points[faces.index[face][first]],hit);
                            DISTANCE(end_reach,end_offset,points[faces.index[face][next]],hit);
                            if (reach>=start_reach || reach>=end_reach) end_hits++;
                        }
                    }
                }
                if (face_valid || inside_hits+aligned_edges==4 || end_hits+aligned_edges==4) return 1;
            }
            {
                Vec3f point;
                float plane_constant;
                float start_parameter, end_parameter;
                Vec3f start_projected, end_projected;
                Vec3f start_delta, end_delta;
                float start_inverse, end_inverse;
                float gap;
                Vec3f start_offset, end_offset;
                COPY(point,points[faces.index[face][0]]);
                plane_constant=-DOT(*normal,point);
                start_parameter=-(plane_constant+DOT(capsule->start,*normal))/DOT(*normal,*normal);
                end_parameter=-(plane_constant+DOT(capsule->end,*normal))/DOT(*normal,*normal);
                start_projected.x=start_parameter*normal->x+capsule->start.x;
                start_projected.y=start_parameter*normal->y+capsule->start.y;
                start_projected.z=start_parameter*normal->z+capsule->start.z;
                end_projected.x=end_parameter*normal->x+capsule->end.x;
                end_projected.y=end_parameter*normal->y+capsule->end.y;
                end_projected.z=end_parameter*normal->z+capsule->end.z;
                SUB(start_delta,start_projected,capsule->start);
                start_inverse=1.0f/sqrtf(DOT(start_delta,start_delta));
                SCALE(start_delta,start_delta,start_inverse);
                SUB(end_delta,end_projected,capsule->end);
                end_inverse=1.0f/sqrtf(DOT(end_delta,end_delta));
                SCALE(end_delta,end_delta,end_inverse);
                if (SAME(*normal,start_delta)) {
                    start_outside &= 1; /* retail 0x8028EA70: clrlwi r30,r30,31 */
                    start_aligned++;
                } else {
                    start_outside=0;
                    DISTANCE(gap,start_offset,capsule->start,start_projected);
                    if (gap<=capsule->radius) start_near++;
                    start_sum+=gap;
                }
                if (SAME(*normal,end_delta)) {
                    end_outside &= 1; /* retail 0x8028EB70: clrlwi r29,r29,31 */
                    end_aligned++;
                } else {
                    end_outside=0;
                    DISTANCE(gap,end_offset,capsule->end,end_projected);
                    if (gap<=capsule->radius) end_near++;
                    end_sum+=gap;
                }
            }
        }
        if (start_outside || end_outside || start_near+start_aligned==6 || end_near+end_aligned==6) {
            if (start_near==2 && start_sum*start_sum<2.0f*capsule->radius*capsule->radius) return 1;
            if (end_near==2 && end_sum*end_sum<2.0f*capsule->radius*capsule->radius) return 1;
            if (start_near<2 || end_near<2) return 1;
        }
    }
    return 0;
}
#pragma STDC FP_CONTRACT OFF

#undef COPY
#undef DOT
#undef SUB
#undef SCALE
#undef SAME
#undef DISTANCE

/* --- 0x8028ED64: whether a box and a sphere intersect --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

#define COPY(d,a) do { (d).x=(a).x; (d).y=(a).y; (d).z=(a).z; } while (0)
#define DOT(a,b) ((a).x*(b).x+(a).y*(b).y+(a).z*(b).z)
#define SUB(d,a,b) do { (d).x=(a).x-(b).x; (d).y=(a).y-(b).y; (d).z=(a).z-(b).z; } while (0)
#define SCALE(d,a,s) do { (d).x=(a).x*(s); (d).y=(a).y*(s); (d).z=(a).z*(s); } while (0)
#define SAME(a,b) ((float)__fabs((a).x-(b).x)<=0.025f && (float)__fabs((a).y-(b).y)<=0.025f && (float)__fabs((a).z-(b).z)<=0.025f)
static inline float vector_length_squared(float x, float y, float z)
{
    float length=x*x+y*y+z*z;
    return length;
}

int geometry_box_sphere_intersect(const Vec3f *points, const Sphere *sphere)
{
    /* Face tables share a view; the edge walk is copied inside the face test. */
    const BoxTopology *topology=&box_topology;
    const EdgeCycle *cycle_source=&box_topology.cycle;
    Vec3f box_min, box_max, sphere_min, sphere_max;
    geometry_bounds_of_eight_points(points,&box_min,&box_max);
    geometry_bounds_of_sphere(sphere,&sphere_min,&sphere_max);
    if (geometry_boxes_overlap_aligned(&box_min,&box_max,&sphere_min,&sphere_max)) {
        FaceTable faces=topology->faces;
        Vec3f normals[6];
        FaceTable adjacent=topology->adjacent;
        int all_inside=1;
        int face;
        for (face=0;face<6;face++) {
            const Vec3f *a=&points[faces.index[face][0]];
            const Vec3f *c=&points[faces.index[face][2]];
            const Vec3f *b=&points[faces.index[face][1]];
            Vec3f *n=&normals[face];
            float inverse;
            n->x=-((b->y-a->y)*(c->z-a->z)-(b->z-a->z)*(c->y-a->y));
            n->y=-((b->z-a->z)*(c->x-a->x)-(b->x-a->x)*(c->z-a->z));
            n->z=-((b->x-a->x)*(c->y-a->y)-(b->y-a->y)*(c->x-a->x));
            inverse=1.0f/sqrtf(n->x*n->x+n->y*n->y+n->z*n->z);
            n->x*=inverse;
            n->y*=inverse;
            n->z*=inverse;
        }
        for (face=0;face<6;face++) {
            const Vec3f *normal=&normals[face];
            Vec3f point;
            float plane_constant, parameter;
            Vec3f projected;
            Vec3f plane_offset;
            float plane_distance;
            float center_x, center_y, center_z;
            int face_valid=1, edge;
            COPY(point,points[faces.index[face][0]]);
            center_x=sphere->center.x;
            center_y=sphere->center.y;
            center_z=sphere->center.z;
            plane_constant=-DOT(*normal,point);
            parameter=-(plane_constant+(center_x*normal->x+center_y*normal->y+center_z*normal->z))/DOT(*normal,*normal);
            projected.x=parameter*normal->x+center_x;
            projected.y=parameter*normal->y+center_y;
            projected.z=parameter*normal->z+center_z;
            plane_offset.x=(projected.x-center_x)*(projected.x-center_x);
            plane_offset.y=(projected.y-center_y)*(projected.y-center_y);
            plane_offset.z=(projected.z-center_z)*(projected.z-center_z);
            plane_distance=sqrtf(plane_offset.x+plane_offset.y+plane_offset.z);
            for (edge=0;edge<4;edge++) {
                EdgeCycle cycle=*cycle_source;
                int first=cycle.index[edge];
                float start_y, start_x, start_z;
                float end_x, end_y, end_z;
                Vec3f direction, from_start, closest;
                float dx, dy, dz;
                float t, inverse;
                start_y=points[faces.index[face][first]].y;
                start_x=points[faces.index[face][first]].x;
                start_z=points[faces.index[face][first]].z;
                end_x=points[faces.index[face][cycle.index[edge+1]]].x;
                end_y=points[faces.index[face][cycle.index[edge+1]]].y;
                end_z=points[faces.index[face][cycle.index[edge+1]]].z;
                from_start.x=projected.x-start_x;
                from_start.y=projected.y-start_y;
                from_start.z=projected.z-start_z;
                direction.x=start_x-end_x;
                direction.y=start_y-end_y;
                direction.z=start_z-end_z;
                t=DOT(direction,from_start)/DOT(direction,direction);
                closest.x=direction.x*t+start_x;
                closest.y=direction.y*t+start_y;
                closest.z=direction.z*t+start_z;
                dx=closest.x-projected.x;
                dy=closest.y-projected.y;
                dz=closest.z-projected.z;
                inverse=1.0f/sqrtf(vector_length_squared(dx,dy,dz));
                dx*=inverse;
                dy*=inverse;
                dz*=inverse;
                if (((float)__fabs(normals[adjacent.index[face][first]].x-dx)<=0.025f && (float)__fabs(normals[adjacent.index[face][first]].y-dy)<=0.025f && (float)__fabs(normals[adjacent.index[face][first]].z-dz)<=0.025f) && sphere->radius>=plane_distance) {
                    face_valid &= 1; /* retail 0x8028F23C: clrlwi r29,r29,31 */
                } else if (plane_distance<=sphere->radius) {
                    float x2, y2, z2;
                    x2=(projected.x-closest.x)*(projected.x-closest.x);
                    y2=(projected.y-closest.y)*(projected.y-closest.y);
                    z2=(projected.z-closest.z)*(projected.z-closest.z);
                    if (x2+y2+z2 <= sphere->radius*sphere->radius-plane_distance*plane_distance) {
                        face_valid &= 1; /* retail 0x8028F284: clrlwi r29,r29,31 */
                    } else {
                        face_valid = 0;
                    }
                } else {
                    face_valid=0;
                }
            }
            if (face_valid) return 1;
            {
                Vec3f delta;
                float inverse;
                SUB(delta,projected,sphere->center);
                inverse=1.0f/sqrtf(DOT(delta,delta));
                SCALE(delta,delta,inverse);
                if (SAME(normals[face],delta)) {
                    all_inside &= 1; /* retail 0x8028F38C: clrlwi r12,r12,31 */
                } else {
                    all_inside = 0;
                }
            }
        }
        if (all_inside) return 1;
    }
    return 0;
}
#pragma STDC FP_CONTRACT OFF

#undef COPY
#undef DOT
#undef SUB
#undef SCALE
#undef SAME

/* --- 0x8028F408: whether two capsules intersect --- */

/* Capsule parameter clamped to [0, 1]. */
static inline f32 clamp_unit(f32 value)
{
    if (value < 0.0f) {
        value = 0.0f;
    } else if (value > 1.0f) {
        value = 1.0f;
    }
    return value;
}

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/* Capsule/capsule overlap: whether the closest distance between two segments
   is within the summed radii. With non-parallel directions the closest points
   of the two lines decide when both parameters fall inside [0, 1]; parallel
   segments compare their projected overlap. Otherwise the test falls back to
   the four end points, each projected onto the other segment: the two start
   points reuse the start-to-start offset and its direction dots, the two end
   points form their own offset vector. */
int geometry_capsules_intersect(const Capsule *first, const Capsule *second)
{
    f32 ax;
    f32 ay;
    f32 az;
    f32 bx;
    f32 by;
    f32 bz;
    f32 rx;
    f32 ry;
    f32 rz;
    f32 aa;
    f32 bb;
    f32 ab;
    f32 denominator;
    f32 radius;
    f32 br;
    f32 ar;
    f32 u;

    ax = first->end.x - first->start.x;
    ay = first->end.y - first->start.y;
    az = first->end.z - first->start.z;
    radius = first->radius + second->radius;
    aa = ax * ax + ay * ay + az * az;
    bx = second->end.x - second->start.x;
    by = second->end.y - second->start.y;
    bz = second->end.z - second->start.z;
    bb = bx * bx + by * by + bz * bz;
    rx = second->start.x - first->start.x;
    ry = second->start.y - first->start.y;
    rz = second->start.z - first->start.z;
    ab = ax * bx + ay * by + az * bz;
    radius *= radius;
    ar = ax * rx + ay * ry + az * rz;
    br = bx * rx + by * ry + bz * rz;
    denominator = aa * bb - ab * ab;
    if (denominator > 1e-7f) {
        f32 s = (bb * ar - ab * br) / denominator;
        f32 t = (ab * ar - aa * br) / denominator;

        if (s >= 0.0f && s <= 1.0f && t >= 0.0f && t <= 1.0f) {
            f32 dx = rx + (t * bx - s * ax);
            f32 dy = ry + (t * by - s * ay);
            f32 dz = rz + (t * bz - s * az);
            return dx * dx + dy * dy + dz * dz <= radius;
        }
    } else {
        f32 t = ar / aa;
        f32 k = ab / aa;

        if ((k >= 0.0f && t >= -k && t <= 1.0f) ||
            (k < 0.0f && t >= 0.0f && t <= 1.0f + k)) {
            f32 dx = rx - t * ax;
            f32 dy = ry - t * ay;
            f32 dz = rz - t * az;
            if (dx * dx + dy * dy + dz * dz <= radius) {
                return 1;
            }
            return 0;
        }
    }

    /* first segment's start point against the second segment */
    u = -br / bb;
    u = clamp_unit(u);
    {
        f32 dx = u * bx + rx;
        f32 dy = u * by + ry;
        f32 dz = u * bz + rz;
        if (dx * dx + dy * dy + dz * dz <= radius) {
            return 1;
        }
    }
    {
        /* first segment's end point against the second segment */
        f32 t;
        f32 vx;
        f32 vz;
        f32 vy;

        vx = first->end.x;
        vx -= second->start.x;
        vy = first->end.y;
        vy -= second->start.y;
        vz = first->end.z;
        vz -= second->start.z;
        t = (vx * bx + vy * by + vz * bz) / bb;
        t = clamp_unit(t);
        vx -= t * bx;
        vy -= t * by;
        vz -= t * bz;
        if (vx * vx + vy * vy + vz * vz <= radius) {
            return 1;
        }
    }
    /* second segment's start point against the first segment */
    u = ar / aa;
    u = clamp_unit(u);
    {
        f32 dx = u * ax - rx;
        f32 dy = u * ay - ry;
        f32 dz = u * az - rz;
        if (dx * dx + dy * dy + dz * dz <= radius) {
            return 1;
        }
    }
    {
        /* second segment's end point against the first segment */
        f32 t;
        f32 vx;
        f32 vz;
        f32 vy;

        vx = second->end.x;
        vx -= first->start.x;
        vy = second->end.y;
        vy -= first->start.y;
        vz = second->end.z;
        vz -= first->start.z;
        t = (vx * ax + vy * ay + vz * az) / aa;
        t = clamp_unit(t);
        vx -= t * ax;
        vy -= t * ay;
        vz -= t * az;
        return vx * vx + vy * vy + vz * vz <= radius;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8028F884: whether a sphere and a capsule intersect --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

int geometry_sphere_capsule_intersect(const Sphere *sphere, const Capsule *segment) {
    f32 dx = sphere->center.x - segment->start.x;
    f32 dy = sphere->center.y - segment->start.y;
    f32 dz = sphere->center.z - segment->start.z;
    f32 vx = segment->end.x - segment->start.x;
    f32 vy = segment->end.y - segment->start.y;
    f32 vz = segment->end.z - segment->start.z;
    f32 projection;
    f32 distance;

    projection = (dx * vx + dy * vy + dz * vz) /
                 (vx * vx + vy * vy + vz * vz);

    if (projection < 0.0f) {
        distance = dx * dx + dy * dy + dz * dz;
    } else if (projection > 1.0f) {
        f32 ex = vy - dy;
        f32 ey = vx - dx;
        f32 ez = vz - dz;
        distance = ey * ey + ex * ex + ez * ez;
    } else {
        f32 rx = projection * vx - dx;
        f32 ry = projection * vy - dy;
        f32 rz = projection * vz - dz;
        distance = rx * rx + ry * ry + rz * rz;
    }

    {
        f32 radius = sphere->radius + segment->radius;
        radius *= radius;
        return distance <= radius;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8028F95C: whether two spheres intersect --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

int geometry_spheres_intersect(const Sphere *first, const Sphere *second) {
    Vec3f difference;
    f32 radius;

    difference.x = second->center.x - first->center.x;
    difference.y = second->center.y - first->center.y;
    difference.z = second->center.z - first->center.z;
    radius = first->radius + second->radius;

    return difference.x * difference.x + difference.y * difference.y +
               difference.z * difference.z <=
           radius * radius;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8028F9B0: the closest points of two lines, and their distance --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

static inline void normalize(Vec3f *v)
{
    f32 x2 = v->x * v->x;
    f32 y2 = v->y * v->y;
    f32 z2 = v->z * v->z;
    f32 length = sqrtf(x2 + y2 + z2);
    f32 scale = 1.0f / length;

    v->x *= scale;
    v->y *= scale;
    v->z *= scale;
}

/* Parameter t at which `first` meets the in-plane `intersection` line: solves
   first->point + t * first->direction = intersection->point + s * intersection->direction
   by Cramer's rule in the first coordinate plane (xy, then yz, then xz) whose
   determinant is not degenerate. */
static inline f32 intersection_parameter(const Line *first, const Line *intersection)
{
    f32 negative_z;
    f32 direction_x;
    f32 negative_y;
    f32 negative_x;
    f32 determinant;

    negative_y = -intersection->direction.y;
    negative_x = -intersection->direction.x;
    direction_x = first->direction.x;
    determinant = direction_x * negative_y - first->direction.y * negative_x;
    if ((f32)__fabs(determinant) > 0.025f) {
        return (negative_y * (intersection->point.x - first->point.x) -
                negative_x * (intersection->point.y - first->point.y)) / determinant;
    }
    negative_z = -intersection->direction.z;
    determinant = first->direction.y * negative_z - first->direction.z * negative_y;
    if ((f32)__fabs(determinant) > 0.025f) {
        return (negative_z * (intersection->point.y - first->point.y) -
                negative_y * (intersection->point.z - first->point.z)) / determinant;
    }
    determinant = direction_x * negative_z - first->direction.z * negative_x;
    return (negative_z * (intersection->point.x - first->point.x) -
            negative_x * (intersection->point.z - first->point.z)) / determinant;
}

#pragma optimization_level 3
f32 geometry_closest_points_of_lines(const Line *first, const Line *second, Vec3f *out_first, Vec3f *out_second)
{
    Line first_plane;
    Line second_plane;
    Line intersection;
    Vec3f parallel_point;
    Vec3f first_point;
    Vec3f second_point;
    f32 parameter;
    f32 distance;

    if (geometry_directions_parallel((const f32 *)first, (const f32 *)second)) {
        if (out_first) {
            out_first->x = first->point.x;
            out_first->y = first->point.y;
            out_first->z = first->point.z;
        }
        parallel_point.x = first->point.x;
        parallel_point.y = first->point.y;
        parallel_point.z = first->point.z;
        return geometry_point_line_distance(&parallel_point, second, out_second);
    }

    first_plane.point.x = first->point.x;
    first_plane.point.y = first->point.y;
    first_plane.point.z = first->point.z;
    first_plane.direction.x = first->direction.y * second->direction.z - first->direction.z * second->direction.y;
    first_plane.direction.y = first->direction.z * second->direction.x - first->direction.x * second->direction.z;
    first_plane.direction.z = first->direction.x * second->direction.y - first->direction.y * second->direction.x;
    normalize(&first_plane.direction);

    second_plane.point.x = second->point.x;
    second_plane.point.y = second->point.y;
    second_plane.point.z = second->point.z;
    second_plane.direction.x =
        first_plane.direction.y * second->direction.z - first_plane.direction.z * second->direction.y;
    second_plane.direction.y =
        first_plane.direction.z * second->direction.x - first_plane.direction.x * second->direction.z;
    second_plane.direction.z =
        first_plane.direction.x * second->direction.y - first_plane.direction.y * second->direction.x;
    normalize(&second_plane.direction);

    geometry_planes_meeting_line(&first_plane, &second_plane, &intersection);
    parameter = intersection_parameter(first, &intersection);
    first_point.x = first->direction.x * parameter + first->point.x;
    first_point.y = first->direction.y * parameter + first->point.y;
    first_point.z = first->direction.z * parameter + first->point.z;
    geometry_point_line_distance(&first_point, second, &second_point);
    distance = geometry_points_distance(&first_point, &second_point);
    if (out_first && out_second) {
        block_copy_words(out_first, &first_point, 3);
        block_copy_words(out_second, &second_point, 3);
    }
    return distance;
}
#pragma optimization_level reset

#pragma STDC FP_CONTRACT OFF

/* --- 0x8028FD98: the distance between two parallel planes --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
f32 geometry_parallel_planes_distance(const Plane *first, const Plane *second, Vec3f *out)
{
    Vec3f point;
    f32 plane_term;
    f32 point_term;
    f32 vector_term;
    f32 scale;

    if (geometry_planes_perpendicular(first, second)) {
        point.x = first->point.x;
        point.y = first->point.y;
        point.z = first->point.z;
        return geometry_point_plane_distance(&point, second, out);
    }

    if (out != 0) {
        plane_term = -(second->normal.x * second->point.x +
                       second->normal.y * second->point.y +
                       second->normal.z * second->point.z);
        point_term = second->normal.x * first->point.x +
                     second->normal.y * first->point.y +
                     second->normal.z * first->point.z + plane_term;
        vector_term = second->normal.x * first->normal.x +
                      second->normal.y * first->normal.y +
                      second->normal.z * first->normal.z;
        scale = -point_term / vector_term;
        out->x = first->normal.x * scale + first->point.x;
        out->y = first->normal.y * scale + first->point.y;
        out->z = first->normal.z * scale + first->point.z;
    }

    return 0.0f;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8028FEA4: the distance from a point to a line, and the closest point --- */

static inline f32 length_squared(f32 x, f32 y, f32 z)
{
    f32 xx = x * x;
    f32 yy = y * y;
    f32 zz = z * z;

    return xx + yy + zz;
}

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
f32 geometry_point_line_distance(const Vec3f *point, const Line *line, Vec3f *out)
{
    f32 t;
    f32 distance;
    f32 dy;
    f32 dx;
    f32 dz;
    f32 ox;
    f32 oy;
    f32 py;
    f32 px;
    f32 oz;
    f32 pz;

    px = point->x;
    py = point->y;
    pz = point->z;
    ox = line->point.x;
    oy = line->point.y;
    oz = line->point.z;
    t = (line->direction.x * (px - ox) + line->direction.y * (py - oy) + line->direction.z * (pz - oz)) /
        (line->direction.x * line->direction.x + line->direction.y * line->direction.y +
         line->direction.z * line->direction.z);
    if (out != 0) {
        out->x = line->direction.x * t + ox;
        out->y = line->direction.y * t + line->point.y;
        out->z = line->direction.z * t + line->point.z;
        dx = point->x - out->x;
        dy = point->y - out->y;
        dz = point->z - out->z;
        distance = length_squared(dx, dy, dz);
    } else {
        dz = pz - (line->direction.z * t + oz);
        dx = px - (line->direction.x * t + ox);
        dy = py - (line->direction.y * t + oy);
        distance = length_squared(dx, dy, dz);
    }
    if (distance < 0.025f) {
        return 0.0f;
    }
    return sqrtf(distance);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80290008: the distance between two points --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

f32 geometry_points_distance(const Vec3f *first, const Vec3f *second)
{
    f32 dx = first->x - second->x;
    f32 dy = first->y - second->y;
    f32 dz = first->z - second->z;
    f32 dx2 = dx * dx;
    f32 dy2 = dy * dy;
    f32 dz2 = dz * dz;
    f32 squared = dx2 + dy2 + dz2;

    if (squared < 0.025f) {
        return 0.0f;
    }
    return sqrtf(squared);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x802900C0: the distance from a point to a plane, and the closest point --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/* Distance from a point to a plane given by a point and an unnormalised
   normal. When `out` is non-null it receives the projection of the point
   onto the plane. math_signed_reciprocal_sqrt returns the reciprocal square root of the
   squared normal length. */
f32 geometry_point_plane_distance(const Vec3f *point, const Plane *plane, Vec3f *out)
{
    f32 plane_term;
    f32 distance;
    f32 length;
    f32 scale;
    double magnitude;

    plane_term = -(plane->normal.x * plane->point.x +
                   plane->normal.y * plane->point.y +
                   plane->normal.z * plane->point.z);
    distance = plane_term + (plane->normal.x * point->x +
                             plane->normal.y * point->y +
                             plane->normal.z * point->z);
    length = plane->normal.x * plane->normal.x +
             plane->normal.y * plane->normal.y +
             plane->normal.z * plane->normal.z;
    if (out != 0) {
        scale = -distance / length;
        out->x = plane->normal.x * scale + point->x;
        out->y = plane->normal.y * scale + point->y;
        out->z = plane->normal.z * scale + point->z;
    }
    magnitude = __fabs(distance);
    return (f32)magnitude * math_signed_reciprocal_sqrt(length);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80290180: the line where two planes meet --- */

/* Determinant of the 3x3 matrix with rows (m11 m12 m13), (m21 m22 m23),
   (m31 m32 m33): the first-row cofactor expansion written out term by term
   (positive diagonals first, then the negative ones). */
#define DET3(m11, m12, m13, m21, m22, m23, m31, m32, m33) \
    ((m11) * (m22) * (m33) + (m12) * (m23) * (m31) + (m13) * (m32) * (m21) - \
     (m13) * (m22) * (m31) - (m12) * (m21) * (m33) - (m11) * (m32) * (m23))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/* Intersection line of two planes. Parallel planes zero the line and return
   the distance from the first plane's point to the second plane; otherwise
   the line direction is the cross product of the normals and its point
   solves the system {first, second, direction} . p = {d1, d2, d3} by
   Cramer's rule (the direction row pins the point closest to the second
   plane's reference point). Returns 0 when a line was produced. */
f32 geometry_planes_meeting_line(const Plane *first, const Plane *second, Line *out)
{
    Vec3f point;
    f32 first_term;
    f32 second_term;
    f32 line_term;
    f32 determinant;
    f32 inverse;
    f32 numerator_x;
    f32 numerator_y;
    f32 numerator_z;

    if (geometry_planes_parallel(first, second)) {
        point.x = first->point.x;
        point.y = first->point.y;
        point.z = first->point.z;
        if (out) {
            out->point.x = 0.0f;
            out->point.y = 0.0f;
            out->point.z = 0.0f;
            out->direction.x = 0.0f;
            out->direction.y = 0.0f;
            out->direction.z = 0.0f;
        }
        return geometry_point_plane_distance(&point, second, 0);
    }
    if (out) {
        out->direction.x = first->normal.y * second->normal.z - second->normal.y * first->normal.z;
        out->direction.y = first->normal.z * second->normal.x - second->normal.z * first->normal.x;
        out->direction.z = first->normal.x * second->normal.y - second->normal.x * first->normal.y;

        first_term = first->normal.x * first->point.x + first->normal.y * first->point.y +
                     first->normal.z * first->point.z;
        second_term = second->normal.x * second->point.x + second->normal.y * second->point.y +
                      second->normal.z * second->point.z;
        line_term = out->direction.x * second->point.x + out->direction.y * second->point.y +
                    out->direction.z * second->point.z;

        determinant = DET3(first->normal.x, first->normal.y, first->normal.z,
                           second->normal.x, second->normal.y, second->normal.z,
                           out->direction.x, out->direction.y, out->direction.z);
        inverse = 1.0f / determinant;
        numerator_x = DET3(first_term, first->normal.y, first->normal.z,
                           second_term, second->normal.y, second->normal.z,
                           line_term, out->direction.y, out->direction.z);
        numerator_y = DET3(first->normal.x, first_term, first->normal.z,
                           second->normal.x, second_term, second->normal.z,
                           out->direction.x, line_term, out->direction.z);
        numerator_z = DET3(first->normal.x, first->normal.y, first_term,
                           second->normal.x, second->normal.y, second_term,
                           out->direction.x, out->direction.y, line_term);
        out->point.x = numerator_x * inverse;
        out->point.y = numerator_y * inverse;
        out->point.z = numerator_z * inverse;
    }
    return 0.0f;
}
#pragma STDC FP_CONTRACT OFF

#undef DET3

/* --- 0x80290428: the bounds of eight points --- */

void geometry_bounds_of_eight_points(const Vec3f *points, Vec3f *minimum, Vec3f *maximum) {
    int i;

    minimum->x = points[0].x;
    minimum->y = points[0].y;
    minimum->z = points[0].z;
    maximum->x = points[0].x;
    maximum->y = points[0].y;
    maximum->z = points[0].z;

    for (i = 1; i < 8; i++) {
        if (points[i].x < minimum->x) {
            minimum->x = points[i].x;
        }
        if (points[i].y < minimum->y) {
            minimum->y = points[i].y;
        }
        if (points[i].z < minimum->z) {
            minimum->z = points[i].z;
        }
        if (points[i].x > maximum->x) {
            maximum->x = points[i].x;
        }
        if (points[i].y > maximum->y) {
            maximum->y = points[i].y;
        }
        if (points[i].z > maximum->z) {
            maximum->z = points[i].z;
        }
    }
}

/* --- 0x802904E8: the bounds of a capsule --- */

/* Axis-aligned bounds of a capsule: both end points are expanded by the
   radius and the per-axis minimum and maximum are written out. */
void geometry_bounds_of_capsule(const Capsule *capsule, Vec3f *lower, Vec3f *upper)
{
    f32 start_low_x = capsule->start.x - capsule->radius;
    f32 start_low_y = capsule->start.y - capsule->radius;
    f32 start_low_z = capsule->start.z - capsule->radius;
    f32 end_low_x = capsule->end.x - capsule->radius;
    f32 end_low_y = capsule->end.y - capsule->radius;
    f32 end_low_z = capsule->end.z - capsule->radius;
    f32 start_high_x = capsule->start.x + capsule->radius;
    f32 start_high_y = capsule->start.y + capsule->radius;
    f32 start_high_z = capsule->start.z + capsule->radius;
    f32 end_high_x = capsule->end.x + capsule->radius;
    f32 end_high_y = capsule->end.y + capsule->radius;
    f32 end_high_z = capsule->end.z + capsule->radius;

    lower->x = start_low_x < end_low_x ? start_low_x : end_low_x;
    lower->y = start_low_y < end_low_y ? start_low_y : end_low_y;
    lower->z = start_low_z < end_low_z ? start_low_z : end_low_z;
    upper->x = start_high_x > end_high_x ? start_high_x : end_high_x;
    upper->y = start_high_y > end_high_y ? start_high_y : end_high_y;
    upper->z = start_high_z > end_high_z ? start_high_z : end_high_z;
}

/* --- 0x802905C8: a triangle's normal --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void geometry_triangle_normal(const Triangle *triangle, Vec3f *normal) {
    const Vec3f *v0 = &triangle->vertices[0];
    const Vec3f *v1 = &triangle->vertices[1];
    const Vec3f *v2 = &triangle->vertices[2];

    normal->x = (v1->y - v0->y) * (v2->z - v0->z) -
                (v1->z - v0->z) * (v2->y - v0->y);
    normal->y = (v1->z - v0->z) * (v2->x - v0->x) -
                (v1->x - v0->x) * (v2->z - v0->z);
    normal->z = (v1->x - v0->x) * (v2->y - v0->y) -
                (v1->y - v0->y) * (v2->x - v0->x);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80290668: the normal of three points --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/* Unnormalised triangle normal: (v1 - v0) x (v2 - v0). Same arithmetic as
   geometry_triangle_normal, which takes the three vertices as one Triangle. */
void geometry_three_point_normal(const Vec3f *v0, const Vec3f *v1, const Vec3f *v2, Vec3f *normal) {
    normal->x = (v1->y - v0->y) * (v2->z - v0->z) -
                (v1->z - v0->z) * (v2->y - v0->y);
    normal->y = (v1->z - v0->z) * (v2->x - v0->x) -
                (v1->x - v0->x) * (v2->z - v0->z);
    normal->z = (v1->x - v0->x) * (v2->y - v0->y) -
                (v1->y - v0->y) * (v2->x - v0->x);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80290708: the bounds of a sphere --- */

void geometry_bounds_of_sphere(const Sphere *sphere, Vec3f *minimum, Vec3f *maximum) {
    minimum->x = sphere->center.x - sphere->radius;
    minimum->y = sphere->center.y - sphere->radius;
    minimum->z = sphere->center.z - sphere->radius;

    maximum->x = sphere->center.x + sphere->radius;
    maximum->y = sphere->center.y + sphere->radius;
    maximum->z = sphere->center.z + sphere->radius;
}

/* --- 0x8029076C: whether two directions are parallel --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

int geometry_directions_parallel(const f32 *a, const f32 *b) {
    f32 length_a = a[3] * a[3] + a[4] * a[4] + a[5] * a[5];
    f32 length_b = b[3] * b[3] + b[4] * b[4] + b[5] * b[5];
    f32 dot = a[3] * b[3] + a[4] * b[4] + a[5] * b[5];
    f32 cosine = (dot * dot) / (length_a * length_b);

    cosine = __fabs(cosine);
    return cosine > 0.975f;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x802907D0: whether two planes are perpendicular --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/* Returns 1 when the normals of two planes are perpendicular within a
   cosine tolerance of 0.025, else 0. A zero normal gives a NaN ratio and
   therefore 0. */
int geometry_planes_perpendicular(const Plane *first, const Plane *second)
{
    f32 first_length;
    f32 second_length;
    f32 ratio;

    first_length = sqrtf(first->normal.x * first->normal.x +
                         first->normal.y * first->normal.y +
                         first->normal.z * first->normal.z);
    second_length = sqrtf(second->normal.x * second->normal.x +
                          second->normal.y * second->normal.y +
                          second->normal.z * second->normal.z);
    ratio = (f32)__fabs((first->normal.x * second->normal.x +
                         first->normal.y * second->normal.y +
                         first->normal.z * second->normal.z) /
                        (first_length * second_length));
    if (ratio < 0.025f) {
        return 1;
    }
    return 0;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80290918: whether two planes are parallel --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
int geometry_planes_parallel(const Plane *first, const Plane *second)
{
    f32 first_length;
    f32 y;
    f32 ratio;
    f32 x;
    f32 second_length;
    f32 z;

    x = first->normal.x;
    y = first->normal.y;
    z = first->normal.z;
    x *= x;
    y *= y;
    z *= z;
    first_length = sqrtf(x + y + z);
    second_length = sqrtf(second->normal.x * second->normal.x +
                          second->normal.y * second->normal.y +
                          second->normal.z * second->normal.z);
    ratio = __fabs((first->normal.x * second->normal.x +
                    first->normal.y * second->normal.y +
                    first->normal.z * second->normal.z) /
                   (first_length * second_length));
    if (ratio > 0.975f) {
        return 1;
    }
    return 0;
}
#pragma STDC FP_CONTRACT OFF
