/*
 * Day and night on the world map (--day-night, the development notes, step 1).
 * Off by default; with it off nothing here runs and every frame is the retail one.
 *
 * The world map's sky, fog, cloud layers and scene light are blended every frame from
 * the option lists of five route objects: fldColorsky (fld_colorsky_dome: seven sky colours
 * and a base colour), three fldCloud2 layers (fld_cloud2_layer: seven colour samples each)
 * and fldLightch (fld_lightch_task: seven records of ambient tint, light colour and light
 * direction). One more list is cheap: the lower mist strip (fldSfilter kind 101,
 * fld_sfilter_task) is fixed white, but its alpha is in its list, so it thins at dusk and
 * night instead of glowing. The game reads those lists and never writes them, so the feature keeps
 * an untouched copy of each and, at the VI frame boundary (before the next frame's
 * tasks run), writes the loaded list as that copy times the current time of day's look.
 * The game then does what it always does with them: the dome, the fog, the altitude
 * rules, the cloud tints and the lighting of the islands and the ship all follow.
 * Looks only: no game random numbers, no game state but the five lists and the upper
 * mist strip's colour (below).
 *
 * The upper mist strip (fldSfilter kind 100) takes its colour from upper_mist_colour, which
 * the +150 cloud layer (fld_cloud2_layer) sets to its blended colour, but only while the
 * camera is outside the layer's height band; its first state sets the default grey
 * 0xC4C8CD. At the +150 ceiling (where the ship comes back from a battle) the strip
 * stays that grey, a bright band at night. So the feature writes the colour itself
 * every frame on the world map: the same blend fld_cloud2_layer makes (its seven samples,
 * as the feature last wrote them, weighted by world_wrapped_distance_falloff at the ship's position).
 * Where the game refreshes it, it writes the same value. Off the world map the feature
 * puts back the value the game last wrote.
 *
 * Inside a rain zone (fldRain, fld_rain_task) the game lays a dark quad (0x202020, up to
 * its list's alpha) over the screen, and at night the two together leave the ship
 * barely visible. So in a zone the look eases toward the day look: by how far the ship
 * is inside the zone's square (its centre and half-width from the zone's list, the
 * same wrapped distances the handler tests), over `rain.ramp` units from the edge, and
 * by how far the dark quad has faded in (its alpha against the list's maximum, held
 * while a flash is showing), times `rain`. Read only: the rain's state is the game's.
 *
 * The lists are found through the scheduler: a task whose callback is one of the three
 * handlers has the object's actor in slot 0 (host +0x28); the actor keeps its retail
 * layout, with the object's route record at +0x1C8 (a guest address), whose word +0x10
 * is the guest address of the option list (as in the handlers' own sources). A list
 * the feature has not seen is copied before the first write; a list found again holding
 * exactly what the feature last wrote (the map's data kept across a battle, say) keeps
 * its first copy. Off the world map (stage_is_open_sky) the lists still loaded are given
 * their untouched values back. This walk by actor offsets is the kind of direct wire the
 * architecture plan wants gone: it becomes one game-state accessor when game/field is
 * consolidated.
 *
 * The clock is play time (play_time_seconds, seconds, advanced by play_time_alarm in the field
 * and on the world map while the field menu is shut), with the frames since its last
 * tick as the fraction of a second, so the sky moves smoothly. A day is 24 minutes by
 * default: 2 of dawn, 13 of day, 2 of dusk, 7 of night. Dawn and dusk are the
 * transitions: across dawn the look eases from night to the dawn look (at its middle)
 * and on to day; across dusk from day to the dusk look and on to night.
 *
 * Tunables: --day-night=<minutes> for the day's length, and SKIES_DAY_NIGHT, a comma-
 * separated list of name=value (the development notes, "Step 1 results"):
 *   hold=dawn|day|dusk|night   hold that look (the middle of its phase)
 *   time=<minutes>             hold that time of day (0 is the start of dawn)
 *   length=<minutes>           the day's length (the flag's value wins)
 *   start=<minutes>|<phase>    time of day at play time 0 (default: the end of dawn)
 *   dawn=, day=, dusk=, night= the phases' relative lengths (2, 13, 2, 7)
 *   sky.<phase>=r:g:b          multiplier on the sky colours and the base colour
 *   cloud.<phase>=r:g:b        multiplier on the cloud layers' colours
 *   tint.<phase>=r:g:b         multiplier on the ambient tint
 *   light.<phase>=r:g:b        multiplier on light 0's colour
 *   mist.<phase>=a             multiplier on the lower mist strip's alpha
 *   dir.<phase>=x:y:z:w        pull light 0's direction toward (x, y, z) by w (0 to 1)
 *   floor.sky=r:g:b, floor.cloud=r:g:b
 *                              the feature never darkens a colour below this (a colour
 *                              already darker is left as authored); 0:0:0 for none
 *   warm=<0 to 1>              how far a warm look (dawn, dusk) eases off on colours
 *                              that are already warm (Nasr's sunset); 0 for none
 *   rain=<0 to 1>              how far the look eases toward day deep inside a rain
 *                              zone; 0 for none
 *   rain.ramp=<units>          the distance in from a rain zone's edge over which the
 *                              easing comes in
 *   ceiling=0|1                write the upper mist strip's colour (default 1)
 *   wall=<0 to 1>              how far the storm walls' tint follows the cloud look
 *                              (look_hooks.h); 0 leaves them retail's
 *   lowmist=<0 to 1>           how far the lower mist strip's colour follows it
 *   pebbles=<0 to 1>           how far the rock fields' pebbles' ambient follows the
 *                              tint (look_hooks.h); 0 leaves it retail's
 *   sun=0|1                    move light 0's direction along the sun's path (default 1);
 *                              0 keeps the dawn and dusk looks' fixed pulls (dir.<phase>)
 *   sun.noon=<0 to 1>          how far the sun pulls the regions' own directions at noon
 *   sun.low=<0 to 1>           and with the sun on the horizon
 *   moon=<0 to 1>              how far a near moon pulls light 0's direction toward
 *                              itself at night (0: none)
 *   moon.tint=<0 to 1>         how far the light and the ambient take the moon's
 *                              colour (0: none)
 *   moon.lift=<0 to 2>         how much brighter light 0 is under a risen moon (0: none)
 *   moon.glow=<0 to 1>         how much brighter the ambient is (0.15; 0: none). At
 *                              night the ambient lights most of what is seen, so this
 *                              is what makes a moonlit night show
 *   stars=<0 to 1>             the star field's brightness at full night (0: none;
 *                              src/features/worldmap/stars.cpp draws it)
 *   stars.clear=<0 to 255>     the authored sky brightness (the region's own sky colour,
 *                              as the dome blends it) below which a region is storm-dark
 *                              and shows no stars; they come in over 40 above it
 *   stars.density=, stars.size=, stars.dark=, stars.bright=, stars.sheet=, stars.seed=,
 *   stars.debug=               the star field's own (stars.cpp): the share of cells
 *                              with a star (0.022), the dot's radius in console pixels
 *                              (0.55), the brightness over the fog colour at which a
 *                              star starts to fade (0.01) and is gone (0.06), the
 *                              height above the camera a level surface counts as sky
 *                              (20), the seed (1994), and 1, 2 or 3 for the debug views
 *   log=1                      log the look once a second of play time
 */

#include "../savestate/save_state.h"
#include "platform.h"

#include "../../game/include/look_hooks.h"
#include "../../game/include/render_texture.h"
#include "../../game/include/task.h"

#include <stdbool.h>

#include <aurora/gfx.h>

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI /* MSVC's math.h has it only with _USE_MATH_DEFINES */
#define M_PI 3.14159265358979323846
#endif

#define MODULE "skies::day-night"

/* The handlers, compared with each task's callback. */
extern void fld_colorsky_dome(SkiesTask *task); /* fldColorsky */
extern void fld_cloud2_layer(SkiesTask *task); /* fldCloud2 */
extern void fld_lightch_task(void *task);      /* fldLightch */
extern void fld_sfilter_task(void *task);      /* fldSfilter */
extern int32_t stage_is_open_sky(void);         /* 1 on the world map's routes */
extern void fld_rain_task(void *task);      /* fldRain */
extern void fld_moon2_task(void *task);      /* fldMoon2 */
extern void fld_storm1_wall_task(void *task); /* fldStorm1, the storm walls */
extern unsigned char scene_lights[];         /* the scene's twelve light records (scene_light.c) */
extern unsigned char fade_layer_current[];   /* the fog in force: +0x10 its colour, 0x00RRGGBB (fog_fade.c) */
extern unsigned char live_camera[];          /* the game's camera: its yaw, 65536ths of a turn, at +0x20 */
extern float world_wrapped_distance_falloff(int32_t column, int32_t row, float x, float z); /* a sample's weight */

extern unsigned char *player_actor;       /* the player (retail layout: x +0x38, y +0x3C, z +0x40) */
extern uint32_t upper_mist_colour;             /* the upper mist strip's colour (fld_cloud2_layer) */

extern SkiesTaskRoot task_scheduler_root; /* the scheduler root */

/* The first of the game's tasks, or NULL while the list leads through freed ones (task.h): the frame
 * between the title freeing them and the field starting its own. */
static SkiesTask *first_task(void) { return skies_task_list_freed ? NULL : task_scheduler_root.sentinel_10.next; }
extern int32_t play_time_seconds;       /* play time, seconds */

/* The actor (retail layout, 0x270 bytes) and the route record: guest addresses. */
#define ACTOR_RECORD 0x1C8
#define RECORD_LIST 0x10

/* The option lists, in host order by words (model_data.h). Word 0 is the length in
 * words (step 0). */
enum { KIND_SKY, KIND_CLOUD, KIND_LIGHT, KIND_MIST, KIND_COUNT };
#define SKY_HEADER 0x31u
#define SKY_COLOURS 0x2C     /* 7 x RGB, u32 each */
#define SKY_BASE 0x80        /* the base colour, RGB u32 */
#define CLOUD_HEADER 0x34u
#define CLOUD_SAMPLES 0x24   /* 7 x {x, z, alpha, r, g, b} floats */
#define LIGHT_HEADER 77u
#define LIGHT_RECORDS 0x04   /* 7 x {x, z, tint rgb, colour rgb, direction xyz} floats */
/* fldSfilter: parameters from word 1 (fld_sfilter_task's Fn80169608Params): the strip's
 * target alpha (u32) at +0x1C, its kind at +0x30. Kind 101 is the lower mist strip,
 * whose colour fld_sfilter_task fixes at white; only its alpha can follow the clock. */
#define MIST_ALPHA 0x20
#define MIST_KIND 0x34
#define MIST_LOWER 101

/* The bytes each kind rewrites: from `offset`, `words` words. */
static const struct {
    const char *name;
    uint32_t header;
    uint32_t offset;
    uint32_t words;
} kinds[KIND_COUNT] = {
    {"fldColorsky", SKY_HEADER, SKY_COLOURS, (SKY_BASE + 12 - SKY_COLOURS) / 4},
    {"fldCloud2", CLOUD_HEADER, CLOUD_SAMPLES, 7 * 6},
    {"fldLightch", LIGHT_HEADER, LIGHT_RECORDS, 7 * 11},
    {"fldSfilter (lower mist)", 0, MIST_ALPHA, 1},
};
#define MAX_WORDS 77

/* fldCloud2's blend resource from word 1: the samples, then the camera-height band
 * (ints) outside which it draws; the +150 layer's lower bound is above 100, and it is
 * the layer that sets the upper strip's colour (fld_cloud2_layer). */
#define CLOUD_LOWER 0xCC
#define CLOUD_UPPER_LAYER 100

/* fldRain's list (fld_rain_task's Params): count, x, z, half-width, top, bottom, chance
 * (floats), maximum alpha, flash alpha, step (u32). Its actor keeps the flash flag at
 * +0x210 and the quad's alpha at +0x214. */
#define RAIN_COUNT 10u
#define RAIN_X 1
#define RAIN_Z 2
#define RAIN_RADIUS 3
#define RAIN_MAX 7
#define RAIN_FLASHING 0x210
#define RAIN_ALPHA 0x214

enum { PHASE_DAWN, PHASE_DAY, PHASE_DUSK, PHASE_NIGHT, PHASE_COUNT };
static const char *const phase_names[PHASE_COUNT] = {"dawn", "day", "dusk", "night"};

typedef struct Look {
    double sky[3];
    double cloud[3];
    double tint[3];
    double light[3];
    double dir_weight;    /* how far light 0's direction is pulled */
    double dir_pull[3];   /* the target direction times dir_weight */
    double mist;          /* multiplier on the lower mist strip's alpha */
} Look;

/* The four looks (the development notes, "The four looks"), tuned by eye in
 * step 1: dawn and dusk push red above 1, since a multiplier on a blue sky can't reach
 * pink or orange otherwise; night is brighter than the design's first guess, and its
 * clouds lighter than its sky, so they don't vanish into it (step 0). The light
 * columns are the title screen's presets. */
static Look looks[PHASE_COUNT] = {
    /* dawn */ {{1.25, 0.90, 0.85}, {1.20, 0.90, 0.88}, {0.80, 0.64, 0.56}, {0.80, 0.64, 0.56}, 1.0, {0.8, -0.3, -0.2}, 0.8},
    /* day */ {{1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1}, 0.0, {0, 0, 0}, 1.0},
    /* dusk */ {{1.45, 0.80, 0.50}, {1.15, 0.70, 0.45}, {1, 1, 1}, {0.9, 0.5, 0.3}, 1.0, {-0.8, -0.3, 0.2}, 0.6},
    /* night */ {{0.30, 0.36, 0.55}, {0.42, 0.48, 0.66}, {0.42, 0.36, 0.60}, {0.399, 0.342, 0.57}, 0.6, {0, -0.6, 0}, 0.3},
};
static double sky_floor[3] = {18, 24, 40};
static double cloud_floor[3] = {34, 42, 66};
static double warm_ease = 0.75;
static double phase_length[PHASE_COUNT] = {2, 13, 2, 7};
static double day_minutes = 24;
static double start_minutes = -1; /* -1: the end of dawn */
static double hold_minutes = -1;  /* -1: follow the clock */
static double usual_minutes;      /* day_minutes without a length on the command line */
static double rain_lift = 0.8;
static double rain_ramp = 300;
static int ceiling_colour = 1;
static double wall_follow = 0.7;
static double lower_follow = 1;
static double pebble_follow = 1;
static int sun_path = 1;
static double sun_noon = 0.5;
static double sun_low = 0.9;
static double moon_pull = 0.35;
static double moon_tint = 0.3;
static double moon_lift = 0.6;
static double moon_glow = 0.15; /* the ambient's lift under a risen moon */
static double star_brightness = 1;
static double star_clear = 50;
static double star_level; /* this frame's: 0 to star_brightness */
static double rain_cover; /* how far inside a rain zone the ship is, 0 to 1 */
static int log_looks;

static int enabled;
static int leaving; /* skies_day_night_off: the game's own colours go back with the next frame */

/* A list the feature has written: its untouched words and the words it last wrote. */
typedef struct Tracked {
    uint32_t *list;   /* host address of word 0 */
    int kind;
    int attached;     /* found in this frame's walk */
    unsigned int age; /* frames since it was last found */
    uint32_t pristine[MAX_WORDS];
    uint32_t written[MAX_WORDS];
} Tracked;
#define MAX_TRACKED 32
static Tracked tracked[MAX_TRACKED];

/* The clock's fraction of a second. */
static int32_t last_seconds = -1;
static unsigned int frames_since_tick;
static unsigned int frames_per_tick = 60;
static int last_phase = -1;
static int32_t last_logged_second = -1;

/* The upper strip's colour: what the feature last wrote, and the game's own value. */
static int ceiling_written;
static uint32_t ceiling_last;
static uint32_t ceiling_game;

/* The rain's dark quad, 0 to 1, held while a flash shows. */
static double rain_dark;

/* --- parsing --------------------------------------------------------------------- */

static int parse_triple(const char *text, double out[3]) {
    double v[3];
    if (sscanf(text, "%lf:%lf:%lf", &v[0], &v[1], &v[2]) != 3) {
        return 0;
    }
    memcpy(out, v, sizeof v);
    return 1;
}

static int phase_named(const char *text, size_t length) {
    int p;
    for (p = 0; p < PHASE_COUNT; p++) {
        if (strlen(phase_names[p]) == length && strncmp(text, phase_names[p], length) == 0) {
            return p;
        }
    }
    return -1;
}

/* Minutes from the start of dawn to the middle of phase p. */
static double phase_middle(int p) {
    double minutes = 0;
    double total = 0;
    int i;
    for (i = 0; i < PHASE_COUNT; i++) {
        total += phase_length[i];
    }
    for (i = 0; i < p; i++) {
        minutes += phase_length[i];
    }
    return (minutes + phase_length[p] / 2) * day_minutes / total;
}

static int parse_setting(const char *name, size_t name_length, const char *value) {
    const char *dot = memchr(name, '.', name_length);
    int p;

    if (name_length > 6 && strncmp(name, "stars.", 6) == 0 && !(name_length == 11 && strncmp(name, "stars.clear", 11) == 0)) {
        /* stars.cpp reads the star field's own settings */
        static const char *const star_settings[] = {"density", "size", "dark", "bright", "sheet", "seed", "debug"};
        for (p = 0; p < (int)(sizeof(star_settings) / sizeof(star_settings[0])); p++) {
            if (name_length - 6 == strlen(star_settings[p]) && strncmp(name + 6, star_settings[p], name_length - 6) == 0) {
                return 1;
            }
        }
        return 0;
    }
    if (dot != NULL && !(name_length == 9 && strncmp(name, "rain.ramp", 9) == 0) &&
        !(name_length == 8 && strncmp(name, "sun.noon", 8) == 0) &&
        !(name_length == 7 && strncmp(name, "sun.low", 7) == 0) &&
        !(name_length == 9 && strncmp(name, "moon.tint", 9) == 0) &&
        !(name_length == 9 && strncmp(name, "moon.lift", 9) == 0) &&
        !(name_length == 9 && strncmp(name, "moon.glow", 9) == 0) &&
        !(name_length == 11 && strncmp(name, "stars.clear", 11) == 0)) {
        size_t head = (size_t)(dot - name);
        if (head == 5 && strncmp(name, "floor", 5) == 0) {
            if (name_length - head - 1 == 3 && strncmp(dot + 1, "sky", 3) == 0) {
                return parse_triple(value, sky_floor);
            }
            if (name_length - head - 1 == 5 && strncmp(dot + 1, "cloud", 5) == 0) {
                return parse_triple(value, cloud_floor);
            }
            return 0;
        }
        p = phase_named(dot + 1, name_length - head - 1);
        if (p < 0) {
            return 0;
        }
        if (head == 3 && strncmp(name, "sky", 3) == 0) {
            return parse_triple(value, looks[p].sky);
        }
        if (head == 5 && strncmp(name, "cloud", 5) == 0) {
            return parse_triple(value, looks[p].cloud);
        }
        if (head == 4 && strncmp(name, "tint", 4) == 0) {
            return parse_triple(value, looks[p].tint);
        }
        if (head == 5 && strncmp(name, "light", 5) == 0) {
            return parse_triple(value, looks[p].light);
        }
        if (head == 4 && strncmp(name, "mist", 4) == 0) {
            looks[p].mist = atof(value);
            return looks[p].mist >= 0;
        }
        if (head == 3 && strncmp(name, "dir", 3) == 0) {
            double v[4];
            int k;
            if (sscanf(value, "%lf:%lf:%lf:%lf", &v[0], &v[1], &v[2], &v[3]) != 4) {
                return 0;
            }
            looks[p].dir_weight = v[3];
            for (k = 0; k < 3; k++) {
                looks[p].dir_pull[k] = v[k] * v[3];
            }
            return 1;
        }
        return 0;
    }
    p = phase_named(name, name_length);
    if (p >= 0) {
        phase_length[p] = atof(value);
        return phase_length[p] > 0;
    }
    if (name_length == 4 && strncmp(name, "hold", 4) == 0) {
        p = phase_named(value, strlen(value));
        if (p < 0) {
            return 0;
        }
        hold_minutes = -2 - p; /* resolved once the lengths are known */
        return 1;
    }
    if (name_length == 4 && strncmp(name, "time", 4) == 0) {
        hold_minutes = atof(value);
        return hold_minutes >= 0;
    }
    if (name_length == 6 && strncmp(name, "length", 6) == 0) {
        day_minutes = atof(value);
        return day_minutes > 0;
    }
    if (name_length == 5 && strncmp(name, "start", 5) == 0) {
        p = phase_named(value, strlen(value));
        start_minutes = p >= 0 ? -2 - p : atof(value);
        return 1;
    }
    if (name_length == 4 && strncmp(name, "warm", 4) == 0) {
        warm_ease = atof(value);
        return warm_ease >= 0 && warm_ease <= 1;
    }
    if (name_length == 4 && strncmp(name, "rain", 4) == 0) {
        rain_lift = atof(value);
        return rain_lift >= 0 && rain_lift <= 1;
    }
    if (name_length == 9 && strncmp(name, "rain.ramp", 9) == 0) {
        rain_ramp = atof(value);
        return rain_ramp > 0;
    }
    if (name_length == 4 && strncmp(name, "wall", 4) == 0) {
        wall_follow = atof(value);
        return wall_follow >= 0 && wall_follow <= 1;
    }
    if (name_length == 7 && strncmp(name, "lowmist", 7) == 0) {
        lower_follow = atof(value);
        return lower_follow >= 0 && lower_follow <= 1;
    }
    if (name_length == 3 && strncmp(name, "sun", 3) == 0) {
        sun_path = atoi(value) != 0;
        return 1;
    }
    if (name_length == 8 && strncmp(name, "sun.noon", 8) == 0) {
        sun_noon = atof(value);
        return sun_noon >= 0 && sun_noon <= 1;
    }
    if (name_length == 7 && strncmp(name, "sun.low", 7) == 0) {
        sun_low = atof(value);
        return sun_low >= 0 && sun_low <= 1;
    }
    if (name_length == 5 && strncmp(name, "stars", 5) == 0) {
        star_brightness = atof(value);
        return star_brightness >= 0 && star_brightness <= 4;
    }
    if (name_length == 11 && strncmp(name, "stars.clear", 11) == 0) {
        star_clear = atof(value);
        return star_clear >= 0 && star_clear <= 255;
    }
    if (name_length == 4 && strncmp(name, "moon", 4) == 0) {
        moon_pull = atof(value);
        return moon_pull >= 0 && moon_pull <= 1;
    }
    if (name_length == 9 && strncmp(name, "moon.lift", 9) == 0) {
        moon_lift = atof(value);
        return moon_lift >= 0 && moon_lift <= 2;
    }
    if (name_length == 9 && strncmp(name, "moon.glow", 9) == 0) {
        moon_glow = atof(value);
        return moon_glow >= 0 && moon_glow <= 1;
    }
    if (name_length == 9 && strncmp(name, "moon.tint", 9) == 0) {
        moon_tint = atof(value);
        return moon_tint >= 0 && moon_tint <= 1;
    }
    if (name_length == 7 && strncmp(name, "pebbles", 7) == 0) {
        pebble_follow = atof(value);
        return pebble_follow >= 0 && pebble_follow <= 1;
    }
    if (name_length == 7 && strncmp(name, "ceiling", 7) == 0) {
        ceiling_colour = atoi(value) != 0;
        return 1;
    }
    if (name_length == 3 && strncmp(name, "log", 3) == 0) {
        log_looks = atoi(value) != 0;
        return 1;
    }
    return 0;
}

int skies_day_night_configure(const char *minutes) {
    const char *settings = getenv("SKIES_DAY_NIGHT");
    double total = 0;
    int p;

    if (settings != NULL) {
        const char *cursor = settings;
        while (*cursor != '\0') {
            const char *end = strchr(cursor, ',');
            const char *equals;
            char value[64];
            size_t length = end != NULL ? (size_t)(end - cursor) : strlen(cursor);
            size_t value_length;

            equals = memchr(cursor, '=', length);
            if (equals == NULL) {
                skies_log(SKIES_LOG_ERROR, MODULE, "SKIES_DAY_NIGHT: %.*s is not name=value", (int)length, cursor);
                return 0;
            }
            value_length = length - (size_t)(equals + 1 - cursor);
            if (value_length >= sizeof value) {
                value_length = sizeof value - 1;
            }
            memcpy(value, equals + 1, value_length);
            value[value_length] = '\0';
            if (!parse_setting(cursor, (size_t)(equals - cursor), value)) {
                skies_log(SKIES_LOG_ERROR, MODULE, "SKIES_DAY_NIGHT: cannot use %.*s", (int)length, cursor);
                return 0;
            }
            cursor = end != NULL ? end + 1 : cursor + length;
        }
    }
    if (usual_minutes > 0) {
        day_minutes = usual_minutes; /* configured before, perhaps with a length */
    }
    usual_minutes = day_minutes;
    if (minutes != NULL) {
        day_minutes = atof(minutes);
        if (!(day_minutes > 0)) {
            skies_log(SKIES_LOG_ERROR, MODULE, "--day-night=%s: the day's length is minutes, above 0", minutes);
            return 0;
        }
    }
    for (p = 0; p < PHASE_COUNT; p++) {
        total += phase_length[p];
    }
    if (hold_minutes <= -2) {
        hold_minutes = phase_middle((int)(-2 - hold_minutes));
    }
    if (start_minutes <= -2) {
        start_minutes = phase_middle((int)(-2 - start_minutes));
    } else if (start_minutes < 0) {
        start_minutes = phase_length[PHASE_DAWN] * day_minutes / total;
    }
    enabled = 1;
    leaving = 0;
    skies_log(SKIES_LOG_INFO, MODULE,
              "on: a %.1f-minute day (dawn %.3g, day %.3g, dusk %.3g, night %.3g), %s %.2f minutes",
              day_minutes, phase_length[0], phase_length[1], phase_length[2], phase_length[3],
              hold_minutes >= 0 ? "held at" : "play time 0 at", hold_minutes >= 0 ? hold_minutes : start_minutes);
    return 1;
}

/* The next frame puts the game's own colours back, and is the last. */
void skies_day_night_off(void) { leaving = enabled; }

int skies_day_night_enabled(void) { return enabled; }

/* --- the look at a time of day ---------------------------------------------------- */

static double ease(double u) { return u * u * (3 - 2 * u); }

static void blend(Look *out, const Look *a, const Look *b, double u) {
    int k;
    u = ease(u);
    for (k = 0; k < 3; k++) {
        out->sky[k] = a->sky[k] + (b->sky[k] - a->sky[k]) * u;
        out->cloud[k] = a->cloud[k] + (b->cloud[k] - a->cloud[k]) * u;
        out->tint[k] = a->tint[k] + (b->tint[k] - a->tint[k]) * u;
        out->light[k] = a->light[k] + (b->light[k] - a->light[k]) * u;
        out->dir_pull[k] = a->dir_pull[k] + (b->dir_pull[k] - a->dir_pull[k]) * u;
    }
    out->dir_weight = a->dir_weight + (b->dir_weight - a->dir_weight) * u;
    out->mist = a->mist + (b->mist - a->mist) * u;
}

static double sun_path_at(double t, const double edge[3], Look *out);
static double daylight_at(double t, const double edge[3]);
static double last_daylight = 1; /* 0 at night, 1 from sunrise to sunset (look_at) */
static double last_height = 1;   /* the sun's arc: 0 on the horizon and at night, 1 at noon (look_at) */
static int last_active;           /* the last frame was on the world map's open sky */
static int look_phase(double t, double a, double b, double c, Look *out);

/* The look at `minutes` from the start of dawn, and its phase. */
static int look_at(double minutes, Look *out) {
    double total = 0;
    double t;
    double a, b, c;
    int p;

    for (p = 0; p < PHASE_COUNT; p++) {
        total += phase_length[p];
    }
    t = fmod(minutes, day_minutes);
    if (t < 0) {
        t += day_minutes;
    }
    t = t / day_minutes * total; /* in the phases' own units */
    a = phase_length[PHASE_DAWN];
    b = a + phase_length[PHASE_DAY];
    c = b + phase_length[PHASE_DUSK];
    {
        const double edge[3] = {a, b, c};
        int phase = look_phase(t, a, b, c, out);
        last_daylight = daylight_at(t, edge);
        if (sun_path) {
            last_height = sun_path_at(t, edge, out);
        }
        return phase;
    }
}

/* The look at `t` in the phases' own units (dawn ends at a, day at b, dusk at c). */
static int look_phase(double t, double a, double b, double c, Look *out) {
    if (t < a) {
        double u = t / a;
        if (u < 0.5) {
            blend(out, &looks[PHASE_NIGHT], &looks[PHASE_DAWN], u * 2);
        } else {
            blend(out, &looks[PHASE_DAWN], &looks[PHASE_DAY], u * 2 - 1);
        }
        return PHASE_DAWN;
    }
    if (t < b) {
        *out = looks[PHASE_DAY];
        return PHASE_DAY;
    }
    if (t < c) {
        double u = (t - b) / (c - b);
        if (u < 0.5) {
            blend(out, &looks[PHASE_DAY], &looks[PHASE_DUSK], u * 2);
        } else {
            blend(out, &looks[PHASE_DUSK], &looks[PHASE_NIGHT], u * 2 - 1);
        }
        return PHASE_DUSK;
    }
    *out = looks[PHASE_NIGHT];
    return PHASE_NIGHT;
}

/*
 * The sun's path: light 0's direction (the way the light travels; y below 0 is from
 * above) from where the sun is, pulled into each region's own direction by a weight
 * that is highest with the sun low. The sun rises at the middle of dawn in the
 * dawn look's quarter (light travelling +x) and sets at the middle of dusk in the
 * dusk look's, which are the directions step 1 tuned by eye; at noon it stands high
 * and a little to one side, so the islands keep some modelling. Across the first half
 * of dawn and the second half of dusk the direction eases to and from the night
 * look's (or the moon's). Returns how far the sun is up (0 to 1, the arc's sine; 0 at night).
 */
/* 0 at night, 1 from sunrise (the middle of dawn) to sunset (the middle of dusk),
 * eased across the dark halves of dawn and dusk. */
static double daylight_at(double t, const double edge[3]) {
    const double rise = edge[0] / 2;
    const double set = edge[1] + (edge[2] - edge[1]) / 2;
    if (t < rise) {
        return ease(t / rise);
    }
    if (t <= set) {
        return 1;
    }
    if (t < edge[2]) {
        return ease(1 - (t - set) / (edge[2] - set));
    }
    return 0;
}

static double sun_path_at(double t, const double edge[3], Look *out) {
    const double rise = edge[0] / 2;
    const double set = edge[1] + (edge[2] - edge[1]) / 2;
    const Look *night = &looks[PHASE_NIGHT];
    double s = (t - rise) / (set - rise);
    double day = daylight_at(t, edge);
    double up, across, weight;
    double dir[3];
    double length;
    int k;

    s = s < 0 ? 0 : s > 1 ? 1 : s;
    up = sin(M_PI * s);
    across = cos(M_PI * s);
    dir[0] = 0.97 * across + 0.12 * up;
    dir[1] = -(0.30 + 0.75 * up);
    dir[2] = -0.24 * across + 0.35 * up;
    length = sqrt(dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2]);
    weight = sun_low + (sun_noon - sun_low) * up;
    out->dir_weight = day * weight + (1 - day) * night->dir_weight;
    for (k = 0; k < 3; k++) {
        out->dir_pull[k] = day * weight * dir[k] / length + (1 - day) * night->dir_pull[k];
    }
    return day * up;
}

/* Play time in minutes, with the frames since its last tick as the fraction. */
static double clock_minutes(void) {
    int32_t seconds = play_time_seconds;
    double fraction;

    if (seconds != last_seconds) {
        if (last_seconds >= 0 && seconds == last_seconds + 1 && frames_since_tick >= 20 &&
            frames_since_tick <= 120) {
            frames_per_tick = frames_since_tick;
        }
        last_seconds = seconds;
        frames_since_tick = 0;
    }
    fraction = (double)frames_since_tick / frames_per_tick;
    if (fraction > 0.999) {
        fraction = 0.999; /* play time stopped (the field menu, a battle's end): so does the sky */
    }
    frames_since_tick++;
    return (seconds + fraction) / 60.0;
}

/* --- the lists -------------------------------------------------------------------- */

static uint32_t *task_list(SkiesTask *task) {
    unsigned char *actor = task->slots[0];
    unsigned char *record;
    if (actor == NULL) {
        return NULL;
    }
    record = skies_host_address(*(uint32_t *)(actor + ACTOR_RECORD));
    if (record == NULL) {
        return NULL;
    }
    return skies_host_address(*(uint32_t *)(record + RECORD_LIST));
}

static int task_kind(const SkiesTask *task) {
    if (task->callback == (void *)fld_colorsky_dome) {
        return KIND_SKY;
    }
    if (task->callback == (void *)fld_cloud2_layer) {
        return KIND_CLOUD;
    }
    if (task->callback == (void *)fld_lightch_task) {
        return KIND_LIGHT;
    }
    if (task->callback == (void *)fld_sfilter_task) {
        return KIND_MIST;
    }
    return -1;
}

static uint32_t *region(const Tracked *entry) {
    return (uint32_t *)((unsigned char *)entry->list + kinds[entry->kind].offset);
}

/* Starts tracking `list`: its untouched words are what it holds now, unless it holds
 * exactly what the feature last wrote to a list of its kind (kept or copied data). */
static Tracked *track(uint32_t *list, int kind) {
    Tracked *entry = NULL;
    Tracked *inherit = NULL;
    const uint32_t *words = (const uint32_t *)((unsigned char *)list + kinds[kind].offset);
    size_t bytes = kinds[kind].words * sizeof(uint32_t);
    int i;

    for (i = 0; i < MAX_TRACKED; i++) {
        if (tracked[i].list == list && tracked[i].kind == kind) {
            entry = &tracked[i];
            break;
        }
    }
    for (i = 0; i < MAX_TRACKED; i++) {
        if (tracked[i].list != NULL && tracked[i].kind == kind && memcmp(tracked[i].written, words, bytes) == 0) {
            inherit = &tracked[i];
            if (inherit == entry) {
                break;
            }
        }
    }
    if (entry != NULL && entry == inherit) {
        return entry; /* still as the feature left it */
    }
    if (entry == NULL) {
        unsigned int oldest = 0;
        for (i = 0; i < MAX_TRACKED; i++) {
            if (tracked[i].list == NULL) {
                entry = &tracked[i];
                break;
            }
            if (!tracked[i].attached && tracked[i].age >= oldest && &tracked[i] != inherit) {
                oldest = tracked[i].age;
                entry = &tracked[i];
            }
        }
        if (entry == NULL) {
            return NULL;
        }
    }
    if (inherit != NULL) {
        memcpy(entry->pristine, inherit->pristine, bytes);
    } else {
        memcpy(entry->pristine, words, bytes);
    }
    memcpy(entry->written, words, bytes);
    entry->list = list;
    entry->kind = kind;
    skies_log(SKIES_LOG_INFO, MODULE, "%s list at guest %08X: %s", kinds[kind].name, skies_guest_address(list),
              inherit != NULL ? "holds the feature's last values; keeping the untouched copy" : "copied");
    return entry;
}

static uint32_t clamp_byte(double v) {
    if (!(v > 0)) {
        return 0;
    }
    if (v > 255) {
        return 255;
    }
    return (uint32_t)nearbyint(v);
}

/* A colour times its multiplier, never darkened below the floor (a colour already
 * darker than the floor stays as authored). */
static double scaled(double value, double multiplier, double floor) {
    double out = value * multiplier;
    double keep = value < floor ? value : floor;
    if (multiplier < 1 && out < keep) {
        out = keep;
    }
    return out;
}

static uint32_t float_bits(float v) {
    uint32_t bits;
    memcpy(&bits, &v, sizeof bits);
    return bits;
}

static float bits_float(uint32_t bits) {
    float v;
    memcpy(&v, &bits, sizeof v);
    return v;
}

/* How warm a colour already is: 0 for blues and greys, 1 for a sunset's orange
 * (red well above blue). */
static double warmth(const double c[3]) {
    double top = c[0] > c[1] ? c[0] : c[1];
    double w;
    top = top > c[2] ? top : c[2];
    if (!(top > 0)) {
        return 0;
    }
    w = ((c[0] - c[2]) / top - 0.2) / 0.5;
    return w < 0 ? 0 : w > 1 ? 1 : w;
}

/* The multiplier a colour takes: a warm look (dawn, dusk: red kept above blue) is eased
 * toward 1 on a colour that is already warm, so a region that is already a sunset
 * (Nasr) is not pushed into plain red (design, "Risks" 3). */
static void eased(const double colour[3], const double m[3], double out[3]) {
    double shift = (m[0] - m[2]) / 0.5;
    double k;
    int i;
    shift = shift < 0 ? 0 : shift > 1 ? 1 : shift;
    k = warm_ease * warmth(colour) * shift;
    for (i = 0; i < 3; i++) {
        out[i] = m[i] + (1 - m[i]) * k;
    }
}

/* A light record's direction (three float words) pulled by the look. The light always
 * comes from above: a pull that would leave it level or below is lifted until it
 * falls at least `steep` of its length (y is the way down when negative). */
static void light_direction(const uint32_t *pristine, const Look *look, uint32_t *out) {
    const double steep = 0.3;
    double v[3];
    double flat, length;
    int k;

    for (k = 0; k < 3; k++) {
        v[k] = bits_float(pristine[k]) * (1 - look->dir_weight) + look->dir_pull[k];
    }
    flat = sqrt(v[0] * v[0] + v[2] * v[2]);
    length = sqrt(flat * flat + v[1] * v[1]);
    if (length > 0 && v[1] > -steep * length) {
        /* the y that falls `steep` of the new length: y^2 = steep^2 (flat^2 + y^2) */
        v[1] = -steep * flat / sqrt(1 - steep * steep);
    }
    for (k = 0; k < 3; k++) {
        out[k] = float_bits((float)v[k]);
    }
}

/* The words `entry` takes under `look` (NULL: the untouched ones). */
static void compose(const Tracked *entry, const Look *look, uint32_t *out) {
    uint32_t n = kinds[entry->kind].words;
    double colour[3];
    double m[3];
    int r, k;

    memcpy(out, entry->pristine, n * sizeof(uint32_t));
    if (look == NULL) {
        return;
    }
    switch (entry->kind) {
    case KIND_SKY:
        /* The seven colours (21 words) and right after them the base colour, all RGB. */
        for (r = 0; r < 8; r++) {
            for (k = 0; k < 3; k++) {
                colour[k] = entry->pristine[r * 3 + k];
            }
            eased(colour, look->sky, m);
            for (k = 0; k < 3; k++) {
                out[r * 3 + k] = clamp_byte(scaled(colour[k], m[k], sky_floor[k]));
            }
        }
        break;
    case KIND_CLOUD:
        for (r = 0; r < 7; r++) {
            const uint32_t w = (uint32_t)(r * 6 + 3); /* x, z, alpha, r, g, b */
            for (k = 0; k < 3; k++) {
                colour[k] = bits_float(entry->pristine[w + k]);
            }
            eased(colour, look->cloud, m);
            for (k = 0; k < 3; k++) {
                double v = scaled(colour[k], m[k], cloud_floor[k]);
                out[w + k] = float_bits((float)(v > 255 ? 255 : v));
            }
        }
        break;
    case KIND_MIST:
        out[0] = clamp_byte(entry->pristine[0] * look->mist);
        break;
    case KIND_LIGHT:
        for (r = 0; r < 7; r++) {
            const uint32_t t = (uint32_t)(r * 11 + 2); /* x, z, tint rgb, colour rgb, direction xyz */
            const uint32_t c = t + 3;
            const uint32_t d = t + 6;
            for (k = 0; k < 3; k++) {
                colour[k] = bits_float(entry->pristine[c + k]);
            }
            eased(colour, look->light, m);
            for (k = 0; k < 3; k++) {
                out[t + k] = float_bits((float)(bits_float(entry->pristine[t + k]) * look->tint[k]));
                out[c + k] = float_bits((float)(colour[k] * m[k]));
            }
            if (look->dir_weight != 0) {
                light_direction(entry->pristine + d, look, out + d);
            }
        }
        break;
    }
}

/* --- the upper mist strip's colour and the rain --------------------------------- */

/* The colour fld_cloud2_layer blends from a fldCloud2 list's samples at the player's
 * position: the same weights, sums and conversions, the multiply-adds fused as the
 * game's source is built (decision 0013). */
static uint32_t cloud_blend(const float *samples) {
    float x = *(const float *)(player_actor + 0x38);
    float z = *(const float *)(player_actor + 0x40);
    float total = 0.0f;
    float sum[3] = {0.0f, 0.0f, 0.0f};
    uint32_t c[3];
    int i, k;

    for (i = 0; i < 7; i++) {
        const float *sample = samples + i * 6; /* x, z, alpha, r, g, b */
        float weight = world_wrapped_distance_falloff((int32_t)sample[0], (int32_t)sample[1], x, z);
        total += weight;
        for (k = 0; k < 3; k++) {
            sum[k] = fmaf(sample[3 + k], weight, sum[k]);
        }
    }
    for (k = 0; k < 3; k++) {
        c[k] = (uint32_t)(sum[k] / total);
    }
    return (c[0] << 16) | (c[1] << 8) | c[2];
}

static uint32_t ceiling_blend(const uint32_t *list) {
    return cloud_blend((const float *)((const unsigned char *)list + CLOUD_SAMPLES));
}

/* Writes the upper strip's colour from the +150 layer (`list`, NULL when it is not
 * loaded or the feature is off the world map, which puts the game's value back). */
static void ceiling_update(const uint32_t *list) {
    if (ceiling_written && upper_mist_colour != ceiling_last) {
        ceiling_game = upper_mist_colour; /* the game wrote it since */
    } else if (!ceiling_written) {
        ceiling_game = upper_mist_colour;
    }
    if (list == NULL || !ceiling_colour || player_actor == NULL) {
        if (ceiling_written) {
            upper_mist_colour = ceiling_game;
            ceiling_written = 0;
        }
        return;
    }
    ceiling_last = ceiling_blend(list);
    upper_mist_colour = ceiling_last;
    ceiling_written = 1;
}

/* How far a rain zone (the task's list) reaches the player: 0 outside it, rising to 1
 * `rain_ramp` units inside its edge. The handler's own test: the wrapped distance on
 * each axis below the half-width. */
static double rain_reach(const uint32_t *list) {
    const float *f = (const float *)list;
    float dx = f[RAIN_X] - *(const float *)(player_actor + 0x38);
    float dz = f[RAIN_Z] - *(const float *)(player_actor + 0x40);
    float x = fabsf(dx < 16800.0f - dx ? dx : 16800.0f - dx);
    float z = fabsf(dz < 14400.0f - dz ? dz : 14400.0f - dz);
    double inside = f[RAIN_RADIUS] - (x > z ? x : z);
    double u;

    if (!(inside > 0)) {
        return 0;
    }
    u = inside / rain_ramp;
    return u >= 1 ? 1 : ease(u);
}

/* The rain's pull toward day this frame, from the zones' tasks: the strongest zone. */
static double rain_level(void) {
    SkiesTask *task;
    double level = 0;
    double dark = -1;

    if (player_actor == NULL) {
        rain_dark = 0;
        rain_cover = 0;
        return 0;
    }
    for (task = first_task(); task != NULL; task = task->next) {
        unsigned char *actor;
        uint32_t *list;
        double reach, d;

        if (task->callback != (void *)fld_rain_task || task->state < 2 || task->state > 4) {
            continue;
        }
        list = task_list(task);
        if (list == NULL || list[0] < RAIN_COUNT || list[RAIN_MAX] == 0) {
            continue;
        }
        actor = task->slots[0];
        if (*(int32_t *)(actor + RAIN_FLASHING) != 0) {
            d = rain_dark; /* a flash: the quad shows white; keep the pull */
        } else {
            d = (double)*(int32_t *)(actor + RAIN_ALPHA) / list[RAIN_MAX];
            d = d < 0 ? 0 : d > 1 ? 1 : d;
            if (task->state == 4) {
                d = 1; /* active: the quad dips after each flash and comes back */
            }
        }
        if (d > dark) {
            dark = d;
        }
        reach = rain_reach(list);
        if (reach * d > level) {
            level = reach * d;
        }
    }
    rain_dark = dark < 0 ? 0 : dark;
    rain_cover = level;
    return level * rain_lift;
}

/* White under the cloud look's multiplier, `follow` of the way (0: white), as 0xRRGGBB.
 * A multiplier above 1 (dusk's red) can't brighten white, so it clamps. */
static uint32_t cloud_white(const Look *look, double follow) {
    uint32_t rgb = 0;
    int k;
    for (k = 0; k < 3; k++) {
        double m = 1 + (look->cloud[k] - 1) * follow;
        rgb = (rgb << 8) | clamp_byte(255 * m);
    }
    return rgb;
}

/* White under the tint's multiplier (the ambient light), `follow` of the way. */
static uint32_t tint_white(const Look *look, double follow) {
    uint32_t rgb = 0;
    int k;
    for (k = 0; k < 3; k++) {
        double m = 1 + (look->tint[k] - 1) * follow;
        rgb = (rgb << 8) | clamp_byte(255 * m);
    }
    return rgb;
}

/* The values look_hooks.h lets the feature set: from the look on the world map,
 * retail's white everywhere else. The pebbles (fldAsterWall) are lit with an ambient
 * of their own, 1.0 where the scene has its tint, so it takes the tint's multiplier:
 * as much brighter than the big rocks as retail has them, at every time of day. */
static void hooks_update(const Look *look) {
    skies_lit_model_tint = look != NULL ? cloud_white(look, wall_follow) : 0xFFFFFFu;
    skies_lower_mist_colour = look != NULL ? cloud_white(look, lower_follow) : 0xFFFFFFu;
    skies_aster_wall_ambient = look != NULL ? tint_white(look, pebble_follow) : 0xFFFFFFu;
}

/* `look` moved toward the day look by u (0 to 1). */
static void toward_day(Look *look, double u) {
    const Look *day = &looks[PHASE_DAY];
    int k;
    for (k = 0; k < 3; k++) {
        look->sky[k] += (day->sky[k] - look->sky[k]) * u;
        look->cloud[k] += (day->cloud[k] - look->cloud[k]) * u;
        look->tint[k] += (day->tint[k] - look->tint[k]) * u;
        look->light[k] += (day->light[k] - look->light[k]) * u;
        look->dir_pull[k] += (day->dir_pull[k] - look->dir_pull[k]) * u;
    }
    look->dir_weight += (day->dir_weight - look->dir_weight) * u;
    look->mist += (day->mist - look->mist) * u;
}

/* --- moonlight -------------------------------------------------------------------- */

/* fldMoon2's list (fld_moon2_task's MoonOption): count, x, z, angle, range, spread, alpha
 * (floats), mode. The moon rises over the ship as it nears the point: drawn within
 * range / 1.04 of it, at height 2000 sin(a quarter turn times how near), and out
 * from the ship by spread / range of the way to the point times the cosine. The route
 * record keeps the moon's texture list at +0x20. */
#define MOON_COUNT 7u
#define MOON_X 1
#define MOON_Z 2
#define MOON_RANGE 4
#define MOON_SPREAD 5
#define MOON_HEIGHT 2000.0
#define MOON_REACH 1.04
#define RECORD_TEXTURES 0x20

/* A moon's texture's colour, sampled once: its texels averaged by their alpha. */
typedef struct MoonColour {
    const uint32_t *list;
    int state;          /* 0 not yet, 1 sampled, -1 could not */
    double colour[3];   /* 0 to 1, brightest channel 1 */
} MoonColour;
#define MAX_MOONS 8
static MoonColour moon_colours[MAX_MOONS];

/* The moonlight as last eased: how strong, its direction (unit, the way it travels)
 * and its colour. */
static double moon_strength;
static double moon_direction[3] = {0, -1, 0};
static double moon_colour[3] = {1, 1, 1};

static unsigned int be16(const unsigned char *p) { return (unsigned int)p[0] << 8 | p[1]; }

/* One 16-bit colour in palette format `format` (0 IA8, 1 RGB565, 2 RGB5A3) as RGBA. */
static void colour16(unsigned int v, int format, double c[4]) {
    switch (format) {
    case 0:
        c[0] = c[1] = c[2] = (v & 0xFF) / 255.0;
        c[3] = (v >> 8) / 255.0;
        break;
    case 1:
        c[0] = ((v >> 11) & 31) / 31.0;
        c[1] = ((v >> 5) & 63) / 63.0;
        c[2] = (v & 31) / 31.0;
        c[3] = 1;
        break;
    default:
        if (v & 0x8000) {
            c[0] = ((v >> 10) & 31) / 31.0;
            c[1] = ((v >> 5) & 31) / 31.0;
            c[2] = (v & 31) / 31.0;
            c[3] = 1;
        } else {
            c[0] = ((v >> 8) & 15) / 15.0;
            c[1] = ((v >> 4) & 15) / 15.0;
            c[2] = (v & 15) / 15.0;
            c[3] = ((v >> 12) & 7) / 7.0;
        }
        break;
    }
}

/* Adds one texel, weighted by its alpha. */
static void add_texel(double sum[4], const double c[4]) {
    sum[0] += c[0] * c[3];
    sum[1] += c[1] * c[3];
    sum[2] += c[2] * c[3];
    sum[3] += c[3];
}

/* The alpha-weighted mean colour of a texture's first level, from its GX texels as the
 * cache holds them (big-endian, tiled; the mean needs no untiling but RGBA8's pairing of
 * its two halves). 0 when the format is not one of these. */
static int texture_mean(const TextureImage *image, double out[3]) {
    const unsigned char *data = skies_host_address(image->data_1C);
    const unsigned int format = image->format_00 & 0xFF;
    const unsigned int texels = image->width_0C * image->height_10;
    const unsigned char *palette = NULL;
    double sum[4] = {0, 0, 0, 0};
    double c[4];
    unsigned int i;
    int k;

    if (data == NULL || texels == 0 || texels > 1024 * 1024) {
        return 0;
    }
    if (format == 8 || format == 9) {
        if (!(image->flags_18 & 0x40000000u)) {
            return 0; /* the palette is elsewhere */
        }
        palette = data;
        data += format == 8 ? 0x20 : 0x200;
    }
    switch (format) {
    case 0: /* I4 */
        for (i = 0; i < texels; i++) {
            c[0] = c[1] = c[2] = ((data[i / 2] >> (i & 1 ? 0 : 4)) & 15) / 15.0;
            c[3] = 1;
            add_texel(sum, c);
        }
        break;
    case 1: /* I8 */
        for (i = 0; i < texels; i++) {
            c[0] = c[1] = c[2] = data[i] / 255.0;
            c[3] = 1;
            add_texel(sum, c);
        }
        break;
    case 2: /* IA4 */
        for (i = 0; i < texels; i++) {
            c[0] = c[1] = c[2] = (data[i] & 15) / 15.0;
            c[3] = (data[i] >> 4) / 15.0;
            add_texel(sum, c);
        }
        break;
    case 3: /* IA8 */
    case 4: /* RGB565 */
    case 5: /* RGB5A3 */
        for (i = 0; i < texels; i++) {
            colour16(be16(data + i * 2), format == 3 ? 0 : format == 4 ? 1 : 2, c);
            add_texel(sum, c);
        }
        break;
    case 6: /* RGBA8: 4x4 tiles of 16 AR pairs, then 16 GB pairs */
        for (i = 0; i < texels; i++) {
            const unsigned char *tile = data + (i / 16) * 64;
            unsigned int j = i % 16;
            c[3] = tile[j * 2] / 255.0;
            c[0] = tile[j * 2 + 1] / 255.0;
            c[1] = tile[32 + j * 2] / 255.0;
            c[2] = tile[32 + j * 2 + 1] / 255.0;
            add_texel(sum, c);
        }
        break;
    case 8: /* C4 */
    case 9: /* C8 */
        for (i = 0; i < texels; i++) {
            unsigned int index = format == 8 ? (data[i / 2] >> (i & 1 ? 0 : 4)) & 15 : data[i];
            colour16(be16(palette + index * 2), (int)image->palette_format_08, c);
            add_texel(sum, c);
        }
        break;
    case 14: /* CMPR: 8-byte blocks of two RGB565 colours and 16 two-bit indices */
        for (i = 0; i < texels / 16; i++) {
            const unsigned char *block = data + i * 8;
            unsigned int c0 = be16(block), c1 = be16(block + 2);
            double p[4][4];
            int t;
            colour16(c0, 1, p[0]);
            colour16(c1, 1, p[1]);
            for (k = 0; k < 3; k++) {
                if (c0 > c1) {
                    p[2][k] = (2 * p[0][k] + p[1][k]) / 3;
                    p[3][k] = (p[0][k] + 2 * p[1][k]) / 3;
                } else {
                    p[2][k] = (p[0][k] + p[1][k]) / 2;
                    p[3][k] = 0;
                }
            }
            p[2][3] = 1;
            p[3][3] = c0 > c1 ? 1 : 0;
            for (t = 0; t < 16; t++) {
                add_texel(sum, p[(block[4 + t / 4] >> (6 - 2 * (t % 4))) & 3]);
            }
        }
        break;
    default:
        return 0;
    }
    if (!(sum[3] > 0)) {
        return 0;
    }
    for (k = 0; k < 3; k++) {
        out[k] = sum[k] / sum[3];
    }
    return 1;
}

/* The colour of the moon whose task holds `actor` (its brightest channel 1), or NULL
 * until its texture is bound in the cache. */
static const double *moon_colour_of(const unsigned char *actor, const uint32_t *list) {
    MoonColour *slot = NULL;
    const unsigned char *record;
    const TextureList *textures;
    const TextureName *names;
    const TextureRecord *cached;
    const TextureSlot *image;
    double top;
    int i, k;

    for (i = 0; i < MAX_MOONS; i++) {
        if (moon_colours[i].list == list) {
            slot = &moon_colours[i];
            break;
        }
        if (slot == NULL && moon_colours[i].list == NULL) {
            slot = &moon_colours[i];
        }
    }
    if (slot == NULL) {
        return NULL;
    }
    if (slot->list == list && slot->state != 0) {
        return slot->state > 0 ? slot->colour : NULL;
    }
    slot->list = list;
    record = skies_host_address(*(const uint32_t *)(actor + ACTOR_RECORD));
    textures = record != NULL ? skies_host_address(*(const uint32_t *)(record + RECORD_TEXTURES)) : NULL;
    names = textures != NULL && textures->count_04 > 0 ? skies_host_address(textures->names_00) : NULL;
    if (names == NULL || !(names[0].flags_04 & 0x200000u)) {
        return NULL; /* not bound yet: try again next frame */
    }
    cached = skies_host_address(names[0].record_08);
    image = cached != NULL ? skies_host_address(cached->slot_0C) : NULL;
    if (image == NULL || !texture_mean(&image->image_04, slot->colour)) {
        slot->state = -1;
        skies_log(SKIES_LOG_INFO, MODULE, "moon at %.0f, %.0f: texture format %u not read; white light",
                  ((const float *)list)[MOON_X], ((const float *)list)[MOON_Z], image != NULL ? image->image_04.format_00 & 0xFF : 0u);
        return NULL;
    }
    top = slot->colour[0] > slot->colour[1] ? slot->colour[0] : slot->colour[1];
    top = top > slot->colour[2] ? top : slot->colour[2];
    for (k = 0; k < 3 && top > 0; k++) {
        slot->colour[k] /= top;
    }
    slot->state = 1;
    skies_log(SKIES_LOG_INFO, MODULE, "moon at %.0f, %.0f: colour %.2f %.2f %.2f (format %u, %ux%u)",
              ((const float *)list)[MOON_X], ((const float *)list)[MOON_Z], slot->colour[0], slot->colour[1], slot->colour[2],
              image->image_04.format_00 & 0xFF, image->image_04.width_0C, image->image_04.height_10);
    return slot->colour;
}

/* Wraps a difference across the world, as the moon's handler does. */
static double wrapped(double d, double world) {
    if (d > world / 2) {
        return d - world;
    }
    if (d < -world / 2) {
        return d + world;
    }
    return d;
}

/*
 * The moons' light this frame, folded into `look` at night: each moon in reach pulls
 * light 0's direction toward the way its light would fall on the ship (from where its
 * handler draws it) and gives the light a little of its colour, both by how far it has
 * risen. Moons in reach together are blended by that, and the result is eased from
 * frame to frame, so passing from one moon to the next never snaps: `follow` of the way a
 * frame, 1 to settle at once.
 */
static void moonlight(Look *look, double night, double follow) {
    SkiesTask *task;
    double weight_sum = 0, strongest = 0;
    double dir[3] = {0, 0, 0};
    double colour[3] = {0, 0, 0};
    double target, q, length;
    int k;

    for (task = first_task(); task != NULL; task = task->next) {
        const unsigned char *actor;
        const uint32_t *list;
        const float *f;
        const double *tone;
        double dx, dz, distance, near, angle, out, rel[3], w, n;

        if (task->callback != (void *)fld_moon2_task || task->state != 1) {
            continue;
        }
        list = task_list(task);
        if (list == NULL || list[0] < MOON_COUNT) {
            continue;
        }
        f = (const float *)list;
        if (!(f[MOON_RANGE] > 0)) {
            continue;
        }
        dx = wrapped(f[MOON_X] - *(const float *)(player_actor + 0x38), 16800.0f);
        dz = wrapped(f[MOON_Z] - *(const float *)(player_actor + 0x40), 14400.0f);
        distance = sqrt(dx * dx + dz * dz);
        near = (f[MOON_RANGE] - MOON_REACH * distance) / f[MOON_RANGE];
        if (!(near > 0)) {
            continue;
        }
        angle = (f[MOON_RANGE] - distance) / f[MOON_RANGE] * (M_PI / 2);
        out = f[MOON_SPREAD] / f[MOON_RANGE] * cos(angle);
        rel[0] = out * dx; /* the moon from the ship */
        rel[1] = MOON_HEIGHT * sin(angle) - *(const float *)(player_actor + 0x3C);
        rel[2] = out * dz;
        n = sqrt(rel[0] * rel[0] + rel[1] * rel[1] + rel[2] * rel[2]);
        if (!(n > 0)) {
            continue;
        }
        w = ease(near * 2 > 1 ? 1 : near * 2);
        actor = task->slots[0];
        tone = actor != NULL ? moon_colour_of(actor, list) : NULL;
        for (k = 0; k < 3; k++) {
            dir[k] -= w * rel[k] / n; /* the light travels from the moon */
            colour[k] += w * (tone != NULL ? tone[k] : 1);
        }
        weight_sum += w;
        strongest = w > strongest ? w : strongest;
    }
    target = strongest * night;
    if (weight_sum > 0) {
        length = sqrt(dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2]);
        for (k = 0; k < 3; k++) {
            if (length > 0) {
                moon_direction[k] += (dir[k] / length - moon_direction[k]) * follow;
            }
            moon_colour[k] += (colour[k] / weight_sum - moon_colour[k]) * follow;
        }
    }
    moon_strength += (target - moon_strength) * follow;
    length = sqrt(moon_direction[0] * moon_direction[0] + moon_direction[1] * moon_direction[1] +
                  moon_direction[2] * moon_direction[2]);
    if (!(moon_strength > 0.0005) || !(length > 0)) {
        return;
    }
    q = moon_strength * moon_pull;
    look->dir_weight = look->dir_weight * (1 - q) + q;
    for (k = 0; k < 3; k++) {
        const double tone = 1 + (moon_colour[k] - 1) * moon_tint * moon_strength;
        look->dir_pull[k] = look->dir_pull[k] * (1 - q) + q * moon_direction[k] / length;
        look->light[k] *= (1 + moon_lift * moon_strength) * tone;
        look->tint[k] *= (1 + moon_glow * moon_strength) * tone;
    }
}

/* --- the stars' level ---------------------------------------------------------------- */

/* fldColorsky's list: seven sample points (x, z ints) from +0x90, the colours at +0x2C. */
#define SKY_POINTS 0x90

/* How bright the region's own sky is where the ship is: the authored colours (the
 * feature's untouched copy) blended as the dome blends them (fld_colorsky_dome, weights
 * world_wrapped_distance_falloff), as luminance 0 to 255. -1 with no sky list (`entries`). */
static double authored_sky(const Tracked *entries, int count) {
    int i, j, k;
    for (i = 0; i < count; i++) {
        const Tracked *entry = &entries[i];
        const int32_t *points;
        float x, z;
        double total = 0, rgb[3] = {0, 0, 0};
        if (!entry->attached || entry->kind != KIND_SKY) {
            continue;
        }
        points = (const int32_t *)((const unsigned char *)entry->list + SKY_POINTS);
        x = *(const float *)(player_actor + 0x38);
        z = *(const float *)(player_actor + 0x40);
        for (j = 0; j < 7; j++) {
            double w = world_wrapped_distance_falloff(points[j * 2], points[j * 2 + 1], x, z);
            total += w;
            for (k = 0; k < 3; k++) {
                rgb[k] += w * (double)entry->pristine[j * 3 + k];
            }
        }
        if (!(total > 0)) {
            return -1;
        }
        return (0.30 * rgb[0] + 0.59 * rgb[1] + 0.11 * rgb[2]) / total;
    }
    return -1;
}

/* The stars' level (last_daylight, rain_cover): in with the night, out where the region's sky
 * is storm-dark (Valua's) and inside a rain zone. */
static double stars_at(const Tracked *entries, int count) {
    double night = 1 - last_daylight;
    double sky, clear;
    if (star_brightness <= 0 || player_actor == NULL || night <= 0) {
        return 0;
    }
    sky = authored_sky(entries, count);
    clear = sky < 0 ? 1 : (sky - star_clear) / 40;
    clear = clear < 0 ? 0 : clear > 1 ? 1 : ease(clear);
    return star_brightness * ease(night) * clear * (1 - rain_cover);
}

float skies_day_night_stars(void) { return enabled ? (float)star_level : 0.0f; }

int skies_day_night_starry(void) { return enabled || (skies_photo_capturing() && stage_is_open_sky() != 0); }

/* How much of the day's sun is up this frame: 1 by day, off the world map and with the
 * feature off; 0 at night. --real-clouds and --god-rays dim their sun by it. */
float skies_day_night_daylight(void) { return enabled && last_active ? (float)last_daylight : 1.0f; }

int skies_day_night_sun(float *height) {
    *height = (float)last_height;
    return enabled && last_active && sun_path;
}

/*
 * The feature's frame, at the VI frame boundary (after a frame's tasks have run, before
 * the next frame's): finds the world map's five lists and writes the current look.
 */
void skies_day_night_frame(void) {
    SkiesTask *task;
    double minutes;
    Look look;
    const uint32_t *ceiling = NULL;
    double rain;
    int phase;
    int active;
    int i;

    if (!enabled) {
        return;
    }
    minutes = clock_minutes();
    active = !leaving && stage_is_open_sky() != 0;
    for (i = 0; i < MAX_TRACKED; i++) {
        tracked[i].attached = 0;
        tracked[i].age++;
    }
    for (task = first_task(); task != NULL; task = task->next) {
        int kind = task_kind(task);
        uint32_t *list;
        Tracked *entry;

        if (kind < 0 || task->state == 255 || (task->flags & 0x40)) {
            continue;
        }
        list = task_list(task);
        if (list == NULL) {
            continue;
        }
        if (kind == KIND_MIST ? list[MIST_KIND / 4] != MIST_LOWER : list[0] != kinds[kind].header) {
            continue; /* not the world map's layout, or another strip: leave it alone */
        }
        entry = track(list, kind);
        if (entry != NULL) {
            entry->attached = 1;
            entry->age = 0;
        }
    }
    if (hold_minutes >= 0) {
        minutes = hold_minutes;
    } else {
        minutes += start_minutes;
    }
    phase = look_at(minutes, &look);
    if (active && player_actor != NULL && (moon_pull > 0 || moon_tint > 0 || moon_lift > 0 || moon_glow > 0)) {
        moonlight(&look, 1 - last_daylight, 0.04); /* about a second to settle */
    } else {
        moon_strength = 0;
    }
    rain = active ? rain_level() : 0;
    if (rain > 0) {
        toward_day(&look, rain);
    }
    last_active = active;
    star_level = active ? stars_at(tracked, MAX_TRACKED) : 0;
    for (i = 0; i < MAX_TRACKED; i++) {
        Tracked *entry = &tracked[i];
        uint32_t words[MAX_WORDS];
        uint32_t n;

        if (!entry->attached) {
            continue;
        }
        n = kinds[entry->kind].words;
        compose(entry, active ? &look : NULL, words);
        if (memcmp(words, region(entry), n * sizeof(uint32_t)) != 0) {
            memcpy(region(entry), words, n * sizeof(uint32_t));
        }
        memcpy(entry->written, words, n * sizeof(uint32_t));
        if (active && entry->kind == KIND_CLOUD &&
            *(const int32_t *)((const unsigned char *)entry->list + CLOUD_LOWER) > CLOUD_UPPER_LAYER) {
            ceiling = entry->list;
        }
    }
    ceiling_update(ceiling);
    hooks_update(active ? &look : NULL);
    if (leaving) {
        enabled = leaving = 0;
        last_phase = -1;
        skies_log(SKIES_LOG_INFO, MODULE, "off");
        return;
    }
    if (active && phase != last_phase) {
        skies_log(SKIES_LOG_INFO, MODULE, "%s (time of day %.2f of %.1f minutes, play time %d s)", phase_names[phase],
                  fmod(minutes, day_minutes), day_minutes, (int)play_time_seconds);
        last_phase = phase;
    }
    if (active && log_looks && play_time_seconds != last_logged_second) {
        last_logged_second = play_time_seconds;
        skies_log(SKIES_LOG_INFO, MODULE,
                  "%.3f min %s: sky %.3f %.3f %.3f cloud %.3f %.3f %.3f tint %.3f %.3f %.3f light %.3f %.3f %.3f dir %.2f mist %.2f rain %.2f ceiling %06X moon %.2f (%.2f %.2f %.2f) stars %.2f",
                  fmod(minutes, day_minutes), phase_names[phase], look.sky[0], look.sky[1], look.sky[2], look.cloud[0],
                  look.cloud[1], look.cloud[2], look.tint[0], look.tint[1], look.tint[2], look.light[0], look.light[1],
                  look.light[2], look.dir_weight, look.mist, rain, (unsigned int)upper_mist_colour, moon_strength, moon_colour[0],
                  moon_colour[1], moon_colour[2], star_level);
    }
}

/* --- photo mode's time of day ------------------------------------------------------- */

/*
 * Photo mode holds one tick and draws it again and again under its own camera (docs/photo-mode.md).
 * The game doesn't run, so nothing blends its lists again; but all that a time of day changes in
 * the picture is a few colours and one direction, worked out from those lists at the ship's
 * position. So the feature works them out for the hour asked for, and the replay draws the tick
 * with them in place of the tick's (aurora_replay_relight, aurora_replay_recolor_task): the fog and
 * the dome, light 0 and the ambient tint, the cloud layers, the two mist strips and the storm
 * walls. The rock fields' pebbles follow with the ambient. No game state is written.
 *
 * It works with --day-night off as well: the tick then has retail's lists, which are the day look
 * but for the sun's path. An hour is a 24th of the cycle, with the start of dawn at 5.
 */
#define DAWN_HOUR 5.0
#define SCENE_TINT 0x50       /* record 2 of scene_lights: the ambient tint */
#define SCENE_LIGHT 0x78      /* record 3: the directional light */
#define RECORD_DIRECTION 0x08 /* three floats, the way the light travels */
#define RECORD_COLOUR 0x1C    /* three floats */
#define FOG_COLOUR 0x10
#define SKY_LOWER 0xC4C8CDu   /* the upper mist strip's colour with no layer to take one from */

/* The sky's five offsets on the open sky, in fld_colorsky_dome's order (effect_lighting.c). */
extern float colorsky_open_sky_offsets[][2];

enum { PHOTO_LISTS = 16, PHOTO_TASKS = 64 };
static struct {
    int open;
    int set; /* an hour is in force */
    int count;
    Tracked lists[PHOTO_LISTS]; /* the tick's lists: their untouched words */
    void *owners[PHOTO_LISTS];  /* and the task that drew each */
    int others;
    struct {
        void *task;
        int kind; /* OTHER_* */
    } other[PHOTO_TASKS];
    int logged; /* the hour last logged */
    double tick_daylight; /* the sun in the tick */
    double daylight;      /* and at the hour set */
    double stars;
    uint32_t fog;
    double height;   /* the sun's arc at the hour set (last_height) */
    float toward[3]; /* the way to the sun, in the world, as skies_world_sun has it, and its light's colour, 0 to 1; no light list: zeros */
    float light[3];
} photo;
enum { OTHER_UPPER_MIST, OTHER_WALL };

/* The colour fld_colorsky_dome gives the dome and the fog on the open sky, from a list's seven
 * colours and its base colour (`words`, from SKY_COLOURS), its points, the ship and the camera's
 * yaw: that function's sums, in doubles. */
static uint32_t dome_blend(const uint32_t *words, const int32_t *points) {
    const float x = *(const float *)(player_actor + 0x38);
    const float y = *(const float *)(player_actor + 0x3C);
    const float z = *(const float *)(player_actor + 0x40);
    const double yaw = *(const int32_t *)(live_camera + 0x20) * (2 * M_PI / 65536);
    const uint32_t *base = words + (SKY_BASE - SKY_COLOURS) / 4;
    const double lean[5] = {-sin(yaw), -cos(yaw), sin(yaw), cos(yaw), cos(yaw)};
    double first = 1, second = 0, sum = 0;
    double rgb[3] = {0, 0, 0};
    uint32_t out = 0;
    int i, j, k;

    if (y < -150) {
        first = 0.008 * y + 2.0;
    } else if (y > 150) {
        second = 0.003 * (y - 150);
        first = 1 - second;
    }
    for (i = 0; i < 5; i++) {
        const double factor = 0.17 * lean[i] + 1;
        double blended[3] = {0, 0, 0};
        double total = 0;
        for (j = 0; j < 7; j++) {
            double w = world_wrapped_distance_falloff(points[j * 2], points[j * 2 + 1],
                                                      x + colorsky_open_sky_offsets[i][0],
                                                      z + colorsky_open_sky_offsets[i][1]);
            w = w * w * w * w * 1e4;
            total += w;
            for (k = 0; k < 3; k++) {
                blended[k] += w * (double)words[j * 3 + k];
            }
        }
        for (k = 0; k < 3; k++) {
            rgb[k] += factor * (first * (total > 0 ? blended[k] / total : 0) + second * (double)base[k]);
        }
        sum += factor;
    }
    for (k = 0; k < 3; k++) {
        const double v = rgb[k] / sum;
        out = (out << 8) | (uint32_t)(v < 0 ? 0 : v > 255 ? 255 : v);
    }
    return out;
}

/* The nine values fld_lightch_task blends from a list's records (`words`, from LIGHT_RECORDS) at
 * the ship: the tint, the light's colour and its direction. */
static void light_blend(const uint32_t *words, double out[9]) {
    const float x = *(const float *)(player_actor + 0x38);
    const float z = *(const float *)(player_actor + 0x40);
    double total = 0;
    int i, k;

    for (k = 0; k < 9; k++) {
        out[k] = 0;
    }
    for (i = 0; i < 7; i++) {
        const uint32_t *record = words + i * 11;
        const double w = world_wrapped_distance_falloff((int32_t)bits_float(record[0]), (int32_t)bits_float(record[1]), x, z);
        total += w;
        for (k = 0; k < 9; k++) {
            out[k] += w * bits_float(record[2 + k]);
        }
    }
    for (k = 0; k < 9 && total > 0; k++) {
        out[k] /= total;
    }
}

/* The way to the sun of a list's records together, as fld_lightch_task gives a tick's to skies_world_sun. */
static void light_sunward(const uint32_t *words, float out[3]) {
    double sum[3] = {0, 0, 0};
    double length;
    int i, k;

    for (i = 0; i < 7; i++) {
        for (k = 0; k < 3; k++) {
            sum[k] += bits_float(words[i * 11 + 8 + k]);
        }
    }
    length = sqrt(sum[0] * sum[0] + sum[1] * sum[1] + sum[2] * sum[2]);
    for (k = 0; k < 3; k++) {
        out[k] = length > 0 ? (float)(-sum[k] / length) : 0;
    }
}

/* A light's or a tint's channel as the engine hands it to the GPU (light_bank1_set_colour): 128
 * a unit, cut to a byte; here 0 to 1. */
static float light_byte(double v) {
    v *= 128;
    return (float)(v <= 0 ? 0 : v >= 255 ? 255 : (int)v) / 255.0f;
}

static void unpack(uint32_t rgb, float out[3]) {
    out[0] = (float)((rgb >> 16) & 0xFF) / 255.0f;
    out[1] = (float)((rgb >> 8) & 0xFF) / 255.0f;
    out[2] = (float)(rgb & 0xFF) / 255.0f;
}

/* Every vertex colour of a task's draws becomes `rgb` (no channel under `least`), its alpha times
 * `alpha`. */
static void paint_task(void *task, uint32_t rgb, float least, float alpha) {
    AuroraReplayRecolor recolor = {{0, 0, 0, alpha}, {0, 0, 0, 0}};
    int k;
    unpack(rgb, recolor.offset);
    for (k = 0; k < 3; k++) {
        recolor.offset[k] = recolor.offset[k] < least ? least : recolor.offset[k];
    }
    aurora_replay_recolor_task((uint64_t)(uintptr_t)task, &recolor);
}

/*
 * skies_day_night_photo_open (port; photo mode).
 * Game: none; as photo mode holds its tick (skies_photo_hold).
 * In: nothing.
 * Out: 1 when the tick has a sky whose hour can be changed: the open sky, with its dome and light.
 * Side effects: notes the sky's tasks and their lists' untouched words.
 * Confirmed: a held tick turned to an hour against the game held there (docs/photo-mode.md, "Time
 *   of day"), on the Mac 2026-12-22: the dome, clouds, mist and storm walls among them.
 */
int skies_day_night_photo_open(void) {
    SkiesTask *task;
    void *drawer, *callback;
    int kinds_seen = 0, seen;

    memset(&photo, 0, sizeof(photo));
    if (stage_is_open_sky() == 0 || player_actor == NULL) {
        return 0;
    }
    for (task = first_task(); task != NULL; task = task->next) {
        const int kind = task_kind(task);
        uint32_t *list;
        Tracked *entry;
        int i;

        if (task->state == 255) {
            continue;
        }
        list = kind >= 0 ? task_list(task) : NULL;
        if (list == NULL) {
            continue;
        }
        if (kind == KIND_MIST && list[MIST_KIND / 4] == MIST_LOWER - 1 && photo.others < PHOTO_TASKS) {
            photo.other[photo.others].task = task;
            photo.other[photo.others++].kind = OTHER_UPPER_MIST;
            continue;
        }
        if ((kind == KIND_MIST ? list[MIST_KIND / 4] != MIST_LOWER : list[0] != kinds[kind].header) ||
            photo.count == PHOTO_LISTS) {
            continue;
        }
        entry = &photo.lists[photo.count];
        entry->list = list;
        entry->kind = kind;
        entry->attached = 1;
        memcpy(entry->pristine, region(entry), kinds[kind].words * sizeof(uint32_t));
        for (i = 0; enabled && i < MAX_TRACKED; i++) {
            if (tracked[i].attached && tracked[i].list == list && tracked[i].kind == kind) {
                memcpy(entry->pristine, tracked[i].pristine, sizeof(entry->pristine));
            }
        }
        photo.owners[photo.count++] = task;
        kinds_seen |= 1 << kind;
    }
    /* The storm walls are not in the scheduler's list: a map cell keeps its objects' task records in an
     * array of its own (map_cell_run_objects). The tick's list of who drew has them. */
    for (seen = 0; photo.others < PHOTO_TASKS && skies_frame_rate_tick_task(seen, &drawer, &callback); seen++) {
        if (callback == (void *)fld_storm1_wall_task) {
            photo.other[photo.others].task = drawer;
            photo.other[photo.others++].kind = OTHER_WALL;
        }
    }
    photo.tick_daylight = photo.daylight = enabled ? last_daylight : 1;
    photo.open = (kinds_seen & (1 << KIND_SKY)) != 0 && (kinds_seen & (1 << KIND_LIGHT)) != 0;
    return photo.open;
}

/* Puts the tick back as it was drawn. */
static void photo_clear(void) {
    int i;
    aurora_replay_relight(NULL);
    for (i = 0; i < photo.count; i++) {
        aurora_replay_recolor_task((uint64_t)(uintptr_t)photo.owners[i], NULL);
    }
    for (i = 0; i < photo.others; i++) {
        aurora_replay_recolor_task((uint64_t)(uintptr_t)photo.other[i].task, NULL);
    }
    photo.set = 0;
    photo.daylight = photo.tick_daylight;
}

/*
 * skies_day_night_photo_set (port; photo mode).
 * Game: none; before each picture of the hold.
 * In: the hour of the 24 (sunrise 6, sunset 21, with the default lengths; 25 is 1); below 0 for the tick's own.
 * Out: nothing.
 * Side effects: the replays' light, fog and vertex colours (aurora), from the same looks, moonlight
 *   and rain as skies_day_night_frame's. The clock's own state is put back.
 * Confirmed: as skies_day_night_photo_open; below 0 the picture is the untouched tick's exactly.
 */
void skies_day_night_photo_set(float hour) {
    const double kept_daylight = last_daylight, kept_dark = rain_dark, kept_cover = rain_cover;
    const double kept_strength = moon_strength, kept_height = last_height;
    double kept_direction[3], kept_colour[3];
    const unsigned char *tint_was = scene_lights + SCENE_TINT + RECORD_COLOUR;
    const unsigned char *light_was = scene_lights + SCENE_LIGHT + RECORD_COLOUR;
    AuroraReplayRelight relight;
    uint32_t upper = SKY_LOWER;
    uint32_t fog_was;
    double rain, length;
    float was_length;
    float sunward[3] = {0, 0, 0};
    Look look;
    int i, k;

    if (!photo.open) {
        return;
    }
    if (!(hour >= 0)) {
        photo_clear();
        return;
    }
    memcpy(kept_direction, moon_direction, sizeof(kept_direction));
    memcpy(kept_colour, moon_colour, sizeof(kept_colour));
    look_at((hour - DAWN_HOUR) / 24 * day_minutes, &look);
    if (moon_pull > 0 || moon_tint > 0 || moon_lift > 0 || moon_glow > 0) {
        moonlight(&look, 1 - last_daylight, 1);
    }
    rain = rain_level();
    if (rain > 0) {
        toward_day(&look, rain);
    }

    memset(&relight, 0, sizeof(relight));
    memcpy(&fog_was, fade_layer_current + FOG_COLOUR, sizeof(fog_was));
    unpack(fog_was, relight.fogWas);
    for (i = 0; i < photo.count; i++) {
        const Tracked *entry = &photo.lists[i];
        const unsigned char *list = (const unsigned char *)entry->list;
        uint32_t words[MAX_WORDS];
        double light[9];
        uint32_t rgb, alpha;

        compose(entry, &look, words);
        switch (entry->kind) {
        case KIND_SKY:
            photo.fog = dome_blend(words, (const int32_t *)(list + SKY_POINTS));
            unpack(photo.fog, relight.fog);
            paint_task(photo.owners[i], photo.fog, 30.0f / 255.0f, 1); /* the dome's own floor */
            break;
        case KIND_CLOUD:
            rgb = cloud_blend((const float *)words);
            paint_task(photo.owners[i], rgb, 0, 1);
            if (*(const int32_t *)(list + CLOUD_LOWER) > CLOUD_UPPER_LAYER) {
                upper = rgb;
            }
            break;
        case KIND_LIGHT:
            light_blend(words, light);
            light_sunward(words, sunward);
            length = sqrt(light[6] * light[6] + light[7] * light[7] + light[8] * light[8]);
            memcpy(relight.towardWas, scene_lights + SCENE_LIGHT + RECORD_DIRECTION, sizeof(relight.towardWas));
            was_length = -sqrtf(relight.towardWas[0] * relight.towardWas[0] + relight.towardWas[1] * relight.towardWas[1] +
                                relight.towardWas[2] * relight.towardWas[2]);
            for (k = 0; k < 3 && was_length != 0; k++) {
                relight.towardWas[k] /= was_length;
            }
            for (k = 0; k < 3; k++) {
                float was;
                memcpy(&was, tint_was + k * 4, sizeof(was));
                relight.ambient[k] = light_byte(was) > 0 ? light_byte(light[k]) / light_byte(was) : 1;
                memcpy(&was, light_was + k * 4, sizeof(was));
                relight.lightWas[k] = light_byte(was);
                relight.light[k] = light_byte(light[3 + k]);
                relight.toward[k] = length > 0 ? (float)(-light[6 + k] / length) : 0; /* it travels the other way */
            }
            break;
        case KIND_MIST:
            alpha = *region(entry);
            paint_task(photo.owners[i], cloud_white(&look, lower_follow), 0,
                       alpha != 0 ? (float)words[0] / (float)alpha : 1);
            break;
        }
    }
    for (i = 0; i < photo.others; i++) {
        AuroraReplayRecolor recolor = {{1, 1, 1, 1}, {0, 0, 0, 0}};
        float now[3], was[3];

        if (photo.other[i].kind == OTHER_UPPER_MIST) {
            paint_task(photo.other[i].task, upper, 0, 1);
            continue;
        }
        unpack(cloud_white(&look, wall_follow), now);
        unpack(skies_lit_model_tint, was);
        for (k = 0; k < 3; k++) {
            recolor.scale[k] = was[k] > 0 ? now[k] / was[k] : 1;
        }
        aurora_replay_recolor_task((uint64_t)(uintptr_t)photo.other[i].task, &recolor);
    }
    aurora_replay_relight(&relight);
    memcpy(photo.toward, sunward, sizeof(photo.toward));
    memcpy(photo.light, relight.light, sizeof(photo.light));
    photo.height = last_height;
    photo.daylight = last_daylight;
    photo.stars = stars_at(photo.lists, photo.count);
    if (log_looks && (!photo.set || (int)hour != photo.logged)) {
        photo.logged = (int)hour;
        skies_log(SKIES_LOG_INFO, MODULE,
                  "photo hour %.2f: fog %06X to %06X, light %.2f %.2f %.2f to %.2f %.2f %.2f toward %.2f %.2f %.2f, "
                  "ambient times %.2f %.2f %.2f, stars %.2f, %d lists, %d others",
                  hour, (unsigned int)fog_was & 0xFFFFFF, (unsigned int)photo.fog, relight.lightWas[0], relight.lightWas[1],
                  relight.lightWas[2], relight.light[0], relight.light[1], relight.light[2], relight.toward[0],
                  relight.toward[1], relight.toward[2], relight.ambient[0], relight.ambient[1], relight.ambient[2],
                  photo.stars, photo.count, photo.others);
    }
    photo.set = 1;

    last_daylight = kept_daylight;
    last_height = kept_height;
    rain_dark = kept_dark;
    rain_cover = kept_cover;
    moon_strength = kept_strength;
    memcpy(moon_direction, kept_direction, sizeof(kept_direction));
    memcpy(moon_colour, kept_colour, sizeof(kept_colour));
}

void skies_day_night_photo_close(void) {
    if (photo.open) {
        photo_clear();
    }
    photo.open = 0;
}

int skies_day_night_photo(float *stars, unsigned int *fog) {
    if (!photo.set) {
        return 0;
    }
    *stars = (float)photo.stars;
    *fog = photo.fog;
    return 1;
}

float skies_day_night_photo_daylight(void) {
    return photo.set ? (float)photo.daylight : -1;
}

int skies_day_night_photo_sun(float toward[3], float colour[3], float *height) {
    if (!photo.set || !sun_path ||
        photo.toward[0] * photo.toward[0] + photo.toward[1] * photo.toward[1] + photo.toward[2] * photo.toward[2] < 0.5f) {
        return 0;
    }
    memcpy(toward, photo.toward, sizeof(photo.toward));
    memcpy(colour, photo.light, sizeof(photo.light));
    *height = (float)photo.height;
    return 1;
}

float skies_day_night_photo_hour(void) {
    double hour;
    if (!enabled) {
        return 12;
    }
    hour = (hold_minutes >= 0 ? hold_minutes : play_time_seconds / 60.0 + start_minutes) / day_minutes * 24 + DAWN_HOUR;
    return (float)fmod(hour, 24);
}

/* Save states (src/features/savestate): the clock's fraction, the light lists the feature has written
 * and what the game had in them, and what is eased from frame to frame. */
void skies_state_day_night(SkiesState *state) {
    SKIES_STATE_VALUE(state, tracked);
    SKIES_STATE_VALUE(state, last_seconds);
    SKIES_STATE_VALUE(state, frames_since_tick);
    SKIES_STATE_VALUE(state, frames_per_tick);
    SKIES_STATE_VALUE(state, last_phase);
    SKIES_STATE_VALUE(state, last_logged_second);
    SKIES_STATE_VALUE(state, ceiling_written);
    SKIES_STATE_VALUE(state, ceiling_last);
    SKIES_STATE_VALUE(state, ceiling_game);
    SKIES_STATE_VALUE(state, rain_dark);
    SKIES_STATE_VALUE(state, star_level);
    SKIES_STATE_VALUE(state, rain_cover);
    SKIES_STATE_VALUE(state, last_daylight);
    SKIES_STATE_VALUE(state, last_height);
    SKIES_STATE_VALUE(state, last_active);
    SKIES_STATE_VALUE(state, moon_colours);
    SKIES_STATE_VALUE(state, moon_strength);
    SKIES_STATE_VALUE(state, moon_direction);
    SKIES_STATE_VALUE(state, moon_colour);
}
