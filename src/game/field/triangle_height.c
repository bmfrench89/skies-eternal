/*
 * triangle_height: the height of a triangle under a point, and what uses it..
 */

#include "vec3f.h"
typedef float f32;
typedef signed short s16;
typedef signed int s32;

typedef struct Triangle {
    Vec3f vertices[3];
} Triangle;

typedef struct FacePointInTriangleFace {
    s16 index[4];
} FacePointInTriangleFace;

extern void geometry_triangle_normal(const Triangle *triangle, Vec3f *normal);

int triangle_plane_height_at(const Triangle *triangle, f32 *out_y, f32 x, f32 z);
s32 face_point_in_triangle(f32 x, f32 y, const FacePointInTriangleFace *face, const Vec3f *vertices);
int point_in_quad_xy(float x, float y, const FacePointInTriangleFace *face, const Vec3f *vertices);

/* --- 0x801C812C: height of a triangle's plane at x, z --- */

/*
 * triangle_plane_height_at: height of a triangle's plane at x, z.
 *
 * Game: from the face normal; fails for a vertical face.
 * In: triangle, x, z, output.
 * Out: 1 when written.
 * Side effects: writes the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
#pragma STDC FP_CONTRACT ON /* skies: on */
int triangle_plane_height_at(const Triangle *triangle, f32 *out_y, f32 x, f32 z) {
    Vec3f normal;
    f32 numerator;

    geometry_triangle_normal(triangle, &normal);
    if (0.0f != normal.y) {
        numerator = x - triangle->vertices[0].x;
        numerator = normal.x * numerator;
        numerator = normal.z * (z - triangle->vertices[0].z) + numerator;
        *out_y = triangle->vertices[0].y - numerator / normal.y;
        return 1;
    }
    return 0;
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x801C81DC: face point-in-triangle test --- */

s32 face_point_in_triangle(f32 x, f32 y, const FacePointInTriangleFace *face, const Vec3f *vertices)
{
    const Vec3f *a = &vertices[face->index[0]];
    const Vec3f *b = &vertices[face->index[1]];
    const Vec3f *c;
    const Vec3f *d;
    f32 bz;
    f32 by;
    f32 cz;
    f32 cy;
    f32 ay;
    f32 az;
    f32 dy;
    f32 dz;
    f32 p;
    f32 q;

    az = a->z - y;
    ay = a->y - x;
    by = b->y - x;
    bz = b->z - y;

    if (0.0f > bz * ay - az * by) {
        return 0;
    }
    c = &vertices[face->index[2]];
    cy = c->y - x;
    cz = c->z - y;
    if (0.0f > cz * by - bz * cy) {
        return 0;
    }
    d = &vertices[face->index[3]];
    dy = d->y - x;
    dz = d->z - y;
    p = cz * dy;
    q = dz * cy;
    if (0.0f > q - p) {
        return 0;
    }
    return !(0.0f > az * dy - dz * ay);
}

/* --- 0x801C82C8: whether a point is inside a four-sided face --- */

/*
 * point_in_quad_xy: whether a point is inside a four-sided face.
 *
 * Game: tests the point against the four edges in order, in the vertices' first two coordinates.
 * In: x, y, the face (four indices), vertices.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int point_in_quad_xy(float x, float y, const FacePointInTriangleFace *face, const Vec3f *vertices)
{
    float by;
    float bx;
    float cy;
    float cx;
    float ax;
    float ay;
    float dx;
    float dy;
    float p;
    float q;

    {
        float vx = vertices[face->index[0]].x;
        float vy = vertices[face->index[0]].y;
        ax = vx - x;
        ay = vy - y;
    }
    bx = vertices[face->index[1]].x - x;
    by = vertices[face->index[1]].y - y;

    if (0.0f > by * ax - ay * bx) {
        return 0;
    }
    cx = vertices[face->index[2]].x - x;
    cy = vertices[face->index[2]].y - y;
    if (0.0f > cy * bx - by * cx) {
        return 0;
    }
    dx = vertices[face->index[3]].x - x;
    dy = vertices[face->index[3]].y - y;
    p = cy * dx;
    q = dy * cx;
    if (0.0f > q - p) {
        return 0;
    }
    return !(0.0f > ay * dx - dy * ax);
}
