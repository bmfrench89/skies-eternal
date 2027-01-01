/*
 * What each of the launcher's options does (options.h).
 *
 * A row names an option's flags and the function that sets it from a whole command line, on or
 * off. At the start only the rows whose flags are given run, so a run without options touches
 * nothing. In the game, a row runs when its flags differ between the command line the game runs
 * with and the new one, between two frames (skies_options_change).
 *
 * To let a new option change while the game runs, give it a row here. One without a row waits
 * for the next start, and the launcher's page in the game says so: the renderer, the text's
 * language, the voices and the title logo are read as the game starts.
 */

#include "options.h"

#include "../../game/include/scene_hooks.h"
#include "../../host/platform.h"
#include "../dialogue/auto_advance.h"
#include "../savestate/save_state.h"

#include <aurora/aurora.h>
#include <aurora/gfx.h>

#include <SDL3/SDL_video.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::options"

int skies_flag(int argc, char *const argv[], const char *name) {
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], name) == 0) {
            return 1;
        }
    }
    return 0;
}

const char *skies_argument(int argc, char *const argv[], const char *name) {
    size_t length = strlen(name);
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], name) == 0 && i + 1 < argc) {
            return argv[i + 1];
        }
        if (strncmp(argv[i], name, length) == 0 && argv[i][length] == '=') {
            return argv[i] + length + 1;
        }
    }
    return NULL;
}

/* The command line being applied, and whether the game is under way. */
typedef struct Line {
    int argc;
    char *const *argv;
    int playing;
} Line;

static Line now;   /* the one the game runs with */
static Line tried; /* and the one skies_options_try last took */

static int has(const Line *line, const char *name) { return skies_flag(line->argc, line->argv, name); }
static const char *value(const Line *line, const char *name) { return skies_argument(line->argc, line->argv, name); }

static unsigned int number(const char *text) { return (unsigned int)strtoul(text, NULL, 10); }

/* Whether presenting waits for the display's refresh. The VI layer paces frames itself
 * (src/host/vi.c), and --fast relies on presents that never wait. Without vsync aurora
 * presents in Mailbox mode, which never tears, where the backend has it; Metal has no
 * mailbox, so aurora takes Immediate there, which turns CAMetalLayer's displaySyncEnabled
 * off, and in full screen a Mac showed each new frame from wherever the display had got
 * to: a tear line across the picture in fast camera pans (the opening's cutscenes, a
 * player's report on an M1 Pro; the development notes). On the Mac presenting waits
 * (Fifo) except under --fast: 30 ticks a second, or --fps's rate when it matches the
 * display, come no faster than it refreshes, so a present waits only for the next refresh. */
int skies_vsync_wanted(int argc, char *const argv[]) {
    if (skies_flag(argc, argv, "--fast")) {
        return 0;
    }
    if (skies_flag(argc, argv, "--vsync") || skies_flag(argc, argv, "--no-vsync")) {
        return skies_flag(argc, argv, "--vsync"); /* the launcher's V-Sync */
    }
#ifdef __APPLE__
    return 1;
#else
    return 0;
#endif
}

/* --- what each option does --------------------------------------------------------- */

/* Each returns 0 for a value the option doesn't take. */

#define SWITCH(name, flag, set)                                                                                        \
    static int name(const Line *line) {                                                                                \
        set(has(line, flag));                                                                                          \
        return 1;                                                                                                      \
    }
/* The same for one that is on unless its flag is given. */
#define SWITCH_OFF(name, flag, set)                                                                                    \
    static int name(const Line *line) {                                                                                \
        set(!has(line, flag));                                                                                         \
        return 1;                                                                                                      \
    }
/* A look: `--flag` as it is by default, `--flag=mode`, or off. */
#define LOOK(name, flag, configure, off)                                                                               \
    static int name(const Line *line) {                                                                                \
        if (has(line, flag)) {                                                                                         \
            return configure(NULL);                                                                                    \
        }                                                                                                              \
        if (value(line, flag) != NULL) {                                                                               \
            return configure(value(line, flag));                                                                       \
        }                                                                                                              \
        off();                                                                                                         \
        return 1;                                                                                                      \
    }

SWITCH(load_where_saved, "--load-where-saved", skies_load_where_saved_enable)
SWITCH(save_files, "--save-files", skies_save_files_enable)
SWITCH(quick_ladders, "--quick-ladders", skies_quick_ladders_enable)
SWITCH(quick_diving, "--quick-diving", skies_quick_diving_enable)
SWITCH(quick_moonfish, "--quick-moonfish", skies_quick_moonfish_enable)
SWITCH(cigar, "--cigar", skies_cigar_enable)
SWITCH(dreamcast_scenes, "--dreamcast-scenes", skies_dreamcast_scenes_enable)
SWITCH(dreamcast_dancer, "--dreamcast-dancer", skies_dreamcast_dancer_enable)
SWITCH(dreamcast_fog, "--dreamcast-fog", skies_dreamcast_fog_enable)
SWITCH(skip_spells, "--skip-spells", skies_spell_skip_enable)
SWITCH(dialogue_log, "--dialogue-log", skies_dialogue_log_enable)
SWITCH(battle_buttons, "--battle-buttons", skies_battle_buttons_enable)
SWITCH(battle_bar, "--battle-bar", skies_battle_bar_enable)
SWITCH(live_battles, "--live-battles", skies_live_battle_enable)
SWITCH(new_game_plus, "--new-game-plus", skies_new_game_plus_enable)
SWITCH(hold_b, "--hold-b-skips-battles", skies_rates_hold_b_enable)
SWITCH(soften, "--soften", skies_soften_enable)
SWITCH(show_fps, "--show-fps", skies_show_fps_enable)
SWITCH_OFF(text_fixes, "--no-text-fixes", skies_text_fixes_enable)
SWITCH_OFF(photo_mode, "--no-photo-mode", skies_photo_enable)
SWITCH_OFF(save_states, "--no-save-states", skies_save_states_enable)
SWITCH_OFF(encounters, "--no-encounters", skies_cheat_menu_encounters)
SWITCH_OFF(display_sync, "--no-display-sync", skies_display_sync_set)
LOOK(cel_shade, "--cel-shade", skies_cel_shade_configure, skies_cel_shade_off)
LOOK(bloom, "--bloom", skies_bloom_configure, skies_bloom_off)
LOOK(psx, "--psx", skies_psx_configure, skies_psx_off)
LOOK(valkyria, "--valkyria", skies_painterly_configure, skies_painterly_off)
LOOK(god_rays, "--god-rays", skies_god_rays_configure, skies_god_rays_off)
LOOK(day_night, "--day-night", skies_day_night_configure, skies_day_night_off)
LOOK(ship_traffic, "--ship-traffic", skies_ship_traffic_configure, skies_ship_traffic_off)
LOOK(bump_map, "--bump-map", skies_bump_map_configure, skies_bump_map_off)
LOOK(weather, "--weather", skies_weather_configure, skies_weather_off)

/* The weather's storms are made of real clouds, so either option has them on. */
static int real_clouds(const Line *line) {
    /* value() takes the argument after a bare flag too, so ask it only when there is none. */
    const char *mode = has(line, "--real-clouds") ? NULL : value(line, "--real-clouds");
    if (has(line, "--real-clouds") || mode != NULL || has(line, "--weather") || value(line, "--weather") != NULL) {
        return skies_real_clouds_configure(mode);
    }
    skies_real_clouds_off();
    return 1;
}

/* The weather brings the rocks unless a flag of theirs says otherwise. The launcher's row follows it
 * (src/launcher/src/options.rs, "rocks"). */
static int rocks(const Line *line) {
    if (!has(line, "--no-rocks")) {
        if (has(line, "--rocks")) {
            return skies_rocks_configure(NULL);
        }
        if (value(line, "--rocks") != NULL) {
            return skies_rocks_configure(value(line, "--rocks"));
        }
        if (has(line, "--weather") || value(line, "--weather") != NULL) {
            return skies_rocks_configure(NULL);
        }
    }
    skies_rocks_off();
    return 1;
}

static int save_anywhere(const Line *line) {
    skies_save_anywhere_enable(has(line, "--save-anywhere") && !skies_scene_active());
    return 1;
}

static int auto_save(const Line *line) {
    skies_auto_save_enable(has(line, "--auto-save") && !skies_scene_active());
    return 1;
}

static int battles(const Line *line) {
    if (has(line, "--easy-battles") || !has(line, "--invincible")) {
        skies_easy_battles_enable(has(line, "--easy-battles"));
    } else {
        skies_invincible_enable();
    }
    return 1;
}

static int quick_doors(const Line *line) {
    const char *speed = value(line, "--quick-doors");
    return skies_quick_doors_enable(has(line, "--quick-doors") ? 2 : speed != NULL ? number(speed) : 0);
}

static int victory_pose(const Line *line) {
    skies_smoking_pose_enable(has(line, "--dreamcast-victory-pose"), value(line, "--dreamcast-textures"));
    return 1;
}

static int fast_forward(const Line *line) {
    const char *speed = value(line, "--fast-forward");
    return skies_fast_forward_set(speed != NULL ? number(speed) : 1);
}

static int battle_speed(const Line *line) {
    const char *speed = value(line, "--battle-speed");
    return skies_battle_speed_set(speed != NULL ? number(speed) : 1);
}

/* Touch controls (docs/controls.md): auto on Android, off elsewhere. */
static int touch(const Line *line) {
    const char *controls = value(line, "--touch-controls"), *size = value(line, "--touch-size");
    const char *opacity = value(line, "--touch-opacity"), *style = value(line, "--touch-style");
#ifdef __ANDROID__
    static const char usual[] = "auto";
#else
    static const char usual[] = "off";
#endif
    return skies_touch_controls_set(controls != NULL ? controls : usual) &&
           skies_touch_size_set(size != NULL ? size : "medium") &&
           skies_touch_opacity_set(opacity != NULL ? atoi(opacity) : 60) &&
           skies_touch_style_set(style != NULL ? style : "gamecube");
}

/* How often its passing storms come. */
static int storms(const Line *line) {
    const char *name = value(line, "--storms");
    return skies_weather_storms_set(name != NULL ? name : "often");
}

static int battle_bar_theme(const Line *line) {
    const char *name = value(line, "--battle-bar-theme");
    return skies_battle_bar_theme_set(name != NULL ? name : "brass");
}

static int battle_bar_place(const Line *line) {
    const char *name = value(line, "--battle-bar-place");
    return skies_battle_bar_place_set(name != NULL ? name : "auto");
}

static int camera_control(const Line *line) {
    const char *how = value(line, "--camera-control");
    const int plain = has(line, "--camera-control");
    skies_camera_control_enable(plain || how != NULL, !plain && how != NULL && strcmp(how, "inverted") == 0);
    return 1;
}

static int mouse_camera(const Line *line) {
    const char *how = value(line, "--mouse-camera"), *percent = value(line, "--mouse-sensitivity");
    const int plain = has(line, "--mouse-camera");
    if (!skies_mouse_sensitivity_set(percent != NULL ? atoi(percent) : 100)) {
        return 0;
    }
    skies_mouse_camera_set(plain || how != NULL, !plain && how != NULL && strcmp(how, "inverted") == 0);
    return 1;
}

static int click_to_interact(const Line *line) {
    skies_click_to_interact_set(has(line, "--click-to-interact"));
    return 1;
}

static int field_of_view(const Line *line) {
    const char *percent = value(line, "--field-of-view");
    return skies_field_of_view_set(percent != NULL ? atoi(percent) : 100);
}

static int auto_dialogue(const Line *line) {
    const char *speed = value(line, "--auto-dialogue");
    if ((speed == NULL && has(line, "--auto-dialogue")) || !skies_auto_dialogue_set(speed)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--auto-dialogue needs slow, normal, fast, fixed or off");
        return 0;
    }
    return 1;
}

static int lip_sync(const Line *line) {
    skies_lip_sync_enable(value(line, "--lip-sync"));
    return 1;
}

#define RATE(name, flag, kind)                                                                                         \
    static int name(const Line *line) {                                                                                \
        const char *rate = value(line, flag);                                                                          \
        return skies_rates_configure(kind, rate != NULL ? rate : "1");                                                 \
    }
RATE(encounter_rate, "--encounter-rate", SKIES_RATE_ENCOUNTERS)
RATE(exp_rate, "--exp-rate", SKIES_RATE_EXP)
RATE(gold_rate, "--gold-rate", SKIES_RATE_GOLD)
RATE(magic_exp_rate, "--magic-exp-rate", SKIES_RATE_MAGIC_EXP)

/* On by default on Android, where the GPU is tile-based and smooth motion can't keep up
 * without it (docs/android.md, "Defaults"); the default lives here rather than in the
 * launcher because RecompLauncher can start the game without ours. */
static int merge_draws(const Line *line) {
#ifdef __ANDROID__
    aurora_gx_merge_small_draws(!has(line, "--no-merge-draws"));
#else
    aurora_gx_merge_small_draws(has(line, "--merge-draws"));
#endif
    return 1;
}

static int texture_filtering(const Line *line) {
    return skies_texture_filtering_configure(value(line, "--texture-filter"), value(line, "--anisotropy"));
}

static int msaa(const Line *line) {
    return skies_msaa_configure(value(line, "--msaa") != NULL ? value(line, "--msaa") : "1");
}

static int resolution(const Line *line) {
    return skies_resolution_configure(value(line, "--resolution") != NULL ? value(line, "--resolution") : "0");
}

static int frame_rate(const Line *line) {
    const char *behind = value(line, "--fps"), *ahead = value(line, "--fps-lead");
    const int unpaced = has(&now, "--fast") && !has(&now, "--pace") && !has(&now, "--pace-after-replay") &&
                        value(&now, "--pace-from") == NULL;
    if (behind != NULL && ahead != NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--fps and --fps-lead are two timings of one feature: pick one");
        return 0;
    }
    if (line->playing) {
        skies_frame_rate_off();
    }
    skies_quick_controls_enable(has(line, "--quick-controls"));
    if ((behind != NULL || ahead != NULL) &&
        !skies_frame_rate_configure(ahead != NULL ? ahead : behind, unpaced, ahead != NULL)) {
        return 0;
    }
    if (line->playing) {
        skies_frame_rate_fit_display();
    }
    return 1;
}

static int widescreen(const Line *line) {
    const char *hud = value(line, "--hud-aspect"), *bars = value(line, "--cutscene-bars");
    const int before = skies_widescreen_enabled(), wide = has(line, "--widescreen");
    if (!wide) {
        skies_widescreen_off();
    } else {
        skies_widescreen_configure();
        if (((hud != NULL || line->playing) && !skies_widescreen_hud_aspect(hud != NULL ? hud : "21:9")) ||
            ((bars != NULL || line->playing) && !skies_widescreen_cutscene_bars(bars != NULL ? bars : "listed"))) {
            return 0;
        }
        skies_widescreen_hide_letterbox(has(line, "--no-letterbox"));
    }
    if (line->playing && wide != before) {
        skies_window_shape(wide);
    }
    return 1;
}

static int mute(const Line *line) {
    skies_audio_mute(has(line, "--mute") || has(&now, "--background"));
    return 1;
}

static int volume(const Line *line) {
    const char *music = value(line, "--music-volume"), *effects = value(line, "--effects-volume");
    return skies_volume_set(music != NULL ? atoi(music) : 100, effects != NULL ? atoi(effects) : 100);
}

static int dreamcast_music(const Line *line) {
    skies_dc_music_gamecube_intro(has(line, "--gamecube-intro-music"));
    return skies_dc_music_configure(value(line, "--dreamcast-music"));
}

static int texture_pack(const Line *line) {
    skies_texture_mips_enabled = !has(line, "--no-texture-mips");
    return skies_texture_pack_load(value(line, "--textures"));
}

static int dreamcast_textures(const Line *line) {
    /* --dreamcast-textures-use names the folders (all four without it); --no-dreamcast-faces
     * and --no-dreamcast-clouds take one out, as the launcher's switches do. */
    static const char *const dropped[][2] = {{"--no-dreamcast-faces", ",faces,"}, {"--no-dreamcast-clouds", ",clouds,"}};
    const char *use = value(line, "--dreamcast-textures-use");
    char folders[256];
    snprintf(folders, sizeof(folders), ",%s,", use != NULL ? use : "originals,full-size,faces,clouds");
    for (size_t i = 0; i < sizeof(dropped) / sizeof(dropped[0]); i++) {
        const size_t length = strlen(dropped[i][1]);
        char *at = strstr(folders, dropped[i][1]);
        if (has(line, dropped[i][0]) && at != NULL) {
            memmove(at, at + length - 1, strlen(at + length - 1) + 1);
        }
    }
    skies_texture_mips_enabled = !has(line, "--no-texture-mips");
    return skies_dreamcast_textures_load(value(line, "--dreamcast-textures"), folders);
}

static int vsync(const Line *line) {
    aurora_enable_vsync(!has(&now, "--fast") && skies_vsync_wanted(line->argc, line->argv));
    return 1;
}

static int full_screen(const Line *line) {
    SDL_Window *window = aurora_get_window();
    const int wanted = has(line, "--fullscreen") || (skies_handheld() != 0 && !has(line, "--windowed"));
    if (window != NULL && wanted != ((SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0)) {
        SDL_SetWindowFullscreen(window, wanted != 0);
    }
    return 1;
}

/* --- the table --------------------------------------------------------------------- */

typedef enum When {
    ANY_TIME,
    ALWAYS,  /* at the start with or without its flags: its default is not the console's everywhere */
    DRAWING, /* at the start, once aurora runs */
    PLAYING, /* in the game only: the start has a way of its own (src/app/main.c) */
} When;

typedef struct Option {
    const char *flags[5];
    int (*apply)(const Line *line);
    When when;
    int at_once; /* shows or sounds at once, with the page still open */
} Option;

/* In the order they run. */
static const Option options[] = {
    {{"--fullscreen", "--windowed"}, full_screen, PLAYING, 1},
    {{"--vsync", "--no-vsync"}, vsync, PLAYING, 0},
    {{"--no-display-sync"}, display_sync, ANY_TIME, 0},
    {{"--easy-battles", "--invincible"}, battles, ANY_TIME, 0},
    {{"--save-anywhere"}, save_anywhere, ANY_TIME, 0},
    {{"--load-where-saved"}, load_where_saved, ANY_TIME, 0},
    {{"--save-files"}, save_files, ANY_TIME, 0},
    {{"--auto-save"}, auto_save, ANY_TIME, 0},
    {{"--quick-ladders"}, quick_ladders, ANY_TIME, 0},
    {{"--quick-doors"}, quick_doors, ANY_TIME, 0},
    {{"--quick-diving"}, quick_diving, ANY_TIME, 0},
    {{"--quick-moonfish"}, quick_moonfish, ANY_TIME, 0},
    {{"--cigar"}, cigar, ANY_TIME, 0},
    {{"--dreamcast-scenes"}, dreamcast_scenes, ANY_TIME, 0},
    {{"--dreamcast-dancer"}, dreamcast_dancer, ANY_TIME, 0},
    {{"--dreamcast-victory-pose"}, victory_pose, ANY_TIME, 0},
    {{"--dreamcast-fog"}, dreamcast_fog, ANY_TIME, 0},
    {{"--no-text-fixes"}, text_fixes, ANY_TIME, 0},
    {{"--fast-forward"}, fast_forward, ANY_TIME, 0},
    {{"--battle-speed"}, battle_speed, ANY_TIME, 0},
    {{"--skip-spells"}, skip_spells, ANY_TIME, 0},
    {{"--auto-dialogue"}, auto_dialogue, ANY_TIME, 0},
    {{"--dialogue-log"}, dialogue_log, ANY_TIME, 0},
    {{"--touch-controls", "--touch-size", "--touch-opacity", "--touch-style"}, touch, ANY_TIME, 0},
    {{"--battle-buttons"}, battle_buttons, ANY_TIME, 0},
    {{"--battle-bar"}, battle_bar, ANY_TIME, 0},
    {{"--battle-bar-theme"}, battle_bar_theme, ANY_TIME, 0},
    {{"--battle-bar-place"}, battle_bar_place, ANY_TIME, 0},
    {{"--camera-control"}, camera_control, ANY_TIME, 0},
    {{"--mouse-camera", "--mouse-sensitivity"}, mouse_camera, ANY_TIME, 0},
    {{"--click-to-interact"}, click_to_interact, ANY_TIME, 0},
    {{"--field-of-view"}, field_of_view, ANY_TIME, 0},
    {{"--no-photo-mode"}, photo_mode, ANY_TIME, 0},
    {{"--no-save-states"}, save_states, ANY_TIME, 0},
    {{"--live-battles"}, live_battles, ANY_TIME, 0},
    {{"--new-game-plus"}, new_game_plus, ANY_TIME, 0},
    {{"--lip-sync"}, lip_sync, ANY_TIME, 0},
    {{"--no-encounters"}, encounters, ANY_TIME, 0},
    {{"--encounter-rate"}, encounter_rate, ANY_TIME, 0},
    {{"--exp-rate"}, exp_rate, ANY_TIME, 0},
    {{"--gold-rate"}, gold_rate, ANY_TIME, 0},
    {{"--magic-exp-rate"}, magic_exp_rate, ANY_TIME, 0},
    {{"--hold-b-skips-battles"}, hold_b, ANY_TIME, 0},
    {{"--cel-shade"}, cel_shade, ANY_TIME, 0},
    {{"--bloom"}, bloom, ANY_TIME, 0},
    {{"--psx"}, psx, ANY_TIME, 0},
    {{"--valkyria"}, valkyria, ANY_TIME, 0},
    {{"--weather"}, weather, ANY_TIME, 0},
    {{"--storms"}, storms, ANY_TIME, 0},
    {{"--real-clouds", "--weather"}, real_clouds, ANY_TIME, 0},
    {{"--rocks", "--no-rocks", "--weather"}, rocks, ANY_TIME, 0},
    {{"--god-rays"}, god_rays, ANY_TIME, 0},
    {{"--day-night"}, day_night, ANY_TIME, 0},
    {{"--ship-traffic"}, ship_traffic, ANY_TIME, 0},
    {{"--merge-draws", "--no-merge-draws"}, merge_draws, ALWAYS, 0},
    {{"--bump-map"}, bump_map, ANY_TIME, 0},
    {{"--texture-filter", "--anisotropy"}, texture_filtering, ANY_TIME, 0},
    {{"--msaa"}, msaa, ANY_TIME, 0},
    {{"--resolution"}, resolution, ANY_TIME, 0},
    {{"--soften"}, soften, ANY_TIME, 0},
    {{"--show-fps"}, show_fps, ANY_TIME, 0},
    /* After the looks: their outlines and glow mark their place in the stream it replays. */
    {{"--fps", "--fps-lead", "--quick-controls"}, frame_rate, ANY_TIME, 0},
    {{"--widescreen", "--hud-aspect", "--cutscene-bars", "--no-letterbox"}, widescreen, ANY_TIME, 0},
    {{"--mute"}, mute, ANY_TIME, 1},
    {{"--music-volume", "--effects-volume"}, volume, ANY_TIME, 1},
    {{"--dreamcast-music", "--gamecube-intro-music"}, dreamcast_music, ANY_TIME, 0},
    {{"--textures"}, texture_pack, DRAWING, 0},
    {{"--dreamcast-textures", "--dreamcast-textures-use", "--no-dreamcast-faces", "--no-dreamcast-clouds"},
     dreamcast_textures, DRAWING, 0},
};
#define OPTIONS (sizeof(options) / sizeof(options[0]))
#define FLAGS (sizeof(options[0].flags) / sizeof(options[0].flags[0]))

/* --- setting them ------------------------------------------------------------------ */

/* Where the command line gives the flag, or 0. */
static int place(const Line *line, const char *name) {
    const size_t length = strlen(name);
    for (int i = 1; i < line->argc; i++) {
        if (strncmp(line->argv[i], name, length) == 0 && (line->argv[i][length] == '\0' || line->argv[i][length] == '=')) {
            return i;
        }
    }
    return 0;
}

/* What follows a flag, unless it is another one. */
static const char *after(const Line *line, int at) {
    return at + 1 < line->argc && strncmp(line->argv[at + 1], "--", 2) != 0 ? line->argv[at + 1] : "";
}

static int given(const Option *option, const Line *line) {
    for (size_t i = 0; i < FLAGS && option->flags[i] != NULL; i++) {
        if (place(line, option->flags[i]) != 0) {
            return 1;
        }
    }
    return 0;
}

static int differs(const Option *option, const Line *a, const Line *b) {
    for (size_t i = 0; i < FLAGS && option->flags[i] != NULL; i++) {
        const int in_a = place(a, option->flags[i]), in_b = place(b, option->flags[i]);
        if ((in_a != 0) != (in_b != 0) ||
            (in_a != 0 && (strcmp(a->argv[in_a], b->argv[in_b]) != 0 || strcmp(after(a, in_a), after(b, in_b)) != 0))) {
            return 1;
        }
    }
    return 0;
}

int skies_options_start(int argc, char *argv[]) {
    now = tried = (Line){argc, argv, 0};
    for (size_t i = 0; i < OPTIONS; i++) {
        const Option *option = &options[i];
        if ((option->when == ALWAYS || (option->when == ANY_TIME && given(option, &now))) && !option->apply(&now)) {
            return 0;
        }
    }
    return 1;
}

int skies_options_start_drawing(void) {
    for (size_t i = 0; i < OPTIONS; i++) {
        if (options[i].when == DRAWING && given(&options[i], &now) && !options[i].apply(&now)) {
            return 0;
        }
    }
    return 1;
}

int skies_options_available(void) { return has(&now, SKIES_OPTIONS_MARKER); }

void skies_options_now(int *argc, char ***argv) {
    *argc = now.argc;
    *argv = (char **)now.argv;
}

/* Sets an option while the game runs. */
static void set(const Option *option, const Line *to) {
    if (!option->apply(to)) {
        skies_log(SKIES_LOG_WARNING, MODULE, "%s: not a value it takes", option->flags[0]);
    }
}

/* The option as a line of text: its first flag, then each argument the command line has of it,
 * with tabs between. */
static void write_option(const Option *option, const Line *line, char *out, size_t size) {
    size_t used = (size_t)snprintf(out, size, "%s", option->flags[0]);
    for (size_t i = 0; i < FLAGS && option->flags[i] != NULL; i++) {
        const int at = place(line, option->flags[i]);
        if (at != 0 && used < size) {
            const char *follows = after(line, at);
            used += (size_t)snprintf(out + used, size - used, "\t%s%s%s", line->argv[at], *follows != '\0' ? "\t" : "",
                                     follows);
        }
    }
}

/* The options that differ between the two, as the new one has them. */
static void change(const Line *from, const Line *to) {
    for (size_t i = 0; i < OPTIONS; i++) {
        if (differs(&options[i], from, to)) {
            char text[4096];
            write_option(&options[i], to, text, sizeof(text));
            skies_pad_record_option(text);
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s", skies_vi_frames(), text);
            set(&options[i], to);
        }
    }
}

void skies_options_played(int argc, char *argv[]) { now = tried = (Line){argc, argv, 1}; }

/*
 * skies_options_change (port; the launcher's options in the game).
 * Game: none; the top of the main loop, with the next tick's frame open and nothing drawn in it.
 * In: the whole command line with the player's choices.
 * Out: none.
 * Side effects: sets the options that differ; the renderer has read all it was given first, so none
 *   changes under a frame. A soft reset starts the game again with the new command line.
 */
void skies_options_change(int argc, char *argv[]) {
    const Line to = {argc, argv, 1};
    skies_scene_barrier();
    skies_state_settle_renderer();
    change(&now, &to);
    skies_render_options_apply();
    skies_vi_settle(3); /* a look can change the shader of everything drawn, one more tick after it asks for the normals */
    now = tried = to;
    skies_restart_configure(argc, argv);
}

void skies_options_try(int argc, char *argv[]) {
    const Line to = {argc, argv, 1};
    for (size_t i = 0; i < OPTIONS; i++) {
        if (options[i].at_once && differs(&options[i], &tried, &to)) {
            set(&options[i], &to);
        }
    }
    tried = to;
}

/* Those of the window and the sound are the player's own, not the replay's. */
void skies_options_replay(const char *text) {
    char copy[4096];
    char *argv[16] = {copy};
    Line line = {0, argv, 1};
    snprintf(copy, sizeof(copy), "%s", text);
    for (char *at = copy; at != NULL && line.argc < 16;) { /* the option's name is where the program's was */
        argv[line.argc++] = at;
        at = strchr(at, '\t');
        if (at != NULL) {
            *at++ = '\0';
        }
    }
    for (size_t i = 0; i < OPTIONS; i++) {
        if (strcmp(options[i].flags[0], copy) == 0 && options[i].when != PLAYING && !options[i].at_once) {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s, as recorded", skies_vi_frames(), text);
            skies_scene_barrier();
            skies_state_settle_renderer();
            set(&options[i], &line);
            skies_render_options_apply();
        }
    }
}

int skies_option_live(const char *name) {
    if (strcmp(name, "--dreamcast-victory-pose") == 0 && !skies_smoking_pose_ready()) {
        return 0; /* its files go on the disc as the game starts */
    }
    for (size_t i = 0; i < OPTIONS; i++) {
        for (size_t j = 0; j < FLAGS && options[i].flags[j] != NULL; j++) {
            if (strcmp(options[i].flags[j], name) == 0) {
                return 1;
            }
        }
    }
    return 0;
}
