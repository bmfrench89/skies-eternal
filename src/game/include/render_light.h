/*
 * The renderer's two banks of lights (engine/render/light.c sets them up; the lit
 * model drawers read them), at their retail layout.
 */

#ifndef SKIES_RENDER_LIGHT_H
#define SKIES_RENDER_LIGHT_H

/* One light (0x60 bytes). */
typedef struct Light {
    unsigned int id;            /* the light's mask bit, from light_bank1_masks or light_bank2_masks */
    signed int on;
    signed int kind;            /* 3 point, 0 directional */
    struct {
        float x, y, z;
    } position;
    unsigned char unknown18[0x0C];
    struct {
        float x, y, z;
    } view_position;            /* the position through the current matrix */
    unsigned char unknown30[0x0C];
    unsigned char color[4];
    float scale;                /* the range setter's two arguments; 0 and 2^20 for a directional light */
    float rate;
    float default_scale;
    float default_rate;
    signed int enabled;         /* 1 from the range setter, 3 for a directional light */
    float value;
    signed int inactive;
    unsigned char unknown5C[4];
} Light;

/* A bank of eight lights and its ambient colour. */
typedef struct LightBank {
    signed int lit;             /* set before a draw that uses the bank */
    signed int word04;
    signed int word08;
    Light lights[8];
    signed int active;          /* the mask bits of the lights in use */
    signed int diffuse_function;
    signed int attenuation_function;
    signed int pending;
    signed int pending_diffuse_function;
    signed int pending_attenuation_function;
    unsigned char unknown324[0x18];
    unsigned char ambient[4];
} LightBank;

_Static_assert(sizeof(Light) == 0x60 && __builtin_offsetof(Light, view_position) == 0x24 &&
                   __builtin_offsetof(Light, color) == 0x3C && __builtin_offsetof(Light, inactive) == 0x58,
               "a light keeps its retail layout");
_Static_assert(__builtin_offsetof(LightBank, lights) == 0x0C && __builtin_offsetof(LightBank, active) == 0x30C &&
                   __builtin_offsetof(LightBank, ambient) == 0x33C,
               "a light bank keeps its retail layout");

extern LightBank light_bank1;
extern LightBank light_bank2;

#endif
