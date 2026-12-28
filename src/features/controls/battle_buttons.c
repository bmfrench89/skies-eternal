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
 * A ship battle's wheel (ship_command_list_cursor_step, src/game/shipbattle/ship_turns.c, and
 * ship_command_wheel_draw) has the same, with the ship's commands:
 *
 *   A      the command the wheel shows     Z            the special cannon
 *   B      Guard                           D-pad up     Focus
 *   X      Items                           D-pad down   Run
 *   Y      Magic                           D-pad left   back to the member before
 *                                          D-pad right  the crew's commands
 *
 * and then the turn's grid, where the command is given its round: the D-pad places it there in
 * one press, left, down, up, right for rounds 1 to 4, or left, down, right for a party of three
 * (skies_battle_buttons_round). A cannon that fires over several rounds, or lands in a later one,
 * asks for its last round the same way; the next turn's rounds have the same buttons. The stick
 * and A place it as they always did.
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

/* The ship battle's, by their place on its wheel (docs/game/ship-battles.md). */
const BattleButton skies_ship_button_table[SKIES_SHIP_BUTTONS] = {
    {PAD_BUTTON_B, SKIES_CONTROL_B, 2, 0},              /* Guard */
    {PAD_BUTTON_X, SKIES_CONTROL_X, 1, 0},              /* Items */
    {PAD_BUTTON_Y, SKIES_CONTROL_Y, 4, 0},              /* Magic */
    {PAD_TRIGGER_Z, SKIES_CONTROL_Z, 6, 0},             /* the special cannon */
    {PAD_BUTTON_UP, SKIES_CONTROL_DPAD_UP, 5, 0},       /* Focus */
    {PAD_BUTTON_DOWN, SKIES_CONTROL_DPAD_DOWN, 0, 0},   /* Run */
    {PAD_BUTTON_RIGHT, SKIES_CONTROL_DPAD_RIGHT, 7, 0}, /* the crew's commands */
    {PAD_BUTTON_LEFT, SKIES_CONTROL_DPAD_LEFT, -1, PAD_BUTTON_B},
};

/* The D-pad's buttons for a turn's rounds, by how many it has (the party's size): left, down, up,
 * right, as DDR lays its arrows out (Endymion, 2026-12-23), and the last round is always right.
 * The ones after the turn's rounds are spare. */
static const BattleButton left = {PAD_BUTTON_LEFT, SKIES_CONTROL_DPAD_LEFT, -1, 0};
static const BattleButton down = {PAD_BUTTON_DOWN, SKIES_CONTROL_DPAD_DOWN, -1, 0};
static const BattleButton up = {PAD_BUTTON_UP, SKIES_CONTROL_DPAD_UP, -1, 0};
static const BattleButton right = {PAD_BUTTON_RIGHT, SKIES_CONTROL_DPAD_RIGHT, -1, 0};
static const BattleButton *const round_buttons[SKIES_ROUND_BUTTONS][SKIES_ROUND_BUTTONS] = {
    {&left, &down, &up, &right},
    {&left, &right, &down, &up},
    {&left, &down, &right, &up},
    {&left, &down, &up, &right},
};

/* B leaves the spell, item and target menus, so a B too many there would land on Guard once the
 * wheel is back and spend the turn. For this many reads (30 a second) after the wheel comes
 * back from a B, B does nothing. */
#define GUARD_GRACE 10

#include "../savestate/kept_begin.h" /* save states keep the wheel's and the grid's presses */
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

static unsigned int direction;    /* the D-pad's last press, or 0 once it has been used */
static unsigned int direction_at; /* the read it went down at */
static unsigned int chose_at;     /* the read another button last did, or a command was taken */

static BattleGrid grid; /* what the grid last asked about */
static unsigned int grid_read;

static BattleWheel wheel; /* what the wheel's task last drew */
static unsigned int wheel_read;
static int taken; /* the last press left the wheel: nothing to show until it asks again */
#include "../savestate/kept_end.h"

void skies_battle_buttons_enable(int on) {
    enabled = on;
    if (on) {
        skies_log(SKIES_LOG_INFO, MODULE, "each battle command has its own button");
    }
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
    const unsigned int edges = now & ~held;
    reads++;
    if (edges & PAD_BUTTON_B) {
        b_pressed_at = reads;
    }
    if (edges & DIRECTIONS) {
        direction = edges & DIRECTIONS;
        direction_at = reads;
    }
    if (edges & ~DIRECTIONS) {
        chose_at = reads;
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

/* What was pressed on a wheel with these buttons (skies_battle_buttons_command, and
 * skies_battle_buttons_ship_command, whose words have no `held`: NULL). */
static int wheel_command(const BattleButton *buttons, int count, int ready, unsigned int *held_word,
                         unsigned int *pressed, unsigned int *repeat) {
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
        if (held_word != NULL) {
            *held_word &= ~DIRECTIONS;
        }
        *repeat &= ~DIRECTIONS;
    }
    *pressed &= CONFIRM;
    if (held & (PAD_TRIGGER_L | PAD_TRIGGER_R)) {
        *pressed = 0;
        waiting = NULL;
        return -1;
    }
    for (i = 0; i < count; i++) {
        if (edges & buttons[i].bit) {
            chosen = &buttons[i];
            break;
        }
    }
    if (chosen != NULL && chosen->bit == PAD_BUTTON_B && opened_by_b && reads - opened_at < GUARD_GRACE) {
        chosen = NULL;
    }
    if (chosen != NULL) {
        chose_at = reads; /* this press is the wheel's, not the grid's */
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
    return wheel_command(skies_battle_button_table, SKIES_BATTLE_BUTTONS, ready, held_word, pressed, repeat);
}

/*
 * skies_battle_buttons_ship_command (port; --battle-buttons, called by
 * ship_command_list_cursor_step each frame the ship battle's wheel is up).
 * Game: the ship battle's command wheel.
 * In: ready, 0 while the wheel is turning; the pad's pressed and auto-repeat words.
 * Out: the command (0 to 7, its place on the wheel) whose button was pressed, or -1.
 * Side effects: as skies_battle_buttons_command: only the stick is left in `repeat`, and only A
 *   and B (back, for the D-pad's left) in `pressed`.
 * Confirmed: tests/host/battle_buttons_tests.c.
 */
int skies_battle_buttons_ship_command(int ready, unsigned int *pressed, unsigned int *repeat) {
    return wheel_command(skies_ship_button_table, SKIES_SHIP_BUTTONS, ready, NULL, pressed, repeat);
}

/* The button of each round in `open`: its own, which is the same in the next turn, or, once an
 * earlier round has that, one of the turn's spares. A round past those has none. */
static void round_layout(int turn, unsigned int open, const BattleButton *given[SKIES_GRID_ROUNDS]) {
    const BattleButton *const *buttons;
    unsigned int used = 0;
    int i, spare;
    turn = turn < 1 ? 1 : turn > SKIES_ROUND_BUTTONS ? SKIES_ROUND_BUTTONS : turn;
    buttons = round_buttons[turn - 1];
    for (i = 0; i < SKIES_GRID_ROUNDS; i++) {
        const BattleButton *button = buttons[i % turn];
        given[i] = NULL;
        if ((open & (1u << i)) == 0) {
            continue;
        }
        for (spare = turn; (used & button->bit) != 0 && spare < SKIES_ROUND_BUTTONS; spare++) {
            button = buttons[spare];
        }
        if ((used & button->bit) == 0) {
            used |= button->bit;
            given[i] = button;
        }
    }
}

/*
 * skies_battle_buttons_round (port; --battle-buttons, called by the ship battle's round pickers
 * each frame).
 * Game: the ship battle's turn grid, as a command is given its round.
 * In: the pad's pressed word; turn, how many rounds a turn has; open, a bit for each round the
 *   command can have.
 * Out: the round whose button was pressed, SKIES_ROUND_NONE when none was, or SKIES_ROUND_REFUSED
 *   when it is no open round's.
 * Side effects: takes the D-pad out of `pressed`, so only the stick steps the cursor. A press
 *   counts once, and only if it came after the button that opened the grid: one that was
 *   scrolling the list before it is that list's, one made while the grid opens is not lost.
 * Confirmed: tests/host/battle_buttons_tests.c.
 */
int skies_battle_buttons_round(unsigned int *pressed, int turn, unsigned int open) {
    const BattleButton *given[SKIES_GRID_ROUNDS];
    const unsigned int bits = direction;
    int i;
    if (!enabled) {
        return SKIES_ROUND_NONE;
    }
    if (held & DIRECTIONS) {
        *pressed &= ~DIRECTIONS;
    }
    if (bits == 0 || (int)(direction_at - chose_at) <= 0) {
        return SKIES_ROUND_NONE;
    }
    direction = 0;
    if (held & (PAD_TRIGGER_L | PAD_TRIGGER_R)) {
        return SKIES_ROUND_NONE;
    }
    round_layout(turn, open, given);
    for (i = 0; i < SKIES_GRID_ROUNDS; i++) {
        if (given[i] != NULL && (bits & given[i]->bit) != 0) {
            grid.shown = 0; /* until the grid asks again */
            return i;
        }
    }
    return SKIES_ROUND_REFUSED;
}

/* The grid is asking for a round: `turn` and `open` as for skies_battle_buttons_round, `first` to
 * `last` the ones the command covers now, on the row of `member`. */
void skies_battle_buttons_rounds(int member, int first, int last, int turn, unsigned int open) {
    grid.member = member;
    grid.first = first;
    grid.last = last;
    grid.shown = open != 0;
    round_layout(turn, open, grid.buttons);
    grid_read = reads;
}

/* The grid while it asks for a round, else NULL. */
const BattleGrid *skies_battle_buttons_grid(void) {
    return enabled && grid.shown && reads - grid_read <= 1 ? &grid : NULL;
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

static void wheel_drawn(int count, const float *x, const float *y, const signed char *there, const signed char *ready,
                        int selection, float shift) {
    int i;
    wheel_read = reads;
    wheel.count = count;
    wheel.selection = selection;
    wheel.shift = shift;
    for (i = 0; i < count; i++) {
        wheel.x[i] = x[i];
        wheel.y[i] = y[i];
        wheel.there[i] = there[i] != 0;
        wheel.ready[i] = there[i] != 0 && ready[i] != 0;
    }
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
    static const signed char all[SKIES_WHEEL_GEARS] = {1, 1, 1, 1, 1, 1, 1, 1};
    if (!enabled) {
        return;
    }
    wheel.buttons = skies_battle_button_table;
    wheel.button_count = SKIES_BATTLE_BUTTONS;
    wheel.ship = 0;
    wheel.special = ready[SKIES_BATTLE_RUN] == 2;
    wheel_drawn(SKIES_BATTLE_COMMANDS, x, y, all, ready, selection, shift);
}

/*
 * skies_battle_buttons_ship_wheel (port; --battle-buttons, called by ship_command_wheel_draw).
 * Game: the ship battle's command wheel.
 * In: as skies_battle_buttons_wheel, for its eight places; there, 0 for a gear the wheel doesn't
 *   have (no special cannon, no crew command yet).
 * Out: none.
 * Side effects: kept for skies_battle_buttons_draw and skies_battle_buttons_ship_gear.
 */
void skies_battle_buttons_ship_wheel(const float *x, const float *y, const signed char *there,
                                     const signed char *ready, int selection, float shift) {
    if (!enabled) {
        return;
    }
    wheel.buttons = skies_ship_button_table;
    wheel.button_count = SKIES_SHIP_BUTTONS;
    wheel.ship = 1;
    wheel.special = 0;
    wheel_drawn(SKIES_SHIP_COMMANDS, x, y, there, ready, selection, shift);
}

/* A gear of the ship battle's wheel: 0 not there, 1 there but not to be chosen now, 2 ready. */
int skies_battle_buttons_ship_gear(int command) {
    if (command < 0 || command >= SKIES_SHIP_COMMANDS || !wheel.ship) {
        return 0;
    }
    return wheel.there[command] + wheel.ready[command];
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
