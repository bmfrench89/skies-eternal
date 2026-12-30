/*
 * harness: runs the game's own code, linked whole, with no disc.
 *
 * Built by bench.py from the finished build's objects (everything but src/app/main.c); docs/offline-bench.md.
 */
#include "harness.h"
#include <aurora/dvd.h>

/* --- the game's functions and variables used here --- */
extern int game_boot(void);
extern void game_reset_every_system(void);
extern void video_start_frame(void);
extern void render_note_frame_start(int);
extern void render_set_clear_colour(int, int, int);
extern void deferred_frame_reset(int);
extern void controller_read_pads(void);
extern void controller_update_directions(void);
extern void pad_rows_update(void);
extern void deferred_replay_sorted(int);
extern void frame_pacing_wait(void);
extern u32 fn_8023F704(void);
extern void fn_8025228C(u32, float, float, float, float, float, float);
extern void text_draw_queued_records(void);
extern void fade_flush_quads(void);
extern u32 frame_start_retrace_count;
extern int boot_first_session, reset_in_progress, main_mode;

extern void *arena_allocate_list0(u32 size);
extern void *model_load_register_textures(void *resource);
extern void render_texture_select_list(void *list);
extern void render_matrix_push(void);
extern void render_matrix_pop(void);
extern void render_matrix_translate(void *m, float x, float y, float z);
extern void render_matrix_rotate_yxz(void *m, int x, int y, int z);
extern void render_matrix_scale(void *m, float x, float y, float z);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern void scene_light_give_all(void);
extern void camera_reset_view_from_eye(void *camera);
extern void model_draw_with_staged_command(u32 render_flags, u32 handle);
extern s32 texture_cache_register_list(void *list);
extern void *field_record_model_textures(void **textures, void *record, s32 index);

typedef struct Camera {
    float position[3];
    float vector[3];
    s16 roll;
    s16 angle;
    u32 mode;
} Camera;

static void log_callback(AuroraLogLevel level, const char *module, const char *message, unsigned int length) {
    if (level >= LOG_WARNING || getenv("HARNESS_VERBOSE") != NULL) {
        fprintf(stderr, "[%d %s] %.*s\n", (int)level, module, (int)length, message);
    }
    if (level == LOG_FATAL) {
        abort();
    }
}

const char *option(int argc, char **argv, const char *name) {
    size_t n = strlen(name);
    int i;
    for (i = 1; i < argc; i++) {
        if (strncmp(argv[i], name, n) == 0 && argv[i][n] == '=') {
            return argv[i] + n + 1;
        }
    }
    return NULL;
}

float number(int argc, char **argv, const char *name, float fallback) {
    const char *s = option(argc, argv, name);
    return s != NULL ? (float)atof(s) : fallback;
}

/* A host file into the game's tracked arena, as the loader leaves one. */
static void *load_file(const char *path, u32 *length) {
    FILE *f = fopen(path, "rb");
    long size;
    void *block;
    if (f == NULL) {
        fprintf(stderr, "cannot open %s\n", path);
        exit(2);
    }
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    fseek(f, 0, SEEK_SET);
    block = arena_allocate_list0((u32)size);
    if (block == NULL || fread(block, 1, (size_t)size, f) != (size_t)size) {
        fprintf(stderr, "cannot read %s\n", path);
        exit(2);
    }
    fclose(f);
    *length = (u32)size;
    return block;
}

typedef struct Record {
    s32 id, key;
    GuestPtr links, reveals, parameters, models, ground, motions, textures;
    char name[0x20];
    float position[3], rotation[3], scale[3];
} Record;
_Static_assert(sizeof(Record) == 0x68, "record");

/* One frame's start and end as skies_game_main has them (src/game/system/main.c), around whatever the
 * harness puts in main_mode_dispatch's place. */
void frame_begin(void) {
    frame_start_retrace_count = fn_8023F704();
    video_start_frame();
    render_note_frame_start(0);
    fn_8025228C(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    render_set_clear_colour(0, 0, 0);
    controller_read_pads();
    controller_update_directions();
    pad_rows_update();
}

void frame_end(const char *picture) {
    deferred_replay_sorted(1);
    text_draw_queued_records();
    fade_flush_quads();
    if (picture != NULL) {
        skies_capture_to(picture);
    }
    frame_pacing_wait();
}

/* The field mode: route=362 letter=b, the files in files=<folder>/field; every=<n> saves a picture each n frames. */
extern int main_mode;
extern unsigned int main_mode_states[];
extern void *player_actor, *player_task;
extern s32 player_script_held;

extern int skies_field_scripts_open(const char *root, const char *folder, int mods_only);
extern void skies_script_set_reporter(void (*)(int level, const char *message));
static void script_report(int level, const char *message) {
    fprintf(stderr, "[script %d] %s\n", level, message);
}

extern void harness_field_trace(int frame);
extern void harness_field_flags(int frame);
extern int harness_skip;
static int field_run(int argc, char **argv, int frames, const char *out) {
    int frame, every = (int)number(argc, argv, "every", 0);
    unsigned int state = 99;
    const char *letter = option(argc, argv, "letter");

    harness_skip = (int)number(argc, argv, "skip", 0);
    harness_field_data();
    if ((int)number(argc, argv, "route", 362) == 99) {
        extern void harness_world_data(void);
        extern int skies_mod_islands_load(const char *folder);
        harness_world_data();
        fprintf(stderr, "%d island(s)\n", skies_mod_islands_load(option(argc, argv, "scripts")));
    }
    if (option(argc, argv, "autopilot") != NULL && !skies_autopilot_open(option(argc, argv, "autopilot"))) {
        return 2;
    }
    if (option(argc, argv, "pad") != NULL && !skies_pad_script(option(argc, argv, "pad"))) {
        return 2;
    }
    for (frame = 0; frame <= frames; frame++) {
        char picture[1024];
        const char *path = NULL;
        frame_begin();
        if (frame == 0) {
            fprintf(stderr, "game_reset_every_system\n");
            game_reset_every_system();
            if ((int)number(argc, argv, "route", 362) == 99) {
                extern void harness_world_enter(void);
                harness_world_enter();
            }
            harness_field_enter((int)number(argc, argv, "route", 362), letter != NULL ? letter[0] : 'b');
            frame_end(NULL);
            continue;
        }
        if (option(argc, argv, "nofade") != NULL) {
            extern void fade_layer_set_active(int);
            fade_layer_set_active(0);
        }
        if (option(argc, argv, "nocull") != NULL) {
            extern int object_draw_cull_off;
            object_draw_cull_off = 1;
        }
        if (option(argc, argv, "route") != NULL && atoi(option(argc, argv, "route")) == 99) {
            extern void harness_world_frame(void);
            harness_world_frame();
        }
        harness_field_frame();
        harness_field_flags(frame);
        if (option(argc, argv, "trace") != NULL) {
            harness_field_trace(frame);
        }
        if (main_mode_states[6] != state) {
            state = main_mode_states[6];
            fprintf(stderr, "frame %d: field state %u, mode %d, player %p\n", frame, state, main_mode, player_actor);
        }
        if (out != NULL && (frame == frames || (every != 0 && frame % every == 0))) {
            snprintf(picture, sizeof(picture), frame == frames ? "%s" : "%s.%05d.png", out, frame);
            path = picture;
        }
        if (path != NULL) {
            skies_capture_to(path);
        }
        if (player_actor != NULL &&
            (frame % (option(argc, argv, "where") ? atoi(option(argc, argv, "where")) : 30) == 0 || frame == frames)) {
            float *p = (float *)((u8 *)player_actor + 0x38);
            fprintf(stderr, "frame %d: player at %.2f %.2f %.2f, turned %d, state %d\n", frame, p[0], p[1], p[2],
                    *(s32 *)((u8 *)player_actor + 0x48), *(s16 *)((u8 *)player_actor + 0x170));
            {
                extern float camera_view[];
                fprintf(stderr, "    camera %.1f %.1f %.1f looks %.3f %.3f %.3f, held %d, state %d\n", camera_view[0],
                        camera_view[1], camera_view[2], camera_view[3], camera_view[4], camera_view[5],
                        player_script_held, *((u8 *)player_task + 0x19));
                if (main_mode == 6 && (int)number(argc, argv, "route", 362) == 99) {
                    extern char world_cell_load_status[6][7];
                    extern int world_cell_object_count;
                    int r, c;
                    fprintf(stderr, "    cells");
                    for (r = 0; r < 6; r++) {
                        fprintf(stderr, " ");
                        for (c = 0; c < 7; c++) {
                            fprintf(stderr, "%c",
                                    world_cell_load_status[r][c] < 32 ? '?' : world_cell_load_status[r][c]);
                        }
                    }
                    fprintf(stderr, ", %d objects\n", world_cell_object_count);
                }
            }
        }
        if (frame == frames && option(argc, argv, "watch") != NULL) {
            harness_watch_stop(option(argc, argv, "watch"));
        }
        frame_pacing_wait();
    }
    skies_exit(0);
}

/* A real fault: the port's write barrier (src/host/write_barrier.c) takes its own page faults first and passes the
 * rest to the handler set before it, this one. bench.py --gdb stops here for the backtrace. */
#include <execinfo.h>
#include <signal.h>
#include <unistd.h>
__attribute__((noinline)) void harness_crash(int sig) {
    void *frames[40];
    int n = backtrace(frames, 40);
    fprintf(stderr, "crash: signal %d\n", sig);
    backtrace_symbols_fd(frames, n, 2);
    _exit(128 + sig);
}

int main(int argc, char **argv) {
    AuroraConfig config = {0};
    const char *model = option(argc, argv, "model");
    const char *out = option(argc, argv, "out");
    const char *backend = option(argc, argv, "backend");
    int frames = (int)number(argc, argv, "frames", 8);
    u32 flags = (u32)strtoul(option(argc, argv, "flags") ? option(argc, argv, "flags") : "0", NULL, 0);
    Camera camera;
    u32 length;
    s32 *file;
    int frame, i;

    signal(SIGSEGV, harness_crash);
    signal(SIGBUS, harness_crash);
    skies_divide_by_zero_install();
    skies_audio_mute(1);
    skies_fast_enable();
    skies_background_enable();
    config.appName = "skies-harness";
    config.desiredBackend = backend != NULL && strcmp(backend, "null") == 0 ? BACKEND_NULL
                            : backend != NULL && strcmp(backend, "gl") == 0 ? BACKEND_OPENGLES
                                                                            : BACKEND_VULKAN;
    config.allowCpuAdapter = true;
    config.windowWidth = (u32)number(argc, argv, "width", 1280);
    config.windowHeight = (u32)number(argc, argv, "height", 960);
    config.mem1Size = SKIES_MEM1_SIZE;
    config.mem2Size = ARAM_DEFAULT_SIZE;
    config.logCallback = log_callback;
    config.logLevel = LOG_INFO;
    aurora_initialize(argc, argv, &config);
    if (option(argc, argv, "mode") != NULL && strcmp(option(argc, argv, "mode"), "fight") == 0) {
        extern void harness_fight_tables(void);
        harness_fight_tables();
    }
    if (option(argc, argv, "disc") != NULL) {
        if (!aurora_dvd_open(option(argc, argv, "disc"))) {
            fprintf(stderr, "cannot open the disc image\n");
            return 2;
        }
        skies_dvd_load_layout(option(argc, argv, "disc"));
        if (option(argc, argv, "files") != NULL) {
            skies_mod_files_configure(option(argc, argv, "files"));
        }
        if (option(argc, argv, "scripts") != NULL) {
            char retail[1100]; /* the field scripts of the mods in <folder>/mods, and nothing else */
            snprintf(retail, sizeof(retail), "%s/retail", option(argc, argv, "scripts"));
            skies_script_set_reporter(script_report);
            {
                extern void skies_scripts_configure(const char *);
                skies_scripts_configure(option(argc, argv, "scripts"));
            }
            {
                extern void skies_language_primary_disc(const char *);
                skies_language_primary_disc(option(argc, argv, "disc"));
            }
            harness_field_data(); /* the compiler looks a command's number up in the table */
            if (option(argc, argv, "compile") != NULL) {
                extern int harness_compile(const char *in, const char *out);
                int code = harness_compile(option(argc, argv, "compile"), option(argc, argv, "to"));
                fflush(NULL);
                _exit(code); /* aurora was not opened, so an ordinary exit can hang or stop on its threads */
            }
            if (!skies_field_scripts_open(retail, option(argc, argv, "scripts"), 1)) {
                return 2;
            }
        }
        if (!skies_mod_files_load()) {
            fprintf(stderr, "the files folder could not be used\n");
            return 2;
        }
    }
    if (!skies_font_load_builtin()) {
        return 2;
    }
    { /* the disc's cull tables as far as they can be told: solid strips hide their back, a see-through
         strip's two walks (layers 3 and 4) draw the far side first and then the near one */
        extern u32 strip_cull_modes_reversed[2][5], strip_cull_modes[2][5];
        u32 hide = (u32)number(argc, argv, "cull", 1), other = hide == 0 ? 0 : 3 - hide;
        for (i = 0; i < 2; i++) {
            u32 forward[5] = {hide, hide, 0, other, hide}, reversed[5] = {other, other, 0, hide, other};
            memcpy(strip_cull_modes[i], forward, sizeof(forward));
            memcpy(strip_cull_modes_reversed[i], reversed, sizeof(reversed));
        }
    }
    if (option(argc, argv, "watch") != NULL) {
        harness_watch_start();
    }
    harness_stand_ins();
    skies_vi_start(0);

    boot_first_session = 1;
    reset_in_progress = 0;
    fprintf(stderr, "game_boot\n");
    if (!game_boot()) {
        fprintf(stderr, "game_boot failed\n");
        return 2;
    }
    if (option(argc, argv, "mode") != NULL && strcmp(option(argc, argv, "mode"), "field") == 0) {
        return field_run(argc, argv, frames, out);
    }
    if (option(argc, argv, "mode") != NULL && strcmp(option(argc, argv, "mode"), "fight") == 0) {
        extern int harness_fight_run(int argc, char **argv, const char *out);
        return harness_fight_run(argc, argv, out);
    }
    camera.position[0] = number(argc, argv, "eyex", 90);
    camera.position[1] = number(argc, argv, "eyey", 80);
    camera.position[2] = number(argc, argv, "eyez", 160);
    camera.vector[0] = number(argc, argv, "atx", 20);
    camera.vector[1] = number(argc, argv, "aty", 15);
    camera.vector[2] = number(argc, argv, "atz", 0);
    camera.roll = 0;
    camera.angle = 0x2AAA;
    camera.mode = 2;

    for (frame = 0; frame <= frames; frame++) {
        frame_begin();
        if (frame == 0) {
            /* As the game's mode 0 (main_mode_dispatch), without the sound banks of mode 2. */
            fprintf(stderr, "game_reset_every_system\n");
            game_reset_every_system();
            main_mode = 1; /* no mode of the game's own: no route's special cases */
            fprintf(stderr, "load\n");
            file = load_file(model, &length);
            file = model_load_register_textures(file);
            fprintf(stderr, "loaded %s: %d record(s)\n", model, file[0]);
            for (i = 0; i < file[0]; i++) {
                void *textures = NULL;
                field_record_model_textures(&textures, (Record *)HOST((u32)file[1]) + i, 0);
                if (textures != NULL && texture_cache_register_list(textures) == -1) {
                    fprintf(stderr, "record %d: a texture could not be registered\n", i);
                }
            }
            frame_end(NULL);
            continue;
        }
        deferred_frame_reset(1);
        camera_reset_view_from_eye(&camera);
        scene_light_give_all();
        for (i = 0; i < file[0]; i++) {
            Record *record = (Record *)HOST((u32)file[1]) + i;
            void *textures = NULL;
            void *object = record->models != 0 ? field_record_model_textures(&textures, record, 0) : NULL;
            if (object == NULL || strcmp(record->name, "goscript") == 0) { /* a thing to touch is hidden in the game */
                continue;
            }
            render_texture_select_list(textures);
            render_matrix_push();
            light_bank1_to_view_space();
            light_bank2_to_view_space();
            render_matrix_translate(0, record->position[0], record->position[1], record->position[2]);
            render_matrix_rotate_yxz(0, (int)(record->rotation[0] * 182.04445f),
                                     (int)(record->rotation[1] * 182.04445f), (int)(record->rotation[2] * 182.04445f));
            render_matrix_scale(0, record->scale[0], record->scale[1], record->scale[2]);
            model_draw_with_staged_command(flags, GUEST(object));
            render_matrix_pop();
        }
        if (frame == frames && option(argc, argv, "watch") != NULL) {
            harness_watch_stop(option(argc, argv, "watch"));
        }
        frame_end(frame == frames ? out : NULL);
    }
    skies_exit(0);
}
