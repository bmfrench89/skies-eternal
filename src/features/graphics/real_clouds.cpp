/*
 * Real clouds (--real-clouds). Off by default; a port enhancement with no console
 * counterpart, and a prototype (docs/real-clouds.md).
 *
 * Raymarched volumetric clouds, fixed in the world, drawn over the 3D scene at the post
 * pass (src/features/graphics/cel_shade.cpp), first: before the night's stars (--day-night),
 * the god rays (src/features/graphics/god_rays.cpp), the bloom and the ink. The god rays'
 * tracking of light 0 gives the view (world to view, so the camera's position and world
 * up) and the virtual sun, so the clouds are lit from where the shafts come from. With
 * --fps the pass marks its place in the tick's GX stream, and each picture replayed
 * between ticks marches again there over its own scene, from the tick's camera
 * (aurora_replay_mark).
 *
 * Telling the sky from the scenery: the game draws its backdrops (the world map's sky
 * dome and sea of cloud, a field's stacked sky and cloud layers) as Ninja chunk models
 * through chunk_cpu_draw_model_plain (src/engine/render/chunk_cpu.c), whose bounding sphere holds the
 * camera. Those draws, and the 2D quad each frame starts with (which leaves depth a
 * little short of the far plane), are loaded at the far plane by narrowing the game's
 * viewport's depth range, every draw (the field replays its draws from sorted display
 * lists, deferred_replay_sorted, so a range must not carry from one draw to the next). A pixel at
 * the far plane is open sky.
 *
 * Each frame, after the 3D scene:
 * - The scene's colour and depth are snapshotted (aurora::gfx::resolve_pass).
 * - An encoder task runs three compute passes: once, the cloud noise (a tileable 128^3
 *   Perlin-Worley and Worley texture); the sky's average colour, from open sky well
 *   above the horizon, kept from frame to frame in a small storage buffer; and the
 *   march, at a fraction of the frame's size, into a cloud colour (premultiplied) and
 *   transmittance target and the distance it marched to.
 * - A full-screen draw blends the clouds over the scene, upsampled with depth weights
 *   so scenery edges don't take the sky's clouds. Over open sky it draws a clean
 *   gradient in the sky's colour behind them, so the game's painted cloud layers go.
 * - The fog fill: scenery the game fogged toward its fog colour, its own sky's, is
 *   moved toward the clouds and gradient behind it instead, by the same fog (aurora's
 *   normal target holds each pixel's fog; the march goes on past such scenery). Without
 *   it Yafutoma's wall came in at dusk as a flat fog-coloured cut-out whose pieces
 *   blinked as the far plane culled them (docs/real-clouds.md).
 *
 * The march: each pixel's ray, from the camera's world position, through two slabs
 * of cloud: a deck (the world map's sea of clouds, below the ship's lowest altitude)
 * and a layer of cumulus above. An open-sky pixel marches to the march's limit;
 * others stop at the scene's depth, so clouds stand in front of distant islands
 * and behind near ones. Density is the Nubis recipe: Perlin-Worley shape, cut by a
 * coverage map and a height profile, eroded by Worley detail. Light: Beer's law toward
 * the sun over a few steps, a two-lobe Henyey-Greenstein phase, a three-octave
 * multiple-scattering approximation, and ambient from the sky's own colour. Far cloud
 * fades to the sky's colour.
 *
 * The world map wraps x across +-8400 and z across +-7200 (docs/functions/world-map.md),
 * so there the noise's periods divide 16,800 and 14,400 and a wrap moves no cloud.
 *
 * SKIES_REAL_CLOUDS="name=value,..." overrides the constants (the tunables table);
 * SKIES_REAL_CLOUDS_DEBUG=1 shows each pixel's world altitude (r, g: altitude + 32768
 * as 16 bits; b: sky), 2 the sky test (r: sky; g, b: raw depth x 1000 and x 10^6),
 * 3 the clouds alone over black, 4 leaves the backdrops where the game draws them,
 * 6 marks a march that went NaN in magenta, 7 draws no clouds (the game with its
 * backdrops at the far plane), 8 how much of each pixel the fog hides (r) and whether
 * it has a normal (g). SKIES_REAL_CLOUDS_TRACE logs the camera, sun and sky
 * draws each frame; SKIES_REAL_CLOUDS_MTX_TRACE=<frame> logs that frame's draws (each
 * change of model matrix, or every draw with SKIES_REAL_CLOUDS_MTX_TRACE_ALL), with
 * their callers and viewports, and each backdrop test; SKIES_REAL_CLOUDS_SKY_AT=<z>
 * loads the backdrops at depth z instead of the clear depth; SKIES_REAL_CLOUDS_NOSKY
 * leaves the backdrops alone but still moves the frame's first quad;
 * SKIES_REAL_CLOUDS_SKY_LOG logs, once per size, each model that holds the camera and
 * whether it was taken for a backdrop. SKIES_REAL_CLOUDS_TRIALS=<file>:<file>... marches the pictures with other
 * shaders in turn, to time them against each other (trial_march).
 */

#include <aurora/gfx.h>
#include <aurora/gfx.hpp>

#include <dolphin/gx/GXAurora.h>
#include <dolphin/gx/GXFrameBuffer.h>
#include <dolphin/gx/GXPixel.h>
#include <dolphin/gx/GXStruct.h>
#include <dolphin/gx/GXTransform.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
// The debug traces' backtraces: bionic has backtrace only from API 33 (the app targets 28),
// and Windows has neither backtrace nor dladdr.
#if !defined(__ANDROID__) && !defined(_WIN32)
#define SKIES_HAVE_BACKTRACE 1
#include <dlfcn.h>
#include <execinfo.h>
#endif
#include <mutex>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "../../../extern/aurora/lib/webgpu/gpu_prof.hpp"
#include "../savestate/save_state.h"
#include "../savestate/save_state_gpu.hpp"
#include "../worldmap/weather.hpp"
#include "cloud_walls.hpp"
#include "light_beams.hpp"
#include "look_pipelines.hpp"
#include "real_clouds_tornado.hpp"
#include "real_clouds.hpp"

extern "C" {
#include "platform.h"
extern unsigned char party_route[]; /* +0x04: the route's mode word (99: the world map; task_run_deferred_queue), +0x08: its letter */
extern unsigned char *player_actor; /* the player (retail layout: its place at +0x38) */
extern float (*matrix_stack_top)[4];     /* the matrix stack's top (src/engine/render/matrix.c) */
void skies_gx_end(void);             /* src/sdk/gx_draw.c */
extern unsigned int skies_wall_mist;
extern int skies_cloud_walls_on;     /* look_hooks.h: the walls hand themselves over (cloud_walls.cpp) */
extern float skies_weather_sight(void); /* weather.cpp: how many times as far as the game one sees over the world map */
int skies_player_indoors;            /* look_hooks.h: the player is in a house of a town */
static bool battle_elsewhere;        /* the last tick was in a spell's own surroundings */
unsigned int skies_battle_stage;     /* look_hooks.h: whether a battle's stage ran and shows */
int skies_strips_wait;               /* look_hooks.h: near things without depth are drawn after the clouds */
extern int main_mode;                /* 7: a battle */
}

#define MODULE "skies::clouds"

namespace {

bool wanted; /* --real-clouds is given, or its row is on in the options */
bool enabled; /* and its shaders are built: it is drawn (skies_real_clouds_frame_begin) */
constexpr int WorldMapRoute = 99;
constexpr unsigned StageRan = 1; /* skies_battle_stage with that alone (look_hooks.h's SKIES_STAGE_RAN): a stage that ran and shows nothing */
/* The smallest bounding sphere a backdrop has (skies_real_clouds_sky_model): between the
 * largest scenery that held the camera, the hull of Alfonso's ship in the opening (1,037; for some frames
 * round 3200 the camera is well inside its sphere, and at the far plane the clouds covered it: Mac,
 * 2026-12-25), and the smallest sky (1,312). Interiors' pieces are 256 or less. */
constexpr float MinBackdropRadius = 1200.0f;

/* Things painted on a scene's sky that don't hold the camera, which a storm is to stand in front of
 * (--weather). Neither distance nor size tells them from scenery in general (the ships of the same scenes
 * are as far away, with parts both smaller and larger), so they are listed: the route and the radius of
 * the bounding sphere in view units. Measured on the Mac at ce2dcb06, 2026-12-25. */
struct PaintedOnSky {
    int route;
    float radius;
    bool cloud; /* a painted cloud: left out, since at the far plane it was a flat patch of the fog's colour */
};
constexpr PaintedOnSky painted_on_sky[] = {
    {201, 169.7f, false}, /* the opening's moon, 1,116 to 1,436 away */
    {201, 174.9f, true}, /* the 77 painted clouds behind Fina's ship, 292 to 3,279 away */
};

/* Layers of a field's sky whose middle is farther from the camera than half their radius, so that the test in
 * skies_real_clouds_sky_model took them for scenery: the clouds and the storm's sky stopped at them wherever their painted
 * cloud is solid, in ragged holes. By route and radius, for as large a model as far off its middle is a wall, a cave or a
 * mountain in me109a, me116h, me125d and me246a. Of the disc's 257 scenes only these two towns' tore the sky (--real-clouds, Mac,
 * 2027-01-01; a player's report, itsendymion/skies-eternal#7). */
struct SkyLayer {
    int route;
    float radius;
};
constexpr SkyLayer sky_layers[] = {
    {107, 6495.5f}, /* Upper Valua, looking up in first person: its middle is 3,857 away */
    {107, 702.1f},  /* and smaller painted pieces low in the same sky, from the square and the east street */
    {107, 410.1f},
    {107, 460.1f},
    {2, 1847.2f},   /* Pirate Isle */
};

/* A piece of painted land that is left out wherever the clouds are drawn: a dark slope low in Upper Valua's east street, which fades into the
 * game's black below the town. Before the pale clouds it was a dark smudge, in the ticks that draw it after them (me107a, tick 1612; Mac,
 * 2027-01-01). */
constexpr SkyLayer under_clouds[] = {{107, 869.18f}};

/* The opening's sky is a ring of pieces, of radius 1,697, 3,394 and 3,693, most of which don't hold the
 * camera, and a storm then showed only through a hole in them. The next largest model of its scenes is
 * 1,037 (logged every 100th frame to 8,950, Mac, 2026-12-25). */
constexpr int OpeningRoute = 201;
constexpr float OpeningSkyRadius = 1500.0f;
constexpr float OpeningSetApart = 2500.0f; /* a cut's change of the camera's height that is another set */

/* Rooms whose scene draws its sky behind the walls, so that the weather took them for the open: the route
 * and the radius of a model drawn in every shot of the room and in none outside it, or (`within`) that has the camera
 * within so many of its radii of its middle in the room and nowhere else, where the shots outside draw the room too.
 * `wall` is the radius of a model that isn't drawn in the room, and is where the other shows outside. A town's houses need no row:
 * the game knows when the player is in one (skies_player_indoors). */
struct Room {
    int route;
    float radius;
    float within = 0.0f; /* 0: anywhere */
    float wall = 0.0f;   /* 0: none */
};
constexpr float Holds = 1.0f;
constexpr Room rooms[] = {
    {5, 127.6f, 0.65f}, /* the station of Lower Valua, for the way out, with the camera still in it: all of 1,922 ticks with it inside, none of
                         * 6,856 outside (Mac, 2027-01-01); the rest of its ticks are by places */
    {201, 90.6f}, /* the bridge of Alfonso's ship: frames 3485 to 4174, 5300 to 6495 and 7145 to 7205 of the
                   * opening, every one of them and no other to 8,998 but 2266 and 2267 (Mac, 2026-12-25) */
    /* Cabins of cutscenes that go outside as well (samples in the room and outside, Mac, 2026-12-30). */
    {213, 90.6f, Holds}, /* 74 of 74, and 1 of 13 at a cut */
    {220, 75.5f, Holds}, /* 45 of 46, and none of 204 */
    {222, 38.7f, Holds}, /* 120 of 120, and none of 46 */
    {297, 38.7f, Holds}, /* the same cabin: drawn in 28 of 28, and in none of 10 */
    {33, 76.85f, Holds}, /* the Little Jack's bridge and the room below: every tick inside, and none on deck or from outside,
                         * of its script's scenes (Mac, 2026-12-31) */
    {247, 61.03f, Holds}, /* Vigoro's and Belleza's bridges, before and after the Draco: every tick of them, no other */
    {247, 158.8f, Holds}, /* and the Delphinus's, with Muraji in it before the Draco: the same (115.7 leaves his shot midway) */
    {242, 97.29f, Holds}, /* Gregorio's bridge, in the letter at Esperanza's port: every tick of it, and none of the map's five scenes else
                          * (Mac, 2026-12-31) */
    /* The Delphinus's corridor below deck, whose scenes are the deck otherwise: every tick of it, and one of the deck's, at a
     * black start (Mac, 2026-12-31). */
    {34, 102.14f, 1.2f},
    {34, 46.94f, 1.2f}, /* its far end */
    {35, 102.14f, 1.2f},
    {35, 46.94f, 1.2f},
    {216, 78.49f, Holds}, /* Gordo's cabin */
    /* Rooms in towns that no front or door of kind "house" or "housein" tells of (skies_player_indoors). */
    {4, 76.93f, Holds},          /* Sailors' Island's lighthouse */
    {5, 61.27f, 0.9f, 10.88f},   /* the bedroom of Lower Valua's inn, in the night's scene there; not the balcony after it (which has
                                  * the wall), nor the street under its window (0.93 and more) */
    {17, 37.21f},                /* the cabins on Crescent Isle, which the game draws with their doors open only */
    {17, 34.83f},                /* Aika's */
    {18, 45.25f, Holds},         /* the tank in Esperanza's yard */
    {18, 22.63f, Holds},         /* and the passage behind it */
};
static_assert(std::size(rooms) <= 32); /* a bit each of rooms_drawn and walls_drawn */

/* Scenes that are indoors from end to end: the route and its scenes' letters. A sky is drawn outside the windows of most, so
 * that no one model tells. --weather=storm rained in all of them, and in those with a fog of their own --real-clouds faded the
 * walls into the sky behind them (the fog fill): of the 254 scenes on the disc, Mac, 2026-12-30. me005b has the
 * street too, and its inn is in `rooms`. */
struct IndoorScenes {
    int route;
    const char *letters;
    bool windows; /* its sky is one; without, what is as large as a sky is a wall */
};
constexpr IndoorScenes indoor_scenes[] = {
    {17, "c", true},       /* a closed office */
    {32, "a", true},       /* the Albatross: the cabins, the hold and the bridge; the first scenes after the intro */
    {33, "b", true},       /* the Little Jack, below deck */
    {34, "acdfghi", true}, /* the Delphinus: the bridge, the hall and the engine room; b and e are its deck */
    {35, "adefghi", true}, /* and again; b is its deck */
    {103, "c", false},     /* closed corridors */
    {106, "ac", false},    /* Valua's sewers and the Catacombs' room (b is the Coliseum): the sewer is one model of radius 3,224.9,
                            * and once the camera was within half of that of its middle it rained there (Mac, 2027-01-01) */
    {126, "e", false},     /* a cabin in a shaft */
    {235, "a", true},      /* a hut */
};

/* Scenes in the open whose fog is darkness, not the colour of their sky: the route and its scenes' letters. The fog fill
 * turned Lower Valua's rock walls, black on high, into pale blue sky and cloud (--real-clouds, Mac, 2027-01-01). */
struct DarkScenes {
    int route;
    const char *letters;
};
constexpr DarkScenes dark_scenes[] = {
    {5, "ab"},
};

/* Whether the scene now loaded is one of dark_scenes (not in a battle). */
bool dark_scene() {
    if (main_mode == 7) {
        return false;
    }
    int32_t route;
    memcpy(&route, party_route + 4, sizeof(route));
    const char letter = char(party_route[8]);
    for (const DarkScenes &scenes : dark_scenes) {
        if (scenes.route == route && letter != 0 && strchr(scenes.letters, letter) != nullptr) {
            return true;
        }
    }
    return false;
}

/* The entry of indoor_scenes for the scene now loaded, or null (in a battle too). */
const IndoorScenes *indoor_scene() {
    if (main_mode == 7) {
        return nullptr;
    }
    int32_t route;
    memcpy(&route, party_route + 4, sizeof(route));
    const char letter = char(party_route[8]);
    for (const IndoorScenes &scenes : indoor_scenes) {
        if (scenes.route == route && letter != 0 && strchr(scenes.letters, letter) != nullptr) {
            return &scenes;
        }
    }
    return nullptr;
}

/* And models as large as a sky that are the walls of a hall round the camera: --weather=storm rained in Soltis, in 2.0.3 as in 2.1.0
 * (Mac, 2026-12-30). By route too, for Crescent Isle's sky has pieces of 3,171 and 3,374.7. */
constexpr Room halls[] = {
    {131, 5184.5f}, {131, 5656.9f}, /* me131f and me131h */
    {131, 4242.6f},                 /* me131h, once the camera has moved to its middle */
    {131, 3171.0f}, {131, 3374.7f}, /* me131c */
    {131, 2404.1f},                 /* me131d */
    /* The far bank behind Upper Valua's square, dark land with small lights, and the rock face behind the houses: taken for sky, the bank's
     * see-through part was left out in a storm from 1,557.4 away on, over most of the square; the rock's would be from 1,607.4
     * (me107a, Mac, 2027-01-01). */
    {107, 3114.81f}, {107, 3214.85f},
};

/* Rooms no model tells of, by where the player stands: the route, its scenes' letters and a box of the map. */
struct Place {
    int route;
    const char *letters;
    float from[3], to[3];
};
constexpr Place places[] = {
    /* The roofed station in Lower Valua (me005b), from its far end to the end of the passage before its door, which is at z -165 to -172.
     * Its walls are drawn outside too, and the camera hangs back outside the door at times (Mac, 2027-01-01). Its floor is at 0; the
     * walkway over the passage, at 32, is in the open. With the camera still in there it has a row in rooms as well. */
    {5, "b", {190.0f, -10.0f, -290.0f}, {274.0f, 16.0f, -133.0f}},
};

/* Whether the player stands in one of places; `near_one`: whether the scene has one at all. */
bool in_place(bool *near_one = nullptr) {
    if (near_one != nullptr) {
        *near_one = false;
    }
    if (main_mode != 6 || player_actor == nullptr) {
        return false;
    }
    int32_t route;
    memcpy(&route, party_route + 4, sizeof(route));
    const char letter = char(party_route[8]);
    for (const Place &place : places) {
        if (place.route != route || letter == 0 || strchr(place.letters, letter) == nullptr) {
            continue;
        }
        if (near_one != nullptr) {
            *near_one = true;
        }
        float at[3];
        memcpy(at, player_actor + 0x38, sizeof(at));
        bool inside = true;
        for (int i = 0; i < 3; i++) {
            inside &= at[i] >= place.from[i] && at[i] <= place.to[i];
        }
        if (inside) {
            return true;
        }
    }
    return false;
}

struct Tunables {
    float deck_base, deck_top;   /* the cloud sea's slab: altitudes (world map) or above the */
    float deck_cover, deck_density; /*   route's first camera height in scene units (on foot) */
    float cu_base, cu_top;       /* the cumulus layer above */
    float cu_cover, cu_density;
    float shape;      /* the shape noise's period, world units */
    float detail;     /* detail noise frequency, relative to the shape's */
    float weather;    /* the coverage map's period */
    float wind;       /* drift, world units a second */
    float steps;      /* march steps per slab */
    float light_steps;
    float reach;      /* the farthest the march goes, world units */
    float haze;       /* the distance over which cloud fades to the sky's colour */
    float sun;        /* sunlight's strength */
    float ambient;    /* the sky light's strength */
    float res;        /* the march's resolution, a fraction of the frame's */
    float lines;      /* the most lines it has, however large the frame */
    float unit;       /* on foot: world units per scene unit (the slab heights' scale) */
    float erode;      /* how much the detail noise eats the edges */
    float extinction; /* density to extinction */
    float keep_sky;   /* 1: over open sky, draw over the game's own sky, not a gradient */
    float tint_r, tint_g, tint_b; /* the clouds' albedo */
    float soft;       /* 1: blended 3D draws (the game's fog sprites) leave depth alone */
    float opacity;    /* the clouds' cover scaled, so the game's own sky and fog show through */
    float fog_fill;   /* 1: scenery fades into the clouds and sky behind it, not the game's fog colour */
    float smooth;     /* 1: the march's samples are averaged with their neighbours (SmoothShader) */
    float share;      /* a picture marches one sample in so many, 1, 2 or 4, and has the rest from those before (ResolveShader) */
    float grain;      /* how much the marched samples round one have to agree on having moved before it moves with them; below 0: never */
    float disc;       /* how much of a sun stands in the sky: its disc, its glow and the clouds' lit edges */
    float walls;      /* 1: banks of cloud where the world map's cloud walls stand (cloud_walls.cpp) */
    float beams;      /* 1: lamps' beams are light in the air, drawn after the clouds (light_beams.cpp) */
    float mist;       /* without banks: how much of the painted cloud over the picture is left while the ship is in a wall; 1: that and the sheets as the game has them */
    float cards;      /* 1: a handheld draws the tornadoes first and lays them among its clouds (CardShader); 0: one march with all their code. Read once */
    float split;      /* 1: the open sky is drawn apart from what stands before it, by a shorter shader (Open); 0: one draw */
};
/* The world map: the Little Jack flies between -150 and 150 (lbl_80349E04,
 * lbl_80349E00), above a sea of cloud and under open sky. The default elsewhere too. */
constexpr Tunables Default = {
    .deck_base = -2200.0f, .deck_top = -420.0f, .deck_cover = 0.82f, .deck_density = 1.0f,
    .cu_base = 900.0f, .cu_top = 2300.0f, .cu_cover = 0.35f, .cu_density = 0.8f,
    .shape = 4800.0f, .detail = 5.0f, .weather = 8400.0f, .wind = 12.0f,
    .steps = 56.0f, .light_steps = 5.0f, .reach = 30000.0f, .haze = 9000.0f,
    .sun = 0.8f, .ambient = 0.75f, .res = 0.5f, .lines = 600.0f, .unit = 1.0f, .erode = 0.35f,
    .extinction = 0.02f,
    .keep_sky = 0.0f, .tint_r = 1.0f, .tint_g = 1.0f, .tint_b = 1.0f, .soft = 0.0f, .opacity = 1.0f,
    .fog_fill = 1.0f, .smooth = 0.0f, .share = 4.0f, .grain = 1.0f, .disc = 1.0f, .walls = 0.0f, .beams = 1.0f,
    .mist = 0.4f, .cards = 1.0f, .split = 1.0f, /* each was given to DarkRift alone at first, and was 0 everywhere else */
};
/* The Dark Rift from inside (route 122): none of it. The game's own inside is tunnels and curtains of
 * painted cloud on every side, and a level sea of cloud stood in them up to the ship's masts and hid it at the
 * way in (Mac, 2026-12-26). SKIES_REAL_CLOUDS="opacity=0.75,soft=1" brings back what there was: the game's
 * dark, swirling sky, and storm cloud, tinted its purple, below the ship and round it, lit from straight overhead. */
constexpr int DarkRiftRoute = 122;
constexpr Tunables DarkRift = {
    .deck_base = -2600.0f, .deck_top = -500.0f, .deck_cover = 0.6f, .deck_density = 2.0f,
    .cu_base = 500.0f, .cu_top = 3200.0f, .cu_cover = 0.5f, .cu_density = 1.0f,
    .shape = 2400.0f, .detail = 3.0f, .weather = 7000.0f, .wind = 30.0f,
    .steps = 56.0f, .light_steps = 5.0f, .reach = 30000.0f, .haze = 8000.0f,
    .sun = 0.9f, .ambient = 0.6f, .res = 0.5f, .lines = 600.0f, .unit = 1.0f, .erode = 0.6f,
    .extinction = 0.02f,
    .keep_sky = 1.0f, .tint_r = 0.5f, .tint_g = 0.4f, .tint_b = 0.56f, .soft = 0.0f, .opacity = 0.0f,
    .fog_fill = 1.0f, .smooth = 0.0f, .share = 4.0f, .grain = 1.0f, .disc = 0.0f, .walls = 0.0f, .beams = 0.0f,
    .mist = 0.4f, .cards = 1.0f, .split = 1.0f,
};
/* Glacia (route 123) lies under the ice: no clouds and no weather there either. Its sky is a pale blue haze, blinding
 * white where Fina says how hard it is to see (me123c), and clouds took both away (Mac, 2026-12-26). */
constexpr int GlaciaRoute = 123;
/* The Great Silver Shrine (route 28) is above the planet, and its one open scene (me028a) has the game's own swirl of cloud round the planet:
 * clouds went over it and darkened it, and with --weather it rained there. Outside the windows of its walkway (me028b) is the same green, and the rest
 * are closed rooms (Mac, 2027-01-01). */
constexpr int SilverShrineRoute = 28;
/* Deep Sky (route 127) is under everything, a dark world of grey and brown cloud of the game's own. Ours stood as white sheets with holes in the vortex,
 * over the ship as it fades and in its room, where it rained as well, and with --weather the mud below was storm sky (me127a and me127b, Mac, 2027-01-01). */
constexpr int DeepSkyRoute = 127;
/* A ship battle (this route and up: ship_battle_running) has a painted sky of its own, sheets some 16,000 off that are drawn lit and
 * so not taken for one without --weather. The clouds were then marched before them, from a height left by the last place with a
 * sky, and hid the ships in grey (Draco's battle, 530: Mac, 2026-12-31, the same in 2.1.0 as in e8062a5f). */
constexpr int FirstShipBattleRoute = 500;
/* The intro: a new game's scenes from the first one to the way off Alfonso's ship, me201a, me200a, me101b and me101c, one after the other, and no
 * script leads back to them. With --weather neither storm nor clouds there, so the first the player sees is the game's own look: in rain
 * and a dark light it was taken for how the game is meant to look (Endymion, 2026-12-30). A battle leaves the route as it is. */
constexpr int IntroRoutes[] = {OpeningRoute, 200, 101};
Tunables t = Default;
int tuned_route = -1; /* the route t was chosen for */
bool tuned_weather;   /* and whether it was with the weather on */
/* SKIES_REAL_CLOUDS's settings, applied over each route's tunables. */
std::vector<std::pair<float Tunables::*, float>> overrides;

struct Tunable {
    const char *name;
    float Tunables::*field;
};
const Tunable tunables[] = {
    {"deck_base", &Tunables::deck_base}, {"deck_top", &Tunables::deck_top},
    {"deck_cover", &Tunables::deck_cover}, {"deck_density", &Tunables::deck_density},
    {"cu_base", &Tunables::cu_base},     {"cu_top", &Tunables::cu_top},
    {"cu_cover", &Tunables::cu_cover},   {"cu_density", &Tunables::cu_density},
    {"shape", &Tunables::shape},         {"detail", &Tunables::detail},
    {"weather", &Tunables::weather},     {"wind", &Tunables::wind},
    {"steps", &Tunables::steps},         {"light_steps", &Tunables::light_steps},
    {"reach", &Tunables::reach},         {"haze", &Tunables::haze},
    {"sun", &Tunables::sun},             {"ambient", &Tunables::ambient},
    {"res", &Tunables::res},             {"lines", &Tunables::lines},
    {"unit", &Tunables::unit},
    {"erode", &Tunables::erode},         {"extinction", &Tunables::extinction},
    {"keep_sky", &Tunables::keep_sky},   {"tint_r", &Tunables::tint_r},
    {"tint_g", &Tunables::tint_g},       {"tint_b", &Tunables::tint_b},
    {"soft", &Tunables::soft},           {"opacity", &Tunables::opacity},
    {"fog_fill", &Tunables::fog_fill},   {"smooth", &Tunables::smooth},
    {"share", &Tunables::share},
    {"grain", &Tunables::grain},
    {"disc", &Tunables::disc},
    {"walls", &Tunables::walls},         {"beams", &Tunables::beams},
    {"cards", &Tunables::cards},
    {"split", &Tunables::split},
    {"mist", &Tunables::mist},
};

/* A handheld's march: two thirds of the lines at 1080, half the steps, and smoothed. On the Odin 3 the desktop's took 21 ms of
 * GPU a picture at 1920x1080 and halved its rate (2026-12-25). Three light steps are too few: the clouds go pale.
 * It had 360 lines when no other look was on. An Odin 3 held 60 pictures a second with them, but an Odin 2 took 27 ms for the clouds alone and
 * soon kept 154, with a few pictures late each time it tried more; with 240 it takes 15 and keeps 171, and only the smallest wisps are weaker
 * (2026-12-29, 0548a31e). With weather fewer still: along the rocks' long flight 140 lines hold 60 pictures a second for most of the way, where 180 mostly fall to 30, and
 * look the same at normal size (2026-12-26, e4961785).
 * Half of the samples a picture, not a quarter: with so few lines the cloud sea flickered twice as much in flight with a quarter,
 * and a little less than before with half (Odin 2 and 3, 2026-12-29, dbbbbf64). */
void lighten(Tunables &tunables) {
    tunables.lines = skies_weather_enabled() ? 140.0f : 240.0f;
    tunables.steps = 28.0f;
    tunables.light_steps = 4.0f;
    tunables.smooth = 1.0f;
    tunables.share = 2.0f;
    tunables.grain = -1.0f; /* the smoothing takes the dots, and it flickers less without (Odin 2, 2026-12-29) */
}

/* Chooses the route's tunables, then SKIES_REAL_CLOUDS's overrides. */
void tune_for(int route, bool weather) {
    t = route == DarkRiftRoute ? DarkRift : Default;
    const bool intro = std::find(std::begin(IntroRoutes), std::end(IntroRoutes), route) != std::end(IntroRoutes);
    if (route == GlaciaRoute || route == SilverShrineRoute || route == DeepSkyRoute || route >= FirstShipBattleRoute || (weather && intro)) {
        t.opacity = 0.0f;
    }
    if (skies_handheld()) {
        lighten(t);
    }
    for (const auto &[field, value] : overrides) {
        t.*field = value;
    }
    t.steps = std::clamp(t.steps, 4.0f, 256.0f);
    t.light_steps = std::clamp(t.light_steps, 0.0f, 12.0f);
    t.lines = std::max(t.lines, 90.0f);
    tuned_route = route;
    tuned_weather = weather;
    /* Here, not at the start: the other looks may not be on yet then, and they change the lines. */
    static float told_lines, told_steps;
    if (enabled && (t.lines != told_lines || t.steps != told_steps)) {
        told_lines = t.lines;
        told_steps = t.steps;
        skies_log(SKIES_LOG_INFO, MODULE, "march: %.0f steps at %.2f size, %.0f lines at most, one sample in %.0f a picture", t.steps, t.res,
                  t.lines, t.share >= 4.0f ? 4.0f : t.share >= 2.0f ? 2.0f : 1.0f);
    }
}
float debug_view; /* SKIES_REAL_CLOUDS_DEBUG */

/* Game thread: the game's viewport, which the sky's far-plane draws narrow; whether
 * they are in effect; whether the projection is a perspective one; last frame's view
 * rotation (unit rows), for telling the sky's matrix. */
struct Viewport {
    float left, top, width, height, near, far;
    unsigned field;
    bool jitter;
};
Viewport game_viewport = {0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f, 1, false};
bool sky_depth;
/* The game's depth mode (GXSetZMode), whether its blend mode blends (GXSetBlendMode), and
 * whether a draw's depth writes are held off (Tunables::soft). */
struct ZMode {
    bool compare;
    int func;
    bool update;
};
ZMode game_zmode = {true, GX_LEQUAL, true};
bool blending;
bool soft_depth;
u32 clear_depth = 0xFFFFFF; /* the game's clear depth (GXSetCopyClear) */
bool frame_start = true; /* neither 3D nor the quad over the screen (fill) drawn yet this frame */
/* The fog colours the frame's fogged draws set (GXSetFog), with how often each was set:
 * the most frequent is the scene's (the world map's sky colour), which fogged scenery
 * fades toward. */
struct FogColour {
    GXColor colour;
    unsigned count;
};
constexpr int FogColours = 8;
FogColour fog_colours[FogColours];
int fog_colour_count;
bool filled_fog;                          /* the last tick's clouds had a fog fill */
float veil_shown = 1.0f, veil_away;       /* skies_real_clouds_veil */
float dissolving;                         /* skies_scene_dissolve: the share of the pixels left out now */
int dissolved_lately;                     /* frames for which each fog says so too, a list recorded in between being on its own */
bool sky_last_frame;     /* the last frame drew the sky */
bool perspective;
/* The perspective projection loaded last, and this frame's farthest-seeing one that a draw
 * wrote depth under (its far plane 0 while none has): see scene_projection. */
float loaded_projection[16];
float drawn_projection[16];
float drawn_far;
uint32_t rooms_drawn; /* those of `rooms` drawn since the last pass, a bit each */
uint32_t walls_drawn; /* and those whose wall was */
bool in_list, list_muted, list_large; /* skies_list_over_clouds */
bool list_writes;                     /* and a draw in it writes depth: skies_list_writes_no_depth */
bool sky_model;      /* inside a backdrop model's draw (src/engine/render/chunk_cpu.c) */
bool painted_cloud;  /* and that is one of painted_on_sky's clouds */
bool under_cloud;    /* and that is one of under_clouds */
bool field_model;    /* inside any model's draw through chunk_cpu_draw_model_plain */
unsigned sky_draws;  /* its primitives since the last post pass */
/* Whether a field's sky was all drawn before its sorted lists were played, this tick and the last (skies_lists_wait_for_clouds). */
bool lists_played, sky_after_lists, sky_passed, sky_before_lists;
unsigned sky_at_lists; /* sky_draws as they were played */
float last_rows[9]; /* last frame's view rotation, unit rows */
bool have_rows;

/* Whether this tick is in a room, by what it has drawn so far: one of `rooms`, a scene of indoor_scenes, a house of a town or one of places. */
bool in_room() {
    return (rooms_drawn & ~walls_drawn) != 0 || indoor_scene() != nullptr || skies_player_indoors != 0 || in_place();
}

/* Game thread: the route and world up the camera height was latched for, and that
 * height. It is latched on the first frame that draws a backdrop: a field's first frames
 * can carry a passing view (the Dark Rift's starts at the origin). */
int latched_route = -1;
int latched_up = -1;
float route_height;

constexpr uint32_t UniformSize = CloudUniformSize;
constexpr uint32_t FogFill = 75;                                 /* the uniform that turns the fog fill on */
constexpr uint32_t Steps = 52;                                    /* march.x */
constexpr uint32_t SunBreaks = 71;                                /* look2.w */
constexpr uint32_t WallMapVersion = 83;                          /* the walls' map's number, 0 for none */
constexpr uint32_t Turn = 84;                                    /* which samples the picture marches */
constexpr uint32_t Weather = UniformSize / 4 - WeatherFloats;    /* where the weather's begin (weather.hpp) */
constexpr uint32_t Rift = Weather + 43;                          /* rift.w */
constexpr uint32_t Tornadoes = Weather + 60;                     /* twisters */
constexpr uint32_t NoiseSize = 128;
constexpr uint32_t NoiseLevels = 5; /* halved down to 8 (HalveShader) */
constexpr uint32_t StateSize = CloudStateSize;
constexpr uint32_t BeforeSize = 80; /* ResolveShader's Before */

/* The walls' maps the pictures in hand are drawn with. A picture keeps its own by number, since a map's
 * middle is in its uniforms: the last few are held, on the GPU and off it. */
constexpr uint32_t WallMaps = 4;
std::shared_ptr<const WallMap> wall_maps[WallMaps]; /* with slot_mutex */

struct Payload {
    uint32_t slot;
    uint32_t wall_map; /* its version, 0 for none */
    aurora::gfx::Range uniforms;
    uint32_t width, height;
    uint32_t march_width, march_height;
    uint32_t across, down; /* the picture marches one sample in so many each way */
    uint32_t stormy; /* whether the picture has weather: the march with the storms */
    uint32_t lean;   /* whether that is the handheld's own (march_lean) */
    uint32_t twist;  /* whether a tornado can be in the picture (tornado_in_view) */
    uint32_t smooth; /* Tunables::smooth */
    uint32_t plain;  /* 1 where the composite needs none of its rarer code (CompositeShader's Plain), 2 where no sun or lightning either (Sunless) */
    uint32_t split;  /* Tunables::split: such a picture's open sky by a shader of its own */
    float near_edge; /* the depth at which the nearest fog of the tick begins, or -1: scenery before it by a shader of its own (Near) */
    aurora::gfx::Range before; /* ResolveShader's Before: the camera of the picture before */
    uint32_t number;           /* of the picture, one more than that one's */
};

/* Payload::plain, by Params. */
uint32_t composite_kind(const float *params) {
    /* A debug view (row2.w), snow and its dusting (snow.x and w) or the desert's heat (heat.x). */
    if (params[23] > 0.0f || params[Weather + 52] > 0.0f || params[Weather + 55] > 0.0f || params[Weather + 56] > 0.0f) {
        return 0;
    }
    /* The sun as with_sun has it (disc.w and weather.x), and the two strikes' brightness. */
    const bool sun = params[79] * (1.0f - params[Weather]) > 0.001f;
    const bool lightning = params[Weather + 23] > 0.0f || params[Weather + 31] > 0.0f;
    return params[Weather + 1] > 0.5f && !sun && !lightning ? 2 : 1;
}

/* Where the nearest of the tick's fogs begins (GXSetFog), in view units: `fog_from` this tick's so far, `fog_before` the last one's, which can
 * still be set, and `clear_to` what the tick's clouds go by, in its replays too. */
constexpr float NoFog = 1e9f;
float fog_from = NoFog, fog_before = NoFog, clear_to = NoFog;

/* Payload::near_edge, by Params: -1 where there is no telling, and outside a field of stones. One draw more costs every pixel of open sky a
 * look: by Sailors' Island 0.3 ms of an Odin 2's picture, where the stones' field saves 1.0 (2027-01-01). */
constexpr int ManyStones = 1000; /* a dense field has some 3,000 in sight */
float near_edge(const float *params) {
    const int stones = skies_fine_rocks_drawn();
    if (stones < ManyStones || clear_to <= 1.0f || clear_to >= NoFog || params[5] == 0.0f) {
        return -1.0f;
    }
    /* The other way round view_distance_of. A fog that counts a place's distance along the look, not the view's depth, begins nearer off
     * the picture's middle (GXSetFogRangeAdj): a quarter is taken off. */
    const float g = 1.0f - params[4] + params[5] / (clear_to * 0.75f);
    return std::clamp(params[6] > 0.5f ? 1.0f - g : g, 0.0f, 1.0f);
}

/* As many as the ink's: with --fps a tick makes several pictures (aurora's replays). */
constexpr uint32_t Slots = 16;
std::mutex slot_mutex;
struct Views {
    wgpu::TextureView color, depth, normal;
};
Views slot_views[Slots];
uint32_t next_slot;

wgpu::ComputePipeline noise_pipeline, halve_pipeline, sky_pipeline, march_pipeline, resolve_pipeline, smooth_pipeline;
/* The march with the weather's code, made when weather first draws: without it the march is a third of the work on a
 * software GPU, and 1.8 to 2.9 ms a picture less on the Odin 3 (fa0f72e7, 2026-12-26). Its driver has been odd about that: earlier the
 * same day the short march was the slower one there (34.7 ms against 27.0; why is unknown), so time both when the march changes. */
wgpu::ComputePipeline march_stormy;
/* A handheld's march with weather, without the code of the Dark Rift, the cloud walls and the sun breaking through a storm (Lean),
 * none of which it shows. The picture is the same. */
wgpu::ComputePipeline march_lean;
/* And the two for a picture that can have a tornado in it: the tornadoes alone (CardShader), and march_lean with them laid among its clouds
 * (carded_march). With SKIES_REAL_CLOUDS=cards=0 one march with all their code instead, as it was (real_clouds_tornado.hpp). */
wgpu::ComputePipeline cards_pipeline, march_carded, march_lean_twist;
/* The storms as a map from above (map_storms in the march's shader), before a march with weather. */
wgpu::ComputePipeline storm_map_pipeline;
wgpu::BindGroupLayout noise_layout, halve_layout, sky_layout, storm_map_layout, march_layout, resolve_layout, smooth_layout, composite_layout;
wgpu::ShaderModule composite_module, composite_plain_module, composite_sunless_module, open_module, open_sunless_module,
    near_module, beyond_module, near_sunless_module, beyond_sunless_module;
wgpu::Texture noise;
wgpu::TextureView noise_view;
wgpu::Sampler noise_sampler, nearest_sampler, linear_sampler; /* the last two stop at a texture's edge */
wgpu::Buffer state;
std::atomic<bool> new_sky; /* set by the game thread: the state is loaded_sky now (a save state was loaded) */
float loaded_sky[CloudStateSize / 4]; /* all 0: it begins again */
/* A march's samples: the clouds, those behind fogged scenery, how far each sample is, and what of the lightning passes, whether the sample
 * stays unsmoothed and how far its cloud is. */
struct Samples {
    uint32_t width, height;
    wgpu::TextureView cloud, behind, distance, front;
};
Samples part_marched; /* the part of them the picture has marched, when it isn't all */
Samples pictures[2];  /* all of them, of this picture and of the one before in turn */
uint32_t picture_now; /* which is this one's */
uint32_t last_number; /* Payload::number of the picture last marched */
Samples cards;        /* the tornadoes along each sample's ray (CardShader): cloud is their colour and what passes them, behind how far they are */
Samples smoothed;     /* what the smoothing makes: cloud and behind alone */
wgpu::Buffer no_before; /* a Before that says there is none */
/* The picture's, for what is drawn with it. */
wgpu::TextureView cloud_view, distance_view, behind_view, front_view;
wgpu::Texture wall_textures[WallMaps];
wgpu::TextureView wall_views[WallMaps], no_walls; /* 1x1 */
wgpu::TextureView rift_line_view; /* the Dark Rift's line, made with the first picture that has weather */
wgpu::TextureView storm_map_view; /* made with the first picture that has weather */
constexpr uint32_t StormMapSize = 512; /* as in the shader */
unsigned wall_versions[WallMaps];
wgpu::TextureView no_normals; /* 1x1, unfogged: before aurora's normal buffer exists */
bool noise_made;
aurora::gfx::EncoderTaskId task_type;
aurora::gfx::DrawTypeId draw_type;

/* Game thread: the last ticks' uniforms, for the replays between ticks (clouds_again),
 * each with the tick before's camera, which a replay's own camera is blended from. A
 * tick's replays run before the next tick's pass, so a few are plenty. */
struct Camera {
    float rows[9];   /* world to view, unit rows */
    float position[3];
    float scale;
    int route;
};
/* What moves in a tick's sky besides the camera: the clouds' clock (uniform 7), and the weather's
 * level, slabs and storms (the first 20 of its uniforms). */
constexpr int CumulusCover = 46; /* cu_cover's place in the uniforms */
constexpr int MovingWeather = 20;
struct Moving {
    float seconds;
    float weather[MovingWeather];
};
struct KeptTick {
    float params[UniformSize / 4];
    Camera before; /* the tick before's camera */
    Moving moving; /* and its sky */
    bool paired;   /* the tick before drew the clouds in the same route */
};
constexpr uint32_t Kept = 4;
KeptTick kept_ticks[Kept];
int eased; /* skies_real_clouds_ease: by how many steps the march is coarser */

/* A handheld has two steps with weather and four without, where the march starts from more lines (lighten). */
int eased_most() {
    return skies_handheld() && skies_weather_enabled() ? 2 : 4;
}

/* What the march keeps of its lines: a handheld's 140 with weather become 120 and 100, its 240 without 206, 171, 137 and 103;
 * a computer's go down to half in four steps. The steps past the most are those of a look switched since. */
float ease_share() {
    return 1.0f - float(std::min(eased, eased_most())) / (skies_handheld() ? 7.0f : 8.0f);
}
float cover_now; /* skies_real_clouds_cover: set by each picture's submit */
float picture_params[UniformSize / 4]; /* skies_real_clouds_picture: the same */
uint32_t pictures_begun;               /* Payload::number of the last */
bool march_whole;                      /* the next picture marches all its samples: a save state was loaded */
unsigned picture_frame;                /* the game's frame it was drawn in */
bool pictured;
uint32_t next_kept;
Camera last_camera;
Moving last_moving;
unsigned last_camera_frame = ~0u;
float last_height;                     /* the camera's, in the last tick with a sky */
unsigned field_frame, field_sky_frame; /* the last tick outside a battle, and the last of those with a sky */

/* Shared by the passes: the uniforms and the sky state. */
const char *const Common = R"(
struct Params {
    proj: vec4f,   // m00, m11, m02, m12 of the perspective projection
    depth: vec4f,  // m22, m23, reversed (0 or 1), seconds
    size: vec4f,   // frame width, height; march width, height
    row0: vec4f,   // world to view rotation, rows (unit), and the view's scale
    row1: vec4f,   // ..., the route's base height (on foot)
    row2: vec4f,   // ..., debug view
    cam: vec4f,    // the camera's world position, route
    up: vec4f,     // world up (unit), far plane (view units)
    sun: vec4f,    // the sun's direction, world (unit), strength
    sunc: vec4f,   // the sun's colour, ambient strength
    deck: vec4f,   // the cloud sea: base, top, cover, density (world altitudes)
    cu: vec4f,     // the cumulus layer: base, top, cover, density
    scale: vec4f,  // shape period, detail frequency, weather period, wind
    march: vec4f,  // steps, light steps, reach, haze
    misc: vec4f,   // whether the sky was drawn this frame, the sky's depth, erode, extinction
    wrap: vec4f,   // the shape's and the weather's periods along the two horizontal axes
    look: vec4f,   // the clouds' albedo, whether open sky keeps the game's sky
    look2: vec4f,  // the clouds' opacity, how near the horizon the sun is, whether this is a battle
                   // in the open whose sky the clouds don't know (weather only), how much the sun
                   // breaks through a storm (weather only; 0: not at all)
    fog: vec4f,    // the scene's fog colour, whether fogged scenery fades into the clouds behind it
    disc: vec4f,   // the way to the sun itself, world (unit), how much of it there is (0: none drawn)
    walls: vec4f,  // the map of the world map's cloud walls (cloud_walls.cpp): its middle on the horizontal
                   // axes, how far off the banks end, its number (0: none)
    turn: vec4f,   // which of the march's samples this picture's are: one in x across and one in y down, from z, w on
    // The weather (--weather, src/features/worldmap/weather.cpp); all 0 without it.
    weather: vec4f,    // how deep in a storm the camera is, whether there is weather (2: seen from a room), the storm
                       // everywhere, the rain seen falling from far cloud
    front: vec4f,      // the world's wrap along the two horizontal axes (0: none), a storm cloud's
                       // base and top (altitudes)
    storms: array<vec4f, 3>,       // each storm: its centre on the horizontal axes, radius, strength
    strikes: array<Strike, 2>,
    night: vec4f,      // a region of lasting darkness (Valua): its centre on the horizontal axes, radius, strength
    rift: vec4f,       // the Dark Rift: the middle of the ring of walls with the ways in, how far from its walls
                       // the darkness reaches, strength
    eyes: array<vec4f, 2>, // the ways into it: the middle of the game's swirl (world), its radius (0: none)
    snow: vec4f,       // how hard it snows, whether its dusting is uneven, the size of that pattern, how much is dusted
    heat: vec4f,       // how hot the air shimmers (Nasr's desert), 0 to 1; where the desert is (y, z) and how far out it reaches
    twisters: array<vec4f, 10>, // tornadoes: where (the horizontal axes), how wide under the cloud, how much of it there is (0: none)
    ceiling: vec4f,    // the storm they all hang from: its middle, how far out it goes, how much of it there is (0: no tornado)
};
struct Strike {
    at: vec4f,     // where in the cloud the lightning is (world), its brightness now
    form: vec4f,   // its seed, the altitude its bolt reaches down to, whether it has one, how far it lights
};
struct State {
    route: f32,    // the route the colour was taken in
    spare: vec3f,
    sky: vec4f,    // the sky's average colour (smoothed), and whether it was seen
    seen: vec4f,   // whether the sky was drawn this frame, the grid's sky samples
};

fn view_distance_of(d: f32) -> f32 {
    let g = select(d, 1.0 - d, p.depth.z > 0.5);
    if (g >= p.misc.y - 2e-7) {
        return 1e30;
    }
    return 1.0 / max(-(1.0 - p.depth.x - g) / p.depth.y, 1e-6);
}

fn luma(c: vec3f) -> f32 {
    return dot(c, vec3f(0.299, 0.587, 0.114));
}

// The two horizontal world axes (the ones that aren't up) of a world vector.
fn horizontal(w: vec3f) -> vec2f {
    let a = abs(p.up.xyz);
    if (a.y > 0.5) {
        return w.xz;
    }
    if (a.z > 0.5) {
        return w.xy;
    }
    return w.yz;
}

// How far out from a storm's edge the sky builds up to it, and how much of a storm that is.
const BuildUp = 2200.0;
const BuiltUp = 0.42;

// A storm's share at a distance t along a ray. The world comes round, and a storm with it: only the
// nearest of its images stands there, its cloud, its rain and its shadow alike.
fn storm_seen(storm: f32, t: f32) -> f32 {
    return mix(storm, p.weather.z, smoothstep(10500.0, 13500.0, t) * step(1.0, p.front.x));
}

// How deep in the lasting darkness (Valua) a point of the horizontal axes lies, 0 to 1.
fn dark_at(at: vec2f) -> f32 {
    if (p.night.w <= 0.0) {
        return 0.0;
    }
    var d = at - p.night.xy;
    if (p.front.x > 0.0) {
        d -= p.front.xy * round(d / p.front.xy);
    }
    return p.night.w * (1.0 - smoothstep(0.45, 1.05, length(d) / p.night.z));
}

// How much of that darkness a ray has crossed by a point `t` along it: 0 before its middle, and 1 well past it.
fn dark_across(o: vec2f, along: vec2f, t: f32) -> f32 {
    if (p.night.w <= 0.0) {
        return 0.0;
    }
    var to = p.night.xy - o;
    if (p.front.x > 0.0) {
        to -= p.front.xy * round(to / p.front.xy);
    }
    let flat_ray = max(length(along), 1e-3);
    let middle = dot(to, along) / flat_ray;
    let aside = length(to - along / flat_ray * middle);
    return p.night.w * (1.0 - smoothstep(0.20, 1.20, aside / p.night.z)) * smoothstep(0.0, 0.8, (t * flat_ray - middle) / p.night.z) *
           step(0.0, middle);
}

// Whether the sun may break through over a point of the horizontal axes: not in the sky over that darkness, nor in the storm round it,
// which one sees behind the land from every side.
fn sun_may(at: vec2f) -> f32 {
    if (p.night.w <= 0.0) {
        return 1.0;
    }
    return 1.0 - p.night.w * (1.0 - smoothstep(1.1, 1.5, night_away(at) / p.night.z));
}

// How far the middle of the lasting darkness is from a point of the horizontal axes, the world coming round.
fn night_away(at: vec2f) -> f32 {
    return length(to_night(at));
}

fn to_night(at: vec2f) -> vec2f {
    let d = p.night.xy - at;
    return select(d, d - p.front.xy * round(d / p.front.xy), p.front.x > 0.0);
}

// Whether the sun may break through along a look from the camera: not where that darkness is ahead, however far beyond or
// beside it. A gleam on the horizon past Valua took its night away as much as one over it (Mac, 2026-12-26, 1fc5c75b).
// Far off the haze has it, and the sun is free.
var<private> sun_ahead: f32 = 1.0; // of the ray march_span last began

fn sun_toward(dir: vec3f) -> f32 {
    if (p.night.w <= 0.0) {
        return 1.0;
    }
    let here = horizontal(p.cam.xyz);
    let to = to_night(here);
    let away = length(to);
    let ahead = dot(to, horizontal(dir)) / max(away * length(horizontal(dir)), 1e-3);
    return sun_may(here) * (1.0 - p.night.w * smoothstep(0.35, 0.72, ahead) * (1.0 - smoothstep(5500.0, 7000.0, away)));
}

const Lightning = vec3f(0.74, 0.82, 1.0);

// The light a storm leaves, from the brightness of the sky it hides. A dim sky (dusk, a sunset
// scene) loses less of it than a bright one, or the scene would go black.
fn storm_sky() -> f32 {
    return pow(max(luma(st.sky.rgb), 0.0), 0.6);
}

// As storm_sky, `dark` deep in the lasting darkness: the same dim light whatever sky it hides.
fn storm_sky_in(dark: f32) -> f32 {
    return mix(storm_sky(), min(storm_sky(), 0.13), dark);
}

// The glow of furnaces and lamps under that darkness, the only warm light there.
const Ember = vec3f(1.0, 0.50, 0.17);

// The view-space direction through a frame uv.
fn view_ray(uv: vec2f) -> vec3f {
    let ndc = vec2f(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0);
    return normalize(vec3f((ndc.x + p.proj.z) / p.proj.x, (ndc.y + p.proj.w) / p.proj.y, -1.0));
}

fn to_world(v: vec3f) -> vec3f {
    return v.x * p.row0.xyz + v.y * p.row1.xyz + v.z * p.row2.xyz;
}

// The sky draws at the far plane (skies_real_clouds_sky_model).
fn is_sky(d: f32) -> bool {
    return d >= 1e29;
}

// How much of a pixel the fog of the draw that wrote it covers, from aurora's normal
// target (its vector's length is 1 - fog; aurora::gfx::ResolvedTargets). 0 without the
// fog fill.
fn fog_of(n: vec4f) -> f32 {
    if (p.fog.w < 0.5) {
        return 0.0;
    }
    return 1.0 - min(length(n.xyz * 2.0 - 1.0), 1.0);
}

// What the falling snow lays over what is `away` units off, premultiplied: in boxes of flakes of half a side `box`, `hard` as it falls.
const SnowBox = 3.125; // a box for a unit of p.snow.z, on the world map
fn snow_before(away: f32, box: f32, hard: f32) -> vec4f {
    let lost = (1.0 - exp(-away / (box * 70.0))) * 0.55 * min(hard, 1.0);
    return vec4f(max(storm_sky(), 0.62) * vec3f(0.80, 0.86, 0.94) * lost, lost);
}

// How much of the scenery a fog hides goes: 1 where the last of it does. What the game's fog colour leaves there is no
// land but a pale shape, since not every draw is fogged with the colour the clouds know (p.fog).
fn lost_in(fog: f32) -> f32 {
    return smoothstep(0.86, 0.96, fog) * step(98.5, p.cam.w) * step(p.cam.w, 99.5);
}

// How dark the world map's fog is: 1 where it is Valua's, 0 in every fairer one, and off the world map.
fn murk() -> f32 {
    return (1.0 - smoothstep(0.22, 0.40, luma(p.fog.rgb))) * step(98.5, p.cam.w) * step(p.cam.w, 99.5);
}

// How much of the scenery at a view distance goes in the mist over the sea of cloud: land half lost in a dark fog, which is
// Valua's, melts away from its foot. Its underside hangs at -103 to -177, well over the sea. The game hid that in haze as dark
// as the fog; before the pale sea it was a hard grey edge (Mac, 2026-12-26, 39b0c5e0). It comes on over most of the fog's own
// range: from a fifth to a half of it, the far part of a cliff was white beside a near part still black (8db27bd2).
fn misted(fog: f32, uv: vec2f, vd: f32) -> f32 {
    let dark = murk();
    if (fog < 0.08 || dark <= 0.0) {
        return 0.0;
    }
    let ray = view_ray(uv);
    let alt = dot(p.cam.xyz + to_world(ray) * (vd / max(-ray.z, 1e-4) / p.row0.w), p.up.xyz);
    return dark * smoothstep(0.08, 0.72, fog) * (1.0 - smoothstep(-150.0, -20.0, alt));
}

// The view distance of a pixel, given its depth and aurora's normal target there: on the world map what the fog hides wholly is
// open sky. The game cut its scenery off at 1,200 units; under the one far plane (skies_depth_far) all beyond is drawn, and
// lightning stopped at a rock nobody could see (Mac, 2026-12-26, 21987750).
fn distance_seen(d: f32, n: vec4f) -> f32 {
    return select(view_distance_of(d), 1e30, lost_in(fog_of(n)) >= 1.0);
}

// The clean gradient that replaces the game's sky behind the clouds, in its colour; far
// cloud fades into it too, so no line shows where the march ends.
fn sky_toward(dir: vec3f) -> vec3f {
    let low = p.look2.y * (1.0 - 0.9 * p.weather.x);
    let h = max(dot(dir, p.up.xyz), 0.0);
    // The clock turns the game's blue sky to dusk by a multiplier, which leaves it brown:
    // with the sun low the sky overhead is a deep blue of the same brightness.
    var sky = mix(st.sky.rgb, luma(st.sky.rgb) * vec3f(0.66, 0.80, 1.45), 0.85 * low);
    let dark = dark_at(horizontal(p.cam.xyz));
    sky = mix(sky, storm_sky_in(dark) * vec3f(0.29, 0.36, 0.46), p.weather.x); // under a storm
    let zenith = sky * vec3f(0.78, 0.86, 1.0);
    let horizon = mix(sky, vec3f(1.0), 0.35 * (1.0 - 0.6 * low) * (1.0 - 0.75 * p.weather.x) * (1.0 - dark)) +
                  Ember * 0.05 * dark;
    let clear = mix(horizon, zenith, pow(h, 0.45));
    // The low sun's colour along the horizon, most toward it. Its faint part is added as
    // light, not mixed in as paint, which would go through grey on its way to the blue.
    let toward = max(dot(dir, p.sun.xyz), 0.0);
    let glow = low * exp(-3.5 * h) * (0.35 + 0.65 * toward * toward * toward);
    let lit = 1.0 - (1.0 - clear) * (1.0 - min(p.sunc.rgb, vec3f(1.0)) * glow);
    let day = mix(lit, p.sunc.rgb, 0.85 * glow * glow);
    // Low behind the lasting darkness the sky is dark too, or it shows as a pale band between its cloud and the sea.
    let across = dark_across(horizontal(p.cam.xyz), horizontal(dir), 1e6) * (1.0 - smoothstep(0.04, 0.30, h));
    return mix(day, storm_sky_in(1.0) * vec3f(0.44, 0.45, 0.50), 0.85 * across);
}

fn sky_gradient(uv: vec2f) -> vec3f {
    return sky_toward(normalize(to_world(view_ray(uv))));
}

// Which size of the noise a look takes, by how far apart the picture's samples are out there: a handheld's few lines are 0.006 of the
// distance apart, and from 1,500 on that is more than a texel of the finest noise. So each sample had texels of its own to fetch, which was
// most of what its march cost (Odin 2 and 3, 2026-12-29, 84b3be9e). texel: how many units one of the whole noise's covers there.
var<private> apart_there: f32 = 0.0; // how far apart two samples are where the march is; 0 on a computer, whose many lines are closer than the texels
fn noise_lod(texel: f32) -> f32 {
    return log2(max(apart_there / texel, 1.0));
}
// The noise that says where clouds are and their rough shape has no cell under eight texels: one size smaller shows the same.
fn rough_lod(texel: f32) -> f32 {
    return select(0.0, noise_lod(texel) + 1.0, apart_there > 0.0);
}
fn samples_apart(t: f32) -> f32 {
    return 2.0 * t / (abs(p.proj.y) * p.size.w);
}
)";

/* The cloud noise: R Perlin-Worley (shape), G B A Worley fbm at rising frequencies.
 * Every octave tiles at the texture's edge. */
const char *const NoiseShader = R"(
@group(0) @binding(0) var noise_out: texture_storage_3d<rgba8unorm, write>;

fn hash3(q: vec3u) -> vec3f {
    var v = q * 1664525u + 1013904223u;
    v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
    v ^= v >> vec3u(16u);
    v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
    return vec3f(v) * (1.0 / 4294967295.0);
}

fn cell(c: vec3i, period: i32, seed: u32) -> vec3u {
    return vec3u(((c % period) + period) % period) + vec3u(seed * 131u, seed * 71u, seed * 37u);
}

fn worley(q: vec3f, period: i32) -> f32 {
    let id = vec3i(floor(q));
    let f = fract(q);
    var d = 1.0;
    for (var z = -1; z <= 1; z++) {
        for (var y = -1; y <= 1; y++) {
            for (var x = -1; x <= 1; x++) {
                let o = vec3i(x, y, z);
                let r = hash3(cell(id + o, period, u32(period)));
                let diff = vec3f(o) + r - f;
                d = min(d, dot(diff, diff));
            }
        }
    }
    return 1.0 - clamp(sqrt(d), 0.0, 1.0);
}

fn grad_noise(q: vec3f, period: i32) -> f32 {
    let i = vec3i(floor(q));
    let f = fract(q);
    let u = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
    var n: array<f32, 8>;
    for (var k = 0; k < 8; k++) {
        let o = vec3i(k & 1, (k >> 1) & 1, (k >> 2) & 1);
        let g = normalize(hash3(cell(i + o, period, 977u)) * 2.0 - 1.0 + vec3f(1e-4));
        n[k] = dot(g, f - vec3f(o));
    }
    let x0 = mix(n[0], n[1], u.x);
    let x1 = mix(n[2], n[3], u.x);
    let x2 = mix(n[4], n[5], u.x);
    let x3 = mix(n[6], n[7], u.x);
    return mix(mix(x0, x1, u.y), mix(x2, x3, u.y), u.z);
}

fn remap(v: f32, lo: f32, hi: f32, a: f32, b: f32) -> f32 {
    return a + (v - lo) / (hi - lo) * (b - a);
}

@compute @workgroup_size(4, 4, 4)
fn make_noise(@builtin(global_invocation_id) id: vec3u) {
    let q = (vec3f(id) + 0.5) / 128.0;
    var perlin = grad_noise(q * 4.0, 4) * 0.5 + grad_noise(q * 8.0, 8) * 0.25 + grad_noise(q * 16.0, 16) * 0.125;
    perlin = clamp(perlin * 0.9 + 0.5, 0.0, 1.0);
    let w4 = worley(q * 4.0, 4);
    let w8 = worley(q * 8.0, 8);
    let w16 = worley(q * 16.0, 16);
    let w32 = worley(q * 32.0, 32);
    let w64 = worley(q * 64.0, 64);
    let low = w4 * 0.625 + w8 * 0.25 + w16 * 0.125;
    let shape = clamp(remap(perlin, low - 1.0, 1.0, 0.0, 1.0), 0.0, 1.0);
    textureStore(noise_out, id, vec4f(shape, low, w8 * 0.625 + w16 * 0.25 + w32 * 0.125,
                                      w16 * 0.625 + w32 * 0.25 + w64 * 0.125));
}
)";

/* The noise at half the size, from the size before: for looks at cloud far off (noise_lod). */
const char *const HalveShader = R"(
@group(0) @binding(0) var half_out: texture_storage_3d<rgba8unorm, write>;
@group(0) @binding(1) var whole: texture_3d<f32>;

@compute @workgroup_size(4, 4, 4)
fn halve(@builtin(global_invocation_id) id: vec3u) {
    if (any(id >= textureDimensions(half_out))) {
        return;
    }
    var sum = vec4f(0.0);
    for (var k = 0u; k < 8u; k++) {
        sum += textureLoad(whole, id * 2u + vec3u(k & 1u, (k >> 1u) & 1u, k >> 2u), 0);
    }
    textureStore(half_out, id, sum / 8.0);
}
)";

/* Once a frame: the sky's average colour (the ambient light), from its pixels on a
 * grid, kept from frame to frame in the state buffer. */
const char *const SkyShader = R"(
@group(0) @binding(0) var color_tex: texture_2d<f32>;
@group(0) @binding(1) var depth_tex: texture_2d<f32>;
@group(0) @binding(2) var<uniform> p: Params;
@group(0) @binding(3) var<storage, read_write> st: State;

@compute @workgroup_size(1)
fn sky_colour() {
    var colour = vec3f(0.0);
    var seen = 0;
    for (var i = 0; i < 24; i++) {
        for (var k = 0; k < 16; k++) {
            let uv = vec2f((f32(i) + 0.5) / 24.0, (f32(k) + 0.5) / 16.0);
            let c = vec2i(uv * p.size.xy);
            // Open sky well above the horizon: the game paints its cloud walls (dark,
            // on Crescent Isle) round the horizon.
            let up = dot(normalize(to_world(view_ray(uv))), p.up.xyz);
            if (up > 0.15 && view_distance_of(textureLoad(depth_tex, c, 0).r) >= 1e29) {
                colour += textureLoad(color_tex, c, 0).rgb;
                seen++;
            }
        }
    }
    if (st.route != p.cam.w) {
        st.route = p.cam.w;
        st.sky = vec4f(0.55, 0.68, 0.85, 0.0);
    }
    if (seen >= 8 && p.misc.x > 0.5) {
        let c = colour / f32(seen);
        st.sky = vec4f(select(mix(st.sky.rgb, c, 0.1), c, st.sky.a == 0.0), 1.0);
    }
    st.seen = vec4f(p.misc.x, f32(seen), 0.0, 0.0);
}
)";

const char *const MarchShader = R"(
@group(0) @binding(0) var depth_tex: texture_2d<f32>;
@group(0) @binding(1) var noise_tex: texture_3d<f32>;
@group(0) @binding(2) var noise_smp: sampler;
@group(0) @binding(3) var<uniform> p: Params;
@group(0) @binding(4) var<storage, read_write> st: State;
@group(0) @binding(5) var cloud_out: texture_storage_2d<rgba16float, write>;
@group(0) @binding(6) var dist_out: texture_storage_2d<r32float, write>;
@group(0) @binding(7) var normal_tex: texture_2d<f32>;
@group(0) @binding(8) var behind_out: texture_storage_2d<rgba16float, write>;
@group(0) @binding(9) var front_out: texture_storage_2d<rgba16float, write>;
@group(0) @binding(10) var wall_tex: texture_2d<f32>;
@group(0) @binding(11) var rift_tex: texture_2d<f32>;
@group(0) @binding(12) var storm_tex: texture_2d<f32>;
@group(0) @binding(13) var storm_out: texture_storage_2d<rgba16float, write>;

// Whether there is weather. Stormy is a constant in front of this source (make_module): the march without
// weather is a pipeline of its own, which has none of the storms' code (see march_stormy).
fn weathered() -> bool {
    return Stormy && p.weather.y > 0.5;
}

// How strong the Dark Rift is, how much the sun breaks through a storm, and whether the march is a handheld's (tune_for), which
// can't afford as many steps. Lean is a constant too: a handheld's own march, without the code of what it never shows
// (march_lean).
fn rift_strength() -> f32 {
    if (!Stormy || Lean) {
        return 0.0;
    }
    return p.rift.w;
}
fn sun_breaks() -> f32 {
    if (!Stormy || Lean) {
        return 0.0;
    }
    return p.look2.w;
}
fn is_brisk() -> bool {
    return Lean || p.march.x < 40.0;
}

// How far a point of the horizontal axes is from the middle of the nearest dark wall, the Dark Rift's: walls of black
// cloud that run for tens of thousands of units over the world map (cloud_walls.cpp). It tells no more than RiftFar.
const RiftFar = 2600.0;
fn rift_line(at: vec2f) -> f32 {
    if (rift_strength() <= 0.0) {
        return RiftFar;
    }
    return textureSampleLevel(rift_tex, noise_smp, at / max(p.front.xy, vec2f(1.0)), 0.0).x;
}

// From the middle of the ring with the ways in to a point: the way there, and in z how deep in the rift's
// darkness the point lies, 0 to 1.
const RiftSeen = 13000.0; // how far off its walls show, as far as the dark they cast on the clouds (march_layer): nearer, that lay there without them
const RiftRing = 790.0; // the ring's air is black this far out
fn rift_middle(at: vec2f) -> vec2f {
    return rift_wrapped(at - p.rift.xy);
}
fn rift_wrapped(d: vec2f) -> vec2f {
    return select(d, d - p.front.xy * round(d / max(p.front.xy, vec2f(1.0))), p.front.x > 0.0);
}

// How much of the Dark Rift is hidden at a point by the snow that falls before it. It passes 900 units behind Glacia, whose sky
// and sea were black by day, and the land in the fog before it stood out grey (Mac, 2026-12-26, 6db4a296 and 28465818).
const SnowHides = 2000.0;
fn snowed_in(at: vec2f) -> f32 {
    if (p.snow.x <= 0.0) {
        return 0.0;
    }
    return smoothstep(0.0, 0.75, sqrt(p.snow.x)) * smoothstep(700.0, SnowHides, distance(at, horizontal(p.cam.xyz)));
}
// What is left of the rift there. The two that hide it, this and its own strength (weather.cpp), come on together: one of them is
// enough, and both at once let the black sky go in 1.4 s, as if a light were turned up (Mac, 2026-12-27, fc8893d9).
fn rift_left(at: vec2f) -> f32 {
    return min(rift_strength(), 1.0 - snowed_in(at));
}

fn rift_from(at: vec2f) -> vec3f { // z is quicker from storms_over(at)
    if (rift_strength() <= 0.0) {
        return vec3f(1.0, 0.0, 0.0);
    }
    let d = rift_middle(at);
    let away = rift_line(at + 240.0 * sin(at.yx / vec2f(610.0, 830.0)));
    return vec3f(d, rift_left(at) * max(1.0 - smoothstep(0.2, 1.0, away / p.rift.z), 1.0 - smoothstep(0.9, 1.4, length(d) / RiftRing)));
}

// How little of the day's light is left at a point: Valua's darkness or the rift's.
fn gloom_at(at: vec2f) -> f32 {
    return max(dark_at(at), 0.92 * storms_over(at).z);
}

// The rift's black is violet, where Valua's is a storm's grey.
const RiftLight = vec3f(1.02, 0.80, 1.30);

// How much of a storm stands over a point of the horizontal axes, 0 to 1. Its edge is ragged, and
// round it the fair clouds grow thicker, taller and greyer toward it.
fn storm_at(at: vec2f) -> f32 {
    return storms_over(at).x;
}
fn found_storm(at: vec2f) -> f32 {
    let h = ragged(at);
    var s = storm_alone(h);
    if (rift_strength() > 0.0) {
        // One stands over the Dark Rift, all along it.
        let away = rift_line(h);
        // Over Nasr's desert it keeps to the wall itself, so that the sun gets at the sand.
        let dry = dry_at(at);
        s = max(s, rift_strength() * mix(BuiltUp * (1.0 - smoothstep(400.0, RiftFar, away)) * (1.0 - dry), 1.0, 1.0 - smoothstep(450.0, mix(1150.0, 700.0, dry), away)));
    }
    return s;
}

// How much Nasr's desert keeps the Dark Rift's storm off a point, 0 to 1.
fn dry_at(at: vec2f) -> f32 {
    return 1.0 - smoothstep(0.55 * p.heat.w, max(p.heat.w, 1.0), length(rift_wrapped(at - p.heat.yz)) + step(p.heat.w, 0.0));
}

const Ragged = 620.0; // the farthest along an axis
fn ragged(at: vec2f) -> vec2f {
    return at + 430.0 * sin(at.yx / vec2f(710.0, 930.0) + vec2f(1.0, 2.6)) + 190.0 * sin(at.yx / vec2f(233.0, 287.0));
}

// Whether there is a tornado at all, in the picture or not: the storm it hangs from is wide.
fn twisting() -> bool {
    return weathered() && p.ceiling.w > 0.0;
}

// The storm cloud the tornadoes hang from, as storm_alone.
fn twister_cloud(h: vec2f) -> f32 {
    return p.ceiling.w * (1.0 - smoothstep(0.6, 1.0, distance(h, p.ceiling.xy) / p.ceiling.z));
}

// As storm_at at a point already `ragged`, without the storm over the Dark Rift.
fn storm_alone(h: vec2f) -> f32 {
    var s = p.weather.z;
    for (var i = 0; i < 3; i++) {
        let c = p.storms[i];
        if (c.w > 0.0) {
            var d = h - c.xy;
            if (p.front.x > 0.0) {
                d -= p.front.xy * round(d / p.front.xy);
            }
            let away = length(d);
            let built = 1.0 - smoothstep(0.55 * c.z, c.z + BuildUp, away);
            s = max(s, c.w * mix(BuiltUp * built, 1.0, 1.0 - smoothstep(0.6, 1.0, away / c.z)));
        }
    }
    if (twisting()) {
        s = max(s, twister_cloud(h));
    }
    return s;
}

// How near a ray comes to a storm, but for the Dark Rift's, between t0 and t1: 1 within `reach` of a storm's edge, 0 from 900 further out.
// Beyond the nearest of a storm's images others may stand, ahead along the ray.
fn storm_near(o: vec2f, along: vec2f, t0: f32, t1: f32, reach: f32) -> f32 {
    var near = 0.0;
    let flat2 = max(dot(along, along), 1e-6);
    for (var i = 0; i < 3; i++) {
        let c = p.storms[i];
        if (c.w <= 0.0) {
            continue;
        }
        var d = c.xy - o;
        var images = 1;
        if (p.front.x > 0.0) {
            d -= p.front.xy * round(d / p.front.xy);
            images = 4;
        }
        for (var k = 0; k < images; k++) {
            let to = d + select(vec2f(0.0), sign(along), vec2<bool>((k & 1) != 0, (k & 2) != 0)) * p.front.xy;
            let away = length(to - along * clamp(dot(to, along) / flat2, t0, t1));
            near = max(near, 1.0 - smoothstep(c.z + reach, c.z + reach + 900.0, away));
        }
    }
    if (twisting()) {
        let c = p.ceiling;
        let to = c.xy - o;
        let away = length(to - along * clamp(dot(to, along) / flat2, t0, t1));
        near = max(near, 1.0 - smoothstep(c.z + Ragged, c.z + Ragged + 900.0, away)); // no lesser cloud stands round this one
    }
    return near;
}

// As storm_near, of the storm over the Dark Rift.
fn rift_near(o: vec2f, along: vec2f, t0: f32, t1: f32) -> f32 {
    var near = 0.0;
    if (rift_strength() > 0.0) {
        for (var k = 0; k < 6; k++) { // each tells of RiftFar round it
            let at = array<f32, 6>(0.0, 2200.0, 4600.0, 7400.0, 10400.0, 13400.0)[k] / max(length(along), 1e-3);
            near = max(near, 1.0 - smoothstep(0.7 * RiftFar, RiftFar, rift_line(o + along * clamp(at, t0, t1))));
        }
    }
    return near;
}

// How dark a storm makes the cloud sea under a point: as storm_at, but its shadow has no edge.
fn storm_shadow(at: vec2f) -> f32 {
    return storms_over(at).y;
}
fn found_shadow(at: vec2f) -> f32 {
    var s = p.weather.z;
    for (var i = 0; i < 3; i++) {
        let c = p.storms[i];
        if (c.w > 0.0) {
            var d = at + 330.0 * sin(at.yx / vec2f(910.0, 1130.0)) - c.xy;
            if (p.front.x > 0.0) {
                d -= p.front.xy * round(d / p.front.xy);
            }
            let k = 1.0 - smoothstep(0.25, 1.7, length(d) / c.z);
            s = max(s, c.w * k * k * (3.0 - 2.0 * k) * 0.9);
        }
    }
    if (rift_strength() > 0.0) {
        s = max(s, rift_strength() * (1.0 - smoothstep(300.0, 1700.0, rift_line(at + 330.0 * sin(at.yx / vec2f(910.0, 1130.0))))));
    }
    if (twisting()) {
        s = max(s, 0.8 * twister_cloud(at));
    }
    return s;
}

// The storms round the camera as a map from above, worked out once a picture (map_storms): how much of one stands over a point,
// how dark it makes the cloud sea, and how deep in the rift's darkness it lies. Every step of every ray asks for the first or the
// second, some fifty million times a picture, which was a fifth of the march (Mac, 2026-12-29, d85926b1). It is far finer than the
// storms' edges, and reaches past where they are lost in the haze (storm_seen).
const StormMapSize = 512.0;
const StormMapTexel = 55.0;
fn storm_map_corner() -> vec2f {
    return (floor(horizontal(p.cam.xyz) / StormMapTexel) - 0.5 * StormMapSize) * StormMapTexel;
}
fn storms_over(at: vec2f) -> vec3f {
    // Off the world map one storm stands still, and no haze hides it. And a handheld's chip has the three storms sooner from their
    // places than from the map: with it the march took 15.6 ms for 12.3 at a storm on an Odin 3 (2026-12-29, 0cd12953).
    if (Lean || p.front.x <= 0.0) {
        return vec3f(found_storm(at), found_shadow(at), rift_from(at).z);
    }
    let q = (at - storm_map_corner()) / (StormMapSize * StormMapTexel);
    return textureSampleLevel(storm_tex, noise_smp, clamp(q, vec2f(0.5 / StormMapSize), vec2f(1.0 - 0.5 / StormMapSize)), 0.0).xyz;
}
@compute @workgroup_size(8, 8)
fn map_storms(@builtin(global_invocation_id) id: vec3u) {
    let at = storm_map_corner() + (vec2f(id.xy) + 0.5) * StormMapTexel;
    textureStore(storm_out, id.xy, vec4f(found_storm(at), found_shadow(at), rift_from(at).z, 0.0));
}

fn remap(v: f32, lo: f32, hi: f32) -> f32 {
    return clamp((v - lo) / max(hi - lo, 1e-5), 0.0, 1.0);
}

// Noise coordinates for a world point: the horizontal axes by their periods (which
// divide the world map's wrap there), height by the shape period.
fn noise_coords(w: vec3f, alt: f32, per: vec2f) -> vec3f {
    let wind = vec2f(1.0, 0.35) * p.scale.w * p.depth.w;
    let h = horizontal(w) + wind;
    return vec3f(h.x / per.x, alt / (per.x * 0.5), h.y / per.y);
}

struct Layer {
    base: f32,
    top: f32,
    cover: f32,
    density: f32,
    deck: bool,
};

// The unevenness of a storm cloud's underside, about 0 (hanging low) to 1. It never levels off,
// which would show as flat plates.
fn rags(w: vec3f, alt: f32) -> f32 {
    let q = noise_coords(w, alt * 0.8, p.wrap.zw * 0.5);
    return large_rags(q) + small_rags(q);
}
fn large_rags(q: vec3f) -> f32 {
    return (textureSampleLevel(noise_tex, noise_smp, vec3f(q.x, q.y + 0.71, q.z), rough_lod(p.wrap.z / 256.0)).g - 0.5) * 1.25 + 0.5;
}
fn small_rags(q: vec3f) -> f32 { // -0.3 to 0.3
    return (textureSampleLevel(noise_tex, noise_smp, vec3f(q.x * 3.0, q.y * 2.0 + 0.13, q.z * 3.0), rough_lod(p.wrap.z / 768.0)).g - 0.5) * 0.6;
}
// Where the sun breaks through a storm (look2.w): the holes in its cloud, each a shaft along the
// sun's direction, so the light that comes in at the top falls out at the bottom and on to the cloud
// sea. x: inside a hole, 0 to 1; y: beside one, where its rim catches the light.
fn sunbreak(w: vec3f, alt: f32) -> vec2f {
    let lean = horizontal(p.sun.xyz) / max(dot(p.sun.xyz, p.up.xyz), 0.42);
    let h = horizontal(w) + lean * (p.front.z - alt);
    let q = h / vec2f(5600.0, 4800.0);
    let n = textureSampleLevel(noise_tex, noise_smp, vec3f(q.x, 0.53, q.y), 0.0).g +
            0.16 * (textureSampleLevel(noise_tex, noise_smp, vec3f(q.x * 4.0, 0.21, q.y * 4.0), 0.0).g - 0.5);
    let hole = smoothstep(0.63, 0.70, n);
    // Neither where it opens nor where its light falls.
    return vec2f(hole, smoothstep(0.54, 0.63, n) * (1.0 - hole)) * sun_breaks() * sun_ahead * min(sun_may(h), sun_may(horizontal(w)));
}
const Gold = vec3f(1.0, 0.83, 0.55);

// The one burning gap low in a storm with the sun itself in it, as on the soundtrack's cover: the sun
// stands low there whatever its real height. x: how open the cloud is along a ray, 0 to 1; y: the ray's
// distance from the sun, in radians.
fn sun_gap(dir: vec3f) -> vec2f {
    let up = p.up.xyz;
    let flat_sun = normalize(p.sun.xyz - up * dot(p.sun.xyz, up) + vec3f(1e-5));
    let at = normalize(flat_sun + up * 0.17);
    let off = dir - at;
    let high = dot(off, up);
    let wide = length(off - up * high);
    let a = textureSampleLevel(noise_tex, noise_smp, dir * vec3f(0.9, 1.3, 0.9) + vec3f(0.31), 0.0);
    let b = textureSampleLevel(noise_tex, noise_smp, dir * vec3f(2.9, 4.1, 2.9) + vec3f(0.77), 0.0);
    let ragged = (a.g - 0.5) * 0.36 + (b.g - 0.5) * 0.09;
    let open = 1.0 - smoothstep(0.03, 0.25, length(vec2f(wide * 0.55, high * 1.25)) + ragged);
    return vec2f(open * sun_breaks() * p.weather.x * sun_ahead, length(off));
}

// How far below the storm base the lowest rags hang.
const RagsBelow = 450.0;

// Cloud density at a world point inside a layer (cheap: no detail, for light rays).
var<private> under_by: f32 = 0.0; // how far density last looked below the longest rag there (or that can be there), in a storm
var<private> rough_there: f32 = 0.5; // rags where density last looked, in a storm

fn density(at: vec3f, alt: f32, slab_of: Layer, cheap: bool, storm: f32) -> f32 {
    var l = slab_of;
    let w = at;
    if (weathered() && !l.deck) {
        // The slab is as tall as the storm clouds; outside a storm the cumulus keep their own.
        // The underside hangs in lumps and rags, and towers rise out of the top.
        l.top = mix(p.cu.y, p.front.w, storm);
        under_by = mix(p.cu.x, p.front.z - 700.0, storm) - alt;
        if (alt >= l.top || under_by >= 0.0) {
            return 0.0; // below the longest rag, or over the top: no look-up tells more
        }
        var rough = 0.35;
        if (storm > 0.0) {
            if (!cheap) {
                // A light ray takes its cloud's own: it starts there and climbs away from the underside.
                let q = noise_coords(w, alt * 0.8, p.wrap.zw * 0.5);
                let large = large_rags(q);
                let lowest = mix(p.cu.x, p.front.z + 900.0 * (large - 0.3 - 0.35), storm);
                under_by = lowest - alt;
                if (alt <= lowest) {
                    return 0.0; // below it whatever the small ones do
                }
                rough_there = large + small_rags(q);
            }
            rough = rough_there;
        }
        l.base = max(mix(p.cu.x, p.front.z + 900.0 * (rough - 0.35), storm), slab_of.base);
        l.cover = mix(l.cover, mix(1.0, 0.70, clamp((alt - l.base) / (l.top - l.base), 0.0, 1.0)), storm);
        l.density *= 1.0 + 1.4 * storm;
        if (alt <= l.base || alt >= l.top) {
            return 0.0;
        }
    }
    let hf = clamp((alt - l.base) / (l.top - l.base), 0.0, 1.0);
    let wq = noise_coords(w, 0.0, p.wrap.zw);
    let weather = textureSampleLevel(noise_tex, noise_smp, vec3f(wq.x, 0.37, wq.z), rough_lod(p.wrap.z / 128.0));
    var cover = clamp(l.cover + (weather.g - 0.5) * 1.4, 0.0, 1.0);
    // Height profile: the deck flat-bottomed and full, its top lumpy; cumulus rounded,
    // wider at the base.
    var profile: f32;
    if (l.deck) {
        profile = smoothstep(0.0, 0.05, hf) * smoothstep(1.0, 0.55, hf);
        cover = mix(1.0, cover, smoothstep(0.3, 0.8, hf));
    } else {
        profile = smoothstep(0.0, 0.08, hf) * smoothstep(1.0, 0.35, hf);
    }
    if (profile <= 1.0 - cover) {
        return 0.0; // no shape reaches it: most of the air, and one look-up instead of three
    }
    let q = noise_coords(w, alt, p.wrap.xy);
    let n = textureSampleLevel(noise_tex, noise_smp, q, rough_lod(p.wrap.x / 128.0));
    let fbm = n.g * 0.625 + n.b * 0.25 + n.a * 0.125;
    let shape = remap(n.r, fbm - 1.0, 1.0);
    var dens = remap(shape * profile, 1.0 - cover, 1.0) * cover;
    if (cheap || dens <= 0.0) {
        return dens * l.density;
    }
    let dq = q * p.scale.y + vec3f(0.0, 0.0, p.depth.w * 0.002);
    let d = textureSampleLevel(noise_tex, noise_smp, dq, noise_lod(p.wrap.x / (128.0 * p.scale.y)));
    let hfbm = d.g * 0.625 + d.b * 0.25 + d.a * 0.125;
    let erode = mix(hfbm, 1.0 - hfbm, clamp(hf * 6.0, 0.0, 1.0));
    dens = remap(dens, erode * p.misc.z, 1.0);
    return dens * l.density;
}

fn hg(c: f32, g: f32) -> f32 {
    let g2 = g * g;
    return (1.0 - g2) / (12.566 * pow(1.0 + g2 - 2.0 * g * c, 1.5));
}

// A horizontal direction, for the light from the side under a storm.
fn to_side() -> vec3f {
    let a = abs(p.up.xyz);
    return select(vec3f(0.8, 0.0, 0.6), select(vec3f(0.8, 0.6, 0.0), vec3f(0.0, 0.8, 0.6), a.x > 0.5), a.y < 0.5);
}

struct Result {
    colour: vec3f,
    trans: f32,
    dist: f32,   // the transmittance-weighted distance of the cloud, for haze
    weight: f32,
    storm: f32,   // how much of the cloud is a storm's, weighted as dist
    front: vec2f, // how much passes the clouds before each lightning strike
};

// The light of the lightning at a point in the clouds.
fn lightning(w: vec3f, dens: f32) -> vec3f {
    var sum = 0.0;
    for (var k = 0; k < 2; k++) {
        let s = p.strikes[k];
        if (s.at.w > 0.0) {
            let d = distance(w, s.at.xyz) / s.form.w;
            sum += s.at.w * (exp(-1.9 * d) * 1.1 + 0.7 * exp(-9.0 * d * d));
        }
    }
    return Lightning * sum * mix(1.2, 0.5, clamp(dens, 0.0, 1.0));
}
const Unseen = 0.012; // what a step's cloud must hide before it is lit

// With a tornado in the picture a handheld's march finds them drawn already (CardShader), and lays them among its clouds when it comes to
// where they stand. A line that begins with card is only in that march, and one that ends with plain only in the others (carded_march).
//@card var<private> card: vec4f; // the tornadoes along the ray: their colour, hazed, and how much passes them
//@card var<private> card_at: f32 = 1e9; // how far they are; 1e9 for none, or once the ray is past them
//@card var<private> before_card: Result; // the clouds before them
//@card fn meet_card(r: Result) -> Result {
//@card     let struck = vec2f(distance(p.cam.xyz, p.strikes[0].at.xyz), distance(p.cam.xyz, p.strikes[1].at.xyz));
//@card     let front = r.front * select(vec2f(1.0), vec2f(card.a), vec2f(card_at) < struck);
//@card     before_card = r;
//@card     card_at = 1e9;
//@card     return Result(vec3f(0.0), r.trans * card.a, 0.0, 0.0, 0.0, front);
//@card }

// The share of its steps that a march takes: fewer where little of it shows, behind scenery in a light fog.
var<private> share_of_steps: f32 = 1.0;

// How long a step is in a storm, at t on a ray that has come `gone` through a slab `way` long.
fn storm_step(t: f32, gone: f32, way: f32, steps: i32, brisk: bool) -> f32 {
    let even = way / f32(steps) * (0.35 + 1.3 * gone / way);
    return min(max(even, select(0.011 * t + 17.0, 0.0, brisk)), select(0.022 * t + 35.0, 0.045 * t + 70.0, brisk));
}

// Marches one layer between t0 and t1 along the ray, front to back.
// `whole`: how long the ray's way through the layer is, of which t0 to t1 may be a part, for the steps to be the same.
fn march_layer(o: vec3f, dir: vec3f, alt0: f32, dir_up: f32, t_in: f32, t_out: f32, whole_in: f32, l: Layer, jitter: f32,
               res_in: Result) -> Result {
    var r = res_in;
    var t0 = t_in;
    var t1 = t_out;
    var whole = whole_in;
    if (t1 <= t0 || r.trans < 0.01) {
        return r;
    }
    let weather = weathered();
    // The storm clouds' slab is tall, so a ray through it is long: more steps, shorter near by.
    let tall = weather && !l.deck;
    // How far that goes by how near a storm comes to the ray, so that fair sky costs no more than without weather.
    var close = 0.0;
    if (tall) {
        close = select(max(storm_near(horizontal(o), horizontal(dir), t0, t1, BuildUp + 620.0), rift_near(horizontal(o), horizontal(dir), t0, t1)), 1.0, p.weather.z > 0.0);
        if (close <= 0.0) { // the fair clouds' own slab is all there is
            let own = slab(alt0, dir_up, p.cu.x, p.cu.y, t1);
            t0 = max(t0, own.x);
            t1 = own.y;
            whole = t1 - t0;
            if (t1 <= t0) {
                return r;
            }
        }
    }
    // Where no storm comes near the ray, none need be looked for at each step.
    var stormy = weather;
    if (weather && p.weather.z <= 0.0 && rift_strength() <= 0.0) {
        stormy = close > 0.0;
        if (l.deck) {
            let widest = max(p.storms[0].z, max(p.storms[1].z, p.storms[2].z));
            stormy = twisting() || storm_near(horizontal(o), horizontal(dir), t0, t1, 0.7 * widest + 470.0) > 0.0; // storm_shadow's reach
        }
    }
    // A handheld's march (tune_for) can't afford as many.
    let brisk = is_brisk();
    let breaks = weather && sun_breaks() > 0.0;
    var gap = vec2f(0.0, 9.0);
    if (breaks) {
        gap = sun_gap(dir);
    }
    let steps = i32(p.march.x * mix(1.0, select(1.7, 1.15, brisk), close) * share_of_steps);
    var dt = whole / f32(steps);
    let sun = p.sun.xyz;
    let cos_t = dot(dir, sun);
    // Multiple scattering, three octaves (Wrenninge): each fainter, less absorbed, less
    // forward. The phases are the ray's, so they are worked out once.
    let phases = vec3f(1.0, 0.5, 0.25) * vec3f(mix(hg(cos_t, -0.2), hg(cos_t, 0.65), 0.7),
                                               mix(hg(cos_t, -0.1), hg(cos_t, 0.325), 0.7),
                                               mix(hg(cos_t, -0.05), hg(cos_t, 0.1625), 0.7));
    let sigma_scale = p.misc.w;
    let light_steps = i32(p.march.y);
    let thick = l.top - l.base;
    let sky = st.sky.rgb;
    let strike_t = vec2f(distance(o, p.strikes[0].at.xyz), distance(o, p.strikes[1].at.xyz));
    var storm = 0.0;
    var outside = true;
    var owed = 0.0;
    var near_edge = 0;
    // From deep inside the lasting darkness no far cloud is bright either, but for a rim near its edge.
    let dark_here = select(0.94 * smoothstep(0.35, 0.95, gloom_at(horizontal(o))), 0.0, Lean);
    if (tall) {
        dt *= mix(1.0, select(0.35, 0.80, brisk), close);
    }
    var t = t0 + dt * jitter;
    // Through a storm the steps are short, and with only so many of them a ray stopped inside its towers,
    // which showed the sky through them: it goes on to the end of the slab.
    let most = select(steps, steps * 3, tall);
    for (var i = 0; i < most; i++) {
        if (t >= t1) {
            break;
        }
//@card         if (t >= card_at) {
//@card             r = meet_card(r);
//@card             if (r.trans < 0.01) {
//@card                 break;
//@card             }
//@card         }
        let w = o + dir * t;
        let alt = alt0 + dir_up * t;
        apart_there = select(0.0, samples_apart(t), brisk);
        if (stormy) {
            if (l.deck) {
                storm = storm_shadow(horizontal(w));
            } else {
                storm = storm_at(horizontal(w));
            }
            storm = storm_seen(storm, t);
        }
        under_by = 0.0;
        let dens = density(w, alt, l, false, storm);
        // A storm's cloud is so thick that a step inside is all of it, and the steps would show as rings: so the ray goes back
        // to where it went in, and on from there in short steps. The next turn of the loop looks at that place afresh. Shaded
        // with how much of a storm stands a long step further on, which differs from pixel to pixel by the jitter, the dark
        // towers showed a mesh of bands and dots (Mid Ocean: Mac, 2026-12-28, a02a9892).
        if (tall && dens > 0.001 && outside && storm > 0.2) {
            var before = max(t - dt, t0);
            var after = t;
            for (var k = 0; k < select(4, 2, brisk); k++) { // four show no better in a handheld's few lines
                let half = 0.5 * (before + after);
                let there = density(o + dir * half, alt0 + dir_up * half, l, false, storm);
                if (there > 0.001) {
                    after = half;
                } else {
                    before = half;
                }
            }
            t = after;
            outside = false;
            near_edge = select(12, 6, brisk);
            dt = min(dt, (l.top - l.base) * select(0.014, select(0.024, 0.036, t > 3500.0), brisk));
            continue;
        }
        var gloom = 0.0; // a handheld's march has it by the ray, once it is marched (nightfall)
        var rift = 0.0;
        if (!Lean && dens > 0.001 && p.night.w + rift_strength() > 0.0) {
            rift = storms_over(horizontal(w)).z;
            gloom = max(max(dark_at(horizontal(w)), 0.92 * rift) * (1.0 - smoothstep(10500.0, 13500.0, t)), dark_here);
        }
        var broken = vec2f(0.0);
        var thinned = 1.0;
        if (breaks && storm > 0.2) {
            broken = sunbreak(w, alt) * smoothstep(0.2, 0.8, storm);
            if (!l.deck) {
                // By powers, not in proportion: a storm's cloud is so thick that a fiftieth of it still
                // hides all, and the holes had edges like cut paper.
                thinned = (1.0 - broken.x) * (1.0 - gap.x) * exp(-4.0 * broken.x - 7.0 * gap.x);
                // The lit air in a hole; below the cloud it is sunbeams'.
                let ext = exp(-broken.x * smoothstep(p.front.z - 100.0, p.front.z + 400.0, alt) * 0.0007 * dt);
                let piece = r.trans * (1.0 - ext);
                r.colour += Gold * 1.25 * piece;
                r.dist += t * piece;
                r.weight += piece;
                r.storm += piece;
                r.trans *= ext;
            }
        }
        if (tall) {
            outside = dens <= 0.001;
            // A computer's march is cut off at a bank or a wall (march_span), and the steps of a ray cut short had shrunk with it: a hundred
            // of a few units each through the empty air under a storm, a fifth of the time all of it took (by the tornadoes: Mac, 2026-12-30,
            // 182a3cc2). So they are as long as the whole way's, and never under half of the longest a storm allows.
            let way = select(max(whole, t1 - t0), t1 - t0, brisk);
            let least = select(0.011 * t + 17.0, 0.0, brisk);
            var stride = min(max(way / f32(steps) * (0.35 + 1.3 * (t - t0) / way), least),
                            select(1e9, select(0.022 * t + 35.0, 0.045 * t + 70.0, brisk), storm > 0.2));
            if (brisk && storm <= 0.2 && alt < mix(p.cu.y, p.front.w, storm)) {
                // Among the fair clouds, as they are marched without weather, or the few steps show as hatching.
                stride = min(stride, 1.3 * (p.cu.y - p.cu.x) / max(abs(dir_up), 0.05) / p.march.x);
            }
            dt = select(stride, min(stride, (l.top - l.base) * select(0.014, select(0.024, 0.036, t > 3500.0), brisk)), near_edge > 0);
            dt *= select(1.0, 0.5, broken.x + broken.y > 0.05);
            // In the air over and under the fair clouds there is nothing to find but the next storm, and with one anywhere along the ray
            // that was four in five of its steps: they are longer there, as far as the clouds.
            let over = alt - mix(p.cu.y, p.front.w, storm);
            let under = mix(p.cu.x, p.front.z - 700.0, storm) - alt;
            if (storm <= 0.2 && max(over, under) > 0.0) {
                let there = select(under, -over, over > 0.0) / dir_up;
                dt = clamp(select(1e9, there + 0.5 * dt, there > 0.0), dt, min(4.0 * dt, max(dt, 700.0)));
            }
            // Under a storm's cloud, where most steps of a ray are, its underside comes down no steeper than this: the farther below it, the more
            // of the next steps have nothing to find. A handheld passes over those, and the rest stay where they were, so nothing changes: with
            // longer steps, which move all that come after, thin rags blinked there (flown past the tornadoes, 2026-12-30). A computer's steps
            // are so short that passing over them gained nothing and longer ones showed nothing.
            let whole_storm = storm > 0.9;
            let clear = under_by / (select(3.0, 0.5, whole_storm) + max(dir_up, 0.0));
            if (!Lean && !brisk && storm > 0.9 && near_edge <= 0) {
                dt = max(dt, min(5.0 * dt, clear));
            }
            if (brisk && !breaks && storm > 0.2 && near_edge <= 0) {
                // Toward the middle of a storm the cloud comes down as a whole too, and out of it the steps are others (from 0.2 on), so at a
                // storm's edge and under one that builds up less is passed over: by these two not a pixel changed in six views, by the
                // slope above alone the rags at the edge did.
                let room = t + select(min(clear, (storm - 0.2) / 0.0002), clear, whole_storm);
                for (var k = 0; k < 8 && t + dt < room; k++) {
                    t += dt;
                    dt = storm_step(t, t - t0, way, steps, brisk);
                }
            }
            near_edge--;
        }
        let rough = rough_there;
        let sigma = dens * sigma_scale * thinned;
        owed += select(0.0, sigma * dt, dens > 0.001 && thinned > 1e-4);
        // A step too thin to show is not lit either; the next one shows it with its own.
        if (dens > 0.001 && thinned > 1e-4 && owed >= Unseen) {
            let hf = clamp((alt - l.base) / thick, 0.0, 1.0);
            // How dark it is runs ahead of how tall it stands, so no white cloud borders on a storm.
            let dark = select(1.0 - (1.0 - storm) * (1.0 - storm), storm, l.deck);
            var share = 1.0;
            if (weather) {
                // Only a storm's towers see the sun, and none of it comes in below, where the way
                // to a low sun leaves the slab at once.
                let reached = select(0.45 * smoothstep(0.55, 1.0, hf) * (1.0 - p.weather.x), 0.45, l.deck);
                share = mix(1.0, reached, dark) * (1.0 - gloom);
            }
            // Light: optical depth toward the sun over growing steps, where any of it is left.
            var od = 0.0;
            var ls = thick * 0.04;
            var lt = ls * 0.5;
            let sun_up = dot(sun, p.up.xyz);
            for (var k = 0; k < select(0, select(light_steps, 2, brisk && dark > 0.6), share > 0.001); k++) {
                let lw = w + sun * lt;
                let la = alt + sun_up * lt;
                if (la > l.top || la < l.base) {
                    break;
                }
                od += density(lw, la, l, true, storm) * ls;
                lt += ls * 1.5;
                ls *= 2.0;
            }
            // Light toward the sun is absorbed less than the view's extinction says: the
            // multiple scattering the octaves below don't carry.
            od *= sigma_scale * 0.5;
            var sunlight = dot(phases, exp(-od * vec3f(1.0, 0.4, 0.16)));
            // Darker in the crevices near the surface: the powder term.
            let powder = 1.0 - exp(-sigma * 2.0 * thick * 0.02);
            var ambient = mix(sky * 0.75, mix(sky, vec3f(1.0), 0.35), hf) * p.sunc.w;
            if (weather) {
                sunlight *= share;
                ambient = mix(ambient, vec3f(storm_sky_in(gloom)) * mix(0.7, 1.1, hf) * p.sunc.w, max(dark, gloom));
            }
            var lum = (p.sunc.rgb * p.sun.w * sunlight * 12.566 * mix(0.6, 1.0, powder) + ambient) * p.look.rgb;
            if (weather) {
                // A storm's cloud: little sun gets in, its underside is the darkest, and it is
                // lit from inside when lightning runs through it.
                // The last of the light comes from the side, so the lumps of the underside show by
                // their slopes, and the hollows between them are the darkest.
                var under = mix(0.22, 0.52, hf);
                if (!l.deck && dark > 0.0) {
                    let here = rough;
                    let aside = rags(w + to_side() * 260.0, alt);
                    under = clamp(0.50 - 0.34 * here + 1.5 * (aside - here), 0.10, 0.95);
                    under = mix(under, 0.70, smoothstep(0.25, 0.95, hf));
                }
                lum *= mix(vec3f(1.0), vec3f(0.86, 0.94, 1.08) * under, dark);
                lum = mix(lum, luma(lum) * mix(vec3f(0.88, 0.98, 1.16), RiftLight, rift), 0.8 * dark);
                if (!l.deck) {
                    // From under a storm, the fair clouds beyond it are seen through its rain.
                    lum = mix(lum, storm_sky_in(gloom) * vec3f(0.42, 0.50, 0.60), 0.8 * p.weather.x * (1.0 - dark));
                }
                // From in that darkness, or across it, no day shows at its far side, or it lies on the sea of cloud as a white band.
                if (!Lean) {
                    let hidden = max(dark_at(horizontal(p.cam.xyz)) * smoothstep(900.0, 3200.0, t), dark_across(horizontal(o), horizontal(dir), t));
                    lum = mix(lum, storm_sky_in(1.0) * vec3f(0.44, 0.42, 0.46), 0.92 * hidden * (1.0 - gloom));
                }
                if (!Lean && gloom > 0.0) {
                    // Lit from below, most over the middle, where the city is.
                    var to = horizontal(w) - p.night.xy;
                    to -= p.front.xy * round(to / max(p.front.xy, vec2f(1.0)));
                    let below = select(1.0 - smoothstep(0.0, 0.40, hf), smoothstep(0.55, 1.0, hf), l.deck);
                    lum += Ember * gloom * (1.0 - rift) * p.night.w * below * select(0.17, 0.07, l.deck) * exp(-dot(to, to) / (1500.0 * 1500.0));
                }
                lum += lightning(w, dens);
                if (breaks) {
                    let hot = select(broken.y * (0.30 + 0.6 * powder), broken.x * (0.5 + 1.2 * sunlight), l.deck);
                    lum += Gold * hot * select(0.75, 1.0, l.deck);
                    // Cream and pink where the cloud turns to the sun in its gap, dying off fast.
                    let near = exp(-gap.y * 8.5) * p.weather.x * sun_breaks() * sun_ahead;
                    lum += mix(vec3f(0.92, 0.62, 0.52), vec3f(1.0, 0.90, 0.80), near) * near * (0.5 + 1.6 * powder);
                    if (!l.deck) {
                        // What is left of it in the gap is thin, and the light behind comes through.
                        lum += vec3f(1.0, 0.86, 0.66) * 1.1 * exp(-gap.y * 5.0) * smoothstep(0.05, 0.45, gap.x);
                    }
                }
            }
            var ext = exp(-owed);
            ext = select(ext, 0.0, r.trans * ext < 0.03); // the last of what shows through is the cloud's too: the ray went on for it
            owed = 0.0;
            let piece = r.trans * (1.0 - ext);
            r.colour += lum * piece;
            r.dist += t * piece;
            r.weight += piece;
            r.storm += storm * piece;
            r.trans *= ext;
            r.front = select(r.front, vec2f(r.trans), vec2f(t) < strike_t);
            if (r.trans < 0.01) {
                break;
            }
        }
        t += dt;
    }
    return r;
}

// For a handheld: what the lasting darkness (Valua) takes from the clouds of a ray and the glow of the city under it, by the middle of
// what the ray met. march_layer has it at each step on a computer, and its code there cost an Odin 2 1.7 to 2.6 ms a picture wherever
// one was, far from Valua too.
fn nightfall(r_in: Result, o: vec3f, dir: vec3f, alt0: f32, dir_up: f32, deck: Layer, cu: Layer) -> Result {
    var r = r_in;
    if (p.night.w <= 0.0 || r.weight <= 1e-4) {
        return r;
    }
    let t = r.dist / r.weight;
    let at = horizontal(o + dir * t);
    let here = dark_at(horizontal(o));
    let gloom = max(dark_at(at) * (1.0 - smoothstep(10500.0, 13500.0, t)), 0.94 * smoothstep(0.35, 0.95, here));
    let hidden = max(here * smoothstep(900.0, 3200.0, t), dark_across(horizontal(o), horizontal(dir), t));
    if (max(gloom, hidden) <= 0.0) {
        return r;
    }
    let alt = alt0 + dir_up * t;
    let sea = alt < 0.5 * (deck.top + cu.base);
    let hf = clamp(select((alt - cu.base) / (cu.top - cu.base), (alt - deck.base) / (deck.top - deck.base), sea), 0.0, 1.0);
    let storm = clamp(r.storm / r.weight, 0.0, 1.0);
    // Lightning is no day's light and stays as bright: dimmed with the rest, a strike over Valua hardly lit its clouds.
    let flash = min(lightning(o + dir * t, storm), r.colour / r.weight);
    var lit = r.colour / r.weight - flash;
    // Seen from outside, what is past it is dark before what is in it: with the one less for the other, as march_layer has it at each
    // step, a pale line lay along the far edge of the dark on the sea, where a ray's way is half in it and half beyond.
    let night = storm_sky_in(1.0) * vec3f(0.44, 0.42, 0.46);
    let past = select(0.0, 1.0 - smoothstep(0.0, 0.3, here), sea);
    lit = mix(lit, night, 0.92 * hidden * past);
    let dim = storm_sky_in(gloom);
    var fair = dim * mix(0.7, 1.1, hf) * p.sunc.w * p.look.rgb;
    // What light there is in a storm's cloud is the sky's, and so dims with it; on the sea below one some is the sun's, and goes.
    let fades = dim / max(storm_sky(), 1e-4);
    let own = fair * vec3f(0.86, 0.94, 1.08) * mix(0.22, 0.52, hf);
    let under = select(lit * fades, max(lit - own / fades, vec3f(0.0)) * (1.0 - gloom) + own, sea);
    if (!sea) {
        fair = mix(fair, dim * vec3f(0.42, 0.50, 0.60), 0.8 * p.weather.x);
    }
    var lum = mix(mix(lit, fair, gloom), under, select(1.0 - (1.0 - storm) * (1.0 - storm), storm, sea));
    lum = mix(lum, night, 0.92 * hidden * (1.0 - gloom) * (1.0 - past));
    let to = to_night(at);
    let below = select(1.0 - smoothstep(0.0, 0.40, hf), smoothstep(0.55, 1.0, hf), sea);
    lum += Ember * gloom * p.night.w * below * select(0.17, 0.07, sea) * exp(-dot(to, to) / (1500.0 * 1500.0));
    r.colour = (lum + flash) * r.weight;
    return r;
}

// The cloud walls: banks of cloud where the game stands flat sheets of it. The map of them says, for a
// point of the horizontal axes, how far the middle of the nearest wall is (x), its foot and top (y, z); and
// how far the nearest of the Dark Rift's is (w), which has no part in the others. One distance for both kinds cut a pale
// bank off upright half way to a dark one (Mac, 2026-12-26).
// The sheets stand about 170 to either side of it, and the ship is stopped 40 to 55 short of it.
const WallHalf = 45.0;   // how far a bank reaches to either side of it
const WallSwell = 110.0; // and how much its billows add or take
const WallMapHalf = 6240.0; // half a side of the map (cloud_walls.hpp)

// How far off the banks end: where the map cells loaded do, 2,350, or with the weather's far land where that does. The snow
// round Glacia hides what is far off, so there they end as near as ever (march).
fn walls_end() -> f32 {
    return mix(p.walls.z, min(p.walls.z, 2350.0), smoothstep(0.30, 0.57, p.snow.x));
}

fn wall_at(h: vec2f) -> vec4f {
    var d = h - p.walls.xy;
    if (p.front.x > 0.0) {
        d -= p.front.xy * round(d / p.front.xy);
    }
    let q = d / WallMapHalf;
    let out = max(abs(q.x), abs(q.y));
    var m = vec4f(400.0 + max(out - 0.985, 0.0) * WallMapHalf, 0.0, 0.0, 400.0);
    if (p.walls.w > 0.5 && out <= 0.985) {
        m = textureSampleLevel(wall_tex, noise_smp, q * 0.5 + 0.5, 0.0);
    }
    return m;
}

// How far a point is outside the smooth bank round a middle (below 0: inside), before its billows. The
// bank's foot goes down into the cloud sea, and towers stand on it here and there.
fn bank_away(m: vec4f, h: vec2f, alt: f32) -> f32 {
    if (m.x >= WallHalf + WallSwell) {
        return m.x - WallHalf;
    }
    let tall = textureSampleLevel(noise_tex, noise_smp, vec3f(h.x / 2400.0, 0.83, h.y / 2400.0), 0.0).g;
    let foot = m.y - 480.0;
    let top = m.z - 60.0 + 270.0 * smoothstep(0.34, 0.92, tall);
    let q = vec2f(m.x - WallHalf, abs(alt - 0.5 * (foot + top)) - 0.5 * (top - foot));
    return length(max(q, vec2f(0.0))) + min(max(q.x, q.y), 0.0);
}

// The Dark Rift's walls lean out over whoever comes, up into the storm over them, and spread below into the sea. The
// ships fly in between, where a wall is no wider than another. y: how much taller its billows are up there.
fn rift_spread(alt: f32) -> vec2f {
    let up = smoothstep(130.0, 1000.0, alt);
    let down = smoothstep(-140.0, -600.0, alt);
    return vec2f(620.0 * up * up + 380.0 * down * down, 1.0 + 2.6 * smoothstep(110.0, 650.0, alt));
}

// How high they stand. Who has risen above the game's own walls looks over them.
fn rift_top() -> f32 {
    return mix(1500.0, 40.0, smoothstep(170.0, 330.0, dot(p.cam.xyz, p.up.xyz)));
}

// As bank_away, with the dark walls as well, and in y 1 where one of those is the nearer. Close by, their middle is that of the
// game's own sheets (`m`); past what the map of those tells it is the line drawn through them for the whole world.
fn wall_away(m: vec4f, h: vec2f, alt: f32) -> vec2f {
    if (!(rift_strength() > 0.0)) {
        return vec2f(bank_away(m, h, alt), 0.0);
    }
    let pale = bank_away(m, h, alt);
    let line = rift_line(h);
    let out = distance(h, horizontal(p.cam.xyz));
    let middle = mix(line, m.w, (1.0 - smoothstep(240.0, 380.0, m.w)) * (1.0 - smoothstep(1300.0, 1900.0, out)));
    // Far off they are thicker, with billows to match: the steps out there would miss a sheet of cloud.
    let far = smoothstep(500.0, 2200.0, out);
    let spread = rift_spread(alt) + vec2f(240.0 * far, 1.6 * far * smoothstep(650.0, 110.0, alt));
    let lean = (rift_spread(alt + 20.0).x - rift_spread(alt - 20.0).x) / 40.0;
    // By Nasr it stands behind the desert's cliffs: a billow hung before them as a smudge of smoke (Mac, 2026-12-26, 382e2858).
    let side = (middle - WallHalf - spread.x + 90.0 * dry_at(h)) / sqrt(1.0 + lean * lean);
    let top = rift_top();
    let q = vec2f(side, abs(alt - 0.5 * (top - 900.0)) - 0.5 * (top + 900.0));
    let black = (length(max(q, vec2f(0.0))) + min(max(q.x, q.y), 0.0)) / spread.y;
    return select(vec2f(pale, 0.0), vec2f(black, 1.0), black < pale);
}

// The finest billows of a wall, which only show from close by (`near`, 0 to 1): a ship is a dozen units wide.
fn wisps(q: vec3f, near: f32) -> f32 {
    if (near <= 0.0) {
        return 0.0;
    }
    let n = textureSampleLevel(noise_tex, noise_smp, q / 75.0 + vec3f(0.61, 0.13, 0.29), 0.0);
    return ((n.g - 0.5) * 26.0 + (n.b - 0.5) * 13.0 + (n.a - 0.5) * 7.0) * near;
}

// The cloud of the Dark Rift's walls: heaps that boil slowly upward, drawn out along the wall. It keeps off the ways in,
// each the mouth of a funnel. As wall_density.
fn rift_wall(w: vec3f, alt: f32, away: f32, cheap: bool, near: f32) -> vec3f {
    let h = horizontal(w);
    let q = vec3f(h.x, 1.3 * (alt - p.depth.w * 6.0), h.y);
    let bent = textureSampleLevel(noise_tex, noise_smp, q / 2400.0, 0.0);
    let large = textureSampleLevel(noise_tex, noise_smp, q / 1200.0 + 0.11 * (bent.gba - 0.5), 0.0);
    var skin = (large.r - 0.55) * 190.0 + (large.g - 0.5) * 230.0 + (bent.g - 0.5) * 90.0;
    var fine = 0.0;
    if (!cheap) {
        let small = textureSampleLevel(noise_tex, noise_smp, q / 300.0 + vec3f(0.37) + 0.16 * (large.gba - 0.5), 0.0);
        fine = mix(1.0, 0.45, clamp(-near, 0.0, 1.0)) * ((small.g - 0.5) * 70.0 + (small.b - 0.5) * 34.0 + (small.a - 0.5) * 16.0) + wisps(w, near);
    }
    skin = max(max(skin, -6.0) + fine, -8.0); // no hollow goes through it
    let d = rift_middle(h);
    for (var i = 0; i < 2; i++) {
        let eye = p.eyes[i];
        if (eye.w > 0.0) {
            // A cone, open toward whoever comes, and arms of cloud wind into it.
            let to = w - eye.xyz;
            let out = normalize(vec3f(eye.x - p.rift.x, 0.0, eye.z - p.rift.y));
            let ahead = max(dot(to, out), 0.0);
            let off = length(to - out * ahead) / (1.0 + 0.0022 * ahead);
            if (off < eye.w * 3.0 && ahead < 1000.0) { // no farther, or it would cut the walls beyond
                let mouth = 1.0 - smoothstep(500.0, 1000.0, ahead);
                let side = normalize(vec3f(-d.y, 0.0, d.x));
                let round = atan2(alt - eye.y, dot(to, side)) / 6.2831853;
                let arm = textureSampleLevel(noise_tex, noise_smp,
                                             vec3f(round * 3.0 - log2(max(off, 8.0)) * 0.55 + p.depth.w * 0.03, 0.4, off / 900.0), 0.0);
                skin += mouth * (arm.g - 0.5) * 240.0 * smoothstep(3.0, 1.8, off / eye.w) * smoothstep(0.9, 1.5, off / eye.w);
                skin -= mouth * 760.0 * smoothstep(1.75, 1.0, off / eye.w);
            }
        }
    }
    skin = min(skin, WallSwell);
    // Softer from afar, where the steps are long: near is below 0 there.
    return vec3f(smoothstep(0.0, mix(42.0, 14.0, max(near, 0.0)), skin - away), skin, fine);
}

// How thick the cloud of a wall is at a point, 0 to 1. The billows are the bank's own surface pushed in and
// out, so it has a skin to see and no veil round it. They roll slowly upward. All periods divide the world's.
// y: how far the skin stands out there (below 0: a hollow); z: its small billows' part of that.
fn wall_density(w: vec3f, alt: f32, off: vec2f, cheap: bool, near: f32) -> vec3f {
    let away = off.x;
    if (away > WallSwell) {
        return vec3f(0.0);
    }
    let h = horizontal(w);
    if (off.y > 0.5) {
        return rift_wall(w, alt, away, cheap, near);
    }
    let rise = p.depth.w * 2.2;
    let q = vec3f(h.x, alt - rise, h.y);
    let large = textureSampleLevel(noise_tex, noise_smp, q / 1200.0, 0.0);
    // No hollow goes through to the other side: a wall is closed, and shut round the ship where it is stopped.
    var skin = max((large.r - 0.55) * 210.0 + (large.g - 0.5) * 210.0, -6.0);
    var fine = 0.0;
    if (!cheap) {
        let small = textureSampleLevel(noise_tex, noise_smp, q / 300.0 + vec3f(0.37), 0.0);
        fine = (small.g - 0.5) * 46.0 + (small.b - 0.5) * 28.0 + (small.a - 0.5) * 14.0 + wisps(q, near);
        if (near < 0.0) {
            let middling = textureSampleLevel(noise_tex, noise_smp, q / 600.0 + vec3f(0.13, 0.71, 0.29), 0.0);
            fine = mix(fine, max(0.25 * fine + (middling.g - 0.5) * 80.0 + (middling.b - 0.5) * 34.0, -12.0), min(-near, 1.0)); // no hollow lets the sky through
        }
    }
    skin = min(skin + fine, WallSwell);
    return vec3f(smoothstep(0.0, mix(42.0, 14.0, max(near, 0.0)), skin - away), skin, fine);
}

// The swirl in a way into the rift, as the game paints it: pale feathers of cloud rolling round a black hub. The
// game's own is lost under the clouds (it seems to write no depth), so it is made here, in sheets one behind the other
// that shrink inward. `layer`: which, from 0. Out: its colour, and how solid it is.
const SwirlLayers = 5;
fn swirl(o: vec3f, dir: vec3f, eye: vec4f, layer: i32, t: ptr<function, f32>) -> vec4f {
    let k = f32(layer);
    let out = normalize(vec3f(eye.x - p.rift.x, 0.0, eye.z - p.rift.y));
    let facing = dot(dir, out);
    if (facing > -0.05) {
        return vec4f(0.0); // from inside, or edge on
    }
    let middle = eye.xyz - out * (k * 0.24 * eye.w - 20.0);
    *t = dot(middle - o, out) / facing;
    let to = o + dir * *t - middle;
    let q = vec2f(dot(to, vec3f(-out.z, 0.0, out.x)), to.y) / (eye.w * (1.25 - 0.13 * k));
    let l = length(q);
    if (l >= 1.0 || *t <= 0.0) {
        return vec4f(0.0);
    }
    // 230 of 65,536 to the turn a tick, as the game's; the inner sheets faster.
    let turn = atan2(q.y, q.x) / 6.2831853 - p.depth.w * 0.105 * (0.55 + 0.15 * k) + 0.16 * log2(max(l, 0.02));
    let n = textureSampleLevel(noise_tex, noise_smp, vec3f(turn * 3.0, 0.17 + 0.23 * k, l * 0.35 - p.depth.w * 0.02), 0.0);
    let m = textureSampleLevel(noise_tex, noise_smp, vec3f(turn * 9.0, 0.61 + 0.19 * k, l * 0.8), 0.0);
    let feather = smoothstep(0.42, 0.78, n.g * 0.62 + m.g * 0.38 + 0.10 * (1.0 - l));
    let ring = smoothstep(0.10, 0.30, l) * (1.0 - smoothstep(0.45, 1.0, l + 0.35 * (0.5 - n.b)));
    return vec4f(mix(vec3f(0.60, 0.58, 0.76), vec3f(0.97, 0.97, 1.0), feather) * (0.95 - 0.10 * k), 0.85 * feather * ring);
}

// Lightning deep in the rift's walls: now here, now there a violet glow that swells and dies in the cloud. No bolts.
fn rift_glow(w: vec3f) -> vec3f {
    let h = horizontal(w);
    let cell = floor(h / 2400.0);
    let of_cell = fract(sin(dot(cell, vec2f(12.9898, 78.233))) * 43758.5453);
    let clock = p.depth.w / 6.5 + 7.0 * of_cell;
    let turn = fract(sin(vec3f(1.0, 2.0, 3.0) * (floor(clock) + 31.0 * of_cell) * 12.9898) * 43758.5453);
    let at = vec3f((cell + 0.32 + 0.36 * turn.xy) * 2400.0, 60.0 + 620.0 * turn.z);
    let to = vec3f(h, dot(w, p.up.xyz)) - at;
    let since = fract(clock) * 6.5;
    let lit = smoothstep(0.0, 0.12, since) * (exp(-3.2 * since) + 0.6 * exp(-9.0 * abs(since - 0.75)));
    return vec3f(0.46, 0.34, 0.95) * 0.85 * lit * exp(-dot(to, to) / (430.0 * 430.0));
}

// Marches the walls between t0 and t1, front to back. The map of distances lets the ray stride through open air.
var<private> black_part: f32 = 0.0; // how much of what march_walls last found is the Dark Rift's
// How much of a bank's light is kept from the scenery before it that a dark fog has half hidden (march sets it for what lies behind that),
// and how far off that scenery is: a bank before it keeps its light, or the land would show through it.
var<private> kept_dark: f32 = 0.0;
var<private> kept_from: f32 = 0.0;
// What march_walls met of the banks within ForeTo: the veil of a bank the ship is in, with a wall of the rift far behind it.
const ForeTo = 600.0;
var<private> fore: Result = Result(vec3f(0.0), 1.0, 0.0, 0.0, 0.0, vec2f(1.0));

fn march_walls(o: vec3f, dir: vec3f, alt0: f32, dir_up: f32, t0: f32, t1: f32, jitter: f32, res_in: Result) -> Result {
    var r = res_in;
    let sun = p.sun.xyz;
    let sun_up = dot(sun, p.up.xyz);
    let cos_t = dot(dir, sun);
    let phases = vec3f(1.0, 0.5, 0.25) * vec3f(mix(hg(cos_t, -0.2), hg(cos_t, 0.65), 0.7),
                                               mix(hg(cos_t, -0.1), hg(cos_t, 0.325), 0.7),
                                               mix(hg(cos_t, -0.05), hg(cos_t, 0.1625), 0.7));
    let flat_ray = max(sqrt(max(1.0 - dir_up * dir_up, 0.0)), 0.05);
    let strike_t = vec2f(distance(o, p.strikes[0].at.xyz), distance(o, p.strikes[1].at.xyz));
    // How deep in a bank the camera is. The light in there comes from all sides: hollows are no darker.
    let within = wall_density(o, alt0, wall_away(wall_at(horizontal(o)), horizontal(o), alt0), true, 0.0).x;
    // Far off it goes into the haze, before it thins out where the map cells loaded end.
    let hazy = unshoulder(min(sky_toward(dir), vec3f(0.98)));
    // And under a storm the air before a far bank is the storm's: lit white by a sun that shines beyond it, the bank stood out hard.
    let air = select(0.0, storm_at(horizontal(o)), weathered());
    let brisk = is_brisk();
    let end = walls_end();
    var next_sheet = array<i32, 2>(0, 0);
    var sheet_at = array<f32, 2>(0.0, 0.0); // how far off that is, once known
    // How far the ray had come short of the skin at its last look (below 0; 0: not known), and the step it took since.
    var short = 0.0;
    var last = 0.0;
    var od_was = -1.0;
    var owed = 0.0;
    var t = t0 + 8.0 * jitter;
    let most = select(165, 240, rift_strength() > 0.0);
    for (var i = 0; i < most; i++) {
        if (rift_strength() > 0.0) {
            for (var k = 0; k < 2; k++) {
                while (p.eyes[k].w > 0.0 && next_sheet[k] < SwirlLayers && sheet_at[k] <= t) {
                    var at = 1e9;
                    let sheet = swirl(o, dir, p.eyes[k], next_sheet[k], &at);
                    if (sheet.a > 0.0 && at > t) {
                        sheet_at[k] = at;
                        break; // further on
                    }
                    next_sheet[k]++;
                    if (sheet.a > 0.0 && at < t1) {
                        let solid = sheet.a * smoothstep(5500.0, 3500.0, at); // farther off it is a speck
                        let piece = r.trans * solid;
                        // The eastern one is a dark blue in the game, and both grow dim from close by.
                        r.colour += sheet.rgb * select(vec3f(1.0), vec3f(0.40, 0.48, 0.92), k == 1) * mix(0.5, 1.0, smoothstep(60.0, 480.0, at)) * piece;
                        r.dist += at * piece;
                        r.weight += piece;
                        r.trans *= 1.0 - solid;
                        black_part += piece;
                    }
                }
            }
        }
        if (!Lean && t <= ForeTo) {
            fore = r;
        }
        if (t >= t1 || r.trans < 0.01) {
            break;
        }
        let w = o + dir * t;
        let alt = alt0 + dir_up * t;
        let m = wall_at(horizontal(w));
        let off = wall_away(m, horizontal(w), alt);
        let away = off.x;
        // The black wall's billows are large, and look the same at longer steps; a handheld's few lines are smoothed, and the steps with them.
        let fine = (2.2 + 0.0140 * min(t, 600.0) + 0.0080 * max(t - 600.0, 0.0)) * select(1.0, select(1.3, 1.7, brisk), off.y > 0.5);
        let inside = select(0.0, (1.0 - smoothstep(0.7, 1.0, length(rift_middle(horizontal(w))) / RiftRing)) * (1.0 - smoothstep(-150.0, 0.0, alt - rift_top())) , rift_strength() > 0.0);
        let far = max(away - WallSwell, fine);
        let stride = select(far, min(far, 120.0), inside > 0.0);
        if (inside > 0.0) {
            // No light in the middle of the rift: the air itself is black.
            // It drifts like smoke, and the walls beyond show through, or a gap in the wall before it is a flat black patch.
            let smoke = smoothstep(0.38, 0.66, textureSampleLevel(noise_tex, noise_smp, w / 1200.0 + vec3f(0.0, -0.012 * p.depth.w, 0.43), 0.0).g);
            let ext = exp(-mix(0.0006, 0.0026, smoke) * inside * smoothstep(40.0, 700.0, t) * select(fine, stride, away > WallSwell));
            let piece = r.trans * (1.0 - ext);
            r.colour += storm_sky_in(1.0) * mix(0.05, 0.13, smoke) * RiftLight * piece;
            r.dist += t * piece;
            r.weight += piece;
            r.trans *= ext;
            black_part += piece;
        }
        if (away > WallSwell) {
            // Every ray would land at the same depth of the bank and show it in rings, so each lands a little apart.
            last = stride + fine * jitter;
            short = 0.0;
            t += last;
            continue;
        }
        // Below 0 far off, where the small billows go: a bank that fills a strip of the picture was an even mottle of them, like cotton
        // wool, and its great ones did not show (2,000 off by Sailors' Island: Mac, 2026-12-28, d0cea981).
        let near = 1.0 - smoothstep(250.0, 900.0, t) - select(smoothstep(1000.0, 2400.0, t), 1.6 * smoothstep(900.0, 2200.0, t), off.y > 0.5);
        let there = wall_density(w, alt, off, false, near);
        let dens = there.x;
        let depth = there.y - away;
        if (short < 0.0 && depth > 0.0 && off.y <= 0.5) {
            // It has gone through the skin since: back to about where, or it is lit from as far in as the jitter took it, and the
            // banks, which are not smoothed, showed the jitter as a fine cross-hatch on their sunny rims (the lone storm: Mac,
            // 2026-12-28, a2858f2a). It takes one or two goes.
            t -= 0.98 * last * depth / (depth - short);
            short = 0.0;
            continue;
        }
        // Open air before the skin: half the way to it, for the great billows are far wider than that.
        let dt = select(fine, max(fine, select(0.6, 0.5, off.y > 0.5) * (away - there.y)), dens <= 0.002);
        // Thin round the camera, so the ship, 15 units before it, shows when it noses into a bank (thin as far as 190,
        // the bank let the open sky through where the game stops the ship: Mac, 2026-12-26, a087d684); and gone where the map
        // cells loaded end, so that a wall comes out of the haze and not at once.
        // A bank is so thick that a tenth of it still hides most: by the cube it comes evenly.
        let seen = 1.0 - select(smoothstep(0.64 * end, end, t * flat_ray), smoothstep(0.76 * RiftSeen, 0.97 * RiftSeen, t * flat_ray), off.y > 0.5);
        // Its foot melts into the cloud sea in the same way: cut off, it hung over the sea as a row of round lumps
        // (from (606, 3613) looking to the Dark Rift: Mac, 2026-12-28, cce4c0e3). Thinned from 60 to 350 under the
        // sheet, without going deeper, it left a strip of the black storm between itself and the sea (e8e7ff12).
        // What has nothing left of it is not lit either: the light costs far more than the density.
        let rooted = seen * smoothstep(-500.0, -200.0, alt - m.y);
        if (dens > 0.002 && select(rooted, seen, off.y > 0.5) > 0.0) {
            let sigma = dens * mix(0.045, 0.13, max(near, 0.0)) * smoothstep(14.0, 80.0, t) * select(rooted * rooted * rooted, seen, off.y > 0.5);
            // A step too thin to show is not lit either; the next one shows it with its own.
            owed += sigma * dt;
            if (owed < Unseen) {
                short = min(depth, 0.0);
                last = dt;
                t += dt;
                continue;
            }
            var od = 0.0;
            var ls = 14.0;
            var lt = 13.0;
            // No sun reaches the rift's. And where only an eighth of the ray is left, the light of the step before does: it changes
            // slowly, and working it out is five times the work of the step itself. (From a quarter on, a soft shadow in a bright
            // bank had a hard edge: Mac, 2026-12-29, 5fd00595.)
            let known = r.trans < 0.12 && od_was >= 0.0;
            // The rift's wall is so far off that none of the light's few steps come near it.
            let alone = rift_strength() <= 0.0 || rift_line(horizontal(w)) > 1900.0;
            for (var k = 0; k < select(5, 0, off.y > 0.5 || known); k++) {
                let lw = w + sun * lt;
                let la = alt + sun_up * lt;
                let lh = horizontal(lw);
                var lit = vec2f(0.0);
                if (alone) {
                    lit.x = bank_away(wall_at(lh), lh, la);
                } else {
                    lit = wall_away(wall_at(lh), lh, la);
                }
                od += wall_density(lw, la, lit, true, near).x * ls;
                lt += ls * 1.4;
                ls *= 1.9;
            }
            od = select(od, od_was, known);
            od_was = od;
            od *= 0.026;
            // Toward the sun a cloud passes on nine times the light it gives back away from it. A thin veil does; on a bank it was past
            // white over a whole flank, with nothing to see in it but the land behind (the sun straight behind the bank where the
            // patrol stops the ship: Mac, 2026-12-28, 00acc940). So what is over the light of a bank lit from the front is bent over.
            let scattered = 12.566 * dot(phases, exp(-od * vec3f(1.0, 0.4, 0.16)));
            let bent = min(scattered, 0.85) + 0.4 * (1.0 - exp(-max(scattered - 0.85, 0.0) / 0.4));
            var sunlight = select(bent / 12.566, 0.0, off.y > 0.5);
            let hf = clamp(select((alt - m.y) / max(m.z - m.y + 200.0, 1.0), (alt + 500.0) / 1700.0, off.y > 0.5), 0.0, 1.0);
            // The hollows between the billows see less of the sky.
            var open = mix(0.30, 1.0, smoothstep(-80.0, 80.0, there.y)) * mix(0.66, 1.08, smoothstep(-26.0, 26.0, there.z));
            sunlight *= mix(0.28, 0.66, open);
            open = mix(open, 0.92, 0.8 * within * (1.0 - smoothstep(200.0, 700.0, t)));
            var ambient = mix(st.sky.rgb * 0.75, mix(st.sky.rgb, vec3f(1.0), 0.35), hf) * p.sunc.w * open;
            var lum: vec3f;
            var haze = hazy;
            if (weathered()) {
                let storm = storm_at(horizontal(w));
                let gloom = max(gloom_at(horizontal(w)), 0.86 * off.y * rift_strength());
                sunlight *= (1.0 - 0.9 * storm) * (1.0 - gloom);
                ambient = mix(ambient, storm_sky_in(gloom) * mix(0.32, 0.62, hf) * open * mix(vec3f(0.80, 0.94, 1.14), RiftLight, storms_over(horizontal(w)).z), max(storm, gloom));
                // The haze before a bank under black cloud is that cloud's: in the sky's own the bank shone (Valua from afar).
                haze = mix(hazy, min(hazy, storm_sky_in(gloom) * vec3f(0.34, 0.38, 0.45)), max(max(storm, gloom), air));
            }
            lum = (p.sunc.rgb * p.sun.w * sunlight * 12.566 + ambient) * p.look.rgb;
            if (weathered()) {
                lum += lightning(w, dens);
                if (off.y > 0.5) {
                    // Black where its billows fold in, and a last grey light on what stands out.
                    lum *= mix(0.22, 0.95, smoothstep(-40.0, 95.0, there.y)) * mix(0.75, 1.15, smoothstep(-20.0, 24.0, there.z));
                    // From close by it fills the picture, so its great billows show by their slopes, a pale spray stands at its foot, where
                    // the sea of cloud beats on it, and it grows lighter toward the sky.
                    let side = w + to_side() * 85.0;
                    let beside = rift_wall(side, dot(side, p.up.xyz), away, true, near).y;
                    lum *= mix(1.0, clamp(1.0 + (there.y - there.z - beside) / 80.0, 0.45, 1.9), smoothstep(9000.0, 2500.0, t));
                    lum *= 1.0 + 0.9 * smoothstep(250.0, 1100.0, alt);
                    let spray = smoothstep(-90.0, -520.0, alt - 2.2 * (there.y - there.z - 40.0)) * smoothstep(-10.0, 90.0, there.y - there.z) * mix(0.55, 1.0, max(near, 0.0));
                    lum = mix(lum, storm_sky_in(0.0) * vec3f(0.42, 0.42, 0.54) * mix(0.45, 1.0, open), 0.6 * spray);
                    lum += rift_glow(w) * open;
                }
                for (var k = 0; k < 2; k++) {
                    if (p.eyes[k].w > 0.0) {
                        // The swirl's own pale light on the cloud round it.
                        let off = distance(w, p.eyes[k].xyz) / p.eyes[k].w;
                        lum += vec3f(0.62, 0.60, 0.80) * 0.55 * open * exp(-0.9 * off * off);
                    }
                }
            }
            lum = mix(lum, haze, mix(0.55, 0.80, air) * smoothstep(0.47 * end, 0.94 * end, t * flat_ray) * (1.0 - off.y));
            lum = mix(lum, min(lum, storm_sky_in(0.6) * vec3f(0.34, 0.38, 0.45)), kept_dark * (1.0 - off.y) * step(kept_from, t));
            var ext = exp(-owed);
            owed = 0.0;
            // The last thirtieth of what shows through a bank is the bank's too: the ray went on through it for that.
            ext = select(ext, 0.0, r.trans * ext < 0.03);
            let piece = r.trans * (1.0 - ext);
            r.colour += lum * piece;
            r.dist += t * piece;
            r.weight += piece;
            r.trans *= ext;
            black_part += piece * off.y;
            r.front = select(r.front, vec2f(r.trans), vec2f(t) < strike_t);
        }
        short = min(depth, 0.0);
        last = dt;
        t += dt;
    }
    return r;
}

// A tornado's pipe at a height: x and y how far its middle has bent from its place, z how wide it is, as a share of its width under the cloud.
const TwisterFoot = -460.0;
const TwisterTop = 1150.0;
fn twister_pipe(alt: f32, k: f32) -> vec3f {
    let up = clamp((alt - TwisterFoot) / (TwisterTop - TwisterFoot), 0.0, 1.0);
    let sway = p.depth.w * 0.32 + k * 2.1;
    // The foot trails and wanders, the top is held by the cloud.
    let bend = (1.0 - up) * vec2f(sin(sway + 2.6 * up), cos(0.8 * sway + 2.1 * up)) * 0.55 +
               0.12 * vec2f(sin(sway * 1.9 + 9.0 * up), cos(sway * 1.6 + 8.0 * up)) * up * (1.0 - up) * 4.0;
    // Narrow at the waist, a wide mouth into the cloud, a skirt of torn-up cloud at the foot.
    let wide = 0.20 + 0.18 * up + 0.95 * pow(up, 4.0) + 1.25 * exp(-up * 14.0);
    return vec3f(bend, wide);
}

// Marches the tornadoes between t0 and t1, each in the upright cylinder that holds it, the nearest first.
fn march_twisters(o: vec3f, dir: vec3f, alt0: f32, dir_up: f32, t0: f32, t1: f32, jitter: f32, res_in: Result) -> Result {
    var r = res_in;
    let along = horizontal(dir);
    let flat2 = max(dot(along, along), 1e-6);
    let strike_t = vec2f(distance(o, p.strikes[0].at.xyz), distance(o, p.strikes[1].at.xyz));
    let brisk = is_brisk();
    var after = -1.0;
    // They all stand well inside the cloud they hang from: most looks go past that.
    let whole = p.ceiling.xy - horizontal(o);
    if (length(whole - along * clamp(dot(whole, along) / flat2, t0, t1)) > p.ceiling.z) {
        return r;
    }
    for (var n = 0; n < 10; n++) {
        // The next one along the ray.
        var span = vec2f(1e9, 1e9);
        var which = -1;
        for (var k = 0; k < 10; k++) {
            let c = p.twisters[k];
            if (c.w <= 0.0) {
                continue;
            }
            let to = c.xy - horizontal(o);
            let middle = dot(to, along) / flat2;
            let miss = to - along * middle;
            let hold = 2.0 * c.z;
            let half2 = (hold * hold - dot(miss, miss)) / flat2;
            if (half2 > 0.0 && middle > after && middle < span.x) {
                span = vec2f(middle, sqrt(half2));
                which = k;
            }
        }
        if (which < 0) {
            break;
        }
        after = span.x;
        let start = max(span.x - span.y, t0);
        let stop = min(span.x + span.y, t1);
        if (stop <= start) {
            continue;
        }
        let c = p.twisters[which];
        let seed = f32(which);
        let near = 1.0 - smoothstep(500.0, 2500.0, span.x);
        let flat_dir = sqrt(flat2);
        var t = start;
        var landed = false;
        for (var i = 0; i < select(72, 40, brisk); i++) {
            if (r.trans < 0.01 || t >= stop) {
                break;
            }
            let w = o + dir * t;
            let alt = alt0 + dir_up * t;
            let pipe = twister_pipe(alt, seed);
            let off = horizontal(w) - c.xy - pipe.xy * c.z;
            let away = length(off);
            let wide = pipe.z * c.z;
            // Through the open air to its skin in one stride or a few, and short steps from there.
            let fine = select(min(0.07 * wide, 26.0), 0.17 * wide, brisk);
            if (away > 1.5 * wide) {
                t += max((away - 1.45 * wide) * 0.8, fine);
                continue;
            }
            if (!landed) {
                landed = true;
                t += fine * jitter;
                continue;
            }
            let dt = fine;
            // Bands of cloud wind up round it, and heaps of cloud ride in them. All of it turns at one rate, or the bands would be
            // wound up into ever finer rings.
            let up = clamp((alt - TwisterFoot) / (TwisterTop - TwisterFoot), 0.0, 1.0);
            let round = atan2(off.y, off.x);
            let spin = p.depth.w * 1.7;
            let turned = vec2f(cos(round + spin), sin(round + spin)) * away;
            let heap = textureSampleLevel(noise_tex, noise_smp, vec3f(turned.x, 0.7 * alt - p.depth.w * 30.0, turned.y) / (2.1 * c.z) + vec3f(0.13 + 0.29 * seed), 0.0);
            let heaped = (heap.g - 0.5) * 0.55 + (heap.b - 0.5) * 0.26;
            let skirt = exp(-up * 13.0);
            if (brisk && 0.98 + (heaped + 0.27) * mix(1.05, 1.9, skirt) <= away / wide) {
                t += dt; // hardly a band reaches this far out
                continue;
            }
            let turn = (round + spin) / 6.2831853 - alt / (3.1 * c.z) + 0.30 * (heap.g - 0.5);
            let n1 = textureSampleLevel(noise_tex, noise_smp, vec3f(turn * 2.0, alt / (9.0 * c.z) - p.depth.w * 0.03, 0.31 + 0.17 * seed), 0.0);
            let n2 = textureSampleLevel(noise_tex, noise_smp, vec3f(turn * 5.0, alt / (3.2 * c.z) - p.depth.w * 0.09, 0.73 + away / (4.0 * c.z)), 0.0);
            let band = (n1.g - 0.5) * 0.66 + (n2.g - 0.5) * 0.30 + (n2.b - 0.5) * 0.12 * near + heaped;
            var skin = 0.98 + band * mix(1.05, 1.9, skirt) - away / wide;
            let edge = mix(mix(0.42, 0.60, up * up), 0.85, skirt);
            if (skin <= 0.0) {
                t += dt;
                continue;
            }
            // Torn into shreds toward its edge, drawn out along the wind and finer the nearer it stands.
            let shred = textureSampleLevel(noise_tex, noise_smp, vec3f(turn * 9.0, alt / (1.7 * c.z) - p.depth.w * 0.16, 0.41 + away / (1.6 * c.z)), 0.0);
            var puff = 0.5;
            if (near > 0.0) {
                puff = mix(0.5, textureSampleLevel(noise_tex, noise_smp, vec3f(turned.x, alt - p.depth.w * 40.0, turned.y) / (0.55 * c.z) + vec3f(0.37 * seed), 0.0).g, near);
            }
            var torn = 0.60 * shred.g + 0.40 * puff;
            let close = 1.0 - smoothstep(160.0, 620.0, t);
            if (close > 0.0 && !brisk) {
                // Beside the ship one sees the threads the shreds are made of.
                let wound = turn * 6.2831853;
                let thread = textureSampleLevel(noise_tex, noise_smp, vec3f(cos(wound) * away, 0.55 * alt - p.depth.w * 45.0, sin(wound) * away) / (0.21 * c.z) + vec3f(0.19 * seed), 0.0);
                torn += close * ((thread.g - 0.5) * 0.75 + (thread.b - 0.5) * 0.30);
            }
            skin -= 0.55 * smoothstep(0.62, 0.30, torn) * smoothstep(0.75, 0.10, skin);
            // It goes over into the cloud above, and its foot into the sea.
            let dens = smoothstep(0.0, edge, skin) * c.w * smoothstep(1.0, 0.72, up) * smoothstep(14.0, 110.0, t);
            if (dens <= 0.002) {
                t += dt;
                continue;
            }
            let out = off / max(away, 1e-3);
            // Lit as a round thing is, the bands' hollows darker, and dim under its cloud.
            let sun_flat = horizontal(p.sun.xyz);
            let side = 0.5 + 0.5 * dot(out, sun_flat) / max(length(sun_flat), 1e-3);
            let hollow = smoothstep(-0.34, 0.30, band);
            let open = mix(0.36, 1.05, hollow) * mix(1.0, 0.55, smoothstep(0.55, 1.0, up));
            let storm = storm_at(horizontal(w));
            let gloom = gloom_at(horizontal(w));
            var ambient = mix(st.sky.rgb, vec3f(1.0), 0.30) * p.sunc.w * open;
            ambient = mix(ambient, storm_sky_in(gloom) * 0.60 * open * vec3f(0.88, 0.97, 1.08), max(storm, gloom));
            let sunlight = p.sunc.rgb * p.sun.w * side * side * open * 1.15 * (1.0 - 0.9 * storm) * (1.0 - gloom);
            // The game's own are a deep sea blue with pale streaks, and white where the foot tears the sea of cloud up.
            let pale = max(0.62 * smoothstep(0.0, 0.34, band + 0.5 * (torn - 0.5)), smoothstep(0.04, 0.35, skirt));
            let blue = mix(vec3f(0.42, 0.50, 0.57), vec3f(1.02, 1.04, 1.06), pale);
            let lum = (sunlight + ambient) * blue * p.look.rgb + lightning(w, dens);
            let ext = exp(-dens * dt * mix(4.6, 3.4, skirt) / wide);
            let piece = r.trans * (1.0 - ext);
            r.colour += lum * piece;
            r.dist += t * piece;
            r.weight += piece;
            r.storm += 0.6 * piece;
            r.trans *= ext;
            r.front = select(r.front, vec2f(r.trans), vec2f(t) < strike_t);
            t += dt;
        }
    }
    return r;
}

// The span of t where the ray's altitude lies in [lo, hi].
fn slab(alt0: f32, dir_up: f32, lo: f32, hi: f32, reach: f32) -> vec2f {
    if (abs(dir_up) < 1e-5) {
        if (alt0 >= lo && alt0 <= hi) {
            return vec2f(0.0, reach);
        }
        return vec2f(1.0, 0.0);
    }
    let a = (lo - alt0) / dir_up;
    let b = (hi - alt0) / dir_up;
    return vec2f(max(min(a, b), 0.0), min(max(a, b), reach));
}

// The rain under a storm's cloud, seen from afar: grey curtains from its base down to the
// cloud sea. Laid over what the ray gathered, as if it all fell in front of it.
fn rain_shafts(o: vec3f, dir: vec3f, alt0: f32, dir_up: f32, t_lo: f32, t_hi: f32, jitter: f32, res_in: Result) -> Result {
    var r = res_in;
    var s = slab(alt0, dir_up, p.deck.y - 200.0, p.front.z + 300.0, min(t_hi, 14000.0));
    s.x = max(s.x, t_lo);
    if (s.y <= s.x || p.weather.w <= 0.0) {
        return r;
    }
    if (p.weather.z < 0.35 && storm_near(horizontal(o), horizontal(dir), s.x, s.y, 1300.0) <= 0.0) {
        return r; // none falls that far from a storm
    }
    let steps = i32(select(44.0, 16.0, is_brisk()) * share_of_steps); // fewer miss the curtains, and the jitter shows them as dots (a handheld's are smoothed)
    // From inside, the same rain would hide the clouds it falls from.
    let thin = 1.0 - 0.72 * p.weather.x;
    let dt = (s.y - s.x) / f32(steps);
    var od = 0.0;
    var lit = vec3f(0.0);
    var far = 0.0;
    // How dark the rain itself is. Taken at the middle of all of it, between Valua's and that of a storm far behind,
    // it changed in an upright line (Mac, 2026-12-26, f0d27f48).
    var dark = 0.0;
    for (var i = 0; i < steps; i++) {
        // Little jitter: the curtains are soft, and more of it shows as a dotted veil.
        let t = s.x + (f32(i) + 0.4 + 0.2 * jitter) * dt;
        let w = o + dir * t;
        let h = horizontal(w);
        // None falls from the Dark Rift's storm, where the curtains showed no more than they cost (2.0 to 2.8 ms, Mac,
        // 2026-12-26, 39b0c5e0), nor from another's over it: laid over all a ray met, but not over what stands before the
        // column, which is marched by itself, they ended in an upright line where the rays that miss the column began.
        let storm = storm_seen(storm_alone(ragged(h)), t) * (1.0 - storms_over(h).z);
        if (storm <= 0.0) {
            continue;
        }
        let alt = alt0 + dir_up * t;
        // Curtains: noise that hardly changes with height, leaning with the wind.
        let lean = h + vec2f(0.22, 0.08) * (alt - p.front.z);
        let n = textureSampleLevel(noise_tex, noise_smp, vec3f(lean.x / 3300.0, p.depth.w * 0.006, lean.y / 2900.0), 0.0);
        let piece = smoothstep(0.35, 1.0, storm) * (0.12 + smoothstep(0.30, 0.62, n.g)) * dt * 0.00042 * p.weather.w * thin;
        od += piece;
        far += t * piece;
        dark += dark_at(h) * piece;
        lit += lightning(w, 0.5) * piece;
    }
    if (od <= 1e-5) {
        return r;
    }
    // Fair clouds far behind the rain are lost in more of it, or they show as a pale strip under the
    // storm. Not the cloud sea, below the horizon.
    let behind = smoothstep(500.0, 3000.0, r.dist / max(r.weight, 1e-3) - far / od) * r.weight * smoothstep(-0.05, 0.0, dir_up);
    let trans = exp(-od * (1.0 + 1.3 * behind));
    let pale = 1.0 - dark / od;
    let veil = storm_sky_in(1.0 - pale * pale * pale) * vec3f(0.28, 0.35, 0.44) + 0.5 * lit / od;
    r.colour = veil * (1.0 - trans) + r.colour * trans;
    r.dist = r.dist * trans + far / od * (1.0 - trans);
    r.weight = r.weight * trans + (1.0 - trans);
    r.storm = r.storm * trans + (1.0 - trans);
    r.trans *= trans;
    r.front *= sqrt(trans);
    return r;
}

// Light to picture: straight at first, bending over toward white at 1; and back.
fn shoulder(c: vec3f) -> vec3f {
    return (1.0 - exp(-c * 1.4)) / (1.0 - exp(-1.4));
}

fn unshoulder(c: vec3f) -> vec3f {
    return -log(1.0 - c * (1.0 - exp(-1.4))) / 1.4;
}

// The sun's beams under a storm, from the holes in its cloud down to the cloud sea: light to add. Beyond
// t_lo it is what the whole way there adds to the part before it, for lit air gets no brighter without
// end: taken alone, the two parts made land in the fog paler than the clouds round it.
fn sunbeams(o: vec3f, dir: vec3f, alt0: f32, dir_up: f32, t_lo: f32, t_hi: f32, jitter: f32) -> vec3f {
    var s = slab(alt0, dir_up, p.deck.y - 250.0, p.front.z + 250.0, min(t_hi, 9000.0));
    if (s.y <= max(s.x, t_lo)) {
        return vec3f(0.0);
    }
    let steps = 64;
    var od = 0.0;
    var nearer = 0.0;
    var before = s.x;
    for (var i = 0; i < steps; i++) {
        // Shorter steps near by, where a beam is wide in the picture.
        let k = (f32(i) + jitter) / f32(steps);
        let t = s.x + (s.y - s.x) * k * k;
        let w = o + dir * t;
        let alt = alt0 + dir_up * t;
        let storm = storm_at(horizontal(w));
        if (storm > 0.2) {
            // Brightest where it comes out of the cloud, and fainter with distance.
            let high = clamp((alt - p.deck.y) / (p.front.z - p.deck.y), 0.0, 1.0);
            od += sunbreak(w, alt).x * smoothstep(0.2, 0.8, storm) * (t - before) * mix(0.45, 1.0, high) * exp(-t / 5000.0);
        }
        before = t;
        nearer = select(nearer, od, t < t_lo);
    }
    let toward = 0.62 + 0.38 * pow(max(dot(dir, p.sun.xyz), 0.0), 4.0);
    return Gold * toward * 0.85 * (exp(-nearer * 0.0019) - exp(-od * 0.0019));
}

// The clouds along a ray between t_lo and t_hi (world units from the camera): both slabs
// front to back, far cloud hazed toward the sky's colour.
// The colour of what a march met, `cover` of the picture, as it is seen from the camera; a: how much of it the haze takes.
fn in_haze(o: vec3f, dir: vec3f, res: Result, cover: f32) -> vec4f {
    if (cover <= 1e-4) {
        return vec4f(0.0);
    }
    // Haze: far cloud takes the colour of the sky behind it, all of it by the march's end.
    let d = res.dist / max(res.weight, 1e-6);
    // A storm looms through it.
    let clear = p.march.w * (1.0 + 2.2 * res.storm / max(res.weight, 1e-6)) *
                (1.0 + 3.0 * max(max(dark_at(horizontal(o + dir * d)), 0.92 * rift_from(horizontal(o + dir * d)).z), dark_across(horizontal(o), horizontal(dir), d)) +
                 3.0 * rift_from(horizontal(o + dir * d)).z);
    let fog = 1.0 - exp(-d / clear) * (1.0 - smoothstep(0.6, 1.0, d / p.march.z));
    let c = res.colour / cover;
    let haze = select(fog, 0.0, p.look.w > 0.5);
    // A soft shoulder for the sunlit tops, so they keep their shape instead of clipping to
    // white. With the sun low the colour as a whole goes over it, by its brightest channel,
    // so an orange cloud stays orange; channel by channel, red stops at full while green
    // climbs on, and it turns yellow. The haze is mixed in before it, as the light that
    // comes out of it as the sky's colour.
    let sky = min(sky_toward(dir), vec3f(0.98));
    let sky_most = max(sky.r, max(sky.g, sky.b));
    let each = shoulder(mix(c, unshoulder(sky), haze));
    let w = mix(c, sky * (unshoulder(vec3f(sky_most)).x / max(sky_most, 1e-4)), haze);
    let most = max(w.r, max(w.g, w.b));
    let whole = w * (shoulder(vec3f(most)).x / max(most, 1e-4));
    return vec4f(min(mix(each, whole, min(3.0 * p.look2.y, 1.0)), vec3f(1.0)) * cover, fog);
}

// How much of a pixel the banks of the walls and the rift's cover, from the last march_span.
var<private> banked: f32 = 0.0;
var<private> cloud_from: vec2f = vec2f(0.0); // how far the cloud of the span last marched is, and how much there is of it, as Result has them

//@card var<private> found_at: f32 = 1e9; // card_at as CardShader left it

fn march_span(o: vec3f, dir: vec3f, alt0: f32, dir_up: f32, t_lo: f32, t_hi: f32, jitter: f32) -> Result {
    var res = Result(vec3f(0.0), 1.0, 0.0, 0.0, 0.0, vec2f(1.0));
    if (weathered() && sun_breaks() > 0.0) {
        sun_ahead = sun_toward(dir);
    }
    let deck = Layer(p.deck.x, p.deck.y, p.deck.z, p.deck.w, true);
    var cu = Layer(p.cu.x, p.cu.y, p.cu.z, p.cu.w, false);
    if (weathered()) {
        cu.base = min(cu.base, p.front.z - RagsBelow);
        cu.top = max(cu.top, p.front.w);
    }
    var sd = slab(alt0, dir_up, deck.base, deck.top, t_hi);
    var sc = slab(alt0, dir_up, cu.base, cu.top, t_hi);
    sd.x = max(sd.x, t_lo);
    sc.x = max(sc.x, t_lo);
    let sd_whole = sd.y - sd.x;
    let sc_whole = sc.y - sc.x;
    // Each of the marches is called from one place, in a loop where it is wanted more often: a graphics chip gets a copy of all of a
    // function's code for every place, and with a dozen copies of the clouds' the whole was slow, whatever of it a ray went through.
    var ahead = res;
    var walls = res;
    var at = 0.0;
    var split = false; // the clouds before the walls are marched by themselves
    if (!Lean) {
        fore = res;
    }
    // Its walls reach from the sea into the clouds overhead and stand far off too: what lies before them, then they, then the rest.
    // A handheld's march has none of the tornadoes' code: where one can be in the picture it lays them in from a texture (carded_march).
    let rift = weathered() && (rift_strength() > 0.0 || (!Lean && twisting()));
    // The pale banks alone stand between the cloud sea and the clouds overhead, where the camera is.
    let banks = !rift && !(Stormy && Lean) && p.walls.w > 0.5 && rift_strength() <= 0.0;
    if (rift || banks) {
        var sw = slab(alt0, dir_up, select(-900.0, -950.0, rift), select(900.0, 1650.0, rift),
                      min(t_hi, select(walls_end() / max(length(horizontal(dir)), 1e-3), RiftSeen, rift)));
        sw.x = max(sw.x, t_lo);
        if (sw.y > sw.x) {
            var to = sw.y;
            if (rift && p.snow.x >= 0.57) {
                to = min(to, max(SnowHides, 2350.0) / max(length(horizontal(dir)), 1e-3)); // the snow hides what is farther (snowed_in), and a pale bank ends there
            }
            // The pale banks too where the snow has put the rift out: marched after the tornadoes they lay behind them, and three funnels that
            // had stood behind a bank jumped in front of it (Glacia, tick 3018: Mac, 2026-12-27, 9655390a).
            if (rift_strength() > 0.0 || p.walls.w > 0.5) {
                black_part = 0.0;
                walls = march_walls(o, dir, alt0, dir_up, sw.x, to, jitter, res);
            }
            if (rift) {
                // Where the rift fades it does so as a whole, once it is marched. Thinner cloud let every ray through to its end, at twice
                // what the whole rift takes (78 ms for 39: Mac, 2560x1440, 17b7fac5).
                let left = rift_left(horizontal(o + dir * (walls.dist / max(walls.weight, 1e-5))));
                let shown = mix(1.0, left, clamp(black_part / max(walls.weight, 1e-5), 0.0, 1.0));
                walls.colour *= shown;
                walls.dist *= shown;
                walls.weight *= shown;
                walls.trans = 1.0 - (1.0 - walls.trans) * shown;
                walls.front = 1.0 - (1.0 - walls.front) * shown;
            }
            if (!Lean && twisting()) {
                // A tornado before the wall or behind it, by how far each lies. Let through or cut off by how thick the wall is
                // there instead, it ended in scallops along the bank before it.
                let tall = slab(alt0, dir_up, TwisterFoot, TwisterTop, sw.y);
                let wall_from = walls.dist / max(walls.weight, 1e-5);
                let twister = march_twisters(o, dir, alt0, dir_up, max(tall.x, sw.x), min(tall.y, select(sw.y, wall_from + 200.0, walls.trans < 0.02)), jitter, res);
                let behind = smoothstep(-100.0, 100.0, twister.dist / max(twister.weight, 1e-5) - wall_from);
                let before_it = mix(1.0, walls.trans, behind);
                let before_wall = mix(twister.trans, 1.0, behind);
                walls.colour = twister.colour * before_it + before_wall * walls.colour;
                walls.dist = twister.dist * before_it + before_wall * walls.dist;
                walls.weight = twister.weight * before_it + before_wall * walls.weight;
                walls.storm = twister.storm * before_it + before_wall * walls.storm;
                walls.trans *= twister.trans;
                walls.front *= twister.front;
            }
            // The march stops at a hundredth, through which the bright sea of cloud drew a level line on the black wall.
            walls.trans = max(walls.trans - 0.01, 0.0) / 0.99;
            split = rift && walls.trans < 0.999;
            at = walls.dist / max(walls.weight, 1e-5);
            if (banks) {
                res = walls;
            }
        }
    }
    var near = res;
    var through = 1.0;
    if (Stormy && Lean) {
        // As the loop below without what is before a wall, written out: a handheld's chip wants it the other way. With one call for all of
        // these its march took twice as long (Odin 3, 2026-12-29: 7.3 ms at 370bc722, 14.4 at 5fd00595), and with only the loop left 30.1 ms for
        // 20 on an Odin 2. With what is before a wall written out here too, never run as it was, the Odin 2 drew other clouds (2026-12-29,
        // 8b2ebfc5): so it is given the tornadoes as a texture (meet_card), and any change here wants its picture looked at on that chip.
        near = res;
        through = res.trans;
        banked = ahead.trans - through;
        res = Result(vec3f(0.0), res.trans, 0.0, 0.0, 0.0, res.front);
//@card         let carded = card.a < 0.999 && found_at < t_hi;
//@card         card_at = select(1e9, found_at, carded);
        if (sd.x <= sc.x) {
            res = march_layer(o, dir, alt0, dir_up, sd.x, sd.y, sd_whole, deck, jitter, res);
            res = march_layer(o, dir, alt0, dir_up, sc.x, sc.y, sc_whole, cu, jitter, res);
        } else {
            res = march_layer(o, dir, alt0, dir_up, sc.x, sc.y, sc_whole, cu, jitter, res);
            res = march_layer(o, dir, alt0, dir_up, sd.x, sd.y, sd_whole, deck, jitter, res);
        }
        res = nightfall(res, o, dir, alt0, dir_up, deck, cu);
//@card         if (carded) {
//@card             if (card_at < 1e9) {
//@card                 res = meet_card(res);
//@card                 ahead = before_card;
//@card             } else {
//@card                 ahead = before_card;
//@card                 ahead = nightfall(ahead, o, dir, alt0, dir_up, deck, cu);
//@card             }
//@card             through = ahead.trans * card.a;
//@card             near = Result(card.rgb * ahead.trans, 1.0, found_at * (ahead.trans - through), ahead.trans - through, 0.0, vec2f(1.0));
//@card         }
    } else {
        // 0 and 1: the sea of cloud and the clouds overhead before the walls; 2 and 3: both behind them, the nearer first.
        for (var k = select(2, 0, split); k < 4; k++) {
            if (k == 2) {
                if (split) {
                    ahead = res;
                    // The clouds before a far wall stand behind a near bank that veils both. By the middle of the two alone they lay before
                    // the veil too, black and cut out along the far wall's crown (by the tornadoes: Mac, 2026-12-30, aba6e5f3). A bank by
                    // itself is its own middle, and what lies before it stays there.
                    let a = ahead.trans;
                    let veil = smoothstep(1.3, 2.5, at * fore.weight / max(fore.dist, 1e-3)) * step(1e-4, fore.weight);
                    walls.colour = mix(fore.colour * veil, walls.colour, a);
                    walls.dist = mix(fore.dist * veil, walls.dist, a);
                    walls.weight = mix(fore.weight * veil, walls.weight, a);
                    walls.trans *= a;
                    let past = mix(1.0, fore.trans, veil);
                    ahead.colour *= past;
                    ahead.dist *= past;
                    ahead.weight *= past;
                    ahead.storm *= past;
                    ahead.trans = 1.0 - (1.0 - a) * past;
                    walls.front *= ahead.front;
                    res = walls;
                    sd.x = max(sd.x, at);
                    sc.x = max(sc.x, at);
                }
                // The haze is reckoned from how far a cloud is, so a wall and the clouds far behind it each have their own: with
                // one for both, a line lay across a bank where the cloud sea begins behind it.
                near = res;
                through = res.trans;
                banked = ahead.trans - through;
                if (rift_strength() > 0.0) {
                    banked *= 1.0 - smoothstep(500.0, 1200.0, near.dist / max(near.weight, 1e-5));
                }
                res = Result(vec3f(0.0), res.trans, 0.0, 0.0, 0.0, res.front);
            }
            let sea = (k & 1) == select(0, 1, k >= 2 && sd.x > sc.x);
            var l = cu;
            var s = sc;
            var whole = sc_whole;
            if (sea) {
                l = deck;
                s = sd;
                // In steps that end at the wall, or its edge there is a comb of rays that met it and rays that stepped over.
                whole = select(sd_whole, clamp(at - sd.x, 0.35 * sd_whole, sd_whole), k < 2);
            }
            res = march_layer(o, dir, alt0, dir_up, s.x, select(s.y, min(s.y, at), k < 2), whole, l, jitter, res);
        }
    }
    // Where a bank or a wall hides all behind it, the rain there is not looked for: none of it was kept (in_haze has no cover for it), over
    // most of the picture by the tornadoes. A handheld's march stays as it is.
    if (weathered() && (Lean || through > 1e-4)) {
        res = rain_shafts(o, dir, alt0, dir_up, t_lo, t_hi, jitter, res);
    }
    var beams = vec3f(0.0);
    if (weathered() && sun_breaks() > 0.0) {
        // The sun in its gap, and the teal of the evening sky round it, which the lit air hides less of.
        let gap = sun_gap(dir);
        // A pale bank hides the beams behind it, and the sun: laid over it they were streaks on it, with land cut out of them, for one who is
        // stopped in it (the bigger world's flights, Mac, 2026-12-28, 9d104c9a). The rift's black keeps them.
        let hidden = (1.0 - through) * (1.0 - clamp(black_part / max(near.weight, 1e-5), 0.0, 1.0));
        let lit_to = mix(min(t_hi, 9000.0), min(t_hi, near.dist / max(near.weight, 1e-5)), hidden);
        beams = sunbeams(o, dir, alt0, dir_up, t_lo, lit_to, jitter) * (1.0 - 0.65 * gap.x);
        let shown = p.weather.x * sun_breaks() * sun_ahead * (1.0 - hidden);
        if (t_hi >= p.march.z * 0.99) {
            beams += res.trans * (gap.x * vec3f(0.30, 0.42, 0.37) * exp(-gap.y * 1.6) +
                                  shown * vec3f(1.0, 0.97, 0.92) * exp(-pow(gap.y / 0.034, 2.0)));
        }
        // The glare is in the eye, so it lies once over all there is: not again on what stands behind
        // scenery, where land in the fog had it twice and faded in paler than the clouds round it.
        beams += step(t_lo, 0.0) * shown * vec3f(1.0, 0.76, 0.62) * (0.34 * exp(-pow(gap.y / 0.045, 2.0)) + 0.42 * exp(-pow(gap.y / 0.10, 2.0)) + 0.12 * exp(-gap.y * 3.5));
    }
    cloud_from = vec2f(ahead.dist + near.dist + res.dist, ahead.weight + near.weight + res.weight);
    let cover = 1.0 - res.trans;
    if (cover <= 1e-4) {
        res.colour = beams;
        return res;
    }
    let far = in_haze(o, dir, res, through - res.trans);
    res.colour = far.rgb;
    // Over the game's own sky, far cloud thins out into it instead of taking a colour.
    if (p.look.w > 0.5) {
        res.colour *= 1.0 - far.a;
        res.trans = mix(res.trans, 1.0, far.a);
    }
    if (through < ahead.trans) {
        res.colour += in_haze(o, dir, near, ahead.trans - through).rgb; //@plain
//@card         res.colour += near.colour; // hazed already
    }
    if (ahead.trans < 1.0) {
        res.colour += in_haze(o, dir, ahead, 1.0 - ahead.trans).rgb;
    }
    res.colour += beams * (1.0 - res.colour);
    return res;
}

// The sample this invocation marches: with fewer than all in a picture they take turns (ResolveShader has the others).
fn sample_of(id: vec2u) -> vec2u {
    let first = vec2u(p.turn.zw);
    if (p.turn.x < 1.5) {
        return id;
    }
    if (p.turn.y < 1.5) {
        return vec2u(id.x * 2u + ((id.y + first.x) & 1u), id.y); // as a chessboard
    }
    return id * 2u + first;
}

@compute @workgroup_size(8, 8)
fn march(@builtin(global_invocation_id) turn_id: vec3u) {
    let id = vec3u(sample_of(turn_id.xy), 0u);
    let lw = u32(p.size.z);
    let lh = u32(p.size.w);
    if (id.x >= lw || id.y >= lh) {
        return;
    }
    let uv = (vec2f(id.xy) + 0.5) / p.size.zw;
    let full = clamp(vec2i(uv * p.size.xy), vec2i(0), vec2i(p.size.xy) - vec2i(1));
    let nfull = clamp(vec2i(uv * vec2f(textureDimensions(normal_tex))), vec2i(0), vec2i(textureDimensions(normal_tex)) - vec2i(1));
    var vd = view_distance_of(textureLoad(depth_tex, full, 0).r);
    var fog = 0.0;
    if (!is_sky(vd)) { // most of the picture is, and needs no look at the normals
        fog = fog_of(textureLoad(normal_tex, nfull, 0));
        vd = select(vd, 1e30, lost_in(fog) >= 1.0);
    }
    textureStore(dist_out, id.xy, vec4f(vd, 0.0, 0.0, 0.0));
    if (st.seen.x < 0.5) {
        textureStore(cloud_out, id.xy, vec4f(0.0, 0.0, 0.0, 1.0));
        textureStore(behind_out, id.xy, vec4f(0.0, 0.0, 0.0, 1.0));
        textureStore(front_out, id.xy, vec4f(1.0));
        return;
    }
    let vray = view_ray(uv);
    let dir = normalize(to_world(vray));
    let scale = p.row0.w;
    let sky = is_sky(vd);
    var reach = p.march.z;
    if (!sky) {
        reach = min(reach, vd / max(-vray.z, 1e-4) / scale);
    }
    let o = p.cam.xyz;
    let up = p.up.xyz;
    let alt0 = dot(o, up);
    let dir_up = dot(dir, up);
    let frame = f32(u32(p.depth.w * 60.0) % 64u);
    let jitter = fract(52.9829189 * fract(dot(vec2f(id.xy) + frame * vec2f(5.588, 3.391), vec2f(0.06711056, 0.00583715))));
    var cloud = vec4f(0.0, 0.0, 0.0, 1.0);
    var front = vec2f(1.0);
    var fine = 0.0;
    var cloud_at = 0.0; // how far the cloud is, for the pictures after this one
    // What lies behind the pixel: over open sky the clouds just marched; behind scenery
    // the fog has begun to hide, the clouds from it on (the composite fades the scenery
    // into them as the fog would into the sky); elsewhere none.
    var behind = vec4f(0.0, 0.0, 0.0, 1.0);
//@card     card = textureLoad(wall_tex, vec2i(id.xy), 0);
//@card     found_at = textureLoad(storm_tex, vec2i(id.xy), 0).x;
    if (Stormy && Lean) { // as the two calls below, with march_span written out: 7.3 ms for 8.6 at a storm on an Odin 3
        let res = march_span(o, dir, alt0, dir_up, 0.0, reach, jitter);
        cloud = vec4f(res.colour, res.trans);
        front = res.front;
        cloud_at = min(cloud_from.x / max(cloud_from.y, 1e-5), 60000.0);
        behind = cloud;
        if (!sky && fog > select(0.004, 0.04, weathered())) {
            var beyond = 0.0;
            if (weathered()) {
                share_of_steps = mix(0.45, 1.0, smoothstep(0.25, 0.70, fog));
                kept_dark = max(murk(), 1.0 - sun_may(horizontal(o + dir * reach))) * (1.0 - smoothstep(0.62, 0.90, fog));
                kept_from = reach;
            } else {
                beyond = reach;
            }
            let back = march_span(o, dir, alt0, dir_up, beyond, p.march.z, jitter);
            behind = mix(behind, vec4f(back.colour, back.trans), select(1.0, smoothstep(0.04, 0.10, fog), weathered()));
        } else if (!sky && !weathered()) {
            behind = vec4f(0.0, 0.0, 0.0, 1.0);
        }
    } else {
        // To the scenery, then what lies behind it: two calls written out. As one call in a loop (5fd00595) a group of 32 samples came out
        // wrong now and then on Apple's Metal, mostly a channel of the stored cloud at 0: a yellow or red dash in about one picture in a
        // hundred. Written out, none in 29,600 (tools/scene/clouds, jobs/again.json: Mac, SIMD groups of 32, 2026-12-29).
        let near = march_span(o, dir, alt0, dir_up, 0.0, reach, jitter);
        cloud = vec4f(near.colour, near.trans);
        front = near.front;
        cloud_at = min(cloud_from.x / max(cloud_from.y, 1e-5), 60000.0);
        // The banks have finer steps and billows that the smoothing would take, but for a handheld's march.
        // Nor the rift's from afar, whose edges showed the steps as dots and as teeth.
        // But close by, where nine samples together are smaller than any billow, a bank is smoothed too: with few lines the jitter stood on
        // it as rows of dots (a bank 200 to 400 off, 180 lines, tick 2694 of the storm's flight: Windows PC and Mac, 2026-12-29, 8355ddc6).
        let apart = samples_apart(cloud_at); // two samples next to each other, that far off
        fine = select(banked * smoothstep(2.2, 3.2, apart), 0.0, is_brisk());
        if (sky || weathered()) {
            // With scenery, at the least what lies before it: the open sky's colour shone out of the Dark Rift's black as dashes and
            // outlines, where a pixel of land in more fog than the samples round it stood (Mac, 2026-12-26, 1bd0a8d2).
            behind = cloud;
        }
        // With weather, all of the ray as if the scenery weren't there (the composite knows): rain and far cloud marched in
        // two parts are darker than in one, since each part is hazed by its own distance, and land coming up
        // out of the fog stood in the rain as a flat grey slab.
        //
        // That is a second march of all there is, so where the fog is light and little of it shows it takes fewer steps, and
        // in the lightest none: the open sky's own colour does there, and the clouds come into it from a twenty-fifth on.
        if (!sky && fog > select(0.004, 0.04, weathered())) {
            var beyond = 0.0;
            if (weathered()) {
                share_of_steps = mix(0.45, 1.0, smoothstep(0.25, 0.70, fog));
                // The fog is the air before the land. Where that is dark, which is Valua's, land sinks into the dark, and only what is left
                // of it at the last goes over into a bright bank behind: half as bright as the bank it looked like glass, with its rocks
                // still to be seen and a dark islet before it (Valua's far end from (0, 2300): Mac, 2026-12-28, 2e16965a). The land's own
                // place tells it too, for one who looks at it from out in a fairer fog, as there (bf1407b2 did nothing).
                kept_dark = max(murk(), 1.0 - sun_may(horizontal(o + dir * reach))) * (1.0 - smoothstep(0.62, 0.90, fog));
                kept_from = reach;
            } else {
                beyond = reach;
            }
            let back = march_span(o, dir, alt0, dir_up, beyond, p.march.z, jitter);
            behind = mix(behind, vec4f(back.colour, back.trans), select(1.0, smoothstep(0.04, 0.10, fog), weathered()));
        }
    }
    textureStore(cloud_out, id.xy, cloud);
    textureStore(behind_out, id.xy, behind);
    textureStore(front_out, id.xy, vec4f(front, fine, cloud_at));
}
)";

/* Fills in the samples this picture hasn't marched (Params::turn): where each stood in the picture before, by the cloud's distance as its
 * marched neighbours have it, and no brighter, darker or thinner than they are, so that what has moved or lit up since leaves no trail. */
const char *const ResolveShader = R"(
struct Before { // the camera the picture before was marched from
    proj: vec4f,
    row0: vec4f,   // w: whether there is such a picture
    row1: vec4f,   // w: Tunables::grain
    row2: vec4f,
    cam: vec4f,
};
@group(0) @binding(0) var depth_tex: texture_2d<f32>;
@group(0) @binding(1) var normal_tex: texture_2d<f32>;
@group(0) @binding(2) var<uniform> p: Params;
@group(0) @binding(3) var<uniform> before: Before;
@group(0) @binding(4) var new_cloud: texture_2d<f32>;
@group(0) @binding(5) var new_behind: texture_2d<f32>;
@group(0) @binding(6) var new_dist: texture_2d<f32>;
@group(0) @binding(7) var new_front: texture_2d<f32>;
@group(0) @binding(8) var old_cloud: texture_2d<f32>;
@group(0) @binding(9) var old_behind: texture_2d<f32>;
@group(0) @binding(10) var old_dist: texture_2d<f32>;
@group(0) @binding(11) var cloud_out: texture_storage_2d<rgba16float, write>;
@group(0) @binding(12) var behind_out: texture_storage_2d<rgba16float, write>;
@group(0) @binding(13) var dist_out: texture_storage_2d<r32float, write>;
@group(0) @binding(14) var front_out: texture_storage_2d<rgba16float, write>;
@group(0) @binding(15) var<storage, read> st: State; // (unused: the common functions name it)

fn marched(at: vec2i) -> bool {
    let first = vec2i(p.turn.zw);
    if (p.turn.y < 1.5) {
        return ((at.x + at.y + first.x) & 1) == 0;
    }
    return all((at & vec2i(1)) == first);
}

// A marched sample at most one off.
fn marched_by(at: vec2i) -> vec2i {
    let first = vec2i(p.turn.zw);
    if (p.turn.y < 1.5) {
        return vec2i(at.x + ((at.x + at.y + first.x) & 1), at.y);
    }
    return (at & vec2i(-2)) + first;
}

// The composite's.
fn closeness(a: f32, b: f32) -> f32 {
    if (a >= 1e29 && b >= 1e29) {
        return 1.0;
    }
    let r = abs(a - b) / max(min(a, b), 1e-3);
    return exp(-r * 8.0);
}

@compute @workgroup_size(8, 8)
fn fill_in(@builtin(global_invocation_id) id: vec3u) {
    let size = vec2i(p.size.zw);
    let at = vec2i(id.xy);
    if (any(at >= size)) {
        return;
    }
    if (marched(at)) {
        textureStore(cloud_out, id.xy, textureLoad(new_cloud, at, 0));
        textureStore(behind_out, id.xy, textureLoad(new_behind, at, 0));
        textureStore(dist_out, id.xy, textureLoad(new_dist, at, 0));
        textureStore(front_out, id.xy, textureLoad(new_front, at, 0));
        return;
    }
    // How far the sample's own pixel is, as the march would have it.
    let uv = (vec2f(id.xy) + 0.5) / p.size.zw;
    let full = clamp(vec2i(uv * p.size.xy), vec2i(0), vec2i(p.size.xy) - vec2i(1));
    var vd = view_distance_of(textureLoad(depth_tex, full, 0).r);
    if (!is_sky(vd)) {
        let nd = vec2i(textureDimensions(normal_tex));
        let n = textureLoad(normal_tex, clamp(vec2i(uv * vec2f(nd)), vec2i(0), nd - vec2i(1)), 0);
        vd = select(vd, 1e30, lost_in(fog_of(n)) >= 1.0);
    }
    var cloud = vec4f(0.0);
    var behind = vec4f(0.0);
    var front = vec4f(0.0);
    var total = 0.0;
    var least = vec4f(1e9);
    var most = vec4f(-1e9);
    var least_behind = vec4f(1e9);
    var most_behind = vec4f(-1e9);
    var far = 0.0;
    var solid = 0.0;
    var edge = 1e9; // the nearest cloud round it: along a bank's edge that is the bank, which passes before the far clouds
    // With a quarter marched, the nine marched samples round it, not only the two or four next to it: held within so few, other ones in each
    // picture, what came from the picture before jumped, and a handheld's cloud sea flickered (Odin 2 and 3, 2026-12-29).
    let quarter = p.turn.y > 1.5;
    let middle = select(at, marched_by(at), quarter);
    var found = false;
    for (var y = -1; y <= 1; y++) {
        for (var x = -1; x <= 1; x++) {
            let c = middle + vec2i(x, y) * select(1, 2, quarter);
            if (any(c < vec2i(0)) || any(c >= size) || !marched(c)) {
                continue;
            }
            let near = closeness(vd, textureLoad(new_dist, c, 0).r);
            let off = abs(c - at);
            if (max(off.x, off.y) > 1) {
                if (near > 0.2) {
                    let s = textureLoad(new_cloud, c, 0);
                    let b = textureLoad(new_behind, c, 0);
                    least = min(least, s);
                    most = max(most, s);
                    least_behind = min(least_behind, b);
                    most_behind = max(most_behind, b);
                }
                continue;
            }
            let w = near * select(1.0, 0.5, off.x + off.y == 2) + 1e-6;
            let s = textureLoad(new_cloud, c, 0);
            let b = textureLoad(new_behind, c, 0);
            let f = textureLoad(new_front, c, 0);
            cloud += s * w;
            behind += b * w;
            front += f * w;
            total += w;
            far += f.w * w * (1.0 - s.a + 1e-4);
            solid += w * (1.0 - s.a + 1e-4);
            if (near > 0.2) {
                found = true;
                least = min(least, s);
                most = max(most, s);
                least_behind = min(least_behind, b);
                most_behind = max(most_behind, b);
                if (s.a < 0.6 && f.w > 1.0) {
                    edge = min(edge, f.w);
                }
            }
        }
    }
    cloud /= total;
    behind /= total;
    front /= total;
    far = min(far / solid, edge);
    // Without one that lies as far they say little: a mast's tip, or a gap in the rigging. One such further off does better.
    let bare = !found;
    if (bare) {
        var nearest = 1e9;
        for (var k = 0; k < 49; k++) {
            let o = vec2i(k % 7, k / 7) - vec2i(3);
            let c = at + o;
            if (any(c < vec2i(0)) || any(c >= size) || !marched(c)) {
                continue;
            }
            let away = f32(dot(o, o));
            if (away < nearest && closeness(vd, textureLoad(new_dist, c, 0).r) > 0.3) {
                nearest = away;
                cloud = textureLoad(new_cloud, c, 0);
                behind = textureLoad(new_behind, c, 0);
            }
        }
        if (nearest > 1e8 && !is_sky(vd)) {
            // No cloud lies before what is nearer than the clouds there: laid over it they took the mast's tip off.
            let before_it = smoothstep(0.7, 1.4, vd / max(-view_ray(uv).z, 1e-4) / p.row0.w / max(far, 1.0));
            cloud = mix(vec4f(0.0, 0.0, 0.0, 1.0), cloud, before_it);
        }
        // Open sky in a gap between the oars: the nearest there is, or the gap was white for a picture, with no cloud in it at all.
        for (var k = 0; k < 32 && nearest > 1e8 && is_sky(vd); k++) {
            let to = vec2f(cos(f32(k) * 0.785398), sin(f32(k) * 0.785398)) * (5.0 + 5.0 * f32(k / 8));
            let c = marched_by(clamp(at + vec2i(to), vec2i(0), size - vec2i(2)));
            if (is_sky(textureLoad(new_dist, c, 0).r)) {
                nearest = 0.0;
                cloud = textureLoad(new_cloud, c, 0);
                behind = textureLoad(new_behind, c, 0);
                front = textureLoad(new_front, c, 0);
                far = front.w;
            }
        }
    }
    // Where it stood in the picture before.
    if (before.row0.w > 0.5) {
        let ray = view_ray(uv);
        let scale = p.row0.w;
        let there = select(vd / max(-ray.z, 1e-4) / scale, 1e30, is_sky(vd));
        let place = p.cam.xyz + normalize(to_world(ray)) * min(select(far, 30000.0, far < 1.0), there) - before.cam.xyz;
        let v = vec3f(dot(before.row0.xyz, place), dot(before.row1.xyz, place), dot(before.row2.xyz, place));
        if (v.z < -1e-3) {
            let ndc = vec2f(before.proj.x * v.x / -v.z - before.proj.z, before.proj.y * v.y / -v.z - before.proj.w);
            let was = vec2f(ndc.x * 0.5 + 0.5, 0.5 - ndc.y * 0.5);
            if (all(was > vec2f(0.0)) && all(was < vec2f(1.0))) {
                let old = vec2i(textureDimensions(old_cloud));
                let q = was * vec2f(old) - 0.5;
                let base = vec2i(floor(q));
                let f = fract(q);
                var c_sum = vec4f(0.0);
                var b_sum = vec4f(0.0);
                var sum = 0.0;
                for (var k = 0; k < 4; k++) {
                    let o = vec2i(k & 1, k >> 1);
                    let c = clamp(base + o, vec2i(0), old - vec2i(1));
                    let w = select(1.0 - f.x, f.x, o.x == 1) * select(1.0 - f.y, f.y, o.y == 1) * closeness(vd, textureLoad(old_dist, c, 0).r);
                    c_sum += textureLoad(old_cloud, c, 0) * w;
                    b_sum += textureLoad(old_behind, c, 0) * w;
                    sum += w;
                }
                if (sum > 0.1 && all(abs(c_sum) < vec4f(1e4)) && all(abs(b_sum) < vec4f(1e4))) { // (nothing that is no number is passed on)
                    cloud = c_sum / sum;
                    behind = b_sum / sum;
                    if (!bare) {
                        // In fast flight what comes from the picture before lags behind: it stood out from the marched samples as a grid of
                        // dots, and a bank's edge had steps (720p at half of the lines, in a storm, 2026-12-29). So it moves by as much as
                        // the marched samples round it, nine or twelve, have moved since, as far as they agree: what they don't share is
                        // each picture's own grain, which flickered along bright edges.
                        var mean = vec4f(0.0);
                        var mean_behind = vec4f(0.0);
                        var square = vec4f(0.0);
                        var square_behind = vec4f(0.0);
                        var count = 0.0;
                        for (var i = 0; i < select(25, 9, quarter) && before.row1.w >= 0.0; i++) {
                            let n = select(at + vec2i(i % 5, i / 5) - vec2i(2), middle + (vec2i(i % 3, i / 3) - vec2i(1)) * 2, quarter);
                            if (any(n < vec2i(0)) || any(n >= size) || !marched(n) || closeness(vd, textureLoad(new_dist, n, 0).r) < 0.2) {
                                continue;
                            }
                            var c_old = vec4f(0.0);
                            var b_old = vec4f(0.0);
                            var old_sum = 0.0;
                            for (var k = 0; k < 4; k++) {
                                let o = vec2i(k & 1, k >> 1);
                                let c = clamp(base + o + n - at, vec2i(0), old - vec2i(1));
                                let w = select(1.0 - f.x, f.x, o.x == 1) * select(1.0 - f.y, f.y, o.y == 1) * closeness(vd, textureLoad(old_dist, c, 0).r);
                                c_old += textureLoad(old_cloud, c, 0) * w;
                                b_old += textureLoad(old_behind, c, 0) * w;
                                old_sum += w;
                            }
                            if (old_sum > 0.1) {
                                let moved = textureLoad(new_cloud, n, 0) - c_old / old_sum;
                                let moved_behind = textureLoad(new_behind, n, 0) - b_old / old_sum;
                                let away = vec2f(abs(n - at));
                                let w = max(3.0 - away.x, 0.0) * max(3.0 - away.y, 0.0);
                                mean += moved * w;
                                mean_behind += moved_behind * w;
                                square += moved * moved * w;
                                square_behind += moved_behind * moved_behind * w;
                                count += w;
                            }
                        }
                        if (count > 4.5) {
                            mean /= count;
                            mean_behind /= count;
                            let spread = max(square / count - mean * mean, vec4f(0.0));
                            let spread_behind = max(square_behind / count - mean_behind * mean_behind, vec4f(0.0));
                            cloud += mean * (mean * mean / (mean * mean + spread * before.row1.w + 1e-9));
                            behind += mean_behind * (mean_behind * mean_behind / (mean_behind * mean_behind + spread_behind * before.row1.w + 1e-9));
                        }
                        let slack = (most - least) * 0.25 + 0.004;
                        let slack_behind = (most_behind - least_behind) * 0.25 + 0.004;
                        cloud = clamp(cloud, least - slack, most + slack);
                        behind = clamp(behind, least_behind - slack_behind, most_behind + slack_behind);
                    }
                }
            }
        }
    }
    textureStore(cloud_out, id.xy, cloud);
    textureStore(behind_out, id.xy, behind);
    textureStore(dist_out, id.xy, vec4f(vd, 0.0, 0.0, 0.0));
    textureStore(front_out, id.xy, front);
}
)";

/* Smooths the march's result where it has few lines and steps (Tunables::smooth): each sample becomes the mean of the
 * nine round it that lie as far. The march's jitter is a pattern whose every nine neighbours are spread evenly along
 * a step, so the mean is what a march of nine times the steps would give; without it thin cloud showed the pattern
 * as a cross-hatch. The banks of the cloud walls stay as they are at a desktop's steps (MarchShader's `fine`). */
const char *const SmoothShader = R"(
@group(0) @binding(0) var cloud_in: texture_2d<f32>;
@group(0) @binding(1) var behind_in: texture_2d<f32>;
@group(0) @binding(2) var dist_in: texture_2d<f32>;
@group(0) @binding(3) var cloud_out: texture_storage_2d<rgba16float, write>;
@group(0) @binding(4) var behind_out: texture_storage_2d<rgba16float, write>;
@group(0) @binding(5) var front_in: texture_2d<f32>; // z: how much of the pixel stays as it is

// The composite's.
fn closeness(a: f32, b: f32) -> f32 {
    if (a >= 1e29 && b >= 1e29) {
        return 1.0;
    }
    let r = abs(a - b) / max(min(a, b), 1e-3);
    return exp(-r * 8.0);
}

@compute @workgroup_size(8, 8)
fn smooth_clouds(@builtin(global_invocation_id) id: vec3u) {
    let size = vec2i(textureDimensions(cloud_in));
    let at = vec2i(id.xy);
    if (any(at >= size)) {
        return;
    }
    let here = textureLoad(dist_in, at, 0).r;
    var cloud = vec4f(0.0);
    var behind = vec4f(0.0);
    var total = 0.0;
    for (var y = -1; y <= 1; y++) {
        for (var x = -1; x <= 1; x++) {
            let c = clamp(at + vec2i(x, y), vec2i(0), size - vec2i(1));
            let w = closeness(here, textureLoad(dist_in, c, 0).r);
            cloud += textureLoad(cloud_in, c, 0) * w;
            behind += textureLoad(behind_in, c, 0) * w;
            total += w;
        }
    }
    let keep = clamp(textureLoad(front_in, at, 0).z, 0.0, 1.0);
    textureStore(cloud_out, id.xy, mix(cloud / total, textureLoad(cloud_in, at, 0), keep));
    textureStore(behind_out, id.xy, mix(behind / total, textureLoad(behind_in, at, 0), keep));
}
)";

/* The shimmer of hot air over the desert, for the composite and for what is drawn over it along the scenery's edges (the ink
 * of --cel-shade, which stayed straight while the cliffs under it wavered). It reads no uniforms. */
const char *const ShimmerShader = R"(
// How much hot air one looks through toward a place in the frame, 0 to 1: more the farther it is, and most along the
// horizon, where the look goes through the lowest air. Nothing near by shimmers, the ship least of all.
fn hot_air_in(heat: f32, d: f32, up: f32, spread: f32) -> f32 {
    let level = (up + 0.02) / spread;
    return heat * smoothstep(160.0, 1100.0, d) * exp(-level * level);
}

// How far the shimmer moves what is seen at a place in the frame, in pixels: warm air rising in thin wavy sheets. The waves
// hang on the direction one looks in, so they do not slide as the camera turns.
fn shimmer(dir: vec3f, up: f32, air: f32, seconds: f32, height: f32) -> vec2f {
    let around = atan2(dir.x, dir.z);
    let rise = up * 230.0 - seconds * 5.2;
    let bend = sin(around * 71.0 + 1.7 * sin(rise * 0.31)) + 0.6 * sin(around * 149.0 - rise * 0.23);
    let sheet = sin(rise + 1.9 * bend) + 0.55 * sin(rise * 1.83 + around * 130.0 + 1.3 * bend);
    let side = sin(rise * 0.71 + around * 113.0 + 1.4 * bend) + 0.5 * sin(rise * 1.37 - around * 121.0);
    return vec2f(1.0, 0.75) * vec2f(side, sheet) * 0.0025 * height * air;
}

// What stands near by is not dragged into the air round it: whether a look that would have gone d far may go to a place
// where it goes `there` far.
fn shimmers_to(there: f32, d: f32) -> bool {
    return there > 0.6 * min(d, 1000.0);
}
)";

/* Blends the clouds over the scene: the march's samples round the pixel, weighted by
 * how near their distance is to the pixel's, so an island's edge doesn't take the
 * sky's clouds. Out: the cloud colour, and in alpha how much of the scene it hides. */
const char *const CompositeShader = R"(
@group(0) @binding(0) var depth_tex: texture_2d<f32>;
@group(0) @binding(1) var cloud_tex: texture_2d<f32>;
@group(0) @binding(2) var dist_tex: texture_2d<f32>;
@group(0) @binding(3) var<uniform> p: Params;
@group(0) @binding(4) var<uniform> st: State;
@group(0) @binding(5) var color_tex: texture_2d<f32>;
@group(0) @binding(6) var normal_tex: texture_2d<f32>;
@group(0) @binding(7) var behind_tex: texture_2d<f32>;
@group(0) @binding(8) var nearest_smp: sampler;
@group(0) @binding(9) var linear_smp: sampler;

// Plain is a constant (make_module): a picture without the desert's heat, snow or a debug view, which nearly all are, has a shader without
// their code. On an Odin 2 laying the clouds over the scene took 5 to 6 ms, more than three times what the scene did (2026-12-29, 0223dd61).
// Sunless is one more: such a picture deep in a storm, where no sun shows and no lightning strikes just then.
// Open is the shader of the open sky alone, which the depth test picks out (sky_edge); the other then draws what stands before it.
// Near is that for scenery nearer than any fog begins, without the fog's code, and Beyond has the rest of it: its draw meets the sky too.
fn has_weather() -> bool {
    return Sunless || p.weather.y > 0.5;
}
fn heat_there() -> f32 {
    if (Plain) {
        return 0.0;
    }
    return p.heat.x;
}
fn snow_there() -> vec4f {
    if (Plain) {
        return vec4f(0.0);
    }
    return p.snow;
}
fn debug_view() -> f32 {
    if (Plain) {
        return 0.0;
    }
    return p.row2.w;
}

// What is the same all over a picture is worked out once, in the corners.
struct Corner {
    @builtin(position) pos: vec4f,
    @location(0) @interpolate(flat) seen: f32,     // how much of the sun shows
    @location(1) @interpolate(flat) zenith: vec4f,  // sky_lit's: the colour overhead, and how low the sun is
    @location(2) @interpolate(flat) horizon: vec4f, // that along the horizon, and 1 where the weather leaves the scene as it is (in_weather)
    @location(3) @interpolate(flat) under: vec4f,   // in_weather's: the darkness here, how dim it is already, the most that stays white
};

// The depth from which on view_distance_of takes all for sky. Drawn there, the depth test tells the sky from the rest.
fn sky_edge() -> f32 {
    let g = p.misc.y - 2e-7;
    return clamp(select(g, 1.0 - g, p.depth.z > 0.5), 0.0, 1.0);
}

@vertex
fn vs(@builtin(vertex_index) index: u32) -> Corner {
    var corners = array<vec2f, 3>(vec2f(-1.0, -1.0), vec2f(3.0, -1.0), vec2f(-1.0, 3.0));
    // sky_toward's part that no look changes. (Its own copy: the marches have that one, and their text stays as it is.)
    let low = p.look2.y * (1.0 - 0.9 * p.weather.x);
    let dark = dark_at(horizontal(p.cam.xyz));
    var sky = mix(st.sky.rgb, luma(st.sky.rgb) * vec3f(0.66, 0.80, 1.45), 0.85 * low);
    sky = mix(sky, storm_sky_in(dark) * vec3f(0.29, 0.36, 0.46), p.weather.x);
    let horizon = mix(sky, vec3f(1.0), 0.35 * (1.0 - 0.6 * low) * (1.0 - 0.75 * p.weather.x) * (1.0 - dark)) + Ember * 0.05 * dark;
    let still = p.weather.x <= 0.0 && dark <= 0.0 && snow_there().x <= 0.0 && snow_there().w <= 0.0 &&
                (Sunless || max(p.strikes[0].at.w, p.strikes[1].at.w) <= 0.0);
    let dim = 0.5 * (1.0 - smoothstep(0.2, 0.7, luma(st.sky.rgb))); // little, where it is dim already
    // Nothing stays white: the game's own banks of cloud and high streaks come down to the storm's.
    let most = 0.55 * mix(storm_sky(), min(storm_sky(), 0.40), dark);
    return Corner(vec4f(corners[index], sky_edge(), 1.0), sun_seen(), vec4f(sky * vec3f(0.78, 0.86, 1.0), low),
                  vec4f(horizon, select(0.0, 1.0, still)), vec4f(dark, dim, most, max(p.strikes[0].at.w, p.strikes[1].at.w)));
}

// sky_toward (Common) from what the corners know of it.
fn sky_lit(in: Corner, dir: vec3f) -> vec3f {
    let h = max(dot(dir, p.up.xyz), 0.0);
    var sky = mix(in.horizon.rgb, in.zenith.rgb, pow(h, 0.45));
    let low = in.zenith.w;
    if (low > 0.0) {
        let toward = max(dot(dir, p.sun.xyz), 0.0);
        let glow = low * exp(-3.5 * h) * (0.35 + 0.65 * toward * toward * toward);
        let lit = 1.0 - (1.0 - sky) * (1.0 - min(p.sunc.rgb, vec3f(1.0)) * glow);
        sky = mix(lit, p.sunc.rgb, 0.85 * glow * glow);
    }
    if (p.night.w > 0.0) {
        let across = dark_across(horizontal(p.cam.xyz), horizontal(dir), 1e6) * (1.0 - smoothstep(0.04, 0.30, h));
        sky = mix(sky, storm_sky_in(1.0) * vec3f(0.44, 0.45, 0.50), 0.85 * across);
    }
    return sky;
}

// The sun's size, in radians to its edge: large as the game's skies are painted, and larger as it sets.
fn sun_size() -> f32 {
    return mix(0.019, 0.040, p.look2.y);
}

// How much of the sun shows between the clouds and past the scenery, 0 to 1: the march's samples at
// 13 places on and round it.
fn sun_seen() -> f32 {
    let v = vec3f(dot(p.row0.xyz, p.disc.xyz), dot(p.row1.xyz, p.disc.xyz), dot(p.row2.xyz, p.disc.xyz));
    if (Sunless || p.disc.w <= 0.0 || v.z > -0.05) {
        return 0.0;
    }
    let at = vec2f(v.x * p.proj.x + v.z * p.proj.z, v.y * p.proj.y + v.z * p.proj.w) / -v.z;
    let lo = vec2f(textureDimensions(cloud_tex));
    var sum = 0.0;
    for (var i = 0; i < 13; i++) {
        let a = f32(i) * 1.0472;
        let r = select(select(0.7, 1.5, i > 6), 0.0, i == 0) * sun_size();
        let s = at + vec2f(cos(a), sin(a)) * r * p.proj.xy;
        let c = clamp(vec2i((s * vec2f(0.5, -0.5) + 0.5) * lo), vec2i(0), vec2i(lo) - vec2i(1));
        if (textureLoad(dist_tex, c, 0).r >= 1e29) {
            sum += textureLoad(cloud_tex, c, 0).a;
        }
    }
    return sum / 13.0;
}

// The sun over what is drawn: a white-hot disc, round it a glare and a wide warm glow, and light in the
// thin edges of the clouds near it. Low in the sky it is large, orange and a little flat, and its glow
// lies along the horizon. `through`: how much of what is behind the clouds shows here; `open`: 1 over
// the sky, less over scenery, which only its glare spills over.
fn with_sun(colour: vec3f, dir: vec3f, through_cloud: f32, open: f32, seen: f32) -> vec3f {
    if (Sunless) {
        return colour;
    }
    let amount = p.disc.w * (1.0 - p.weather.x);
    if (amount <= 0.001) {
        return colour;
    }
    if (open <= 0.0 && seen <= 0.05) {
        return colour; // near scenery while no sun shows: no glare spills over it, and all else is the sky's
    }
    // The cloud sea by the horizon is all haze, and the glow lies on it as on the sky over it: without
    // that a low sun's ended in a level line where the sea began.
    // Softly in weather: on the Dark Rift's black wall and in a storm's rain the glow's own beginning was a level line.
    let dip = dot(dir, p.up.xyz);
    let through = max(through_cloud, (1.0 - smoothstep(0.0, 0.11, -dip)) * select(step(dip, 0.0), smoothstep(0.014, -0.014, dip), has_weather()) * open);
    let low = p.look2.y;
    let s = p.disc.xyz;
    let right = normalize(cross(p.up.xyz, s) + vec3f(1e-6));
    let off = dir - s;
    let at = vec2f(dot(off, right), dot(off, cross(s, right)));
    let a = length(off);
    let size = sun_size();
    let d = select(1e3, length(at * vec2f(1.0, 1.0 + 0.14 * low)) / size, dot(dir, s) > 0.0);
    // Long and short rays in the glare, as an eye sees them; still, so that nothing flickers.
    let turn = atan2(at.y, at.x);
    let rays = 0.5 + 0.5 * (0.6 * cos(turn * 8.0 + 0.4) + 0.4 * cos(turn * 14.0 + 2.1));
    let out = max(d - 0.6, 0.0);
    let glare = 2.6 * exp(-out * 1.25) + 0.75 * exp(-out * 0.42) +
                0.42 * exp(-out * mix(0.34, 0.15, rays * rays)) * smoothstep(0.8, 2.2, d);
    let glow = 0.42 * exp(-a * 6.0) + 0.20 * exp(-a * 2.2) +
               low * 0.45 * exp(-abs(at.y) * 11.0 - abs(at.x) * 1.7);
    let warm = mix(p.sunc.rgb, mix(vec3f(1.0, 0.97, 0.90), vec3f(1.0, 0.82, 0.50), low), exp(-a * mix(16.0, 11.0, low)));
    // What stands before the clouds takes it smoothly as the sun comes out, not a fifth of it and more at once with
    // the first chink in a bank.
    let shown = mix(0.2 + 0.8 * seen, smoothstep(0.05, 0.75, seen), 1.0 - open);
    let high = smoothstep(0.02, 0.24, dot(dir, p.up.xyz)); // far cloud by the horizon has no edges left to light
    let edges = high * 4.0 * through * (1.0 - through) * exp(-a * 3.2) * 1.1 * (0.4 + 0.6 * seen);
    let light = warm * (glare * mix(0.35, 0.95, through) * shown * mix(0.45, 1.0, open) +
                        glow * mix(0.45, 1.0, through) * shown * mix(0.3, 1.0, open) + edges * open) * amount;
    // Against the light: cloud too thick for it is in its own shade, bluer and darker the nearer it stands
    // to the sun, which is what makes the lit edges and the sun look bright.
    let body = (1.0 - through) * (1.0 - through) * high * open;
    let shade = amount * exp(-a * 1.7) * (0.10 * open + mix(0.16, 0.30, seen) * body);
    let under = colour * (vec3f(1.0) - shade * vec3f(1.15, 1.0, 0.72));
    var c = under + (vec3f(1.0) - exp(-1.5 * light)) * max(vec3f(1.0) - under, vec3f(0.0));
    let face = mix(vec3f(1.0), vec3f(1.0, 0.985, 0.90), low);
    c = mix(c, face, smoothstep(1.12, 0.80, d) * smoothstep(0.10, 0.6, through) * open * amount);
    return c;
}

// The scene's colour in the weather: greyer and darker the deeper in a storm the camera is, and
// what faces a strike of lightning lit by it. `n`: the pixel of aurora's normal target.
fn in_weather(in: Corner, colour: vec3f, n: vec4f, uv: vec2f, vd: f32) -> vec3f {
    let open = clamp(2.0 - p.weather.y, 0.0, 1.0); // between the two on the way through a door
    if (open <= 0.0 || in.horizon.w > 0.5) {
        return colour; // under a roof: the storm is outside; or none stands here
    }
    // Over Valua the game has darkened its scenery already: it keeps what colour that left it.
    let dark = in.under.x;
    // Snow falls from a closed sky too, but the ice under it stays white.
    let s = p.weather.x * (1.0 - 0.8 * dark) * (1.0 - 0.9 * snow_there().x) * open;
    let grey = mix(colour, vec3f(luma(colour)), 0.42 * s);
    let dim = in.under.y;
    let l = luma(grey);
    let most = in.under.z;
    let held = select(l, most + (l - most) * 0.25, l > most) / max(l, 1e-4);
    var c = grey * mix(1.0, held, s) * mix(vec3f(1.0), mix(vec3f(0.56, 0.62, 0.71), vec3f(1.0), dim), s);
    c *= mix(vec3f(1.0), vec3f(0.90, 0.88, 0.94), dark * open);
    if (Plain && in.under.w <= 0.0) {
        return c; // no strike burns and no snow falls: where the place is and which way it faces is not asked
    }
    let facing = n.xyz * 2.0 - 1.0;
    let ray = view_ray(uv);
    let at = p.cam.xyz + to_world(ray) * (vd / max(-ray.z, 1e-4) / p.row0.w);
    let clear = length(facing);
    if (snow_there().w > 0.0 && n.a > 0.9 && clear > 0.05) {
        // What faces up is dusted white, never darker than it was.
        let h = horizontal(at) / max(snow_there().z, 1e-3);
        let uneven = sin(h.x * 1.7 + 1.9 * sin(h.y * 1.1)) + sin(h.y * 2.3 + 1.4 * sin(h.x * 1.9)) + 0.5 * sin(5.1 * (h.x + h.y));
        let dust = snow_there().w * smoothstep(0.35, 0.85, dot(to_world(facing / clear), p.up.xyz) + 0.10 * snow_there().y * uneven) * 0.85 * clear;
        // What is white already keeps its colours, as Glacia's ice.
        let white = max(storm_sky(), 0.3) * vec3f(0.94, 0.98, 1.04);
        c = mix(c, max(c, max(white, vec3f(luma(c) * 1.2))), dust * (1.0 - smoothstep(0.40, 0.70, luma(c))));
    }
    for (var k = 0; k < 2 && !Sunless; k++) {
        let strike = p.strikes[k];
        if (strike.at.w > 0.0) {
            let to = strike.at.xyz - at;
            let near = exp(-length(to) / (strike.form.w * 1.6));
            var lit = 0.35;
            if (n.a > 0.9 && dot(facing, facing) > 1e-3) {
                lit = 0.12 + 0.88 * max(dot(normalize(to_world(facing)), normalize(to)), 0.0);
            }
            c += (grey * 1.5 + 0.10) * Lightning * lit * near * strike.at.w * open;
        }
    }
    if (snow_there().x > 0.12 && snow_there().y < 0.5) {
        // On the world map the snow that falls before it is laid over it here, before the clouds are, and not over what the fog has
        // taken: over the finished picture, land stood out grey where the Dark Rift's black hid it (Mac, 2026-12-27, 1af96b30).
        let lost = snow_before(distance(at, p.cam.xyz), snow_there().z * SnowBox, smoothstep(0.12, 0.5, snow_there().x) * snow_there().x);
        c = c * (1.0 - lost.a) + lost.rgb * clear;
    }
    return c;
}

// How much of a storm's fog stays the game's own colour on scenery at a view distance, before clouds of a
// colour. A dark scene fogs what stands near toward a colour darker than its sky, so it reads as a dark
// shape there; faded into the paler cloud instead, a ship close by all but vanished (the opening's
// Alfonso, fogged by two thirds at 300 units). None far off, or where the fog is as bright as the clouds.
// None on the world map either: land coming up out of the fog stood there as a flat grey slab before the cloud sea (Valua's, from
// Sailors' Island).
fn shape_in_fog(behind: vec3f, vd: f32) -> f32 {
    if (p.front.x > 0.0) {
        return 0.0;
    }
    let darker = 1.0 - smoothstep(0.25, 0.8, luma(p.fog.rgb) / max(luma(behind), 1e-3));
    return 0.65 * darker * (1.0 - smoothstep(1500.0, 6000.0, vd / p.row0.w)) * p.weather.x;
}

// How much four samples count for a pixel, by how far each lies and it.
fn closeness_of(a: f32, b: vec4f) -> vec4f {
    let r = abs(a - b) / max(min(vec4f(a), b), vec4f(1e-3));
    return select(exp(-r * 8.0), vec4f(1.0), (b >= vec4f(1e29)) & vec4<bool>(a >= 1e29));
}

// The scene's colour at a place in the frame. The air's shimmer moves it by parts of a pixel, so it is blended then.
fn scene_at(at: vec2f) -> vec3f {
    if (heat_there() <= 0.0) {
        return textureLoad(color_tex, vec2i(at), 0).rgb;
    }
    let q = at - 0.5;
    let base = vec2i(floor(q));
    let f = fract(q);
    let most = vec2i(p.size.xy) - vec2i(1);
    let upper = mix(textureLoad(color_tex, clamp(base, vec2i(0), most), 0).rgb,
                    textureLoad(color_tex, clamp(base + vec2i(1, 0), vec2i(0), most), 0).rgb, f.x);
    let lower = mix(textureLoad(color_tex, clamp(base + vec2i(0, 1), vec2i(0), most), 0).rgb,
                    textureLoad(color_tex, clamp(base + vec2i(1, 1), vec2i(0), most), 0).rgb, f.x);
    return mix(upper, lower, f.y);
}

@fragment
fn fs(in: Corner) -> @location(0) vec4f {
    if (heat_there() <= 0.0 || debug_view() > 0.5) {
        return composed(in, in.pos.xy);
    }
    let uv = in.pos.xy / p.size.xy;
    let dir = normalize(to_world(view_ray(uv)));
    let up = dot(dir, p.up.xyz);
    let d = min(view_distance_of(textureLoad(depth_tex, vec2i(in.pos.xy), 0).r) / p.row0.w, 1e5);
    var at = in.pos.xy;
    let air = hot_air_in(heat_there(), d, up, 0.16);
    if (air > 0.01) {
        let moved = clamp(at + shimmer(dir, up, air, p.depth.w, p.size.y), vec2f(0.5), p.size.xy - 0.5);
        let there = view_distance_of(textureLoad(depth_tex, vec2i(moved), 0).r) / p.row0.w;
        at = select(at, moved, shimmers_to(there, d));
    }
    var c = composed(in, at);
    if (up < 0.0 && d < 9e4) {
        // The hot sand lies like water far off: where one looks along it, it shows the sky, in pools that come and go.
        let n = textureLoad(normal_tex, clamp(vec2i(at), vec2i(0), vec2i(textureDimensions(normal_tex)) - vec2i(1)), 0);
        let facing = to_world(n.xyz * 2.0 - 1.0);
        let level = dot(facing / max(length(facing), 1e-3), p.up.xyz);
        let place = horizontal(p.cam.xyz + dir * d);
        let pools = sin(place.x * 0.011 + 1.3 * sin(place.y * 0.007)) + sin(place.y * 0.013 + 1.1 * sin(place.x * 0.009));
        let glance = smoothstep(0.26, 0.08, -up) * smoothstep(550.0, 1500.0, d);
        let wet = heat_there() * glance * smoothstep(0.90, 0.985, level) * smoothstep(-0.1, 0.9, pools + 0.35 * sin(p.depth.w * 1.7 + place.x * 0.05));
        c = vec4f(mix(c.rgb, sky_toward(vec3f(dir.x, dir.y, dir.z) - 2.0 * up * p.up.xyz) * vec3f(1.10, 1.04, 0.94), 0.62 * wet * c.a), c.a);
    }
    // The dust in it: a pale gold, as bright as the sky there.
    let dust = 0.60 * hot_air_in(heat_there(), d, up, 0.36);
    let gold = vec3f(1.13, 0.96, 0.70) * mix(luma(c.rgb), luma(sky_toward(dir)), 0.75);
    c = vec4f(mix(c.rgb, gold, dust * c.a), c.a);
    c = vec4f(c.rgb * mix(vec3f(1.0), vec3f(1.07, 1.01, 0.90), heat_there()), c.a);
    return c;
}

// So little of what lies behind shows no more, half a step of 255. Either way: the share can come out below 0, where the cloud is too bright by as
// much and the two cancel. Leaving the sky out there made bright dots, up to 39 of 255 (by Sailors' Island, clouds alone: Mac, 2026-12-31, 35abf0a5).
const Hidden = 0.002;

fn sky_at(vd: f32) -> bool {
    return Open || (!Near && is_sky(vd));
}

// The nearest of the samples round a pixel that lies as far as it does: how far from it (squared), which one, and its four's turn.
struct Nearest {
    away: f32,
    at: vec2i,
    turn: i32,
};
// Four of the 36 round it, by their turn: 0 to 8, row by row. Of two as near the earlier one counts, in whatever order they are looked at.
fn look_near(near: ptr<function, Nearest>, k: i32, base: vec2i, q: vec2f, lo: vec2i, vd: f32) {
    let c = base + 2 * vec2i(k % 3, k / 3) - vec2i(2);
    let far = textureGather(0, dist_tex, nearest_smp, (vec2f(c) + 1.0) / vec2f(lo)).wzxy;
    let same = select(abs(far - vd) < 0.1505 * max(min(far, vec4f(vd)), vec4f(1e-3)), vec4<bool>(sky_at(vd)), far >= vec4f(1e29));
    let x = vec2f(f32(c.x), f32(c.x + 1)) - q.x;
    let y = vec2f(f32(c.y), f32(c.y + 1)) - q.y;
    let off = select(vec4f(1e9), x.xyxy * x.xyxy + y.xxyy * y.xxyy, same);
    let least = min(min(off.x, off.y), min(off.z, off.w));
    if (least < (*near).away || (least == (*near).away && least < 1e9 && k < (*near).turn)) {
        let at = select(select(select(3, 2, off.z == least), 1, off.y == least), 0, off.x == least);
        (*near).away = least;
        (*near).at = c + vec2i(at & 1, at >> 1);
        (*near).turn = k;
    }
}

// The picture at a place in the frame: the clouds over the scene, or the sky.
fn composed(in: Corner, pos: vec2f) -> vec4f {
    let full = vec2i(pos.xy);
    let nd = vec2i(textureDimensions(normal_tex));
    var vd = 1e30;
    if (!Open) {
        vd = view_distance_of(textureLoad(depth_tex, full, 0).r);
    }
    var normal = vec4f(1.0, 0.5, 0.5, 0.0);
    if (Beyond && is_sky(vd)) {
        discard; // the open sky's own draw has it
    }
    if (Near) { // no fog comes so near, and only lightning asks which way a place faces
        if (in.under.w > 0.0) {
            normal = textureLoad(normal_tex, clamp(full, vec2i(0), nd - vec2i(1)), 0);
        }
    } else if (!sky_at(vd)) {
        normal = textureLoad(normal_tex, clamp(full, vec2i(0), nd - vec2i(1)), 0);
        if (debug_view() > 7.5) {
            return vec4f(fog_of(normal), normal.a, 0.0, 1.0);
        }
        vd = select(vd, 1e30, lost_in(fog_of(normal)) >= 1.0);
    } else if (debug_view() > 7.5) {
        return vec4f(0.0, 0.0, 0.0, 1.0);
    }
    let uv = pos.xy / p.size.xy;
    if (debug_view() > 0.5 && debug_view() < 1.5) {
        // World altitude, as 16 bits in r and g; b: sky.
        let vray = view_ray(uv);
        let dir = normalize(to_world(vray));
        var alt = 32767.0;
        if (!sky_at(vd)) {
            let t = vd / max(-vray.z, 1e-4) / p.row0.w;
            alt = dot(p.cam.xyz + dir * t, p.up.xyz);
        }
        let a = u32(clamp(alt + 32768.0, 0.0, 65535.0));
        return vec4f(f32(a >> 8u) / 255.0, f32(a & 255u) / 255.0, select(0.0, 1.0, sky_at(vd)), 1.0);
    }
    if (debug_view() > 1.5 && debug_view() < 2.5) {
        let raw = textureLoad(depth_tex, vec2i(pos.xy), 0).r;
        return vec4f(select(0.0, 1.0, sky_at(vd)), clamp(raw * 1000.0, 0.0, 1.0), clamp(raw * 1e6, 0.0, 1.0), 1.0);
    }
    let lo = vec2i(textureDimensions(cloud_tex));
    let q = uv * vec2f(lo) - 0.5;
    let base = vec2i(floor(q));
    let f = fract(q);
    // The four samples round it, (0, 0), (1, 0), (0, 1) and (1, 1) from `base`: how far each lies, and its share of the pixel.
    let there = textureGather(0, dist_tex, nearest_smp, (vec2f(base) + 1.0) / vec2f(lo)).wzxy;
    let bws = vec4f((1.0 - f.x) * (1.0 - f.y), f.x * (1.0 - f.y), (1.0 - f.x) * f.y, f.x * f.y);
    var cl: vec4f;
    var best_w = 1.0;
    var best = vec4f(0.0, 0.0, 0.0, 1.0);
    if (sky_at(vd) && all(there >= vec4f(1e29))) {
        cl = textureSampleLevel(cloud_tex, linear_smp, uv, 0.0); // most of a picture: open sky, and nothing else round it
    } else {
        var near = select(vec4f(0.0), vec4f(1.0), there >= vec4f(1e29));
        if (!Open) {
            near = closeness_of(vd, there);
        }
        let c0 = clamp(base, vec2i(0), lo - vec2i(1));
        let c1 = clamp(base + vec2i(1), vec2i(0), lo - vec2i(1));
        let s0 = textureLoad(cloud_tex, c0, 0);
        let s1 = textureLoad(cloud_tex, vec2i(c1.x, c0.y), 0);
        let s2 = textureLoad(cloud_tex, vec2i(c0.x, c1.y), 0);
        let s3 = textureLoad(cloud_tex, c1, 0);
        let w = bws * near + 1e-5 * bws;
        cl = (s0 * w.x + s1 * w.y + s2 * w.z + s3 * w.w) / (w.x + w.y + w.z + w.w);
        best_w = max(max(near.x, near.y), max(near.z, near.w));
        best = select(select(select(s3, s2, near.z >= best_w), s1, near.y >= best_w), s0, near.x >= best_w);
    }
    if (best_w < 0.05) {
        // Something so small, or of which so little is there, that no sample round it met it: a mast, the last of a ship that
        // dissolves (skies_scene_dissolve), or the sky in its gaps. A sample that lies as far has the clouds before it; one of the
        // sky has all of them, and laid over the ship they took a strip out of it (by Sailors' Island, tick 2725: Mac, 2026-12-28,
        // 02512862).
        // The 36 round it, four at a time: in a field of rocks a good part of the picture is grit that comes here.
        var near: Nearest;
        near.away = 1e9;
        near.at = base;
        near.turn = 9;
        look_near(&near, 1, base, q, lo, vd);
        look_near(&near, 3, base, q, lo, vd);
        look_near(&near, 5, base, q, lo, vd);
        look_near(&near, 7, base, q, lo, vd);
        let x = 1.0 + min(f.x, 1.0 - f.x);
        let y = 1.0 + min(f.y, 1.0 - f.y);
        if (near.away > (x * x + y * y) * 0.9999) {
            look_near(&near, 0, base, q, lo, vd);
            look_near(&near, 2, base, q, lo, vd);
            look_near(&near, 6, base, q, lo, vd);
            look_near(&near, 8, base, q, lo, vd);
        }
        let nearest = near.away;
        let found = near.at;
        if (nearest < 1e9) {
            best = textureLoad(cloud_tex, clamp(found, vec2i(0), lo - vec2i(1)), 0);
        }
        cl = best;
        if (sky_at(vd) && p.fog.w > 0.5) {
            // Every sample round it is of scenery, as where land is half a step from wholly lost in the fog: what lies behind that is
            // the sky's cloud, and the bare sky in its place showed as bright dots along the line.
            for (var k = 0; k < 4; k++) {
                let b = textureLoad(behind_tex, clamp(base + vec2i(k & 1, k >> 1), vec2i(0), lo - vec2i(1)), 0);
                cl = select(cl, b, b.a < cl.a);
            }
        }
    }
    cl = vec4f(cl.rgb * p.look2.x, 1.0 - (1.0 - cl.a) * p.look2.x);
    if (debug_view() > 6.5) {
        discard;
    }
    if (debug_view() > 2.5 && debug_view() < 3.5) {
        return vec4f(cl.rgb, 1.0);
    }
    if (sky_at(vd) && st.seen.x > 0.5 && p.look.w < 0.5) {
        // Open sky: a clean gradient in the game's sky colour replaces its painted
        // cloud layers, so only the real clouds show.
        let dir = normalize(to_world(view_ray(uv)));
        var seen = cl.rgb;
        if (abs(cl.a) > Hidden) {
            seen += sky_lit(in, dir) * cl.a;
        }
        return vec4f(with_sun(seen, dir, cl.a, 1.0, in.seen), 1.0);
    }
    if (!Near && !sky_at(vd) && st.seen.x > 0.5 && p.look.w < 0.5) {
        // Scenery in the fog: the game faded it toward its fog colour, which is its own
        // sky's, gone from behind it. Fade it toward what now lies behind it (the clouds
        // past it over the gradient) by as much, so a far island melts into the clouds
        // as it did into the game's sky, instead of standing out as a flat fog-coloured
        // shape that blinks as the far plane culls its parts.
        let mist = misted(fog_of(normal), uv, vd);
        let gone = max(lost_in(fog_of(normal)), mist);
        let fog = mix(fog_of(normal), 1.0, gone);
        if (fog > 0.002) {
            var bw = bws;
            if (has_weather()) { // nothing of what lies behind far land is known from a sample of something near
                bw = bws * select(vec4f(1.0), vec4f(1e-3), there < vec4f(0.5 * vd)) + 1e-6;
            }
            let c0 = clamp(base, vec2i(0), lo - vec2i(1));
            let c1 = clamp(base + vec2i(1), vec2i(0), lo - vec2i(1));
            var b = textureLoad(behind_tex, c0, 0) * bw.x + textureLoad(behind_tex, vec2i(c1.x, c0.y), 0) * bw.y +
                    textureLoad(behind_tex, vec2i(c0.x, c1.y), 0) * bw.z + textureLoad(behind_tex, c1, 0) * bw.w;
            if (has_weather()) {
                b /= bw.x + bw.y + bw.z + bw.w;
            }
            b = vec4f(b.rgb * p.look2.x, 1.0 - (1.0 - b.a) * p.look2.x);
            let behind = b.rgb + sky_lit(in, normalize(to_world(view_ray(uv)))) * b.a;
            let scene = scene_at(pos);
            let faded = mix(max(scene + fog * (behind - p.fog.rgb), vec3f(0.0)), behind, gone);
            if (has_weather()) {
                // The scenery's own part takes the weather, with the clouds before it. What the fog put there becomes the
                // whole sky as it is beside the land (`behind`), so that nothing tells where the fog has hidden all of it.
                let own = in_weather(in, max(scene - fog * p.fog.rgb, vec3f(0.0)) * (1.0 - gone), normal, uv, vd);
                if (p.look2.w > 0.0) {
                    cl = vec4f(cl.rgb * (1.0 - min(own, vec3f(1.0)) * cl.a), cl.a);
                }
                let far = mix(behind, min(behind, p.fog.rgb), shape_in_fog(behind, vd) * (1.0 - mist));
                // Far off it is never brighter than all there is along the same look (`behind`). The rain before it, which
                // the march leaves out before a wall of cloud, and its own light, that of the sky by the ship, laid it over a
                // dark cloud as a pale glassy shape.
                var seen = mix(cl.rgb, far, fog) + own * cl.a;
                // The same for what a storm's rain and cloud mostly cover, however light the fog: Glacia's white ice, far off by the
                // tornadoes.
                let veiled = smoothstep(0.25, 0.60, 1.0 - cl.a) * smoothstep(0.2, 0.5, p.weather.x) *
                             max(smoothstep(0.06, 0.45, fog), smoothstep(0.06, 0.11, fog) * smoothstep(3000.0, 4200.0, vd / p.row0.w));
                // A little darker than that, so that a coast tells from the fog, but not where the fog, or the rain and cloud before it, have all
                // but hidden it: there it stood as a flat shape, and its edge jumped to the sky's colour where the last of it went. By the
                // fog alone it still did in the tornadoes' storm, whose rain hides land in half a fog (Mac, 2026-12-26, 381f5081).
                let most = mix(0.94, 1.0, smoothstep(0.55, 0.86, 1.0 - cl.a * (1.0 - fog))) * luma(behind);
                // It lets go over most of the fog's range: from 0.45 to 0.12 an island before the Dark Rift's black went from an outline to a lit
                // rock in 4 s of flying, and seemed to pop in (Mac, 2026-12-27, 9655390a: fog 0.35 at tick 2670, 0.14 at 2770).
                seen *= mix(1.0, min(1.0, most / max(luma(seen), 1e-4)), max(smoothstep(0.10, 0.85, fog), veiled));
                return vec4f(with_sun(seen, normalize(to_world(view_ray(uv))), b.a, fog, in.seen), 1.0);
            }
            if (p.look2.w > 0.0) {
                // What lies before the land is mostly beams, light laid over it as over the clouds round it.
                cl = vec4f(cl.rgb * (1.0 - min(faded, vec3f(1.0)) * cl.a), cl.a);
            }
            return vec4f(with_sun(cl.rgb + faded * cl.a, normalize(to_world(view_ray(uv))), cl.a * b.a, fog, in.seen), 1.0);
        }
    }
    if (!sky_at(vd) && (st.seen.x > 0.5 || p.look2.z > 0.5) && has_weather()) {
        var seen = cl.rgb;
        if (abs(cl.a) > Hidden) {
            seen += in_weather(in, scene_at(pos), normal, uv, vd) * cl.a;
        }
        return vec4f(with_sun(seen, normalize(to_world(view_ray(uv))), cl.a, 0.0, in.seen), 1.0);
    }
    if (!Sunless && p.disc.w > 0.0 && in.seen > 0.01 && !sky_at(vd) && st.seen.x > 0.5 && p.look.w < 0.5) {
        // Near scenery: the sun's glare spills over what stands in front of it.
        let dir = normalize(to_world(view_ray(uv)));
        if (dot(dir, p.disc.xyz) > 0.5) {
            return vec4f(with_sun(cl.rgb + scene_at(pos) * cl.a, dir, cl.a, 0.0, in.seen), 1.0);
        }
    }
    if (cl.a > 0.998) {
        discard;
    }
    return vec4f(cl.rgb, 1.0 - cl.a);
}
)";

/* A shader with the common declarations (WGSL's module scope is order-free); those that have no uniforms
 * (the noise and the smoothing) go alone. */
/* MarchShader for a picture with tornadoes in it: with the lines that lay them among the clouds. The other marches have those as comments, so
 * that their text stays what it was once it is compiled (an Apple chip went wrong over less: tools/scene/clouds, jobs/again.json). */
std::string carded_march() {
    static constexpr std::string_view Card = "//@card ", Plain = "//@plain";
    std::string text;
    for (std::string_view rest = MarchShader; !rest.empty();) {
        const size_t end = std::min(rest.find('\n'), rest.size() - 1) + 1;
        const std::string_view line = rest.substr(0, end);
        rest.remove_prefix(end);
        if (line.starts_with(Card)) {
            text += line.substr(Card.size());
        } else if (line.find(Plain) == line.npos) {
            text += line;
        }
    }
    return text;
}

wgpu::ShaderModule make_module(const wgpu::Device &device, const char *body, const char *label, bool stormy = false,
                                bool lean = false, bool plain = false, bool sunless = false, bool open = false, int part = 0) {
    const std::string code = body == NoiseShader || body == HalveShader || body == SmoothShader
                                 ? std::string(body)
                                 : std::string(stormy ? "const Stormy = true;\n" : "const Stormy = false;\n") +
                                       (lean ? "const Lean = true;\n" : "const Lean = false;\n") + Common +
                                       (body == CompositeShader ? plain ? "const Plain = true;\n" : "const Plain = false;\n" : "") +
                                       (body == CompositeShader ? sunless ? "const Sunless = true;\n" : "const Sunless = false;\n" : "") +
                                       (body == CompositeShader ? part == 1 ? "const Near = true;\n" : "const Near = false;\n" : "") +
                                       (body == CompositeShader ? part == 2 ? "const Beyond = true;\n" : "const Beyond = false;\n" : "") +
                                       (body == CompositeShader ? open ? "const Open = true;\n" : "const Open = false;\n" : "") +
                                       (body == CompositeShader ? ShimmerShader : "") + body;
    wgpu::ShaderSourceWGSL source;
    source.code = code.c_str();
    const wgpu::ShaderModuleDescriptor descriptor{.nextInChain = &source, .label = label};
    return device.CreateShaderModule(&descriptor);
}

wgpu::BindGroupLayoutEntry texture_entry(uint32_t binding, wgpu::ShaderStage stage, wgpu::TextureSampleType type,
                                         wgpu::TextureViewDimension dimension = wgpu::TextureViewDimension::e2D) {
    wgpu::BindGroupLayoutEntry entry{.binding = binding, .visibility = stage};
    entry.texture = {.sampleType = type, .viewDimension = dimension};
    return entry;
}

wgpu::BindGroupLayoutEntry sampler_entry(uint32_t binding, wgpu::ShaderStage stage, wgpu::SamplerBindingType type) {
    wgpu::BindGroupLayoutEntry entry{.binding = binding, .visibility = stage};
    entry.sampler = {.type = type};
    return entry;
}

wgpu::BindGroupLayoutEntry buffer_entry(uint32_t binding, wgpu::ShaderStage stage, wgpu::BufferBindingType type,
                                        uint64_t size) {
    wgpu::BindGroupLayoutEntry entry{.binding = binding, .visibility = stage};
    entry.buffer = {.type = type, .minBindingSize = size};
    return entry;
}

wgpu::BindGroupLayoutEntry storage_entry(uint32_t binding, wgpu::TextureFormat format,
                                         wgpu::TextureViewDimension dimension = wgpu::TextureViewDimension::e2D) {
    wgpu::BindGroupLayoutEntry entry{.binding = binding, .visibility = wgpu::ShaderStage::Compute};
    entry.storageTexture = {.access = wgpu::StorageTextureAccess::WriteOnly, .format = format,
                            .viewDimension = dimension};
    return entry;
}

wgpu::BindGroupLayout make_layout(const wgpu::Device &device, const wgpu::BindGroupLayoutEntry *entries, size_t count,
                                  const char *label) {
    const wgpu::BindGroupLayoutDescriptor descriptor{.label = label, .entryCount = count, .entries = entries};
    return device.CreateBindGroupLayout(&descriptor);
}

wgpu::ComputePipeline make_compute(const wgpu::Device &device, const wgpu::BindGroupLayout &layout, const char *body,
                                   const char *entry, const char *label, bool stormy = false, bool lean = false) {
    const wgpu::PipelineLayoutDescriptor layout_descriptor{
        .label = label, .bindGroupLayoutCount = 1, .bindGroupLayouts = &layout};
    const wgpu::ComputePipelineDescriptor descriptor{
        .label = label,
        .layout = device.CreatePipelineLayout(&layout_descriptor),
        .compute = {.module = make_module(device, body, label, stormy, lean), .entryPoint = entry},
    };
    return device.CreateComputePipeline(&descriptor);
}

/* The march with weather, or a handheld's (lean), made the first time it is asked for. */
const wgpu::ComputePipeline &stormy_march(const wgpu::Device &device, bool lean) {
    if (!lean && !storm_map_pipeline) {
        storm_map_pipeline = make_compute(device, storm_map_layout, MarchShader, "map_storms", "skies clouds storm map", true);
    }
    wgpu::ComputePipeline &pipeline = lean ? march_lean : march_stormy;
    if (!pipeline) {
        pipeline = make_compute(device, march_layout, MarchShader, "march",
                                lean ? "skies clouds march, stormy, a handheld's" : "skies clouds march, stormy", true, lean);
    }
    return pipeline;
}

/* SKIES_REAL_CLOUDS_TRIALS=<file>:<file>...: each file is a march with weather to try (tools/scene/clouds/trials.py writes
 * them), and "-" is the game's own. They take turns, a picture each, and with AURORA_GPU_TIMES each has its own line,
 * "March <file>": so all of them meet the same scene and the same load beside the game, which two runs never do. */
struct Trial {
    std::string name; /* gpu_prof drops digits at the end, hence the dot */
    wgpu::ComputePipeline pipeline;
};
Trial *trial_march(const wgpu::Device &device, bool lean) {
    static std::vector<Trial> trials = [&] {
        std::vector<Trial> found;
        const char *list = getenv("SKIES_REAL_CLOUDS_TRIALS");
        for (std::string rest = list != nullptr ? list : ""; !rest.empty();) {
            const size_t end = rest.find(':');
            const std::string path = rest.substr(0, end);
            rest = end == std::string::npos ? "" : rest.substr(end + 1);
            if (path == "-") {
                found.push_back({"March as it is.", stormy_march(device, lean)});
                continue;
            }
            std::ifstream file(path);
            const std::string body((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
            if (body.empty()) {
                skies_log(SKIES_LOG_ERROR, MODULE, "trial march %s: no such file", path.c_str());
                continue;
            }
            const size_t slash = path.rfind('/');
            found.push_back({"March " + path.substr(slash == std::string::npos ? 0 : slash + 1) + ".",
                             make_compute(device, march_layout, body.c_str(), "march", "skies clouds march, a trial", true, lean)});
        }
        return found;
    }();
    static size_t turn;
    return trials.empty() ? nullptr : &trials[turn++ % trials.size()];
}

/* The shaders and the compute pipelines (look_pipelines.hpp). */
void make_shaders(const wgpu::Device &device) {
    constexpr auto C = wgpu::ShaderStage::Compute;
    constexpr auto F = wgpu::ShaderStage::Fragment;
    constexpr auto VF = wgpu::ShaderStage::Vertex | wgpu::ShaderStage::Fragment;
    {
        const wgpu::BindGroupLayoutEntry entries[] = {
            storage_entry(0, wgpu::TextureFormat::RGBA8Unorm, wgpu::TextureViewDimension::e3D)};
        noise_layout = make_layout(device, entries, 1, "skies clouds noise");
        noise_pipeline = make_compute(device, noise_layout, NoiseShader, "make_noise", "skies clouds noise");
    }
    {
        const wgpu::BindGroupLayoutEntry entries[] = {
            storage_entry(0, wgpu::TextureFormat::RGBA8Unorm, wgpu::TextureViewDimension::e3D),
            texture_entry(1, C, wgpu::TextureSampleType::Float, wgpu::TextureViewDimension::e3D)};
        halve_layout = make_layout(device, entries, 2, "skies clouds noise, halved");
        halve_pipeline = make_compute(device, halve_layout, HalveShader, "halve", "skies clouds noise, halved");
    }
    {
        const wgpu::BindGroupLayoutEntry entries[] = {
            texture_entry(0, C, wgpu::TextureSampleType::UnfilterableFloat),
            texture_entry(1, C, wgpu::TextureSampleType::UnfilterableFloat),
            buffer_entry(2, C, wgpu::BufferBindingType::Uniform, UniformSize),
            buffer_entry(3, C, wgpu::BufferBindingType::Storage, StateSize),
        };
        sky_layout = make_layout(device, entries, 4, "skies clouds sky");
        sky_pipeline = make_compute(device, sky_layout, SkyShader, "sky_colour", "skies clouds sky");
    }
    {
        wgpu::BindGroupLayoutEntry sampler{.binding = 2, .visibility = C};
        sampler.sampler = {.type = wgpu::SamplerBindingType::Filtering};
        const wgpu::BindGroupLayoutEntry entries[] = {
            texture_entry(0, C, wgpu::TextureSampleType::UnfilterableFloat),
            texture_entry(1, C, wgpu::TextureSampleType::Float, wgpu::TextureViewDimension::e3D),
            sampler,
            buffer_entry(3, C, wgpu::BufferBindingType::Uniform, UniformSize),
            buffer_entry(4, C, wgpu::BufferBindingType::Storage, StateSize),
            storage_entry(5, wgpu::TextureFormat::RGBA16Float),
            storage_entry(6, wgpu::TextureFormat::R32Float),
            texture_entry(7, C, wgpu::TextureSampleType::UnfilterableFloat),
            storage_entry(8, wgpu::TextureFormat::RGBA16Float),
            storage_entry(9, wgpu::TextureFormat::RGBA16Float),
            texture_entry(10, C, wgpu::TextureSampleType::Float),
            texture_entry(11, C, wgpu::TextureSampleType::Float),
            texture_entry(12, C, wgpu::TextureSampleType::Float),
        };
        march_layout = make_layout(device, entries, 13, "skies clouds march");
        const wgpu::BindGroupLayoutEntry map_entries[] = {
            sampler,
            buffer_entry(3, C, wgpu::BufferBindingType::Uniform, UniformSize),
            texture_entry(11, C, wgpu::TextureSampleType::Float),
            storage_entry(13, wgpu::TextureFormat::RGBA16Float),
        };
        storm_map_layout = make_layout(device, map_entries, 4, "skies clouds storm map");
        march_pipeline = make_compute(device, march_layout, MarchShader, "march", "skies clouds march");
        if (skies_weather_enabled()) {
            stormy_march(device, skies_handheld());
        }
    }
    {
        constexpr auto Unfiltered = wgpu::TextureSampleType::UnfilterableFloat;
        const wgpu::BindGroupLayoutEntry entries[] = {
            texture_entry(0, C, Unfiltered),
            texture_entry(1, C, Unfiltered),
            buffer_entry(2, C, wgpu::BufferBindingType::Uniform, UniformSize),
            buffer_entry(3, C, wgpu::BufferBindingType::Uniform, BeforeSize),
            texture_entry(4, C, Unfiltered),
            texture_entry(5, C, Unfiltered),
            texture_entry(6, C, Unfiltered),
            texture_entry(7, C, Unfiltered),
            texture_entry(8, C, Unfiltered),
            texture_entry(9, C, Unfiltered),
            texture_entry(10, C, Unfiltered),
            storage_entry(11, wgpu::TextureFormat::RGBA16Float),
            storage_entry(12, wgpu::TextureFormat::RGBA16Float),
            storage_entry(13, wgpu::TextureFormat::R32Float),
            storage_entry(14, wgpu::TextureFormat::RGBA16Float),
        };
        resolve_layout = make_layout(device, entries, 15, "skies clouds fill in");
        resolve_pipeline = make_compute(device, resolve_layout, ResolveShader, "fill_in", "skies clouds fill in");
    }
    {
        const wgpu::BindGroupLayoutEntry entries[] = {
            texture_entry(0, C, wgpu::TextureSampleType::UnfilterableFloat),
            texture_entry(1, C, wgpu::TextureSampleType::UnfilterableFloat),
            texture_entry(2, C, wgpu::TextureSampleType::UnfilterableFloat),
            storage_entry(3, wgpu::TextureFormat::RGBA16Float),
            storage_entry(4, wgpu::TextureFormat::RGBA16Float),
            texture_entry(5, C, wgpu::TextureSampleType::UnfilterableFloat),
        };
        smooth_layout = make_layout(device, entries, 6, "skies clouds smooth");
        smooth_pipeline = make_compute(device, smooth_layout, SmoothShader, "smooth_clouds", "skies clouds smooth");
    }
    {
        const wgpu::BindGroupLayoutEntry entries[] = {
            texture_entry(0, F, wgpu::TextureSampleType::UnfilterableFloat),
            texture_entry(1, VF, wgpu::TextureSampleType::Float),
            texture_entry(2, VF, wgpu::TextureSampleType::UnfilterableFloat),
            buffer_entry(3, VF, wgpu::BufferBindingType::Uniform, UniformSize),
            buffer_entry(4, VF, wgpu::BufferBindingType::Uniform, StateSize),
            texture_entry(5, F, wgpu::TextureSampleType::UnfilterableFloat),
            texture_entry(6, F, wgpu::TextureSampleType::UnfilterableFloat),
            texture_entry(7, F, wgpu::TextureSampleType::UnfilterableFloat),
            sampler_entry(8, F, wgpu::SamplerBindingType::NonFiltering),
            sampler_entry(9, F, wgpu::SamplerBindingType::Filtering),
        };
        composite_layout = make_layout(device, entries, std::size(entries), "skies clouds composite");
        composite_module = make_module(device, CompositeShader, "skies clouds composite");
        composite_plain_module = make_module(device, CompositeShader, "skies clouds composite, plain", false, false, true);
        composite_sunless_module = make_module(device, CompositeShader, "skies clouds composite, sunless", false, false, true, true);
        open_module = make_module(device, CompositeShader, "skies clouds composite, open sky", false, false, true, false, true);
        near_module = make_module(device, CompositeShader, "skies clouds composite, near", false, false, true, false, false, 1);
        beyond_module = make_module(device, CompositeShader, "skies clouds composite, beyond", false, false, true, false, false, 2);
        near_sunless_module = make_module(device, CompositeShader, "skies clouds composite, near, sunless", false, false, true, true, false, 1);
        beyond_sunless_module = make_module(device, CompositeShader, "skies clouds composite, beyond, sunless", false, false, true, true, false, 2);
        open_sunless_module = make_module(device, CompositeShader, "skies clouds composite, open sky, sunless", false, false, true, true, true);
    }
}

/* The noise texture and the state buffer, once. Render worker. */
void make_resources(const wgpu::Device &device) {
    if (state) {
        return;
    }
    const wgpu::TextureDescriptor noise_descriptor{
        .label = "skies clouds noise",
        .usage = wgpu::TextureUsage::StorageBinding | wgpu::TextureUsage::TextureBinding,
        .dimension = wgpu::TextureDimension::e3D,
        .size = {NoiseSize, NoiseSize, NoiseSize},
        .format = wgpu::TextureFormat::RGBA8Unorm,
        .mipLevelCount = NoiseLevels,
    };
    noise = device.CreateTexture(&noise_descriptor);
    noise_view = noise.CreateView();
    const wgpu::SamplerDescriptor sampler_descriptor{
        .label = "skies clouds noise",
        .addressModeU = wgpu::AddressMode::Repeat,
        .addressModeV = wgpu::AddressMode::Repeat,
        .addressModeW = wgpu::AddressMode::Repeat,
        .magFilter = wgpu::FilterMode::Linear,
        .minFilter = wgpu::FilterMode::Linear,
    };
    noise_sampler = device.CreateSampler(&sampler_descriptor);
    wgpu::SamplerDescriptor clamped{.label = "skies clouds nearest"};
    nearest_sampler = device.CreateSampler(&clamped);
    clamped.label = "skies clouds linear";
    clamped.magFilter = clamped.minFilter = wgpu::FilterMode::Linear;
    linear_sampler = device.CreateSampler(&clamped);
    const wgpu::BufferDescriptor state_descriptor{
        .label = "skies clouds state",
        .usage = wgpu::BufferUsage::Storage | wgpu::BufferUsage::Uniform | wgpu::BufferUsage::CopyDst | wgpu::BufferUsage::CopySrc,
        .size = StateSize,
    };
    state = device.CreateBuffer(&state_descriptor);
    const float zero[StateSize / 4] = {};
    device.GetQueue().WriteBuffer(state, 0, zero, sizeof(zero));
    const wgpu::BufferDescriptor before_descriptor{
        .label = "skies clouds no picture before",
        .usage = wgpu::BufferUsage::Uniform | wgpu::BufferUsage::CopyDst,
        .size = BeforeSize,
    };
    no_before = device.CreateBuffer(&before_descriptor);
    const float none[BeforeSize / 4] = {};
    device.GetQueue().WriteBuffer(no_before, 0, none, sizeof(none));
    const wgpu::TextureDescriptor normals_descriptor{
        .label = "skies clouds no normals",
        .usage = wgpu::TextureUsage::TextureBinding | wgpu::TextureUsage::CopyDst,
        .size = {1, 1, 1},
        .format = wgpu::TextureFormat::RGBA8Unorm,
    };
    const wgpu::Texture normals = device.CreateTexture(&normals_descriptor);
    /* No normal, nothing fogged: (1, 0, 0) with alpha 0, as aurora writes for a draw
     * without a normal and without fog. */
    const uint8_t texel[4] = {255, 128, 128, 0};
    const wgpu::TexelCopyTextureInfo destination{.texture = normals};
    const wgpu::TexelCopyBufferLayout data_layout{.bytesPerRow = 4, .rowsPerImage = 1};
    const wgpu::Extent3D extent{1, 1, 1};
    device.GetQueue().WriteTexture(&destination, texel, sizeof(texel), &data_layout, &extent);
    no_normals = normals.CreateView();
    const wgpu::TextureDescriptor walls_descriptor{
        .label = "skies clouds no walls",
        .usage = wgpu::TextureUsage::TextureBinding,
        .size = {1, 1, 1},
        .format = wgpu::TextureFormat::RGBA16Float,
    };
    no_walls = device.CreateTexture(&walls_descriptor).CreateView();
}

/* A walls' map on the GPU, by its version. Render worker. */
wgpu::TextureView wall_view(const wgpu::Device &device, uint32_t version) {
    if (version == 0) {
        return no_walls;
    }
    const uint32_t at = version % WallMaps;
    if (wall_versions[at] != version) {
        std::shared_ptr<const WallMap> map;
        {
            std::lock_guard lock(slot_mutex);
            map = wall_maps[at];
        }
        if (map == nullptr || map->version != version) {
            return no_walls;
        }
        if (!wall_textures[at]) {
            const wgpu::TextureDescriptor descriptor{
                .label = "skies clouds walls",
                .usage = wgpu::TextureUsage::TextureBinding | wgpu::TextureUsage::CopyDst,
                .size = {WallMapSize, WallMapSize, 1},
                .format = wgpu::TextureFormat::RGBA16Float,
            };
            wall_textures[at] = device.CreateTexture(&descriptor);
            wall_views[at] = wall_textures[at].CreateView();
        }
        const wgpu::TexelCopyTextureInfo destination{.texture = wall_textures[at]};
        const wgpu::TexelCopyBufferLayout layout{.bytesPerRow = WallMapSize * 8, .rowsPerImage = WallMapSize};
        const wgpu::Extent3D extent{WallMapSize, WallMapSize, 1};
        device.GetQueue().WriteTexture(&destination, map->texels.data(), map->texels.size() * sizeof(uint16_t), &layout, &extent);
        wall_versions[at] = version;
    }
    return wall_views[at];
}

/* How far the Dark Rift's line is, over the whole world map. Render worker. */
wgpu::TextureView rift_view(const wgpu::Device &device, bool weather) {
    if (!weather) {
        return no_walls;
    }
    if (!rift_line_view) {
        const std::vector<uint16_t> texels = skies_dark_wall_map();
        const wgpu::Extent3D extent{DarkMapWide, DarkMapHigh, 1};
        const wgpu::TextureDescriptor descriptor{
            .label = "skies clouds rift",
            .usage = wgpu::TextureUsage::TextureBinding | wgpu::TextureUsage::CopyDst,
            .size = extent,
            .format = wgpu::TextureFormat::RGBA16Float,
        };
        const wgpu::Texture texture = device.CreateTexture(&descriptor);
        const wgpu::TexelCopyTextureInfo destination{.texture = texture};
        const wgpu::TexelCopyBufferLayout layout{.bytesPerRow = DarkMapWide * 8, .rowsPerImage = DarkMapHigh};
        device.GetQueue().WriteTexture(&destination, texels.data(), texels.size() * sizeof(uint16_t), &layout, &extent);
        rift_line_view = texture.CreateView();
    }
    return rift_line_view;
}

/* The storms' map, which map_storms fills before each march. Render worker. */
wgpu::TextureView storm_map(const wgpu::Device &device) {
    if (!storm_map_view) {
        const wgpu::TextureDescriptor descriptor{
            .label = "skies clouds storm map",
            .usage = wgpu::TextureUsage::StorageBinding | wgpu::TextureUsage::TextureBinding,
            .size = {StormMapSize, StormMapSize, 1},
            .format = wgpu::TextureFormat::RGBA16Float,
        };
        storm_map_view = device.CreateTexture(&descriptor).CreateView();
    }
    return storm_map_view;
}

/* The targets for a march's samples at a size; `all` with their distances and the lightning's. Render worker. */
void make_samples(const wgpu::Device &device, Samples &samples, uint32_t width, uint32_t height, bool all) {
    if (samples.cloud && samples.width == width && samples.height == height) {
        return;
    }
    samples = {.width = width, .height = height};
    const auto target = [&](const char *label, wgpu::TextureFormat format) {
        const wgpu::TextureDescriptor descriptor{
            .label = label,
            .usage = wgpu::TextureUsage::StorageBinding | wgpu::TextureUsage::TextureBinding,
            .size = {width, height, 1},
            .format = format,
        };
        return device.CreateTexture(&descriptor).CreateView();
    };
    samples.cloud = target("skies clouds", wgpu::TextureFormat::RGBA16Float);
    samples.behind = target("skies clouds behind", wgpu::TextureFormat::RGBA16Float);
    if (all) {
        samples.distance = target("skies clouds distance", wgpu::TextureFormat::R32Float);
        samples.front = target("skies clouds front", wgpu::TextureFormat::RGBA16Float);
    }
}

/* The march's size along a side of `full` pixels, in a picture `height` lines high: `res` of
 * it, down to what leaves `lines` lines, since the clouds are soft and the march's cost goes by
 * its pixels. */
uint32_t march_size(uint32_t full, uint32_t height) {
    const float part = std::min(std::clamp(t.res, 0.125f, 1.0f), t.lines / float(std::max(height, 1u))) * ease_share();
    return std::max(1u, uint32_t(std::lround(float(full) * part)));
}

/* What of the picture a composite's pipeline draws: all, the open sky, what stands before it (CompositeShader's sky_edge), or of that what is
 * nearer than a depth and what is not, the sky among it (Payload::near_edge, which the viewport gives the draw). */
enum class Part { All, Sky, Rest, Near, Beyond };

/* The composite's pipeline for a layout, of any of the modules. */
wgpu::RenderPipeline composite_of(const wgpu::ShaderModule &module, const wgpu::Device &device, const aurora::gfx::RenderTargetLayout &layout,
                                  Part part = Part::All) {
    const wgpu::PipelineLayoutDescriptor pipeline_layout_descriptor{
        .label = "skies clouds composite", .bindGroupLayoutCount = 1, .bindGroupLayouts = &composite_layout};
    const wgpu::PipelineLayout pipeline_layout = device.CreatePipelineLayout(&pipeline_layout_descriptor);
    /* Premultiplied: the cloud's light plus the scene through what the cloud lets
     * pass; the scene's alpha is kept. */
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
        .module = module, .entryPoint = "fs", .targetCount = layout.colorAttachmentCount, .targets = targets};
    wgpu::DepthStencilState depth{
        .format = layout.depthStencilFormat,
        .depthWriteEnabled = wgpu::OptionalBool::False,
        .depthCompare = wgpu::CompareFunction::Always,
    };
    if (part != Part::All) {
        /* What is drawn lies at the sky's edge, or at the near part's: the sky, or what lies beyond, at it or past it, the rest short of it. */
        const bool reversed = aurora::gfx::uses_reversed_z();
        depth.depthCompare = part == Part::Sky || part == Part::Beyond ? reversed ? wgpu::CompareFunction::GreaterEqual : wgpu::CompareFunction::LessEqual
                             : reversed        ? wgpu::CompareFunction::Less
                                               : wgpu::CompareFunction::Greater;
    }
    const wgpu::RenderPipelineDescriptor descriptor{
        .label = "skies clouds composite",
        .layout = pipeline_layout,
        .vertex = {.module = module, .entryPoint = "vs"},
        .primitive = {.topology = wgpu::PrimitiveTopology::TriangleList},
        .depthStencil = layout.depthStencilFormat != wgpu::TextureFormat::Undefined ? &depth : nullptr,
        .multisample = {.count = layout.sampleCount},
        .fragment = &fragment,
    };
    return device.CreateRenderPipeline(&descriptor);
}

wgpu::RenderPipeline make_composite(const wgpu::Device &device, const aurora::gfx::RenderTargetLayout &layout) {
    return composite_of(composite_module, device, layout);
}
wgpu::RenderPipeline make_plain_composite(const wgpu::Device &device, const aurora::gfx::RenderTargetLayout &layout) {
    return composite_of(composite_plain_module, device, layout);
}
wgpu::RenderPipeline make_sunless_composite(const wgpu::Device &device, const aurora::gfx::RenderTargetLayout &layout) {
    return composite_of(composite_sunless_module, device, layout);
}
/* Whether a layout can have the open sky drawn apart. With MSAA it can't: a pixel at an edge would be drawn by both, each for its own
 * samples, and the shader has one answer for all of them. */
bool can_split(const aurora::gfx::RenderTargetLayout &layout) {
    return layout.sampleCount <= 1 && layout.depthStencilFormat != wgpu::TextureFormat::Undefined;
}
template <const wgpu::ShaderModule &Module, Part Drawn>
wgpu::RenderPipeline make_part(const wgpu::Device &device, const aurora::gfx::RenderTargetLayout &layout) {
    return can_split(layout) ? composite_of(Module, device, layout, Drawn) : nullptr;
}
void make_no_shaders(const wgpu::Device &) {}
int storms_wanted() { return skies_real_clouds_wanted() && skies_weather_enabled(); }

LookPipelines pipelines("real clouds", skies_real_clouds_wanted, make_shaders, make_composite);
/* The composite without the code of what a picture seldom has (CompositeShader's Plain); until it is built the other draws. */
LookPipelines plain_pipelines("real clouds, plain", skies_real_clouds_wanted, make_no_shaders, make_plain_composite);
/* And that without the sun and the lightning, for a storm; until it is built the plain one draws. */
LookPipelines sunless_pipelines("real clouds in a storm", storms_wanted, make_no_shaders, make_sunless_composite);

/* The same two in two draws, the open sky with a short shader of its own (Open) and the rest with theirs; until both are built one draws all. */
struct Split {
    LookPipelines sky, rest;
};
Split plain_split{{"real clouds, open sky", skies_real_clouds_wanted, make_no_shaders, make_part<open_module, Part::Sky>},
                  {"real clouds before the sky", skies_real_clouds_wanted, make_no_shaders, make_part<composite_plain_module, Part::Rest>}};
Split sunless_split{{"real clouds in a storm, open sky", storms_wanted, make_no_shaders, make_part<open_sunless_module, Part::Sky>},
                    {"real clouds in a storm, before the sky", storms_wanted, make_no_shaders, make_part<composite_sunless_module, Part::Rest>}};
/* And on a handheld with weather `rest` in two: what stands nearer than any fog begins (Near), and what lies beyond (Beyond). Nearly all of a
 * field of stones is near, and what a pixel cost there was the length of its shader, not what of it ran (docs/real-clouds.md). */
int near_wanted() { return storms_wanted() && skies_handheld(); }
struct Parted {
    LookPipelines near, beyond;
};
Parted plain_parted{{"real clouds before near scenery", near_wanted, make_no_shaders, make_part<near_module, Part::Near>},
                    {"real clouds before far scenery", near_wanted, make_no_shaders, make_part<beyond_module, Part::Beyond>}};
Parted sunless_parted{{"real clouds in a storm, before near scenery", near_wanted, make_no_shaders, make_part<near_sunless_module, Part::Near>},
                      {"real clouds in a storm, before far scenery", near_wanted, make_no_shaders, make_part<beyond_sunless_module, Part::Beyond>}};

/* The tornadoes' march of a handheld, after all the others: the clouds are there sooner on a first start, and until it is built (some
 * seconds) a tornado's storm has none. */
int tornadoes_wanted() {
    return skies_real_clouds_wanted() && skies_weather_enabled() && skies_handheld();
}
/* Whether the chip is an Adreno 8xx ("Adreno (TM) 830" is an Odin 3's), which runs the tornadoes' march quicker as loops; an older one
 * much slower, and no other handheld's chip has been timed. */
bool quick_at_loops(const wgpu::Device &device) {
    wgpu::AdapterInfo info;
    if (device.GetAdapterInfo(&info) != wgpu::Status::Success) {
        return false;
    }
    const std::string name(info.device.data != nullptr ? std::string_view(info.device) : std::string_view());
    const size_t at = name.find("Adreno"), number = at != name.npos ? name.find_first_of("0123456789", at) : name.npos;
    return number != name.npos && atoi(name.c_str() + number) / 100 == 8;
}
void make_tornado_march(const wgpu::Device &device) {
    const std::string body = tornado_march(quick_at_loops(device));
    for (const auto &[field, value] : overrides) {
        if (field == &Tunables::cards && value < 0.5f) {
            march_lean_twist = make_compute(device, march_layout, body.c_str(), "march", "skies clouds march, a handheld's with tornadoes", true, true);
            return;
        }
    }
    cards_pipeline = make_compute(device, march_layout, (body + CardShader).c_str(), "draw_cards", "skies clouds, a handheld's tornadoes", true, true);
    march_carded = make_compute(device, march_layout, carded_march().c_str(), "march", "skies clouds march, a handheld's round tornadoes", true, true);
}
wgpu::RenderPipeline make_no_drawing(const wgpu::Device &, const aurora::gfx::RenderTargetLayout &) {
    return {};
}
LookPipelines tornado_pipelines("the tornadoes' clouds", tornadoes_wanted, make_tornado_march, make_no_drawing);

/* The encoder task: the noise (once), the sky test and the march. Render worker. */
void run_task(const aurora::gfx::EncoderTaskContext &ctx, const wgpu::CommandEncoder &cmd, const void *payload_data,
              size_t, void *) {
    Payload payload;
    memcpy(&payload, payload_data, sizeof(payload));
    Views views;
    {
        std::lock_guard lock(slot_mutex);
        views = slot_views[payload.slot];
    }
    if (!views.color || !views.depth || !pipelines.shared_ready(ctx.device)) {
        return;
    }
    make_resources(ctx.device);
    if (new_sky.exchange(false)) {
        ctx.device.GetQueue().WriteBuffer(state, 0, loaded_sky, sizeof(loaded_sky));
    }
    const uint32_t lw = payload.march_width, lh = payload.march_height;
    /* The picture before's samples stay: their size may be another (skies_real_clouds_ease). */
    const Samples &past = pictures[picture_now];
    picture_now ^= 1;
    Samples &now = pictures[picture_now];
    make_samples(ctx.device, now, lw, lh, true);
    const bool in_turns = payload.across * payload.down > 1;
    if (in_turns) {
        make_samples(ctx.device, part_marched, lw, lh, true);
    }
    const Samples &marched = in_turns ? part_marched : now;
    const Trial *trial = payload.stormy ? trial_march(ctx.device, payload.lean != 0) : nullptr;
    const wgpu::ComputePassDescriptor timed{
        .label = "Clouds march",
        .timestampWrites = aurora::webgpu::gpu_prof::pass_writes(trial != nullptr ? std::string_view(trial->name)
                                                                                  : "Clouds march"), /* null unless AURORA_GPU_TIMES is set */
    };
    const wgpu::ComputePassEncoder pass = cmd.BeginComputePass(&timed);
    if (!noise_made) {
        noise_made = true;
        const auto level = [](uint32_t which) {
            const wgpu::TextureViewDescriptor one{.label = "skies clouds noise, one size", .baseMipLevel = which, .mipLevelCount = 1};
            return noise.CreateView(&one);
        };
        const wgpu::BindGroupEntry entries[] = {{.binding = 0, .textureView = level(0)}};
        const wgpu::BindGroupDescriptor descriptor{
            .label = "skies clouds noise", .layout = noise_layout, .entryCount = 1, .entries = entries};
        pass.SetPipeline(noise_pipeline);
        pass.SetBindGroup(0, ctx.device.CreateBindGroup(&descriptor));
        pass.DispatchWorkgroups(NoiseSize / 4, NoiseSize / 4, NoiseSize / 4);
        pass.SetPipeline(halve_pipeline);
        for (uint32_t which = 1; which < NoiseLevels; which++) {
            const wgpu::BindGroupEntry from_to[] = {{.binding = 0, .textureView = level(which)}, {.binding = 1, .textureView = level(which - 1)}};
            const wgpu::BindGroupDescriptor halving{
                .label = "skies clouds noise, halved", .layout = halve_layout, .entryCount = 2, .entries = from_to};
            pass.SetBindGroup(0, ctx.device.CreateBindGroup(&halving));
            const uint32_t groups = std::max(NoiseSize >> which, 4u) / 4;
            pass.DispatchWorkgroups(groups, groups, groups);
        }
    }
    {
        const wgpu::BindGroupEntry entries[] = {
            {.binding = 0, .textureView = views.color},
            {.binding = 1, .textureView = views.depth},
            {.binding = 2, .buffer = ctx.uniformBuffer, .offset = payload.uniforms.offset, .size = UniformSize},
            {.binding = 3, .buffer = state, .size = StateSize},
        };
        const wgpu::BindGroupDescriptor descriptor{
            .label = "skies clouds sky", .layout = sky_layout, .entryCount = 4, .entries = entries};
        pass.SetPipeline(sky_pipeline);
        pass.SetBindGroup(0, ctx.device.CreateBindGroup(&descriptor));
        pass.DispatchWorkgroups(1);
    }
    if (payload.stormy && !payload.lean) { /* a handheld's march does without (storms_over) */
        const wgpu::BindGroupEntry entries[] = {
            {.binding = 2, .sampler = noise_sampler},
            {.binding = 3, .buffer = ctx.uniformBuffer, .offset = payload.uniforms.offset, .size = UniformSize},
            {.binding = 11, .textureView = rift_view(ctx.device, true)},
            {.binding = 13, .textureView = storm_map(ctx.device)},
        };
        const wgpu::BindGroupDescriptor descriptor{
            .label = "skies clouds storm map", .layout = storm_map_layout, .entryCount = 4, .entries = entries};
        stormy_march(ctx.device, false);
        pass.SetPipeline(storm_map_pipeline);
        pass.SetBindGroup(0, ctx.device.CreateBindGroup(&descriptor));
        pass.DispatchWorkgroups(StormMapSize / 8, StormMapSize / 8);
    }
    {
        const bool twist = payload.stormy && payload.lean && payload.twist && tornado_pipelines.shared_ready(ctx.device);
        const bool carded = twist && march_carded && trial == nullptr;
        const uint32_t across = (lw + 8 * payload.across - 1) / (8 * payload.across), down = (lh + 8 * payload.down - 1) / (8 * payload.down);
        const auto march = [&](const wgpu::ComputePipeline &pipeline, const wgpu::TextureView &cloud, const wgpu::TextureView &front,
                               const wgpu::TextureView &walls, const wgpu::TextureView &storms) {
            const wgpu::BindGroupEntry entries[] = {
                {.binding = 0, .textureView = views.depth},
                {.binding = 1, .textureView = noise_view},
                {.binding = 2, .sampler = noise_sampler},
                {.binding = 3, .buffer = ctx.uniformBuffer, .offset = payload.uniforms.offset, .size = UniformSize},
                {.binding = 4, .buffer = state, .size = StateSize},
                {.binding = 5, .textureView = cloud},
                {.binding = 6, .textureView = marched.distance},
                {.binding = 7, .textureView = views.normal ? views.normal : no_normals},
                {.binding = 8, .textureView = marched.behind},
                {.binding = 9, .textureView = front},
                {.binding = 10, .textureView = walls},
                {.binding = 11, .textureView = rift_view(ctx.device, payload.stormy != 0)},
                {.binding = 12, .textureView = storms},
            };
            const wgpu::BindGroupDescriptor descriptor{
                .label = "skies clouds march", .layout = march_layout, .entryCount = 13, .entries = entries};
            pass.SetPipeline(pipeline);
            pass.SetBindGroup(0, ctx.device.CreateBindGroup(&descriptor));
            pass.DispatchWorkgroups(across, down);
        };
        if (carded) {
            make_samples(ctx.device, cards, lw, lh, false);
            march(cards_pipeline, cards.cloud, cards.behind, no_walls, no_walls);
            march(march_carded, marched.cloud, marched.front, cards.cloud, cards.behind);
        } else {
            march(trial != nullptr ? trial->pipeline
                  : twist          ? march_lean_twist
                  : payload.stormy ? stormy_march(ctx.device, payload.lean != 0)
                                   : march_pipeline,
                  marched.cloud, marched.front, wall_view(ctx.device, payload.wall_map),
                  payload.stormy && !payload.lean ? storm_map(ctx.device) : no_walls);
        }
    }
    if (in_turns) {
        const bool follows = past.cloud && payload.number == last_number + 1;
        const wgpu::BindGroupEntry entries[] = {
            {.binding = 0, .textureView = views.depth},
            {.binding = 1, .textureView = views.normal ? views.normal : no_normals},
            {.binding = 2, .buffer = ctx.uniformBuffer, .offset = payload.uniforms.offset, .size = UniformSize},
            {.binding = 3, .buffer = follows ? ctx.uniformBuffer : no_before, .offset = follows ? payload.before.offset : 0, .size = BeforeSize},
            {.binding = 4, .textureView = marched.cloud},
            {.binding = 5, .textureView = marched.behind},
            {.binding = 6, .textureView = marched.distance},
            {.binding = 7, .textureView = marched.front},
            {.binding = 8, .textureView = follows ? past.cloud : marched.cloud},
            {.binding = 9, .textureView = follows ? past.behind : marched.behind},
            {.binding = 10, .textureView = follows ? past.distance : marched.distance},
            {.binding = 11, .textureView = now.cloud},
            {.binding = 12, .textureView = now.behind},
            {.binding = 13, .textureView = now.distance},
            {.binding = 14, .textureView = now.front},
        };
        const wgpu::BindGroupDescriptor descriptor{
            .label = "skies clouds fill in", .layout = resolve_layout, .entryCount = 15, .entries = entries};
        pass.SetPipeline(resolve_pipeline);
        pass.SetBindGroup(0, ctx.device.CreateBindGroup(&descriptor));
        pass.DispatchWorkgroups((lw + 7) / 8, (lh + 7) / 8);
    }
    last_number = payload.number;
    cloud_view = now.cloud;
    behind_view = now.behind;
    distance_view = now.distance;
    front_view = now.front;
    if (payload.smooth) {
        make_samples(ctx.device, smoothed, lw, lh, false);
        cloud_view = smoothed.cloud;
        behind_view = smoothed.behind;
        const wgpu::BindGroupEntry entries[] = {
            {.binding = 0, .textureView = now.cloud},      {.binding = 1, .textureView = now.behind},
            {.binding = 2, .textureView = now.distance},   {.binding = 3, .textureView = smoothed.cloud},
            {.binding = 4, .textureView = smoothed.behind}, {.binding = 5, .textureView = now.front},
        };
        const wgpu::BindGroupDescriptor descriptor{
            .label = "skies clouds smooth", .layout = smooth_layout, .entryCount = 6, .entries = entries};
        pass.SetPipeline(smooth_pipeline);
        pass.SetBindGroup(0, ctx.device.CreateBindGroup(&descriptor));
        pass.DispatchWorkgroups((lw + 7) / 8, (lh + 7) / 8);
    }
    pass.End();
}

/* The composite draw, after the encoder task. Render worker. */
void draw(const aurora::gfx::DrawContext &ctx, const wgpu::RenderPassEncoder &pass, const void *payload_data, size_t,
          void *) {
    Payload payload;
    memcpy(&payload, payload_data, sizeof(payload));
    Views views;
    {
        std::lock_guard lock(slot_mutex);
        views = std::move(slot_views[payload.slot]);
        slot_views[payload.slot] = {};
    }
    if (!views.depth || !views.color || !cloud_view) {
        return;
    }
    wgpu::RenderPipeline open_sky, rest;
    if (payload.plain != 0 && payload.split != 0 && can_split(ctx.layout)) {
        Split &split = payload.plain == 2 ? sunless_split : plain_split;
        open_sky = split.sky.drawing_for(ctx.device, ctx.layout);
        rest = split.rest.drawing_for(ctx.device, ctx.layout);
    }
    wgpu::RenderPipeline near, beyond;
    if (open_sky && rest && payload.near_edge >= 0.0f && near_wanted()) {
        Parted &parted = payload.plain == 2 ? sunless_parted : plain_parted;
        near = parted.near.drawing_for(ctx.device, ctx.layout);
        beyond = parted.beyond.drawing_for(ctx.device, ctx.layout);
    }
    wgpu::RenderPipeline pipeline = open_sky && rest ? rest : payload.plain == 2 ? sunless_pipelines.drawing_for(ctx.device, ctx.layout) : nullptr;
    if (!pipeline && payload.plain != 0) {
        pipeline = plain_pipelines.drawing_for(ctx.device, ctx.layout);
    }
    if (!pipeline) {
        pipeline = pipelines.drawing_for(ctx.device, ctx.layout);
    }
    if (!pipeline) {
        return;
    }
    const wgpu::BindGroupEntry entries[] = {
        {.binding = 0, .textureView = views.depth},
        {.binding = 1, .textureView = cloud_view},
        {.binding = 2, .textureView = distance_view},
        {.binding = 3, .buffer = ctx.uniformBuffer, .offset = payload.uniforms.offset, .size = UniformSize},
        {.binding = 4, .buffer = state, .size = StateSize},
        {.binding = 5, .textureView = views.color},
        {.binding = 6, .textureView = views.normal ? views.normal : no_normals},
        {.binding = 7, .textureView = behind_view},
        {.binding = 8, .sampler = nearest_sampler},
        {.binding = 9, .sampler = linear_sampler},
    };
    const wgpu::BindGroupDescriptor descriptor{
        .label = "skies clouds composite", .layout = composite_layout, .entryCount = std::size(entries), .entries = entries};
    pass.SetBindGroup(0, ctx.device.CreateBindGroup(&descriptor));
    pass.SetScissorRect(0, 0, payload.width, payload.height);
    if (near && beyond) {
        pass.SetViewport(0.0f, 0.0f, float(payload.width), float(payload.height), payload.near_edge, payload.near_edge);
        pass.SetPipeline(near);
        pass.Draw(3);
        pass.SetPipeline(beyond);
        pass.Draw(3);
    }
    pass.SetViewport(0.0f, 0.0f, float(payload.width), float(payload.height), 0.0f, 1.0f);
    if (!near || !beyond) {
        pass.SetPipeline(pipeline);
        pass.Draw(3);
    }
    if (open_sky && rest) {
        pass.SetPipeline(open_sky);
        pass.Draw(3);
    }
}

/*
 * place_camera (port; from clouds_again).
 * In: a tick's uniforms; the tick before's camera; where the picture shows the game
 *   (motion: 0 the tick before, 1 the tick, above 1 ahead of it, as aurora_replay_draw_at).
 * Out: the uniforms' camera (rows 12 to 22, position 24 to 26) blended that far from the
 *   tick before's to the tick's, carried on past it above 1: positions straight, each row
 *   of the rotation blended and the rows made square again. A jump of more than 2,000
 *   units keeps the tick's camera (the world map comes round to its other side).
 *   Whether the camera cut is the scene's own decision, which clouds_again asks first.
 * Side effects: none.
 * Confirmed: Mac 2026-11-24, world map at --fps 120: without it the clouds held still
 *   between ticks and jumped at each one while the scenery under them moved evenly.
 */
void place_camera(float *params, const Camera &before, float motion) {
    const float *now_rows[3] = {&params[12], &params[16], &params[20]};
    float rows[3][3];
    float moved = 0.0f;
    for (int r = 0; r < 3; r++) {
        const float d = params[24 + r] - before.position[r];
        moved += d * d;
    }
    if (moved > 2000.0f * 2000.0f) {
        return;
    }
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            rows[r][c] = before.rows[r * 3 + c] + (now_rows[r][c] - before.rows[r * 3 + c]) * motion;
        }
    }
    /* Square again: the forward row (z) kept, up made square to it, x from the two. */
    const auto normalise3 = [](float *v) {
        const float length = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        if (length > 1e-6f) {
            v[0] /= length;
            v[1] /= length;
            v[2] /= length;
        }
    };
    normalise3(rows[2]);
    const float along = rows[1][0] * rows[2][0] + rows[1][1] * rows[2][1] + rows[1][2] * rows[2][2];
    for (int c = 0; c < 3; c++) {
        rows[1][c] -= along * rows[2][c];
    }
    normalise3(rows[1]);
    float x[3] = {rows[1][1] * rows[2][2] - rows[1][2] * rows[2][1], rows[1][2] * rows[2][0] - rows[1][0] * rows[2][2],
                  rows[1][0] * rows[2][1] - rows[1][1] * rows[2][0]};
    /* The side the blended x row is on, in case the view mirrors. */
    const float side = x[0] * rows[0][0] + x[1] * rows[0][1] + x[2] * rows[0][2] < 0.0f ? -1.0f : 1.0f;
    for (int c = 0; c < 3; c++) {
        rows[0][c] = side * x[c];
    }
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            params[12 + r * 4 + c] = rows[r][c];
        }
        params[24 + r] = before.position[r] + (params[24 + r] - before.position[r]) * motion;
    }
}

/*
 * place_sky (port; from clouds_again).
 * In: a tick's uniforms; the tick before's clock, weather and storms; where the picture shows the game,
 *   as place_camera's.
 * Out: the uniforms' clock and storms blended that far, a storm by the short way round the world. The
 *   lightning (after the storms) stands where the tick has it.
 * Side effects: none.
 * Confirmed: with the tick's own, a storm moving over the world map stepped at 30 pictures a second while
 *   the scenery moved at 60 (the trailer's shot, Mac, 2026-12-25: the sky changed by 0.15 levels in the
 *   pictures between ticks and by 0.86 at them). With this by 0.61 and 0.62 (84b26c2b, 416d92c3).
 */
void place_sky(float *params, const Moving &before, float motion) {
    const auto blend = [motion](float from, float &to) { to = from + (to - from) * motion; };
    blend(before.seconds, params[7]);
    float *weather = &params[Weather];
    if (weather[1] <= 0.5f || before.weather[1] <= 0.5f) {
        return;
    }
    for (const int level : {0, 2, 3}) {
        blend(before.weather[level], weather[level]);
        weather[level] = std::clamp(weather[level], 0.0f, 1.0f);
    }
    for (int i = 8; i < MovingWeather; i += 4) {
        const float *from = &before.weather[i];
        float *storm = &weather[i];
        if (from[3] <= 0.0f || storm[3] <= 0.0f) {
            continue;
        }
        for (int axis = 0; axis < 2; axis++) {
            const float wrap = weather[4 + axis];
            float step = storm[axis] - from[axis];
            if (wrap > 0.0f) {
                step -= wrap * std::round(step / wrap);
            }
            if (std::fabs(step) < 500.0f) { /* further is a storm put elsewhere */
                storm[axis] -= step * (1.0f - motion);
            }
        }
        blend(from[2], storm[2]);
        blend(from[3], storm[3]);
    }
}

/*
 * tornado_in_view (port; from submit).
 * In: the pass's uniforms.
 * Out: whether one of the ten tornadoes can be in the picture: the upright cylinder march_twisters looks for it in, a tenth wider, is
 *   not wholly past one side of the view.
 * Side effects: none.
 * Confirmed: the tornadoes' storm is there (ceiling.w) from the time their map cells load, at Pirate Isle and 5,460 units from it, and a
 *   handheld's march with their code took 26 ms there for 17 to 20 (Odin 2, 2026-12-29, 691359a0).
 */
bool tornado_in_view(const float *params) {
    constexpr float Foot = -460.0f, Top = 1150.0f, Far = 13000.0f; /* TwisterFoot, TwisterTop, RiftSeen */
    const float *rows[3] = {&params[12], &params[16], &params[20]};
    const float *cam = &params[24], *up = &params[28];
    /* As `horizontal` has them. */
    const int tall = std::fabs(up[1]) > 0.5f ? 1 : std::fabs(up[2]) > 0.5f ? 2 : 0;
    const int flat[2] = {tall == 0 ? 1 : 0, tall == 2 ? 1 : 2};
    for (int k = 0; k < 10; k++) {
        const float *of = &params[Tornadoes + 4 * k];
        if (of[3] <= 0.0f) {
            continue;
        }
        float ends[2][3]; /* its foot and top from the camera, in the view's axes */
        for (int end = 0; end < 2; end++) {
            float to[3];
            to[flat[0]] = of[0] - cam[flat[0]];
            to[flat[1]] = of[1] - cam[flat[1]];
            to[tall] = (end == 0 ? Foot : Top) * up[tall] - cam[tall];
            for (int i = 0; i < 3; i++) {
                ends[end][i] = rows[i][0] * to[0] + rows[i][1] * to[1] + rows[i][2] * to[2];
            }
        }
        bool seen = std::hypot(of[0] - cam[flat[0]], of[1] - cam[flat[1]]) < Far + 2.2f * of[2];
        for (int side = 0; side < 4 && seen; side++) {
            const int axis = side / 2;
            const float sign = side % 2 == 0 ? 1.0f : -1.0f;
            const float across = sign * params[axis], ahead = 1.0f - sign * params[2 + axis];
            const float in = std::max(across * ends[0][axis] - ahead * ends[0][2], across * ends[1][axis] - ahead * ends[1][2]);
            seen = in > -2.2f * of[2] * std::hypot(across, ahead);
        }
        if (seen) {
            return true;
        }
    }
    return false;
}

/*
 * camera_before (port; from submit).
 * In: the picture's uniforms; picture_params, the picture before's.
 * Out: before, ResolveShader's Before: that picture's projection and camera; all 0 where there is none to go by: the first in a while,
 *   another route, or a camera 2,000 units off (the world map comes round to its other side).
 * Side effects: sets picture_frame. Game thread.
 * Confirmed: by the test scene (tools/scene/clouds, `seq` and `share`).
 */
void camera_before(const float *params, float *before) {
    const float *last = picture_params;
    float moved = 0.0f;
    for (int axis = 24; axis < 27; axis++) {
        moved += (params[axis] - last[axis]) * (params[axis] - last[axis]);
    }
    const unsigned frame = skies_vi_frames();
    const bool any = pictures_begun > 1 && frame - picture_frame < 8 && last[27] == params[27] && moved < 2000.0f * 2000.0f;
    picture_frame = frame;
    if (!any) {
        return;
    }
    memcpy(before, last, 4 * sizeof(float));
    for (int row = 0; row < 3; row++) {
        memcpy(&before[4 + 4 * row], &last[12 + 4 * row], 3 * sizeof(float));
    }
    before[7] = 1.0f;
    memcpy(&before[16], &last[24], 3 * sizeof(float));
}

/*
 * submit (port; from skies_real_clouds_scene and clouds_again).
 * In: the pass's uniforms but for the sizes.
 * Out: none.
 * Side effects: sets cover_now; snapshots aurora's colour, depth and (for the fog fill) normal targets
 *   and queues the encoder task
 *   (the sky test and the march) and the full-screen draw that lays the clouds over the
 *   scene. Game thread.
 */
void submit(const float *uniforms) {
    aurora::gfx::ResolvedTargets snapshot;
    /* The normals carry each pixel's fog (the fog fill, Tunables::fog_fill); the first
     * frame that asks has none (aurora turns its normal target on for the next). */
    const bool normals = uniforms[FogFill] > 0.5f || uniforms[Weather + 1] > 0.5f;
    if (!aurora::gfx::resolve_pass({.color = true, .depth = true, .normal = normals}, snapshot) || !snapshot.color ||
        !snapshot.depth) {
        return;
    }
    cover_now = uniforms[56] > 0.5f ? uniforms[68] : 0.0f;
    if (task_type == aurora::gfx::InvalidEncoderTask) {
        task_type = aurora::gfx::register_encoder_task_type({.label = "skies clouds", .callback = run_task});
        draw_type = aurora::gfx::register_draw_type({.label = "skies clouds", .draw = draw, .colorOnly = true});
    }
    float params[UniformSize / 4];
    memcpy(params, uniforms, sizeof(params));
    params[8] = float(snapshot.width);
    params[9] = float(snapshot.height);
    params[10] = float(march_size(snapshot.width, snapshot.height));
    params[11] = float(march_size(snapshot.height, snapshot.height));
    /* Which samples are this picture's: all, half as on a chessboard, or one of each four. */
    static constexpr float Corners[4][2] = {{0.0f, 0.0f}, {1.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, 1.0f}};
    const uint32_t number = ++pictures_begun;
    const float share = march_whole ? 1.0f : t.share; /* there is no picture before to have the rest from */
    march_whole = false;
    const bool half = share >= 2.0f && share < 4.0f, quarter = share >= 4.0f;
    params[Turn] = half || quarter ? 2.0f : 1.0f;
    params[Turn + 1] = quarter ? 2.0f : 1.0f;
    params[Turn + 2] = half ? float(number & 1) : quarter ? Corners[number & 3][0] : 0.0f;
    params[Turn + 3] = quarter ? Corners[number & 3][1] : 0.0f;
    float before[BeforeSize / 4] = {};
    camera_before(params, before);
    before[11] = t.grain;
    memcpy(picture_params, params, sizeof(picture_params));
    pictured = uniforms[56] > 0.5f || uniforms[70] > 0.5f; /* (70: look2.z) */
    Payload payload{
        .wall_map = uint32_t(params[WallMapVersion]),
        .uniforms = aurora::gfx::push_uniform(reinterpret_cast<const uint8_t *>(params), sizeof(params)),
        .width = snapshot.width,
        .height = snapshot.height,
        .march_width = uint32_t(params[10]),
        .march_height = uint32_t(params[11]),
        .across = uint32_t(params[Turn]),
        .down = uint32_t(params[Turn + 1]),
        .stormy = params[Weather + 1] > 0.5f ? 1u : 0u,
        .lean = params[Steps] < 40.0f && params[SunBreaks] <= 0.0f && params[WallMapVersion] < 0.5f && params[Rift] <= 0.0f ? 1u : 0u,
        .twist = tornado_in_view(params) ? 1u : 0u,
        /* Under a storm the few bright tops of the cloud sea showed the jitter as rows of dots. */
        .smooth = t.smooth > 0.5f || params[Weather + 1] > 0.5f ? 1u : 0u,
        .plain = composite_kind(params),
        .split = t.split > 0.5f ? 1u : 0u,
        .near_edge = near_edge(params),
        .before = aurora::gfx::push_uniform(reinterpret_cast<const uint8_t *>(before), sizeof(before)),
        .number = number,
    };
    {
        std::lock_guard lock(slot_mutex);
        payload.slot = next_slot++ % Slots;
        slot_views[payload.slot] = {snapshot.color, snapshot.depth, snapshot.normal};
    }
    aurora::gfx::push_encoder_task(task_type, &payload, sizeof(payload));
    aurora::gfx::push_custom_draw(draw_type, &payload, sizeof(payload));
}

/* The colour of the sunlight on the clouds, from light 0's colour: a pale gold, and with the clock's
 * sun near the horizon (`low`, SkiesSkyFrame) the orange of a sunset. */
void sunlight(const float light[3], float low, float out[3]) {
    const float peak = std::max({light[0], light[1], light[2], 0.05f});
    const float gold[3] = {1.0f, 0.9f, 0.75f};
    const float sunset[3] = {1.0f, 0.52f, 0.26f};
    for (int i = 0; i < 3; i++) {
        out[i] = 0.3f * light[i] / peak + 0.7f * (gold[i] + (sunset[i] - gold[i]) * low);
    }
}

/*
 * look_from_picture (port; from clouds_again).
 * Game: none; the clouds of a picture with a camera, a lens or an hour of its own (photo mode).
 * In: a tick's uniforms.
 * Out: the uniforms under the picture's: its projection (0 to 5) and far plane (31), its camera
 *   (rows 12 to 22, position 24 to 26), and photo mode's hour's sun (its direction 32 to 34, strength
 *   35 and colour 36 to 38; the sun itself 76 to 79) and fog colour (72 to 74, what the fog fill looks for). Returns whether the picture has its own camera.
 * Side effects: none.
 * Confirmed: read from code; not yet run.
 */
bool look_from_picture(float *params) {
    float projection[16] = {params[0], 0.0f, params[2], 0.0f, 0.0f, params[1], params[3], 0.0f,
                            0.0f, 0.0f, params[4], params[5], 0.0f, 0.0f, -1.0f, 0.0f};
    aurora_replay_picture(nullptr, projection);
    params[0] = projection[0];
    params[1] = projection[5];
    params[2] = projection[2];
    params[3] = projection[6];
    if (projection[10] != params[4] && projection[10] != 0.0f) {
        params[4] = projection[10];
        params[5] = projection[11];
        params[31] = projection[11] / projection[10];
    }
    const float daylight = skies_day_night_photo_daylight();
    if (daylight >= 0.0f) {
        float stars;
        unsigned int fog;
        params[35] = t.sun * std::max(daylight, 0.3f);
        params[SunBreaks] = params[Weather + 4] > 0.0f ? skies_weather_sunbreak() * daylight : 0.0f; /* (the world wraps) */
        float direction[3], light[3], low, disc[4];
        if (skies_sky_photo_sun(&params[28], direction, light, &low, disc)) {
            memcpy(&params[76], disc, 3 * sizeof(float));
            params[79] = t.keep_sky > 0.5f ? 0.0f : t.disc * disc[3];
            memcpy(&params[32], direction, sizeof(direction));
            sunlight(light, low, &params[36]);
            params[69] = low;
        }
        if (skies_day_night_photo(&stars, &fog)) {
            params[72] = float((fog >> 16) & 0xFF) / 255.0f;
            params[73] = float((fog >> 8) & 0xFF) / 255.0f;
            params[74] = float(fog & 0xFF) / 255.0f;
        }
    }
    float move[12];
    if (!aurora_replay_picture_move(move)) {
        return false;
    }
    /* A point p in the world is at scale * rows * (p - position) in the tick's view, and `move`
     * takes that to the picture's: the rows turn by it, and the camera stands where the picture's
     * view has its origin. */
    float rows[3][3];
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            rows[r][c] = move[r * 4] * params[12 + c] + move[r * 4 + 1] * params[16 + c] + move[r * 4 + 2] * params[20 + c];
        }
    }
    const float scale = params[15];
    for (int c = 0; c < 3; c++) {
        params[24 + c] -= (rows[0][c] * move[3] + rows[1][c] * move[7] + rows[2][c] * move[11]) / scale;
    }
    for (int r = 0; r < 3; r++) {
        memcpy(&params[12 + r * 4], rows[r], sizeof(rows[r]));
    }
    return true;
}

/* The clouds of a picture replayed from the tick (--fps, photo mode; an aurora_replay_mark
 * callback, game thread, inside aurora_replay_draw): the tick's uniforms, from the copy
 * the mark names, over the replay's own scene, under the picture's own camera; skipped in an
 * offscreen pass. In a tick the replay takes for a camera cut they stand where the tick has
 * them, as its whole scene does: with a limit of their own (60 degrees; the scene's is 20 to
 * 30) they were drawn half way between two shots for one picture at the ship battle's cuts of
 * 23 to 52 degrees. */
void clouds_again(const void *data, size_t size) {
    uint32_t kept;
    cover_now = 0.0f;
    pictured = false;
    if (size != sizeof(kept) || aurora::gfx::is_offscreen()) {
        return;
    }
    memcpy(&kept, data, sizeof(kept));
    const KeptTick &tick = kept_ticks[kept % Kept];
    float params[UniformSize / 4];
    memcpy(params, tick.params, sizeof(params));
    const float motion = skies_frame_rate_step_clock()->motion;
    const bool own_camera = look_from_picture(params);
    if (tick.paired && motion != 1.0f && !aurora_replay_stats()->cut) {
        if (!own_camera) { /* a picture's own already stands where it shows the game */
            place_camera(params, tick.before, motion);
        }
        place_sky(params, tick.moving, motion);
    }
    submit(params);
}

} // namespace

float skies_real_clouds_cover() {
    return cover_now;
}

bool skies_real_clouds_draw_sun() {
    return t.disc > 0.0f && t.keep_sky < 0.5f;
}

wgpu::TextureView skies_real_clouds_behind() {
    return behind_view;
}

wgpu::TextureView skies_real_clouds_marched() {
    return cloud_view;
}

wgpu::TextureView skies_real_clouds_marched_to() {
    return distance_view;
}

/* For the weather (weather.hpp). */
const char *skies_real_clouds_shader_common() {
    return Common;
}

const char *skies_real_clouds_shimmer() {
    return ShimmerShader;
}

const float *skies_real_clouds_picture() {
    return pictured ? picture_params : nullptr;
}

wgpu::Buffer skies_real_clouds_state() {
    return state;
}

wgpu::TextureView skies_real_clouds_front() {
    return front_view;
}

/*
 * Turns the real clouds on (--real-clouds); mode is null (there are no presets yet).
 * Returns 0, having logged why, for an unknown mode.
 */
extern "C" int skies_real_clouds_configure(const char *mode) {
    if (mode != nullptr) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--real-clouds=%s: no modes yet", mode);
        return 0;
    }
    wanted = true;
    enabled = enabled || skies_fast(); /* else from the frame their shaders are built for */
    if (const char *view = getenv("SKIES_REAL_CLOUDS_DEBUG")) {
        debug_view = float(atoi(view));
    }
    overrides.clear();
    if (const char *tune = getenv("SKIES_REAL_CLOUDS")) {
        std::string rest = tune;
        while (!rest.empty()) {
            const size_t comma = rest.find(',');
            const std::string item = rest.substr(0, comma);
            rest = comma == std::string::npos ? "" : rest.substr(comma + 1);
            const size_t equals = item.find('=');
            bool known = false;
            for (const Tunable &tunable : tunables) {
                if (equals == strlen(tunable.name) && item.compare(0, equals, tunable.name) == 0) {
                    overrides.emplace_back(tunable.field, float(atof(item.c_str() + equals + 1)));
                    known = true;
                }
            }
            if (!known) {
                skies_log(SKIES_LOG_WARNING, MODULE, "SKIES_REAL_CLOUDS: ignoring %s", item.c_str());
            }
        }
    }
    tune_for(WorldMapRoute, false);
    skies_log(SKIES_LOG_INFO, MODULE, "real clouds on: deck %.0f..%.0f, cumulus %.0f..%.0f", t.deck_base, t.deck_top,
              t.cu_base, t.cu_top);
    return 1;
}

/* Between two frames: no backdrop is being drawn, so nothing of the sky's depth is loaded. */
extern "C" void skies_real_clouds_off(void) {
    wanted = enabled = false;
    cover_now = 0.0f;
    pictured = false;
}

extern "C" int skies_real_clouds_enabled(void) {
    return enabled;
}

/*
 * skies_real_clouds_ease (port; from ease_clouds, src/features/graphics/frame_rate.c, between ticks).
 * In: 1 for a march of fewer lines, since pictures come late; -1 for more again.
 * Out: whether there was a step to take. Coarser: only with clouds in the picture. Without weather there was no step at
 *   first: the grey text before the title, whose sky is drawn behind it, ran at 11.7 pictures a second on an Intel N150 where 30 is full
 *   speed (1280x720, 9dece086), and on the storm's route the Odin 3 showed 36.7 pictures a second and the Odin 2 21.6,
 *   with the game at 72% of its speed, where weather and its clouds made 59.5 and 30.5 (2026-12-27, 70a92f0e). With weather its 140 lines, 120
 *   and 100 look the same at normal size but for the thinnest wisps (test scene, 1920x1080). A computer has four steps, down to
 *   half its lines and a quarter of the time: with every look on the march took 27 ms by the tornadoes and 37 on the way into
 *   Glacia (Mac, 2560x1440, 600 lines, 2026-12-26, b7057429), and the pictures between ticks went.
 * Side effects: sets eased. Game thread.
 */
extern "C" int skies_real_clouds_ease(int way) {
    if (way > 0 ? eased >= eased_most() || cover_now <= 0.0f : eased <= 0) {
        return 0;
    }
    eased += way > 0 ? 1 : -1;
    skies_log(SKIES_LOG_INFO, MODULE, "march: %.0f%% of its lines, %s", 100.0f * ease_share(),
              way > 0 ? "since pictures come late" : "since they keep time");
    return 1;
}

/* Port. Whether the clouds are asked for, drawn yet or not (skies_real_clouds_frame_begin). */
extern "C" int skies_real_clouds_wanted(void) {
    return wanted;
}

static bool over_world_map() {
    int32_t route;
    memcpy(&route, party_route + 4, sizeof(route));
    return route == WorldMapRoute && main_mode != 7;
}

/* For the strips of the models there (src/sdk/gx_draw.c, join_here). */
extern "C" int skies_over_world_map(void) { return over_world_map(); }

/* Whether the tick has drawn its sky, which the fields do after what is solid (skies_strip_waits, src/engine/graphics/effect_geometry.c). */
extern "C" int skies_real_clouds_sky_drawn(void) { return sky_draws != 0; }

/* The scenes of the fleet after the Draco, with a ship on fire. */
static bool fleet_scene() {
    constexpr int FleetRoute = 247;
    int32_t route;
    memcpy(&route, party_route + 4, sizeof(route));
    return route == FleetRoute && main_mode == 6;
}

/* What waits for the clouds this tick (skies_strips_wait, look_hooks.h): 1 over the world map; 2 on the Little Jack's map, where the
 * Blackbeard sails off burning and the clouds painted over its smoke and its fire (Mac, 2026-12-31); 3 after the Draco, where they did so to
 * a burning ship of the fleet and the wind round it: 26 strips drawn after the sky, 14 of them some 2,000 off, 12 from 11,000 to 15,000
 * (Windows, the same day, d08f1503, tick 71380). There the mist right round the camera doesn't wait (skies_mist_round_camera). */
static int strips_to_wait() {
    constexpr int LittleJackRoute = 33;
    int32_t route;
    memcpy(&route, party_route + 4, sizeof(route));
    return over_world_map() ? 1 : fleet_scene() ? 3 : route == LittleJackRoute && main_mode == 6 ? 2 : 0;
}

/*
 * skies_real_clouds_frame_begin (port; as a frame opens, from skies_look_pipelines_prepare).
 * Game: none.
 * In: none.
 * Out: none.
 * Side effects: the clouds are on from the first frame their shaders are built for. The game's
 *   sky, its depth and its fog are drawn another way under them, so until then nothing of the
 *   look is drawn, and the picture is the one without it. The three ticks after it wait for the
 *   shaders of the game's own draws (skies_vi_settle): the rift's wall was missing for 3 ticks
 *   as the clouds came in over the world map (Mac, 2026-12-25). --fast has them on at once: there the
 *   render worker waits for the shaders.
 */
extern "C" void skies_real_clouds_frame_begin(void) {
    const bool drawn = wanted && (skies_fast() || pipelines.drawable());
    /* Without banks (a handheld's) the walls' sheets are left out too. The clouds paint over them wherever there is sky behind, so
     * all that was left of a wall was grey glass over the rocks and the ship before it (Mac as a handheld, 2026-12-30, 92c2dc95). */
    skies_cloud_walls_on = !drawn ? 0 : t.walls > 0.5f || skies_weather_rift() ? 1 : t.mist < 1.0f ? 2 : 0;
    skies_wall_mist = unsigned(256.0f * std::clamp(t.mist, 0.0f, 1.0f));
    skies_light_beams_frame_begin(drawn && t.beams > 0.5f);
    /* (By the picture before. In the fields and battles the sorted lists come after the clouds as it is.) */
    skies_strips_wait = drawn && pictured ? strips_to_wait() : 0;
    if (drawn != enabled) {
        enabled = drawn;
        /* Whether the frame before drew a sky is only told while the clouds are on. Taken for none, the quad the first
         * frame starts with kept its depth, before the far plane, and hid the sky for a tick: black behind the clouds. */
        sky_last_frame = drawn;
        skies_vi_settle(3); /* the game's scenery is drawn with other depth settings from here on */
        skies_log(SKIES_LOG_INFO, MODULE, "drawn from frame %u: %s", skies_vi_frames(), drawn ? "yes" : "no");
    }
}

namespace {

/* The far plane of a perspective projection (row-major Mtx44), 0 when it has none. */
float far_plane(const float *m) {
    return m[10] != 0.0f ? m[11] / m[10] : 0.0f;
}

/*
 * scene_projection (port).
 * Game: none; the projection the frame's depth is read back with.
 * In: the frame's last perspective projection (row-major Mtx44).
 * Out: the farthest-seeing one that wrote depth this frame, when the two are one lens and differ
 *   only in how far they see; else the last one.
 * Side effects: none.
 * Confirmed: the world map draws a frame under far planes of 1,200, 2,200, 25,000 and 60,000.
 *   The 60,000 one is usually loaded last, but in pictures 2402 to 2407 and 2463 to 2468 of a
 *   Mac run (2026-12-23) the 1,200 one was, and the scenery's depth read with it put the swirl
 *   low in the clouds in front of them, a flat grey sheet (docs/real-clouds.md).
 *   With this, those 12 pictures of 99 are soft like their neighbours and the other 87 are
 *   byte-identical; a walk through Crescent Isle's village looks the same (at most 54 pixels of
 *   a picture one step of 255 apart).
 */
const float *scene_projection(const float *last) {
    const bool one_lens = last[0] == drawn_projection[0] && last[5] == drawn_projection[5] &&
                          last[2] == drawn_projection[2] && last[6] == drawn_projection[6];
    return one_lens && drawn_far > far_plane(last) ? drawn_projection : last;
}

} // namespace

/*
 * skies_depth_far (port; called where the 3D projection is built, src/engine/render/view.c and setup.c).
 * Game: none. The world map draws a frame under far planes of 1,200 to 60,000, and one depth means another
 *   distance under each: a rock 900 units off, drawn under 1,200, read as 3,450 under 60,000, so the
 *   storm's rain before it was marched that far (the grey slab behind Sailors' Island, docs/weather.md).
 * In: the far plane the game asks for.
 * Out: the one the projection's depth is made with: 60,000 on the world map while the clouds are drawn, else the game's.
 *   What the game keeps for its culling (view_frustum) stays its own.
 * Side effects: none. The fog's far plane follows (fn_802517A8), or its curve would be another.
 * Confirmed: ticks 3380 to 3444 by Sailors' Island with and without weather (Mac, 2026-12-28, 2ad21959).
 */
constexpr float WorldMapFar = 60000.0f;
extern "C" float skies_depth_far(float far) {
    if (!enabled) {
        return far;
    }
    int route;
    memcpy(&route, party_route + 4, sizeof(route));
    return route == WorldMapRoute ? std::max(far, WorldMapFar) : far;
}

/* Whether the weather takes a battle for one under an open sky: the field or the world map it began on showed its own. */
static bool began_in_the_open() {
    return skies_weather_here() && field_sky_frame != 0 && field_frame - field_sky_frame < 120;
}

/*
 * Draws the clouds over the 3D scene drawn so far (src/features/graphics/cel_shade.cpp calls it
 * at the frame's switch to 2D, before the god rays). Game thread.
 * In: the frame's last perspective projection (row-major Mtx44).
 */
extern "C" void skies_real_clouds_scene(const float *last_projection) {
    const float *m = scene_projection(last_projection);
    SkiesSkyFrame sky;
    cover_now = 0.0f;
    pictured = false;
    if (!skies_sky_frame(&sky)) {
        return;
    }
    int32_t route;
    memcpy(&route, party_route + 4, sizeof(route));
    const bool weather = skies_weather_enabled();
    if (route != tuned_route || weather != tuned_weather) {
        tune_for(route, weather);
    }
    if (t.opacity <= 0.0f) {
        skies_weather_calm();
        return;
    }
    /* The view: unit rows and their scale; the camera at -R^-1 t. */
    float rows[9];
    float scale = 0.0f;
    for (int r = 0; r < 3; r++) {
        const float *row = &sky.view[r * 4];
        const float length = std::sqrt(row[0] * row[0] + row[1] * row[1] + row[2] * row[2]);
        scale += length / 3.0f;
        for (int c = 0; c < 3; c++) {
            rows[r * 3 + c] = length > 0.0f ? row[c] / length : 0.0f;
        }
    }
    if (scale <= 0.0f) {
        return;
    }
    float camera[3];
    for (int c = 0; c < 3; c++) {
        camera[c] = -(rows[c] * sky.view[3] + rows[3 + c] * sky.view[7] + rows[6 + c] * sky.view[11]) / scale;
    }
    float up[3] = {0.0f, 0.0f, 0.0f};
    up[sky.up_axis] = sky.up_sign;
    float sun[3];
    for (int c = 0; c < 3; c++) {
        sun[c] = rows[c] * sky.sun_dir[0] + rows[3 + c] * sky.sun_dir[1] + rows[6 + c] * sky.sun_dir[2];
    }
    float disc[3];
    for (int c = 0; c < 3; c++) {
        disc[c] = rows[c] * sky.disc_dir[0] + rows[3 + c] * sky.disc_dir[1] + rows[6 + c] * sky.disc_dir[2];
    }
    memcpy(last_rows, rows, sizeof(last_rows));
    have_rows = true;
    const float camera_height = camera[0] * up[0] + camera[1] * up[1] + camera[2] * up[2];
    /* On foot the slabs stand at heights above the route's first camera height, in scene
     * units; the world map's are altitudes. */
    const int up_key = sky.up_axis * 2 + (sky.up_sign < 0.0f);
    /* The opening is one route with sets far apart in height (Vyse's mast near 4,950, others near 0), so a
     * cut from one to another measures them anew; left at the first, the storm lay thousands of units
     * below or above the shot and only its haze showed (Mac, 2026-12-25, 6918dcd1). */
    const bool other_set = route == OpeningRoute && std::fabs(camera_height - last_height) > OpeningSetApart;
    if (sky_draws > 0) {
        last_height = camera_height;
    }
    if ((route != latched_route || up_key != latched_up || other_set) && sky_draws > 0) {
        latched_route = route;
        latched_up = up_key;
        route_height = camera_height;
        skies_log(SKIES_LOG_INFO, MODULE, "route %d: camera (%.0f, %.0f, %.0f), up %c%c, view scale %.3f, far %.0f",
                  route, camera[0], camera[1], camera[2], sky.up_sign < 0.0f ? '-' : '+', "xyz"[sky.up_axis], scale,
                  m[10] != 0.0f ? m[11] / m[10] : 0.0f);
    }
    const bool world_map = route == WorldMapRoute;
    const float base = world_map ? 0.0f : route_height;
    const float unit = world_map ? 1.0f : t.unit;
    static const bool trace = getenv("SKIES_REAL_CLOUDS_TRACE") != nullptr;
    if (trace) {
        skies_log(SKIES_LOG_INFO, MODULE,
                  "trace %u: route %d camera (%.1f, %.1f, %.1f) height %.1f scale %.3f sun (%.2f, %.2f, %.2f) sky draws %u clear z 0x%06x",
                  skies_vi_frames(), route, camera[0], camera[1], camera[2], camera_height, scale, sun[0], sun[1],
                  sun[2], sky_draws, clear_depth);
    }

    /* A battle's stage has its own backdrop, which the test for a sky doesn't take for one. For the
     * weather it is in the open when the field or the world map it began on showed its sky: the
     * ship's deck, most of all. (While battles have no weather, skies_weather_here, none is.) */
    const bool battle = main_mode == 7; /* from its opening pan on: battle_running() is 0 for some 240 fields of it */
    /* A spell's own surroundings, with the stage faded away: it rained in them, and the storm's sky stood over their edge. */
    const bool elsewhere = battle && skies_battle_stage == StageRan;
    const bool sky_drawn = sky_draws > 0 && !elsewhere; /* the surroundings' own backdrop is no sky */
    if (!battle) {
        field_frame = skies_vi_frames();
        /* The sky in a room's windows is not one to fight under. */
        field_sky_frame = sky_drawn && !in_room() ? field_frame : field_sky_frame;
    }
    skies_battle_stage = 0;
    const bool open_battle = battle && !elsewhere && !sky_drawn && began_in_the_open();
    const bool moved = elsewhere != battle_elsewhere; /* into a spell's surroundings or back */
    battle_elsewhere = elsewhere;
    sky_last_frame = sky_drawn;
    sky_after_lists |= lists_played && sky_draws > sky_at_lists;
    sky_passed = true;
    sky_draws = 0;
    const float far = m[10] != 0.0f ? m[11] / m[10] : 10000.0f;
    /* With --day-night the sunlight goes with the sun, down to a moonlit 0.3 at night;
     * with the sky's own light alone (measured from the frame) night clouds all but
     * vanished into the sky (Mac, 2026-11-24, SKIES_DAY_NIGHT=hold=night). */
    const float daylight = std::max(skies_day_night_daylight(), 0.3f);
    float sun_colour[3];
    sunlight(sky.sun_colour, sky.sun_low, sun_colour);
    /* The noise's periods; the world map wraps at 16,800 by 14,400, so there they divide
     * those. */
    const auto period = [&](float wanted, float wrap) {
        return world_map ? wrap / std::max(1.0f, std::round(wrap / wanted)) : wanted * unit;
    };
    /* The fog fill: the colour most of the frame's fogged draws faded toward. Over the
     * game's own sky (keep_sky) its fog still matches what lies behind. */
    float fog[3] = {0.0f, 0.0f, 0.0f};
    const FogColour *scene_fog = nullptr;
    for (int i = 0; i < fog_colour_count; i++) {
        if (scene_fog == nullptr || fog_colours[i].count > scene_fog->count) {
            scene_fog = &fog_colours[i];
        }
    }
    /* None in a room, whose walls faded into the sky outside, nor where the fog is darkness. */
    const bool roofed = in_room();
    const bool fog_fill = t.fog_fill > 0.5f && t.keep_sky < 0.5f && scene_fog != nullptr && !roofed && !dark_scene();
    filled_fog = fog_fill;
    if (scene_fog != nullptr) {
        fog[0] = scene_fog->colour.r / 255.0f;
        fog[1] = scene_fog->colour.g / 255.0f;
        fog[2] = scene_fog->colour.b / 255.0f;
    }
    /* The target's and the march's sizes (8 to 11) are filled in by submit. */
    float params[UniformSize / 4] = {
        m[0], m[5], m[2], m[6],
        m[10], m[11], aurora::gfx::uses_reversed_z() ? 1.0f : 0.0f, float(skies_vi_frames()) / 60.0f,
        0.0f, 0.0f, 0.0f, 0.0f,
        rows[0], rows[1], rows[2], scale,
        rows[3], rows[4], rows[5], route_height,
        rows[6], rows[7], rows[8], debug_view,
        camera[0], camera[1], camera[2], float(route),
        up[0], up[1], up[2], far,
        sun[0], sun[1], sun[2], t.sun * daylight,
        sun_colour[0], sun_colour[1], sun_colour[2], t.ambient,
        base + t.deck_base * unit, base + t.deck_top * unit, t.deck_cover, t.deck_density,
        base + t.cu_base * unit, base + t.cu_top * unit, t.cu_cover, t.cu_density,
        t.shape * unit, t.detail, t.weather * unit, t.wind * unit,
        t.steps, t.light_steps, t.reach * unit, t.haze * unit,
        sky_drawn ? 1.0f : 0.0f, float(clear_depth) / 16777215.0f, t.erode, t.extinction / unit,
        period(t.shape, 16800.0f), period(t.shape, 14400.0f), period(t.weather, 16800.0f), period(t.weather, 14400.0f),
        t.tint_r, t.tint_g, t.tint_b, t.keep_sky,
        t.opacity, sky.sun_low, open_battle ? 1.0f : 0.0f, world_map && !battle ? skies_weather_sunbreak() * skies_day_night_daylight() : 0.0f, /* none at night */
        fog[0], fog[1], fog[2], fog_fill ? 1.0f : 0.0f,
        disc[0], disc[1], disc[2], t.keep_sky > 0.5f ? 0.0f : t.disc * sky.disc,
    };
    bool banks = false; /* whether the walls' map has any but the Dark Rift's */
    if (world_map && !battle && (t.walls > 0.5f || skies_weather_rift())) {
        if (const std::shared_ptr<const WallMap> walls = skies_cloud_walls_map()) {
            /* The game's cells reach 2,400 and the far land's walls as far as the weather's longer sight, which comes over some seconds. */
            const float end = std::max(2350.0f, 1200.0f * skies_weather_sight());
            const float place[4] = {walls->middle[0], walls->middle[1], end, float(walls->version)};
            memcpy(&params[WallMapVersion - 3], place, sizeof(place));
            banks = walls->pale;
            std::lock_guard lock(slot_mutex);
            wall_maps[walls->version % WallMaps] = walls;
        }
    }
    /* In and out of one of places the player walks, so the weather goes and comes over two thirds of a second; elsewhere it is a cut. */
    static float shelter;
    static bool walks_in;
    const bool walked_in = std::exchange(walks_in, false);
    in_place(&walks_in);
    shelter = !walks_in || !walked_in ? float(roofed) : std::clamp(shelter + (roofed ? 0.05f : -0.05f), 0.0f, 1.0f);
    skies_weather_sky({.camera = {camera[0], camera[1], camera[2]}, .up = {up[0], up[1], up[2]},
                       .ahead = {-rows[6], -rows[7], -rows[8]}, .base = base, .unit = unit,
                       .deck_top = base + t.deck_top * unit, .world_map = world_map && !battle,
                       .battle = battle, .indoors = roofed || elsewhere || (!sky_drawn && !open_battle), .roofed = roofed,
                       .shelter = shelter},
                      &params[Weather]);
    if (params[Rift] <= 0.0f && !banks) {
        params[WallMapVersion] = 0.0f; /* the snow round Glacia hides the rift, and the map has nothing else */
    }
    params[CumulusCover] *= 1.0f - 0.65f * params[Weather + 56]; /* a hot sky has few clouds */
    rooms_drawn = 0;
    skies_player_indoors = 0;
    walls_drawn = 0;
    /* With --fps, the replays between ticks march again over their own scenes from a
     * copy of these uniforms (more than a mark carries, so the mark carries its index),
     * from a camera blended between the tick before's and this one's. */
    const uint32_t kept = next_kept++ % Kept;
    KeptTick &tick = kept_ticks[kept];
    memcpy(tick.params, params, sizeof(params));
    tick.before = last_camera;
    tick.moving = last_moving;
    /* The game draws a picture every other field (30 a second); a longer gap is a pause or a load. */
    tick.paired = last_camera.route == route && skies_vi_frames() - last_camera_frame <= 4 && !moved &&
                  (last_moving.weather[1] > 0.5f) == (params[Weather + 1] > 0.5f); /* not half a storm on the way into a battle */
    memcpy(last_camera.rows, rows, sizeof(rows));
    memcpy(last_camera.position, camera, sizeof(camera));
    last_camera.scale = scale;
    last_camera.route = route;
    last_camera_frame = skies_vi_frames();
    last_moving.seconds = params[7];
    memcpy(last_moving.weather, &params[Weather], sizeof(last_moving.weather));
    skies_gx_end();
    aurora_replay_mark(clouds_again, &kept, sizeof(kept));
    clear_to = std::min(fog_from, fog_before);
    submit(params);
}

namespace {

/* Loads the game's viewport, or, for the sky, the same rectangle at the far plane,
 * after the open primitive (which was drawn under the one before). */
bool viewport_ours; /* the viewport loaded last is the far plane's, not the game's */
void apply_viewport(bool far_plane) {
    skies_gx_end();
    viewport_ours = far_plane;
    const Viewport &v = game_viewport;
    static const char *trace = getenv("SKIES_REAL_CLOUDS_MTX_TRACE");
    if (trace != nullptr && skies_vi_frames() == unsigned(atoi(trace))) {
        skies_log(SKIES_LOG_INFO, MODULE, "viewport %s: (%g, %g, %g, %g, %g, %g)%s", far_plane ? "sky" : "game",
                  v.left, v.top, v.width, v.height, v.near, v.far, v.jitter ? " jitter" : "");
    }
    static const char *sky_at = getenv("SKIES_REAL_CLOUDS_SKY_AT");
    const float at = sky_at != nullptr ? float(atof(sky_at)) : float(clear_depth) / 16777215.0f;
    const float near = far_plane ? at : v.near, far = far_plane ? at : v.far;
    if (v.jitter) {
        GXSetViewportJitter(v.left, v.top, v.width, v.height, near, far, v.field);
    } else {
        GXSetViewport(v.left, v.top, v.width, v.height, near, far);
    }
}

/* Loads the game's depth mode, without depth writes when `soft`; at the far plane, a
 * strict comparison takes in equality, so one backdrop can draw over another there. */
bool far_zmode;
bool zmode_ours; /* the depth mode loaded last is not the game's */
void apply_zmode(bool soft) {
    soft_depth = soft;
    int func = game_zmode.func;
    if (far_zmode) {
        func = func == GX_LESS ? GX_LEQUAL : func == GX_GREATER ? GX_GEQUAL : func;
    }
    zmode_ours = func != game_zmode.func || (soft && game_zmode.update);
    GXSetZMode(GXBool(game_zmode.compare), GXCompare(func), GXBool(game_zmode.update && !soft));
}

void set_sky_depth(bool on) {
    if (on != sky_depth) {
        sky_depth = on;
        apply_viewport(on);
    }
}

/* Puts back what the last draw had for itself alone. */
void settle(void) {
    sky_depth = false;
    if (viewport_ours) {
        apply_viewport(false);
    }
    far_zmode = false;
    if (zmode_ours) {
        apply_zmode(false);
    }
}

/* The modes in force outside the list being recorded. */
Viewport outer_viewport;
ZMode outer_zmode;

} // namespace

/*
 * skies_real_clouds_projection (port; called by GXSetProjection's adapter,
 * src/features/graphics/cel_shade.cpp): the projection now loaded; only a perspective one's
 * draws can be backdrops, and it is kept for scene_projection.
 */
extern "C" void skies_real_clouds_projection(const float *m, int is_perspective) {
    perspective = is_perspective;
    if (is_perspective) {
        memcpy(loaded_projection, m, sizeof(loaded_projection));
    }
}

/*
 * GXSetViewport (bridge adapter, config/bridge.json).
 * Game: the render presets and the field's split views.
 * In: the rectangle and depth range, as the SDK's.
 * Out: none.
 * Side effects: loads it into aurora; with --real-clouds remembers it, and during a
 *   sky draw loads it at the far plane instead.
 * Confirmed: forwarded unchanged without --real-clouds.
 */
extern "C" void fn_80252390(f32 left, f32 top, f32 width, f32 height, f32 near, f32 far) {
    skies_gx_end();
    game_viewport = {left, top, width, height, near, far, 1, false};
    if (enabled && sky_depth) {
        apply_viewport(true);
        return;
    }
    GXSetViewport(left, top, width, height, near, far);
}

/*
 * GXSetCopyClear (bridge adapter, config/bridge.json).
 * Game: __GXInitGX's default, and the render presets' clears.
 * In: the clear colour, and the clear depth (24 bits).
 * Out: none.
 * Side effects: loads them into aurora; remembers the depth, the depth the sky is
 *   drawn at with --real-clouds.
 * Confirmed: forwarded unchanged without --real-clouds.
 */
extern "C" void fn_8024EEE8(GXColor colour, u32 depth) {
    skies_gx_end();
    clear_depth = depth & 0xFFFFFF;
    GXSetCopyClear(colour, depth);
}

/*
 * GXSetZMode (bridge adapter, config/bridge.json).
 * Game: the render presets (view_load_projection_lit_no_model and its siblings) and the effects' own states.
 * In: whether to compare depth, the comparison, whether to write depth.
 * Out: none.
 * Side effects: loads it into aurora; with --real-clouds, remembers it, and while a
 *   blended draw is held off depth (skies_real_clouds_begin), loads it without writes.
 * Confirmed: forwarded unchanged without --real-clouds.
 */
extern "C" void fn_80251B04(int compare, GXCompare func, int update) {
    skies_gx_end();
    skies_scene_note_zmode(compare, int(func), update); /* the scene path (scene.c) */
    game_zmode = {compare != 0, int(func), update != 0};
    list_muted |= in_list && !update;
    if (enabled) {
        apply_zmode(soft_depth);
        return;
    }
    GXSetZMode(GXBool(compare), func, GXBool(update));
}

/*
 * skies_real_clouds_veil (port; the ship traffic's coming and going, ship_traffic.c).
 * Game: none. The game fades an object by blending it over what is drawn, which here is its own painted sky: the clouds come
 *   after, over the sky alone, and the ship stayed as a flat cut-out in that sky's blue before a black storm (2.0.0, Mac,
 *   2026-12-28, tick 3380 by Sailors' Island). Fogged by as much, it goes over into the clouds as far land does (the fog fill).
 * In: how much of it shows, 0 to 1 (1 ends it); how far off it is, in view units.
 * Out: 1 when it is done, 0 when there is no fog fill, and the caller blends as the game does.
 * Side effects: every fog the game loads until it ends is that amount of its own colour (fn_802517A8). The caller's draw loads
 *   one for each of its contexts (draw_context_push). From 0.6 down it also leaves out more and more of its pixels
 *   (skies_scene_dissolve): the fill puts the sky's clouds behind it and not land, and a ship nearly gone cut a notch in their
 *   colour into the rock it stood before.
 * Confirmed: ticks 3380 to 3444 by Sailors' Island with and without weather (Mac, 2026-12-28, 2ad21959).
 */
extern "C" int skies_real_clouds_veil(float shown, float away) {
    veil_shown = 1.0f;
    if (shown >= 1.0f || away <= 0.0f || !filled_fog || !skies_real_clouds_enabled()) {
        if (dissolving > 0.0f) {
            skies_scene_dissolve(0.0f);
        }
        return 0;
    }
    veil_shown = std::max(shown, 0.0f);
    veil_away = away;
    /* In the fog first, whose fade is even; the pattern shows least on what the fog has nearly taken. */
    skies_scene_dissolve(std::max(1.0f - veil_shown / 0.6f, 0.0f));
    return 1;
}

/*
 * skies_scene_dissolve (port; skies_real_clouds_veil, and the scene path for an item it draws later, scene.c).
 * Game: none.
 * In: the share of their pixels that the draws from here on leave out: 0 none, 1 all.
 * Out: none.
 * Side effects: aurora's GXSetDissolve. Each fog the game loads says it again until two frames after the last (fn_802517A8):
 *   a list recorded now is drawn later, among draws in another state.
 * Confirmed: the ships by Sailors' Island, ticks 2695 to 3444 (Mac, 2026-12-28, 02512862).
 */
extern "C" void skies_scene_dissolve(float share) {
    dissolving = share;
    if (share > 0.0f) {
        dissolved_lately = 2;
    }
    skies_gx_end();
    GXSetDissolve(share);
    skies_scene_note_dissolve(share);
}

/*
 * GXSetFog (bridge adapter, config/bridge.json).
 * Game: the field's and the world map's fog (src/game/field/fog_fade.c), GX_FOG_NONE for
 *   the ship and the HUD.
 * In: the fog's type, its start and end, the projection's near and far, its colour.
 * Out: none.
 * Side effects: loads it into aurora; with --real-clouds, tallies the colour of a fog
 *   that fades (any type but none), for the fog fill (skies_real_clouds_scene).
 *   Its far plane is the projection's (skies_depth_far).
 * Confirmed: forwarded unchanged without --real-clouds.
 */
extern "C" void fn_802517A8(GXFogType type, f32 start, f32 end, f32 near, f32 far, GXColor colour) {
    skies_gx_end();
    far = skies_depth_far(far);
    if (veil_shown < 1.0f && type != GX_FOG_NONE) {
        /* The same amount over the whole of what is drawn: a line so long that it hardly rises from one end of it to the other. */
        const float at = end != start ? std::clamp((veil_away - start) / (end - start), 0.0f, 1.0f) : 0.0f;
        const float fog = type == GX_FOG_PERSP_EXP    ? 1.0f - std::exp2(-8.0f * at)
                          : type == GX_FOG_PERSP_EXP2 ? 1.0f - std::exp2(-8.0f * at * at)
                                                      : at;
        const float length = 32.0f * veil_away;
        type = GX_FOG_PERSP_LIN;
        start = veil_away - (1.0f - (1.0f - fog) * veil_shown) * length;
        end = start + length;
    }
    if (dissolved_lately > 0) {
        GXSetDissolve(dissolving);
    }
    skies_scene_note_fog(int(type), start, end, near, far, &colour); /* the scene path (scene.c) */
    if (type != GX_FOG_NONE) { /* the two that rise backwards are there from the eye on */
        const bool rises = type == GX_FOG_PERSP_LIN || type == GX_FOG_PERSP_EXP || type == GX_FOG_PERSP_EXP2;
        fog_from = std::min(fog_from, rises ? std::min(start, end) : 0.0f);
    }
    if (enabled && type != GX_FOG_NONE) {
        int i = 0;
        while (i < fog_colour_count && memcmp(&fog_colours[i].colour, &colour, sizeof(colour)) != 0) {
            i++;
        }
        if (i < fog_colour_count) {
            fog_colours[i].count++;
        } else if (fog_colour_count < FogColours) {
            fog_colours[fog_colour_count++] = {colour, 1};
        }
    }
    GXSetFog(type, start, end, near, far, colour);
}

/*
 * skies_real_clouds_blend_mode (port; called by GXSetBlendMode's adapter,
 * src/sdk/gx_objects.c): the game's blend mode, for telling translucent draws.
 */
extern "C" void skies_real_clouds_blend_mode(int mode) {
    blending = mode == GX_BM_BLEND;
}

/* GXSetViewportJitter (bridge adapter, config/bridge.json): as GXSetViewport's. */
extern "C" void fn_8025228C(f32 left, f32 top, f32 width, f32 height, f32 near, f32 far, u32 field) {
    skies_gx_end();
    game_viewport = {left, top, width, height, near, far, field, true};
    if (enabled && sky_depth) {
        apply_viewport(true);
        return;
    }
    GXSetViewportJitter(left, top, width, height, near, far, field);
}

/*
 * skies_real_clouds_recording (port; called by GXBeginDisplayList's and GXEndDisplayList's adapters, src/sdk/gx_draw.c).
 * Game: a recorded list takes the modes it does not set itself from where it is played: the field's shadow volumes are
 *   recorded under a mode that writes depth and played under one that does not (deferred_replay_field_lists).
 * In: on: whether a recording is about to start (1) or to end (0).
 * Out: none.
 * Side effects: puts back the game's viewport and depth mode if a draw had its own, so that neither a list nor what
 *   surrounds it keeps them; a mode set inside the list is not in force once the recording ends.
 * Confirmed: the opening at ticks 7320, 7340 and 7360, where the clouds draw nothing: identical to the picture without
 *   the look (Mac, 2026-12-26, a151a954); before, a white cloud and the hull's lit windows were gone.
 */
extern "C" void skies_real_clouds_recording(int on) {
    settle();
    if (on) {
        outer_viewport = game_viewport;
        outer_zmode = game_zmode;
        in_list = true;
        list_muted = list_large = list_writes = false;
    } else {
        game_viewport = outer_viewport;
        game_zmode = outer_zmode;
        in_list = false;
    }
}

/*
 * skies_real_clouds_frame_end (port; called by GXCopyDisp's adapter,
 * src/features/graphics/cel_shade.cpp): the frame is done; the next one starts.
 */
extern "C" void skies_real_clouds_frame_end(void) {
    settle();
    frame_start = true;
    fog_colour_count = 0;
    fog_before = fog_from;
    fog_from = NoFog;
    sky_before_lists = lists_played && !sky_after_lists && !(sky_passed && sky_draws > 0);
    lists_played = sky_after_lists = sky_passed = false;
    drawn_far = 0.0f;
    dissolved_lately = std::max(dissolved_lately - 1, 0);
}

/*
 * skies_real_clouds_sky_model (port; called by src/engine/render/chunk_cpu.c): a Ninja chunk
 * model is drawing (drawing 1) or done (0), with its bounding sphere (the model's
 * centre and radius). It is a backdrop (the world map's sky dome and sea of cloud, a
 * field's sky layers) when the camera is well inside the sphere and the sphere is at
 * least MinBackdropRadius across, or when it is one of sky_layers; with --weather, also when it is one of painted_on_sky;
 * the same path also draws ordinary models, such as the
 * Valuan ship in the telescope (route 17), and an interior's walls, which hold the camera.
 * Confirmed: session 31 aboard the Delphinus (2026-12-07): the bridge's walls and floor
 *   draw as scenery again; Crescent Isle's and the world map's skies are still backdrops.
 */
extern "C" void skies_real_clouds_sky_model(int drawing, const float *centre, float radius) {
    sky_model = false;
    painted_cloud = under_cloud = false;
    field_model = drawing != 0;
    if (!drawing) {
        set_sky_depth(false);
        return;
    }
    if (matrix_stack_top == nullptr || centre == nullptr) {
        return;
    }
    const float(*m)[4] = matrix_stack_top;
    float distance = 0.0f, scale = 0.0f;
    for (int r = 0; r < 3; r++) {
        const float c = m[r][0] * centre[0] + m[r][1] * centre[1] + m[r][2] * centre[2] + m[r][3];
        distance += c * c;
        scale += std::sqrt(m[r][0] * m[r][0] + m[r][1] * m[r][1] + m[r][2] * m[r][2]) / 3.0f;
    }
    distance = std::sqrt(distance);
    // Well inside: a field's small models (a tree, a rock) can hold a camera that
    // stands close, near their edge; the backdrops' centres are within a third of
    // their radius (Crescent Isle's layers 0.08 to 0.27, the world map's 0.03 to 0.13).
    // And large: an interior's walls and ceiling are models that hold the camera too,
    // well inside (the Delphinus's bridge in session 31: pieces of radius 46 to 256, the
    // camera within a fifth to a half of it), and taken for sky they went to the far
    // plane, so the clouds and the dusk sky showed where the walls should be and the ink
    // left them. Every backdrop logged (sessions 30 and 31 whole with
    // SKIES_REAL_CLOUDS_SKY_LOG, Crescent Isle and the world map at Yafutoma) is 1,312
    // units or more: the title's 1,312 to 2,499, Crescent Isle's 3,171 to 7,908, the world
    // map's 3,332 to 39,884. Every other model that held the camera was 256 or less there.
    const float size = radius * scale;
    sky_model = distance < size * 0.5f && size >= MinBackdropRadius;
    list_large |= in_list && size >= MinBackdropRadius;
    if (sky_model && enabled && main_mode != 7) {
        int32_t route;
        memcpy(&route, party_route + 4, sizeof(route));
        for (const Room &hall : halls) {
            sky_model &= hall.route != route || std::fabs(size - hall.radius) >= 0.06f;
        }
        if (const IndoorScenes *scene = indoor_scene()) {
            sky_model &= scene->windows;
        }
    } else if (!sky_model && enabled && main_mode != 7) {
        int32_t route;
        memcpy(&route, party_route + 4, sizeof(route));
        for (const SkyLayer &layer : sky_layers) {
            sky_model |= layer.route == route && std::fabs(size - layer.radius) < 0.2f;
        }
        for (const SkyLayer &land : under_clouds) {
            under_cloud |= land.route == route && std::fabs(size - land.radius) < 0.2f;
        }
        sky_model |= under_cloud;
        for (const PaintedOnSky &painted : painted_on_sky) {
            if (skies_weather_enabled() && painted.route == route && std::fabs(size - painted.radius) < 0.2f) {
                sky_model = true;
                painted_cloud = painted.cloud;
            }
        }
        sky_model |= skies_weather_enabled() && route == OpeningRoute && size >= OpeningSkyRadius;
        for (size_t i = 0; i < std::size(rooms); i++) {
            const Room &room = rooms[i];
            if (room.route != route) {
                continue;
            }
            if (std::fabs(size - room.radius) < 0.06f && (room.within == 0.0f || distance < size * room.within)) {
                rooms_drawn |= 1u << i;
            }
            if (room.wall > 0.0f && std::fabs(size - room.wall) < 0.06f) {
                walls_drawn |= 1u << i;
            }
        }
    }
    static const bool sky_log = getenv("SKIES_REAL_CLOUDS_SKY_LOG") != nullptr;
    if (sky_log && distance < size) {
        // Once per model size: every model that holds the camera, and whether the test
        // took it for a backdrop.
        static std::vector<int> seen;
        const int key = int(size * 10.0f);
        if (std::find(seen.begin(), seen.end(), key) == seen.end()) {
            seen.push_back(key);
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: model holds the camera: centre %.1f away, radius %.1f%s",
                      skies_vi_frames(), distance, size, sky_model ? " SKY" : "");
        }
    }
    static const char *trace = getenv("SKIES_REAL_CLOUDS_MTX_TRACE");
    if (trace != nullptr && skies_vi_frames() == unsigned(atoi(trace))) {
        skies_log(SKIES_LOG_INFO, MODULE, "model: centre %.1f away, radius %.1f%s", distance, radius * scale,
                  sky_model ? " SKY" : "");
    }
}

extern "C" void skies_clouds_now(void); /* cel_shade.cpp */
extern "C" int skies_clouds_laid(void); /* the same */

/*
 * skies_real_clouds_before (port; called by chunk_cpu_draw_model_effect, src/engine/render/chunk_cpu.c).
 * Game: after the Draco (map 247) a pillar of blue light stands over the volcano: two cards and a tube of the scene's
 *   effects, then the rays and glints at its foot. They are drawn at once, blended by adding and without depth, after
 *   everything else in 3D.
 * In: the radius of the model about to be drawn, as in its file: the pillar shrinks away at its end.
 * Out: none.
 * Side effects: before the pillar's first model, draws the clouds that would else be drawn right after it and paint
 *   over it with the sky.
 * Confirmed: the order of draws at ticks 6520 and 6700; the pillar is there from 6461 to 6921 with the clouds alone and
 *   in a storm, behind the volcano and the Bluheim (Mac, 2026-12-31).
 */
extern "C" void skies_real_clouds_before(float radius) {
    constexpr int PillarRoute = 247;
    constexpr float PillarCard = 8725.5f, PillarTube = 8188.0f;
    if (!enabled || main_mode != 6 || (std::fabs(radius - PillarCard) > 0.5f && std::fabs(radius - PillarTube) > 0.5f)) {
        return;
    }
    int32_t route;
    memcpy(&route, party_route + 4, sizeof(route));
    if (route == PillarRoute) {
        skies_clouds_now();
    }
}

/*
 * skies_real_clouds_before_sorted (port; called by deferred_replay_sorted, src/engine/graphics/deferred.c).
 * Game: a field's shadow volumes are played (deferred_replay_field_lists) before its sorted see-through lists, and with them comes the
 *   tick's first switch to 2D, where the clouds go over the scene. A scene without a shadow has no such switch: there the clouds came
 *   last, after glass that writes its depth, and found no sky behind it.
 * In: none.
 * Out: none.
 * Side effects: draws the clouds now, unless this tick has had them, in a room of a field that has drawn its sky. Not in the open, where
 *   the lists hold sheets of painted sky as well, which came out pale over the clouds (the burning Blackbeard, docs/real-clouds.md).
 * Confirmed: the order of draws in me033a at ticks 27210 (with shadows, the clouds before six see-through draws) and 28540 (without, after
 *   eight; the windows of the Little Jack's bridge showed the plain blue sky in a storm; Windows, 2026-12-31, e2bdf81c). With the
 *   change they are the storm's grey from before the cutscene to after it (Windows, e0b66bfe), and 38 other start scenes, in a storm and
 *   with the clouds alone, are unchanged (Mac, the same day).
 */
extern "C" void skies_real_clouds_before_sorted(void) {
    if (enabled && main_mode == 6 && sky_draws != 0 && in_room()) {
        skies_clouds_now();
    }
}

/*
 * skies_effects_wait (port; from the scene path's flush, src/features/graphics/scene.c, and deferred_register_list).
 * Game: a battle on foot draws its fires, glows and trails without depth, among its fighters or in the sorted lists. So does the scene of the
 *   fleet after the Draco (map 247), whose burning ship's fire and smoke are quads drawn at once.
 * In: none.
 * Out: 1 in a battle whose open sky the clouds paint over this tick: one that began under a sky, with --weather, or whose stage has one
 *   the clouds know (by the tick before, since this one's may come after the effects). 0 in a spell's own surroundings.
 *   And on map 247.
 * Side effects: none.
 * Confirmed: the Tenkou fight in a storm (Mac, 2026-12-31, 8becb674): a potion's light, Pyri's and the turn rings are whole before the open
 *   sky, and hair, blades and gratings are as dark as the rest. Map 247 in a storm and with the clouds alone (Mac, 2ebe3593).
 */
extern "C" int skies_effects_wait(void) {
    if (!enabled || t.opacity <= 0.0f) {
        return 0;
    }
    if (main_mode == 7) {
        return skies_battle_stage != StageRan && (sky_last_frame || sky_draws != 0 || began_in_the_open());
    }
    return fleet_scene() && (sky_last_frame || sky_draws != 0);
}

/* The mist's task comes after the sorted lists in most ticks, so staying in its turn doesn't put it under the clouds. */
extern "C" int skies_mist_left_out(void) { return enabled && t.opacity > 0.0f && skies_weather_enabled() && fleet_scene(); }

/* What is drawn before the sky goes under it in the game: a potion's rings in the tick its spell begins (Mac, 2026-12-31, tick 2520).
 * And in a room (a bridge of map 247) the clouds are behind its windows, and come before the glass. */
extern "C" int skies_effects_in_turn(void) { return (sky_last_frame && sky_draws == 0) || (main_mode == 6 && in_room()); }

/* The list recorded last: a draw in it writes no depth, and none of its models is as large as a backdrop. Asked in battles alone:
 * on map 247 lists of lit models end in a draw without depth, and with them after the clouds the sky was dark round white shapes (Mac,
 * 2026-12-31, c25f5049, ticks 6500 to 6860). */
extern "C" int skies_list_over_clouds(void) { return list_muted && !list_large; }

/* The same, of a list none of whose draws writes depth. */
extern "C" int skies_list_writes_no_depth(void) { return list_muted && !list_writes && !list_large; }

/* A model that a list being recorded draws, by a drawer that tells skies_real_clouds_sky_model of it with --weather alone: whether it is
 * as large as a backdrop. In: its radius, as in its file. */
extern "C" void skies_real_clouds_list_model(float radius) {
    if (!in_list || list_large || matrix_stack_top == nullptr) {
        return;
    }
    const float(*m)[4] = matrix_stack_top;
    float scale = 0.0f;
    for (int r = 0; r < 3; r++) {
        scale += std::sqrt(m[r][0] * m[r][0] + m[r][1] * m[r][1] + m[r][2] * m[r][2]) / 3.0f;
    }
    list_large = radius * scale >= MinBackdropRadius;
}

/*
 * skies_real_clouds_fade_foot (port; from chunk_cpu_draw_model_plain, once a model's vertices are transformed).
 * Game: the far bank behind Upper Valua's square (me107a) fades out at its top by its vertices' alpha, and ends below in the black that
 *   the game has there, its 11 lowest vertices (y -358.4) solid.
 * In: the model's radius, as in its file; its vertex list; where its vertices went.
 * Out: none.
 * Side effects: while the clouds are drawn, those vertices' alpha is 0, so the bank fades into them from its next row down.
 * Confirmed: with the clouds and in a storm the hard line over them is a smooth fade, and the lights on the bank stay (a test build of dae3bd5c,
 *   Mac, 2027-01-01).
 */
extern "C" void skies_real_clouds_fade_foot(float radius, const uint32_t *vertices, void *transformed) {
    constexpr int Route = 107;
    constexpr float Radius = 3114.81f, Foot = -350.0f;
    constexpr uint32_t PlaceNormalColour = 0x2A; /* the list's kind: x, y, z, the normal, the colour (alpha in the lowest byte) */
    constexpr size_t Words = 7;
    if (std::fabs(radius - Radius) >= 0.06f || !enabled || t.opacity <= 0.0f || main_mode != 6 || (vertices[0] & 0xFF) != PlaceNormalColour) {
        return;
    }
    int32_t route;
    memcpy(&route, party_route + 4, sizeof(route));
    if (route != Route) {
        return;
    }
    const uint32_t count = vertices[1] >> 16, first = vertices[1] & 0xFFFF;
    for (uint32_t i = 0; i < count; i++) {
        float y;
        memcpy(&y, &vertices[2 + i * Words + 1], sizeof(y));
        if (y < Foot) {
            static_cast<uint32_t *>(transformed)[(first + i) * Words + 6] &= 0xFFFFFF00u;
        }
    }
}

/*
 * skies_lists_wait_for_clouds (port; from deferred_replay_sorted, after the field's shadow volumes).
 * Game: a field's sorted see-through lists come after its shadow volumes, with which comes the tick's first switch to 2D, where the
 *   clouds go over the scene. Without a shadow in view the clouds come last, and paint over what stands before the sky and
 *   wrote no depth: gratings, railings. What is drawn at once and not filed is not helped (the smoke of me002b: skies_strip_waits).
 * In: none.
 * Out: 1 when the clouds are still to come this tick, in a field under the open sky. Not in a room (skies_real_clouds_before_sorted), nor
 *   where the strips or the effects wait by rules of their own (maps 33 and 247).
 *   Nor where the tick before drew some of its sky after the lists: laid before them, the clouds would be under it (me002c, looking up,
 *   draws its layer of radius 2,472 so; Mac, 2027-01-01). There they stay last, and a railing can still go.
 * Side effects: notes how much of the sky is drawn.
 * Confirmed: me107a in first person (Mac, 2027-01-01): the gantry of radius 88 and the railings of 156 to 161 write no depth, and were gone
 *   on the ticks without a shadow, a third of a walk.
 */
extern "C" int skies_lists_wait_for_clouds(void) {
    if (enabled && main_mode == 6 && !lists_played) {
        lists_played = true;
        sky_at_lists = sky_draws;
    }
    return enabled && t.opacity > 0.0f && t.keep_sky <= 0.5f && main_mode == 6 && sky_before_lists && sky_draws != 0 && !in_room() &&
           skies_strips_wait == 0 && !skies_effects_wait() && !skies_clouds_laid();
}

/*
 * skies_real_clouds_hides (port; called by chunk_cpu.c's drawers after skies_real_clouds_sky_model).
 * Game: none.
 * In: see_through: whether the pass draws the see-through strips; the model tested last.
 * Out: 1 when this pass of it is not to be drawn: with --weather, any pass of a painted cloud
 *   (painted_on_sky), and a see-through pass of a field's backdrop. Those
 *   layers of painted cloud go into the list of see-through draws, which is drawn after the clouds'
 *   pass, so a storm neither covered nor darkened them. And, with weather or none, any pass of under_clouds.
 * Side effects: counts a hidden one as a sky draw, so the weather still knows the sky is there.
 * Confirmed: me002a in a storm (Mac, 2026-12-25): its white streaks were the backdrop of radius 2,472,
 *   and went when that model was left out. Where no clouds are drawn in its place (Glacia's inside) it stays:
 *   without it me123b's haze had black holes (Mac, 2026-12-26, 1a49cafa).
 */
extern "C" int skies_real_clouds_hides(int see_through) {
    if (!sky_model || (!see_through && !painted_cloud && !under_cloud) || !enabled || (!skies_weather_enabled() && !under_cloud) || main_mode == 7 || t.keep_sky > 0.5f || t.opacity <= 0.0f) {
        return 0;
    }
    int32_t route;
    memcpy(&route, party_route + 4, sizeof(route));
    if (route == WorldMapRoute) {
        return 0;
    }
    sky_draws++;
    return 1;
}

/*
 * skies_real_clouds_over_sheets (port; from map_cell_follower_delayed, src/game/field/map_cells.c).
 * Game: none. A flat dark roof and floor make Valua's black sky on the world map.
 * In: none.
 * Out: 1 when the clouds go over them: on the world map, with clouds drawn.
 * Side effects: none.
 * Confirmed: writing depth, as the game has them, they stand among the clouds as two slabs with straight edges from tick
 *   2640 of the flight to Valua on (Mac, 2026-12-26, a151a954). Before, a depth mode left from a recorded list kept them
 *   from writing it but for a second at 2915 to 2975. Drawn without, they are gone from 2640 to 2980, clear and in a
 *   storm, and Valua is as dark as it was (9b5943e3).
 */
extern "C" int skies_real_clouds_over_sheets(void) {
    int32_t route;
    memcpy(&route, party_route + 4, sizeof(route));
    return enabled && route == WorldMapRoute && t.opacity > 0.0f;
}

/*
 * skies_real_clouds_backdrop (port; called by skies_cel_shade_draw, src/features/graphics/cel_shade.cpp).
 * Game: none.
 * In: none.
 * Out: 1 inside a backdrop model's draw (skies_real_clouds_sky_model), else 0. Tracked
 *   while --real-clouds or --cel-shade's outlines are on (chunk_cpu_draw_model_plain).
 * Side effects: none.
 * Confirmed: Crescent Isle walk to the cliff (2026-12-07): the draws it marks are the
 *   ones whose outlines --cel-shade drew in the empty sky (docs/cel-shading.md).
 */
extern "C" int skies_real_clouds_backdrop(void) {
    return sky_model;
}

/*
 * skies_real_clouds_begin (port; called by GXBegin's and GXCallDisplayList's adapters,
 * src/sdk/gx_draw.c): a draw is about to start. A backdrop model's 3D draws go to
 * the far plane (the game's viewport narrowed to depth 1), so the clouds take their
 * pixels for open sky; SKIES_REAL_CLOUDS_DEBUG=4 leaves them where they are.
 * SKIES_REAL_CLOUDS_MTX_TRACE=<frame> logs each change of the matrix stack's top in
 * the frame, with its callers.
 */
extern "C" void skies_real_clouds_begin(unsigned vertices, int format) {
    static const bool no_sky = getenv("SKIES_REAL_CLOUDS_NOSKY") != nullptr;
    const bool sky = perspective && sky_model && debug_view != 4.0f && !no_sky;
    list_writes |= in_list && game_zmode.update;
    list_large |= in_list && sky_model; /* a small piece of the sky too (sky_layers) */
    // A frame with sky starts with a 2D quad over the screen (from primitive_coloured_strip_2d) that
    // leaves depth a little short of the far plane (raw 1.2e-5 under reversed Z on the
    // world map), so a sky at the far plane would fail the depth test against it. That
    // quad goes to the far plane too, and only that one: a menu over the whole screen has no 3D, and
    // all of its quads went there with it, so the page in front (Items, say) hid none of those
    // behind it, whose lists showed through.
    // Where no clouds are drawn (tune_for: the Dark Rift's inside, Glacia's) both stay where the game has them.
    const bool clouds = t.opacity > 0.0f;
    const bool fill = clouds && frame_start && !perspective && vertices == 4 && sky_last_frame && debug_view != 4.0f;
    frame_start = frame_start && !perspective && !fill;
    // Only a draw that has a depth range or mode of its own loads one, and the next one puts the game's back, as the
    // end of a list being recorded does (skies_real_clouds_recording), so none carries into the next list's scenery.
    // Loaded for every draw, the modes went into the recorded lists: the field's shadow volumes then wrote depth
    // where they are played without, and hid what is drawn after them.
    sky_depth = (sky && clouds) || fill;
    far_zmode = sky_depth;
    if (sky_depth || viewport_ours) {
        apply_viewport(sky_depth);
    }
    // A blended 3D sprite that writes depth (the Dark Rift's banks of fog sprites, quads
    // from primitive_textured_strip_3d for effect_draw_textured_strip) would hide the clouds behind its whole square:
    // where the tunable asks, such sprites test depth but leave it alone. The sprite
    // emitters draw in vertex format 0; the models' strips
    // (strips_direct_normal_stream_uv_24) use formats 2 and 3, and the ship and scenery draw blended too.
    const bool sprite = format == 0 && vertices == 4;
    const bool soft = t.soft > 0.5f && perspective && blending && (sprite || field_model) && !sky && !sky_depth;
    soft_depth = soft;
    if (soft || sky_depth || zmode_ours) {
        apply_zmode(soft);
    }
    sky_draws += sky;
    if (perspective && game_zmode.compare && game_zmode.update && !soft_depth &&
        far_plane(loaded_projection) > drawn_far) {
        drawn_far = far_plane(loaded_projection);
        memcpy(drawn_projection, loaded_projection, sizeof(drawn_projection));
    }
    static const char *trace = getenv("SKIES_REAL_CLOUDS_MTX_TRACE");
    if (trace == nullptr || skies_vi_frames() != unsigned(atoi(trace)) || matrix_stack_top == nullptr) {
        return;
    }
    const float(*m)[4] = matrix_stack_top;
    float scale = 0.0f;
    for (int r = 0; r < 3; r++) {
        scale += std::sqrt(m[r][0] * m[r][0] + m[r][1] * m[r][1] + m[r][2] * m[r][2]) / 3.0f;
    }
    static float last[12];
    static unsigned count;
    static const bool all = getenv("SKIES_REAL_CLOUDS_MTX_TRACE_ALL") != nullptr;
    if (memcmp(last, m, sizeof(last)) == 0 && !all) {
        count++;
        return;
    }
    memcpy(last, m, sizeof(last));
    float align = 0.0f;
    for (int r = 0; r < 3; r++) {
        const float length = std::sqrt(m[r][0] * m[r][0] + m[r][1] * m[r][1] + m[r][2] * m[r][2]);
        if (length > 0.0f && have_rows) {
            align += (m[r][0] * last_rows[r * 3] + m[r][1] * last_rows[r * 3 + 1] + m[r][2] * last_rows[r * 3 + 2]) /
                     length / 3.0f;
        }
    }
    std::string chain;
#if defined(SKIES_HAVE_BACKTRACE)
    void *frames[7];
    const int depth = backtrace(frames, 7);
    for (int i = 2; i < depth; i++) {
        Dl_info info{};
        dladdr(frames[i], &info);
        chain += " < ";
        chain += info.dli_sname ? info.dli_sname : "?";
    }
#endif
    skies_log(SKIES_LOG_INFO, MODULE, "mtx (after %u): t (%.2f, %.2f, %.2f) scale %.3f align %.4f%s%s%s%s v%u f%d z%d%s%s%s", count,
              m[0][3], m[1][3], m[2][3], scale, align, perspective ? "" : " 2D", sky ? " SKY" : "", fill ? " FILL" : "", sky_depth ? " far" : "", vertices,
              format, game_zmode.func, blending ? " blend" : "", game_zmode.update ? " zw" : "", chain.c_str());
    count = 0;
}

/* Save states (src/features/savestate): the camera's height latched for the route, the fog and the
 * projection as last loaded, and the viewport, depth and blend modes the game set last, from which
 * the ones of a cloud's or the sky's draw are made. The sky's average colour, which follows the pictures over some 20 of them,
 * is read back from the GPU; a state from before the clouds were on has none, and it is taken afresh from the next picture. The
 * tick after a load blends its clouds from no camera of before it. */
extern "C" void skies_state_real_clouds(SkiesState *state) {
    SKIES_STATE_VALUE(state, game_viewport);
    SKIES_STATE_VALUE(state, sky_depth);
    SKIES_STATE_VALUE(state, game_zmode);
    SKIES_STATE_VALUE(state, blending);
    SKIES_STATE_VALUE(state, soft_depth);
    SKIES_STATE_VALUE(state, far_zmode);
    SKIES_STATE_VALUE(state, clear_depth);
    SKIES_STATE_VALUE(state, frame_start);
    SKIES_STATE_VALUE(state, fog_colours);
    SKIES_STATE_VALUE(state, fog_colour_count);
    SKIES_STATE_VALUE(state, sky_last_frame);
    SKIES_STATE_VALUE(state, perspective);
    SKIES_STATE_VALUE(state, loaded_projection);
    SKIES_STATE_VALUE(state, drawn_projection);
    SKIES_STATE_VALUE(state, drawn_far);
    SKIES_STATE_VALUE(state, sky_draws);
    SKIES_STATE_VALUE(state, last_rows);
    SKIES_STATE_VALUE(state, have_rows);
    SKIES_STATE_VALUE(state, latched_route);
    SKIES_STATE_VALUE(state, latched_up);
    SKIES_STATE_VALUE(state, route_height);
    SKIES_STATE_VALUE(state, last_height);
    SKIES_STATE_VALUE(state, field_frame);
    SKIES_STATE_VALUE(state, field_sky_frame);
    /* The renderer is at rest while a state is taken or loaded (settle, save_state.c). */
    bool weather = skies_weather_enabled();
    SKIES_STATE_VALUE(state, pictures_begun); /* whose turn it is of the samples */
    skies_state_local(state, "clouds' weather", &weather, sizeof(weather));
    float sky[StateSize / 4] = {};
    if (!skies_state_loading(state) && ::state && !new_sky) {
        skies_state_read_buffer(::state, sky, sizeof(sky));
    } else if (!skies_state_loading(state)) {
        memcpy(sky, loaded_sky, sizeof(sky));
    }
    skies_state_local(state, "clouds' sky", sky, sizeof(sky));
    if (skies_state_loading(state)) {
        last_camera_frame = ~0u - 8; /* no tick is within 4 of it */
        if (weather != skies_weather_enabled()) {
            memset(sky, 0, sizeof(sky)); /* a storm's dark sky, or none where one is due: afresh from the next picture */
        }
        memcpy(loaded_sky, sky, sizeof(loaded_sky));
        new_sky = true;
        march_whole = true; /* the next picture has none before it to go by */
        viewport_ours = zmode_ours = true; /* the next draw loads the game's */
    }
}

/* A save state was loaded into a frame that had begun: whether its strips wait for the clouds went by the game before the
 * load. From the title screen the first picture lacked the plumes of the ship's engines and the streaks off its wing tips,
 * which the clouds painted over (Mac, 2026-12-29). */
extern "C" void skies_real_clouds_restart(void) {
    skies_strips_wait = enabled ? strips_to_wait() : 0;
}
