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
 * without it leaves the line out (skies_pad_menu_has_quit). "# cheats-menu options" says the same of
 * its Options line, and "# option FRAME FLAG<tab>ARGUMENTS" is an option the player changed there
 * (src/features/options), which a replay changes at that frame. Readers of the file that skip '#' lines
 * ignore them.
 *
 * The live step (src/features/graphics/live_step.c, SKIES_FPS=live=1) reads the controller
 * between the game's reads too, for the picture alone. A recording notes each change it saw as
 * "# live FRAME PAST STICKX STICKY SUBY TRIGL TRIGR": the frame of the game's last read, how far
 * past it (in ticks), and the values on the game's own scale, with the stick as the controller
 * gave it (RAWX RAWY, which a live battle reads) at the end. A replay hands them back at the
 * same places (skies_pad_now), so a session played live is shown again as it was; the game
 * itself never reads them.
 *
 * The mouse (--mouse-camera, src/features/camera/mouse_camera.c) turns the camera on foot, which no
 * GameCube pad could do as finely: a recording notes each read's turn as "# mouse FRAME YAW PITCH",
 * in the game's angle units, so a replay turns it the same whatever its options are.
 *
 * A page that turns by itself (--auto-dialogue, src/features/dialogue/auto_advance.c) has no button:
 * a recording notes it as "# dialogue FRAME", and a replay turns the page at that frame whatever its
 * options are. One whose page isn't waiting then is logged and dropped.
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
#include "../features/options/options.h"
#include "../features/savestate/save_state.h"
#include "platform.h"

#include "../features/controls/controls.h"
#include "../features/controls/mouse.h"
#include "../features/dialogue/auto_advance.h"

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
extern short dialog_window_state; /* 3 revealing a message, 4 waiting for the reader or a timer, 5 turning the page */
/* fopen(path, "w") that first renames a non-empty file there to path.N (trace.c). */
FILE *skies_open_session_file(const char *path);

static FILE *record_file;
static PADStatus recorded;
static int recorded_any;
static PadRecord *replay;
static size_t replay_count, replay_next;
static int replay_handed_back;
static int replay_menu_quit;    /* the replay says "# cheats-menu quit" */
static int replay_menu_options; /* and "# cheats-menu options" */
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

/* An automatic page turn has no pad press. Record only the actual confirmation,
 * so the replay needs neither the reading speed nor the reader's pauses. */
static unsigned int *replay_dialogue;
static size_t replay_dialogue_count, replay_dialogue_next;

/* "# option FRAME ..." lines of the replay. */
typedef struct {
    unsigned int frame;
    char *option;
} OptionRecord;
static OptionRecord *replay_options;
static size_t replay_option_count, replay_option_next;

/* "# live ..." lines of the replay, in the order written. */
typedef struct {
    unsigned int frame;
    float past;
    SkiesPadNow now;
} LiveRecord;
static LiveRecord *replay_live;
static size_t replay_live_count, replay_live_next;

/* "# mouse FRAME YAW PITCH" lines of the replay. */
typedef struct {
    unsigned int frame;
    int yaw;
    int pitch;
} MouseRecord;
static MouseRecord *replay_mouse;
static size_t replay_mouse_count, replay_mouse_next;

static unsigned int last_read_frame; /* skies_vi_frames at the game's last read */
static SkiesPadNow live_recorded;    /* what the recording holds since then */
static float replay_hand = -1.0f;    /* skies_pad_replay_hand */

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
    char line[8192]; /* an option's can hold a folder */
    size_t capacity = 0;
    size_t live_capacity = 0;
    size_t mouse_capacity = 0;
    size_t dialogue_capacity = 0;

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
        unsigned int dialogue_frame;
        if (sscanf(line, "# dialogue %u", &dialogue_frame) == 1) {
            if (replay_dialogue_count == dialogue_capacity) {
                dialogue_capacity = dialogue_capacity ? dialogue_capacity * 2 : 128;
                unsigned int *frames = realloc(replay_dialogue, dialogue_capacity * sizeof(*frames));
                if (frames == NULL) {
                    skies_log(SKIES_LOG_ERROR, "skies::pad", "--replay-pad: out of memory reading dialogue turns");
                    fclose(in);
                    return 0;
                }
                replay_dialogue = frames;
            }
            replay_dialogue[replay_dialogue_count++] = dialogue_frame;
            continue;
        }
        if (strncmp(line, "# cheats-menu quit", 18) == 0) {
            replay_menu_quit = 1;
            continue;
        }
        if (strncmp(line, "# cheats-menu options", 21) == 0) {
            replay_menu_options = 1;
            continue;
        }
        {
            OptionRecord option;
            int text = 0;
            if (sscanf(line, "# option %u %n", &option.frame, &text) == 1 && text != 0) {
                line[strcspn(line, "\r\n")] = '\0';
                option.option = strdup(line + text);
                replay_options = realloc(replay_options, (replay_option_count + 1) * sizeof(*replay_options));
                replay_options[replay_option_count++] = option;
                continue;
            }
        }
        {
            MouseRecord mouse;
            if (sscanf(line, "# mouse %u %d %d", &mouse.frame, &mouse.yaw, &mouse.pitch) == 3) {
                if (replay_mouse_count == mouse_capacity) {
                    mouse_capacity = mouse_capacity ? mouse_capacity * 2 : 1024;
                    replay_mouse = realloc(replay_mouse, mouse_capacity * sizeof(*replay_mouse));
                }
                replay_mouse[replay_mouse_count++] = mouse;
                continue;
            }
        }
        {
            LiveRecord live;
            int fields = sscanf(line, "# live %u %f %hd %hd %hd %hu %hu %hd %hd", &live.frame, &live.past,
                                &live.now.stick_x, &live.now.stick_y, &live.now.substick_y, &live.now.trigger_left,
                                &live.now.trigger_right, &live.now.raw_x, &live.now.raw_y);
            if (fields == 7) { /* a line from before the stick's own values were noted */
                live.now.raw_x = (short)(live.now.stick_x * 72 / 127);
                live.now.raw_y = (short)(live.now.stick_y * -72 / 127);
            }
            if (fields >= 7) {
                if (replay_live_count == live_capacity) {
                    live_capacity = live_capacity ? live_capacity * 2 : 1024;
                    replay_live = realloc(replay_live, live_capacity * sizeof(*replay_live));
                }
                replay_live[replay_live_count++] = live;
                continue;
            }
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

/*
 * skies_pad_menu_has_options (port; the cheats menu's Options line).
 * Game: none.
 * In: the --replay-pad file, if there is one, and whether the launcher chose the options.
 * Out: whether the menu has the line: in a replay, whether it had it when it was recorded.
 * Side effects: none.
 * Confirmed: docs/launcher.md, "In the game".
 */
int skies_pad_menu_has_options(void) { return replay != NULL ? replay_menu_options : skies_options_available(); }

/*
 * skies_pad_record_option, skies_pad_replay_option (port; the launcher's options in the game).
 * Game: none.
 * In: an option as src/features/options/options.c writes it; the presented frame (skies_vi_frames).
 * Out: replay: the next option the recording changed by this frame, or NULL.
 * Side effects: record writes "# option FRAME ..." under --record-pad; replay steps through them.
 * Confirmed: docs/launcher.md, "In the game".
 */
void skies_pad_record_option(const char *option) {
    if (record_file != NULL) {
        fprintf(record_file, "# option %u %s\n", skies_vi_frames(), option);
        fflush(record_file);
    }
}

const char *skies_pad_replay_option(void) {
    if (replay_option_next >= replay_option_count || replay_options[replay_option_next].frame > skies_vi_frames()) {
        return NULL;
    }
    return replay_options[replay_option_next++].option;
}

int skies_pad_replaying(void) { return replay != NULL && !replay_handed_back; }

/*
 * skies_pad_dialogue_confirm (port; --auto-dialogue).
 * Game: none.
 * In: due, whether the page's time is up (a replay goes by its recording instead).
 * Out: 1 when the page turns at this frame.
 * Side effects: takes the turn from the replay; writes "# dialogue FRAME" to the recording.
 * Confirmed: me103b recorded and replayed, with a state loaded during the replay, 2027-01-01.
 */
int skies_pad_dialogue_confirm(int due) {
    if (skies_pad_replaying()) {
        if (replay_dialogue_next >= replay_dialogue_count || replay_dialogue[replay_dialogue_next] != skies_vi_frames()) {
            return 0;
        }
        ++replay_dialogue_next;
        due = 1;
    }
    if (due && record_file != NULL) {
        fprintf(record_file, "# dialogue %u\n", skies_vi_frames());
        fflush(record_file);
    }
    return due;
}

static int same_pad(const PADStatus *a, const PADStatus *b) {
    return a->button == b->button && a->stickX == b->stickX && a->stickY == b->stickY &&
           a->substickX == b->substickX && a->substickY == b->substickY && a->triggerLeft == b->triggerLeft &&
           a->triggerRight == b->triggerRight && a->analogA == b->analogA && a->analogB == b->analogB;
}

/* Whether the game's last read of controller 1 was the host's controller (with the touch
 * screen's fingers) as it stood: no recording, script, autopilot or menu of ours had a hand in it. */
static int pad_as_held;

/* A read's sticks and triggers for the live step, clamped and scaled as controller_read_pads does. */
static void pad_to_now(const PADStatus *pad, SkiesPadNow *now) {
    PADStatus host[PAD_MAX_CONTROLLERS];
    float x;
    float y;
    memset(host, 0, sizeof(host));
    host[0] = *pad;
    PADClamp(host);
    x = 128.0f * ((float)host[0].stickX / 56.0f);
    y = 128.0f * (((float)host[0].stickY * -1.0f) / 56.0f);
    now->stick_x = (short)(x >= 127.0f ? 127 : x <= -128.0f ? -128 : (int)x);
    now->stick_y = (short)(y >= 127.0f ? 127 : y <= -128.0f ? -128 : (int)y);
    now->substick_y = host[0].substickY;
    now->trigger_left = host[0].triggerLeft;
    now->trigger_right = host[0].triggerRight;
    now->raw_x = pad->stickX;
    now->raw_y = pad->stickY;
}

static int same_now(const SkiesPadNow *a, const SkiesPadNow *b) {
    return a->stick_x == b->stick_x && a->stick_y == b->stick_y && a->substick_y == b->substick_y &&
           a->trigger_left == b->trigger_left && a->trigger_right == b->trigger_right && a->raw_x == b->raw_x &&
           a->raw_y == b->raw_y;
}

/* The recording's sample for a picture `past` the game's last read: 0 when it has none. */
static int replayed_now(float past, SkiesPadNow *now) {
    int found = 0;
    size_t i;
    while (replay_live_next < replay_live_count && replay_live[replay_live_next].frame < last_read_frame) {
        replay_live_next++;
    }
    for (i = replay_live_next; i < replay_live_count && replay_live[i].frame == last_read_frame &&
                               replay_live[i].past <= past + 0.0005f;
         i++) {
        *now = replay_live[i].now;
        found = 1;
    }
    if (replay_live_count == 0 && replay_hand >= 0.0f && past >= replay_hand && replay_next < replay_count &&
        replay[replay_next].frame <= last_read_frame + 2) {
        pad_to_now(&replay[replay_next].pad, now);
        found = 1;
    }
    return found;
}

/*
 * skies_pad_replay_hand (port; SKIES_FPS=livehand=<0..1>, a test of the live step).
 * Game: none.
 * In: how far past a tick the hand is taken to have moved, in ticks; below 0 for off.
 * Out: none.
 * Side effects: a --replay-pad file with no "# live" lines then gives skies_pad_now the next
 *   tick's sample (two presented frames on) from there, as a hand that moved between the game's
 *   reads would have.
 * Confirmed: read from code.
 */
void skies_pad_replay_hand(float past) { replay_hand = past; }

/*
 * skies_pad_now (port; the live step, src/features/graphics/live_step.c).
 * Game: none; between two ticks, after the host's events were polled.
 * In: how far past the game's last read the picture is, in ticks (0 to 1).
 * Out: 1 and controller 1's sticks and triggers as they stand now (the fingers on the touch
 *   controls with them), clamped and scaled as controller_read_pads does; under --replay-pad,
 *   as they stood there when recorded, if the recording has a sample. 0 when the game's last
 *   read was not the host's controller alone, so that a recording or a menu is not given what
 *   a hand does meanwhile.
 * Side effects: none on the game: its pads are read at its next tick. Under --record-pad, a
 *   change since the last sample is noted.
 * Confirmed: read from code.
 */
int skies_pad_now(float past, SkiesPadNow *now) {
    PADStatus host[PAD_MAX_CONTROLLERS];
    if (skies_pad_replaying()) {
        return replayed_now(past, now);
    }
    if (!pad_as_held) {
        return 0;
    }
    memset(host, 0, sizeof(host));
    PADRead(host);
    skies_touch_pad_peek(&host[0]);
    if (host[0].err != PAD_ERR_NONE) {
        return 0;
    }
    pad_to_now(&host[0], now);
    if (record_file != NULL && !same_now(&live_recorded, now)) {
        live_recorded = *now;
        fprintf(record_file, "# live %u %.3f %d %d %d %u %u %d %d\n", last_read_frame, past, now->stick_x, now->stick_y,
                now->substick_y, now->trigger_left, now->trigger_right, now->raw_x, now->raw_y);
        fflush(record_file);
    }
    return 1;
}

/* The mouse's turn of the camera on foot at this read: the replay's, or the hand's, which has it
 * while nothing else has controller 1 (a script, a menu of the port's). */
static void read_mouse(int players) {
    int yaw = 0;
    int pitch = 0;
    const int replaying = skies_pad_replaying();

    if (!skies_mouse_camera_read(players && press_count == 0 && !replaying, &yaw, &pitch)) {
        yaw = pitch = 0;
    }
    if (replaying) {
        while (replay_mouse_next < replay_mouse_count && replay_mouse[replay_mouse_next].frame <= skies_vi_frames()) {
            yaw += replay_mouse[replay_mouse_next].yaw;
            pitch += replay_mouse[replay_mouse_next].pitch;
            replay_mouse_next++;
        }
    } else if (record_file != NULL && (yaw != 0 || pitch != 0)) {
        fprintf(record_file, "# mouse %u %d %d\n", skies_vi_frames(), yaw, pitch);
        fflush(record_file);
    }
    skies_mouse_camera_turn(yaw, pitch, replaying);
}

/*
 * skies_pad_mouse_between (port; the live step, src/features/graphics/live_step.c).
 * Game: none; between two ticks, after the host's events were polled.
 * In: how far past the game's last read the picture is, in ticks (0 to 1).
 * Out: 1 with how far the mouse has turned the ship's camera since that read, in the game's angle units:
 *   the hand's, or that part of the turn a replay gives at the next one.
 * Side effects: none: the game's next read takes it.
 * Confirmed: read from code.
 */
int skies_pad_mouse_between(float past, float *yaw, float *pitch) {
    size_t next;

    *yaw = *pitch = 0.0f;
    if (!skies_pad_replaying()) {
        return pad_as_held && skies_mouse_camera_between(1, yaw, pitch);
    }
    for (next = replay_mouse_next; next < replay_mouse_count && replay_mouse[next].frame <= last_read_frame + 1; next++) {
        *yaw += (float)replay_mouse[next].yaw * past;
        *pitch += (float)replay_mouse[next].pitch * past;
    }
    return skies_mouse_camera_between(0, yaw, pitch);
}

/* PADRead */
u32 fn_8024084C(GamePADStatus *game) {
    PADStatus host[PAD_MAX_CONTROLLERS];
    PADStatus held;
    int taken = 0;
    u32 result;

    skies_controls_apply_default(); /* the default keys, unless the player saved their own */
    memset(host, 0, sizeof(host));
    result = PADRead(host);
    if (skies_touch_pad(&host[0])) { /* the touch controls (src/features/controls/touch_controls.cpp) */
        result |= PAD_CHAN0_BIT;
    }
    held = host[0];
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
        while (replay_dialogue_next < replay_dialogue_count && replay_dialogue[replay_dialogue_next] < frame) {
            /* Never apply a missed page turn to a later page. */
            skies_log(SKIES_LOG_WARNING, "skies::pad",
                      "--replay-pad: no page was waiting at frame %u for the recording's page turn",
                      replay_dialogue[replay_dialogue_next++]);
        }
        if (replay_next < replay_count || replay_mouse_next < replay_mouse_count ||
            replay_dialogue_next < replay_dialogue_count || replay_pad.button != 0 || replay_pad.stickX != 0 ||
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
        taken = 1;
        /* The dialogue log has controller 1 (src/features/dialogue/dialogue_log.cpp): the game
         * sees it released, and so does --record-pad, so a recording replays the same
         * without the log. */
        host[0].button = 0;
        host[0].stickX = host[0].stickY = host[0].substickX = host[0].substickY = 0;
        host[0].triggerLeft = host[0].triggerRight = host[0].analogA = host[0].analogB = 0;
    }
    if (skies_save_state_pad(&host[0])) {
        taken = 1;
        /* The save states' slots have controller 1 (src/features/savestate/save_state_slots.cpp):
         * the game sees it released, and so does --record-pad. */
        host[0].button = 0;
        host[0].stickX = host[0].stickY = host[0].substickX = host[0].substickY = 0;
        host[0].triggerLeft = host[0].triggerRight = host[0].analogA = host[0].analogB = 0;
    }
    if (skies_photo_pad(&host[0])) {
        taken = 1;
        /* Photo mode has controller 1 (src/features/photo/photo_mode.cpp): the game sees it
         * released, and so does --record-pad, so a recording replays the same without it. */
        host[0].button = 0;
        host[0].stickX = host[0].stickY = host[0].substickX = host[0].substickY = 0;
        host[0].triggerLeft = host[0].triggerRight = host[0].analogA = host[0].analogB = 0;
    }
    /* --mouse-camera: a click, as a press a recording keeps. It leaves the sticks the hand's, for the live step. */
    if (skies_mouse_scripted()) {
        skies_mouse_script(skies_vi_frames());
    }
    held.button |= (u16)skies_mouse_click_pad(
        &host[0], !taken && (skies_mouse_scripted() || (press_count == 0 && !skies_pad_replaying())));
    /* --battle-bar (src/features/controls/battle_bar.c): what was clicked, as presses a recording keeps. */
    skies_battle_bar_pad(&host[0], !taken && press_count == 0 && !skies_pad_replaying());
    if (record_file != NULL && (!recorded_any || !same_pad(&recorded, &host[0]))) {
        if (!recorded_any && skies_pad_menu_has_quit()) {
            fputs("# cheats-menu quit\n", record_file);
        }
        if (!recorded_any && skies_pad_menu_has_options()) {
            fputs("# cheats-menu options\n", record_file);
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
        taken = 1;
        /* The cheats menu has controller 1 (cheat_menu.cpp): the game sees it released. */
        host[0].button = 0;
        host[0].stickX = host[0].stickY = host[0].substickX = host[0].substickY = 0;
        host[0].triggerLeft = host[0].triggerRight = host[0].analogA = host[0].analogB = 0;
    }
    if (skies_auto_dialogue_enabled()) {
        const int reading = dialog_window_state >= 3 && dialog_window_state <= 5;
        skies_auto_dialogue_input(!reading || taken || skies_pad_replaying(), skies_auto_dialogue_shortcut());
    }
    pad_as_held = !taken && press_count == 0 && !skies_pad_replaying() && same_pad(&held, &host[0]);
    read_mouse(!taken);
    last_read_frame = skies_vi_frames();
    pad_to_now(&host[0], &live_recorded);
    if (skies_live_battle_pad(&host[0])) {
        /* --live-battles reads controller 1 itself in a battle (src/features/live_battle):
         * the game sees it released, and the live step reads on for the battle's leader. */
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

/* Save states (src/features/savestate): where a replayed recording has got to, so a test that
 * loads a state plays the same input again. */
void skies_state_pad(SkiesState *state) {
    SKIES_STATE_VALUE(state, replay_next);
    SKIES_STATE_VALUE(state, replay_pad);
    SKIES_STATE_VALUE(state, replay_handed_back);
    SKIES_STATE_VALUE(state, replay_ff_next);
    SKIES_STATE_VALUE(state, replay_option_next);
    SKIES_STATE_VALUE(state, replay_dialogue_next);
    SKIES_STATE_VALUE(state, replay_live_next);
    SKIES_STATE_VALUE(state, replay_mouse_next);
}
