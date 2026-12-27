/*
 * field.c: the game's own field mode on made-up files.
 *
 * harness_field_data writes the field's strings, handler tables and the player's numbers by meaning
 * (each from the source comment named beside it); harness_field_enter asks for a route, as a door does;
 * harness_field_frame is skies_game_main's frame (src/game/system/main.c) from the pad to the present.
 */
#include "harness.h"
#include "field_script_state.h"

void harness_tables(void); /* tables_field.c, written by tables.py */

/* --- strings (field_runtime.c, player_change.c, script_runtime.c, texture_cache.c) --- */
extern char *sound_file_path_prefix, script_sound_path_suffix[], sound_track_load_stream_format[],
    sound_track_suffix_a[], sound_track_suffix_b[];
extern char field_directory_path[], player_model_path[], field_stage_path_format[], stage_handler_find_format1[],
    stage_handler_find_format2[], path_follower_record_name[], script_start_entry_name[], script_loop_entry_name[],
    texture_name_suffix[], texture_file_inner_magic[], texture_file_magic[], file_path_separator[],
    script_entry_select_number_format[], disc_root_path[], model_file_magic[], model_file_magic_other[];

/* --- the camera (field_camera.c, camera_kinds.c: "Entry N of the update table") --- */
extern void *field_camera_kind_updates[], *camera_kind_setup_handlers[];
extern float camera_marker_sphere_template[];
extern void camera_update_set_mode7(), camera_follow_step(), camera_kind2_update(), camera_kind3_update(),
    camera_kind4_update(), camera_kind5_update(), camera_kind6_update(), camera_kind7_update_paths(),
    camera_kind8_update(), camera_kind9_update(), camera_kind10_update(), camera_kind11_update(),
    camera_free_look_step(), worldmap_flying_camera();
extern void camera_kind0_setup(), camera_follow_setup(), camera_kind2_setup(), camera_kind3_setup(),
    camera_kind4_setup(), camera_kind5_setup(), camera_kind6_setup(), camera_kind7_setup(), camera_kind8_setup(),
    camera_kind9_setup(), camera_kind10_setup(), camera_kind11_setup(), camera_kind12_setup(), camera_kind13_setup();

/* --- the player (player_change.c, field_scripts.c; docs/game/moving-around.md, field-collision.md) --- */
extern void *player_action_handlers[];
extern float player_variant_records[];
extern float player_step_effects[];
extern void player_ground_stand_step(), field_player_move_tick(), player_ground_move_ramped_step(),
    player_ground_move_step();

/* The names whose objects get a touch volume, and its mask and id (collision_list_build_attach): on the disc 55 rows
 * sorted by name. A record whose name is not here, or whose mask is 0, can be neither touched nor bumped into. */
typedef struct {
    char name[16];
    s16 length, suffixes;
    char suffix[4];
    u32 value;
} VolumeName;
_Static_assert(sizeof(VolumeName) == 0x1C, "a volume name's row");
extern VolumeName collision_volume_names[0x37];
extern s16 camera_task_stopped;
extern s32 ship_special_volume_types[8]; /* the ids of ladders, ropes and bars; 0 would make an id of 0 one */

static void volume_name(int row, const char *name, u16 mask, u16 id) {
    memset(&collision_volume_names[row], 0, sizeof(VolumeName));
    strncpy(collision_volume_names[row].name, name, 16);
    collision_volume_names[row].length = (s16)strlen(name);
    collision_volume_names[row].value = (u32)mask << 16 | id;
}

void harness_field_data(void) {
    int i, k;

    harness_tables();
    strcpy(field_directory_path, "/field/");
    strcpy(player_model_path, "/player.mld");
    strcpy(field_stage_path_format, "%sme%03d%c.sct");
    strcpy(stage_handler_find_format1, "%sa%03d%c.mld");
    strcpy(stage_handler_find_format2, "stage%04d");
    strcpy(path_follower_record_name, "(path)");
    strcpy(script_start_entry_name, "init");
    strcpy(script_loop_entry_name, "loop");
    camera_task_stopped = 1; /* field_camera_task_create makes the camera only while it is set */
    volume_name(0, "fldShip", 0x0400, 0x203);
    volume_name(1, "goscript", 0x0200, 0x201); /* not solid (0x4800) and not in the camera's way (0x1800) */
    volume_name(2, "objPlayerAct", 0x0400, 0x202);
    volume_name(3, "~", 0, 0); /* the look-up stops at a name that sorts after the one it looks for */
    for (i = 0; i < 8; i++) {
        ship_special_volume_types[i] = -1;
    }
    sound_file_path_prefix = "/sound/"; /* a sound file the disc lacks is passed over (track.c) */
    strcpy(script_sound_path_suffix, ".snd");
    strcpy(sound_track_load_stream_format, "%s%s");
    strcpy(sound_track_suffix_a, ".inf");
    strcpy(sound_track_suffix_b, ".smp");
    strcpy(texture_name_suffix, ".gvr");
    strcpy(file_path_separator, "\\"); /* file_request.c turns each one into '/': empty, the loop never ends */
    strcpy(script_entry_select_number_format, "M%05d");
    strcpy(disc_root_path, "/");
    strcpy(model_file_magic, "NJCM");
    strcpy(model_file_magic_other, "NJBM");
    memcpy(texture_file_inner_magic, "GVRT", 4);
    memcpy(texture_file_magic, "GCIX", 4);

    field_camera_kind_updates[0] = camera_update_set_mode7;
    field_camera_kind_updates[1] = camera_follow_step;
    field_camera_kind_updates[2] = camera_kind2_update;
    field_camera_kind_updates[3] = camera_kind3_update;
    field_camera_kind_updates[4] = camera_kind4_update;
    field_camera_kind_updates[5] = camera_kind5_update;
    field_camera_kind_updates[6] = camera_kind6_update;
    field_camera_kind_updates[7] = camera_kind7_update_paths;
    field_camera_kind_updates[8] = camera_kind8_update;
    field_camera_kind_updates[9] = camera_kind9_update;
    field_camera_kind_updates[10] = camera_kind10_update;
    field_camera_kind_updates[11] = camera_kind11_update;
    field_camera_kind_updates[12] = camera_free_look_step;
    field_camera_kind_updates[13] = worldmap_flying_camera;
    field_camera_kind_updates[14] = camera_update_set_mode7;
    field_camera_kind_updates[15] = camera_update_set_mode7;
    camera_kind_setup_handlers[0] = camera_kind0_setup;
    camera_kind_setup_handlers[1] = camera_follow_setup;
    camera_kind_setup_handlers[2] = camera_kind2_setup;
    camera_kind_setup_handlers[3] = camera_kind3_setup;
    camera_kind_setup_handlers[4] = camera_kind4_setup;
    camera_kind_setup_handlers[5] = camera_kind5_setup;
    camera_kind_setup_handlers[6] = camera_kind6_setup;
    camera_kind_setup_handlers[7] = camera_kind7_setup;
    camera_kind_setup_handlers[8] = camera_kind8_setup;
    camera_kind_setup_handlers[9] = camera_kind9_setup;
    camera_kind_setup_handlers[10] = camera_kind10_setup;
    camera_kind_setup_handlers[11] = camera_kind11_setup;
    camera_kind_setup_handlers[12] = camera_kind12_setup;
    camera_kind_setup_handlers[13] = camera_kind13_setup;
    camera_kind_setup_handlers[14] = camera_kind0_setup;
    camera_kind_setup_handlers[15] = camera_kind0_setup;
    camera_marker_sphere_template[0] = camera_marker_sphere_template[1] = camera_marker_sphere_template[2] = 0.0f;
    camera_marker_sphere_template[3] = 5.0f;

    for (i = 0; i < 26; i++) {
        player_action_handlers[i] = player_ground_stand_step;
    }
    player_action_handlers[1] = player_ground_stand_step;       /* goes to 2 when the stick moves */
    player_action_handlers[2] = field_player_move_tick;         /* walking: to 1 still, to 3 above the walk speed */
    player_action_handlers[3] = player_ground_move_ramped_step; /* running: to 2 below it, to 4 above the run speed */
    player_action_handlers[4] = player_ground_move_step;        /* flat out: to 3 below it */
    for (i = 0; i < 5; i++) {
        static const float speeds[5][4] = {{1.7f, 1.2f, 0.6f, 1.0f},
                                           {1.7f, 1.2f, 0.6f, 1.0f},
                                           {1.36f, 0.96f, 0.48f, 0.8f},
                                           {1.36f, 0.96f, 0.48f, 0.8f},
                                           {0.85f, 0.6f, 0.3f, 0.5f}};
        float *row = player_variant_records + 41 * i;
        float *box = row + 0x34 / 4;
        /* three floor points: his centre, then 4 to each side and 6.8 ahead */
        row[0] = row[1] = row[2] = 0.0f;
        row[3] = 4.0f, row[4] = 0.0f, row[5] = 6.8f;
        row[6] = -4.0f, row[7] = 0.0f, row[8] = 6.8f;
        row[0x2C / 4] = 14.0f; /* a height for the camera and the map trail; not known */
        /* the box he touches things with: eight corners. Its size is not known; boxes 7 and 9.1 ahead answer. */
        for (k = 0; k < 8; k++) {
            box[3 * k] = (k & 1) ? 4.0f : -4.0f;
            box[3 * k + 1] = (k & 2) ? 16.0f : 2.0f;
            box[3 * k + 2] = (k & 4) ? 9.5f : 0.0f;
        }
        memcpy(row + 0x94 / 4, speeds[i], 16);
    }
}

/* --- entering --- */
typedef struct Route {
    s32 previous;
    s32 number;
    char letter;
    char pad[3];
    u32 map, player;
} Route;
extern Route party_route;
extern int main_mode, field_stage_requested;
extern unsigned int main_mode_states[];
extern void main_mode_enter(s32 mode);
extern void main_mode_dispatch(void);
extern unsigned char script_byte_variables[];

void harness_field_enter(int route, char letter) {
    party_route.previous = 0;
    party_route.number = route;
    party_route.letter = letter;
    field_stage_requested = 1;
    main_mode_enter(6);
}

/* --- a frame: main.c's, from the pad on --- */
extern int reset_in_progress;
extern void *deferred_callback;
extern FieldScriptState field_script_state;
extern void system_poll_reset_and_disc(int), deferred_frame_reset(int), deferred_replay_sorted(int),
    script_fade_overlay_draw(void), message_window_draw(void), text_draw_queued_records(void),
    deferred_callback_run(void), fade_wipe_draw(void), fade_flush_quads(void), loader_cache_drive_status(void);

int harness_skip; /* skip=<bits>: leave a step of the frame out, to see what covers the picture */
#define STEP(bit, call)                                                                                                \
    do {                                                                                                               \
        if ((harness_skip & (bit)) == 0) {                                                                             \
            call;                                                                                                      \
        }                                                                                                              \
    } while (0)

void harness_field_frame(void) {
    deferred_frame_reset(1);
    main_mode_dispatch();
    STEP(1, deferred_replay_sorted(1));
    if (main_mode == 6 && field_script_state.phase < -1.023f) {
        STEP(2, script_fade_overlay_draw());
    }
    if (deferred_callback != 0) {
        STEP(4, message_window_draw());
        STEP(8, text_draw_queued_records());
        if (main_mode == 6) {
            STEP(16, deferred_callback_run());
        }
        STEP(32, fade_wipe_draw());
    } else {
        if (main_mode == 6) {
            STEP(16, deferred_callback_run());
        }
        STEP(32, fade_wipe_draw());
        STEP(4, message_window_draw());
        STEP(8, text_draw_queued_records());
    }
    if (main_mode == 6 && field_script_state.phase >= -1.023f) {
        STEP(2, script_fade_overlay_draw());
    }
    STEP(64, fade_flush_quads());
}

/* trace=1: where the field script stands, each frame it changes. */
extern struct {
    s32 flags;
    u16 kind;
    u16 pad;
    int (*handler)();
} script_opcode_table[];
void harness_field_flags(int frame) {
    extern unsigned int event_flag_bits[];
    static unsigned int last[2];
    int i;
    for (i = 0; i < 2; i++) {
        unsigned int now = event_flag_bits[(0xD20 >> 5) + i];
        if (now != last[i]) {
            fprintf(stderr, "frame %d: flags 0x%X.. %08X -> %08X\n", frame, 0xD20 + 32 * i, last[i], now);
            last[i] = now;
        }
    }
}

void harness_field_trace(int frame) {
    static u32 last_cursor = 0xFFFFFFFF, last_running;
    static float last_phase = 99.0f;
    u8 *state = (u8 *)&field_script_state;
    u32 base = *(u32 *)state, cursor = *(u32 *)(state + 4), records = *(u32 *)(state + 0x10);
    u32 opcode = cursor != 0 ? *(u32 *)HOST(cursor) : 0;
    u32 running = 0;
    char text[400] = "";
    int i;
    for (i = 0; i < 0x180 && records != 0; i++) {
        u8 *r = (u8 *)HOST(records) + i * 0x34;
        if (*(u16 *)(r + 0) != 0 || *(u16 *)(r + 2) != 0) {
            running = running * 31 + (u32)i + *(u32 *)r;
        }
    }
    if (cursor != last_cursor || running != last_running || field_script_state.phase != last_phase) {
        snprintf(text, sizeof(text), "script at +0x%X, command 0x%X", cursor - base, opcode);
        fprintf(stderr, "frame %d: %s, records %u (hash %08X), fade %.3f mode %d colour %d %d %d\n", frame, text,
                field_script_state.mode_0A_u16, running, field_script_state.phase, field_script_state.mode_C63,
                field_script_state.red_C62, field_script_state.green_C61, field_script_state.blue_C60);
        last_cursor = cursor;
        last_running = running;
        last_phase = field_script_state.phase;
    }
}

/* The player's shadow is drawn through a filter over the whole screen whose colours are the disc's (screen_filter.c);
 * with zeros it paints the screen black. The harness draws no shadow (bench.py wraps the function that records one). */
void __wrap_deferred_record_model(GuestPtr handle, f32 *vector) {
    (void)handle;
    (void)vector;
}
