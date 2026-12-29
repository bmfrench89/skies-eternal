/*
 * --trace-events <file>: what happened in the game, one line per event, so a recorded
 * session carries its own meaning (docs/routes.md). play.sh records it with every
 * session; tools/routes/extract.py joins it with the pad and position files to turn the
 * session into a route the pilot (pilot.c) follows.
 *
 * Every line is "frame kind fields...". The kinds:
 *
 *   mode N                    the main mode changed (main_mode: 3 title, 6 field,
 *                             7 battle, 9 credits)
 *   map N R L                 the route changed: its number (party_route +0x00), the
 *                             word at +0x04 the prototype watched (0x63 the world map,
 *                             500 and up a ship battle) and its letter (+0x08, a char)
 *   control free|held|frozen X Y Z H
 *                             the player gained or lost free control: held is the
 *                             no-control flag player_control_locked, frozen the scheduler limit
 *                             task_index_limit (a menu or an event froze the tasks); with
 *                             the player's position and heading
 *   entry N X Y Z H           the player started the area script's entry M<N> (an
 *                             object's A press, an exit volume, a route marker:
 *                             script_entry_select_number), where the player stood; an
 *                             entry started again on the next frame is not repeated
 *   ask HASH TEXT             a choice was posted (script_cmd_message_payload): the
 *                             text's FNV-1a hash and its first line, spaces as '_'
 *   answer N                  the choice was answered with option N (0 the first)
 *   message open|page|choice N|close
 *                             the dialog window opened, waits on a page for the confirm
 *                             button, offers N options, or closed (dialog_window_state)
 *   battle A B C D            a script asked for a battle (script_cmd_request_battle)
 *   phase N                   in a battle, the battle phase changed (current_battle_phase; 8 is
 *                             the game over)
 *   round N P0 P1 P2 P3 | E4 ... E10
 *                             a battle's round counter became N (fork, for balancing): each
 *                             member's HP/maximum, the party's four slots then the enemies'
 *                             seven, "-" for an empty slot; written again when the battle
 *                             ends, as round 0. The battle watch's own "round N", with
 *                             nothing after the number, says the round's order is set
 *                             (battle_watch.c)
 *   wait press                the game began waiting for the confirm button outside the
 *                             dialog window (the discovery card: script_cmd_hakken)
 *   save menu L               the card menu opened to save (card_menu_open_to_save)
 *   save done N               the card menu finished (card_menu_result: 1 saved, 2 loaded or
 *                             cancelled)
 *   player ship|foot          the player is the ship (flown) or on foot, at each change
 *   floor Z [off]             on foot, the floor's encounter zone (floor_encounter_zone, 0 none)
 *                             or the flag that turns random battles off (0x401) changed
 *   act ground|ladder|rope|bars X Y Z H
 *                             the player's action state (+0x170) changed class
 *   jump X Y Z                the player moved more than 50 units in one frame without
 *                             the route changing (a warp inside one route)
 *   flag +N | flag -N         event flag N (the bit array event_flag_bits) was set or cleared
 *   flags loaded DIGEST       more than 64 flags changed in one frame (a load)
 *   flagword OFFSET noisy     a word of the array changed so often it is not story
 *                             state; it is no longer logged or digested
 *   waiting OPCODE KEY TAG    (fork) an entry of the script has not ended although the player
 *                             has control again: the command that is still open, a line
 *                             for each (its opcode, the object it was posted to and the
 *                             post's tag). No A press starts anything until it is answered
 *   digest HEX                the story state's digest (the flags without the noisy
 *                             words), written with every map line
 *
 * Positions are the player actor's (player_actor +0x38, heading +0x48 in 65536 to a
 * turn), as --trace-pos writes them; "-" when there is no player actor.
 *
 * The module also keeps what the pilot senses (skies_events_*): the entries started and
 * the last answer. Its per-frame step runs whether or not the file is open.
 */

#include "bot.h"
#include "platform.h"
#include "../game/include/battle_data.h"
#include "../game/include/guest.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define MODULE "skies::events"
#define FLAG_WORDS (0xD58 / 4) /* event_flag_bits is 0xD58 bytes (symbols.txt) */
#define NOISY_CHANGES 200      /* a word that changes this often is a counter, not story */
#define LOAD_BITS 64           /* more bits than this in one frame is a load */
/* Flags the story digest leaves out, because they say how a run went rather than where the
 * story is:
 * - 0x401 (bit 1 of the word at +0x80) turns random battles off; --no-encounters and the
 *   cheats menu set it again each frame after a map load clears it (cheat_menu.cpp), so it
 *   says which option a run had.
 * - 0x716 is set as the field comes back after some battles and cleared on entering the
 *   Dark Rift: session 35's replay sets it after the deck boss (frame 12,800), a pilot run
 *   with random battles after 3 of its 26, and that run reached the first ship battle with
 *   it still set, the only flag that differed (2026-12-07). Battle aftermath.
 * - 0x742 is a pulse of 2 to 14 frames as the game hands control back and sets 0x740
 *   (session 35's pilot runs: 7 times without battles, 32 with random battles on); an
 *   entry started 31 frames after a random battle took two goals' digests with it set
 *   (2026-12-08). A moment's state, not the story. */
static const unsigned int digest_left_out[] = {0x401, 0x716, 0x742};

extern int main_mode;               /* main mode */
extern unsigned char party_route[];   /* the route: number +0, word +4, letter +8 */
extern int player_control_locked;               /* 1 while the player has no free control */
extern int task_index_limit;               /* the scheduler's limit; 0x7FFFFFFF when free */
extern unsigned char *player_actor;    /* the player actor (a host pointer to its payload) */
extern short dialog_window_state;             /* the dialog window's state (message_window.c) */
/* The dialog window's state block. The game names it in message_window_to_draw only between its
 * task's step and its draw, which clears it, so at the frame boundary that is NULL;
 * message_window_task_step keeps it here as well (skies: --trace-events). */
void *skies_events_window_block;
/* The player ship's actor while its task runs (player_ship_task, skies: --trace-events): the
 * world map's ship and the ship a sky dungeon such as the Dark Rift (route 122) is flown in. */
void *skies_events_ship;
extern int current_battle_phase;               /* the battle phase */
extern unsigned int card_menu_result;      /* the card menu's completion: 1 saved, 2 loaded or cancelled */
extern unsigned short floor_encounter_zone; /* the encounter zone of the floor underfoot, 0 for none */
extern unsigned int event_flag_bits[];    /* the event flags, a bit array */
extern unsigned char battle_round_counter; /* the battle's round, from 1 (board_ai.c) */
extern SkiesBattleMember *battle_members[]; /* the battle's 12 members (battle_data.h) */

extern unsigned char field_script_state[];  /* the script engine: the open commands' records +0x10, an entry runs +0x1874 */

FILE *skies_open_session_file(const char *path); /* trace.c */

static FILE *events_file;
static unsigned int entries_started, last_entry, last_entry_frame;
static int last_answer = -1;
static unsigned int answers;
static unsigned int asks, last_ask; /* choices posted, and the last one's text hash */

/* The dialog window's state block while the window shows (its state, dialog_window_state, in 2..7),
 * else NULL: flags +0x00, choice cursor +0x1C, count +0x20, delay +0x22. */
unsigned char *skies_events_window(void) {
    return dialog_window_state >= 2 && dialog_window_state < 8 ? (unsigned char *)skies_events_window_block : NULL;
}

/* Whether the player is the ship (flown: sail, land) rather than on foot (walk). */
int skies_events_on_ship(void) {
    return player_actor != NULL && (void *)player_actor == skies_events_ship;
}

static int seen; /* the first frame's state is logged as changes from nothing */
static int last_ship = -1;
static int last_floor = -1, last_off = -1;
static int last_mode, last_number, last_route, last_letter;
static int last_control = -1;
static int last_window = -1;
static int last_phase = -1;
static int last_round = -1;
static unsigned int last_save_done;
static int last_class = -1;
static float last_position[3];
static int have_position;
static unsigned int jumps;
static unsigned int flag_shadow[FLAG_WORDS];
static unsigned short flag_changes[FLAG_WORDS];
static unsigned char flag_noisy[FLAG_WORDS];
static int flags_seen;

int skies_trace_events_open(const char *path) {
    events_file = skies_open_session_file(path);
    if (events_file == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--trace-events: cannot write %s", path);
        return 0;
    }
    return 1;
}

static void emit(const char *format, ...) SKIES_PRINTF(1, 2);

static void emit(const char *format, ...) {
    va_list args;
    if (events_file == NULL) {
        return;
    }
    fprintf(events_file, "%u ", skies_vi_frames());
    va_start(args, format);
    vfprintf(events_file, format, args);
    va_end(args);
    fputc('\n', events_file);
    fflush(events_file);
}

/* The battle members' HP and maximum, as the last battle frame left them (emit_round). */
static int round_hp[12][2];

/* Takes the members' HP; 0 while a member's maximum is not a number a battle has (the
 * first frames of a battle, before its members are made, still point at the last's). */
static int snapshot_members(void) {
    int taken[12][2];
    for (int i = 0; i < 12; i++) {
        const SkiesBattleMember *member = battle_members[i];
        if (member != NULL && member->hp_max > 999999) {
            return 0;
        }
        taken[i][0] = member != NULL && member->hp_max > 0 ? member->hp : -1;
        taken[i][1] = member != NULL && member->hp_max > 0 ? member->hp_max : -1;
    }
    memcpy(round_hp, taken, sizeof(round_hp));
    return 1;
}

/* "round N P0 P1 P2 P3 | E4 ... E10" from the snapshot. */
static void emit_round(int round) {
    char line[256] = "";
    size_t used = 0;
    for (int i = 0; i < 11 && used < sizeof(line); i++) {
        int n;
        if (round_hp[i][1] < 0) {
            n = snprintf(line + used, sizeof(line) - used, "%s -", i == 4 ? " |" : "");
        } else {
            n = snprintf(line + used, sizeof(line) - used, "%s %d/%d", i == 4 ? " |" : "", round_hp[i][0],
                         round_hp[i][1]);
        }
        if (n < 0) {
            break;
        }
        used += (size_t)n;
    }
    emit("round %d%s", round, line);
}

/* A line from another part of the bot (battle_watch.c, battle_driver.c). */
void skies_events_note(const char *format, ...) SKIES_PRINTF(1, 2);

void skies_events_note(const char *format, ...) {
    char line[512];
    va_list args;
    va_start(args, format);
    vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    emit("%s", line);
}

/* Whether there is a player actor: only the field and a battle over it have one. The ending and the
 * title leave player_actor on the block the field freed. */
static int player_there(void) {
    return (main_mode == 6 || main_mode == 7) && player_actor != NULL;
}

/* Whether the player actor is there with a real position (a map load writes FLT_MAX). */
static int player_where(float position[3], int *heading) {
    if (!player_there()) {
        return 0;
    }
    memcpy(position, player_actor + 0x38, 3 * sizeof(float));
    memcpy(heading, player_actor + 0x48, sizeof(*heading));
    *heading &= 0xFFFF;
    return fabsf(position[0]) < 1e6f && fabsf(position[2]) < 1e6f;
}

static const char *where_text(void) {
    static char text[64];
    float position[3];
    int heading;
    if (!player_where(position, &heading)) {
        return "- - - -";
    }
    snprintf(text, sizeof(text), "%.1f %.1f %.1f %d", position[0], position[1], position[2], heading);
    return text;
}

unsigned int skies_events_story_digest(void) {
    unsigned int hash = 2166136261u;
    int i;
    for (i = 0; i < FLAG_WORDS; i++) {
        unsigned int word = flag_noisy[i] ? 0 : event_flag_bits[i];
        size_t k;
        int b;
        for (k = 0; k < sizeof(digest_left_out) / sizeof(digest_left_out[0]); k++) {
            if ((int)(digest_left_out[k] / 32) == i) {
                word &= ~(1u << (digest_left_out[k] % 32));
            }
        }
        for (b = 0; b < 4; b++) {
            hash = (hash ^ ((word >> (8 * b)) & 0xFF)) * 16777619u;
        }
    }
    return hash;
}

/* --- the game's calls (each marked "skies: --trace-events" where it is made) --- */

void skies_event_entry(unsigned int number) {
    unsigned int frame = skies_vi_frames();
    /* Some exits' empty entries start every frame the player stands in them
     * (quick_move.c): the file gets the first of a run, the pilot counts them all. */
    int repeat = entries_started != 0 && number == last_entry && frame - last_entry_frame <= 1;
    entries_started++;
    last_entry = number;
    last_entry_frame = frame;
    if (!repeat) {
        emit("entry %u %s", number, where_text());
    }
    skies_pilot_entry_starts(); /* the route log's waiting digests, before the entry runs */
}

void skies_event_ask(const char *text) {
    unsigned int hash = 2166136261u;
    char line[64];
    size_t i, n = 0;
    for (i = 0; text[i] != '\0'; i++) {
        hash = (hash ^ (unsigned char)text[i]) * 16777619u;
    }
    for (i = 0; text[i] != '\0' && n + 1 < sizeof(line); i++) {
        unsigned char c = (unsigned char)text[i];
        if (c == '\n' || (c == '\\' && text[i + 1] == 'n')) {
            if (n > 0) {
                break;
            }
            i += c == '\\';
            continue;
        }
        line[n++] = c <= ' ' || c >= 0x7F ? '_' : (char)c;
    }
    line[n] = '\0';
    asks++;
    last_ask = hash;
    emit("ask %08x %s", hash, n ? line : "-");
}

void skies_event_answer(int answer) {
    last_answer = answer;
    answers++;
    emit("answer %d", answer);
}

void skies_event_battle(int a, int b, int c, int d) {
    emit("battle %d %d %d %d", a, b, c, d);
}

/* The game waits for the confirm button outside the dialog window (the discovery card,
 * script_cmd_hakken): the first frame of each wait is a "wait press" line. */
static unsigned int press_waits, press_wait_frame;

void skies_event_wait_press(void) {
    unsigned int frame = skies_vi_frames();
    if (press_waits == 0 || frame - press_wait_frame > 2) {
        emit("wait press");
    }
    press_waits++;
    press_wait_frame = frame;
}

int skies_events_waits_press(void) {
    return press_waits != 0 && skies_vi_frames() - press_wait_frame <= 2;
}

void skies_event_save_menu(int location) {
    emit("save menu %d", location);
}

/* --- what the pilot senses --- */

unsigned int skies_events_entries(unsigned int *number, unsigned int *frame) {
    if (number != NULL) {
        *number = last_entry;
    }
    if (frame != NULL) {
        *frame = last_entry_frame;
    }
    return entries_started;
}

/* How many warps inside one route (jump lines) there have been. */
unsigned int skies_events_jumps(void) {
    return jumps;
}

/* How many choices have been posted, and the last one's hash (its "ask" line's). */
unsigned int skies_events_asks(unsigned int *hash) {
    if (hash != NULL) {
        *hash = last_ask;
    }
    return asks;
}

unsigned int skies_events_answers(int *answer) {
    if (answer != NULL) {
        *answer = last_answer;
    }
    return answers;
}

/* --- the per-frame step (vi.c, at the frame boundary) --- */

static int action_class(void) {
    unsigned short state;
    if (!player_there()) {
        return -1;
    }
    memcpy(&state, player_actor + 0x170, sizeof(state));
    if (state >= 5 && state <= 9) {
        return 1;
    }
    if (state >= 10 && state <= 14) {
        return 2;
    }
    if (state >= 15 && state <= 20) {
        return 3;
    }
    return 0;
}

/* An entry whose `return` is held says which commands hold it (script_cmd_return waits until its own record is the
 * only one). A record is 0x34 bytes, 0x180 of them (script_tasks.c); one second is longer than any goes on by itself. */
static void step_open_commands(int control) {
    static int frames;
    unsigned int running, at, record[13], i;
    memcpy(&running, field_script_state + 0x1874, sizeof(running));
    if (main_mode != 6 || control != 0 || running != 1) {
        frames = 0;
        return;
    }
    if (++frames != 60) {
        return;
    }
    memcpy(&at, field_script_state + 0x10, sizeof(at));
    for (i = 0; at != 0 && i < 0x180; i++) {
        memcpy(record, (const unsigned char *)HOST(at) + i * sizeof(record), sizeof(record));
        if (record[0] == 1) {
            emit("waiting 0x%x %u 0x%x", record[6], record[9], record[10] >> 16);
        }
    }
}

static void step_flags(void) {
    int changed_bits = 0, i;
    for (i = 0; i < FLAG_WORDS; i++) {
        if (!flag_noisy[i] && event_flag_bits[i] != flag_shadow[i]) {
            unsigned int diff = event_flag_bits[i] ^ flag_shadow[i];
            while (diff != 0) {
                changed_bits++;
                diff &= diff - 1;
            }
        }
    }
    if (changed_bits == 0) {
        return;
    }
    if (!flags_seen || changed_bits > LOAD_BITS) {
        memcpy(flag_shadow, event_flag_bits, sizeof(flag_shadow));
        flags_seen = 1;
        emit("flags loaded %08x", skies_events_story_digest());
        return;
    }
    for (i = 0; i < FLAG_WORDS; i++) {
        unsigned int now = event_flag_bits[i], diff = now ^ flag_shadow[i];
        int bit;
        if (flag_noisy[i] || diff == 0) {
            continue;
        }
        if (++flag_changes[i] >= NOISY_CHANGES) {
            flag_noisy[i] = 1;
            emit("flagword 0x%x noisy", 4 * i);
            continue;
        }
        for (bit = 0; bit < 32; bit++) {
            if (diff & (1u << bit)) {
                emit("flag %c0x%x", (now & (1u << bit)) ? '+' : '-', 32 * i + bit);
            }
        }
        flag_shadow[i] = now;
    }
}

void skies_events_frame(void) {
    int number, route, letter, control, window, klass;
    float position[3];
    int heading;

    memcpy(&number, party_route, sizeof(number));
    memcpy(&route, party_route + 4, sizeof(route));
    letter = (signed char)party_route[8];
    if (!seen || main_mode != last_mode) {
        emit("mode %d", main_mode);
        last_mode = main_mode;
    }
    if (!seen || number != last_number || route != last_route || letter != last_letter) {
        emit("map %d %d %c", number, route, letter > ' ' && letter < 0x7F ? letter : '-');
        emit("digest %08x", skies_events_story_digest());
        last_number = number;
        last_route = route;
        last_letter = letter;
        have_position = 0;
    }
    control = task_index_limit != 0x7FFFFFFF ? 2 : player_control_locked != 0 ? 1 : 0;
    if (control != last_control) {
        static const char *const names[] = {"free", "held", "frozen"};
        emit("control %s %s", names[control], where_text());
        last_control = control;
    }
    window = dialog_window_state;
    if (window != last_window) {
        int was_showing = last_window >= 2 && last_window < 8, showing = window >= 2 && window < 8;
        if (showing && !was_showing) {
            emit("message open");
        }
        if (window == 4 && skies_events_window() != NULL) {
            unsigned short flags;
            memcpy(&flags, skies_events_window(), sizeof(flags));
            if ((flags & 0x50) == 0) { /* not timed, not a pause: it waits for the button */
                emit("message page");
            }
        } else if (window == 6 && skies_events_window() != NULL) {
            short count;
            memcpy(&count, skies_events_window() + 0x20, sizeof(count));
            emit("message choice %d", count);
        }
        if (!showing && was_showing) {
            emit("message close");
        }
        last_window = window;
    }
    if (main_mode == 7 && current_battle_phase != last_phase) {
        emit("phase %d", current_battle_phase);
        last_phase = current_battle_phase;
    } else if (main_mode != 7) {
        last_phase = -1;
    }
    if (main_mode == 7 && snapshot_members() && battle_round_counter != last_round) {
        emit_round(battle_round_counter);
        last_round = battle_round_counter;
    } else if (main_mode != 7 && last_round != -1) {
        emit_round(0);
        last_round = -1;
    }
    skies_battle_watch_frame();
    skies_ship_watch_frame();
    if (card_menu_result != last_save_done) {
        if (card_menu_result != 0) {
            emit("save done %u", card_menu_result);
        }
        last_save_done = card_menu_result;
    }
    if (player_actor != NULL && skies_events_on_ship() != last_ship) {
        last_ship = skies_events_on_ship();
        emit("player %s", last_ship ? "ship" : "foot");
    }
    /* The floor's encounter zone underfoot, and the flag that turns random battles off. */
    if (main_mode == 6 && player_actor != NULL && !last_ship) {
        int floor = floor_encounter_zone <= 8 ? floor_encounter_zone : 0, off = (event_flag_bits[0x80 / 4] & 2) != 0;
        if (floor != last_floor || off != last_off) {
            emit("floor %d%s", floor, off ? " off" : "");
            last_floor = floor;
            last_off = off;
        }
    }
    klass = action_class();
    if (klass >= 0 && klass != last_class) {
        static const char *const names[] = {"ground", "ladder", "rope", "bars"};
        if (last_class >= 0 || klass != 0) {
            emit("act %s %s", names[klass], where_text());
        }
        last_class = klass;
    }
    if (player_where(position, &heading)) {
        if (have_position) {
            float dx = position[0] - last_position[0], dz = position[2] - last_position[2];
            if (dx * dx + dz * dz > 50.0f * 50.0f) {
                emit("jump %.1f %.1f %.1f", position[0], position[1], position[2]);
                jumps++;
            }
        }
        memcpy(last_position, position, sizeof(last_position));
        have_position = 1;
    } else {
        have_position = 0;
    }
    step_flags();
    step_open_commands(control);
    seen = 1;
}
