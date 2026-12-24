/*
 * glow_headings: an object's glow colour and scale, and heading arithmetic..
 */

#include "vec3f.h"
typedef signed char s8;
typedef unsigned char u8;
typedef unsigned int u32;
typedef int s32;
typedef float f32;
typedef signed short s16;
typedef unsigned short u16;
typedef double f64;

typedef struct AdapterState {
    unsigned char pad[0x34];
    unsigned int handle;
    float value;
} AdapterState;

typedef struct BattleRumbleRefreshAvailabilityState {
    u8 pad_000[0x6C];
    u32 flags;
    u8 pad_070[0xF8];
    u32 resource;
    u8 active;
    u8 record_value;
    u8 adjustment;
    u8 minimum;
    u8 maximum;
} BattleRumbleRefreshAvailabilityState;

typedef struct {
    f32 x;
    f32 z;
} PointInTriangleXzPoint;

typedef struct {
    PointInTriangleXzPoint start;
    PointInTriangleXzPoint end;
    f32 slope;
    f32 offset;
} PointInTriangleXzEdge;

_Static_assert(__builtin_offsetof(AdapterState, value) == 0x38, "the scale stays at retail +0x38");

extern BattleRumbleRefreshAvailabilityState battle_state;

extern void battle_object_rotate_about_pivot(Vec3f *input, Vec3f *output, void *object);
extern void battle_vector_copy(Vec3f *src, Vec3f *dst);
extern f32 battle_distance_3d(f32 *from, f32 *to);
extern void direction_angles_from_a_to_b(void *angles_out, Vec3f *point_a, Vec3f *point_b);
extern void fog_set_linear(unsigned int handle, float value);
extern void rumble_apply_packet(u32 channel, void *input);
extern int rumble_channel_available(int index);
extern void *arena_allocate_tracked(int size);
extern int game_rand(void);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern f32 angle_cosine_16bit(s32 angle);
extern f32 angle_sine_16bit(s32 angle);
extern void render_matrix_transform_point(s32 matrix, Vec3f *input, Vec3f *output);
extern void render_matrix_rotate_x(s32, s32);
extern void render_matrix_rotate_zyx(int matrix, u32 x, u32 y, u32 z);
extern void render_matrix_rotate_y(s32 matrix, s32 angle);
extern void render_matrix_rotate_z(s32 matrix, s32 angle);
extern void render_matrix_copy(int destination, void *source);
extern void render_matrix_set_identity(s32 matrix);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void *memset(void *dest, int value, unsigned int count);

void battle_random_camera_angle(float* value);
void battle_object_submit_glow(AdapterState* state);
void battle_rumble_packet_set(const u8* input);
void battle_rumble_refresh_availability(void);
int battle_rumble_packet_flush(void);
void battle_spread_to_xz_direction(f32 *out, f32 value);
s32 point_in_triangle_xz(const Vec3f *a, const Vec3f *b, const Vec3f *c, const Vec3f *point);
void battle_camera_offset_rotated_by_distance(Vec3f *output, Vec3f *from, Vec3f *to, f32 unused, f32 angle, f32 scale);
s16 bit_array_set_clear_test(int bit_wide, u32 *bits, int mode_wide);
void battle_vector_subtract(float *left, float *right, float *difference);
void battle_string_strip_extension(s8 *str);
int battle_headings_to_common_range(f32 *lhs, f32 *rhs);
int float_step_toward_limit(f32 *current, f32 limit, f32 delta);
f32 u16_scale_to_float_wrapped(int value_wide);
int vec3_step_toward_target(Vec3f *current, Vec3f *target, Vec3f *delta);
int vec3_step_xz_toward_targets(Vec3f *current, Vec3f *delta, f32 target_x, f32 target_z);
void vec3_scaled_gap_reduce(Vec3f *from, Vec3f *to, Vec3f *gap_out);
void battle_vector_copy_words(u32 *src, u32 *dst);
void battle_point_transform_optional(Vec3f *source, Vec3f *destination, void *matrix);
void battle_point_rotate_degrees(Vec3f *source, Vec3f *destination, u32 *rotation);
void point_rotate_about_pivot_by_angles(Vec3f *point, Vec3f *pivot, Vec3f *rotation, Vec3f *position_out, void *second_out);
void battle_camera_project_distance_signed(Vec3f *output, Vec3f *from, Vec3f *to, f32 scale, f32 angle);
void battle_camera_offset_with_z_and_rotation(Vec3f *output, Vec3f *from, Vec3f *to, f32 angle_x, f32 angle_z, f32 offset_z);
void battle_camera_offset_from_two_points(Vec3f *output, Vec3f *low, Vec3f *high, f32 angle_x, f32 angle_z);
void vector_z_rotate_by_mode(Vec3f *value, int mode_wide, f32 x, f32 z, f32 y);
void vector_yz_rotate_then_apply_rotation(Vec3f *output, u32 *rotation, f32 angle, f32 z, f32 y);
void battle_vec3_copy(float *src, float *dst);
int arena_allocate_filled(void * *out, int size, int value_wide);

/* --- 0x800608C8: random camera angle --- */

void battle_random_camera_angle(float* value) {
    *value = 70.0f * (float)(game_rand() % 6);

    if (0.0f == *value) {
        *value = 45.0f;
    }
}

/* --- 0x80060950: submit an object's glow colour and scale --- */

/*
 * Departure from the decomp: the colour at +0x34 is a packed u32 and the scale a float at +0x38
 * (fog_set_linear takes them so); the decomp's view declared the colour as a pointer,
 * which on the host reads 8 bytes at +0x38 and the scale at +0x40. The callers pass
 * battle model references and stage extras, which keep their retail offsets
 * (battle_object.h).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0010.
 *
 * Submits the stored packed colour (+0x34) and scale (+0x38) through fog_set_linear.
 */

/*
 * Submit the stored packed colour (+0x34) and scale (+0x38) through
 * fog_set_linear.
 */
void battle_object_submit_glow(AdapterState* state) {
    fog_set_linear(state->handle, state->value);
}

/* --- 0x8006097C: store a rumble packet for the end of the frame --- */

/*
 * battle_rumble_packet_set: store a rumble packet for the end of the frame.
 *
 * Game: sets the active byte, copies the second byte, adds the third clamped to -7..7, clamps the
 *   fourth and marks the update pending (battle_state +0x16C, flag in +0x6C).
 * In: the five-byte record.
 * Out: none.
 * Side effects: writes battle_state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void battle_rumble_packet_set(const u8* input) {
    u8 adjustment;

    ((u8 *)&battle_state)[0x16C] = 1;
    ((u8 *)&battle_state)[0x16D] = input[1];
    adjustment = ((u8 *)&battle_state)[0x16E] + input[2];
    ((u8 *)&battle_state)[0x16E] = adjustment;

    if ((s8)adjustment < -7) {
        *(s8*)&((u8 *)&battle_state)[0x16E] = -7;
    } else if ((s8)adjustment > 7) {
        ((u8 *)&battle_state)[0x16E] = 7;
    }

    ((u8 *)&battle_state)[0x16F] = input[3];
    if (((u8 *)&battle_state)[0x16F] < 15) {
        ((u8 *)&battle_state)[0x16F] = 15;
    } else if (((u8 *)&battle_state)[0x16F] > 59) {
        ((u8 *)&battle_state)[0x16F] = 59;
    }

    ((u8 *)&battle_state)[0x170] = input[4];
    if (((u8 *)&battle_state)[0x170] < 1) {
        ((u8 *)&battle_state)[0x170] = 1;
    }
    if (((u8 *)&battle_state)[0x170] > 255) {
        ((u8 *)&battle_state)[0x170] = 255;
    }

    *(u32*)&((u8 *)&battle_state)[0x6C] =
        *(u32*)&((u8 *)&battle_state)[0x6C] | 0x00200000;
}

/* --- 0x80060A54: refresh whether rumble is available --- */

/*
 * battle_rumble_refresh_availability: refresh whether rumble is available.
 *
 * Game: sets flag 0x100000 of battle_state and clears the resource word when channel 0 can rumble,
 *   else clears the flag.
 * In: none.
 * Out: none.
 * Side effects: writes battle_state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void battle_rumble_refresh_availability(void) {
    if (rumble_channel_available(0)) {
        battle_state.flags |= 0x100000;
        battle_state.resource = 0;
    } else {
        battle_state.flags &= ~0x100000;
    }
}

/* --- 0x80060AB4: flush the deferred rumble packet --- */

/*
 * End of the callback-task queue dispatch: apply the deferred
 * rumble packet (rumble_apply_packet) when flags 0x200000 and 0x100000 are
 * both set, then clear the packet's rumble level byte. Always returns 1.
 */
/*
 * battle_rumble_packet_flush: flush the deferred rumble packet.
 *
 * Game: the last step of the callback queue: applies the stored packet when flags 0x200000 and
 *   0x100000 are set, and clears the level byte.
 * In: none.
 * Out: 1.
 * Side effects: writes battle_state; drives the rumble motor.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
int battle_rumble_packet_flush(void) {
    u8 *base = ((u8 *)&battle_state);
    u32 flags = *(u32 *)(base + 0x6C);

    if ((flags & 0x200000) && (flags & 0x100000)) {
        rumble_apply_packet(*(u32 *)(base + 0x168), base + 0x16C);
        *(u32 *)(base + 0x6C) &= ~0x200000;
    }

    ((u8 *)&battle_state)[0x16E] = 0;
    return 1;
}

/* --- 0x80060B20: convert a spread value (clamped to <= 180) into an XZ direction --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * Convert a spread value (clamped to <= 180) into an XZ direction:
 * angle = 90 - value / 2 degrees, out[0] = cos, out[2] = sin.
 * out[1] is untouched.
 */
void battle_spread_to_xz_direction(f32 *out, f32 value) {
    s32 angle;

    if (value > 180.0f) {
        value = 180.0f;
    }

    /* 182.04445 * (90 - 0.5 * value): degrees to binary angle. */
    angle = (s32)(182.04445f * (90.0f - (0.5f * value)));

    out[0] = angle_cosine_16bit(angle);
    out[2] = angle_sine_16bit(angle);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80060B98: test whether a point lies in a triangle on the XZ plane --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

static inline void point_in_triangle_xz_edge(PointInTriangleXzEdge *edge, const Vec3f *a, const Vec3f *b)
{
    PointInTriangleXzPoint swap;

    edge->start.x = a->x;
    edge->start.z = a->z;
    edge->end.x = b->x;
    edge->end.z = b->z;
    if (a->x > b->x) {
        swap = edge->start;
        edge->start = edge->end;
        edge->end = swap;
    }
    edge->slope = (edge->start.z - edge->end.z) / (edge->start.x - edge->end.x);
    edge->offset = edge->start.z - edge->slope * edge->start.x;
}

static inline f32 point_in_triangle_xz_height(const PointInTriangleXzEdge *edges, int index_wide, f32 x)
{ s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    return x * edges[index].slope + edges[index].offset;
}

/*
 * point_in_triangle_xz: test whether a point lies in a triangle on the XZ plane.
 *
 * Game: builds the three edges and compares the point's z with the two edges that span its x.
 * In: point, a, b, c.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 point_in_triangle_xz(const Vec3f *a, const Vec3f *b, const Vec3f *c, const Vec3f *point)
{
    PointInTriangleXzEdge edges[3];
    PointInTriangleXzEdge *edge;
    s8 i;
    s8 first;
    s8 second;
    f32 upper;
    f32 lower;

    first = -1;
    second = -1;
    point_in_triangle_xz_edge(&edges[0], a, b);
    point_in_triangle_xz_edge(&edges[1], b, c);
    point_in_triangle_xz_edge(&edges[2], c, a);
    edge = edges;
    for (i = 0; i < 3; edge++, i++) {
        if (point->x >= edge->start.x && point->x < edge->end.x) {
            if (first < 0) {
                first = i;
            } else {
                second = i;
                break;
            }
        }
    }
    if (second < 0) {
        return 0;
    }
    lower = point_in_triangle_xz_height(edges, first, point->x);
    upper = point_in_triangle_xz_height(edges, second, point->x);
    if (lower < upper) {
        if (point->z >= lower && point->z < upper) {
            return 1;
        }
    } else {
        if (point->z < lower && point->z >= upper) {
            return 1;
        }
    }
    return 0;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80060DFC: rotate a basis by distance and heading and add the movement delta --- */

/*
 * battle_camera_offset_rotated_by_distance: rotate a basis by distance and heading and add the movement delta.
 *
 * Game: measures the distance of the two input vectors, takes their heading (direction_angles_from_a_to_b),
 *   transforms a Z basis and adds the interpolated delta.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_camera_offset_rotated_by_distance(Vec3f *output, Vec3f *from, Vec3f *to,
                 f32 unused, f32 angle, f32 scale) {
    Vec3f input;
    Vec3f result;
    Vec3f transformed;
    Vec3f delta;
    Vec3f angles;
    f32 distance;
    f32 scaled_distance;

    distance = battle_distance_3d((f32 *)from, (f32 *)to);
    scaled_distance = distance * 0.5f;

    direction_angles_from_a_to_b(&angles, from, to);

    input.z = scaled_distance;
    input.x = 0.0f;
    input.y = 0.0f;

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);
    render_matrix_rotate_y(0, (s32)(182.04445f * angle));
    render_matrix_transform_point(0, &input, &transformed);
    render_matrix_pop();

    transformed.x *= scale;

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);
    render_matrix_rotate_y(0, *(u32 *)&angles.y);
    render_matrix_transform_point(0, &transformed, &result);
    render_matrix_pop();

    vec3_scaled_gap_reduce(from, to, &delta);
    output->x = result.x + delta.x;
    output->y = result.y + delta.y;
    output->z = result.z + delta.z;
}

/* --- 0x80060F6C: set, clear or test a bit in a word array --- */

/*
 * bit_array_set_clear_test: set, clear or test a bit in a word array.
 *
 * Game: mode 0 sets, 1 clears, 2 returns whether it is set; other results are 1.
 * In: bit, words, mode.
 * Out: as above.
 * Side effects: may write the array.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s16 bit_array_set_clear_test(int bit_wide, u32 *bits, int mode_wide)
{ s16 bit = (s16)bit_wide; s16 mode = (s16)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 word;
    s16 position;
    u32 mask;

    word = bit / 32;
    position = bit % 32;
    mask = 1 << position;
    switch (mode) {
    case 0:
        bits[word] |= mask;
        break;
    case 1:
        bits[word] &= ~(1 << position);
        break;
    case 2:
        return (bits[word] & mask) != 0;
    }
    return 1;
}

/* --- 0x80061014: out = b - a for three floats --- */

/* out = b - a for three floats. */
void battle_vector_subtract(float *left, float *right, float *difference) {
    difference[0] = right[0] - left[0];
    difference[1] = right[1] - left[1];
    difference[2] = right[2] - left[2];
}

/* --- 0x80061048: terminate the string at its first '.' (strip the extension) --- */

/* Terminate the string at its first '.' (strip the extension). */
void battle_string_strip_extension(s8 *str) {
    s8 c;
    s8 i = 0;

    while ((c = str[i]) != 0) {
        if (c == '.') {
            str[i] = 0;
            return;
        }
        i++;
    }
}

/* --- 0x80061080: bring two headings (degrees) into a common range --- */

/*
 * Bring two headings (degrees) into a common range: when they are more
 * than 180 apart, rewrite values above 180 in place as value - 360.
 * The only caller ignores the return value.
 */
int battle_headings_to_common_range(f32 *lhs, f32 *rhs) {
    f32 rhs_value = rhs[0];
    f32 lhs_value = lhs[0];
    f32 delta = rhs_value - lhs_value;

    if (delta < 0.0f) {
        /* -1.0: absolute difference. */
        delta *= -1.0f;
    }

    if (delta > 180.0f) {
        if (lhs_value > 180.0f) {
            /* value - 360. */
            lhs[0] = -(360.0f - lhs_value);
        }

        rhs_value = rhs[0];
        if (rhs_value > 180.0f) {
            rhs[0] = -(360.0f - rhs_value);
        }

        if (rhs[0] > lhs[0]) {
            return 1;
        }
        return 0;
    }

    return rhs_value < lhs_value;
}

/* --- 0x80061114: step a float toward a limit --- */

/*
 * float_step_toward_limit: step a float toward a limit.
 *
 * Game: adds the delta, clamps at the limit and reports when it is reached or crossed.
 * In: value pointer, delta, limit.
 * Out: 1 when reached.
 * Side effects: writes the value.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int float_step_toward_limit(f32 *current, f32 limit, f32 delta) {
    *current += delta;

    if (delta > 0.0f) {
        if (*current >= limit) {
            *current = limit;
            return 1;
        }
    } else {
        if (*current <= limit) {
            *current = limit;
            return 1;
        }
    }

    return 0;
}

/* --- 0x8006116C: scale a 16-bit value to a float, wrapping negatives --- */

/*
 * u16_scale_to_float_wrapped: scale a 16-bit value to a float, wrapping negatives.
 *
 * Game: multiplies and divides by the shared constants, rounds to single precision and adds the
 *   correction when negative.
 * In: the value.
 * Out: the float.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
f32 u16_scale_to_float_wrapped(int value_wide) { u16 value = (u16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    int integer = value;
    f32 result = (f32)((360.0 * (f64)integer) / 65536.0);

    if (result < 0.0f) {
        result = 360.0f + result;
    }

    return result;
}

/* --- 0x800611C0: step a vector toward a target --- */

/*
 * vec3_step_toward_target: step a vector toward a target.
 *
 * Game: moves each component by its delta with sign clamping and reports when all match.
 * In: as the decompiled source.
 * Out: 1 when reached.
 * Side effects: writes the vector.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int vec3_step_toward_target(Vec3f *current, Vec3f *target, Vec3f *delta) {
    Vec3f limit;
    int matched = 0;
    int i;

    if (delta->x == 0.0f) {
        current->x = target->x;
    }
    if (delta->y == 0.0f) {
        current->y = target->y;
    }
    if (delta->z == 0.0f) {
        current->z = target->z;
    }

    if (current->x == target->x && current->z == target->z && current->y == target->y) {
        return 1;
    }

    battle_vector_copy(target, &limit);

    {
        f32 *delta_it = (f32 *)(delta + 1);
        f32 *current_it = (f32 *)(current + 1);
        f32 *limit_it = (f32 *)(&limit + 1);

        for (i = 0; i < 3; i++) {
            f32 value;

            limit_it--;
            value = *(current_it - 1) + *(delta_it - 1);
            *--current_it = value;

            if (*--delta_it > 0.0f) {
                if (*current_it >= *limit_it) {
                    *current_it = *limit_it;
                }
            } else {
                if (*current_it <= *limit_it) {
                    *current_it = *limit_it;
                }
            }
        }
    }

    if (current->x == target->x && current->z == target->z && current->y == target->y) {
        matched = 1;
    }

    return matched;
}

/* --- 0x80061340: step a vector's X and Z toward targets --- */

/*
 * vec3_step_xz_toward_targets: step a vector's X and Z toward targets.
 *
 * Game: as vec3_step_toward_target for X and Z only.
 * In: as the decompiled source.
 * Out: 1 when reached.
 * Side effects: writes the vector.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int vec3_step_xz_toward_targets(Vec3f *current, Vec3f *delta, f32 target_x, f32 target_z) {
    Vec3f limit;
    f32 *delta_it;
    f32 *current_it;
    f32 *limit_it;
    int i;
    int j;
    u8 matched = 0;

    if (delta->x == 0.0f) {
        current->x = target_x;
    }
    if (delta->z == 0.0f) {
        current->z = target_z;
    }

    if (current->x == target_x && current->z == target_z) {
        return 1;
    }

    limit.x = target_x;
    limit.y = 0.0f;
    limit.z = target_z;

    delta_it = (f32 *)(delta + 1);
    current_it = (f32 *)(current + 1);
    limit_it = (f32 *)(&limit + 1);

    i = 3;
    for (j = 0; j < 3; j++) {
        f32 value;

        i--;
        delta_it--;
        current_it--;
        limit_it--;

        if (i == 1) {
            continue;
        }

        value = *current_it + *delta_it;
        *current_it = value;

        if (*delta_it > 0.0f) {
            if (*current_it >= *limit_it) {
                *current_it = *limit_it;
            }
        } else {
            if (*current_it <= *limit_it) {
                *current_it = *limit_it;
            }
        }
    }

    if (current->x == target_x && current->z == target_z) {
        matched = 1;
    }

    return matched;
}

/* --- 0x80061450: reduce each component by a scaled gap --- */

/*
 * vec3_scaled_gap_reduce: reduce each component by a scaled gap.
 *
 * Game: for X, Y and Z computes abs((target - current) * the shared factor) and subtracts it from
 *   the greater input.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void vec3_scaled_gap_reduce(Vec3f *from, Vec3f *to, Vec3f *gap_out) {
    f32 current_x;
    f32 target_x;
    f32 difference_x;
    f32 amount_x;
    f32 current_y;
    f32 target_y;
    f32 difference_y;
    f32 amount_y;
    f32 current_z;
    f32 target_z;
    f32 difference_z;
    f32 amount_z;

    target_x = to->x;
    current_x = from->x;
    difference_x = target_x - current_x;
    amount_x = __fabs(difference_x * 0.5f);
    if (target_x > current_x) {
        gap_out->x = target_x - amount_x;
    } else {
        gap_out->x = current_x - amount_x;
    }

    target_y = to->y;
    current_y = from->y;
    difference_y = target_y - current_y;
    amount_y = __fabs(difference_y * 0.5f);
    if (target_y > current_y) {
        gap_out->y = target_y - amount_y;
    } else {
        gap_out->y = current_y - amount_y;
    }

    target_z = to->z;
    current_z = from->z;
    difference_z = target_z - current_z;
    amount_z = __fabs(difference_z * 0.5f);
    if (target_z > current_z) {
        gap_out->z = target_z - amount_z;
    } else {
        gap_out->z = current_z - amount_z;
    }
}

/* --- 0x800614FC: copy a 12-byte vector as three 32-bit words --- */

/* Copy a 12-byte vector as three 32-bit words. */
void battle_vector_copy_words(u32 *src, u32 *dst) {
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
}

/* --- 0x80061518: transform a point by an optional matrix --- */

/*
 * Transform a point by an optional matrix: a null matrix copies the
 * point; otherwise load the matrix as the current matrix and multiply.
 */
void battle_point_transform_optional(Vec3f *source, Vec3f *destination, void *matrix) {
    Vec3f input;
    Vec3f output;

    if (matrix == 0) {
        battle_vector_copy(source, destination);
    } else {
        input.x = source->x;
        input.y = source->y;
        input.z = source->z;

        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        /* Load matrix into the current matrix. */
        render_matrix_copy(0, matrix);
        render_matrix_transform_point(0, &input, &output);
        render_matrix_pop();

        destination->x = output.x;
        destination->y = output.y;
        destination->z = output.z;
    }
}

/* --- 0x800615B4: rotate a point by the integer-degree angles rotation[0..2] --- */

/*
 * Rotate a point by the integer-degree angles rotation[0..2]: identity,
 * then Z, Y and X rotations (render_matrix_rotate_zyx), then multiply.
 */
void battle_point_rotate_degrees(Vec3f *source, Vec3f *destination, u32 *rotation) {
    Vec3f input;
    Vec3f output;

    input.x = source->x;
    input.y = source->y;
    input.z = source->z;

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);
    render_matrix_rotate_zyx(0, rotation[0], rotation[1], rotation[2]);
    render_matrix_transform_point(0, &input, &output);
    render_matrix_pop();

    destination->x = output.x;
    destination->y = output.y;
    destination->z = output.z;
}

/* --- 0x80061654: rotate a point about a pivot by three angles --- */

/*
 * point_rotate_about_pivot_by_angles: rotate a point about a pivot by three angles.
 *
 * Game: takes origin - pivot, rotates through the matrix stack, adds the pivot and optionally
 *   derives a second result.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the outputs.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void point_rotate_about_pivot_by_angles(Vec3f *point, Vec3f *pivot, Vec3f *rotation, Vec3f *position_out, void *second_out) {
    Vec3f delta;
    Vec3f output;
    Vec3f input;
    f32 dz;
    f32 dy;
    f32 dx;
    s32 angle_x;
    s32 angle_y;
    s32 angle_z;

    dx = point->x - pivot->x;
    delta.x = dx;
    dy = point->y - pivot->y;
    delta.y = dy;
    dz = point->z - pivot->z;
    delta.z = dz;

    angle_x = (s32)(182.04445f * rotation->x);
    angle_y = (s32)(182.04445f * rotation->y);
    angle_z = (s32)(182.04445f * rotation->z);

    input.x = dx;
    input.y = dy;
    input.z = dz;

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);
    render_matrix_rotate_zyx(0, angle_x, angle_y, angle_z);
    render_matrix_transform_point(0, &input, &output);
    render_matrix_pop();

    position_out->x = output.x;
    position_out->y = output.y;
    position_out->z = output.z;

    position_out->x += pivot->x;
    position_out->y += pivot->y;
    position_out->z += pivot->z;

    if (second_out != 0) {
        battle_vector_copy(position_out, &delta);
        battle_object_rotate_about_pivot(&delta, position_out, second_out);
    }
}

/* --- 0x800617A8: project the distance of two points along Z, signed by height order --- */

/*
 * battle_camera_project_distance_signed: project the distance of two points along Z, signed by height order.
 *
 * Game: scales the distance, rotates (0, 0, ±d) by the converted angle and returns the vector.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_camera_project_distance_signed(Vec3f *output, Vec3f *from, Vec3f *to,
                 f32 scale, f32 angle) {
    Vec3f input;
    Vec3f result;
    Vec3f angles;
    f32 distance;
    f32 scaled_distance;
    distance = battle_distance_3d((f32 *)from, (f32 *)to);
    scaled_distance = distance * 0.5f;
    input.x = 0.0f;
    input.y = 0.0f;
    if (from->z > to->z) {
        input.z = scaled_distance;
        direction_angles_from_a_to_b(&angles, from, to);
    } else {
        input.z = -scaled_distance;
        direction_angles_from_a_to_b(&angles, to, from);
    }
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);
    render_matrix_rotate_y(0, (s32)(182.04445f * angle));
    render_matrix_transform_point(0, &input, &result);
    render_matrix_pop();
    result.x *= scale;
    result.y = result.x;
    result.x = 0.0f;
    if (result.y < 0.0f) {
        result.y *= -1.0f;
    }
    output->x = result.x;
    output->y = result.y;
    output->z = result.z;
}

/* --- 0x800618FC: build a camera offset from distance, a Z offset and a rotation --- */

/*
 * battle_camera_offset_with_z_and_rotation: build a camera offset from distance, a Z offset and a rotation.
 *
 * Game: as battle_camera_offset_rotated_by_distance with the Z offset added and the caller's converted rotation applied first.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_camera_offset_with_z_and_rotation(Vec3f *output, Vec3f *from, Vec3f *to,
                 f32 angle_x, f32 angle_z, f32 offset_z) {
    Vec3f input;
    Vec3f result;
    Vec3f transformed;
    Vec3f rotated;
    Vec3f delta;
    Vec3f angles;
    f32 distance;

    distance = battle_distance_3d((f32 *)from, (f32 *)to);
    distance *= 0.5f;
    distance += offset_z;

    direction_angles_from_a_to_b(&angles, from, to);

    input.z = distance;
    input.x = 0.0f;
    input.y = 0.0f;

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);
    render_matrix_rotate_y(0, (s32)(182.04445f * angle_z));
    render_matrix_transform_point(0, &input, &transformed);
    render_matrix_pop();

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);
    render_matrix_rotate_z(0, (s32)(182.04445f * angle_x));
    render_matrix_transform_point(0, &transformed, &rotated);
    render_matrix_pop();

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);
    render_matrix_rotate_y(0, *(u32 *)&angles.y);
    render_matrix_transform_point(0, &rotated, &result);
    render_matrix_pop();

    vec3_scaled_gap_reduce(from, to, &delta);
    output->x = result.x + delta.x;
    output->y = result.y + delta.y;
    output->z = result.z + delta.z;
}

/* --- 0x80061ABC: camera offset from two points through a yaw and pitch --- */

/*
 * battle_camera_offset_from_two_points: camera offset from two points through a yaw and pitch.
 *
 * Game: puts half their distance on local Z (negative when the first is not the higher), rotates
 *   by the given angles and then by the pair's heading.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void battle_camera_offset_from_two_points(Vec3f *output, Vec3f *low, Vec3f *high,
                 f32 angle_x, f32 angle_z) {
    Vec3f input;
    Vec3f result;
    Vec3f transformed;
    Vec3f delta;
    Vec3f angles;
    f32 distance;
    f32 scaled_distance;

    distance = battle_distance_3d((f32 *)low, (f32 *)high);
    scaled_distance = distance * 0.5f;

    input.x = 0.0f;
    input.y = 0.0f;
    if (low->z > high->z) {
        input.z = scaled_distance;
        direction_angles_from_a_to_b(&angles, low, high);
    } else {
        input.z = -scaled_distance;
        direction_angles_from_a_to_b(&angles, high, low);
    }

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);
    render_matrix_rotate_y(0, (s32)(182.04445f * angle_z));
    render_matrix_rotate_z(0, (s32)(182.04445f * angle_x));
    render_matrix_transform_point(0, &input, &transformed);
    render_matrix_pop();

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);
    render_matrix_rotate_x(0, *(u32 *)&angles.x);
    render_matrix_rotate_y(0, *(u32 *)&angles.y);
    render_matrix_transform_point(0, &transformed, &result);
    render_matrix_pop();

    vec3_scaled_gap_reduce(low, high, &delta);
    if (output->y < 0.0f) output->y *= -1.0f;
    output->x = result.x + delta.x;
    output->y = result.y + delta.y;
    output->z = result.z + delta.z;
}

/* --- 0x80061C80: rotate a Z-axis vector in one of three rotation orders --- */

/*
 * vector_z_rotate_by_mode: rotate a Z-axis vector in one of three rotation orders.
 *
 * Game: builds (0, 0, f) and applies the converted X and Z angles in the order mode 0, 1 or 2
 *   selects.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void vector_z_rotate_by_mode(Vec3f *value, int mode_wide, f32 x, f32 z, f32 y) { s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    Vec3f input;
    Vec3f temp;
    Vec3f output;

    input.x = 0.0f;
    input.y = 0.0f;
    input.z = y;

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);

    switch (mode) {
    case 1:
        render_matrix_rotate_z(0, (s32)(182.04445f * x));
        render_matrix_rotate_y(0, (s32)(182.04445f * z));
        render_matrix_transform_point(0, &input, &temp);
        break;
    case 0:
        render_matrix_rotate_x(0, (s32)(182.04445f * x));
        render_matrix_rotate_y(0, (s32)(182.04445f * z));
        render_matrix_transform_point(0, &input, &temp);
        break;
    case 2:
        render_matrix_rotate_y(0, (s32)(182.04445f * z));
        render_matrix_transform_point(0, &input, &output);
        render_matrix_rotate_x(0, (s32)(182.04445f * x));
        render_matrix_transform_point(0, &output, &temp);
        break;
    }

    render_matrix_pop();

    value->x = temp.x;
    value->y = temp.y;
    value->z = temp.z;
}

/* --- 0x80061E34: rotate a constructed vector by one angle, then by a three-word rotation --- */

/*
 * vector_yz_rotate_then_apply_rotation: rotate a constructed vector by one angle, then by a three-word rotation.
 *
 * Game: builds (0, f3, f2), rotates by the converted f1 and applies the caller's rotation.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void vector_yz_rotate_then_apply_rotation(Vec3f *output, u32 *rotation, f32 angle, f32 z, f32 y) {
    Vec3f input;
    Vec3f transformed;

    input.x = 0.0f;
    input.y = y;
    input.z = z;

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);
    render_matrix_rotate_y(0, (s32)(182.04445f * angle));
    render_matrix_transform_point(0, &input, &transformed);
    render_matrix_pop();

    input.x = transformed.x;
    input.y = transformed.y;
    input.z = transformed.z;

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);
    render_matrix_rotate_zyx(0, rotation[0], rotation[1], rotation[2]);
    render_matrix_transform_point(0, &input, &transformed);
    render_matrix_pop();

    output->x = transformed.x;
    output->y = transformed.y;
    output->z = transformed.z;
}

/* --- 0x80061F3C: copy a Vec3 as three floats --- */

/* Copy a Vec3 as three floats. */
void battle_vec3_copy(float *src, float *dst) {
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
}

/* --- 0x80061F58: allocate tracked memory and fill it --- */

/*
 * arena_allocate_filled: allocate tracked memory and fill it.
 *
 * Game: allocates size bytes, spins forever on null or a misaligned pointer, and fills with the
 *   byte.
 * In: output pointer, size, byte.
 * Out: as the decompiled source.
 * Side effects: allocates.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int arena_allocate_filled(void * *out, int size, int value_wide) { u8 value = (u8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    void *ptr = arena_allocate_tracked(size);
    *out = ptr;
    ptr = *out;

    while (ptr == 0) {
    }

    while (((u32)(__UINTPTR_TYPE__)ptr & 0x1F) != 0) {
    }

    memset(ptr, value, size);
    return 1;
}
