/*
 * scene_light: the scene's twelve light records and the stack of saved sets.
 *
 * scene_lights holds twelve 0x28-byte records (type, active, a position or
 * direction, a pair of ranges, a colour). Records 0 and 1 are point lights of the
 * two model renderers, 2 and 7 their ambient colours, 3 and 8 their directional
 * light, 4 to 6 and 9 to 11 their numbered lights. scene_light_give_record gives one record to
 * the renderer (render/light.c), scene_light_give_all all of them once a frame.
 *
 * 0x801D9634: a direction as rotation angles. 0x801D9728 to 0x801D9A0C, 0x801D9C64,
 * 0x801D9CF0: setters. 0x801D9BFC saves the set on a stack of eight (scene_light_set_stack)
 * and 0x801D9B34 restores it. 0x801DA1C0: the defaults.
 *
 * The record still has one type for each family of functions that names its fields
 * differently; SceneLight is the one to keep.
 */

#include "vec3f.h"
typedef signed int s32;
typedef float f32;
typedef unsigned char u8;
typedef unsigned int skies_size_t;
typedef unsigned int u32;

typedef struct LightFields {
    u8 pad0[4];
    u32 enabled;
    f32 x0;
    f32 y0;
    f32 z0;
    f32 x1;
    f32 y1;
    f32 z1;
    f32 x2;
    f32 y2;
} LightFields;

typedef struct LightParameters {
    u32 header;
    u32 enabled;
    f32 first;
    f32 second;
    f32 third;
    u8 pad_14[8];
    f32 fourth;
    f32 fifth;
    f32 sixth;
} LightParameters;

typedef struct LightColourFields {
    u8 pad_00[0x04];
    u32 enabled_04;
    u8 pad_08[0x14];
    f32 x_1C;
    f32 y_20;
    f32 z_24;
} LightColourFields;

typedef struct LightFieldsWithType {
    u32 header;
    u32 enabled;
    f32 x0;
    f32 y0;
    f32 z0;
    f32 x1;
    f32 y1;
    f32 z1;
    f32 x2;
    f32 y2;
} LightFieldsWithType;

typedef struct FieldMotionControl {
    u32 active;
} FieldMotionControl;

typedef struct FieldMotionPosition {
    f32 value_x;
    f32 value_y;
    f32 value_z;
} FieldMotionPosition;

typedef struct LightSetView {
    u8 field_00[0x50];
    u32 active;
    u8 field_54[0x18];
    f32 value_x;
    f32 value_y;
    f32 value_z;
} LightSetView;

typedef struct SceneLight {
    s32 type;
    s32 active;
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    f32 pair_a;
    f32 pair_b;
    f32 scale_x;
    f32 scale_y;
    f32 scale_z;
} SceneLight;

typedef struct LightColourRecord {
    s32 field_00;
    u8 field_04[0x18];
    f32 field_1c;
    f32 field_20;
    f32 field_24;
} LightColourRecord;

typedef struct LightSet {
    LightColourRecord records[12];
} LightSet;

typedef struct LightBody {
    f32 x0;
    f32 y0;
    f32 z0;
    f32 x1;
    f32 y1;
    f32 z1;
    f32 x2;
    f32 y2;
} LightBody;

typedef struct LightWithBody {
    u32 header;
    u32 enabled;
    LightBody body;
} LightWithBody;

extern const char scene_light_restore_set_message[];
extern const char scene_light_save_set_message[];
extern u8 scene_lights[0x1E0];
extern u8 scene_light_set_stack[];
extern s32 actor_draw_state_applied;
extern s32 actor_draw_state;
extern s32 actor_draw_state_latched;
extern s32 scene_light_save_depth;

extern void flags_hook_return_one(void (*callback)(void), s32 arg);
extern void debug_print_compiled_out(const char *format, ...);
extern void words_copy_block(void *destination, const void *source, s32 length);
extern void actor_draw_empty_callback(void);
extern double fn_802629B0(double y, double x);
extern void light_bank1_set_range(s32, f32, f32);
extern void light_bank1_set_point(s32, f32, f32, f32);
extern void light_bank1_set_directional(s32, f32, f32, f32);
extern void light_bank1_set_colour(s32, f32, f32, f32);
extern void light_bank1_set_ambient(f32 value_x, f32 value_y, f32 value_z);
extern void light_bank1_switch(s32, s32);
extern void light_bank1_set_second_word(s32 mode);
extern void light_bank2_set_range(s32, f32, f32);
extern void light_bank2_set_point(s32, f32, f32, f32);
extern void light_bank2_set_directional(s32, f32, f32, f32);
extern void light_bank2_set_colour(s32, f32, f32, f32);
extern void light_bank2_set_ambient(f32 value_x, f32 value_y, f32 value_z);
extern void light_bank2_switch(s32, s32);
extern void light_bank2_set_second_word(s32 mode);
extern f32 math_signed_sqrt(double value);
extern void render_matrix_transform_point(s32, f32 *, f32 *);
extern void render_matrix_transform_direction(s32, f32 *, f32 *);
extern void vector_normalise(f32 *);
extern void simple_light1_set_colour(f32, f32, f32);
extern void simple_light1_set_gains(f32, f32);
extern void simple_light1_set_direction(f32, f32, f32);
extern void simple_light2_set_colour(f32, f32, f32);
extern void simple_light2_set_gains(f32, f32);
extern void simple_light2_set_direction(f32, f32, f32);
extern void* memcpy(void*, const void*, skies_size_t);

void scene_light_direction_angles(Vec3f *vector, s32 rotation[3]);
void scene_light_set_numbered(s32 index, s32 selector, f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, f32 x2, f32 y2);
void scene_light_set_directional(s32 selector, f32 first, f32 second, f32 third, f32 fourth, f32 fifth, f32 sixth);
void scene_light_set_colour(s32 selector, f32 x, f32 y, f32 z);
void scene_light_set_point(s32 selector, f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, f32 x2, f32 y2);
void scene_light_restore_set(void);
void scene_light_save_set(void);
void scene_light_set_ambient(f32 value_x, f32 value_y, f32 value_z);
void scene_light_set_first_ambient(f32 value_x, f32 value_y, f32 value_z);
void scene_light_give_record(SceneLight *records, s32 slot, s32 transform);
void scene_light_give_all(void);
void scene_light_set_defaults(void);

/* --- 0x801D9634: a direction as rotation angles --- */

void scene_light_direction_angles(Vec3f *vector, s32 rotation[3]) {
    f32 horizontal;
    f32 total;
    f32 angle;
    f32 scaled;
    s32 result;

    horizontal = vector->x * vector->x + vector->z * vector->z;
    total = horizontal + vector->y * vector->y;
    if (0.0f == total) {
        rotation[0] = 0;
        rotation[1] = 0;
        goto clear_third;
    }

    horizontal = math_signed_sqrt(horizontal);
    angle = (f32)fn_802629B0(-vector->y, horizontal);
    scaled = 10430.381f * angle;
    result = (s32)scaled;
    rotation[0] = result;

    if (0.0f == vector->x && 0.0f == vector->z) {
        rotation[1] = 0;
        goto clear_third;
    }

    angle = (f32)fn_802629B0(vector->x, vector->z);
    scaled = 10430.381f * angle;
    result = (s32)scaled;
    rotation[1] = result;

clear_third:
    rotation[2] = 0;
}

/* --- 0x801D9728: set a numbered light, for both renderers --- */

void scene_light_set_numbered(s32 index, s32 selector, f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, f32 x2, f32 y2) {
    LightFields* record = (LightFields*)(scene_lights + ((index + 3) * 0x28));
    s32 enabled = 0;

    if (selector == 0x7FFFFFFF || selector == 1) enabled = 1;
    record->enabled = ((u32)(-enabled | enabled)) >> 31;

    x0 = (3.4028235e38f != x0) ? x0 : 0.0f;
    record->x0 = x0;
    y0 = (3.4028235e38f != y0) ? y0 : 0.0f;
    record->y0 = y0;
    z0 = (3.4028235e38f != z0) ? z0 : 0.0f;
    record->z0 = z0;
    x1 = (3.4028235e38f != x1) ? x1 : 2.0f;
    record->x1 = x1;
    y1 = (3.4028235e38f != y1) ? y1 : 10.0f;
    record->y1 = y1;
    z1 = (3.4028235e38f != z1) ? z1 : 1.0f;
    record->z1 = z1;
    x2 = (3.4028235e38f != x2) ? x2 : 1.0f;
    record->x2 = x2;
    y2 = (3.4028235e38f != y2) ? y2 : 1.0f;
    record->y2 = y2;

    memcpy(scene_lights + ((index + 8) * 0x28), record, 0x28);
}

/* --- 0x801D9864: set the directional light, for both renderers --- */

void scene_light_set_directional(s32 selector, f32 first, f32 second, f32 third,
                 f32 fourth, f32 fifth, f32 sixth) {
    LightParameters* record = (LightParameters*)(scene_lights + 0x78);
    s32 enabled = 0;

    if (selector == 0x7FFFFFFF || selector == 1) {
        enabled = 1;
    }
    record->enabled = ((u32)(-enabled | enabled)) >> 31;

    first = (3.4028235e38f != first) ? first : 1.0f;
    record->first = first;
    second = (3.4028235e38f != second) ? second : 1.0f;
    record->second = second;
    third = (3.4028235e38f != third) ? third : 1.0f;
    record->third = third;
    fourth = (3.4028235e38f != fourth) ? fourth : 1.0f;
    record->fourth = fourth;
    fifth = (3.4028235e38f != fifth) ? fifth : 1.0f;
    record->fifth = fifth;
    sixth = (3.4028235e38f != sixth) ? sixth : 1.0f;
    record->sixth = sixth;

    memcpy(scene_lights + 0x140, record, 0x28);
}

/* --- 0x801D995C: set a light's colour --- */

static inline f32 default_if_zero(f32 value) {
    if (3.4028235e38f != value) {
        return value;
    }
    return 0.2f;
}

void scene_light_set_colour(s32 selector, f32 x, f32 y, f32 z) {
    LightColourFields *record =
        (LightColourFields *)(scene_lights + 0x50);
    s32 enabled = 0;

    if (selector == 0x7FFFFFFF || selector == 1) {
        enabled = 1;
    }

    record->enabled_04 = ((u32)(-enabled | enabled)) >> 31;
    record->x_1C = default_if_zero(x);
    record->y_20 = default_if_zero(y);
    record->z_24 = default_if_zero(z);

    memcpy(scene_lights + 0x118, record, 0x28);
}

/* --- 0x801D9A0C: set the point light --- */

void scene_light_set_point(s32 selector, f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1,
                 f32 x2, f32 y2) {
    LightFieldsWithType* record = (LightFieldsWithType*)scene_lights;
    s32 enabled = 0;

    if (selector == 0x7FFFFFFF || selector == 1) {
        enabled = 1;
    }
    record->enabled = ((u32)(-enabled | enabled)) >> 31;

    x0 = (3.4028235e38f != x0) ? x0 : 0.0f;
    record->x0 = x0;
    y0 = (3.4028235e38f != y0) ? y0 : 0.0f;
    record->y0 = y0;
    z0 = (3.4028235e38f != z0) ? z0 : 0.0f;
    record->z0 = z0;
    x1 = (3.4028235e38f != x1) ? x1 : 1.0f;
    record->x1 = x1;
    y1 = (3.4028235e38f != y1) ? y1 : 0.2f;
    record->y1 = y1;
    z1 = (3.4028235e38f != z1) ? z1 : 1.0f;
    record->z1 = z1;
    x2 = (3.4028235e38f != x2) ? x2 : 1.0f;
    record->x2 = x2;
    y2 = (3.4028235e38f != y2) ? y2 : 1.0f;
    record->y2 = y2;

    memcpy(scene_lights + 0x28, record, 0x28);
}

/* --- 0x801D9B34: restore the saved light set --- */

void scene_light_restore_set(void)
{
    s32 index;

    if (scene_light_save_depth == 0) {
        debug_print_compiled_out(scene_light_restore_set_message);
    }

    scene_light_save_depth--;
    for (index = 0; index < 12; index++) {
        if (*(s32 *)(scene_lights + index * 0x28) == 1) {
            scene_light_give_record(
                scene_light_set_stack + scene_light_save_depth * 0x1E0,
                index,
                1);
        }
    }

    words_copy_block(
        scene_lights,
        scene_light_set_stack + scene_light_save_depth * 0x1E0,
        0x1E0);
}

/* --- 0x801D9BFC: save the light set --- */

void scene_light_save_set(void)
{
    if (scene_light_save_depth == 8) {
        debug_print_compiled_out(scene_light_save_set_message);
    }

    words_copy_block(((u8 (*)[0x1E0])&scene_light_set_stack)[scene_light_save_depth], scene_lights, 0x1E0);
    scene_light_save_depth++;
}

/* --- 0x801D9C64: set the ambient colour, for both renderers --- */

void scene_light_set_ambient(f32 value_x, f32 value_y, f32 value_z) {
    ((FieldMotionControl *)(scene_lights + 0x50))->active = 1;
    ((FieldMotionPosition *)(scene_lights + 0x6C))->value_x = value_x;
    ((FieldMotionPosition *)(scene_lights + 0x6C))->value_y = value_y;
    ((FieldMotionPosition *)(scene_lights + 0x6C))->value_z = value_z;
    light_bank1_set_ambient(value_x, value_y, value_z);

    ((FieldMotionControl *)(scene_lights + 0x118))->active = 1;
    ((FieldMotionPosition *)(scene_lights + 0x134))->value_x = value_x;
    ((FieldMotionPosition *)(scene_lights + 0x134))->value_y = value_y;
    ((FieldMotionPosition *)(scene_lights + 0x134))->value_z = value_z;
    light_bank2_set_ambient(value_x, value_y, value_z);
}

/* --- 0x801D9CF0: set the first renderer's ambient colour --- */

void scene_light_set_first_ambient(f32 value_x, f32 value_y, f32 value_z) {
    ((LightSetView *)scene_lights)->active = 1;
    ((LightSetView *)scene_lights)->value_x = value_x;
    ((LightSetView *)scene_lights)->value_y = value_y;
    ((LightSetView *)scene_lights)->value_z = value_z;
    light_bank1_set_ambient(value_x, value_y, value_z);
}

/* --- 0x801D9D2C: give a light record to the renderer --- */

void scene_light_give_record(SceneLight *records,
                 s32 slot,
                 s32 transform)
{
    s32 index = slot;
    SceneLight *record;
    f32 transformed[3];
    f32 output[3];
    f32 scale_z;
    f32 scale_y;
    f32 scale_x;
    f32 pair_a;
    f32 pair_b;

    output[0] = output[1] = output[2] =
        pair_a = pair_b = scale_x = scale_y = scale_z = 0.0f;

    record = records + index;

    switch (index) {
    case 0:
    case 1:
        if (record->active == 1) {
            if (transform != 0) {
                render_matrix_transform_point(0, &record->pos_x, transformed);
                transformed[0] = record->pos_x;
                transformed[1] = record->pos_y;
                transformed[2] = record->pos_z;
                vector_normalise(transformed);
                render_matrix_transform_direction(0, transformed, output);
            }
            pair_a = record->pair_a;
            pair_b = record->pair_b;
            scale_x = record->scale_x;
            scale_y = record->scale_y;
            scale_z = record->scale_z;
        }
        if (index == 0) {
            simple_light1_set_direction(output[0], output[1], output[2]);
            simple_light1_set_gains(pair_a, pair_b);
            simple_light1_set_colour(scale_x, scale_y, scale_z);
        } else {
            simple_light2_set_direction(output[0], output[1], output[2]);
            simple_light2_set_gains(pair_a, pair_b);
            simple_light2_set_colour(scale_x, scale_y, scale_z);
        }
        break;
    case 2:
    case 7:
        if (record->active == 1) {
            scale_x = record->scale_x;
            scale_y = record->scale_y;
            scale_z = record->scale_z;
        }
        if (index == 2) {
            light_bank1_set_ambient(scale_x, scale_y, scale_z);
        } else {
            light_bank2_set_ambient(scale_x, scale_y, scale_z);
        }
        break;
    case 3:
        light_bank1_switch(1, record->active);
        if (record->active != 0) {
            if (transform != 0) {
                output[0] = record->pos_x;
                output[1] = record->pos_y;
                output[2] = record->pos_z;
                vector_normalise(output);
                light_bank1_set_directional(1, output[0], output[1], output[2]);
            }
            light_bank1_set_colour(1, record->scale_x, record->scale_y, record->scale_z);
        }
        break;
    case 4:
    case 5:
    case 6:
        index -= 2;
        light_bank1_switch(index, record->active);
        if (record->active != 0) {
            if (transform != 0) {
                light_bank1_set_point(index, record->pos_x, record->pos_y, record->pos_z);
            }
            light_bank1_set_range(index, record->pair_a, record->pair_b);
            light_bank1_set_colour(index, record->scale_x, record->scale_y, record->scale_z);
        }
        break;
    case 8:
        light_bank2_switch(1, record->active);
        if (record->active != 0) {
            if (transform != 0) {
                output[0] = record->pos_x;
                output[1] = record->pos_y;
                output[2] = record->pos_z;
                vector_normalise(output);
                light_bank2_set_directional(1, output[0], output[1], output[2]);
            }
            light_bank2_set_colour(1, record->scale_x, record->scale_y, record->scale_z);
        }
        break;
    case 9:
    case 10:
    case 11:
        index -= 7;
        light_bank2_switch(index, record->active);
        if (record->active != 0) {
            if (transform != 0) {
                light_bank2_set_point(index, record->pos_x, record->pos_y, record->pos_z);
            }
            light_bank2_set_range(index, record->pair_a, record->pair_b);
            light_bank2_set_colour(index, record->scale_x, record->scale_y, record->scale_z);
        }
        break;
    }
}

/* --- 0x801DA0AC: give every light to the renderer; the scene's fade from its light --- */

static const f32 fade_most = 255.0f;

static const f32 fade_parts = 3.0f;

static const f32 fade_scale = 128.0f;

static const f32 fade_base = 256.0f;

static const f32 fade_least = 0.0f;

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

static inline f32 sum_components(f32 x, f32 y, f32 z) {
    return z + (x + y);
}

void scene_light_give_all(void) {
    s32 index;
    s32 previous;
    f32 value;
    f32 total;

    index = 0;
    while (index < 12) {
        scene_light_give_record(((LightSet *)scene_lights)->records, index, 1);
        ((LightSet *)scene_lights)->records[index].field_00 = 0;
        index++;
    }

    previous = actor_draw_state_applied;
    if (previous != actor_draw_state) {
        actor_draw_state_latched = actor_draw_state;
    }

    if (actor_draw_state != -1) {
        total = sum_components(((LightSet *)scene_lights)->records[3].field_1c,
            ((LightSet *)scene_lights)->records[3].field_20,
            ((LightSet *)scene_lights)->records[3].field_24);
        value = fade_base - fade_scale *
            (total /
             fade_parts);
        if (value < fade_least) {
            value = fade_least;
        } else if (value > fade_most) {
            value = fade_most;
        }
        actor_draw_state = (s32)value;
    }

    if (previous != actor_draw_state) {
        actor_draw_state_applied = actor_draw_state;
        flags_hook_return_one(actor_draw_empty_callback, 0);
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801DA1C0: the default lights --- */

void scene_light_set_defaults(void)
{
    LightWithBody *records = (LightWithBody *)scene_lights;

    scene_light_save_depth = 0;
    records[0].body.x0 = 1.0f;
    records[0].body.y0 = 1.0f;
    records[0].body.z0 = 1.0f;
    records[0].body.x1 = 1.0f;
    records[0].body.y1 = 0.4f;
    records[0].body.y2 = 1.0f;
    records[0].body.x2 = 1.0f;
    records[0].body.z1 = 1.0f;
    records[2].body.x0 = 0.0f;
    records[2].body.y0 = 0.0f;
    records[2].body.z0 = 0.0f;
    records[2].body.x1 = 0.0f;
    records[2].body.y1 = 0.0f;
    records[2].body.y2 = 0.4f;
    records[2].body.x2 = 0.4f;
    records[2].body.z1 = 0.4f;
    records[0].enabled = 1;
    records[1] = records[0];
    records[2].enabled = 1;
    records[7] = records[2];
    records[3].body.x0 = 1.0f;
    records[3].body.y0 = -1.0f;
    records[3].body.z0 = 1.0f;
    records[3].body.x1 = 0.0f;
    records[3].body.y1 = 0.0f;
    records[3].body.y2 = 1.0f;
    records[3].body.x2 = 1.0f;
    records[3].body.z1 = 1.0f;
    records[4].body.x0 = 0.0f;
    records[4].body.y0 = 0.0f;
    records[4].body.z0 = 0.0f;
    records[4].body.x1 = 2.0f;
    records[4].body.y1 = 10.0f;
    records[4].body.y2 = 1.0f;
    records[4].body.x2 = 1.0f;
    records[4].body.z1 = 1.0f;
    records[3].enabled = 1;
    records[8] = records[3];
    records[4].enabled = 0;
    records[5] = records[4];
    records[6] = records[4];
    records[9] = records[4];
    records[10] = records[4];
    records[11] = records[4];
    light_bank1_set_second_word(4);
    light_bank2_set_second_word(4);
    scene_light_give_all();
}
