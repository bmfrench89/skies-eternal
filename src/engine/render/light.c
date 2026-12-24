/*
 * light: the lights lit models are drawn with.
 *
 * There are two banks of eight lights, light_bank1 and light_bank2, each with an
 * ambient colour, and the same set of functions twice, one for each bank. Which bank a
 * draw uses depends on the model drawer (motion.c's entry points mark the bank lit
 * before a draw that uses it). Game code numbers lights from 1; light 0 is ignored by
 * the setters (and means "all" to the on/off switch).
 *
 * A light is made a point light at a position (kind 3) or a directional light
 * (kind 0, kept as a position 2^20 units away against the direction), given a colour
 * (a channel of 1.0 is stored as 128) and a range, and switched on. Before a lit draw,
 * light_bank1_to_view_space or light_bank2_to_view_space transforms every light that is on by the current matrix
 * into view space and collects the mask bits of the lights in use.
 *
 * The functions are in retail address order (0x80286EE8 to 0x802872C4 for the first
 * bank, 0x8028B498 to 0x8028B870 for the second) and still carry their address names.
 * light_bank1_to_view_space has no decomp source; it was written from the retail instructions.
 */

#include "render_light.h"
#include "vec3f.h"

typedef unsigned char u8;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;

extern u32 light_bank1_masks[]; /* the first bank's mask bits by light */
extern u32 light_bank2_masks[]; /* the second bank's */
extern void *matrix_stack_top; /* the current matrix (matrix.c) */

extern void fn_802390B4(const void *matrix, const void *input, void *output);
extern void skies_god_rays_light_transformed(const void *matrix, const void *world, const void *view);

/* --- 0x80286EE8: bring the first bank's lights into view space before a draw --- */

/*
 * Override for light_bank1_to_view_space (update the scene lights before a draw), which the decomp
 * has no source or C reference for; written from the retail instructions. 111 units
 * call it between a matrix push and light_bank2_to_view_space (plan section 5.1).
 * porting rules: "Assembly-owned replacement boundaries".
 *
 * The light bank light_bank1 keeps its retail layout (it lives in the retail image):
 * LightBank above, the same record light_bank2_to_view_space has decomp source for, and this is that
 * function's body over the first bank.
 *
 * Clears the two light masks (+0x30C, +0x318). For each enabled light, transforms its
 * position by the current matrix (the top of the matrix stack, matrix_stack_top) with
 * fn_802390B4 (PSMTXMultVec); a light of type 0 or 3 adds its bit to both masks. When
 * any light is in the mask, sets +0x310 and +0x31C to 2 and +0x314 and +0x320 to 1.
 * Finally sets the words at +0x08 and +0x00 to 1.
 */

/*
 * light_bank1_to_view_space: updates the scene lights for the current matrix before a draw.
 *
 * Game: lights every lit model: 111 units call it between a matrix push and light_bank2_to_view_space.
 * In: none (the light table light_bank1: eight 0x60-byte lights; the matrix stack top
 *   matrix_stack_top).
 * Out: nothing.
 * Side effects: clears the light masks (+0x30C, +0x318); transforms each enabled light's
 *   position (+0x18) into +0x30 (PSMTXMultVec); lights of type 0 or 3 add their bit to both
 *   masks; with any light set, writes 2 to +0x310/+0x31C and 1 to +0x314/+0x320; sets +0x08
 *   and +0x00 to 1. Port: hands light 0's matrix and positions to --god-rays and
 *   --real-clouds (skies_god_rays_light_transformed, src/features/graphics/god_rays.cpp),
 *   which take the view's rotation from them; nothing the game does changes.
 * Confirmed: written from the retail instructions (no decomp source; the development notes
 *   section 5.1 called it the render-state step).
 */
void light_bank1_to_view_space(void)
{
    Light *light;
    s32 i;

    light_bank1.active = 0;
    light_bank1.pending = 0;
    for (i = 0; i < 8; i++) {
        light = &light_bank1.lights[i];
        if (light->on == 1) {
            fn_802390B4(matrix_stack_top, &light->position, &light->view_position);
            if (i == 0) {
                /* skies: the sun of --god-rays and --real-clouds */
                skies_god_rays_light_transformed(matrix_stack_top, &light->position, &light->view_position);
            }
            switch (light->kind) {
            case 0:
            case 3:
                light_bank1.active |= light->id;
                light_bank1.pending |= light->id;
                break;
            }
        }
    }
    if (light_bank1.active != 0) {
        light_bank1.diffuse_function = 2;
        light_bank1.attenuation_function = 1;
        light_bank1.pending_diffuse_function = 2;
        light_bank1.pending_attenuation_function = 1;
    }
    light_bank1.word08 = 1;
    light_bank1.lit = 1;
}

/* --- 0x80286FEC: set a light's range (first bank) --- */

void light_bank1_set_range(s32 index, f32 scale, f32 rate) {
    Light *light;

    if (index == 0) {
        return;
    }

    index--;
    light = &light_bank1.lights[index];
    light->scale = scale;
    light->rate = rate;
    light->default_scale = 1.0f;
    light->default_rate = 0.1f;
    light->enabled = 1;
    light->value = 0.0f;
    light->inactive = 0;
}

/* --- 0x8028703C: make a light a point light at a position (first bank) --- */

void light_bank1_set_point(s32 index, f32 x, f32 y, f32 z)
{
    if (index == 0) {
        return;
    }

    index--;
    light_bank1.lights[index].id =
        light_bank1_masks[index];
    light_bank1.lights[index].on = 1;
    light_bank1.lights[index].kind = 3;
    light_bank1.lights[index].position.x = x;
    light_bank1.lights[index].position.y = y;
    light_bank1.lights[index].position.z = z;
}

/* --- 0x8028708C: make a light a directional light (first bank) --- */

void light_bank1_set_directional(s32 index, f32 x, f32 y, f32 z)
{
    if (index == 0) {
        return;
    }

    index--;
    light_bank1.lights[index].id =
        light_bank1_masks[index];
    light_bank1.lights[index].on = 1;
    light_bank1.lights[index].kind = 0;
    light_bank1.lights[index].position.x =
        -x * 1048576.0f;
    light_bank1.lights[index].position.y =
        -y * 1048576.0f;
    light_bank1.lights[index].position.z =
        -z * 1048576.0f;
    light_bank1.lights[index].scale = 0.0f;
    light_bank1.lights[index].rate =
        1048576.0f;
    light_bank1.lights[index].default_scale =
        1.0f;
    light_bank1.lights[index].default_rate =
        0.999999f;
    light_bank1.lights[index].enabled = 3;
    light_bank1.lights[index].value = 0.0f;
    light_bank1.lights[index].inactive = 0;
}

/* --- 0x80287124: set a light's colour (first bank) --- */

void light_bank1_set_colour(s32 index, f32 r, f32 g, f32 b)
{
    if (index == 0) {
        return;
    }

    index--;
    light_bank1.lights[index].color[3] = 0xFF;
    r *= 128.0f;
    if (r > 255.0f) {
        r = 255.0f;
    }
    g *= 128.0f;
    if (g > 255.0f) {
        g = 255.0f;
    }
    b *= 128.0f;
    if (b > 255.0f) {
        b = 255.0f;
    }
    light_bank1.lights[index].color[0] = r;
    light_bank1.lights[index].color[1] = g;
    light_bank1.lights[index].color[2] = b;
}

/* --- 0x802871D8: set the ambient colour (first bank) --- */

/* Sets the effect colour from 0..2 float channels: each channel is scaled
   by 128, clamped to 255 and stored as a byte; alpha is forced opaque. */
void light_bank1_set_ambient(f32 red, f32 green, f32 blue)
{
    light_bank1.ambient[3] = 0xFF;
    red *= 128.0f;
    if (red > 255.0f) {
        red = 255.0f;
    }
    green *= 128.0f;
    if (green > 255.0f) {
        green = 255.0f;
    }
    blue *= 128.0f;
    if (blue > 255.0f) {
        blue = 255.0f;
    }
    light_bank1.ambient[0] = (s32)red;
    light_bank1.ambient[1] = (s32)green;
    light_bank1.ambient[2] = (s32)blue;
}

/* --- 0x80287274: switch one light or all lights on or off (first bank) --- */

void light_bank1_switch(s32 index, s32 mode)
{
    s32 state_index;

    if (index != 0) {
        light_bank1.lights[index - 1].on = mode;
        return;
    }

    for (state_index = 0; state_index < 8; state_index++) {
        light_bank1.lights[state_index].on = mode;
    }
}

/* --- 0x802872C4: set the first bank's second word --- */

void light_bank1_set_second_word(s32 second_word) {
    light_bank1.word04 = second_word;
}

/* --- 0x8028B498: bring the second bank's lights into view space before a draw --- */

void light_bank2_to_view_space(void)
{
    Light *light;
    s32 *active;
    s32 i;

    light_bank2.active = 0;
    light_bank2.pending = 0;
    for (i = 0; i < 8; i++) {
        active = &light_bank2.active;
        light = &light_bank2.lights[i];
        if (light->on == 1) {
            fn_802390B4(matrix_stack_top, &light->position, &light->view_position);
            switch (light->kind) {
            case 0:
            case 3:
                *active |= light->id;
                light_bank2.pending |= light->id;
                break;
            }
        }
    }
    if (*active != 0) {
        light_bank2.diffuse_function = 2;
        light_bank2.attenuation_function = 1;
        light_bank2.pending_diffuse_function = 2;
        light_bank2.pending_attenuation_function = 1;
    }
    light_bank2.word08 = 1;
    light_bank2.lit = 1;
}

/* --- 0x8028B59C: set a light's range (second bank) --- */

void light_bank2_set_range(s32 index, f32 scale, f32 rate) {
    Light *light;

    if (index == 0) {
        return;
    }

    index--;
    light = &light_bank2.lights[index];
    light->scale = scale;
    light->rate = rate;
    light->default_scale = 1.0f;
    light->default_rate = 0.1f;
    light->enabled = 1;
    light->value = 0.0f;
    light->inactive = 0;
}

/* --- 0x8028B5EC: make a light a point light at a position (second bank) --- */

void light_bank2_set_point(s32 index, f32 x, f32 y, f32 z)
{
    if (index == 0) {
        return;
    }

    --index;
    light_bank2.lights[index].id =
        light_bank2_masks[index];
    light_bank2.lights[index].on =
        1;
    light_bank2.lights[index].kind = 3;
    light_bank2.lights[index].position.x = x;
    light_bank2.lights[index].position.y = y;
    light_bank2.lights[index].position.z = z;
}

/* --- 0x8028B63C: make a light a directional light (second bank) --- */

void light_bank2_set_directional(s32 index, f32 x, f32 y, f32 z)
{
    if (index == 0) {
        return;
    }

    index--;
    light_bank2.lights[index].id =
        light_bank2_masks[index];
    light_bank2.lights[index].on = 1;
    light_bank2.lights[index].kind = 0;
    light_bank2.lights[index].position.x =
        -x * 1048576.0f;
    light_bank2.lights[index].position.y =
        -y * 1048576.0f;
    light_bank2.lights[index].position.z =
        -z * 1048576.0f;
    light_bank2.lights[index].scale = 0.0f;
    light_bank2.lights[index].rate =
        1048576.0f;
    light_bank2.lights[index].default_scale = 1.0f;
    light_bank2.lights[index].default_rate = 0.99999f;
    light_bank2.lights[index].enabled = 3;
    light_bank2.lights[index].value = 0.0f;
    light_bank2.lights[index].inactive = 0;
}

/* --- 0x8028B6D4: set a light's colour (second bank) --- */

void light_bank2_set_colour(s32 index, f32 r, f32 g, f32 b)
{
    if (index == 0) {
        return;
    }

    index--;
    light_bank2.lights[index].color[3] = 0xFF;
    r *= 128.0f;
    if (r > 255.0f) {
        r = 255.0f;
    }
    g *= 128.0f;
    if (g > 255.0f) {
        g = 255.0f;
    }
    b *= 128.0f;
    if (b > 128.0f) {
        b = 255.0f;
    }
    light_bank2.lights[index].color[0] = r;
    light_bank2.lights[index].color[1] = g;
    light_bank2.lights[index].color[2] = b;
}

/* --- 0x8028B784: set the ambient colour (second bank) --- */

/* Second effect bank's colour setter (twin of light_bank1_set_ambient): each float
   channel is scaled by 128, clamped to 255 and stored as a byte; alpha is
   forced opaque. */
void light_bank2_set_ambient(f32 red, f32 green, f32 blue)
{
    light_bank2.ambient[3] = 0xFF;
    red *= 128.0f;
    if (red > 255.0f) {
        red = 255.0f;
    }
    green *= 128.0f;
    if (green > 255.0f) {
        green = 255.0f;
    }
    blue *= 128.0f;
    if (blue > 255.0f) {
        blue = 255.0f;
    }
    light_bank2.ambient[0] = (s32)red;
    light_bank2.ambient[1] = (s32)green;
    light_bank2.ambient[2] = (s32)blue;
}

/* --- 0x8028B820: switch one light or all lights on or off (second bank) --- */

void light_bank2_switch(s32 index, s32 mode)
{
    s32 state_index;

    if (index != 0) {
        light_bank2.lights[index - 1].on = mode;
        return;
    }

    for (state_index = 0; state_index < 8; state_index++) {
        light_bank2.lights[state_index].on = mode;
    }
}

/* --- 0x8028B870: set the second bank's second word --- */

void light_bank2_set_second_word(s32 second_word) {
    light_bank2.word04 = second_word;
}
