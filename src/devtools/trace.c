/*
 * --trace-rng <file>: the game's random-number state at every presented frame, one
 * line each ("frame state", hex), for comparing two builds' runs of a route. The
 * state is the C library rand()'s seed game_rand_state (game_rand steps it), which the
 * battles and the field reseed from the OS tick; under --fast two runs of the same
 * route draw the same stream unless the code differs. A stream that diverges names
 * the first frame whose random draws changed.
 *
 * --trace-dvd <file>: every disc read's request and completion with the presented
 * frame, "frame req|done offset length", for comparing load timing with Dolphin
 * (the development notes).
 *
 * --trace-pos <file>: the player actor's position and heading at every presented frame
 * when it changes, "frame x y z heading" (heading in the game's 65536-per-turn units),
 * so a played session doubles as a map. The actor is player_actor (Vyse in the field,
 * the ship on the world map); its 0x270-byte payload keeps retail layout, with the
 * position at +0x38 and the angles at +0x44 (fld_aster_wall_task, field_ship_actor_setup).
 *
 * --trace-area <file>: who a battle move with an area reaches (docs/game/battles.md,
 * "Who a move can target"). Each time an effect script collects the characters in an
 * area (battle_grid_collect_rectangle, the "RANGEHIT" and "PAUSE RANGE" commands), it writes the
 * acting slot's command, every character's position and cell, the battle's 9 by 9 grid
 * of character ids, the rectangle of cells it sampled and the ids it found. A sweeping
 * triangle ("CONE COLISION", battle_grid_collect_triangle, which tests the centres of the occupied
 * cells) writes its three corners and the ids inside it each time the ids change, and
 * a probe moving out from a character ("COLISION BOX", battle_target_sweep_task) each
 * character whose cell it comes over, both after the same positions and grid. It also
 * writes each slot a move with an area lets off untouched (battle_slot_release_untouched), and, under
 * --easy-battles or --sparring-from (which read every member's HP each frame), each
 * drop in a member's HP.
 *
 * --trace-gx <file>: two hashes per presented frame, "frame stream draws" (hex), for
 * proving a change draws exactly what it drew before (tools/regress/regress.py records it;
 * the development notes). stream is every byte the port handed aurora's FIFO, with host pointers
 * in it as guest addresses (skies_guest_address_lookup) and aurora's object ids left out;
 * draws is what aurora's decoder then handed the GPU: each pass's targets, and each draw's
 * pipeline, texture contents and samplers, and vertex, index, uniform and array bytes
 * (aurora_gx_trace_begin).
 */

#include "platform.h"

#include <stdbool.h>

#include <aurora/gfx.h>

#include "../game/include/task.h"
#include "../game/include/guest.h"

#include <stdio.h>
#include <string.h>

extern unsigned int game_rand_state;
extern SkiesTaskRoot task_scheduler_root;

/* Opens a session file for writing without losing an earlier one: a non-empty file at
 * `path` is first renamed to path.1 (or .2, .3, ...). Relaunching with the same
 * --record-pad overwrote the recording of a crash before anyone had read it. */
FILE *skies_open_session_file(const char *path) {
    FILE *existing = fopen(path, "rb");
    if (existing != NULL) {
        int empty = fgetc(existing) == EOF;
        fclose(existing);
        if (!empty) {
            char kept[1100];
            int n;
            for (n = 1; n < 1000; n++) {
                FILE *probe;
                snprintf(kept, sizeof(kept), "%s.%d", path, n);
                probe = fopen(kept, "rb");
                if (probe == NULL) {
                    break;
                }
                fclose(probe);
            }
            if (rename(path, kept) == 0) {
                skies_log(SKIES_LOG_INFO, "skies::trace", "kept the earlier %s as %s", path, kept);
            }
        }
    }
    return fopen(path, "w");
}

static FILE *trace_file;

int skies_trace_rng_open(const char *path) {
    trace_file = fopen(path, "w");
    if (trace_file == NULL) {
        skies_log(SKIES_LOG_ERROR, "skies::trace", "cannot write %s", path);
        return 0;
    }
    return 1;
}

static FILE *seed_file;

/* --trace-seeds <file>: each srand (game_srand) in order, "frame seed" (hex). */
int skies_trace_seeds_open(const char *path) {
    seed_file = fopen(path, "w");
    if (seed_file == NULL) {
        skies_log(SKIES_LOG_ERROR, "skies::trace", "cannot write %s", path);
        return 0;
    }
    return 1;
}

void skies_trace_seed(unsigned int value) {
    if (seed_file != NULL) {
        fprintf(seed_file, "%u %08x\n", skies_vi_frames(), value);
        fflush(seed_file);
    }
}

void skies_trace_rng_frame(unsigned int frame) {
    if (trace_file != NULL) {
        fprintf(trace_file, "%u %08x\n", frame, game_rand_state);
        if ((frame & 0xFF) == 0) {
            fflush(trace_file);
        }
    }
}

static FILE *gx_file;

/* The mapper runs on aurora's FIFO thread: built once here, its lookup only reads. */
static uint32_t gx_trace_address(const void *host) { return skies_guest_address_lookup(host); }

int skies_trace_gx_open(const char *path) {
    gx_file = fopen(path, "w");
    if (gx_file == NULL) {
        skies_log(SKIES_LOG_ERROR, "skies::trace", "cannot write %s", path);
        return 0;
    }
    (void)skies_guest_address_lookup((const void *)&gx_file); /* builds the lookup's host-order tables */
    aurora_gx_trace_begin(gx_trace_address, true, true);
    return 1;
}

/* After the frame's aurora_end_frame, which drained the FIFO. */
void skies_trace_gx_frame(unsigned int frame) {
    uint64_t stream;
    uint64_t draws;

    if (gx_file == NULL) {
        return;
    }
    aurora_gx_trace_take(&stream, &draws);
    fprintf(gx_file, "%u %016llx %016llx\n", frame, (unsigned long long)stream, (unsigned long long)draws);
    if ((frame & 0xFF) == 0) {
        fflush(gx_file);
    }
}

extern unsigned char *player_actor; /* the player actor (a host pointer to its payload) */

static FILE *pos_file;

int skies_trace_pos_open(const char *path) {
    pos_file = skies_open_session_file(path);
    if (pos_file == NULL) {
        skies_log(SKIES_LOG_ERROR, "skies::trace", "cannot write %s", path);
        return 0;
    }
    return 1;
}

void skies_trace_pos_frame(unsigned int frame) {
    static float last[3];
    static int last_heading = -1;
    float position[3];
    int heading;

    if (pos_file == NULL || player_actor == NULL) {
        return;
    }
    memcpy(position, player_actor + 0x38, sizeof(position));
    memcpy(&heading, player_actor + 0x48, sizeof(heading));
    heading &= 0xFFFF;
    if (memcmp(position, last, sizeof(last)) != 0 || heading != last_heading) {
        memcpy(last, position, sizeof(last));
        last_heading = heading;
        fprintf(pos_file, "%u %.1f %.1f %.1f %d\n", frame, position[0], position[1], position[2], heading);
        if ((frame & 0x3F) == 0) {
            fflush(pos_file);
        }
    }
}

/* --trace-action <file>: the player actor's action state (+0x170, +0x172), motion (+0xE8,
 * a guest address), motion frame (+0x18C) and position, one line whenever any of them
 * changes. Written for the quick-move options (docs/quick-move.md), to see where each
 * rung of a ladder starts and ends. */
static FILE *action_file;

int skies_trace_action_open(const char *path) {
    action_file = skies_open_session_file(path);
    if (action_file == NULL) {
        skies_log(SKIES_LOG_ERROR, "skies::trace", "cannot write %s", path);
        return 0;
    }
    return 1;
}

void skies_trace_action_frame(unsigned int frame) {
    static unsigned char last[0x24];
    static unsigned int last_state = 0xFFFFFFFF;
    static unsigned int last_motion;
    static float last_frame;
    unsigned short state;
    unsigned short substate;
    unsigned int motion;
    float motion_frame;
    float position[3];

    if (action_file == NULL || player_actor == NULL) {
        return;
    }
    memcpy(&state, player_actor + 0x170, sizeof(state));
    memcpy(&substate, player_actor + 0x172, sizeof(substate));
    memcpy(&motion, player_actor + 0xE8, sizeof(motion));
    memcpy(&motion_frame, player_actor + 0x18C, sizeof(motion_frame));
    memcpy(position, player_actor + 0x38, sizeof(position));
    if (((unsigned int)state << 16 | substate) != last_state || motion != last_motion ||
        motion_frame != last_frame || memcmp(position, last, sizeof(position)) != 0) {
        last_state = (unsigned int)state << 16 | substate;
        last_motion = motion;
        last_frame = motion_frame;
        memcpy(last, position, sizeof(position));
        fprintf(action_file, "%u %x %x %08x %.2f %.3f %.3f %.3f\n", frame, state, substate, motion,
                motion_frame, position[0], position[1], position[2]);
        if ((frame & 0x3F) == 0) {
            fflush(action_file);
        }
    }
}

/* --trace-actors FIRST:LAST:<file>: every actor's whole 0x270-byte record at each presented
 * frame of the range, one line each: "frame task-order size word word ..." (hex, 0x9C words as
 * the host reads them, so a pair of halfwords is the other way round from the console's). For
 * comparing an actor with the same record read from Dolphin's memory, field by field. A
 * scripted actor's stand-in follows it, its order plus 1000. */
static FILE *actors_file;
static unsigned int actors_first;
static unsigned int actors_last;

int skies_trace_actors_open(const char *spec) {
    int used = 0;

    if (sscanf(spec, "%u:%u:%n", &actors_first, &actors_last, &used) != 2 || used == 0) {
        skies_log(SKIES_LOG_ERROR, "skies::trace", "--trace-actors takes FIRST:LAST:<file>");
        return 0;
    }
    actors_file = skies_open_session_file(spec + used);
    if (actors_file == NULL) {
        skies_log(SKIES_LOG_ERROR, "skies::trace", "cannot write %s", spec + used);
        return 0;
    }
    return 1;
}

static void trace_actor(unsigned int frame, unsigned int order, const void *actor) {
    unsigned int words[0x9C];
    unsigned int i;

    memcpy(words, actor, sizeof(words));
    fprintf(actors_file, "%u %u 270", frame, order);
    for (i = 0; i < 0x9C; i++) {
        fprintf(actors_file, " %x", words[i]);
    }
    fputc('\n', actors_file);
}

void skies_trace_actors_frame(unsigned int frame) {
    const SkiesTask *task;
    unsigned int order = 0;

    if (actors_file == NULL || frame < actors_first || frame > actors_last) {
        return;
    }
    for (task = task_scheduler_root.sentinel_10.next; task != NULL; task = task->next, order++) {
        const unsigned char *actor = SKIES_TASK_PAYLOAD(task);
        const unsigned char *state;
        unsigned int slot;

        if (task->size != 0x270) {
            continue;
        }
        trace_actor(frame, order, actor);
        /* An actor a script moves is drawn from its stand-in: script state (+0x1D8) +0x08. */
        memcpy(&slot, actor + 0x1D8, sizeof(slot));
        state = HOST(slot);
        if (state != NULL) {
            memcpy(&slot, state + 0x08, sizeof(slot));
            if (slot != 0) {
                trace_actor(frame, order + 1000, HOST(slot));
            }
        }
    }
    fflush(actors_file);
}

static FILE *dvd_file;

int skies_trace_dvd_open(const char *path) {
    dvd_file = fopen(path, "w");
    if (dvd_file == NULL) {
        skies_log(SKIES_LOG_ERROR, "skies::trace", "cannot write %s", path);
        return 0;
    }
    return 1;
}

void skies_trace_dvd(const char *what, unsigned int offset, unsigned int length) {
    if (dvd_file != NULL) {
        fprintf(dvd_file, "%u %s %08x %x\n", skies_vi_frames(), what, offset, length);
        fflush(dvd_file);
    }
}

/* --trace-area: see the head of this file. */
extern signed char acting_battle_slot;      /* the acting battle slot */
extern unsigned char battle_command_records[];  /* the twelve command records, 0x20 bytes each */
extern unsigned char *battle_character_tasks[]; /* the battle's character tasks (host pointers) */
extern unsigned char battle_state[];  /* the battle globals; the 9x9 grid of ids is at +0x14 */
extern unsigned char battle_move_targeting_code(int index);

static FILE *area_file;
static int area_hp[12];

int skies_trace_area_open(const char *path) {
    area_file = skies_open_session_file(path);
    if (area_file == NULL) {
        skies_log(SKIES_LOG_ERROR, "skies::trace", "cannot write %s", path);
        return 0;
    }
    return 1;
}

int skies_trace_area_on(void) {
    return area_file != NULL;
}

static int area_cell(float coordinate) {
    return (int)((67.5f + coordinate) / 15.0f);
}

/* Where everyone is: the acting slot's command, each character's id (0 to 3 the
 * party, 4 to 11 the enemies), position and the cell the game files it under
 * ((67.5 + coordinate) / 15), then the grid of ids. A character task's battle object
 * is its slot 0 (host +0x28, task.h); the object's position is at +0x1C and its state
 * the host pointer at +0x50 (battle_object.h), whose first byte is the id. */
static void area_snapshot(void) {
    unsigned int frame = skies_vi_frames();
    int slot = acting_battle_slot;
    int cell_x;
    int cell_z;
    int i;

    if (slot >= 0 && slot < 12) {
        unsigned int kind;
        short move;

        memcpy(&kind, battle_command_records + slot * 0x20, sizeof(kind));
        memcpy(&move, battle_command_records + slot * 0x20 + 6, sizeof(move));
        fprintf(area_file, "%u command slot %d kind %u move %d picked %d targeting 0x%02X\n", frame, slot, kind, move,
                (signed char)battle_command_records[slot * 0x20 + 4], battle_move_targeting_code(slot));
    }
    for (i = 0; i < 14; i++) {
        unsigned char *object;
        unsigned char *state;
        float position[3];

        if (battle_character_tasks[i] == NULL) {
            continue;
        }
        memcpy(&object, battle_character_tasks[i] + 0x28, sizeof(object));
        if (object == NULL) {
            continue;
        }
        memcpy(&state, object + 0x50, sizeof(state));
        memcpy(position, object + 0x1C, sizeof(position));
        fprintf(area_file, "%u actor %d at %.2f %.2f %.2f cell %d %d\n", frame, state != NULL ? (signed char)state[0] : -99,
                position[0], position[1], position[2], area_cell(position[0]), area_cell(position[2]));
    }
    for (cell_z = 0; cell_z < 9; cell_z++) {
        fprintf(area_file, "%u grid z%d", frame, cell_z);
        for (cell_x = 0; cell_x < 9; cell_x++) {
            fprintf(area_file, " %2d", (signed char)battle_state[0x14 + cell_x * 9 + cell_z]);
        }
        fputc('\n', area_file);
    }
}

/* A rectangle collection starts ("RANGEHIT", "PAUSE RANGE"; battle_grid_collect_rectangle): who
 * collects, its current target, the rectangle (in cells) and its centre. `centred_on`
 * is 0 the target, 1 the collector, 2 a point the caller gave. */
void skies_trace_area_centre(int collector, int target, int width, int height, int centred_on, float x, float z) {
    if (area_file == NULL) {
        return;
    }
    area_snapshot();
    fprintf(area_file, "%u collect by %d target %d area %d x %d centred on %s at %.2f %.2f cell %d %d\n", skies_vi_frames(),
            collector, target, width, height, centred_on == 0 ? "target" : centred_on == 1 ? "self" : "point", x, z,
            area_cell(x), area_cell(z));
}

/* The collection's result: the ids it found (for a collection centred on the target,
 * the target is always the first). */
void skies_trace_area_collected(const short *ids, int count) {
    int i;

    if (area_file == NULL) {
        return;
    }
    fprintf(area_file, "%u collected %d:", skies_vi_frames(), count);
    for (i = 0; i < count; i++) {
        fprintf(area_file, " %d", ids[i]);
    }
    fputc('\n', area_file);
    fflush(area_file);
}

/* A triangle test over the occupied cells' centres ("CONE COLISION"; battle_grid_collect_triangle):
 * the corners (x, z) and the ids inside. A sweep asks every frame, so only a changed,
 * non-empty answer is written. */
void skies_trace_area_triangle(const void *a, const void *b, const void *c, const signed char *ids, int count) {
    static signed char last[14];
    static int last_count;
    const float *corner[3];
    int i;

    if (area_file == NULL) {
        return;
    }
    if (count == last_count && memcmp(ids, last, sizeof(last)) == 0) {
        return;
    }
    memcpy(last, ids, sizeof(last));
    last_count = count;
    if (count == 0) {
        return;
    }
    corner[0] = (const float *)a;
    corner[1] = (const float *)b;
    corner[2] = (const float *)c;
    area_snapshot();
    fprintf(area_file, "%u triangle %.2f %.2f / %.2f %.2f / %.2f %.2f inside %d:", skies_vi_frames(), corner[0][0],
            corner[0][2], corner[1][0], corner[1][2], corner[2][0], corner[2][2], count);
    for (i = 0; i < 14 && ids[i] >= 0; i++) {
        fprintf(area_file, " %d", ids[i]);
    }
    fputc('\n', area_file);
    fflush(area_file);
}

/* A probe moving out from a character ("COLISION BOX"; battle_target_sweep_task) has
 * come over a cell with somebody new in it: the owner, who was found, how many points
 * wide the probe is (1, 3 or 5) and the point that found them. With `probes` 0 the
 * probe left the field having triggered nothing, and the owner's picked target is
 * taken in its place. */
void skies_trace_area_probe(int owner, int found, int probes, float x, float z) {
    if (area_file == NULL) {
        return;
    }
    area_snapshot();
    if (probes == 0) {
        fprintf(area_file, "%u probe by %d found nobody: falls back to its target %d\n", skies_vi_frames(), owner, found);
    } else {
        fprintf(area_file, "%u probe by %d (%d wide) found %d at %.2f %.2f cell %d %d\n", skies_vi_frames(), owner, probes,
                found, x, z, area_cell(x), area_cell(z));
    }
    fflush(area_file);
}

/* A slot on the target side that the effect did not touch is let off. */
void skies_trace_area_released(int slot, int actor_mode) {
    if (area_file != NULL) {
        fprintf(area_file, "%u untouched slot %d (actor mode %d)\n", skies_vi_frames(), slot, actor_mode);
        fflush(area_file);
    }
}

/* A member's HP as read this frame, and as --easy-battles left it. */
void skies_trace_area_hp(int slot, int before, int after) {
    if (area_file != NULL && slot >= 0 && slot < 12) {
        if (before < area_hp[slot]) {
            fprintf(area_file, "%u hp slot %d -%d (acting slot %d)\n", skies_vi_frames(), slot, area_hp[slot] - before,
                    acting_battle_slot);
            fflush(area_file);
        }
        area_hp[slot] = after;
    }
}
