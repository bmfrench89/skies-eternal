/*
 * Weather (--weather). Off by default; a port enhancement and a prototype (docs/weather.md).
 *
 * Looks only: storms, the lightning in them and the rain under them. Nothing here is read by the
 * game, no wind moves the ship, and nothing is drawn from the game's random chain, so battles come
 * as they would without it.
 *
 * The storms are drawn by the real clouds (src/features/graphics/real_clouds.cpp), which the
 * option turns on: skies_weather_sky gives them, once a tick, where the storms stand and where
 * lightning is, and their march makes the cloud there tall, dark and lit from inside, with curtains
 * of rain below it. Under a storm their composite darkens the scene, and lights what faces a strike.
 *
 * This file draws what is near, in the post pass after the clouds and the god rays
 * (src/features/graphics/cel_shade.cpp), as one instanced draw:
 * - the wet: ground that faces up (aurora's normal target) shines with the sky, and drops splash on it;
 * - the bolts: jagged ribbons from the cloud down to the cloud sea, behind the scenery (the depth)
 *   and the clouds (their `front` picture);
 * - the rain: streaks in three boxes round the camera, each larger than the last. A drop has a place
 *   in the world and falls through its box, coming round to the top again, so rain has depth, stands
 *   still as the camera turns, and slants as the ship sails into it. Where it is cold the drops are
 *   snowflakes: soft spots that sway as they fall, and what faces up is dusted white, not wet.
 *
 * With --fps every picture between ticks draws its own rain, at its own moment and from its own
 * camera (the clouds' picture's); lightning keeps its brightness for the whole of a tick.
 *
 * SKIES_WEATHER="name=value,..." overrides the constants (the tunables table).
 * SKIES_WEATHER_TRACE logs each tick's storm and strikes.
 */

#include <aurora/gfx.h>
#include <aurora/gfx.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>

#include "../graphics/cloud_walls.hpp"
#include "../graphics/look_pipelines.hpp"
#include "storm_schedule.h"
#include "weather.hpp"

#ifndef M_PI /* MSVC's cmath has it only with _USE_MATH_DEFINES */
#define M_PI 3.14159265358979323846
#endif

extern "C" {
#include "platform.h"
void skies_gx_end(void); /* src/sdk/gx_draw.c */
extern int main_mode;       /* 7: a battle */
extern unsigned char party_route[]; /* +0x04: the route's mode word (99: the world map; task_run_deferred_queue) */
extern int skies_far_land_there(void); /* far_land.c: the land beyond the game's cells is loaded */
extern unsigned char *player_actor; /* on the world map the ship (retail layout: its place at +0x38) */
extern unsigned int skies_mist_shade; /* src/game/include/look_hooks.h */
}

#define MODULE "skies::weather"

namespace {

bool enabled;

enum class Mode { Drift, Storm, Rain, Snow };
Mode mode;
int apart = STORMS_OFTEN; /* --storms: how rarely the storms adrift come */

struct Tunables {
    float level;       /* the storm everywhere, 0 to 1 (below 0: the mode's) */
    float at_x, at_z;  /* where the first storm stands on the world map (with radius above 0) */
    float radius;
    float go_x, go_z;  /* and how far it goes in a second, from when the world map came up */
    float bolt_at;     /* one bolt that many seconds after that (0: none), in place of a channel's turns */
    float bolt_x, bolt_z; /* where on the world map */
    float drift;       /* how fast the storms move, world units a second */
    float base, top;   /* a storm cloud's, as the clouds' slabs are given */
    float shafts;      /* the rain seen falling from far cloud */
    float every;       /* seconds between strikes, about; 0 for none */
    float bolts;       /* the share of strikes that leave the cloud */
    float flash;       /* how bright lightning is */
    float near, far;   /* how far off it strikes, as the slabs */
    float reach;       /* how far a strike lights the cloud, as the slabs */
    float rain;        /* how hard it rains in the middle of a storm */
    float drops;       /* streaks in each of the three boxes */
    float box, box_foot; /* the nearest box's half side: the world map's, and on foot */
    float fall;        /* how far a drop falls in a second, in boxes */
    float slant;       /* and how far sideways for each unit down */
    float streak;      /* seconds of fall a streak shows */
    float width;       /* its width, in boxes */
    float alpha;       /* how solid it is */
    float splash, wet;
    float sun;         /* how much the sun breaks through a storm on the world map (below 0: it comes and goes) */
    float snow;        /* how hard it snows, 0 to 1 (below 0: the mode's) */
    float snow_x, snow_z, snow_r; /* where on the world map (Glacia's way in), and how far out (0: everywhere, or GlaciaSnow for storms adrift) */
    float valua;       /* the lasting darkness over Valua, 0 to 1 */
    float valua_x, valua_z, valua_r; /* where it stands on the world map, and how far out it reaches */
    float rift;        /* the Dark Rift as a wall of black cloud along its whole course (cloud_walls.cpp), 0 to 1 */
    float rift_x, rift_z, rift_r; /* the middle of the ring with the ways in, and how far from the wall its darkness reaches */
    float eye_x, eye_y, eye_z, eye_r;     /* the ways into it, the game's swirls (cued_scripted_actor_task): the northern */
    float eye2_x, eye2_y, eye2_z, eye2_r; /* and the eastern */
    float heat;        /* the hot air over Nasr's desert, 0 to 1: it shimmers, and has gold dust in it */
    float heat_x, heat_z, heat_r; /* where on the world map (between Nasrad and the desert), and how far out it reaches */
    float leaves;      /* leaves on the wind over Ixa'taka, 0 to 1 */
    float leaves_x, leaves_z, leaves_r; /* where on the world map, and how far out */
    float twisters;    /* the ten tornadoes on the way to Ixa'taka as cloud, 0 to 1 (0: the game's own) */
    float sight;       /* how many times the game's 1,200 units one sees land from on the world map (1: as the game) */
    float land;        /* and how far with the land beyond the game's own cells (far_land.c), in units (0: without it) */
    float storm_land;  /* the same under a storm, where a handheld has the least time for it */
};
constexpr Tunables Default = {
    .level = -1.0f, .at_x = 0.0f, .at_z = 0.0f, .radius = 0.0f, .go_x = 0.0f, .go_z = 0.0f,
    .bolt_at = 0.0f, .bolt_x = 0.0f, .bolt_z = 0.0f, .drift = 14.0f,
    .base = 480.0f, .top = 3600.0f, .shafts = 1.0f,
    .every = 4.5f, .bolts = 0.5f, .flash = 1.0f, .near = 1500.0f, .far = 5200.0f, .reach = 1100.0f,
    .rain = 1.0f, .drops = 3500.0f, .box = 45.0f, .box_foot = 60.0f,
    .fall = 3.6f, .slant = 0.16f, .streak = 0.022f, .width = 0.0012f, .alpha = 0.24f,
    .splash = 1.0f, .wet = 1.0f, .sun = -1.0f,
    .snow = -1.0f, .snow_x = 2883.0f, .snow_z = -4967.0f, .snow_r = 0.0f,
    .valua = 1.0f, .valua_x = 0.0f, .valua_z = 5840.0f, .valua_r = 2000.0f,
    .rift = 1.0f, .rift_x = -4141.0f, .rift_z = -2868.0f, .rift_r = 1500.0f,
    .eye_x = -4050.0f, .eye_y = 0.0f, .eye_z = -2085.0f, .eye_r = 88.6f,
    .eye2_x = -3330.0f, .eye2_y = 0.0f, .eye2_z = -2850.0f, .eye2_r = 122.6f,
    .heat = 1.0f, .heat_x = -2600.0f, .heat_z = 2800.0f, .heat_r = 2600.0f,
    .leaves = 0.0f, .leaves_x = 5600.0f, .leaves_z = 1500.0f, .leaves_r = 3000.0f,
    .twisters = 1.0f,
    .sight = 2.0f, .land = 4700.0f, .storm_land = 4700.0f,
};
Tunables t = Default;

struct Tunable {
    const char *name;
    float Tunables::*field;
};
const Tunable tunables[] = {
    {"level", &Tunables::level},   {"at_x", &Tunables::at_x},         {"at_z", &Tunables::at_z},
    {"radius", &Tunables::radius}, {"drift", &Tunables::drift},       {"base", &Tunables::base},
    {"top", &Tunables::top},       {"shafts", &Tunables::shafts},     {"every", &Tunables::every},
    {"bolts", &Tunables::bolts},   {"flash", &Tunables::flash},       {"near", &Tunables::near},
    {"far", &Tunables::far},       {"reach", &Tunables::reach},       {"rain", &Tunables::rain},
    {"drops", &Tunables::drops},   {"box", &Tunables::box},           {"box_foot", &Tunables::box_foot},
    {"fall", &Tunables::fall},     {"slant", &Tunables::slant},       {"streak", &Tunables::streak},
    {"width", &Tunables::width},   {"alpha", &Tunables::alpha},       {"splash", &Tunables::splash},
    {"wet", &Tunables::wet},       {"go_x", &Tunables::go_x},         {"go_z", &Tunables::go_z},
    {"bolt_at", &Tunables::bolt_at}, {"bolt_x", &Tunables::bolt_x},   {"bolt_z", &Tunables::bolt_z},
    {"sun", &Tunables::sun},       {"snow", &Tunables::snow},         {"snow_x", &Tunables::snow_x},
    {"snow_z", &Tunables::snow_z}, {"snow_r", &Tunables::snow_r},
    {"valua", &Tunables::valua},   {"valua_x", &Tunables::valua_x},   {"valua_z", &Tunables::valua_z},
    {"valua_r", &Tunables::valua_r}, {"rift", &Tunables::rift},       {"rift_x", &Tunables::rift_x},
    {"rift_z", &Tunables::rift_z}, {"rift_r", &Tunables::rift_r},
    {"eye_x", &Tunables::eye_x},   {"eye_y", &Tunables::eye_y},       {"eye_z", &Tunables::eye_z},
    {"eye_r", &Tunables::eye_r},   {"eye2_x", &Tunables::eye2_x},     {"eye2_y", &Tunables::eye2_y},
    {"eye2_z", &Tunables::eye2_z}, {"eye2_r", &Tunables::eye2_r},
    {"heat", &Tunables::heat},     {"heat_x", &Tunables::heat_x},     {"heat_z", &Tunables::heat_z},
    {"heat_r", &Tunables::heat_r},
    {"leaves", &Tunables::leaves}, {"leaves_x", &Tunables::leaves_x}, {"leaves_z", &Tunables::leaves_z},
    {"leaves_r", &Tunables::leaves_r},
    {"twisters", &Tunables::twisters},
    {"sight", &Tunables::sight},   {"land", &Tunables::land},
    {"storm_land", &Tunables::storm_land},
};

/* The world map comes round at these (docs/functions/world-map.md). */
constexpr float WrapX = 16800.0f, WrapZ = 14400.0f;
constexpr int WorldMapRoute = 99;
constexpr float GameSight = 1200.0f, LoadedSight = 2350.0f; /* how far the game draws the map's things, and how far it could */
constexpr float GameFogEnd = 1280.0f; /* where the game's fog there is solid */
constexpr float SightTurn = 0.015f; /* the most the sight changes in a frame */
constexpr int Storms = 3, Strikes = 2;
constexpr float GlaciaSnow = 2600.0f; /* how far out it snows round Glacia's way in: hard to half of it, then ever less */
constexpr int BoltPieces = 60; /* ribbon pieces a strike has: as the shader's */

/* A strike under way: it keeps its place in the world while it lasts. */
struct Strike {
    long turn = -1; /* which of its channel's turns it is of */
    bool strikes;
    double start;
    float at[3];
    float seed, low;
    bool bolt;
};
struct Twister {
    float at[2];
    float now; /* how much of it there is */
};
constexpr int Twisters = 10;

float sun_storm; /* the storm before the sun: storm_now, or in a room the one outside; worked out anew each tick */

/* A save state has all of it: the tornadoes and their storm took six seconds to grow back after a load, and a battle's sky
 * is that of the map before it (Mac, 2026-12-27, a9edb595). */
#include "../savestate/kept_begin.h"
Strike strikes[Strikes];

/* This tick's, for the rain and the god rays. */
float storm_now, rain_now, flash_now;
float scenery_now[2]; /* skies_weather_scenery */
bool snowing; /* what falls is snow */
Twister twisters[Twisters]; /* objects 5100 to 5109 */
float ceiling_now[4]; /* the storm they hang from, as the shader's */
float leaves_now; /* leaves on the wind, where nothing falls */
float storm_outside; /* the last one outside a battle */
float snow_outside;
float sun_now; /* how much the sun breaks through, when it comes and goes by itself */
float land_now; /* how far off the map's things are drawn with the land beyond the game's own cells; 0 before it is there */
float sight_now; /* how many times as far as the game one sees over the world map; 0 off it */
float velocity[3]; /* the camera's, world units a second */
float last_camera[3];
unsigned last_frame = ~0u;
bool on_world_map;
double map_since = -1.0; /* when the world map came up, by the weather's clock; below 0 off it */
#include "../savestate/kept_end.h"

float nearest(float d, float wrap) { return wrap > 0.0f ? d - wrap * std::round(d / wrap) : d; }

/* The world's horizontal axes for an up axis, as the shader's horizontal(). */
void horizontal_axes(const float up[3], int &a, int &b) {
    a = std::fabs(up[1]) > 0.5f || std::fabs(up[2]) > 0.5f ? 0 : 1;
    b = std::fabs(up[1]) > 0.5f ? 2 : std::fabs(up[2]) > 0.5f ? 1 : 2;
}

/* How bright a strike is `age` seconds in: a flash, at most one more a moment later, and a short
 * glow. Two in a second at most, so that the picture doesn't flicker. */
float brightness(const Strike &strike, float age) {
    if (age < 0.0f || age > 1.4f) {
        return 0.0f;
    }
    const float second = 0.16f + 0.14f * chance(unsigned(strike.turn), 7, 1);
    float sum = std::exp(-age / 0.09f) + 0.16f * std::exp(-age / 0.40f);
    if (age >= second) {
        sum += 0.75f * std::exp(-(age - second) / 0.12f);
    }
    return std::min(sum, 1.0f) * (1.0f - smoothly(1.0f, 1.4f, age));
}

} // namespace

/* The tornadoes and the storm they hang from, for the shader. They come with their map cells, two cells off, and grow then
 * over some seconds. Returns how much of that storm is over the camera. */
static float twist(const WeatherPlace &place, const float here[2], float out[WeatherFloats]) {
    constexpr float Grows = 1.0f / 180.0f, Follows = 0.02f, Beyond = 1000.0f;
    constexpr float Wide = 200.0f, Widest = 384.0f; /* 5105 is twice the others */
    float at[Twisters][2];
    int there[Twisters] = {};
    float middle[2] = {}, reach = 0.0f, most = 0.0f, count = 0.0f;

    if (!place.world_map) {
        if (!place.battle) {
            std::fill(std::begin(twisters), std::end(twisters), Twister{});
            ceiling_now[3] = 0.0f;
        }
        return 0.0f;
    }
    if (t.twisters > 0.0f) {
        skies_far_land_twisters(at, there);
    }
    for (int k = 0; k < Twisters; k++) {
        Twister &of = twisters[k];
        if (there[k]) {
            memcpy(of.at, at[k], sizeof(of.at));
        }
        of.now = std::clamp(of.now + (there[k] ? Grows : -Grows), 0.0f, 1.0f);
        if (of.now > 0.0f) {
            middle[0] += here[0] + nearest(of.at[0] - here[0], WrapX);
            middle[1] += here[1] + nearest(of.at[1] - here[1], WrapZ);
            most = std::max(most, of.now);
            count += 1.0f;
        }
    }
    if (count == 0.0f) {
        ceiling_now[3] = 0.0f;
        return 0.0f;
    }
    middle[0] /= count;
    middle[1] /= count;
    for (int k = 0; k < Twisters; k++) {
        const Twister &of = twisters[k];
        if (of.now > 0.0f) {
            float *to = &out[60 + k * 4];
            to[0] = here[0] + nearest(of.at[0] - here[0], WrapX);
            to[1] = here[1] + nearest(of.at[1] - here[1], WrapZ);
            to[2] = k == 5 ? Widest : Wide;
            to[3] = of.now * std::min(t.twisters, 1.0f);
            reach = std::max(reach, float(std::hypot(to[0] - middle[0], to[1] - middle[1])) + Beyond);
        }
    }
    const float follow = ceiling_now[3] > 0.0f ? Follows : 1.0f;
    ceiling_now[0] = here[0] + nearest(ceiling_now[0] + follow * nearest(middle[0] - ceiling_now[0], WrapX) - here[0], WrapX);
    ceiling_now[1] = here[1] + nearest(ceiling_now[1] + follow * nearest(middle[1] - ceiling_now[1], WrapZ) - here[1], WrapZ);
    ceiling_now[2] += follow * (reach - ceiling_now[2]);
    ceiling_now[3] = most * std::min(t.twisters, 1.0f);
    memcpy(&out[100], ceiling_now, sizeof(ceiling_now));
    const float away = std::hypot(ceiling_now[0] - here[0], ceiling_now[1] - here[1]) / ceiling_now[2];
    return ceiling_now[3] * (1.0f - smoothly(0.6f, 1.0f, away));
}

/*
 * skies_weather_sky (port; from skies_real_clouds_scene, once a tick).
 * Game: none.
 * In: where the clouds are drawn from.
 * Out: the clouds' weather uniforms (Params from `weather` on, real_clouds.cpp).
 * Side effects: sets this tick's storm, rain, flash and camera velocity, for the rain and the god rays. In a battle there is
 *   no weather (skies_weather_here): all of Out is 0, as with --weather off.
 * Confirmed: see docs/weather.md, "Where it stands".
 */
void skies_weather_sky(const WeatherPlace &place, float out[WeatherFloats]) {
    std::fill(out, out + WeatherFloats, 0.0f);
    if (!enabled) {
        return;
    }
    if (!skies_weather_here()) {
        skies_weather_calm(); /* the storms outside are kept as they were for when it is over */
        return;
    }
    const unsigned frame = skies_vi_frames();
    const double now = double(frame) / 60.0;
    int a, b;
    horizontal_axes(place.up, a, b);
    const float here[2] = {place.camera[a], place.camera[b]};
    const float wrap[2] = {place.world_map ? WrapX : 0.0f, place.world_map ? WrapZ : 0.0f};
    on_world_map = place.world_map;
    if (!place.world_map) {
        map_since = -1.0;
    } else if (map_since < 0.0) {
        map_since = now;
    }

    /* The camera's velocity, which slants the rain; none across a cut, a pause or the map's edge. */
    const float seconds = float(frame - last_frame) / 60.0f;
    const bool paired = last_frame != ~0u && frame > last_frame && frame - last_frame <= 4;
    float speed = 0.0f;
    for (int i = 0; i < 3; i++) {
        velocity[i] = paired ? (place.camera[i] - last_camera[i]) / seconds : 0.0f;
        speed += velocity[i] * velocity[i];
        last_camera[i] = place.camera[i];
    }
    const float most = 1.2f * t.fall * (place.world_map ? t.box : t.box_foot);
    speed = std::sqrt(speed);
    if (speed > 8.0f * most) {
        std::fill(velocity, velocity + 3, 0.0f);
    } else if (speed > most) {
        for (float &v : velocity) {
            v *= most / speed;
        }
    }
    last_frame = frame;

    /* The storm everywhere: all of it for `storm`, a wet grey sky for `rain`. Adrift it is only where
     * the storms stand on the world map, and elsewhere comes and goes over minutes. */
    float everywhere = mode == Mode::Storm ? 1.0f : mode == Mode::Rain ? 0.62f : 0.0f;
    /* Adrift, it snows round Glacia. */
    const bool glacia = mode == Mode::Drift && t.snow < 0.0f;
    const float snow_r = glacia && t.snow_r <= 0.0f ? GlaciaSnow : t.snow_r;
    float snow = t.snow >= 0.0f ? std::min(t.snow, 1.0f) : glacia || mode == Mode::Snow ? 1.0f : 0.0f;
    if (mode == Mode::Drift && !place.world_map) {
        everywhere = shower_on_foot(now, apart);
    }
    if (t.level >= 0.0f) {
        everywhere = std::min(t.level, 1.0f);
    }
    const float from_snow = std::hypot(nearest(t.snow_x - here[0], WrapX), nearest(t.snow_z - here[1], WrapZ));
    if (snow_r > 0.0f) { /* only round that place, thinning out from half way */
        snow *= place.world_map ? 1.0f - smoothly(0.5f, 1.0f, from_snow / snow_r) : 0.0f;
    }
    if (place.battle) {
        everywhere = storm_outside;
        snow = snow_outside;
    } else {
        snow_outside = snow;
    }
    everywhere = std::max(everywhere, 0.45f * snow); /* it falls from a closed grey sky */
    if (!place.indoors) {
        out[52] = snow;
        out[53] = place.world_map ? 0.0f : 1.0f; /* on the world map the pattern would slide over the islands */
        out[54] = 0.32f * t.box * place.unit; /* (SnowBox, real_clouds.cpp, is one over the 0.32) */
        out[55] = std::min(snow * t.wet, 1.0f);
    }
    if (place.world_map && t.heat > 0.0f && t.heat_r > 0.0f) { /* all of it to half way out; none under a closed sky */
        const float from = std::hypot(nearest(t.heat_x - here[0], WrapX), nearest(t.heat_z - here[1], WrapZ));
        out[56] = std::min(t.heat, 1.0f) * (1.0f - smoothly(0.5f, 1.0f, from / t.heat_r)) *
                  (1.0f - smoothly(0.1f, 0.6f, everywhere));
        out[57] = nearest(t.heat_x, WrapX); /* where the storm over the Dark Rift keeps off */
        out[58] = nearest(t.heat_z, WrapZ);
        out[59] = t.heat_r;
    }
    float (*storms)[4] = reinterpret_cast<float (*)[4]>(&out[8]);
    bool quiet[Storms] = {}; /* a light one has no lightning */
    if (place.world_map && t.radius > 0.0f) {
        const float gone = float(now - map_since);
        storms[0][0] = nearest(t.at_x + t.go_x * gone, WrapX);
        storms[0][1] = nearest(t.at_z + t.go_z * gone, WrapZ);
        storms[0][2] = t.radius;
        storms[0][3] = 1.0f;
    } else if (place.world_map && mode == Mode::Drift) {
        for (int i = 0; i < Storms; i++) {
            const double heading = 2.0 * M_PI * chance(i, 3, 5), moved = now * t.drift;
            storms[i][0] = nearest(float(std::fmod(chance(i, 1, 5) * WrapX + moved * std::cos(heading), WrapX)), WrapX);
            storms[i][1] = nearest(float(std::fmod(chance(i, 2, 5) * WrapZ + moved * std::sin(heading), WrapZ)), WrapZ);
            storms[i][2] = 2700.0f + 1300.0f * chance(i, 4, 5);
            float force;
            const float there = storm_adrift(now, apart, unsigned(i), unsigned(Storms), &force);
            storms[i][3] = there * (0.7f + 0.3f * force) * (0.8f + 0.2f * float(std::sin(now / 37.0 + i * 2.1)));
            quiet[i] = force < 0.2f;
            if (t.heat > 0.0f && t.heat_r > 0.0f) { /* it never rains on Nasr: a storm thins out before it gets there */
                const float edge = std::hypot(nearest(t.heat_x - storms[i][0], WrapX), nearest(t.heat_z - storms[i][1], WrapZ)) - storms[i][2];
                storms[i][3] *= 1.0f - std::min(t.heat, 1.0f) * (1.0f - smoothly(-600.0f, 1200.0f, edge));
            }
        }
    }
    float open_sky = 1.0f;
    const bool rift = place.world_map && t.rift > 0.0f && t.rift_r > 0.0f;
    if (rift) {
        /* The storms that drift give way to the Dark Rift (Valua's does not), so its sky keeps the
         * game's own colours: violet, rust, black. */
        const float away = skies_dark_wall_distance(here[0], here[1]);
        const float leave = 1.0f - std::min(t.rift, 1.0f) * (1.0f - smoothly(900.0f, 2400.0f, away));
        for (int i = 0; i < Storms; i++) {
            storms[i][3] *= leave;
        }
        everywhere *= leave;
        open_sky = leave;
        out[56] *= smoothly(700.0f, 2000.0f, away); /* Nasr's hot air ends before it */
    }
    float dark = 0.0f; /* how deep in the darkness over Valua, as the shader's dark_at */
    if (place.world_map && t.valua > 0.0f && t.valua_r > 0.0f) {
        /* Glacia is only 4,600 off over the map's edge, and the storm stood black behind its ice (Mac, 2026-12-26,
         * 6ea7d62f): it is gone from the sky by where the snow begins, but for one who comes from Valua, whom it leaves
         * in the first of the snow. */
        const float away = std::hypot(nearest(t.valua_x - here[0], WrapX), nearest(t.valua_z - here[1], WrapZ)) / t.valua_r;
        const float seen = snow_r <= 0.0f ? 1.0f : std::max(smoothly(1.0f, 1.3f, from_snow / snow_r),
                                                           (1.0f - smoothly(1.0f, 1.4f, away)) * (1.0f - smoothly(0.0f, 0.6f, snow)));
        const float at[4] = {nearest(t.valua_x, WrapX), nearest(t.valua_z, WrapZ), t.valua_r, std::min(t.valua, 1.0f) * seen};
        quiet[Storms - 1] = false;
        memcpy(storms[Storms - 1], at, sizeof(at)); /* it never lifts, so it takes the last storm's place */
        memcpy(&out[36], at, sizeof(at));
        dark = at[3] * (1.0f - smoothly(0.45f, 1.05f, away));
    }
    if (rift) {
        /* In the snow round Glacia it is not there at all until the ship is close to it, and costs nothing: hidden by the shader's
         * snowed_in alone it still cost all it does (a march of 47 ms, 15.5 without a rift: Mac, 2560x1440, db6220d8). The root
         * spreads it over the first 700 units of the snow, some 4 s of flight: by the snow itself, which starts slowly, it went in 1.4 s. */
        const float hidden = snow > 0.0f ? smoothly(0.0f, 0.75f, std::sqrt(snow)) * smoothly(500.0f, 900.0f, skies_dark_wall_distance(here[0], here[1])) : 0.0f;
        const float at[4] = {nearest(t.rift_x, WrapX), nearest(t.rift_z, WrapZ), t.rift_r, std::min(t.rift, 1.0f) * (1.0f - hidden)};
        const float eyes[2][4] = {{t.eye_x, t.eye_y, t.eye_z, t.eye_r}, {t.eye2_x, t.eye2_y, t.eye2_z, t.eye2_r}};
        memcpy(&out[40], at, sizeof(at));
        for (int i = 0; i < 2; i++) { /* the image nearest the camera, as the game draws its swirl */
            float *eye = &out[44 + i * 4];
            memcpy(eye, eyes[i], sizeof(eyes[i]));
            eye[a] = here[0] + nearest(eye[a] - here[0], WrapX);
            eye[b] = here[1] + nearest(eye[b] - here[1], WrapZ);
        }
    }
    float storm = everywhere;
    int nearest_storm = -1;
    float nearest_edge = 1e30f;
    for (int i = 0; i < Storms; i++) {
        if (storms[i][3] <= 0.0f) {
            continue;
        }
        const float away = std::hypot(nearest(storms[i][0] - here[0], wrap[0]), nearest(storms[i][1] - here[1], wrap[1]));
        storm = std::max(storm, storms[i][3] * (1.0f - smoothly(0.6f, 1.0f, away / storms[i][2])));
        if (away - storms[i][2] < nearest_edge) {
            nearest_edge = away - storms[i][2];
            nearest_storm = i;
        }
    }
    const float twisting = twist(place, here, out);
    storm = std::max(storm, twisting);
    open_sky *= 1.0f - twisting;
    /* The sun breaks through for some of every five minutes; not in Valua's darkness, by the Dark Rift, over the tornadoes or in the snow.
     * A handheld has no time for it. */
    sun_now = !place.world_map || skies_handheld() ? 0.0f
                  : smoothly(0.35f, 0.85f, 0.5f + 0.5f * float(std::sin(now * 2.0 * M_PI / 300.0))) * (1.0f - dark) * open_sky *
                        (1.0f - std::min(2.0f * snow, 1.0f));
    if (!place.battle) {
        storm_outside = storm;
    }
    const float outside = storm;
    storm = place.indoors && !place.roofed ? 0.0f : storm * (1.0f - place.shelter);
    storm_now = storm;
    sun_storm = place.roofed || place.shelter > 0.0f ? outside : storm;
    scenery_now[0] = storm * (1.0f - 0.8f * dark) * (1.0f - 0.9f * out[52]); /* as in_weather, real_clouds.cpp */
    scenery_now[1] = dark;
    skies_mist_shade = unsigned(256.0f * (1.0f - 0.6f * storm)); /* drawn after the clouds' pass, which darkens the rest */
    rain_now = t.rain * smoothly(0.3f, 0.95f, storm) * (1.0f - 0.55f * dark); /* it lives by its lightning */
    /* The storm's rain, where there is one, falls as snow too. What falls is one or the other, so on the way into the snow
     * the rain gives over first and then the snow begins: turned at once, a downpour was thick snow within ten ticks (6ea7d62f). */
    constexpr float Turn = 0.12f; /* (in_weather, real_clouds.cpp, has it and the 0.5 too) */
    snowing = snow > Turn;
    if (snowing) {
        rain_now = place.indoors ? 0.0f : std::max(rain_now, snow) * smoothly(Turn, 0.5f, snow);
    } else {
        rain_now *= 1.0f - snow / Turn;
    }
    leaves_now = 0.0f;
    if (place.world_map && !snowing && t.leaves > 0.0f && t.leaves_r > 0.0f) { /* rain beats them down */
        const float from = std::hypot(nearest(t.leaves_x - here[0], WrapX), nearest(t.leaves_z - here[1], WrapZ));
        leaves_now = std::min(t.leaves, 1.0f) * (1.0f - smoothly(0.55f, 1.0f, from / t.leaves_r)) *
                     std::max(1.0f - rain_now / Turn, 0.0f);
    }

    /* Lightning. Two channels take turns of their own lengths; a turn strikes or not. */
    const float height = place.camera[0] * place.up[0] + place.camera[1] * place.up[1] + place.camera[2] * place.up[2];
    const bool stormy = everywhere > 0.8f || (nearest_storm >= 0 && nearest_edge < 9000.0f && !quiet[nearest_storm]);
    flash_now = 0.0f;
    for (int k = 0; k < Strikes; k++) {
        Strike &strike = strikes[k];
        const double length = std::max(2.0, double(t.every) * (k == 0 ? 1.4 : 2.3));
        const bool placed = k == 0 && place.world_map && t.bolt_at > 0.0f; /* SKIES_WEATHER's own bolt */
        const long turn = placed ? -2 : long(now / length);
        if (turn != strike.turn) {
            strike.turn = turn;
            const auto roll = [&](unsigned what) { return chance(unsigned(turn), unsigned(k), what); };
            strike.strikes = t.every > 0.0f && stormy && roll(11) < 0.85f;
            strike.start = turn * length + roll(12) * (length - 1.5);
            strike.seed = roll(13) * 97.0f;
            strike.bolt = roll(14) < t.bolts;
            float to[2];
            if (placed) {
                strike.strikes = strike.bolt = true;
                to[0] = nearest(t.bolt_x - here[0], wrap[0]);
                to[1] = nearest(t.bolt_z - here[1], wrap[1]);
            } else if (everywhere > 0.8f || nearest_storm < 0) {
                /* Somewhere the camera is likely to see it: within 50 degrees of ahead. */
                const float ahead = std::atan2(place.ahead[b], place.ahead[a]);
                const float angle = ahead + (roll(15) - 0.5f) * 1.75f;
                const float away = (t.near + (t.far - t.near) * roll(16)) * place.unit;
                to[0] = std::cos(angle) * away;
                to[1] = std::sin(angle) * away;
            } else {
                const float *of = storms[nearest_storm];
                const float angle = roll(15) * 2.0f * float(M_PI), away = 0.7f * of[2] * std::sqrt(roll(16));
                to[0] = nearest(of[0] - here[0], wrap[0]) + std::cos(angle) * away;
                to[1] = nearest(of[1] - here[1], wrap[1]) + std::sin(angle) * away;
            }
            const float up = place.base + (t.base + (t.top - t.base) * (0.08f + 0.22f * roll(17))) * place.unit;
            for (int i = 0; i < 3; i++) {
                strike.at[i] = place.up[i] * up;
            }
            strike.at[a] += here[0] + to[0];
            strike.at[b] += here[1] + to[1];
            strike.low = place.deck_top - 120.0f * place.unit;
        }
        if (placed) {
            strike.start = map_since + t.bolt_at;
        }
        const float lit = strike.strikes ? t.flash * brightness(strike, float(now - strike.start)) : 0.0f;
        float *to = &out[20 + k * 8];
        memcpy(to, strike.at, sizeof(strike.at));
        to[3] = lit > 0.004f ? lit : 0.0f;
        to[4] = strike.seed;
        to[5] = strike.low;
        to[6] = strike.bolt ? 1.0f : 0.0f;
        to[7] = t.reach * place.unit;
        const float away = std::hypot(strike.at[a] - here[0], strike.at[b] - here[1]);
        flash_now += to[3] * std::exp(-away / (3.0f * t.reach * place.unit));
    }
    out[0] = sun_storm; /* the sky in the windows is the storm's */
    out[1] = 1.0f + place.shelter;
    out[2] = everywhere;
    out[3] = t.shafts * (mode == Mode::Rain ? 0.6f : 1.0f) * (1.0f - snow);
    out[4] = wrap[0];
    out[5] = wrap[1];
    out[6] = place.base + t.base * place.unit;
    out[7] = place.base + t.top * place.unit;
    static const bool trace = getenv("SKIES_WEATHER_TRACE") != nullptr;
    if (trace) {
        skies_log(SKIES_LOG_INFO, MODULE, "trace %u: at (%.0f, %.0f) height %.0f storm %.2f rain %.2f moving %.0f a second, strikes %.2f %.2f",
                  frame, here[0], here[1], height, storm_now, rain_now, speed, out[23], out[31]);
    }
}

namespace {

constexpr uint32_t RainSize = 128;

struct Payload {
    uint32_t slot;
    aurora::gfx::Range clouds, rain;
    uint32_t drops; /* in all three boxes */
    uint16_t bolts; /* whether a strike has one now */
    uint16_t falls; /* what falls: 0 rain, 1 snow, 2 leaves, 3 nothing */
    float width, height;
};
constexpr uint32_t Slots = 16; /* as the clouds' */
std::mutex slot_mutex;
struct Views {
    wgpu::TextureView depth, normal;
};
Views slot_views[Slots];
uint32_t next_slot;
aurora::gfx::DrawTypeId draw_type;

wgpu::BindGroupLayout bind_layout;
wgpu::ShaderModule modules[4]; /* by Sort, the shader's */

const char *const Shader = R"(
struct Rain {
    level: vec4f,     // how hard it rains, drops in a box, the nearest box's half side (world units), the lightning's light
    fall: vec4f,      // a drop's velocity (world units a second), the seconds of it a streak shows
    moving: vec4f,    // the camera's velocity, 1 on the world map
    drift: array<vec4f, 3>, // how far each box's drops have fallen (within the box)
    look: vec4f,      // splashes, wet, a streak's width (world units), how solid it is
    time: vec4f,      // seconds, frame lines / 1080, whether it is snow (1) or leaves (2)
};
@group(0) @binding(0) var depth_tex: texture_2d<f32>;
@group(0) @binding(1) var normal_tex: texture_2d<f32>;
@group(0) @binding(2) var<uniform> p: Params;
@group(0) @binding(3) var<storage, read> st: State;
@group(0) @binding(4) var<uniform> r: Rain;
@group(0) @binding(5) var front_tex: texture_2d<f32>;

const BoltPieces = 60;
const Wet = 0u;
const Bolt = 1u;
const Drop = 2u;
const Flake = 3u;
const Leaf = 4u;

// Sort is a constant (make_shared): what a pixel does for the wet, a bolt or a drop of rain is a shader of its own each, and Every has
// all of it, for snow and leaves. As one shader the rain paid for all five (docs/weather.md, 2026-12-30).
const Every = 3u;
fn kind_of(k: u32) -> u32 {
    if (Sort != Every) {
        return Sort;
    }
    return k;
}
fn falling() -> f32 {
    if (Sort != Every) {
        return 0.0; // rain
    }
    return r.time.z;
}

struct Out {
    @builtin(position) pos: vec4f,
    @location(0) across: vec2f,                 // along the ribbon 0 to 1, across it -1 to 1
    @location(1) light: vec4f,                  // colour, how solid
    @location(2) @interpolate(flat) kind: vec2u, // what is drawn, which strike
    @location(3) @interpolate(flat) away: f32,   // how far a drop is (view units)
};

fn hash3(q: vec3u) -> vec3f {
    var v = q * 1664525u + 1013904223u;
    v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
    v ^= v >> vec3u(16u);
    v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
    return vec3f(v) * (1.0 / 4294967295.0);
}

fn to_view(w: vec3f) -> vec3f {
    let d = w - p.cam.xyz;
    return p.row0.w * vec3f(dot(p.row0.xyz, d), dot(p.row1.xyz, d), dot(p.row2.xyz, d));
}

// A view-space point on the screen (-1 to 1), as view_ray has it the other way.
fn to_screen(v: vec3f) -> vec2f {
    return vec2f(v.x * p.proj.x + v.z * p.proj.z, v.y * p.proj.y + v.z * p.proj.w) / max(-v.z, 1e-4);
}

// The depth of what is `vd` view units off, as the picture's has it (view_distance_of the other way round). The wet and the drops are
// drawn at theirs, and the depth test leaves out what they don't touch before this shader runs (make_drawing).
fn depth_at(vd: f32) -> f32 {
    let g = 1.0 - p.depth.x + p.depth.y / max(vd, 1e-3);
    return clamp(select(g, 1.0 - g, p.depth.z > 0.5), 0.0, 1.0);
}

const WetEnds = 11.0; // in boxes: nothing farther looks wet

// One corner of a ribbon between two view-space points, joined without a gap or an overlap to the
// pieces before and after it (from `before`, to `after`). `half`: pixels to each side.
fn joined(before: vec3f, a: vec3f, b: vec3f, after: vec3f, corner: vec2f, half: f32) -> vec4f {
    let scale = p.size.xy * 0.5;
    let s0 = to_screen(before) * scale;
    let s1 = to_screen(a) * scale;
    let s2 = to_screen(b) * scale;
    let s3 = to_screen(after) * scale;
    let own = normalize(s2 - s1 + vec2f(1e-4, 0.0));
    let next = select(normalize(s3 - s2 + vec2f(1e-4, 0.0)), normalize(s1 - s0 + vec2f(1e-4, 0.0)), corner.x < 0.5);
    let bend = normalize(own + next + vec2f(1e-4, 0.0));
    let side = vec2f(-bend.y, bend.x);
    let wide = half / max(dot(bend, own), 0.85);
    return vec4f((select(s2, s1, corner.x < 0.5) + side * corner.y * wide) / scale, 0.5, 1.0);
}

// One corner of a ribbon between two view-space points, `half` pixels to each side.
fn ribbon(a: vec3f, b: vec3f, corner: vec2f, half: f32) -> vec4f {
    let sa = to_screen(a) * p.size.xy * 0.5;
    let sb = to_screen(b) * p.size.xy * 0.5;
    var along = sb - sa;
    along = select(vec2f(0.0, 1.0), along / max(length(along), 1e-4), length(along) > 1e-3);
    let side = vec2f(-along.y, along.x);
    let at = mix(sa, sb, corner.x) + side * corner.y * half + along * (corner.x * 2.0 - 1.0) * 0.5;
    return vec4f(at / (p.size.xy * 0.5), 0.5, 1.0);
}

// Where a bolt's path is, `u` of the way down. Each octave bends it by half as much.
fn wander(u: f32, seed: f32) -> vec2f {
    var sum = vec2f(0.0);
    var size = 1.0;
    var count = 2.0;
    for (var i = 0u; i < 4u; i++) {
        let x = u * count;
        let k = u32(floor(x));
        let s = u32(seed * 31.0) + i * 101u;
        let h = mix(hash3(vec3u(k, s, 5u)).xy, hash3(vec3u(k + 1u, s, 5u)).xy, fract(x)) - 0.5;
        sum += h * size;
        size *= 0.5;
        count *= 2.3;
    }
    return sum;
}

fn bolt_path(k: u32, u: f32, seed: f32) -> vec3f {
    let s = p.strikes[k];
    let up = p.up.xyz;
    let drop = dot(s.at.xyz, up) - s.form.y;
    let right = p.row0.xyz;
    let deep = cross(up, right);
    let off = wander(u, seed) - wander(0.0, seed);
    return s.at.xyz - up * drop * u + (right * off.x + deep * off.y) * drop * 0.26;
}

fn storm_light() -> vec3f {
    return max(storm_sky(), 0.25) * vec3f(0.66, 0.74, 0.84) + Lightning * r.level.w * 0.9;
}

fn snow_light() -> vec3f {
    return max(storm_sky(), 0.70) * vec3f(1.30, 1.36, 1.44) + Lightning * r.level.w * 0.6;
}

// A leaf's own colour: most are green, some yellow, a few red-brown.
fn leaf_colour(own: vec3f) -> vec3f {
    let green = mix(vec3f(0.17, 0.33, 0.07), vec3f(0.42, 0.55, 0.12), own.y);
    return mix(mix(green, vec3f(0.80, 0.62, 0.16), smoothstep(0.62, 0.72, own.x)), vec3f(0.52, 0.22, 0.08), smoothstep(0.90, 0.93, own.x));
}

@vertex
fn vs(@builtin(vertex_index) index: u32, @builtin(instance_index) instance: u32) -> Out {
    var out: Out;
    let nowhere = vec4f(0.0, 0.0, 2.0, 1.0);
    var corners = array<vec2f, 6>(vec2f(0.0, -1.0), vec2f(1.0, -1.0), vec2f(0.0, 1.0),
                                  vec2f(0.0, 1.0), vec2f(1.0, -1.0), vec2f(1.0, 1.0));
    let corner = corners[index];
    out.across = corner;
    out.light = vec4f(0.0);
    out.away = 0.0;
    if (Sort == Wet || (Sort == Every && instance == 0u)) {
        out.kind = vec2u(Wet, 0u);
        out.pos = vec4f(corner.x * 2.0 - 1.0, corner.y, 0.5, 1.0);
        if (Sort == Wet) {
            out.pos.z = depth_at(WetEnds * r.level.z * p.row0.w);
        }
        return out;
    }
    let bolt_count = u32(2 * BoltPieces);
    if (Sort == Bolt || (Sort == Every && instance <= bolt_count)) {
        let k = (instance - 1u) / u32(BoltPieces);
        let piece = (instance - 1u) % u32(BoltPieces);
        let s = p.strikes[k];
        out.kind = vec2u(Bolt, k);
        out.pos = nowhere;
        if (s.at.w <= 0.0 || s.form.z < 0.5) {
            return out;
        }
        // The piece's ends, and the path's points before and after them.
        var q: array<vec3f, 4>;
        var strength = 1.0;
        var half = 26.0;
        if (piece < 36u) {
            for (var i = 0; i < 4; i++) {
                q[i] = bolt_path(k, f32(i32(piece) + i - 1) / 36.0, s.form.x);
            }
            // It thins out toward its foot, and is lost in the cloud sea.
            let u = (f32(piece) + corner.x) / 36.0;
            strength = 1.0 - smoothstep(0.86, 1.0, u);
            half *= 1.0 - 0.45 * u;
        } else {
            // Three branches of 8 pieces, each leaving the trunk and dying out in the air.
            let branch = (piece - 36u) / 8u;
            let i = f32((piece - 36u) % 8u);
            let h = hash3(vec3u(branch, u32(s.form.x * 13.0), 9u));
            let from_u = 0.15 + 0.55 * h.x;
            let long = 0.14 + 0.2 * h.y;
            let seed = s.form.x + 7.0 + f32(branch) * 3.0;
            let root = bolt_path(k, from_u, s.form.x);
            let own = bolt_path(k, from_u, seed);
            // Away from the way the trunk goes on, so that they don't cross.
            let on = dot(bolt_path(k, min(from_u + 0.2, 1.0), s.form.x) - root, p.row0.xyz);
            let lean = p.row0.xyz * (select(-1.0, 1.0, on < 0.0) * long * (dot(s.at.xyz, p.up.xyz) - s.form.y) * 0.8);
            for (var n = 0; n < 4; n++) {
                let v = (i + f32(n) - 1.0) / 8.0;
                q[n] = root + bolt_path(k, from_u + long * v, seed) - own + lean * v;
            }
            // Thinner than the trunk, not dimmer: only its last part fades.
            let v = (i + corner.x) / 8.0;
            half *= 0.5 * (1.0 - 0.6 * v);
            strength = 0.9 * (1.0 - smoothstep(0.45, 1.0, v));
        }
        for (var i = 0; i < 4; i++) {
            q[i] = to_view(q[i]);
            if (q[i].z > -1.0) {
                return out;
            }
        }
        out.pos = joined(q[0], q[1], q[2], q[3], corner, half * r.time.y);
        out.light = vec4f(Lightning, strength * min(s.at.w * 1.5, 1.0));
        return out;
    }
    let i = instance - 1u - bolt_count;
    let layer = i % 3u;
    var sizes = array<f32, 3>(1.0, 2.2, 4.8);
    let box = r.level.z * sizes[layer];
    let ahead = to_world(vec3f(0.0, 0.0, -1.0));
    let centre = p.cam.xyz + ahead * box * 0.8;
    let q = hash3(vec3u(i, 17u, layer)) * 2.0 * box + r.drift[layer].xyz;
    var head = centre + fract((q - centre) / (2.0 * box)) * 2.0 * box - box;
    if (falling() > 1.5) {
        // A leaf rides the wind in loops and tumbles about its own length: a flat thing, seen from any side.
        let own = hash3(vec3u(i, 59u, layer));
        let two = hash3(vec3u(i, 83u, layer));
        let right = p.row0.xyz;
        let deep = cross(p.up.xyz, right);
        let beat = r.time.x * (0.5 + 0.9 * own.z) + own.y * 6.283;
        head += (right * sin(beat) + p.up.xyz * 0.55 * sin(beat * 1.7 + 1.0) + deep * cos(beat)) * box * 0.07;
        let turn = r.time.x * (1.6 + 3.2 * two.x) + two.y * 6.283;
        let round = r.time.x * (0.6 + 1.1 * two.z) + own.x * 40.0;
        let long = normalize(right * cos(round) + deep * sin(round) + p.up.xyz * 0.6 * sin(turn * 0.43));
        let flat_side = normalize(cross(long, p.up.xyz));
        let broad = flat_side * cos(turn) + cross(flat_side, long) * sin(turn);
        let size = r.level.z * pow(sizes[layer], 0.7) * (0.0050 + 0.0045 * two.x);
        out.across = vec2f(corner.x * 2.0 - 1.0, corner.y);
        let v = to_view(head + (long * out.across.x + broad * out.across.y * 0.5) * size);
        let middle = to_view(head);
        out.kind = vec2u(Leaf, 0u);
        out.pos = nowhere;
        if (min(-v.z, -middle.z) < 0.06 * r.level.z * p.row0.w) {
            return out;
        }
        let far = -middle.z / p.row0.w / box;
        out.pos = vec4f(to_screen(v), 0.5, 1.0);
        out.away = -v.z;
        // The side turned to the sky is bright, and light comes through it from behind.
        let facing = abs(dot(cross(long, broad), p.up.xyz));
        let light = clamp(storm_sky(), 0.18, 1.1) * (0.55 + 0.75 * facing);
        let pixels = size * p.row0.w * p.proj.y / -middle.z * p.size.y * 0.5 / r.time.y;
        out.light = vec4f(leaf_colour(own) * light * 1.2, r.level.x * smoothstep(1.8, 1.2, far) * smoothstep(0.06, 0.16, far) *
                                                    smoothstep(0.6, 1.8, pixels) * (1.0 - smoothstep(60.0, 130.0, pixels)));
        return out;
    }
    if (falling() > 0.5) {
        // A flake sways as it falls, each at its own pace, and is a soft round spot.
        let own = hash3(vec3u(i, 41u, layer));
        let beat = r.time.x * (0.7 + 1.1 * own.x) + own.y * 6.283;
        head += (p.row0.xyz * sin(beat) + cross(p.up.xyz, p.row0.xyz) * cos(beat * 0.8)) * box * 0.05 * (0.4 + own.z);
        let v = to_view(head);
        out.kind = vec2u(Flake, 0u);
        out.pos = nowhere;
        if (v.z > -0.03 * r.level.z * p.row0.w) {
            return out;
        }
        let far = -v.z / p.row0.w / box;
        let wide = r.level.z * sizes[layer] * (0.0016 + 0.0050 * own.x * own.x * own.x) * p.row0.w * p.proj.y / -v.z * p.size.y * 0.5;
        let half = max(wide, 0.9 * r.time.y);
        out.across = vec2f(corner.x * 2.0 - 1.0, corner.y);
        out.pos = vec4f(to_screen(v) + out.across * half / (p.size.xy * 0.5), 0.5, 1.0);
        out.away = -v.z;
        // The nearest are large and faint, out of focus.
        let near_by = smoothstep(26.0, 7.0, half / r.time.y);
        out.light = vec4f(snow_light(), clamp(wide / half, 0.25, 1.0) * mix(0.22, 0.9, near_by) *
                                            smoothstep(1.8, 1.2, far) * smoothstep(0.03, 0.12, far));
        return out;
    }
    let tail = head - (r.fall.xyz - r.moving.xyz) * r.fall.w * (0.75 + 0.5 * fract(f32(i) * 0.618));
    let va = to_view(head);
    let vb = to_view(tail);
    out.kind = vec2u(Drop, 0u);
    out.pos = nowhere;
    let near = 0.05 * r.level.z * p.row0.w;
    if (va.z > -near || vb.z > -near) {
        return out;
    }
    let away = -va.z / p.row0.w / box;
    let pixels = r.look.z * sizes[layer] * p.row0.w * p.proj.y / -va.z * p.size.y * 0.5;
    let half = max(pixels, 0.55 * r.time.y);
    out.pos = ribbon(va, vb, corner, half);
    out.away = -va.z;
    if (Sort == Drop) {
        out.pos.z = depth_at(out.away);
    }
    // Thin far ones fade instead of vanishing between pixels; each box fades at its far side,
    // and a drop at the glass is a faint blur.
    // Looking along the fall they would be needles, so they thin out there.
    let along = dot(normalize(head - p.cam.xyz), normalize(r.fall.xyz - r.moving.xyz));
    let fade = (1.0 - 0.75 * along * along * along * along) * clamp(pixels / half, 0.35, 1.0) * smoothstep(1.8, 1.1, away) * smoothstep(0.05, 0.3, away);
    out.light = vec4f(storm_light() * 1.35, r.look.w * fade * (0.6 + 0.4 * r.level.x));
    return out;
}

// Rings where drops land, on a grid of `cell` world units over ground at `h`.
fn splashes(h: vec2f, cell: f32, seed: u32) -> f32 {
    let g = h / cell;
    let c = vec2i(floor(g));
    let base = hash3(vec3u(bitcast<vec2u>(c), seed));
    let beat = r.time.x * 2.7 + base.x * 8.0;
    let now = hash3(vec3u(bitcast<vec2u>(c), seed + 31u + u32(floor(beat))));
    if (now.z > 0.25 + 0.6 * r.level.x) {
        return 0.0;
    }
    let age = fract(beat);
    let d = distance(fract(g), 0.25 + 0.5 * now.xy);
    let ring = smoothstep(0.09, 0.0, abs(d - 0.24 * sqrt(age)));
    let drop = smoothstep(0.10, 0.0, d) * smoothstep(0.25, 0.0, age);
    return (ring * 0.35 + drop) * (1.0 - age) * (1.0 - age);
}

fn wet_ground(at: vec2f, uv: vec2f, vd: f32) -> vec4f {
    let nd = vec2i(textureDimensions(normal_tex));
    let n = textureLoad(normal_tex, clamp(vec2i(at), vec2i(0), nd - vec2i(1)), 0);
    let v = n.xyz * 2.0 - 1.0;
    let clear = length(v); // what the fog leaves of the pixel
    if (n.a < 0.9 || clear < 0.05) {
        return vec4f(0.0);
    }
    let ray = view_ray(uv);
    let dir = to_world(ray);
    let away = vd / max(-ray.z, 1e-4) / p.row0.w;
    let normal = to_world(v / clear);
    let up = smoothstep(0.55, 0.9, dot(normal, p.up.xyz));
    let range = 1.0 - smoothstep(5.0, WetEnds, away / r.level.z);
    if (up <= 0.0 || range <= 0.0) {
        return vec4f(0.0);
    }
    // On the world map the ground is the ship's own deck, which sails on under the camera, so
    // the splashes stand still under that.
    let world = dir * away + select(p.cam.xyz, vec3f(0.0), r.moving.w > 0.5);
    let h = horizontal(world);
    let graze = 1.0 - clamp(dot(normal, -dir), 0.0, 1.0);
    let shine = r.look.y * up * range * r.level.x * (0.05 + 0.5 * graze * graze * graze);
    let cell = r.level.z * 0.03;
    // A splash smaller than a couple of pixels is only noise.
    let pixel = away / (p.proj.y * p.size.y * 0.5) / cell;
    let seen = smoothstep(0.16, 0.05, pixel);
    let hit = r.look.x * up * seen * (splashes(h, cell, 3u) + splashes(h * 1.37 + 5.3 * cell, cell, 11u));
    let a = clamp(shine + 0.55 * hit, 0.0, 0.85) * clear;
    return vec4f(storm_light() * mix(1.0, 1.5, clamp(hit, 0.0, 1.0)) * a, a);
}

// Falling snow over the scene: what is far off is lost in it. (in_weather dusts what faces up.)
fn snowed(uv: vec2f, vd: f32) -> vec4f {
    if (r.moving.w > 0.5 && (st.seen.x > 0.5 || p.look2.z > 0.5) && p.weather.y > 0.5) {
        return vec4f(0.0); // the world map's is under the clouds already (in_weather)
    }
    return snow_before(vd / max(-view_ray(uv).z, 1e-4) / p.row0.w, r.level.z, r.level.x);
}

// A drop of rain.
fn drop_at(in: Out) -> vec4f {
    let edge = 1.0 - in.across.y * in.across.y;
    let ends = smoothstep(0.0, 0.25, in.across.x) * smoothstep(1.0, 0.45, in.across.x);
    let a = in.light.a * edge * ends;
    return vec4f(in.light.rgb * a, a);
}

@fragment
fn fs(in: Out) -> @location(0) vec4f {
    if (Sort == Drop) {
        return drop_at(in); // the depth test has told whether the scenery hides it
    }
    var pixel = vec2f(0.0); // of a leaf's outline
    if (Sort == Every) {
        pixel = fwidth(in.across);
    }
    let kind = kind_of(in.kind.x);
    let nd = vec2i(textureDimensions(normal_tex));
    let normal = textureLoad(normal_tex, clamp(vec2i(in.pos.xy), vec2i(0), nd - vec2i(1)), 0);
    let vd = distance_seen(textureLoad(depth_tex, vec2i(in.pos.xy), 0).r, normal);
    let uv = in.pos.xy / p.size.xy;
    if (kind == Wet) {
        if (is_sky(vd) || r.level.x <= 0.01 || falling() > 1.5) {
            discard;
        }
        if (falling() > 0.5) {
            return snowed(uv, vd);
        }
        return wet_ground(in.pos.xy, uv, vd);
    }
    if (kind == Bolt) {
        let s = p.strikes[in.kind.y];
        // Land before it hides it by as much as the fog has left of that land: the clouds' composite shows what lies behind by the
        // rest. A rock that came out of the fog a piece at a time ate the bolt while it still burned (Mac, 2026-12-26, dc0c1df0).
        var open = 1.0;
        if (vd < -to_view(s.at.xyz).z) {
            open = fog_of(normal);
            if (open < 0.02) {
                discard;
            }
        }
        let fd = vec2i(textureDimensions(front_tex));
        let passes = textureLoad(front_tex, clamp(vec2i(uv * vec2f(fd)), vec2i(0), fd - vec2i(1)), 0);
        let x = abs(in.across.y);
        let core = smoothstep(0.085, 0.03, x);
        let glow = 0.30 * (1.0 - x) * (1.0 - x) * (1.0 - x);
        let light = in.light.a * mix(passes.r, passes.g, f32(in.kind.y)) * open;
        return vec4f((vec3f(1.0) * core + Lightning * glow) * light, core * light);
    }
    if (vd < in.away) {
        discard; // behind the scenery
    }
    if (kind == Leaf) {
        // Pointed at both ends, with a paler rib along the middle.
        let x = in.across.x;
        let wide = (1.0 - x * x) * (1.0 - 0.25 * x);
        let soft = pixel.y + 1e-3;
        let a = in.light.a * smoothstep(0.0, soft + 2.0 * abs(x) * pixel.x, wide - abs(in.across.y));
        let rib = 0.22 * smoothstep(0.10 + soft, 0.02, abs(in.across.y)) * smoothstep(1.2, 0.3, soft * 4.0);
        return vec4f(in.light.rgb * (1.0 + rib) * a, a);
    }
    if (kind == Flake) {
        let d = length(in.across);
        let a = in.light.a * smoothstep(1.0, 0.25, d);
        return vec4f(in.light.rgb * a, a);
    }
    return drop_at(in);
}
)";

wgpu::BindGroupLayoutEntry texture_entry(uint32_t binding) {
    wgpu::BindGroupLayoutEntry entry{.binding = binding, .visibility = wgpu::ShaderStage::Fragment};
    entry.texture = {.sampleType = wgpu::TextureSampleType::UnfilterableFloat,
                     .viewDimension = wgpu::TextureViewDimension::e2D};
    return entry;
}

wgpu::BindGroupLayoutEntry buffer_entry(uint32_t binding, wgpu::BufferBindingType type, uint64_t size) {
    wgpu::BindGroupLayoutEntry entry{.binding = binding,
                                     .visibility = wgpu::ShaderStage::Vertex | wgpu::ShaderStage::Fragment};
    entry.buffer = {.type = type, .minBindingSize = size};
    return entry;
}

/* The shader and its layout (look_pipelines.hpp: on the building thread). */
void make_shared(const wgpu::Device &device) {
    const wgpu::BindGroupLayoutEntry entries[] = {
        texture_entry(0),
        texture_entry(1),
        buffer_entry(2, wgpu::BufferBindingType::Uniform, CloudUniformSize),
        buffer_entry(3, wgpu::BufferBindingType::ReadOnlyStorage, CloudStateSize),
        buffer_entry(4, wgpu::BufferBindingType::Uniform, RainSize),
        texture_entry(5),
    };
    const wgpu::BindGroupLayoutDescriptor layout{.label = "skies weather", .entryCount = 6, .entries = entries};
    bind_layout = device.CreateBindGroupLayout(&layout);
    for (int sort = 0; sort < 4; sort++) {
        const std::string code = "const Sort = " + std::to_string(sort) + "u;\n" + skies_real_clouds_shader_common() + Shader;
        wgpu::ShaderSourceWGSL source;
        source.code = code.c_str();
        const wgpu::ShaderModuleDescriptor descriptor{.nextInChain = &source, .label = "skies weather"};
        modules[sort] = device.CreateShaderModule(&descriptor);
    }
}

template <int Sort> wgpu::RenderPipeline make_drawing(const wgpu::Device &device, const aurora::gfx::RenderTargetLayout &layout) {
    const wgpu::PipelineLayoutDescriptor layout_descriptor{
        .label = "skies weather", .bindGroupLayoutCount = 1, .bindGroupLayouts = &bind_layout};
    /* Premultiplied: a bolt's glow adds light and hides nothing. */
    static const wgpu::BlendState over{
        .color = {.operation = wgpu::BlendOperation::Add,
                  .srcFactor = wgpu::BlendFactor::One,
                  .dstFactor = wgpu::BlendFactor::OneMinusSrcAlpha},
        .alpha = {.operation = wgpu::BlendOperation::Add,
                  .srcFactor = wgpu::BlendFactor::Zero,
                  .dstFactor = wgpu::BlendFactor::One},
    };
    wgpu::ColorTargetState targets[aurora::gfx::MaxColorAttachments];
    for (uint32_t i = 0; i < layout.colorAttachmentCount; i++) {
        targets[i].format = layout.colorAttachments[i].format;
        if (i == aurora::gfx::SceneColorAttachmentIndex) {
            targets[i].blend = &over;
            targets[i].writeMask = wgpu::ColorWriteMask::All;
        } else {
            targets[i].writeMask = wgpu::ColorWriteMask::None;
        }
    }
    const wgpu::FragmentState fragment{
        .module = modules[Sort], .entryPoint = "fs", .targetCount = layout.colorAttachmentCount, .targets = targets};
    wgpu::DepthStencilState depth{
        .format = layout.depthStencilFormat,
        .depthWriteEnabled = wgpu::OptionalBool::False,
        .depthCompare = wgpu::CompareFunction::Always,
    };
    /* The wet lies at the depth where it ends, and only what is nearer is drawn; a drop at its own, and only before what is farther. */
    const bool reversed = aurora::gfx::uses_reversed_z();
    if (Sort == 0) {
        depth.depthCompare = reversed ? wgpu::CompareFunction::LessEqual : wgpu::CompareFunction::GreaterEqual;
    } else if (Sort == 2) {
        depth.depthCompare = reversed ? wgpu::CompareFunction::GreaterEqual : wgpu::CompareFunction::LessEqual;
    }
    const wgpu::RenderPipelineDescriptor descriptor{
        .label = "skies weather",
        .layout = device.CreatePipelineLayout(&layout_descriptor),
        .vertex = {.module = modules[Sort], .entryPoint = "vs"},
        .primitive = {.topology = wgpu::PrimitiveTopology::TriangleList},
        .depthStencil = layout.depthStencilFormat != wgpu::TextureFormat::Undefined ? &depth : nullptr,
        .multisample = {.count = layout.sampleCount},
        .fragment = &fragment,
    };
    return device.CreateRenderPipeline(&descriptor);
}

void make_no_shaders(const wgpu::Device &) {}
/* All of the weather's drawing first: until the shorter ones are built, it draws what they would. */
LookPipelines pipelines("weather", skies_weather_enabled, make_shared, make_drawing<3>);
LookPipelines sort_pipelines[3] = {{"weather, the wet", skies_weather_enabled, make_no_shaders, make_drawing<0>},
                                   {"weather, the lightning", skies_weather_enabled, make_no_shaders, make_drawing<1>},
                                   {"weather, the rain", skies_weather_enabled, make_no_shaders, make_drawing<2>}};

/* The draw. Render worker. */
void draw(const aurora::gfx::DrawContext &ctx, const wgpu::RenderPassEncoder &pass, const void *data, size_t, void *) {
    Payload payload;
    memcpy(&payload, data, sizeof(payload));
    Views views;
    {
        std::lock_guard lock(slot_mutex);
        views = std::move(slot_views[payload.slot]);
        slot_views[payload.slot] = {};
    }
    const wgpu::Buffer state = skies_real_clouds_state();
    const wgpu::TextureView front = skies_real_clouds_front();
    if (!views.depth || !views.normal || !state || !front || !pipelines.shared_ready(ctx.device)) {
        return;
    }
    const wgpu::BindGroupEntry entries[] = {
        {.binding = 0, .textureView = views.depth},
        {.binding = 1, .textureView = views.normal},
        {.binding = 2, .buffer = ctx.uniformBuffer, .offset = payload.clouds.offset, .size = CloudUniformSize},
        {.binding = 3, .buffer = state, .size = CloudStateSize},
        {.binding = 4, .buffer = ctx.uniformBuffer, .offset = payload.rain.offset, .size = RainSize},
        {.binding = 5, .textureView = front},
    };
    const wgpu::BindGroupDescriptor descriptor{
        .label = "skies weather", .layout = bind_layout, .entryCount = 6, .entries = entries};
    pass.SetBindGroup(0, ctx.device.CreateBindGroup(&descriptor));
    pass.SetViewport(0.0f, 0.0f, payload.width, payload.height, 0.0f, 1.0f);
    pass.SetScissorRect(0, 0, uint32_t(payload.width), uint32_t(payload.height));
    const wgpu::RenderPipeline every = pipelines.drawing_for(ctx.device, ctx.layout);
    const auto part = [&](int sort, bool own, uint32_t first, uint32_t count) {
        const wgpu::RenderPipeline short_one = own ? sort_pipelines[sort].drawing_for(ctx.device, ctx.layout) : nullptr;
        if (count != 0 && (short_one || every)) {
            pass.SetPipeline(short_one ? short_one : every);
            pass.Draw(6, count, 0, first);
        }
    };
    /* The instances in the shader's order: the wet (or the snow that hides what is far), the bolts' pieces, what falls. */
    constexpr uint32_t Bolts = Strikes * BoltPieces;
    part(0, payload.falls == 0, 0, payload.falls < 2 ? 1 : 0);
    part(1, true, 1, payload.bolts != 0 ? Bolts : 0);
    part(2, payload.falls == 0, 1 + Bolts, payload.drops);
}

/* What a tick's pictures share. */
struct Tick {
    float seconds;  /* the clouds' clock at the tick (their uniform 7; a picture between ticks has its own) */
    float rain, flash;
    float velocity[3];
    bool world_map, snow, leaves;
};

/*
 * submit (port; from skies_weather_scene and weather_again).
 * In: the tick's rain, and how far the picture is from the tick (in ticks, 0 the tick itself).
 * Out: none.
 * Side effects: snapshots aurora's depth and normal targets and queues the draw, from the camera the
 *   picture's clouds were drawn from. Game thread.
 */
void submit(const Tick &tick, float off) {
    const float *clouds = skies_real_clouds_picture();
    if (clouds == nullptr) {
        return;
    }
    const float *weather = &clouds[CloudUniformSize / 4 - WeatherFloats];
    const bool bolts = (weather[23] > 0.0f && weather[26] > 0.5f) || (weather[31] > 0.0f && weather[34] > 0.5f);
    if (tick.rain <= 0.01f && !bolts) {
        return;
    }
    aurora::gfx::ResolvedTargets snapshot;
    if (!aurora::gfx::resolve_pass({.color = false, .depth = true, .normal = true}, snapshot) || !snapshot.depth ||
        !snapshot.normal) {
        return;
    }
    if (draw_type == aurora::gfx::InvalidDrawType) {
        draw_type = aurora::gfx::register_draw_type({.label = "skies weather", .draw = draw, .colorOnly = true});
    }
    /* The clouds' clock counts a tick as 1/60 (skies_vi_frames), so the way back to the tick before is that too. */
    const double now = double(tick.seconds) + off / 60.0;
    const float *up = &clouds[28];
    const float box = tick.world_map ? t.box : t.box_foot;
    /* Snow is slower than rain, blown about more, and thicker in the air. */
    /* Leaves are few, and go with the wind more than down. */
    const float speed = (tick.leaves ? 0.06f : tick.snow ? 0.15f : 1.0f) * t.fall;
    const float slant = (tick.leaves ? 12.0f : tick.snow ? 4.4f : 1.0f) * t.slant;
    const float drops = std::floor((tick.leaves ? 0.07f : tick.snow ? 1.7f : 1.0f) * t.drops * std::min(tick.rain, 1.0f));
    int a, b;
    horizontal_axes(up, a, b);
    float fall[3] = {-up[0], -up[1], -up[2]};
    fall[a] += slant;
    fall[b] += 0.4f * slant;
    float params[RainSize / 4] = {tick.rain, drops, box, tick.flash};
    const float sizes[3] = {1.0f, 2.2f, 4.8f};
    for (int i = 0; i < 3; i++) {
        params[4 + i] = fall[i] * speed * box;
        params[8 + i] = tick.velocity[i];
        for (int layer = 0; layer < 3; layer++) {
            params[12 + layer * 4 + i] =
                float(std::fmod(double(params[4 + i]) * (1.0 + 0.13 * layer) * now, 2.0 * double(box * sizes[layer])));
        }
    }
    params[7] = t.streak;
    params[11] = tick.world_map ? 1.0f : 0.0f;
    params[24] = t.splash;
    params[25] = t.wet;
    params[26] = t.width * box;
    params[27] = t.alpha;
    params[28] = float(std::fmod(now, 4096.0));
    params[29] = float(snapshot.height) / 1080.0f;
    params[30] = tick.leaves ? 2.0f : tick.snow ? 1.0f : 0.0f;
    Payload payload{
        .clouds = aurora::gfx::push_uniform(reinterpret_cast<const uint8_t *>(clouds), CloudUniformSize),
        .rain = aurora::gfx::push_uniform(reinterpret_cast<const uint8_t *>(params), sizeof(params)),
        .drops = uint32_t(drops) * 3u,
        .bolts = bolts,
        .falls = uint16_t(tick.rain <= 0.01f ? 3 : tick.leaves ? 2 : tick.snow ? 1 : 0),
        .width = float(snapshot.width),
        .height = float(snapshot.height),
    };
    {
        std::lock_guard lock(slot_mutex);
        payload.slot = next_slot++ % Slots;
        slot_views[payload.slot] = {snapshot.depth, snapshot.normal};
    }
    aurora::gfx::push_custom_draw(draw_type, &payload, sizeof(payload));
}

/* The rain of a picture replayed from the tick (--fps, photo mode; an aurora_replay_mark callback, game
 * thread): its own moment of the fall, from the camera its clouds were just drawn from. */
void weather_again(const void *data, size_t size) {
    Tick tick;
    if (size != sizeof(tick) || aurora::gfx::is_offscreen()) {
        return;
    }
    memcpy(&tick, data, sizeof(tick));
    submit(tick, skies_frame_rate_step_clock()->motion - 1.0f);
}

} // namespace

/*
 * skies_weather_scene (port; from the post pass in src/features/graphics/cel_shade.cpp, after the
 *   clouds, the stars and the god rays).
 * Game: none; the rain, the wet and the bolts over the 3D scene drawn so far.
 * In: none; the tick's weather is skies_weather_sky's.
 * Out: none.
 * Side effects: marks its place in the tick's GX stream, so each picture replayed from the tick rains too.
 * Confirmed: see docs/weather.md, "Where it stands".
 */
extern "C" void skies_weather_scene(void) {
    if (!enabled || skies_real_clouds_picture() == nullptr) {
        return;
    }
    const bool leaves = rain_now <= 0.01f && leaves_now > 0.01f;
    Tick tick{.seconds = skies_real_clouds_picture()[7], .rain = leaves ? leaves_now : rain_now, .flash = flash_now, .velocity = {velocity[0], velocity[1], velocity[2]},
              .world_map = on_world_map, .snow = snowing && !leaves, .leaves = leaves};
    skies_gx_end();
    aurora_replay_mark(weather_again, &tick, sizeof(tick));
    submit(tick, 0.0f);
}

/*
 * skies_weather_calm (port; called by skies_real_clouds_scene).
 * Game: none.
 * In: none. Out: none.
 * Side effects: no storm, rain or flash is left over from the place before, for the god rays' sun and the
 *   game's own puffs of mist, which the last one darkened.
 * Confirmed: not yet run in the game.
 */
void skies_weather_calm() {
    storm_now = sun_storm = rain_now = flash_now = leaves_now = 0.0f;
    scenery_now[0] = scenery_now[1] = 0.0f;
    skies_mist_shade = 256;
}

void skies_weather_scenery(float &storm, float &dark) {
    storm = enabled ? scenery_now[0] : 0.0f;
    dark = enabled ? scenery_now[1] : 0.0f;
}

bool skies_weather_rift() { return enabled && t.rift > 0.0f; }
float skies_weather_sunbreak() { return enabled ? std::clamp(t.sun >= 0.0f ? t.sun : sun_now, 0.0f, 1.0f) : 0.0f; }

/*
 * skies_weather_valua (port; from map_cell_follower_delayed, src/game/field/map_cells.c).
 * Game: none.
 * In: none.
 * Out: whether a storm that never lifts stands over Valua, which makes its sky dark in place of the game's own roof and floor.
 * Side effects: none.
 * Confirmed: see docs/weather.md, "Valua's darkness".
 */
extern "C" int skies_weather_valua(void) {
    return enabled && t.valua > 0.0f && t.valua_r > 0.0f;
}

/*
 * skies_weather_twister (port; from cued_scripted_actor_task and faded_sorted_scripted_actor_task).
 * Game: none; whether the object `type` of the world map is a part of one of the ten tornadoes on the way to Ixa'taka
 *   (5100 to 5128), and the weather draws that one itself (real_clouds.cpp, march_twisters).
 * In: the object's number. Out: 1 to leave it out.
 * Side effects: none.
 * Confirmed: which objects they are, in the plain game (Mac, 2026-12-26); left out, not yet.
 */
extern "C" int skies_weather_twister(int type) {
    return enabled && type >= 5100 && type < 5130 && t.twisters > 0.0f && twisters[type % 10].now > 0.0f;
}

/* Whether the camera is over the world map with the weather's longer sight on. */
static bool sees_far() {
    if (!enabled || t.sight <= 1.0f) {
        return false;
    }
    int route;
    memcpy(&route, party_route + 4, sizeof(route));
    return route == WorldMapRoute;
}

/*
 * skies_weather_sight (port; from fld_colorsky_dome, src/game/field/effect_lighting.c, once a tick, for the world
 * map's fog).
 * Game: none. The game's fog hides the world map's land from 420 to 1,280 units, and nothing is drawn beyond 1,200;
 *   under clouds one sees for tens of thousands, islands came out of nothing close by (docs/weather.md).
 * In: none.
 * Out: how many times as far one sees; 1 without --weather or off the world map.
 * Side effects: none.
 * Confirmed: not yet run in the game.
 */
extern "C" float skies_weather_sight(void) {
    return sees_far() ? std::max(sight_now, 1.0f) : 1.0f;
}

/*
 * skies_weather_far (port; from view_set_near_far, src/engine/render/view.c).
 * Game: none. The tasks of the world map's land, ships, fish and swirls each ask for a far plane of 1,200.
 * In: the far plane asked for (below 0, as the game has it).
 * Out: the same, or what the longer sight makes of that 1,200. The game has the ship's cell of 2,400 units and its
 *   eight neighbours loaded, so there is land to at least 2,400 every way, and that is as far as it goes until the
 *   land of the cells beyond is there too (far_land.c).
 * Side effects: none.
 * Confirmed: not yet run in the game.
 */
extern "C" float skies_weather_land(void);
extern "C" float skies_weather_far(float far) {
    if (far != -GameSight || !sees_far()) {
        return far;
    }
    return -(skies_far_land_there() ? std::max(skies_weather_land(), GameSight) : std::min(GameSight * t.sight, LoadedSight));
}

/* Whether a thing is drawn only because of the longer sight: its nearest point is `nearest` units off, under a far
 * plane of `far` (skies_model_unseen, src/engine/render/chunk_cpu.c). */
extern "C" int skies_weather_only_ours(float nearest, float far) {
    return nearest > GameSight && sees_far() && (far == -skies_weather_far(-GameSight) || far == skies_weather_land());
}

/* How far off the land of the cells the game has not loaded is to be drawn; 0 for not at all (far_land.c). */
extern "C" float skies_weather_land(void) {
    return !sees_far() || t.land <= LoadedSight ? 0.0f : land_now > 0.0f ? land_now : t.land;
}

/* Once a frame (skies_far_land_frame): the sight goes to where it is to be over some seconds, as the far land comes
 * or goes, and on a handheld as a storm comes over the ship, under which one sees less far. The land is drawn as far as the
 * fog lets it be seen meanwhile, so that none goes before the fog has it. The game's fog is solid a little beyond where
 * it stops drawing; under a storm, with the land cut short, it is solid at the cut, whose jagged edge showed. */
extern "C" void skies_weather_see(void) {
    const bool far_land = sees_far() && skies_far_land_there() && t.land > LoadedSight;
    const float shorter = t.land - std::min(std::max(t.storm_land, GameSight), t.land);
    const float stormy = shorter > 0.0f ? smoothly(0.3f, 0.9f, storm_now) : 0.0f;
    const float land = t.land - shorter * stormy;
    const float to = !sees_far() ? 0.0f : far_land ? land / (GameSight + (GameFogEnd - GameSight) * stormy) : t.sight;
    sight_now = to <= 0.0f || sight_now <= 0.0f ? to : sight_now + std::clamp(to - sight_now, -SightTurn, SightTurn);
    land_now = far_land ? std::min(std::max(land, sight_now * (shorter > 0.0f ? GameFogEnd : GameSight)), t.land) : 0.0f;
}

/*
 * skies_weather_far_ship (port; from the ship route tasks, src/game/field/ship_routes.c and route_actor_moves.c).
 * Game: none. A route's ship is only moved and drawn within 1,200 units of the player's along each axis.
 * In: the ship's position.
 * Out: 1 when it is beyond that but near enough to be seen with the longer sight: it is drawn, and nothing else
 *   (it does not move, sound or start its script sooner), so play stays as it was.
 * Side effects: none.
 * Confirmed: not yet run in the game.
 */
extern "C" int skies_weather_far_ship(const float *position) {
    if (player_actor == nullptr || !sees_far()) {
        return 0;
    }
    float player[3];
    memcpy(player, player_actor + 0x38, sizeof(player));
    const float x = std::fabs(position[0] - player[0]), z = std::fabs(position[2] - player[2]);
    const float far = std::min(GameSight * t.sight, LoadedSight);
    return std::min(x, WrapX - x) < far && std::min(z, WrapZ - z) < far;
}

/* How deep in a storm the camera is, or the room it is in, 0 to 1 (0 with --weather off): the god rays' sun is behind it. */
extern "C" float skies_weather_storm(void) {
    return enabled ? sun_storm : 0.0f;
}

/*
 * skies_weather_glow (port; from effect_quad_draw_fullscreen, src/game/field/effect_object.c).
 * Game: none.
 * In: none.
 * Out: how much of a full-screen glow is left, in 256ths: less the deeper in a storm the camera is; 256
 *   without --weather, in a battle, or where no sky has shown for the last few frames.
 * Side effects: none.
 * Confirmed: see docs/weather.md, "Where it stands".
 */
extern "C" unsigned skies_weather_glow(void) {
    if (!enabled || main_mode == 7 || last_frame == ~0u || skies_vi_frames() - last_frame > 6) {
        return 256;
    }
    return unsigned(256.0f * (1.0f - 0.9f * std::min(storm_now, 1.0f)));
}

extern "C" int skies_weather_enabled(void) {
    return enabled;
}

/*
 * skies_weather_here (port; from skies_weather_sky, skies_real_clouds_scene and chunk_cpu.c's drawers).
 * Game: none.
 * In: none.
 * Out: whether the weather is on and has a part in what is drawn now: not in a battle on foot, which is drawn as without --weather.
 * Side effects: none.
 * Confirmed: as in 2.3.0 (866 pictures of story battles in a storm as with the clouds and rocks alone, and the storm whole on the first
 *   picture of the field after; Mac, 2026-12-31, fb3240d6). With what was added since: not yet run.
 */
extern "C" int skies_weather_here(void) {
    return enabled && main_mode != 7;
}

/*
 * Turns the weather on (--weather): storms adrift over the world map with mode null, a storm, steady
 * rain or snow everywhere with `storm`, `rain` or `snow`. Returns 0, having logged why, for an unknown mode.
 */
extern "C" int skies_weather_configure(const char *name) {
    if (name == nullptr || strcmp(name, "drift") == 0) {
        mode = Mode::Drift;
    } else if (strcmp(name, "storm") == 0) {
        mode = Mode::Storm;
    } else if (strcmp(name, "rain") == 0) {
        mode = Mode::Rain;
    } else if (strcmp(name, "snow") == 0) {
        mode = Mode::Snow;
    } else {
        skies_log(SKIES_LOG_ERROR, MODULE, "--weather=%s: expected drift, storm, rain or snow", name);
        return 0;
    }
    enabled = true;
    t = Default;
    if (skies_handheld()) {
        t.rift = 0.0f; /* 25 ms a picture on the Odin 3 (docs/weather.md) */
        t.land = 3600.0f; /* the land out to 4,700 took 2.2 ms a picture there */
        t.storm_land = 1800.0f; /* a storm over the dense rocks missed 60 a second for the land's draws, at 2,400 too (Odin 3, 2026-12-26) */
    }
    if (const char *tune = getenv("SKIES_WEATHER")) {
        std::string rest = tune;
        while (!rest.empty()) {
            const size_t comma = rest.find(',');
            const std::string item = rest.substr(0, comma);
            rest = comma == std::string::npos ? "" : rest.substr(comma + 1);
            const size_t equals = item.find('=');
            bool known = false;
            for (const Tunable &tunable : tunables) {
                if (equals == strlen(tunable.name) && item.compare(0, equals, tunable.name) == 0) {
                    t.*tunable.field = float(atof(item.c_str() + equals + 1));
                    known = true;
                }
            }
            if (!known) {
                skies_log(SKIES_LOG_WARNING, MODULE, "SKIES_WEATHER: ignoring %s", item.c_str());
            }
        }
    }
    t.drops = std::clamp(t.drops, 0.0f, 20000.0f);
    return 1;
}

/* How often the storms adrift come (--storms), on foot and on the world map: often, sometimes (half as often) or rarely (a
 * quarter). Returns 0, having logged why, for another word. */
extern "C" int skies_weather_storms_set(const char *name) {
    if (strcmp(name, "often") == 0) {
        apart = STORMS_OFTEN;
    } else if (strcmp(name, "sometimes") == 0) {
        apart = STORMS_SOMETIMES;
    } else if (strcmp(name, "rarely") == 0) {
        apart = STORMS_RARELY;
    } else {
        skies_log(SKIES_LOG_ERROR, MODULE, "--storms %s: expected often, sometimes or rarely", name);
        return 0;
    }
    return 1;
}

extern "C" void skies_weather_off(void) {
    enabled = false;
    skies_weather_calm();
    storm_outside = 0.0f;
    last_frame = ~0u;
}

/* After a save state is loaded: one saved in a storm leaves none behind where the weather is off. The game's own puffs of
 * mist stayed dark for good (Mac, 2026-12-27, 4f23a818). */
extern "C" void skies_weather_restart(void) {
    if (!enabled) {
        skies_weather_off();
    }
}
