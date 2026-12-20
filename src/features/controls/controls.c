/*
 * Controls (controls.h, docs/controls.md): controller 1's keys and controller buttons, the
 * keyboard layouts, and changing one at a time without leaving a key on two controls.
 */

#include "controls.h"

#include "platform.h"

#include <dolphin/pad.h>

#include <SDL3/SDL_gamepad.h>
#include <SDL3/SDL_scancode.h>

#include <stddef.h>

#define MODULE "skies::controls"

/* What each control is on the GameCube pad: a button bit (0 for none) and a stick or
 * trigger axis (-1 for none). L and R are both, as a key or a click presses both. */
typedef struct {
    PADButton button;
    int axis;
} Target;

static const Target targets[SKIES_CONTROL_COUNT] = {
    [SKIES_CONTROL_A] = {PAD_BUTTON_A, -1},
    [SKIES_CONTROL_B] = {PAD_BUTTON_B, -1},
    [SKIES_CONTROL_X] = {PAD_BUTTON_X, -1},
    [SKIES_CONTROL_Y] = {PAD_BUTTON_Y, -1},
    [SKIES_CONTROL_Z] = {PAD_TRIGGER_Z, -1},
    [SKIES_CONTROL_START] = {PAD_BUTTON_START, -1},
    [SKIES_CONTROL_L] = {PAD_TRIGGER_L, PAD_AXIS_TRIGGER_L},
    [SKIES_CONTROL_R] = {PAD_TRIGGER_R, PAD_AXIS_TRIGGER_R},
    [SKIES_CONTROL_STICK_UP] = {0, PAD_AXIS_LEFT_Y_POS},
    [SKIES_CONTROL_STICK_DOWN] = {0, PAD_AXIS_LEFT_Y_NEG},
    [SKIES_CONTROL_STICK_LEFT] = {0, PAD_AXIS_LEFT_X_NEG},
    [SKIES_CONTROL_STICK_RIGHT] = {0, PAD_AXIS_LEFT_X_POS},
    [SKIES_CONTROL_DPAD_UP] = {PAD_BUTTON_UP, -1},
    [SKIES_CONTROL_DPAD_DOWN] = {PAD_BUTTON_DOWN, -1},
    [SKIES_CONTROL_DPAD_LEFT] = {PAD_BUTTON_LEFT, -1},
    [SKIES_CONTROL_DPAD_RIGHT] = {PAD_BUTTON_RIGHT, -1},
    [SKIES_CONTROL_C_UP] = {0, PAD_AXIS_RIGHT_Y_POS},
    [SKIES_CONTROL_C_DOWN] = {0, PAD_AXIS_RIGHT_Y_NEG},
    [SKIES_CONTROL_C_LEFT] = {0, PAD_AXIS_RIGHT_X_NEG},
    [SKIES_CONTROL_C_RIGHT] = {0, PAD_AXIS_RIGHT_X_POS},
};

/* The layouts' keys, by control. A key on a stick or trigger pushes it all the way (the game
 * clamps the stick to the GameCube's 72, a run). */
static const SDL_Scancode layouts[SKIES_LAYOUT_COUNT][SKIES_CONTROL_COUNT] = {
    /* Dolphin's default keyboard layout, the port's since 2026-10-07. */
    [SKIES_LAYOUT_DOLPHIN] =
        {
            [SKIES_CONTROL_A] = SDL_SCANCODE_X,
            [SKIES_CONTROL_B] = SDL_SCANCODE_Z,
            [SKIES_CONTROL_X] = SDL_SCANCODE_C,
            [SKIES_CONTROL_Y] = SDL_SCANCODE_S,
            [SKIES_CONTROL_Z] = SDL_SCANCODE_D,
            [SKIES_CONTROL_START] = SDL_SCANCODE_RETURN,
            [SKIES_CONTROL_L] = SDL_SCANCODE_Q,
            [SKIES_CONTROL_R] = SDL_SCANCODE_W,
            [SKIES_CONTROL_STICK_UP] = SDL_SCANCODE_UP,
            [SKIES_CONTROL_STICK_DOWN] = SDL_SCANCODE_DOWN,
            [SKIES_CONTROL_STICK_LEFT] = SDL_SCANCODE_LEFT,
            [SKIES_CONTROL_STICK_RIGHT] = SDL_SCANCODE_RIGHT,
            [SKIES_CONTROL_DPAD_UP] = SDL_SCANCODE_T,
            [SKIES_CONTROL_DPAD_DOWN] = SDL_SCANCODE_G,
            [SKIES_CONTROL_DPAD_LEFT] = SDL_SCANCODE_F,
            [SKIES_CONTROL_DPAD_RIGHT] = SDL_SCANCODE_H,
            [SKIES_CONTROL_C_UP] = SDL_SCANCODE_I,
            [SKIES_CONTROL_C_DOWN] = SDL_SCANCODE_K,
            [SKIES_CONTROL_C_LEFT] = SDL_SCANCODE_J,
            [SKIES_CONTROL_C_RIGHT] = SDL_SCANCODE_L,
        },
    /* The left hand on WASD and the keys round it, the right on the arrows (the D-pad, which
     * the menus also take) or I/J/K/L (the C-stick). Clear of the port's own keys: Tab
     * (fast-forward), ` (battle speed), Backspace (the dialogue log), P (photo mode), F11. */
    [SKIES_LAYOUT_WASD] =
        {
            [SKIES_CONTROL_A] = SDL_SCANCODE_SPACE,
            [SKIES_CONTROL_B] = SDL_SCANCODE_ESCAPE,
            [SKIES_CONTROL_X] = SDL_SCANCODE_F,
            [SKIES_CONTROL_Y] = SDL_SCANCODE_R,
            [SKIES_CONTROL_Z] = SDL_SCANCODE_C,
            [SKIES_CONTROL_START] = SDL_SCANCODE_RETURN,
            [SKIES_CONTROL_L] = SDL_SCANCODE_Q,
            [SKIES_CONTROL_R] = SDL_SCANCODE_E,
            [SKIES_CONTROL_STICK_UP] = SDL_SCANCODE_W,
            [SKIES_CONTROL_STICK_DOWN] = SDL_SCANCODE_S,
            [SKIES_CONTROL_STICK_LEFT] = SDL_SCANCODE_A,
            [SKIES_CONTROL_STICK_RIGHT] = SDL_SCANCODE_D,
            [SKIES_CONTROL_DPAD_UP] = SDL_SCANCODE_UP,
            [SKIES_CONTROL_DPAD_DOWN] = SDL_SCANCODE_DOWN,
            [SKIES_CONTROL_DPAD_LEFT] = SDL_SCANCODE_LEFT,
            [SKIES_CONTROL_DPAD_RIGHT] = SDL_SCANCODE_RIGHT,
            [SKIES_CONTROL_C_UP] = SDL_SCANCODE_I,
            [SKIES_CONTROL_C_DOWN] = SDL_SCANCODE_K,
            [SKIES_CONTROL_C_LEFT] = SDL_SCANCODE_J,
            [SKIES_CONTROL_C_RIGHT] = SDL_SCANCODE_L,
        },
};

static const char *const layout_names[SKIES_LAYOUT_COUNT] = {"Dolphin's", "WASD"};

int skies_controls_default_layout(void) { return SKIES_LAYOUT_DOLPHIN; }

static int valid_control(int control) { return control >= 0 && control < SKIES_CONTROL_COUNT; }

/* Writes `scancode` to every binding of `control`, with no check for the key elsewhere. */
static void put_key(int control, int scancode) {
    const Target *target = &targets[control];
    if (target->button != 0) {
        PADKeyButtonBinding binding = {scancode, target->button};
        PADSetKeyButtonBinding(0, binding);
    }
    if (target->axis >= 0) {
        PADKeyAxisBinding binding = {scancode, (PADAxis)target->axis, 100};
        PADSetKeyAxisBinding(0, binding);
    }
}

void skies_controls_use_layout(int layout) {
    int control;
    if (layout < 0 || layout >= SKIES_LAYOUT_COUNT) {
        return;
    }
    for (control = 0; control < SKIES_CONTROL_COUNT; control++) {
        put_key(control, (int)layouts[layout][control]);
    }
    PADSetKeyboardActive(0, TRUE);
    skies_log(SKIES_LOG_INFO, MODULE, "keyboard: %s layout", layout_names[layout]);
}

void skies_controls_apply_default(void) {
    static int done;
    u32 count = 0;
    if (done) {
        return;
    }
    done = 1;
    if (PADGetKeyButtonBindings(0, &count) != NULL) {
        return; /* the player's own keys, loaded by PADInit */
    }
    skies_controls_use_layout(skies_controls_default_layout());
}

int skies_controls_key(int control) {
    const Target *target;
    u32 count = 0;
    u32 i;
    if (!valid_control(control)) {
        return -1;
    }
    target = &targets[control];
    if (target->button != 0) {
        const PADKeyButtonBinding *buttons = PADGetKeyButtonBindings(0, &count);
        for (i = 0; buttons != NULL && i < count; i++) {
            if (buttons[i].padButton == target->button) {
                return buttons[i].scancode;
            }
        }
        return -1;
    }
    {
        const PADKeyAxisBinding *axes = PADGetKeyAxisBindings(0, &count);
        for (i = 0; axes != NULL && i < count; i++) {
            if (axes[i].padAxis == (PADAxis)target->axis) {
                return axes[i].scancode;
            }
        }
    }
    return -1;
}

int skies_controls_layout_in_use(void) {
    int layout, control;
    for (layout = 0; layout < SKIES_LAYOUT_COUNT; layout++) {
        for (control = 0; control < SKIES_CONTROL_COUNT; control++) {
            if (skies_controls_key(control) != (int)layouts[layout][control]) {
                break;
            }
        }
        if (control == SKIES_CONTROL_COUNT) {
            return layout;
        }
    }
    return -1;
}

void skies_controls_set_key(int control, int scancode) {
    int old, other;
    if (!valid_control(control)) {
        return;
    }
    old = skies_controls_key(control);
    if (old == scancode) {
        return;
    }
    for (other = 0; other < SKIES_CONTROL_COUNT; other++) {
        if (other != control && scancode >= 0 && skies_controls_key(other) == scancode) {
            put_key(other, old);
        }
    }
    put_key(control, scancode);
    PADSetKeyboardActive(0, TRUE);
}

int skies_controls_key_bound(int scancode) {
    int control;
    if (scancode < 0) {
        return 0;
    }
    for (control = 0; control < SKIES_CONTROL_COUNT; control++) {
        if (skies_controls_key(control) == scancode) {
            return 1;
        }
    }
    return 0;
}

int skies_controls_button_settable(int control) {
    return valid_control(control) && targets[control].button != 0 && targets[control].axis < 0;
}

static PADButtonMapping *mapping_for(int control) {
    u32 count = 0;
    u32 i;
    PADButtonMapping *mappings;
    if (!skies_controls_button_settable(control)) {
        return NULL;
    }
    mappings = PADGetButtonMappings(0, &count);
    for (i = 0; mappings != NULL && i < count; i++) {
        if (mappings[i].padButton == targets[control].button) {
            return &mappings[i];
        }
    }
    return NULL;
}

int skies_controls_button(int control) {
    const PADButtonMapping *mapping = mapping_for(control);
    if (mapping == NULL || mapping->nativeButton >= (u32)SDL_GAMEPAD_BUTTON_COUNT) {
        return -1;
    }
    return (int)mapping->nativeButton;
}

void skies_controls_set_button(int control, int button) {
    PADButtonMapping *mapping = mapping_for(control);
    u32 count = 0;
    u32 i;
    PADButtonMapping *mappings;
    u32 old;
    if (mapping == NULL || button < 0 || button >= (int)SDL_GAMEPAD_BUTTON_COUNT) {
        return;
    }
    old = mapping->nativeButton;
    mappings = PADGetButtonMappings(0, &count);
    for (i = 0; mappings != NULL && i < count; i++) {
        if (&mappings[i] != mapping && mappings[i].nativeButton == (u32)button) {
            PADButtonMapping swapped = {old, mappings[i].padButton};
            PADSetButtonMapping(0, swapped);
        }
    }
    {
        PADButtonMapping chosen = {(u32)button, targets[control].button};
        PADSetButtonMapping(0, chosen);
    }
}

void skies_controls_reset_controller(void) { PADRestoreDefaultMapping(0); }

void skies_controls_save(void) {
    PADSerializeMappings();
    skies_log(SKIES_LOG_INFO, MODULE, "keys and controller buttons saved (keyboard layout: %s)",
              skies_controls_layout_in_use() >= 0 ? layout_names[skies_controls_layout_in_use()] : "the player's own");
}
