/*
 * Controls (docs/controls.md): the keys and controller buttons controller 1's GameCube pad is
 * read from, the keyboard layouts the port offers, and changing one key or button at a time.
 *
 * Aurora keeps the bindings (keyboard_bindings.dat and a .controller file for each controller,
 * in the user folder): one key for each GameCube button and each direction of the two sticks,
 * and one native button for each GameCube button on a controller. This file gives them names
 * the player knows (SKIES_CONTROL_*), fills in a layout when the player has none saved, and
 * changes one at a time so that no key or button ever ends up on two controls: the one that
 * had it takes the old one's place.
 *
 * Plain C and no includes, so the launcher's model and the preview tool (which build without
 * SDL or aurora) can share the names.
 */
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

/* What the player can bind, in the order the launcher lists them. L and R are the shoulder
 * buttons and their analog triggers together, as a key presses both. */
enum {
    SKIES_CONTROL_A,
    SKIES_CONTROL_B,
    SKIES_CONTROL_X,
    SKIES_CONTROL_Y,
    SKIES_CONTROL_Z,
    SKIES_CONTROL_START,
    SKIES_CONTROL_L,
    SKIES_CONTROL_R,
    SKIES_CONTROL_STICK_UP,
    SKIES_CONTROL_STICK_DOWN,
    SKIES_CONTROL_STICK_LEFT,
    SKIES_CONTROL_STICK_RIGHT,
    SKIES_CONTROL_DPAD_UP,
    SKIES_CONTROL_DPAD_DOWN,
    SKIES_CONTROL_DPAD_LEFT,
    SKIES_CONTROL_DPAD_RIGHT,
    SKIES_CONTROL_C_UP,
    SKIES_CONTROL_C_DOWN,
    SKIES_CONTROL_C_LEFT,
    SKIES_CONTROL_C_RIGHT,
    SKIES_CONTROL_COUNT
};

/* The keyboard layouts: Dolphin's default (arrows move, X/Z/C/S are A/B/X/Y), and one for
 * the left hand on WASD (Space confirms, Escape cancels, Q and E turn the camera). */
enum { SKIES_LAYOUT_DOLPHIN, SKIES_LAYOUT_WASD, SKIES_LAYOUT_COUNT };

/* The layout a player with no saved keys gets. */
int skies_controls_default_layout(void);

/* Gives controller 1 the default layout unless the player saved keys of their own, and turns
 * the keyboard on. Once; PADRead and the launcher call it after PADInit. */
void skies_controls_apply_default(void);

/* Puts a whole layout on controller 1's keys (saved by skies_controls_save). */
void skies_controls_use_layout(int layout);

/* The layout controller 1's keys are now, or -1 when the player has changed any key. */
int skies_controls_layout_in_use(void);

/* The SDL scancode on `control`, or -1 for none. */
int skies_controls_key(int control);

/* Puts the key `scancode` on `control`. A control that had the key gets the one `control` had,
 * so every key stays on at most one control. */
void skies_controls_set_key(int control, int scancode);

/* Whether the player's keys give `scancode` to any GameCube button or stick direction: the
 * port's own keys (Tab, Backspace, P, `) step aside for it. */
int skies_controls_key_bound(int scancode);

/* Whether a controller's button can be put on `control` (the face buttons, Z, Start and the
 * D-pad; the sticks and the analog triggers stay where they are). */
int skies_controls_button_settable(int control);

/* The SDL gamepad button on `control` for controller 1, or -1 (no controller, or none). */
int skies_controls_button(int control);

/* Puts the gamepad button `button` on `control` for controller 1, the way set_key does. */
void skies_controls_set_button(int control, int button);

/* Gives controller 1 its type's default buttons back (by position, as on a GameCube pad). */
void skies_controls_reset_controller(void);

/* Writes the keys and every connected controller's buttons to the user folder. */
void skies_controls_save(void);

#ifdef __cplusplus
}
#endif
