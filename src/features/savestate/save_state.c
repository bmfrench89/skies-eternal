/*
 * Save states: taking the running game's state and putting it back.
 *
 * Between two frames the game holds nothing on the stack that it needs again: every task is
 * a callback in a list, and the main loop (skies_game_main) carries nothing from one pass to
 * the next. So the game is its memory: MEM1, ARAM, its static data (the retail image, the
 * symbols laid out on their own, and the statics of the game's sources, which the prelude
 * puts in sections of their own), and what the port keeps for it in host memory (interrupts,
 * the clock, the drive, sound, graphics), which each source saves itself.
 *
 * A state is named chunks in the order they were saved. Loading checks each name and size,
 * copies the bytes back, and then corrects the pointers in them: the program may lie elsewhere
 * in the next process, and MEM1 too. A word is taken for a pointer when it lies in the range the
 * program or a block had when the state was saved. That is safe where those addresses are far
 * above any number the game holds; where they are not, a state is refused unless the program
 * lies where it lay (save_state_program.c).
 *
 * The files are save_state_file.c's; the keys, the slots and their screen save_state_slots.cpp's.
 *
 * For tests, SKIES_STATE="save=<frame>:<file>,load=<frame>:<file>": at the start of the frame
 * after <frame>, once each. f5=<frame>, f6=<frame> and f8=<frame> press those keys;
 * slots=<frame>:<moves> opens the screen of slots and plays the moves in it. notice=1 has the
 * jobs say "Saved" and "Loaded" on screen as the keys do. trace=1 logs each chunk; audit=<frame>
 * logs words of the game's memory that point into host memory no chunk covers (macOS).
 */

#if !defined(_WIN32) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif

#include "save_state.h"
#include "save_state_program.h"
#include "save_state_room.h"
#include "save_state_slots.h"

#include "../../formats/retail_data.h"
#include "../../host/platform.h"
#include "../dialogue/auto_advance.h"
#include "../saves/auto_save.h"

#include <stdbool.h>

#include <aurora/gfx.h>
#include <dolphin/ar.h>
#include <dolphin/os.h>

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_scancode.h>
#include <SDL3/SDL_timer.h>

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <time.h>

#ifdef __APPLE__
#include <dlfcn.h>
#include <malloc/malloc.h>
#include <pthread.h>
#endif

#define MODULE "skies::state"
#define NAME_MAX_LENGTH 47
#define RANGES 32

extern unsigned char *skies_mem1_host;
extern int32_t card_write_in_progress; /* src/game/system/boot.c */
extern int32_t reset_in_progress;
extern const char skies_version[]; /* generated/skies_version.c */

/* What a block of memory was at when the state was saved, and is at now. */
typedef struct Range {
    uint64_t from;
    uint64_t size;
    uint64_t to;
    unsigned long long pointers; /* corrected */
    unsigned long long packed;   /* of them, at an address not a multiple of 8 */
} Range;

typedef struct ChunkHeader {
    char name[NAME_MAX_LENGTH + 1];
    uint64_t size;
    uint64_t address; /* where it was */
} ChunkHeader;

typedef struct Loaded {
    void *data;
    size_t size;
} Loaded;

struct SkiesState {
    int loading;
    int failed;
    uint8_t *file; /* the whole state: written when it is taken, only read when it is put back */
    size_t used;
    size_t room;
    size_t at;
    Range ranges[RANGES];
    unsigned range_count;
    Loaded *loaded;
    unsigned loaded_count;
    unsigned loaded_room;
};

static int trace_chunks;
static int notices; /* notice=1: "Saved" and "Loaded" for SKIES_STATE's jobs too, not only the keys */
int skies_state_loads; /* states loaded since the program started (--capture's names) */

/* MusyX's own names: the library sources compile with -fcommon, and a tentative definition is
 * no part of a section. Its other commons are retail symbols (skies_retail_symbols). */
#define MUSYX_COMMONS(X)                                                                                               \
    X(curFadeOutState, 1)                                                                                              \
    X(dspHrtfHistoryBuffer, 8)                                                                                         \
    X(dspITDBuffer, 8)                                                                                                 \
    X(dspVoice, 8)                                                                                                     \
    X(fx_lastNote, 0x40)                                                                                               \
    X(inpAuxA, 0x480)                                                                                                  \
    X(inpAuxB, 0x480)                                                                                                  \
    X(inpFXChannelDefaults, 0x40)                                                                                      \
    X(midi_lastNote, 0x80)                                                                                             \
    X(nextPublicID, 4)                                                                                                 \
    X(noteFree, 8)                                                                                                     \
    X(seqNote, 0x2000)                                                                                                 \
    X(streamCallCnt, 1)                                                                                                \
    X(streamCallDelay, 1)                                                                                              \
    X(vidCurrentId, 4)                                                                                                 \
    X(vidList, 0xC00)                                                                                                  \
    X(voiceList, 0x100)                                                                                                \
    X(voicePrioSortRootList, 0x400)                                                                                    \
    X(voicePrioSortVoices, 0x100)                                                                                      \
    X(voicePrioSortVoicesRoot, 0x100)
#define DECLARE(name, size) extern unsigned char name[size];
MUSYX_COMMONS(DECLARE)
#undef DECLARE

/* ------------------------------------------------------------------------- */
/* Chunks */

int skies_state_loading(const SkiesState *state) { return state->loading; }

void skies_state_fail(SkiesState *state, const char *why) {
    if (!state->failed) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s", why);
    }
    state->failed = 1;
}

static void put(SkiesState *state, const void *data, size_t size) {
    if (state->used + size > state->room) {
        size_t room = state->room * 2;
        uint8_t *grown;
        if (room == 0) {
            state->file = skies_state_room(&state->room);
            if (state->file == NULL) {
                state->room = 0;
                skies_state_fail(state, "out of memory for a save state");
                return;
            }
            put(state, data, size);
            return;
        }
        while (room < state->used + size) {
            room *= 2;
        }
        grown = realloc(state->file, room);
        if (grown == NULL) {
            skies_state_fail(state, "out of memory for a save state");
            return;
        }
        state->file = grown;
        state->room = room;
    }
    skies_state_copy(state->file + state->used, data, size);
    state->used += size;
}

static void chunk(SkiesState *state, const char *name, void *data, size_t size, int stays) {
    ChunkHeader header;
    if (state->failed) {
        return;
    }
    if (!state->loading) {
        memset(&header, 0, sizeof(header));
        snprintf(header.name, sizeof(header.name), "%s", name);
        header.size = size;
        header.address = (uint64_t)(uintptr_t)data;
        if (trace_chunks) {
            skies_log(SKIES_LOG_INFO, MODULE, "  %-32s %zu", name, size);
        }
        put(state, &header, sizeof(header));
        put(state, data, size);
        return;
    }
    if (state->at + sizeof(header) > state->used) {
        skies_state_fail(state, "the state ends early");
        return;
    }
    memcpy(&header, state->file + state->at, sizeof(header));
    if (strncmp(header.name, name, NAME_MAX_LENGTH) != 0 || header.size != size ||
        size > state->used - state->at - sizeof(header)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "the state has %.47s (%llu bytes) where this program has %s (%zu bytes)",
                  header.name, (unsigned long long)header.size, name, size);
        skies_state_fail(state, "the state does not fit this program");
        return;
    }
    memcpy(data, state->file + state->at + sizeof(header), size);
    state->at += sizeof(header) + size;
    if (!stays) {
        return;
    }
    if (state->loaded_count == state->loaded_room) {
        unsigned room = state->loaded_room ? state->loaded_room * 2 : 1024;
        Loaded *grown = realloc(state->loaded, room * sizeof(*grown));
        if (grown == NULL) {
            skies_state_fail(state, "out of memory for a save state");
            return;
        }
        state->loaded = grown;
        state->loaded_room = room;
    }
    state->loaded[state->loaded_count++] = (Loaded){data, size};
}

void skies_state_bytes(SkiesState *state, const char *name, void *data, size_t size) {
    chunk(state, name, data, size, 1);
}

void skies_state_local(SkiesState *state, const char *name, void *data, size_t size) {
    chunk(state, name, data, size, 0);
}

void skies_state_moved(SkiesState *state, const void *old_address, size_t size, void *new_address) {
    if (old_address == new_address || old_address == NULL || size == 0) {
        return;
    }
    if (state->range_count == RANGES) {
        skies_state_fail(state, "too many moved blocks");
        return;
    }
    state->ranges[state->range_count++] =
        (Range){(uint64_t)(uintptr_t)old_address, size, (uint64_t)(uintptr_t)new_address, 0, 0};
}

void *skies_state_pointer(const SkiesState *state, const void *old_address) {
    const uint64_t value = (uint64_t)(uintptr_t)old_address;
    for (unsigned i = 0; i < state->range_count; i++) {
        if (value - state->ranges[i].from < state->ranges[i].size) {
            return (void *)(uintptr_t)(state->ranges[i].to + (value - state->ranges[i].from));
        }
    }
    return (void *)(uintptr_t)old_address;
}

/* Corrects the pointers in everything loaded. They lie 4 bytes apart, not 8: MusyX's voices
 * (src/musyx/fn_802789E4.c) are packed to 4, and hold theirs at +0x16C. */
static void correct_pointers(SkiesState *state) {
    unsigned long long words = 0;
    if (state->range_count == 0) {
        return;
    }
    for (unsigned i = 0; i < state->loaded_count; i++) {
        const uintptr_t begin = ((uintptr_t)state->loaded[i].data + 3) & ~(uintptr_t)3;
        const uintptr_t end = (uintptr_t)state->loaded[i].data + state->loaded[i].size;
        for (uintptr_t at = begin; at + 8 <= end; at += 4) {
            uint64_t value;
            memcpy(&value, (const void *)at, sizeof(value));
            words++;
            for (unsigned r = 0; r < state->range_count; r++) {
                Range *range = &state->ranges[r];
                if (value - range->from < range->size) {
                    value = range->to + (value - range->from);
                    memcpy((void *)at, &value, sizeof(value));
                    range->pointers++;
                    range->packed += (at & 7) != 0;
                    at += 4;
                    break;
                }
            }
        }
    }
    for (unsigned r = 0; r < state->range_count; r++) {
        skies_log(SKIES_LOG_INFO, MODULE, "block 0x%llX (0x%llX bytes) is at 0x%llX now: %llu pointers corrected (%llu packed)",
                  (unsigned long long)state->ranges[r].from, (unsigned long long)state->ranges[r].size,
                  (unsigned long long)state->ranges[r].to, state->ranges[r].pointers, state->ranges[r].packed);
    }
    skies_log(SKIES_LOG_INFO, MODULE, "%llu words looked at", words);
}

/* ------------------------------------------------------------------------- */
/* Everything */

static void game_memory(SkiesState *state) {
    void *statics;
    size_t size;
    skies_state_bytes(state, "mem1", skies_mem1_host, SKIES_MEM1_SIZE);
    skies_state_bytes(state, "aram", ARGetStorageAddress(), ARGetSize());
    skies_state_bytes(state, "image", skies_retail_image, skies_retail_image_size);
    for (uint32_t i = 0; i < skies_retail_symbol_count; i++) {
        char name[32];
        if (!skies_state_writable(skies_retail_symbols[i].host)) {
            continue;
        }
        snprintf(name, sizeof(name), "symbol %08X", skies_retail_symbols[i].address);
        skies_state_bytes(state, name, skies_retail_symbols[i].host, skies_retail_symbols[i].host_size);
    }
    skies_state_statics(0, &statics, &size);
    skies_state_bytes(state, "game bss", statics, size);
    skies_state_statics(1, &statics, &size);
    skies_state_bytes(state, "game data", statics, size);
#define SAVE(name, size) skies_state_bytes(state, #name, name, size);
    MUSYX_COMMONS(SAVE)
#undef SAVE
}

static Uint64 memory_ns; /* what the last game_memory took */

static void everything(SkiesState *state) {
    skies_state_os(state); /* first: the clock the rest is timed by */
    skies_state_interrupts(state);
    skies_state_dvd(state); /* closes this process's files before their storage changes */
    memory_ns = SDL_GetTicksNS();
    game_memory(state);
    memory_ns = SDL_GetTicksNS() - memory_ns;
    skies_state_vi(state);
    skies_state_audio(state);
    skies_state_dsp(state);
    skies_state_pad(state);
    skies_state_battle_data(state);
    skies_state_script_data(state);
    skies_state_musyx_data(state);
    skies_state_model_data(state);
    skies_state_texture_data(state);
    skies_state_gx_misc(state);
    skies_state_gx_objects(state);
    skies_state_gx_draw(state);
    skies_state_gx_copy(state);
    skies_state_renderer(state);
    skies_state_passes(state);
    skies_state_god_rays(state);
    skies_state_real_clouds(state);
    skies_state_fine_rocks(state);
    skies_state_widescreen(state);
    skies_state_scene(state);
    skies_state_day_night(state);
    skies_state_lip_sync(state);
    skies_state_smoking_pose(state);
    skies_state_easy_battles(state);
    skies_state_rates(state);
    skies_state_camera_control(state);
    skies_state_mouse_camera(state);
    skies_state_map_objects(state);
    skies_state_dialogue_log(state);
    skies_state_dc_music(state);
    if (skies_state_loading(state)) {
        skies_spell_skip_restart();
        skies_rocks_restart();
        skies_weather_restart();
        skies_cloud_walls_restart();
        skies_real_clouds_restart();
        skies_companion_restart();
    }
}

/* Nothing outside the game thread touches the game's memory after this. */
static void settle(void) {
    skies_state_settle_renderer();
    skies_barrier_lift();
    skies_state_settle_dvd();
}

uint8_t *skies_state_take(SkiesStateHeader *header) {
    const SkiesProgram *program = skies_state_program();
    SkiesState state = {0};
    const Uint64 begun = SDL_GetTicksNS();
    Uint64 settled;

    settle();
    settled = SDL_GetTicksNS();
    skies_state_renderer_begin();
    everything(&state);
    if (state.failed) {
        skies_log(SKIES_LOG_ERROR, MODULE, "frame %u: no state could be taken", skies_vi_frames());
        free(state.file);
        return NULL;
    }
    skies_state_file_begin(header);
    header->frame = skies_vi_frames();
    header->program = program->base;
    header->program_size = program->size;
    memcpy(header->build, program->id, sizeof(header->build));
    header->mem1 = (uint64_t)(uintptr_t)skies_mem1_host;
    snprintf(header->dol, sizeof(header->dol), "%s", skies_retail_dol_sha1);
    snprintf(header->version, sizeof(header->version), "%s", skies_version);
    skies_state_area(header->area, sizeof(header->area));
    header->needs = skies_live_battle_running() ? SKIES_STATE_NEEDS_LIVE_BATTLES : 0;
    header->time = (int64_t)time(NULL);
    header->size = state.used;
    skies_state_room_used(state.used);
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: state of %zu bytes taken in %.1f ms, at \"%s\" (%.1f to settle, %.1f for the game's memory)",
              skies_vi_frames(), state.used, (double)(SDL_GetTicksNS() - begun) / 1e6, header->area,
              (double)(settled - begun) / 1e6, (double)memory_ns / 1e6);
    return state.file;
}

const char *skies_state_refusal(const SkiesStateHeader *header) {
    const SkiesProgram *program = skies_state_program();
    static char text[96];
    if (header->program_size != program->size || memcmp(header->build, program->id, sizeof(header->build)) != 0) {
        if (strcmp(header->version, skies_version) == 0) {
            return "From another build of the game";
        }
        snprintf(text, sizeof(text), "From another version (%s)", header->version);
        return text;
    }
    if (strcmp(header->dol, skies_retail_dol_sha1) != 0) {
        return "From another version of the disc";
    }
    if (program->fixed &&
        (header->program != program->base || header->mem1 != (uint64_t)(uintptr_t)skies_mem1_host)) {
        return "Only for the session that saved it";
    }
    if ((header->needs & SKIES_STATE_NEEDS_LIVE_BATTLES) != 0 && !skies_live_battle_enabled()) {
        return "In a live battle: turn live battles on";
    }
    return NULL;
}

const char *skies_state_blocked(void) {
    return card_write_in_progress != 0 ? "Not while the game is saving"
           : reset_in_progress != 0    ? "Not while the game is resetting"
           : skies_photo_capturing()   ? "Not in photo mode"
                                       : NULL;
}

int skies_state_put_back(const SkiesStateHeader *header, const uint8_t *data) {
    const SkiesProgram *program = skies_state_program();
    SkiesState state = {.loading = 1, .file = (uint8_t *)data, .used = (size_t)header->size};
    const Uint64 begun = SDL_GetTicksNS();
    const unsigned int from = skies_vi_frames();
    const char *refusal = skies_state_refusal(header);

    if (refusal != NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "the state is not loaded: %s", refusal);
        return 0;
    }
    skies_state_moved(&state, (void *)(uintptr_t)header->program, (size_t)program->size,
                      (void *)(uintptr_t)program->base);
    skies_state_moved(&state, (void *)(uintptr_t)header->mem1, SKIES_MEM1_SIZE, skies_mem1_host);

    settle();
    everything(&state);
    if (state.failed) {
        /* Half the game is the state's by now. */
        skies_log(SKIES_LOG_FATAL, MODULE, "the state could not be put back");
        skies_exit(1);
    }
    correct_pointers(&state);
    skies_gx_memory_written(skies_mem1_host, SKIES_MEM1_SIZE);
    skies_gx_memory_written(skies_retail_image, skies_retail_image_size);
    for (uint32_t i = 0; i < skies_retail_symbol_count; i++) {
        skies_gx_memory_written(skies_retail_symbols[i].host, skies_retail_symbols[i].host_size);
    }
    skies_vi_restart_tick();
    skies_auto_dialogue_reset(); /* the restored page gets a fresh reading interval */
    /* The whole scene is new. Right after an install or an update few of its shaders are compiled, and
     * the first picture would lack what they draw: the one before it stays until they are. */
    aurora_whole_frame();
    skies_state_loads++;
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: state of frame %u loaded in %.1f ms", from, skies_vi_frames(),
              (double)(SDL_GetTicksNS() - begun) / 1e6);
    free(state.loaded);
    return 1;
}

/* ------------------------------------------------------------------------- */
/* audit=1: pointers from the game's memory into host memory */

#if defined(__APPLE__)
typedef struct Audit {
    unsigned long long words, program, exact, mem1, heap, stack;
    unsigned logged;
} Audit;

static void audit_block(Audit *counts, const char *what, const void *data, size_t size) {
    const uint64_t program = skies_state_program()->base, program_size = skies_state_program()->size;
    const uint64_t mem1 = (uint64_t)(uintptr_t)skies_mem1_host;
    const uint64_t stack_top = (uint64_t)(uintptr_t)pthread_get_stackaddr_np(pthread_self());
    const uint64_t stack_size = pthread_get_stacksize_np(pthread_self());
    for (size_t at = 0; at + 8 <= size; at += 4) {
        uint64_t value;
        memcpy(&value, (const char *)data + at, sizeof(value));
        counts->words++;
        if (value < 0x100000000ull || value >= 0x800000000000ull) {
            continue;
        }
        if (value - program < program_size) {
            Dl_info info;
            counts->program++;
            if (dladdr((void *)(uintptr_t)value, &info) != 0 && info.dli_saddr == (void *)(uintptr_t)value) {
                counts->exact++;
            }
        } else if (value - mem1 < SKIES_MEM1_SIZE) {
            counts->mem1++;
        } else if (stack_top - value <= stack_size) {
            counts->stack++;
            if (counts->logged++ < 100) {
                skies_log(SKIES_LOG_INFO, MODULE, "audit: %s + 0x%zX = 0x%llX: the stack", what, at,
                          (unsigned long long)value);
            }
        } else if ((value & 15) == 0 && malloc_zone_from_ptr((void *)(uintptr_t)value) != NULL) {
            counts->heap++;
            if (counts->logged++ < 100) {
                skies_log(SKIES_LOG_INFO, MODULE, "audit: %s + 0x%zX = 0x%llX: a host block of %zu bytes", what, at,
                          (unsigned long long)value, malloc_size((void *)(uintptr_t)value));
            }
        }
    }
}

static void audit(void) {
    Audit counts = {0};
    void *statics;
    size_t size;
    audit_block(&counts, "mem1", skies_mem1_host, SKIES_MEM1_SIZE);
    audit_block(&counts, "image", skies_retail_image, skies_retail_image_size);
    for (uint32_t i = 0; i < skies_retail_symbol_count; i++) {
        char name[32];
        snprintf(name, sizeof(name), "symbol %08X", skies_retail_symbols[i].address);
        audit_block(&counts, name, skies_retail_symbols[i].host, skies_retail_symbols[i].host_size);
    }
    skies_state_statics(0, &statics, &size);
    audit_block(&counts, "game bss", statics, size);
    skies_state_statics(1, &statics, &size);
    audit_block(&counts, "game data", statics, size);
    skies_log(SKIES_LOG_INFO, MODULE,
              "audit: %llu words: %llu into the program (%llu at the start of a symbol), %llu into MEM1, %llu host "
              "blocks, %llu the stack",
              counts.words, counts.program, counts.exact, counts.mem1, counts.heap, counts.stack);
}
#else
static void audit(void) {}
#endif

/* ------------------------------------------------------------------------- */

/* SKIES_STATE's jobs */

typedef enum JobKind { JOB_SAVE, JOB_LOAD, JOB_AUDIT, JOB_KEY, JOB_SLOTS } JobKind;

typedef struct Job {
    JobKind kind;
    int key;
    unsigned int frame;
    char text[1024]; /* the file, or the moves */
    int done;
} Job;

static Job jobs[16];
static unsigned job_count;

/* One part of SKIES_STATE. Returns whether it is a job. */
static int read_job(const char *part, Job *job) {
    static const struct {
        const char *format;
        JobKind kind;
    } Texts[] = {{"save=%u:%1023[^\n]", JOB_SAVE}, {"load=%u:%1023[^\n]", JOB_LOAD}, {"slots=%u:%1023[^\n]", JOB_SLOTS}};
    if (sscanf(part, "f%d=%u", &job->key, &job->frame) == 2 && (job->key == 5 || job->key == 6 || job->key == 8)) {
        job->kind = JOB_KEY;
        return 1;
    }
    if (sscanf(part, "audit=%u", &job->frame) == 1) {
        job->kind = JOB_AUDIT;
        return 1;
    }
    for (size_t i = 0; i < sizeof(Texts) / sizeof(Texts[0]); i++) {
        if (sscanf(part, Texts[i].format, &job->frame, job->text) == 2) {
            job->kind = Texts[i].kind;
            return 1;
        }
    }
    return 0;
}

static void read_setting(void) {
    const char *setting = getenv("SKIES_STATE");
    char *copy, *part, *next;
    if (setting == NULL || (copy = strdup(setting)) == NULL) {
        return;
    }
    for (part = copy; part != NULL && *part != '\0'; part = next) {
        next = strchr(part, ',');
        if (next != NULL) {
            *next++ = '\0';
        }
        if (strcmp(part, "trace=1") == 0) {
            trace_chunks = 1;
        } else if (strcmp(part, "notice=1") == 0) {
            notices = 1;
        } else if (job_count < sizeof(jobs) / sizeof(jobs[0]) && read_job(part, &jobs[job_count])) {
            job_count++;
        } else {
            skies_log(SKIES_LOG_ERROR, MODULE, "SKIES_STATE: cannot read \"%s\"", part);
        }
    }
    free(copy);
}

/* The key as the keyboard sends it, read when the window's events next are. */
static void press_key(int key) {
    SDL_Event event = {0};
    event.key.type = SDL_EVENT_KEY_DOWN;
    event.key.timestamp = SDL_GetTicksNS();
    event.key.scancode = key == 5 ? SDL_SCANCODE_F5 : key == 6 ? SDL_SCANCODE_F6 : SDL_SCANCODE_F8;
    event.key.down = true;
    SDL_PushEvent(&event);
}

/* Returns whether a state was loaded: the frame count is the state's now. */
static int do_job(Job *job) {
    SkiesStateHeader header;
    uint8_t *state;
    int done;
    switch (job->kind) {
    case JOB_KEY:
        press_key(job->key);
        return 0;
    case JOB_SLOTS:
        skies_state_slots_script(job->text);
        return 0;
    case JOB_AUDIT:
        settle();
        audit();
        return 0;
    case JOB_SAVE:
        state = skies_state_take(&header);
        done = state != NULL && skies_state_file_write(job->text, &header, NULL, state);
        break;
    default:
        state = skies_state_file_read(job->text, &header);
        done = state != NULL && skies_state_put_back(&header, state);
        break;
    }
    free(state);
    if (done && notices) {
        skies_save_state_notice(job->kind == JOB_SAVE ? "Saved" : "Loaded");
    }
    return done && job->kind == JOB_LOAD;
}

/*
 * skies_save_state_poll (port; save states).
 * Game: none. The top of the main loop, where one frame is over and the next has not begun.
 * In: SKIES_STATE's jobs, the frame count, and what the player asked for (save_state_slots.cpp).
 * Out: none.
 * Side effects: a job whose frame has just ended is done, once; then what the player asked for;
 *   then an automatic save, when one is due (src/features/saves/auto_save.c).
 * Confirmed: the development notes, "Results".
 */
void skies_save_state_poll(void) {
    static int read;
    if (!read) {
        read = 1;
        read_setting();
    }
    for (unsigned i = 0; i < job_count; i++) {
        if (!jobs[i].done && skies_vi_frames() == jobs[i].frame) {
            jobs[i].done = 1;
            if (do_job(&jobs[i])) {
                return;
            }
        }
    }
    if (!skies_state_slots_poll()) {
        skies_auto_save_poll();
    }
}
