/*
 * route_path: paths that route objects follow.
 *
 * A path is a list of records (position, rotation, scale and a step for each)
 * built from a curve record: route_path_build_from_curve samples the curve's Bezier segments evenly
 * by length, route_path_fill_rotations and route_path_fill_scales fill the rotations and scales from keys,
 * and route_path_build_from_curve_record allocates the path and builds it. route_path_sample samples a path at a
 * position, route_path_set_steps sets the steps for a fraction of a frame, route_path_place_objects places
 * an object at each record.
 */

#include "vec3f.h"
typedef signed int s32;
typedef float f32;
typedef signed short s16;
typedef unsigned char u8;

typedef struct RouteVec4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} RouteVec4;

typedef struct PathSample {
    f32 first[3];
    f32 first_delta[3];
    f32 second[3];
    f32 second_delta[3];
    f32 third[4];
    f32 third_delta[4];
} PathSample;

typedef struct PathSamples {
    PathSample *entries_00;
    s32 count_04;
} PathSamples;

typedef struct PathPlacement {
    f32 position[3];
    f32 position_step[3];
    f32 rotation[3];
    f32 rotation_step[3];
    f32 scale[4];
    f32 scale_step[4];
} PathPlacement;

typedef struct PathPlacements {
    PathPlacement *entries;
    s32 count;
} PathPlacements;

typedef struct PlacedObject {
    char pad_000[0x1C];
    f32 position[4];
    char pad_02C[0x24];
    f32 rotation[3];
    char pad_05C[0x58];
    f32 scale[3];
} PlacedObject;

typedef struct RouteKeyframe {
    Vec3f position;
    Vec3f position_step;
    Vec3f rotation;
    Vec3f rotation_step;
    RouteVec4 scale;
    RouteVec4 scale_step;
} RouteKeyframe;

typedef struct RoutePath {
    RouteKeyframe *records;
    s32 count;
} RoutePath;

typedef struct RouteCurveKey {
    f32 frame;
    f32 value;
} RouteCurveKey;

typedef struct RouteCurvePoint {
    Vec3f position;
    f32 rotation;
    f32 scale;
} RouteCurvePoint;

typedef struct RouteCurveSource {
    s16 count;
    s16 record_count;
    RouteCurvePoint points[1];
} RouteCurveSource;

typedef struct RouteBezier {
    Vec3f *points;
    s32 *count;
    s32 degree;
} RouteBezier;

typedef struct EffectRecord {
    s16 count;
    s16 kind;
} EffectRecord;

typedef struct EffectResource {
    void *payload;
    s32 kind;
} EffectResource;

extern void arena_free_list0_clone(void *block);
extern void *arena_allocate_tracked(s32 size);
extern void route_object_draw_plain_wrapped(PlacedObject *route);
extern void curve_bezier_any_degree(Vec3f *control, Vec3f *out, RouteBezier *curve, f32 t);
extern f32 math_signed_sqrt(double value);

s32 route_path_sample(Vec3f *out0, Vec3f *out1, RouteVec4 *out2, f32 position, PathSamples *table);
void route_path_place_objects(PlacedObject *route, PathPlacements *path);
void route_path_set_steps(RoutePath *path, f32 frame);
void route_path_fill_rotations(RoutePath *path, RouteCurveKey *keys, s32 key_count);
void route_path_fill_scales(RoutePath *path, RouteCurveKey *keys, s32 key_count);
s32 route_path_build_from_curve(RoutePath *path, RouteCurveSource *source, s32 smooth);
EffectResource *route_path_build_from_curve_record(EffectRecord *record, s32 smooth);

/* --- 0x801DE6F0: sample a path at a position --- */

#pragma STDC FP_CONTRACT ON /* skies: on */
s32 route_path_sample(Vec3f *out0, Vec3f *out1,
                RouteVec4 *out2, f32 position,
                PathSamples *table) {
    PathSample *entry;
    PathSample *entries;
    s32 index;
    f32 fraction;

    entries = table->entries_00;
    if ((f32)(table->count_04 - 1) >= position) {
        index = (s32)position;
        entry = &entries[index];
        fraction = position - (f32)index;
        if (fraction == 0.0f) {
            if (out0 != 0) {
                out0->x = entry->first[0];
                out0->y = entry->first[1];
                out0->z = entry->first[2];
            }
            if (out1 != 0) {
                out1->x = entry->second[0];
                out1->y = entry->second[1];
                out1->z = entry->second[2];
            }
            if (out2 != 0) {
                out2->x = entry->third[0];
                out2->y = entry->third[1];
                out2->z = entry->third[2];
                out2->w = entry->third[3];
            }
        } else {
            if (out0 != 0) {
                out0->x = entry->first[0] + fraction * (entry[1].first[0] - entry->first[0]);
                out0->y = entry->first[1] + fraction * (entry[1].first[1] - entry->first[1]);
                out0->z = entry->first[2] + fraction * (entry[1].first[2] - entry->first[2]);
            }
            if (out1 != 0) {
                out1->x = entry->second[0] + fraction * (entry[1].second[0] - entry->second[0]);
                out1->y = entry->second[1] + fraction * (entry[1].second[1] - entry->second[1]);
                out1->z = entry->second[2] + fraction * (entry[1].second[2] - entry->second[2]);
            }
            if (out2 != 0) {
                out2->x = entry->third[0] + fraction * (entry[1].third[0] - entry->third[0]);
                out2->y = entry->third[1] + fraction * (entry[1].third[1] - entry->third[1]);
                out2->z = entry->third[2] + fraction * (entry[1].third[2] - entry->third[2]);
                out2->w = entry->third[3] + fraction * (entry[1].third[3] - entry->third[3]);
            }
        }

        return 1;
    }
    return 0;
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x801DE8C0: place a route object at each record of a path --- */

void route_path_place_objects(PlacedObject *route, PathPlacements *path) {
    PathPlacement *entry;
    s32 count;

    entry = path->entries;
    if ((count = path->count) > 0) {
        do {
            route->scale[0] = entry->position[0] + entry->position_step[0];
            route->scale[1] = entry->position[1] + entry->position_step[1];
            route->scale[2] = entry->position[2] + entry->position_step[2];
            route->rotation[0] = entry->rotation[0] + entry->rotation_step[0];
            route->rotation[1] = entry->rotation[1] + entry->rotation_step[1];
            route->rotation[2] = entry->rotation[2] + entry->rotation_step[2];
            route->position[0] = entry->scale[0] + entry->scale_step[0];
            route->position[1] = entry->scale[1] + entry->scale_step[1];
            route->position[2] = entry->scale[2] + entry->scale_step[2];
            route->position[3] = entry->scale[3] + entry->scale_step[3];
            route_object_draw_plain_wrapped(route);
            entry++;
        } while (--count > 0);
    }
}

/* --- 0x801DE9BC: set a path's steps for a fraction of a frame --- */

void route_path_set_steps(RoutePath *path, f32 frame) {
    RouteKeyframe *record;
    s32 count;

    record = path->records;
    count = path->count;
    if (--count <= 0) {
        return;
    }

    if (0.0f <= frame) {
        do {
            record->position_step.x = frame * (record[1].position.x - record->position.x);
            record->position_step.y = frame * (record[1].position.y - record->position.y);
            record->position_step.z = frame * (record[1].position.z - record->position.z);
            record->rotation_step.x = frame * (record[1].rotation.x - record->rotation.x);
            record->rotation_step.y = frame * (record[1].rotation.y - record->rotation.y);
            record->rotation_step.z = frame * (record[1].rotation.z - record->rotation.z);
            record->scale_step.x = frame * (record[1].scale.x - record->scale.x);
            record->scale_step.y = frame * (record[1].scale.y - record->scale.y);
            record->scale_step.z = frame * (record[1].scale.z - record->scale.z);
            record->scale_step.w = frame * (record[1].scale.w - record->scale.w);
            record++;
            count--;
        } while (count > 0);

        record->position_step.z = 0.0f;
        record->position_step.y = 0.0f;
        record->position_step.x = 0.0f;
        record->rotation_step.z = 0.0f;
        record->rotation_step.y = 0.0f;
        record->rotation_step.x = 0.0f;
        record->scale_step.w = 0.0f;
        record->scale_step.z = 0.0f;
        record->scale_step.y = 0.0f;
        record->scale_step.x = 0.0f;
    } else {
        frame = -frame;
        record->position_step.z = 0.0f;
        record->position_step.y = 0.0f;
        record->position_step.x = 0.0f;
        record->rotation_step.z = 0.0f;
        record->rotation_step.y = 0.0f;
        record->rotation_step.x = 0.0f;
        record->scale_step.w = 0.0f;
        record->scale_step.z = 0.0f;
        record->scale_step.y = 0.0f;
        record->scale_step.x = 0.0f;

        do {
            record[1].position_step.x = frame * (record->position.x - record[1].position.x);
            record[1].position_step.y = frame * (record->position.y - record[1].position.y);
            record[1].position_step.z = frame * (record->position.z - record[1].position.z);
            record[1].rotation_step.x = frame * (record->rotation.x - record[1].rotation.x);
            record[1].rotation_step.y = frame * (record->rotation.y - record[1].rotation.y);
            record[1].rotation_step.z = frame * (record->rotation.z - record[1].rotation.z);
            record[1].scale_step.x = frame * (record->scale.x - record[1].scale.x);
            record[1].scale_step.y = frame * (record->scale.y - record[1].scale.y);
            record[1].scale_step.z = frame * (record->scale.z - record[1].scale.z);
            record[1].scale_step.w = frame * (record->scale.w - record[1].scale.w);
            record++;
            count--;
        } while (count > 0);
    }
}

/* --- 0x801DEBE4: fill a path's rotations from curve keys --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void route_path_fill_rotations(RoutePath *path, RouteCurveKey *keys, s32 key_count)
{
    RouteKeyframe *record;
    f32 prev_frame;
    f32 prev_value;
    f32 last_frame;
    f32 span;
    f32 weight;
    f32 slope;
    f32 value;
    s32 end;
    s32 i;
    s32 count;

    if (key_count < 1 || (count = path->count) < 3) {
        return;
    }
    prev_value = keys->value;
    prev_frame = 0.0f;
    last_frame = (f32)count - 1.0f;
    path->records->rotation.z = prev_value;
    path->records->rotation.y = prev_value;
    path->records->rotation.x = prev_value;
    while (last_frame >= keys->frame) {
        i = (s32)prev_frame;
        weight = 1.0f - (prev_frame - (f32)i);
        end = (s32)keys->frame;
        span = keys->frame - prev_frame;
        slope = keys->value - prev_value;
        i++;
        record = &path->records[i];
        if (0.0f < span) {
            slope /= span;
        }
        while (end >= i++) {
            record->rotation.x = record->rotation.y = record->rotation.z = slope * weight + prev_value;
            weight += 1.0f;
            record++;
        }
        if (--key_count <= 0) {
            break;
        }
        prev_frame = keys->frame;
        prev_value = keys->value;
        keys++;
    }
    i = (s32)keys->frame;
    record = &path->records[i + 1];
    value = keys->value;
    for (count = path->count - (i + 1); count > 0; count--) {
        record->rotation.z = value;
        record->rotation.y = value;
        record->rotation.x = value;
        record++;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801DEDC0: fill a path's scales from curve keys --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void route_path_fill_scales(RoutePath *path, RouteCurveKey *keys, s32 key_count)
{
    RouteKeyframe *record;
    f32 prev_frame;
    f32 prev_value;
    f32 last_frame;
    f32 span;
    f32 weight;
    f32 slope;
    f32 value;
    s32 end;
    s32 i;
    s32 count;

    if (key_count < 1 || (count = path->count) < 3) {
        return;
    }
    prev_value = keys->value;
    prev_frame = 0.0f;
    last_frame = (f32)count - 1.0f;
    path->records->scale.x = prev_value;
    while (last_frame >= keys->frame) {
        i = (s32)prev_frame;
        weight = 1.0f - (prev_frame - (f32)i);
        end = (s32)keys->frame;
        span = keys->frame - prev_frame;
        slope = keys->value - prev_value;
        i++;
        record = &path->records[i];
        if (0.0f < span) {
            slope /= span;
        }
        while (end >= i++) {
            record->scale.x = slope * weight + prev_value;
            weight += 1.0f;
            record++;
        }
        if (--key_count <= 0) {
            break;
        }
        prev_frame = keys->frame;
        prev_value = keys->value;
        keys++;
    }
    i = (s32)keys->frame;
    record = &path->records[i + 1];
    value = keys->value;
    for (count = path->count - (i + 1); count > 0; count--) {
        record->scale.x = value;
        record++;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801DEF3C: build a path from a curve --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

s32 route_path_build_from_curve(RoutePath *path, RouteCurveSource *source, s32 smooth)
{
    f32 progress;
    RouteCurvePoint *last;
    Vec3f *control;
    RouteBezier curve;
    RouteVec4 zero = {0.0f, 0.0f, 0.0f, 0.0f};
    s32 control_count;
    Vec3f *out;
    RouteCurvePoint *point;
    RouteKeyframe *record;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 total;
    f32 t;
    f32 step;
    f32 sample;
    f32 fraction;
    f32 rotation_step;
    f32 scale_step;
    s32 count;
    f32 *lengths;
    s32 i;
    s32 segments;

    if (source->record_count != path->count || (count = source->count) < 3 || path->count < 3) {
        return 0;
    }

    control_count = smooth != 0 ? count + (count - 2) * 2 : count;
    control = arena_allocate_tracked(control_count * sizeof(Vec3f) + count * sizeof(f32));
    if (control == 0) {
        return 0;
    }

    out = control + 1;
    lengths = (f32 *)(control + control_count);
    control[0].x = source->points[0].position.x;
    control[0].y = source->points[0].position.y;
    control[0].z = source->points[0].position.z;
    dx = source->points[1].position.x - source->points[0].position.x;
    dy = source->points[1].position.y - source->points[0].position.y;
    dz = source->points[1].position.z - source->points[0].position.z;
    total = *lengths = math_signed_sqrt(dx * dx + dy * dy + dz * dz);
    point = &source->points[1];
    i = count - 2;
    lengths++;
    if (smooth != 0) {
        do {
            out[0].x = point->position.x - dx * 0.25f;
            out[0].y = point->position.y - dy * 0.25f;
            out[0].z = point->position.z - dz * 0.25f;
            out[1].x = point->position.x;
            out[1].y = point->position.y;
            out[1].z = point->position.z;
            dx = point[1].position.x - point->position.x;
            dy = point[1].position.y - point->position.y;
            dz = point[1].position.z - point->position.z;
            *lengths = math_signed_sqrt(dx * dx + dy * dy + dz * dz);
            total += *lengths;
            lengths++;
            out[2].x = point->position.x + dx * 0.25f;
            out[2].y = point->position.y + dy * 0.25f;
            out[2].z = point->position.z + dz * 0.25f;
            point++;
            out += 3;
        } while (--i > 0);
    } else {
        do {
            out->x = point->position.x;
            out->y = point->position.y;
            out->z = point->position.z;
            out++;
            dx = point[1].position.x - point->position.x;
            dy = point[1].position.y - point->position.y;
            dz = point[1].position.z - point->position.z;
            *lengths = math_signed_sqrt(dx * dx + dy * dy + dz * dz);
            point++;
            total += *lengths;
            lengths++;
        } while (--i > 0);
    }
    out->x = point->position.x;
    out->y = point->position.y;
    out->z = point->position.z;

    progress = 0.0f;
    record = path->records;
    record->position.x = source->points[0].position.x;
    record->position.y = source->points[0].position.y;
    record->position.z = source->points[0].position.z;
    record->rotation_step.z = progress;
    record->rotation_step.y = progress;
    record->rotation_step.x = progress;
    record->scale = zero;
    record->scale_step = zero;
    record++;
    segments = path->count - 1;
    step = 1.0f / (f32)segments;
    i = segments - 1;
    last = source->points;
    last += source->count - 1;
    curve.count = &control_count;
    t = step;
    do {
        curve_bezier_any_degree(control, &record->position, &curve, t);
        record->position_step.z = progress;
        record->position_step.y = progress;
        record->position_step.x = progress;
        t += step;
        record->rotation_step.z = progress;
        record->rotation_step.y = progress;
        record->rotation_step.x = progress;
        record->scale = zero;
        record->scale_step = zero;
        record++;
    } while (--i > 0);
    record->position.x = last->position.x;
    record->position.y = last->position.y;
    record->position.z = last->position.z;
    record->rotation_step.z = progress;
    record->rotation_step.y = progress;
    record->rotation_step.x = progress;
    record->scale = zero;
    record->scale_step = zero;

    sample = step;
    point = &source->points[0];
    lengths = (f32 *)(control + control_count);
    control_count = source->count - 1;
    record = path->records;
    count = path->count - 2;
    record->rotation.x = record->rotation.y = record->rotation.z = source->points[0].rotation;
    record->scale.x = source->points[0].scale;
    do {
        fraction = *lengths;
        fraction /= total;
        progress += fraction;
        point++;
        lengths++;
        if (sample <= progress) {
            fraction /= step;
            rotation_step = (point->rotation - record->rotation.x) / fraction;
            scale_step = (point->scale - record->scale.x) / fraction;
            do {
                sample += step;
                record[1].rotation.x = record[1].rotation.y = record[1].rotation.z = record->rotation.x + rotation_step;
                record[1].scale.x = record->scale.x + scale_step;
                record++;
                count--;
            } while (sample <= progress && count > 0);
        }
    } while (--control_count > 0);
    record[1].rotation.x = record[1].rotation.y = record[1].rotation.z = point->rotation;
    record[1].scale.x = point->scale;
    arena_free_list0_clone(control);
    return 1;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801DF450: build a route path from a curve record --- */

/*
 * Departure from the decomp: the path is a host object, {records; count} followed by its 0x50-byte keyframes,
 * as route_path_build_from_curve and its readers declare it with a host pointer; retail's 8-byte
 * header and records at +8 put the host's count over the first keyframe, so the path
 * read its count from a float and wrote past the block. The header takes its host
 * size and the keyframes follow it.
 * Retail writes one keyframe past the path: route_path_build_from_curve's rotation pass enters its
 * inner loop once more when the sample point reaches 1.0 after the last keyframe's
 * count is spent (both sums are exactly 1.0 in single precision for the opening's
 * four-point curves), then stores the end values one keyframe further. The block
 * gets a spare keyframe, which takes that store and is never read.
 * Port rule: preserve retail ABI and data assumptions;
 * "Retail bugs the port must handle".
 *
 * For a curve of at least three points and keyframes, allocates the path and builds
 * its keyframes (route_path_build_from_curve, smoothing by `smooth`); frees it and returns 0 when that
 * fails.
 */

EffectResource *route_path_build_from_curve_record(EffectRecord *record, s32 smooth) {
    EffectResource *resource;
    s16 kind;

    kind = record->kind;
    if (kind < 3 || record->count < 3) {
        return 0;
    }

    resource = arena_allocate_tracked((kind + 1) * 0x50 + (s32)sizeof(EffectResource));
    if (resource == 0) {
        return 0;
    }

    resource->payload = resource + 1;
    resource->kind = kind;
    if (route_path_build_from_curve(resource, record, smooth) == 0) {
        arena_free_list0_clone(resource);
        resource = 0;
    }

    return resource;
}
