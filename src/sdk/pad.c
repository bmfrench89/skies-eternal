/*
 * PAD adapters (the bridge lists PADRead because PADStatus's size differs).
 *
 * The game reads four controllers into GameCube-sized PADStatus records (12 bytes:
 * button, the four stick axes, two triggers, two analog buttons and the error code).
 * Aurora's records carry an extra word for host buttons, so the adapter reads into
 * host records and copies the GameCube fields across; PADClamp copies them back.
 *
 * For unattended runs, --press adds scripted buttons to controller 1 at given frames
 * (skies_pad_script, platform.h), on top of whatever the host controller reports.
 * UP/DOWN/LEFT/RIGHT are the D-pad; SUP/SDOWN/SLEFT/SRIGHT push the main stick to
 * STICK_PUSH (Dolphin's 0.7), which is how the ship sails on the world map. L and R
 * also press their analog triggers fully, as a real click does.
 *
 * --record-pad <file> writes controller 1 as the game reads it, one line per change:
 * "FRAME BUTTONS STICKX STICKY SUBX SUBY TRIGL TRIGR ANALOGA ANALOGB" (presented frame,
 * buttons in hex, the rest decimal). --replay-pad <file> plays such a file back as
 * controller 1 in place of the host's, so a session someone played (under --fast,
 * paced with --pace) replays exactly. Once the file is played out and its last line
 * released everything, the host's controller takes over.
 *
 * Fast-forward (src/features/fastforward, docs/fast-forward.md) changes how many sound
 * frames the game makes a tick, so a recording notes each change of its speed as a comment
 * line, "# fast-forward FRAME SPEED", and a replay plays those back with the buttons
 * (skies_pad_replay_fast_forward). The line "# cheats-menu quit" before the first change says the
 * cheats menu had its Quit game line, which moves where Up and Down wrap; a replay of a file
 * without it leaves the line out (skies_pad_menu_has_quit). Readers of the file that skip '#' lines ignore them.
 *
 * The touch controls (src/features/controls/touch_controls.cpp) add what a touch screen's fingers
 * hold to controller 1 first, so everything after reads them as the controller's.
 *
 * Aurora reads the keyboard only once key bindings are set, either saved by the player
 * (keyboard_bindings.dat in the user folder, which the launcher's Controls section writes)
 * or set by the app. When none are saved, controller 1 gets the default keyboard layout
 * (src/features/controls, docs/controls.md), so the game plays without a controller.
 */

#include "bridge.h"
#include "platform.h"

#include "../features/controls/controls.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    unsigned int frame;
    unsigned int hold;
    u32 buttons; /* PAD bits, and the STICK_ flags above them */
} Press;

#define STICK_UP 0x10000u
#define STICK_DOWN 0x20000u
#define STICK_LEFT 0x40000u
#define STICK_RIGHT 0x80000u
#define STICK_PUSH 72

typedef struct {
    unsigned int frame;
    PADStatus pad;
} PadRecord;

int skies_autopilot_pad(PADStatus *pad); /* autopilot.c */
int skies_pilot_pad(PADStatus *pad);     /* pilot.c */
/* fopen(path, "w") that first renames a non-empty file there to path.N (trace.c). */
FILE *skies_open_session_file(const char *path);

static FILE *record_file;
static PADStatus recorded;
static int recorded_any;
static PadRecord *replay;
static size_t replay_count, replay_next;
static int replay_handed_back;
static int replay_menu_quit; /* the replay says "# cheats-menu quit" */
static int replay_then_pace;

void skies_pad_pace_after_replay(void) { replay_then_pace = 1; }
static PADStatus replay_pad;

/* "# fast-forward FRAME SPEED" lines of the replay: from FRAME on, SPEED (1 is off). */
typedef struct {
    unsigned int frame;
    unsigned int speed;
} FastForwardRecord;
static FastForwardRecord *replay_ff;
static size_t replay_ff_count, replay_ff_next;
static unsigned int replay_ff_speed = 1;

static Press presses[8192]; /* a route that presses A every 20 frames passes 1,024 entries by frame 40000 */
static int press_count;

static const struct {
    const char *name;
    u32 bit;
} button_names[] = {
    {"A", PAD_BUTTON_A},       {"B", PAD_BUTTON_B},         {"X", PAD_BUTTON_X},
    {"Y", PAD_BUTTON_Y},       {"Z", PAD_TRIGGER_Z},        {"L", PAD_TRIGGER_L},
    {"R", PAD_TRIGGER_R},      {"START", PAD_BUTTON_START}, {"UP", PAD_BUTTON_UP},
    {"DOWN", PAD_BUTTON_DOWN}, {"LEFT", PAD_BUTTON_LEFT},   {"RIGHT", PAD_BUTTON_RIGHT},
    {"SUP", STICK_UP},         {"SDOWN", STICK_DOWN},       {"SLEFT", STICK_LEFT},
    {"SRIGHT", STICK_RIGHT},
};

int skies_pad_script(const char *script) {
    const char *cursor = script;

    while (*cursor != '\0') {
        Press press = {.hold = 4};
        char *end;

        if (press_count == (int)(sizeof(presses) / sizeof(presses[0]))) {
            skies_log(SKIES_LOG_ERROR, "skies::pad", "--press: more than %d entries", press_count);
            return 0;
        }
        press.frame = (unsigned int)strtoul(cursor, &end, 10);
        if (end == cursor || *end != ':') {
            skies_log(SKIES_LOG_ERROR, "skies::pad", "--press: expected FRAME:BUTTONS at \"%s\"", cursor);
            return 0;
        }
        cursor = end + 1;
        for (;;) {
            size_t length = strcspn(cursor, "+:,");
            size_t i;

            for (i = 0; i < sizeof(button_names) / sizeof(button_names[0]); i++) {
                if (strlen(button_names[i].name) == length && strncmp(cursor, button_names[i].name, length) == 0) {
                    press.buttons |= button_names[i].bit;
                    break;
                }
            }
            if (i == sizeof(button_names) / sizeof(button_names[0])) {
                skies_log(SKIES_LOG_ERROR, "skies::pad", "--press: unknown button at \"%s\"", cursor);
                return 0;
            }
            cursor += length;
            if (*cursor != '+') {
                break;
            }
            cursor++;
        }
        if (*cursor == ':') {
            press.hold = (unsigned int)strtoul(cursor + 1, &end, 10);
            cursor = end;
        }
        presses[press_count++] = press;
        if (*cursor == ',') {
            cursor++;
        } else if (*cursor != '\0') {
            skies_log(SKIES_LOG_ERROR, "skies::pad", "--press: unexpected \"%s\"", cursor);
            return 0;
        }
    }
    return 1;
}

static u32 scripted_buttons(void) {
    unsigned int frame = skies_vi_frames();
    u32 buttons = 0;
    int i;

    for (i = 0; i < press_count; i++) {
        if (frame >= presses[i].frame && frame < presses[i].frame + presses[i].hold) {
            buttons |= presses[i].buttons;
        }
    }
    return buttons;
}

typedef struct GamePADStatus {
    u16 button;
    s8 stickX;
    s8 stickY;
    s8 substickX;
    s8 substickY;
    u8 triggerLeft;
    u8 triggerRight;
    u8 analogA;
    u8 analogB;
    s8 err;
    u8 pad;
} GamePADStatus;

_Static_assert(sizeof(GamePADStatus) == 12, "PADStatus is 12 bytes on the GameCube");

static void to_game(GamePADStatus *game, const PADStatus *host) {
    int i;

    for (i = 0; i < PAD_MAX_CONTROLLERS; i++) {
        game[i].button = host[i].button;
        game[i].stickX = host[i].stickX;
        game[i].stickY = host[i].stickY;
        game[i].substickX = host[i].substickX;
        game[i].substickY = host[i].substickY;
        game[i].triggerLeft = host[i].triggerLeft;
        game[i].triggerRight = host[i].triggerRight;
        game[i].analogA = host[i].analogA;
        game[i].analogB = host[i].analogB;
        game[i].err = host[i].err;
    }
}

int skies_pad_record(const char *path) {
    record_file = skies_open_session_file(path);
    if (record_file == NULL) {
        skies_log(SKIES_LOG_ERROR, "skies::pad", "--record-pad: cannot write %s", path);
        return 0;
    }
    return 1;
}

int skies_pad_replay(const char *path) {
    FILE *in = fopen(path, "r");
    char line[256];
    size_t capacity = 0;

    if (in == NULL) {
        skies_log(SKIES_LOG_ERROR, "skies::pad", "--replay-pad: cannot read %s", path);
        return 0;
    }
    while (fgets(line, sizeof(line), in) != NULL) {
        PadRecord record;
        unsigned int button;
        int v[8];
        memset(&record, 0, sizeof(record));
        {
            FastForwardRecord ff;
            if (sscanf(line, "# fast-forward %u %u", &ff.frame, &ff.speed) == 2) {
                replay_ff = realloc(replay_ff, (replay_ff_count + 1) * sizeof(*replay_ff));
                replay_ff[replay_ff_count++] = ff;
                continue;
            }
        }
        if (strncmp(line, "# cheats-menu quit", 18) == 0) {
            replay_menu_quit = 1;
            continue;
        }
        if (line[0] == '#' || sscanf(line, "%u %x %d %d %d %d %d %d %d %d", &record.frame, &button, &v[0], &v[1],
                                     &v[2], &v[3], &v[4], &v[5], &v[6], &v[7]) != 10) {
            continue;
        }
        record.pad.button = (u16)button;
        record.pad.stickX = (s8)v[0];
        record.pad.stickY = (s8)v[1];
        record.pad.substickX = (s8)v[2];
        record.pad.substickY = (s8)v[3];
        record.pad.triggerLeft = (u8)v[4];
        record.pad.triggerRight = (u8)v[5];
        record.pad.analogA = (u8)v[6];
        record.pad.analogB = (u8)v[7];
        if (replay_count == capacity) {
            capacity = capacity ? capacity * 2 : 1024;
            replay = realloc(replay, capacity * sizeof(*replay));
        }
        replay[replay_count++] = record;
    }
    fclose(in);
    skies_log(SKIES_LOG_INFO, "skies::pad", "--replay-pad: %zu changes from %s", replay_count, path);
    return 1;
}

/*
 * skies_pad_record_fast_forward (port; --record-pad with fast-forward).
 * Game: none.
 * In: speed, the game's speed from the next tick on (1 is the console's).
 * Out: none.
 * Side effects: under --record-pad, writes "# fast-forward FRAME SPEED" (FRAME the presented
 *   frame, skies_vi_frames) to the recording.
 * Confirmed: Mac runs, 2026-11-26 (docs/fast-forward.md).
 */
void skies_pad_record_fast_forward(unsigned int speed) {
    if (record_file == NULL) {
        return;
    }
    fprintf(record_file, "# fast-forward %u %u\n", skies_vi_frames(), speed);
    fflush(record_file);
}

/*
 * skies_pad_replay_fast_forward (port; --replay-pad with fast-forward).
 * Game: none.
 * In: the presented frame (skies_vi_frames).
 * Out: 1 and *speed, the speed the recording held from this frame, while a replay is playing
 *   (it has lines left, or still holds a button); 0 once the host's controller has taken over
 *   or with no replay.
 * Side effects: steps through the replay's fast-forward lines.
 * Confirmed: Mac runs, 2026-11-26 (docs/fast-forward.md).
 */
int skies_pad_replay_fast_forward(unsigned int *speed) {
    unsigned int frame = skies_vi_frames();
    if (replay == NULL || replay_handed_back) {
        return 0;
    }
    while (replay_ff_next < replay_ff_count && replay_ff[replay_ff_next].frame <= frame) {
        replay_ff_speed = replay_ff[replay_ff_next++].speed;
    }
    *speed = replay_ff_speed;
    return 1;
}

/*
 * skies_pad_menu_has_quit (port; the cheats menu's Quit game line).
 * Game: none.
 * In: the --replay-pad file, if there is one.
 * Out: 0 for the whole session when the file was recorded before the menu had the line, so its
 *   presses land on the lines they landed on then; otherwise 1.
 * Side effects: none.
 * Confirmed: Mac runs, 2026-12-23: a replay with the line quits on the recording's frame, and one
 *   without it wraps from the second line to the first (docs/cheats.md "Quit game").
 */
int skies_pad_menu_has_quit(void) { return replay == NULL || replay_menu_quit; }

int skies_pad_replaying(void) { return replay != NULL && !replay_handed_back; }

static int same_pad(const PADStatus *a, const PADStatus *b) {
    return a->button == b->button && a->stickX == b->stickX && a->stickY == b->stickY &&
           a->substickX == b->substickX && a->substickY == b->substickY && a->triggerLeft == b->triggerLeft &&
           a->triggerRight == b->triggerRight && a->analogA == b->analogA && a->analogB == b->analogB;
}

/* PADRead */
u32 fn_8024084C(GamePADStatus *game) {
    PADStatus host[PAD_MAX_CONTROLLERS];
    u32 result;

    skies_controls_apply_default(); /* the default keys, unless the player saved their own */
    memset(host, 0, sizeof(host));
    result = PADRead(host);
    if (skies_touch_pad(&host[0])) { /* the touch controls (src/features/controls/touch_controls.cpp) */
        result |= PAD_CHAN0_BIT;
    }
    if (press_count != 0) {
        /* A script stands in for controller 1, so it reads as connected throughout. */
        u32 scripted = scripted_buttons();
        host[0].button |= (u16)scripted;
        if (scripted & STICK_UP) {
            host[0].stickY = STICK_PUSH;
        } else if (scripted & STICK_DOWN) {
            host[0].stickY = -STICK_PUSH;
        }
        if (scripted & STICK_RIGHT) {
            host[0].stickX = STICK_PUSH;
        } else if (scripted & STICK_LEFT) {
            host[0].stickX = -STICK_PUSH;
        }
        /* A trigger's click comes with the trigger fully pressed, and the game reads the
         * analog value: the world map sails while R's is high (Dolphin, frame 34,602). */
        if (scripted & PAD_TRIGGER_R) {
            host[0].triggerRight = 0xFF;
        }
        if (scripted & PAD_TRIGGER_L) {
            host[0].triggerLeft = 0xFF;
        }
        host[0].err = PAD_ERR_NONE;
        result |= PAD_CHAN0_BIT;
    }
    if (replay != NULL) {
        unsigned int frame = skies_vi_frames();
        while (replay_next < replay_count && replay[replay_next].frame <= frame) {
            replay_pad = replay[replay_next++].pad;
        }
        if (replay_next < replay_count || replay_pad.button != 0 || replay_pad.stickX != 0 ||
            replay_pad.stickY != 0 || replay_pad.substickX != 0 || replay_pad.substickY != 0) {
            host[0] = replay_pad;
            host[0].err = PAD_ERR_NONE;
            result |= PAD_CHAN0_BIT;
        } else if (!replay_handed_back) {
            /* The file is played out and its last line released everything: the host's
             * controller takes over, so a replay can bring someone to a scene to play on. */
            replay_handed_back = 1;
            if (replay_then_pace) {
                skies_pace_enable();
            }
            skies_log(SKIES_LOG_INFO, "skies::pad", "--replay-pad: played out at frame %u; the controller takes over",
                      frame);
        }
    }
    if (skies_autopilot_pad(&host[0])) {
        result |= PAD_CHAN0_BIT;
    }
    if (skies_pilot_pad(&host[0])) { /* --route (src/devtools/pilot.c) */
        result |= PAD_CHAN0_BIT;
    }
    if (skies_dialogue_log_pad(&host[0])) {
        /* The dialogue log has controller 1 (src/features/dialogue/dialogue_log.cpp): the game
         * sees it released, and so does --record-pad, so a recording replays the same
         * without the log. */
        host[0].button = 0;
        host[0].stickX = host[0].stickY = host[0].substickX = host[0].substickY = 0;
        host[0].triggerLeft = host[0].triggerRight = host[0].analogA = host[0].analogB = 0;
    }
    if (skies_photo_pad(&host[0])) {
        /* Photo mode has controller 1 (src/features/photo/photo_mode.cpp): the game sees it
         * released, and so does --record-pad, so a recording replays the same without it. */
        host[0].button = 0;
        host[0].stickX = host[0].stickY = host[0].substickX = host[0].substickY = 0;
        host[0].triggerLeft = host[0].triggerRight = host[0].analogA = host[0].analogB = 0;
    }
    if (record_file != NULL && (!recorded_any || !same_pad(&recorded, &host[0]))) {
        if (!recorded_any && skies_pad_menu_has_quit()) {
            fputs("# cheats-menu quit\n", record_file);
        }
        recorded = host[0];
        recorded_any = 1;
        fprintf(record_file, "%u %04x %d %d %d %d %d %d %d %d\n", skies_vi_frames(), host[0].button, host[0].stickX,
                host[0].stickY, host[0].substickX, host[0].substickY, host[0].triggerLeft, host[0].triggerRight,
                host[0].analogA, host[0].analogB);
        fflush(record_file);
    }
    skies_spell_skip_pad(&host[0]); /* --skip-spells: the game never sees Start during a spell */
    if (skies_cheat_menu_pad(&host[0])) {
        /* The cheats menu has controller 1 (cheat_menu.cpp): the game sees it released. */
        host[0].button = 0;
        host[0].stickX = host[0].stickY = host[0].substickX = host[0].substickY = 0;
        host[0].triggerLeft = host[0].triggerRight = host[0].analogA = host[0].analogB = 0;
    }
    if (skies_live_battle_pad(&host[0])) {
        /* --live-battles reads controller 1 itself in a battle (src/features/live_battle):
         * the game sees it released. */
        host[0].button = 0;
        host[0].stickX = host[0].stickY = host[0].substickX = host[0].substickY = 0;
        host[0].triggerLeft = host[0].triggerRight = host[0].analogA = host[0].analogB = 0;
    }
    skies_battle_buttons_pad(&host[0]); /* --battle-buttons (src/features/controls/battle_buttons.c) */
    to_game(game, host);
    return result;
}

/* PADClamp */
void fn_8023FAC4(GamePADStatus *game) {
    PADStatus host[PAD_MAX_CONTROLLERS];
    int i;

    memset(host, 0, sizeof(host));
    for (i = 0; i < PAD_MAX_CONTROLLERS; i++) {
        host[i].button = game[i].button;
        host[i].stickX = game[i].stickX;
        host[i].stickY = game[i].stickY;
        host[i].substickX = game[i].substickX;
        host[i].substickY = game[i].substickY;
        host[i].triggerLeft = game[i].triggerLeft;
        host[i].triggerRight = game[i].triggerRight;
        host[i].analogA = game[i].analogA;
        host[i].analogB = game[i].analogB;
        host[i].err = game[i].err;
    }
    PADClamp(host);
    to_game(game, host);
}
