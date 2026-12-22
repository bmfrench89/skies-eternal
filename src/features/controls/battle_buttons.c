/*
 * Battle buttons (docs/controls.md, "Battle buttons"): --battle-buttons gives every command on a
 * field battle's wheel a button of its own, as Persona 5's battle menu does. A port feature with
 * no console counterpart, off by default.
 *
 *   A      the command the wheel shows (Attack, as it opens)
 *   B      Guard          Y      Magic          D-pad up     Focus
 *   X      Items          Z      S-Move         D-pad down   Run (or Vyse's special commands)
 *   D-pad left   back to the member before (B's place in the console's scheme)
 *   D-pad right  the weapon's colour (Y's)
 *   Start        everyone's status (X's)
 *
 * The stick still turns the wheel. The command menu's task (battle_command_menu_task,
 * src/game/battle/slot_state.c) asks skies_battle_buttons_command what was pressed each frame it
 * takes input, and does what it always did for the answer; the wheel's task
 * (battle_wheel_menu_task, party_hud.c) turns to the chosen command and says where its gears
 * are, and battle_buttons_draw.cpp puts each button's picture on its gear.
 *
 * The buttons are controller 1's as the game reads them (skies_battle_buttons_pad, the end of
 * PADRead): the game's own records fold the stick into the D-pad's bits, which would make the
 * stick press Focus and Run. While L or R is held nothing here answers: L + R + Z, + Y and
 * + Start are the port's own.
 */

#include "battle_buttons.h"

#include "platform.h"

#include <dolphin/pad.h>

#define MODULE "skies::battlebuttons"

static int enabled;

/* The console's own buttons on the wheel, which its task still answers. */
#define CONFIRM PAD_BUTTON_A
#define DIRECTIONS (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT | PAD_BUTTON_UP | PAD_BUTTON_DOWN)

/* The commands by their place on the wheel (docs/game/battles.md, "The seven commands"). */
const BattleButton skies_battle_button_table[SKIES_BATTLE_BUTTONS] = {
    {PAD_BUTTON_B, SKIES_CONTROL_B, 4, 0},            /* Guard */
    {PAD_BUTTON_X, SKIES_CONTROL_X, 5, 0},            /* Items */
    {PAD_BUTTON_Y, SKIES_CONTROL_Y, 1, 0},            /* Magic */
    {PAD_TRIGGER_Z, SKIES_CONTROL_Z, 2, 0},           /* S-Move */
    {PAD_BUTTON_UP, SKIES_CONTROL_DPAD_UP, 0, 0},     /* Focus */
    {PAD_BUTTON_DOWN, SKIES_CONTROL_DPAD_DOWN, 6, 0}, /* Run */
    {PAD_BUTTON_LEFT, SKIES_CONTROL_DPAD_LEFT, -1, PAD_BUTTON_B},
    {PAD_BUTTON_RIGHT, SKIES_CONTROL_DPAD_RIGHT, -1, PAD_BUTTON_Y},
    {PAD_BUTTON_START, SKIES_CONTROL_START, -1, PAD_BUTTON_X},
};

/* B leaves the spell, item and target menus, so a B too many there would land on Guard once the
 * wheel is back and spend the turn. For this many reads (30 a second) after the wheel comes
 * back from a B, B does nothing. */
#define GUARD_GRACE 10

static unsigned int reads = 100; /* pad reads so far */
static unsigned int held;        /* controller 1's buttons at the last one */
static unsigned int b_pressed_at; /* the read B last went down at */
static unsigned int asked_at;     /* the read the wheel last asked at */
static unsigned int opened_at;    /* the read it began asking at */
static int opened_by_b;
static unsigned int held_when_asked;  /* the buttons then */
static const BattleButton *waiting;   /* pressed while the wheel was still turning */

static int spin_steps, spin_frames;
#define SPIN_FRAMES 3 /* one place's turn on the console */

static BattleWheel wheel; /* what the wheel's task last drew */
static unsigned int wheel_read;
static int taken; /* the last press left the wheel: nothing to show until it asks again */

void skies_battle_buttons_enable(void) {
    enabled = 1;
    skies_log(SKIES_LOG_INFO, MODULE, "each battle command has its own button");
}

int skies_battle_buttons(void) { return enabled; }

/*
 * skies_battle_buttons_pad (port; --battle-buttons, called at the end of PADRead).
 * Game: none.
 * In: pad, controller 1 as the game is about to read it.
 * Out: none.
 * Side effects: notes its buttons.
 * Confirmed: tests/host/battle_buttons_tests.c.
 */
void skies_battle_buttons_pad(const struct PADStatus *pad) {
    const unsigned int now = pad->err == PAD_ERR_NONE ? pad->button : 0;
    reads++;
    if (now & ~held & PAD_BUTTON_B) {
        b_pressed_at = reads;
    }
    held = now;
}

/* Whether a press (NULL: A, on the selected command) leaves the wheel, rather than buzzing or
 * changing the weapon's colour. */
static int leaves(const BattleButton *button) {
    const int command = button == NULL ? wheel.selection : button->command;
    if (command >= 0) {
        return wheel.ready[command];
    }
    return button != NULL && (button->original == PAD_BUTTON_X || (button->original == PAD_BUTTON_B && wheel.back));
}

/*
 * skies_battle_buttons_command (port; --battle-buttons, called by battle_command_menu_task each
 * frame the command wheel takes input).
 * Game: the field battle's command wheel.
 * In: ready, 0 while the wheel is turning between two commands; the task's three button words
 *   (held, pressed, and pressed with auto-repeat).
 * Out: the command (0 to 6, its place on the wheel) whose button was pressed, or -1.
 * Side effects: takes the D-pad out of the words, so only the stick turns the wheel, and leaves
 *   in `pressed` only A and the console's button for what else was asked (B back, X status,
 *   Y the weapon's colour). A press during a turn waits for the turn to end.
 * Confirmed: tests/host/battle_buttons_tests.c.
 */
int skies_battle_buttons_command(int ready, unsigned int *held_word, unsigned int *pressed, unsigned int *repeat) {
    const BattleButton *chosen = NULL;
    unsigned int edges;
    int i;
    if (!enabled) {
        return -1;
    }
    taken = 0;
    if (reads - asked_at > 2) {
        /* The wheel has just opened, or come back from a menu: what is still held was for that. */
        held_when_asked = held;
        opened_at = reads;
        opened_by_b = reads - b_pressed_at <= GUARD_GRACE;
        waiting = NULL;
    }
    edges = held & ~held_when_asked;
    held_when_asked = held;
    asked_at = reads;

    if (held & DIRECTIONS) {
        *held_word &= ~DIRECTIONS;
        *repeat &= ~DIRECTIONS;
    }
    *pressed &= CONFIRM;
    if (held & (PAD_TRIGGER_L | PAD_TRIGGER_R)) {
        *pressed = 0;
        waiting = NULL;
        return -1;
    }
    for (i = 0; i < SKIES_BATTLE_BUTTONS; i++) {
        if (edges & skies_battle_button_table[i].bit) {
            chosen = &skies_battle_button_table[i];
            break;
        }
    }
    if (chosen != NULL && chosen->bit == PAD_BUTTON_B && opened_by_b && reads - opened_at < GUARD_GRACE) {
        chosen = NULL;
    }
    if (!ready) {
        if (chosen != NULL) {
            waiting = chosen;
        }
        return -1;
    }
    if (chosen == NULL) {
        chosen = waiting;
    }
    waiting = NULL;
    if (chosen == NULL) {
        taken = (*pressed & CONFIRM) != 0 && leaves(NULL);
        return -1;
    }
    *repeat &= ~DIRECTIONS; /* a command and a turn in one frame: the command */
    *pressed = chosen->original;
    taken = leaves(chosen);
    return chosen->command;
}

/* The wheel is to turn `steps` commands on (back, when negative), over the next frames. */
void skies_battle_buttons_spin(int steps) {
    spin_steps = steps;
    spin_frames = steps != 0 ? SPIN_FRAMES : 0;
}

/* How many thirds of a command's step the wheel turns this frame (0: none). */
int skies_battle_buttons_spin_frame(void) {
    if (spin_frames == 0) {
        return 0;
    }
    spin_frames--;
    return spin_steps;
}

/*
 * skies_battle_buttons_wheel (port; --battle-buttons, called by battle_wheel_menu_task as it
 * draws the wheel).
 * Game: the field battle's command wheel.
 * In: each command's gear, its middle in the game's 640x480 screen and whether it can be
 *   chosen; the selected command, or -1 mid-turn; how far the wide frame moves it all to the
 *   right (negative: to the left; skies_widescreen_pin_shift).
 * Out: none.
 * Side effects: kept for skies_battle_buttons_draw.
 */
void skies_battle_buttons_wheel(const float *x, const float *y, const signed char *ready, int selection, float shift) {
    int i;
    if (!enabled) {
        return;
    }
    wheel_read = reads;
    wheel.selection = selection;
    wheel.shift = shift;
    wheel.special = ready[SKIES_BATTLE_RUN] == 2;
    for (i = 0; i < SKIES_BATTLE_COMMANDS; i++) {
        wheel.x[i] = x[i];
        wheel.y[i] = y[i];
        wheel.ready[i] = ready[i] != 0;
    }
}

/* Whether there is a member to go back to, and a second colour to change to. */
void skies_battle_buttons_extras(int back, int colour) {
    wheel.back = back != 0;
    wheel.colour = colour != 0;
}

/* The wheel, while it is drawn and takes input; else NULL (a menu is open over it, or a turn
 * plays, or a press has just left it: the wheel is drawn on, turning away under its names). */
const BattleWheel *skies_battle_buttons_shown(void) {
    return enabled && !taken && reads - wheel_read <= 2 && reads - asked_at <= 2 ? &wheel : NULL;
}
