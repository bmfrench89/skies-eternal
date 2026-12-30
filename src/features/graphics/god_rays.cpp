/*
 * God rays (--god-rays). Off by default; a port enhancement with no console counterpart,
 * and a prototype.
 *
 * Screen-space light shafts in the classic radial-blur form: every pixel marches from
 * itself toward the sun's position on screen, summing a mask of the light the sky lets
 * through (sky: far pixels by the depth buffer; dark cloud blocks, bright sky passes)
 * lit by a glow round the sun, with a decaying weight. The sum is HDR light, tone
 * mapped (1 - e^-x) over the scene, so the exposure can be pushed without washing the
 * frame white. Where scenery, a model or dark cloud stands in front of the sky the mask
 * is dark, so the shafts come through the gaps.
 *
 * Two placements of the sun:
 * - --god-rays (the "sun" preset, and "storm", a darker, harder one): a virtual sun
 *   low in the sky, infinitely far: a fixed direction in the world (`elevation`
 *   degrees above the horizon, at light 0's heading turned by `azimuth` degrees; world
 *   up latched when the scene's lights change), turned into view space by the view's
 *   rotation every frame, so it turns with the game's sky and scenery as the camera
 *   turns and does not move as the camera climbs, dives or walks.
 *   The look is a sun behind cloud with rays poking through: a procedural cloud layer,
 *   fixed round the sun's direction and drawn only where the sky shows, mostly hides a
 *   small disc and halo; the shafts are shaped by the gaps in that layer a quarter of a
 *   screen height out (each pixel's shaft passes through the cloud on its line to the
 *   sun), fall mostly downward, and fade out before the screen's edges. Scenery and
 *   models occlude them through the depth-based sky mask; scenery counts as sky by as
 *   much as its fog hides it (`fog`), so an island coming out of the haze blocks the
 *   shafts as it shows, not all at once at a distance; far scenery (fogged islands, the
 *   sea) takes up to 60% of them, as air in front of it, by its fog. The frame darkens
 *   gently away from the sun. Rims and spokes remain as tunables, off in both presets.
 * - --god-rays=light: light 0 itself, as the first prototype placed it. The game's
 *   light stands high and often behind the camera (it lights faces from the camera's
 *   side), so off screen the shafts' source is held just past the edge, weakening with
 *   distance; they fade out as it moves behind the camera.
 *
 * Light 0 is the scene light table's: chunk_gpu_load_material_bank1 loads the light table light_bank1
 * into the eight hardware lights with GXInitLightPos and GXLoadLightObjImm, and the
 * position it loads was transformed into view space by light_bank1_to_view_space with the matrix
 * stack's top (matrix_stack_top); that function hands the matrix and the light's world and
 * view positions to this file (src/engine/render/light.c). The GXLoadLightObjImm adapter
 * keeps light 0's view position, the rotation of the matrix that produced it (the view's,
 * for the scene's own draws) and the light's world position, which the virtual sun is
 * placed from.
 *
 * The pass runs where the cel-shading outlines do (src/features/graphics/cel_shade.cpp): over the
 * 3D scene, before the 2D overlay, never in an offscreen pass; after the real clouds and
 * the stars, before the bloom and the ink, so the outlines stay dark. With --fps the pass
 * marks its place in the tick's GX stream, and each picture replayed between ticks draws
 * the shafts again there over its own scene, with the tick's sun (aurora_replay_mark).
 *
 * With --real-clouds the real clouds stand in for the shader's own cloud layer: the picture's
 * clouds, as they were just marched, say how much light the sky lets through, and the sky is what
 * they put at the far plane. With the clock's sun (--day-night, photo mode's hour) the sun
 * climbs, sinks and turns orange by it.
 *
 * SKIES_GOD_RAYS="name=value,..." overrides the preset's constants for tuning (the names
 * in the tunables table); SKIES_GOD_RAYS_DEBUG=1 shows the shafts' source, 2 the sky and
 * the sun, 3 the distance, 4 what the sky lets through, 5 the cloud layer, 6 the added
 * light before tone mapping (halved), 7 the normal pass with a red cross at the sun, 8
 * each pixel's fog (aurora's normal target).
 */

#include <aurora/gfx.h>
#include <aurora/gfx.hpp>
#include <dolphin/gx/GXLighting.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
// The debug traces' backtraces: bionic has backtrace only from API 33 (the app targets 28),
// and Windows has neither backtrace nor dladdr.
#if !defined(__ANDROID__) && !defined(_WIN32)
#define SKIES_HAVE_BACKTRACE 1
#include <dlfcn.h>
#include <execinfo.h>
#endif
#include <mutex>
#include <string>
#include <vector>

#include "../../../extern/aurora/lib/webgpu/gpu_prof.hpp"
#include "../savestate/save_state.h"
#include "look_pipelines.hpp"
#include "real_clouds.hpp"

extern "C" {
#include "platform.h"
#include "../../game/include/facing_hooks.h" /* skies_photo_show_everything */
extern GXLightObj light_bank1_objects[8]; /* the scene light table's eight light objects (chunk_gpu_load_material_bank1) */
extern void *matrix_stack_base; /* the Ninja matrix stack's base: the view (3 x 4 floats, world to view) */
void skies_gx_end(void); /* src/sdk/gx_draw.c */
extern unsigned char party_route[]; /* +0x04: the route's mode word (task_run_deferred_queue) */
extern int main_mode;               /* 7: a battle */
}

#define MODULE "skies::rays"

namespace {

bool enabled;
bool virtual_sun; /* the "sun" and "storm" presets; "light" places light 0 itself */

/* Whether light 0 and the view are followed: for the god rays, the real clouds, the sketch or the rocks. */
bool tracking(void) {
    return enabled || skies_real_clouds_enabled() || skies_painterly_enabled() || skies_fine_rocks_enabled();
}

/* Game thread. The sun: light 0 of the scene's light table, in view space, with the
 * rotation of the matrix it was transformed by (world to view, rows) and its world
 * position. */
bool have_sun;
float sun_pos[3];
float sun_colour[3] = {1.0f, 1.0f, 1.0f};
float view_rotation[9] = {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f};
float view_matrix[12]; /* the whole matrix the rotation came from (3x4, rows), for --real-clouds */
float light_world[3];
float world_sun[3];        /* the way to the sun over the world map (skies_world_sun) ... */
int world_sun_scene = -1;  /* ... and the scene it is for, as up_scene */
/* The frame's loads of it. light_bank1_to_view_space transforms the table by the matrix stack's top,
 * so a model drawn under its own matrix loads a turned copy; the scene's is the one loaded
 * under the view's own rotation (update_sun). */
struct Candidate {
    float pos[3];
    float colour[3];
    float rotation[9]; /* valid only when `matched` */
    float matrix[12];  /* likewise */
    float world[3];
    unsigned count;
    unsigned view_count; /* loads whose matrix turned as the view (the matrix stack's base) does */
    bool matched; /* a load's matrix took the light's world position to its view position */
};
constexpr unsigned MaxCandidates = 8;
Candidate candidates[MaxCandidates];
unsigned candidate_count;
unsigned logged_frame = ~0u;
/* World up for the virtual sun: which axis of the world (the input of the matrix light 0
 * was transformed by) points up, and its sign (update_sun). The world map's world is
 * Y-up, as is the Dark Rift's; Crescent Isle's is Z-down (the matrix takes world -z to
 * view up). up_axis is -1 until the scene's light is first seen. */
int up_axis = -1;
unsigned stale_frames; /* frames since a load matched the view's rotation */
float up_sign = 1.0f;
constexpr unsigned UpHoldFrames = 30;
unsigned pending_up_frames; /* level frames in a row whose up differs from up_axis */
/* The route (and whether it is a battle in it) whose level views have shown up_axis for UpHoldFrames
 * frames, or -1; and the scene of the last frame, with how many it has shown it for so far. */
int up_known_in = -1;
int up_scene = -1;
unsigned up_seen_frames;
/* The opening. Its world is Y-up throughout, but its shots look straight up at the moon and straight
 * down from the mast for seconds on end, from its first frame on. */
constexpr int OpeningRoute = 201;
/* The strength the shafts are drawn at, eased toward the sun's (skies_god_rays_scene), and
 * where they last came from, which they fade out from when the sun leaves. */
float shown_strength;
float shown_uv[2] = {0.5f, 0.0f};
unsigned shown_frame;
constexpr float EaseFrames = 15.0f; /* frames the strength takes from none to full */

/* Constants: a preset's, then SKIES_GOD_RAYS's overrides. */
struct Tunables {
    float exposure;  /* the summed shafts' scale (HDR, before the tone map) */
    float decay;     /* each sample's weight relative to the one before */
    float density;   /* how much of the way to the sun the march covers */
    float weight;    /* the first sample's weight */
    float samples;   /* samples per pixel */
    float gate_lo;   /* sky brightness at or below which the sky blocks (dark cloud) */
    float gate_hi;   /* sky brightness from which it lets all through (at or below gate_lo: no gate) */
    float sky_near;  /* sky by depth, as fractions of the far plane: nothing nearer counts, */
    float sky_cap;   /*   nor the frame's top rows past this when finding the sky's distance */
    float glow;      /* the sun glow's radius, in screen heights */
    float bright;    /* bright sky and clouds' own share of the source, against the glow's */
    float core;      /* the sun disc's radius, in screen heights (0: no disc, halo, rims or darkening) */
    float halo;      /* the disc's bloom */
    float streaks;   /* how deep spokes cut the glow (0: an even glow) */
    float rim;       /* the lit edges of cloud next to the sun */
    float darken;    /* how much darker the frame gets away from the sun */
    float shoulder;  /* how much the tone map spares bright scene pixels (0: plain add) */
    float elevation; /* the virtual sun's elevation above the horizon, degrees */
    float low, noon; /* and with a clock (--day-night, photo mode's hour): on the horizon and at noon */
    float azimuth;   /* its heading, degrees from light 0's about world up */
    float near;      /* the shafts' share over near scenery and models (0 to 1) */
    float warmth;    /* how far the shafts' colour goes from white to the warm tint */
    float clouds;    /* the procedural cloud layer round the sun's opacity (0: none) */
    float cloud_scale; /* its features per screen height */
    float cover;     /* how much of the sky it covers (more over the sun itself) */
    float fade;      /* the distance from the sun, in screen heights, the shafts fade out by */
    float fog;       /* 1: scenery is sky by as much as its fog hides it, and far scenery takes */
                     /*   the shafts by its fog, not its distance (aurora's normal target) */
};
Tunables t;

/* sun: the sun behind cloud, shafts through the gaps, the sky kept blue. storm: more
 * cloud, a darker sky, stronger shafts. light: the first prototype's subtle shafts from
 * light 0. */
constexpr Tunables SunPreset = {
    .exposure = 0.5f, .decay = 0.985f, .density = 1.0f, .weight = 0.035f, .samples = 80.0f,
    .gate_lo = 0.22f, .gate_hi = 0.5f, .sky_near = 0.0015f, .sky_cap = 0.08f,
    .glow = 0.45f, .bright = 0.04f, .core = 0.016f, .halo = 0.35f, .streaks = 0.0f,
    .rim = 0.0f, .darken = 0.12f, .shoulder = 0.6f,
    .elevation = 14.0f, .low = 4.0f, .noon = 30.0f, .azimuth = 0.0f, .near = 0.0f, .warmth = 0.35f,
    .clouds = 0.9f, .cloud_scale = 8.0f, .cover = 0.5f, .fade = 0.8f, .fog = 1.0f,
};
constexpr Tunables StormPreset = {
    .exposure = 0.6f, .decay = 0.988f, .density = 1.0f, .weight = 0.033f, .samples = 96.0f,
    .gate_lo = 0.3f, .gate_hi = 0.6f, .sky_near = 0.0015f, .sky_cap = 0.08f,
    .glow = 0.4f, .bright = 0.03f, .core = 0.015f, .halo = 0.4f, .streaks = 0.0f,
    .rim = 0.0f, .darken = 0.25f, .shoulder = 0.7f,
    .elevation = 10.0f, .low = 4.0f, .noon = 24.0f, .azimuth = 0.0f, .near = 0.0f, .warmth = 0.6f,
    .clouds = 1.0f, .cloud_scale = 7.0f, .cover = 0.5f, .fade = 0.9f, .fog = 1.0f,
};
constexpr Tunables LightPreset = {
    .exposure = 0.8f, .decay = 0.975f, .density = 0.95f, .weight = 0.04f, .samples = 64.0f,
    .gate_lo = 0.0f, .gate_hi = 0.0f, .sky_near = 0.0015f, .sky_cap = 0.08f,
    .glow = 0.7f, .bright = 0.3f, .core = 0.0f, .halo = 0.0f, .streaks = 0.0f,
    .rim = 0.0f, .darken = 0.0f, .shoulder = 0.0f,
    .elevation = 0.0f, .low = 0.0f, .noon = 0.0f, .azimuth = 0.0f, .near = 0.35f, .warmth = 0.5f,
    .clouds = 0.0f, .cloud_scale = 7.0f, .cover = 0.5f, .fade = 100.0f, .fog = 1.0f,
};

struct Tunable {
    const char *name;
    float Tunables::*field;
};
const Tunable tunables[] = {
    {"exposure", &Tunables::exposure}, {"decay", &Tunables::decay},         {"density", &Tunables::density},
    {"weight", &Tunables::weight},     {"samples", &Tunables::samples},     {"gate_lo", &Tunables::gate_lo},
    {"gate_hi", &Tunables::gate_hi},   {"sky_near", &Tunables::sky_near},   {"sky_cap", &Tunables::sky_cap},
    {"glow", &Tunables::glow},         {"bright", &Tunables::bright},       {"core", &Tunables::core},
    {"halo", &Tunables::halo},         {"streaks", &Tunables::streaks},     {"rim", &Tunables::rim},
    {"darken", &Tunables::darken},     {"shoulder", &Tunables::shoulder},   {"elevation", &Tunables::elevation},
    {"low", &Tunables::low},           {"noon", &Tunables::noon},
    {"azimuth", &Tunables::azimuth},   {"near", &Tunables::near},           {"warmth", &Tunables::warmth},
    {"clouds", &Tunables::clouds},     {"cloud_scale", &Tunables::cloud_scale}, {"cover", &Tunables::cover},
    {"fade", &Tunables::fade},         {"fog", &Tunables::fog},
};
float debug_view; /* SKIES_GOD_RAYS_DEBUG */

/* Game thread. light_bank1_to_view_space's recent transforms of light 0 (skies_god_rays_light_transformed):
 * the view position it wrote and the rotation of the matrix it used, so a load of that
 * position can be matched to its matrix (the matrix stack's top has often moved on by
 * the load). */
struct Transform {
    float view[3];
    float rotation[9];
    float matrix[12];
    float world[3];
    bool as_view; /* the matrix's rotation was the view's (the matrix stack's base) */
};
constexpr unsigned Transforms = 16;
Transform transforms[Transforms];
unsigned next_transform;
/* The 2.0 scene path (scene.c) loads a model's light long after it was transformed, so the
 * transforms of a tick that records are kept here too, by their view position. Empty without it. */
constexpr unsigned KeptTransforms = 4096; /* a power of two */
Transform kept_transforms[KeptTransforms];
Transform &kept_transform(const float view[3]) {
    unsigned words[3];
    memcpy(words, view, sizeof(words));
    unsigned hash = (words[0] * 0x9E3779B1u ^ words[1]) * 0x85EBCA77u ^ words[2];
    hash *= 0xC2B2AE3Du;
    return kept_transforms[(hash ^ hash >> 15) & (KeptTransforms - 1)];
}
float last_world[3]; /* light 0's world position at its last transform */
constexpr float Reach = 0.9f; /* the farthest the shafts' source goes from the screen's centre (uv) */
constexpr float Degree = 0.017453292f;

/* aurora's GXLightObj (lib/gx/gx.hpp GXLightObj_), which the game's light objects are
 * initialised as: the bridge forwards GXInitLight* to aurora unchanged. */
struct AuroraLight {
    GXColor color;
    float a0, a1, a2, k0, k1, k2;
    float px, py, pz;
    float nx, ny, nz;
};
static_assert(sizeof(AuroraLight) <= sizeof(GXLightObj), "aurora's light object");

struct Rays {
    uint32_t slot;
    aurora::gfx::Range uniforms;
    uint32_t width, height;
    uint32_t clouded; /* whether the draw is CompositeShader's Clouded */
};

/* As many as the ink's: with --fps a tick makes several pictures (aurora's replays). */
constexpr uint32_t Slots = 16;
constexpr uint32_t UniformSize = 160;
constexpr uint32_t OnceSize = 16;
std::mutex slot_mutex;
struct Views {
    wgpu::TextureView color, depth, normal;
};
Views slot_views[Slots];
uint32_t next_slot;


/* Render worker only. */
wgpu::TextureView no_normals; /* 1x1, unfogged: before aurora's normal buffer exists */
wgpu::BindGroupLayout once_layout, source_layout, march_layout, composite_layout;
wgpu::ComputePipeline once_pipeline, source_pipeline, march_pipeline;
wgpu::ShaderModule composite_module, clouded_module;
wgpu::Buffer once;                         /* find_once's results */
wgpu::TextureView source_view, sum_view;   /* the shafts' source and the march's sums, for a picture of: */
uint32_t targets_width, targets_height;
aurora::gfx::EncoderTaskId task_type;
aurora::gfx::DrawTypeId draw_type;

/*
 * The sky: a pixel nothing was drawn at (GX depth 1), or one at about the sky's distance
 * this frame. Depth alone can't tell sky from scenery across the game: the world map's
 * sky dome stands nearer (0.4 to 0.8% of the far plane) than its sea (2%) and fogged
 * islands (3 to 4%), while a field's dome is its farthest layer (Crescent Isle: 2 to 4%,
 * its trees under 1%). So the pass takes the farthest of the frame's top rows, which are
 * sky nearly always (blue samples only, at least 4 of 48, nearer than sky_cap, past
 * sky_near), as the sky's distance, and counts as sky what lies within 0.4 to 2.2 times
 * it. A frame whose top rows show no sky (a canyon's rock wall and mist) has none.
 *
 * What the sky lets through: sky at a brightness above the gate (dark cloud blocks),
 * less a procedural cloud layer round the sun (sines of the offset from the sun, so it
 * stays with the sun as the camera turns, drifting slowly), thickest over the sun so it
 * hides it. The shafts' source: open sky lit by a glow round the sun, plus a share of
 * the sky's own brightness. The march takes the source in samples from the pixel toward
 * the sun, started at a per-pixel offset (interleaved gradient noise) so the steps don't
 * band; the sum is scaled by how much light passes the cloud layer along the pixel's
 * line to the sun, so the shafts come through its gaps, and fades out by `fade`.
 *
 * What is the same for the whole picture is worked out once (find_once), and what is soft
 * at a smaller size: the source in about 480 lines (find_source), the march in about 240
 * (march); the last pass, at full size, blends the march's sums between their places and
 * adds the sun's disc and halo. Each pixel once did all of it, with some 500 texture reads:
 * a tenth of that gives the same picture to within a level or two (docs/god-rays.md, "What
 * it costs").
 *
 * The output is the added light (tone mapped) in rgb and, in alpha, how much the frame
 * is darkened: the blend is src + dst (1 - src alpha).
 */
const char *const Common = R"(
struct Params {
    sun: vec4f,   // sun uv x, y, strength, samples
    tint: vec4f,  // the shafts' warm colour, exposure
    proj: vec4f,  // m22, m23, reversed (0 or 1), density
    look: vec4f,  // decay, weight, sky distance floor, gate low
    size: vec4f,  // target width, height, sky distance cap, debug view (SKIES_GOD_RAYS_DEBUG)
    glow: vec4f,  // glow radius (screen heights), bright sky's share, disc radius, streaks
    mood: vec4f,  // darken, rim, halo, gate high
    misc: vec4f,  // seconds, shoulder, warmth, the shafts' share over near scenery
    cloud: vec4f, // cloud opacity, features per screen height, cover, fade distance
    fog: vec4f,   // whether scenery is sky by its fog, the real clouds' cover (0: none in the picture), the horizon's uv y at the sun,
                  // whether the clouds have drawn the sun itself
};
@group(0) @binding(0) var color_tex: texture_2d<f32>;
@group(0) @binding(1) var depth_tex: texture_2d<f32>;
@group(0) @binding(2) var<uniform> p: Params;
@group(0) @binding(3) var normal_tex: texture_2d<f32>;
@group(0) @binding(4) var cloud_tex: texture_2d<f32>; // skies_real_clouds_behind

struct Once {
    band: vec2f,   // find_band's
    visible: f32,  // sun_visibility's
    spare: f32,
};

var<private> band: vec2f; // the sky's distance range this frame

fn texel(uv: vec2f) -> vec2i {
    return clamp(vec2i(uv * p.size.xy), vec2i(0), vec2i(p.size.xy) - vec2i(1));
}

fn view_distance(c: vec2i) -> f32 {
    let d = textureLoad(depth_tex, c, 0).r;
    let g = select(d, 1.0 - d, p.proj.z > 0.5);
    if (g >= 1.0 - 2e-7) {
        return 1e30;
    }
    return 1.0 / max(-(1.0 - p.proj.x - g) / p.proj.y, 1e-6);
}

// Sky colour: blue. (Grey-white let a canyon's mist pass for cloud.)
fn sky_coloured(c: vec3f) -> bool {
    return c.b > c.r + 0.06 && c.b >= c.g * 0.95 && luma(c) > 0.3;
}

// The sky's distance band, from the first blue sample nearer than the cap down each of
// 16 columns, within the top half of the frame: the median of those, so one stray hit
// can't pull the band off the sky. The first, not every one: the sea lower down is blue
// too and farther than the world map's sky dome. Down to the middle, not just the top
// rows, so a mask over the top (the telescope cutscene's black vignette, which sways)
// can't hide the sky; with the farthest hit instead of the median, one column's far hit
// there took the band off the sky on a third of the frames and blinked the shafts off.
fn find_band() -> vec2f {
    var hits: array<f32, 16>;
    var seen = 0;
    for (var i = 0; i < 16; i++) {
        let x = i32((f32(i) + 0.5) / 16.0 * p.size.x);
        for (var k = 0; k < 8; k++) {
            let c = vec2i(x, 1 + i32(f32(k) * 0.06 * p.size.y));
            let d = view_distance(c);
            if (d < p.size.z && d > p.look.z && sky_coloured(textureLoad(color_tex, c, 0).rgb)) {
                // Insertion: hits[0..seen] stays sorted.
                var j = seen;
                while (j > 0 && hits[j - 1] > d) {
                    hits[j] = hits[j - 1];
                    j--;
                }
                hits[j] = d;
                seen++;
                break;
            }
        }
    }
    if (seen < 4) {
        return vec2f(1e30);
    }
    let sky = hits[seen / 2];
    return vec2f(sky * 0.4, sky * 2.2);
}

// How much of the pixel its draw's fog hides (aurora's normal target holds 1 - fog as
// its vector's length; aurora::gfx::ResolvedTargets), 0 with the `fog` tunable off.
fn fog_at(c: vec2i) -> f32 {
    if (p.fog.x < 0.5) {
        return 0.0;
    }
    let nd = vec2i(textureDimensions(normal_tex));
    let n = textureLoad(normal_tex, clamp(c, vec2i(0), nd - vec2i(1)), 0);
    return 1.0 - min(length(n.xyz * 2.0 - 1.0), 1.0);
}

// How much of the scenery at a pixel the real clouds before it hide. All four samples round it have to say so: along the ship's edge
// some are of the open sky.
fn clouded_over(c: vec2i) -> f32 {
    let size = vec2i(textureDimensions(cloud_tex));
    let b = vec2i(floor((vec2f(c) + 0.5) / p.size.xy * vec2f(size) - 0.5));
    let a = max(max(cloud_texel(b, size), cloud_texel(b + vec2i(1, 0), size)),
                max(cloud_texel(b + vec2i(0, 1), size), cloud_texel(b + vec2i(1, 1), size)));
    return (1.0 - a) * p.fog.y;
}

// Sky by depth, or scenery by as much as the fog hides it: an island fading out of the
// haze lets the light through as the sky behind it would.
fn sky_at(c: vec2i) -> f32 {
    let d = view_distance(c);
    if (d >= 1e29) {
        return 1.0;
    }
    if (real_clouds()) {
        // The clouds put every backdrop at the far plane, so nothing nearer is sky. But what stands behind a bank is the bank to the
        // eye: a rock hidden in one showed as a pale patch, as the shafts darken the sky away from the sun more than scenery
        // (Mac, 2026-12-29, 8dfcd57b, world map tick 3154).
        return max(fog_at(c), clouded_over(c));
    }
    let by_depth = smoothstep(band.x * 0.8, band.x, d) * (1.0 - smoothstep(band.y, band.y * 1.15, d));
    return max(by_depth, fog_at(c));
}

// Whether the picture has the real clouds (--real-clouds), which then stand in for the cloud
// layer below.
fn real_clouds() -> bool {
    return Clouded || p.fog.y > 0.0;
}

// How much the cloud sea at uv takes of the sun's light rather than hiding it: below the horizon the
// clouds lie under the light's way, not across it, while the sun is up.
fn sea_lit(uv: vec2f) -> f32 {
    return 0.6 * smoothstep(0.0, 0.03, uv.y - p.fog.z) * smoothstep(-0.01, 0.03, p.fog.z - p.sun.y);
}

fn cloud_texel(c: vec2i, size: vec2i) -> f32 {
    return textureLoad(cloud_tex, clamp(c, vec2i(0), size - vec2i(1)), 0).a;
}

// How much light the real clouds behind uv let through, 0 to 1, smooth between their
// samples (they are marched at half size).
fn through_clouds(uv: vec2f) -> f32 {
    let size = vec2i(textureDimensions(cloud_tex));
    let q = uv * vec2f(size) - 0.5;
    let c = vec2i(floor(q));
    let f = fract(q);
    let a = mix(cloud_texel(c, size), cloud_texel(c + vec2i(1, 0), size), f.x);
    let b = mix(cloud_texel(c + vec2i(0, 1), size), cloud_texel(c + vec2i(1, 1), size), f.x);
    return 1.0 - (1.0 - mix(a, b, f.y)) * p.fog.y;
}

fn sky_amount(uv: vec2f) -> f32 {
    return sky_at(texel(uv));
}

fn luma(c: vec3f) -> f32 {
    return dot(c, vec3f(0.299, 0.587, 0.114));
}

// The gate: 1 for bright sky, 0 for dark cloud (no gate when gate high <= gate low).
fn gate(lum: f32) -> f32 {
    if (p.mood.w <= p.look.w) {
        return 1.0;
    }
    return smoothstep(p.look.w, p.mood.w, lum);
}

// The offset from the sun in screen heights (aspect-corrected).
fn from_sun(uv: vec2f) -> vec2f {
    return (uv - p.sun.xy) * vec2f(p.size.x / p.size.y, 1.0);
}

// Cloud-like noise from nested sines, about 0 to 1.
fn cloud_noise(q: vec2f) -> f32 {
    var v = sin(q.x + 1.3 * sin(0.8 * q.y + 0.5));
    v += sin(1.7 * q.y + 1.1 * sin(1.3 * q.x + 2.0));
    v += 0.6 * sin(2.9 * (q.x + q.y) + 1.7 * sin(2.1 * q.x - 1.6 * q.y));
    v += 0.4 * sin(4.7 * (q.x - q.y) + sin(3.9 * q.y + 1.0));
    v += 0.25 * sin(7.3 * q.x + 2.0 * sin(6.1 * q.y));
    return v / 3.25 * 0.5 + 0.5;
}

// The procedural cloud layer's cover at an offset from the sun, 0 to its opacity.
fn cloud_soft(off: vec2f, soft: f32) -> f32 {
    if (real_clouds()) {
        let at = p.sun.xy + off * vec2f(p.size.y / p.size.x, 1.0);
        return 1.0 - max(through_clouds(at), sea_lit(at));
    }
    if (p.cloud.x <= 0.0) {
        return 0.0;
    }
    let q = off * p.cloud.y + vec2f(0.02, 0.006) * p.misc.x;
    let cover = p.cloud.z + 0.15 * exp(-length(off) / 0.06);
    return smoothstep(1.0 - cover - soft, 1.0 - cover + soft, cloud_noise(q)) * p.cloud.x;
}

fn cloud_at(off: vec2f) -> f32 {
    return cloud_soft(off, 0.05);
}

// What the sky lets through at uv: 0 for scenery, dark cloud and the cloud layer.
fn transmit(uv: vec2f) -> f32 {
    let c = texel(uv);
    let sky = sky_at(c);
    if (sky <= 0.0) {
        return 0.0;
    }
    if (real_clouds()) {
        return sky * through_clouds(uv);
    }
    return sky * gate(luma(textureLoad(color_tex, c, 0).rgb)) * (1.0 - cloud_at(from_sun(uv)));
}

// Spokes round the sun: sines of whole multiples of the angle, so they meet at +-pi.
fn spokes(off: vec2f) -> f32 {
    if (p.glow.w <= 0.0) {
        return 1.0;
    }
    let a = atan2(off.y, off.x);
    let s = p.misc.x;
    let n = (sin(7.0 * a + 1.7 + 0.05 * s) + sin(11.0 * a + 0.4 - 0.03 * s) + 0.7 * sin(23.0 * a + 2.1 + 0.07 * s)
        + 0.5 * sin(37.0 * a + 0.9 - 0.04 * s)) / 3.2;
    let spoke = smoothstep(-0.15, 0.75, n);
    return mix(1.0, spoke * spoke, p.glow.w);
}

fn source(uv: vec2f) -> f32 {
    let c = texel(uv);
    let sky = sky_at(c);
    if (sky <= 0.0) {
        return 0.0;
    }
    let lum = luma(textureLoad(color_tex, c, 0).rgb);
    let off = from_sun(uv);
    let r = length(off);
    var glow = 0.0;
    var bright_from = 0.45;
    if (p.glow.z > 0.0) {
        bright_from = p.mood.w;
        if (r < p.glow.x * 1.6) {
            // Thinner at the centre, so the shafts, not a blob round the sun, carry the light.
            glow = (exp(-r * r / (p.glow.x * p.glow.x * 0.25)) * spokes(off) * mix(0.3, 1.0, smoothstep(0.0, 0.15, r))
                + 0.6 * smoothstep(p.glow.z * 1.6, p.glow.z * 0.5, r));
        }
    } else {
        glow = pow(max(1.0 - r / p.glow.x, 0.0), 2.0);
    }
    if (real_clouds()) {
        // The glow through the clouds' gaps; what they catch themselves is in their colour.
        let size = vec2i(textureDimensions(cloud_tex));
        glow *= max(1.0 - (1.0 - cloud_texel(vec2i(uv * vec2f(size)), size)) * p.fog.y, sea_lit(uv));
    } else {
        glow *= gate(lum);
    }
    return sky * (glow + p.glow.y * lum * smoothstep(bright_from, 1.0, lum));
}

// How much of the sky round the sun shows (0 to 1), for the halo.
fn sun_visibility() -> f32 {
    let aspect = p.size.y / p.size.x;
    var sum = 0.0;
    for (var i = 0; i < 12; i++) {
        let a = f32(i) * 0.5235988;
        let r = select(p.glow.z * 1.2, p.glow.z * 3.0, i % 2 == 1) + 0.01;
        sum += transmit(p.sun.xy + vec2f(cos(a) * r * aspect, sin(a) * r));
    }
    return sum / 12.0;
}

)";

/* What every pixel would find the same: the sky's distance and how much of the sun shows. */
const char *const OnceShader = R"(
@group(0) @binding(5) var<storage, read_write> once: Once;

@compute @workgroup_size(1)
fn find_once() {
    band = find_band();
    once.band = band;
    once.visible = sun_visibility();
}
)";

/* The shafts' source at a part of the picture's size. */
const char *const SourceShader = R"(
@group(0) @binding(5) var<storage, read> once: Once;
@group(0) @binding(6) var source_out: texture_storage_2d<r32float, write>;

@compute @workgroup_size(8, 8)
fn find_source(@builtin(global_invocation_id) id: vec3u) {
    let size = textureDimensions(source_out);
    if (id.x >= size.x || id.y >= size.y) {
        return;
    }
    band = once.band;
    textureStore(source_out, id.xy, vec4f(source((vec2f(id.xy) + 0.5) / vec2f(size)), 0.0, 0.0, 0.0));
}
)";

/* Each place's march to the sun, at a smaller part still. */
const char *const MarchShader = R"(
@group(0) @binding(7) var source_tex: texture_2d<f32>;
@group(0) @binding(8) var sum_out: texture_storage_2d<r32float, write>;

@compute @workgroup_size(8, 8)
fn march(@builtin(global_invocation_id) id: vec3u) {
    let size = textureDimensions(sum_out);
    if (id.x >= size.x || id.y >= size.y) {
        return;
    }
    let uv = (vec2f(id.xy) + 0.5) / vec2f(size);
    if (length(from_sun(uv)) > p.cloud.w + 0.02) {
        // Past where the shafts fade out.
        textureStore(sum_out, id.xy, vec4f(0.0));
        return;
    }
    let source_size = vec2i(textureDimensions(source_tex));
    let n = i32(p.sun.w);
    let delta = (uv - p.sun.xy) * (p.proj.w / f32(n));
    let jitter = fract(52.9829189 * fract(dot(vec2f(id.xy) + 0.5, vec2f(0.06711056, 0.00583715))));
    var coord = uv - delta * jitter;
    var illum = p.look.y;
    var sum = 0.0;
    for (var i = 0; i < n; i++) {
        coord -= delta;
        let c = clamp(vec2i(coord * vec2f(source_size)), vec2i(0), source_size - vec2i(1));
        sum += textureLoad(source_tex, c, 0).r * illum;
        illum *= p.look.x;
    }
    textureStore(sum_out, id.xy, vec4f(sum, 0.0, 0.0, 0.0));
}
)";

const char *const CompositeShader = R"(
@group(0) @binding(5) var<storage, read> once: Once;
@group(0) @binding(9) var sum_tex: texture_2d<f32>;

@vertex
fn vs(@builtin(vertex_index) index: u32) -> @builtin(position) vec4f {
    var corners = array<vec2f, 3>(vec2f(-1.0, -1.0), vec2f(3.0, -1.0), vec2f(-1.0, 3.0));
    return vec4f(corners[index], 0.0, 1.0);
}

fn sum_texel(c: vec2i, size: vec2i) -> f32 {
    return textureLoad(sum_tex, clamp(c, vec2i(0), size - vec2i(1)), 0).r;
}

// The march's sum at uv, smooth between its places.
fn marched(uv: vec2f) -> f32 {
    let size = vec2i(textureDimensions(sum_tex));
    let q = uv * vec2f(size) - 0.5;
    let c = vec2i(floor(q));
    let f = fract(q);
    let a = mix(sum_texel(c, size), sum_texel(c + vec2i(1, 0), size), f.x);
    let b = mix(sum_texel(c + vec2i(0, 1), size), sum_texel(c + vec2i(1, 1), size), f.x);
    return mix(a, b, f.y);
}

@fragment
fn fs(@builtin(position) pos: vec4f) -> @location(0) vec4f {
    let uv = pos.xy / p.size.xy;
    band = once.band;
    // Clouded is a constant (make_module): the real clouds are in the picture and have drawn the sun itself, and this is no debug view. Such a
    // picture's shader has none of the rest, which a chip pays for though it never runs (docs/god-rays.md, 2026-12-30).
    let view = select(p.size.w, 0.0, Clouded);
    if (view > 7.5) {
        return vec4f(vec3f(fog_at(texel(uv))), 1.0);
    }
    // View 7: the normal pass with a red cross at the sun, to check it against the sky.
    let px = abs(pos.xy - p.sun.xy * p.size.xy);
    if (view > 6.5 && max(px.x, px.y) < 14.0 && min(px.x, px.y) < 1.5) {
        return vec4f(1.0, 0.0, 0.0, 1.0);
    }
    if (view > 4.5 && view < 5.5) {
        return vec4f(vec3f(cloud_at(from_sun(uv))), 1.0);
    }
    if (view > 3.5 && view < 4.5) {
        return vec4f(vec3f(transmit(uv)), 1.0);
    }
    if (view > 2.5 && view < 3.5) {
        let d = textureLoad(depth_tex, texel(uv), 0).r;
        let g = select(d, 1.0 - d, p.proj.z > 0.5);
        let f = view_distance(texel(uv)) / (p.proj.y / p.proj.x);
        return vec4f(fract(f * 10.0), f, select(0.0, 1.0, g >= 1.0), 1.0);
    }
    if (view > 1.5 && view < 2.5) {
        return vec4f(sky_amount(uv), 0.0, select(0.0, 1.0, length(from_sun(uv)) < 0.02), 1.0);
    }
    if (view > 0.5 && view < 1.5) {
        return vec4f(vec3f(source(uv)), 1.0);
    }

    // What adds nothing is left out: where no shafts reach, and what the look or the real clouds' own sun turns off.
    // Every pixel once looked it all up, on the Odin 3 for a millisecond or two in a storm with no shaft in sight.
    let sum = marched(uv);
    let off = from_sun(uv);
    let r = length(off);
    let sky_here = sky_amount(uv);
    // Gone by the fade distance.
    let fade = 1.0 - smoothstep(p.cloud.w * 0.4, p.cloud.w, r);
    var light = vec3f(0.0);
    if (sum * fade > 0.0) {
        // The cloud layer's gaps: whether light passes the cloud a quarter of a screen
        // height out from the sun in this pixel's direction. Every sample of the march lies
        // on that line, so this shapes the whole shaft, and shafts fan out from the gaps.
        var gap = 1.0;
        if (p.cloud.x > 0.0 || real_clouds()) {
            // Softer edges than the cloud itself, so a wide gap reads as a beam, not a wedge.
            let dir = off / max(r, 1e-6);
            gap = 1.0 - 0.9 * (0.5 * cloud_soft(dir * 0.2, 0.12) + 0.5 * cloud_soft(dir * 0.3, 0.12));
            // Mostly downward, toward the ground, as light falling from a cloud gap: the sky
            // above the sun is already bright, and shafts there wash it out.
            gap *= mix(0.25, 2.0, smoothstep(-0.3, 0.5, dir.y));
        }
        // Over the sky, and at 60% over far scenery (fogged islands, the sea below), where
        // the shafts would cross the air in front of it; little or nothing over near
        // scenery and models.
        // By its fog where aurora gives it: scenery the fog has not reached is solid, however
        // far, so a wall coming out of the haze blocks the shafts as it shows.
        var far_scenery = 0.6 * smoothstep(p.look.z * 1.5, p.look.z * 3.0, view_distance(texel(uv)));
        if (p.fog.x > 0.5) {
            far_scenery *= smoothstep(0.0, 0.6, fog_at(texel(uv)));
        }
        let over = max(max(mix(p.misc.w, 1.0, sky_here), far_scenery), 0.0);
        // White near the sun, the warm tint farther out.
        let hot = mix(vec3f(1.0), p.tint.rgb, p.misc.z * smoothstep(0.0, 0.45, r));
        light = sum * gap * p.tint.w * over * fade * hot;
    }

    var keep = 1.0;
    var cloud_light = vec3f(0.0);
    if (p.glow.z > 0.0) {
        if (!Clouded && (p.fog.w < 1.0 || p.mood.y > 0.0)) {
            let here = transmit(uv);
            let vis = once.visible;
            let cloud_here = cloud_at(off);
            // The disc where the sky shows through; the halo dimmed where cloud stands in front.
            let disc = smoothstep(p.glow.z, p.glow.z * 0.7, r) * here * 1.2 * (1.0 - 0.85 * cloud_here);
            let halo = p.mood.z * mix(0.3, 1.0, vis) * sky_here * mix(1.0, 0.3, cloud_here)
                * (exp(-r / (p.glow.z * 1.5)) * 0.8 + exp(-r / (p.glow.x * 0.3)) * 0.08);
            light += vec3f(1.0, 0.97, 0.9) * (disc + halo) * (1.0 - p.fog.w);
            // Lit edges: cloud with open sky a few pixels nearer the sun; white near it,
            // orange then red farther out. Only over the sky.
            let toward = -normalize(off + vec2f(1e-6)) * vec2f(p.size.y / p.size.x, 1.0) / p.size.y;
            let edge = max(max(transmit(uv + toward * 6.0), transmit(uv + toward * 14.0)), transmit(uv + toward * 28.0));
            let rim = max(edge - here, 0.0) * sky_here * p.mood.y * exp(-r / (p.glow.x * 0.45));
            let rim_colour = mix(mix(vec3f(1.0, 0.92, 0.75), vec3f(1.0, 0.55, 0.2), smoothstep(0.02, 0.12, r)),
                                 vec3f(0.9, 0.25, 0.1), smoothstep(0.12, 0.4, r));
            light += rim_colour * rim * 0.6;
        }
        // Gently darker away from the sun.
        keep = 1.0 - p.mood.x * p.sun.z * smoothstep(0.1, 0.9, r) * mix(0.55, 1.0, sky_here);
        // The cloud layer over the sky round the sun, as backlit cloud: grey-white,
        // brighter toward the sun, fading out with distance so it joins the game's sky.
        // Soft-edged and faint, so it reads as haze on the game's own clouds, not shapes.
        // The real clouds are drawn already.
        var veil = 0.0;
        if (!real_clouds()) {
            veil = 0.3 * cloud_soft(off, 0.3) * sky_here * p.sun.z * exp(-r / 0.3);
        }
        let cloud_colour = mix(vec3f(0.72, 0.76, 0.82), vec3f(1.0, 0.97, 0.92), exp(-r / 0.12));
        cloud_light = cloud_colour * veil;
        keep *= 1.0 - veil;
    }
    light *= p.sun.z;
    if (view > 5.5 && view < 6.5) {
        return vec4f(light * 0.5, 1.0);
    }
    // Tone map the added light; the shoulder spares what is already bright.
    let scene = textureLoad(color_tex, texel(uv), 0).rgb * keep;
    var added = (vec3f(1.0) - exp(-light)) * mix(vec3f(1.0), vec3f(1.0) - scene, p.misc.y);
    added = clamp(added + cloud_light, vec3f(0.0), vec3f(1.0));
    if (max(added.r, max(added.g, added.b)) < 0.002 && keep > 0.998) {
        discard;
    }
    return vec4f(added, 1.0 - keep);
}
)";

wgpu::ShaderModule make_module(const wgpu::Device &device, const char *body, const char *label, bool clouded = false) {
    const std::string code = std::string(clouded ? "const Clouded = true;\n" : "const Clouded = false;\n") + Common + body;
    wgpu::ShaderSourceWGSL source;
    source.code = code.c_str();
    const wgpu::ShaderModuleDescriptor descriptor{.nextInChain = &source, .label = label};
    return device.CreateShaderModule(&descriptor);
}

wgpu::BindGroupLayoutEntry texture_entry(uint32_t binding, wgpu::ShaderStage stage) {
    wgpu::BindGroupLayoutEntry entry{.binding = binding, .visibility = stage};
    entry.texture = {.sampleType = wgpu::TextureSampleType::UnfilterableFloat,
                     .viewDimension = wgpu::TextureViewDimension::e2D};
    return entry;
}

wgpu::BindGroupLayoutEntry buffer_entry(uint32_t binding, wgpu::ShaderStage stage, wgpu::BufferBindingType type,
                                        uint64_t size) {
    wgpu::BindGroupLayoutEntry entry{.binding = binding, .visibility = stage};
    entry.buffer = {.type = type, .minBindingSize = size};
    return entry;
}

wgpu::BindGroupLayoutEntry storage_entry(uint32_t binding) {
    wgpu::BindGroupLayoutEntry entry{.binding = binding, .visibility = wgpu::ShaderStage::Compute};
    entry.storageTexture = {.access = wgpu::StorageTextureAccess::WriteOnly, .format = wgpu::TextureFormat::R32Float,
                            .viewDimension = wgpu::TextureViewDimension::e2D};
    return entry;
}

/* A pass's layout: the picture's colour, depth, uniforms, normals and clouds (0 to 4), then its own. */
wgpu::BindGroupLayout make_layout(const wgpu::Device &device, wgpu::ShaderStage stage,
                                  std::initializer_list<wgpu::BindGroupLayoutEntry> own, const char *label) {
    std::vector<wgpu::BindGroupLayoutEntry> entries = {
        texture_entry(0, stage), texture_entry(1, stage),
        buffer_entry(2, stage, wgpu::BufferBindingType::Uniform, UniformSize),
        texture_entry(3, stage), texture_entry(4, stage)};
    entries.insert(entries.end(), own.begin(), own.end());
    const wgpu::BindGroupLayoutDescriptor descriptor{
        .label = label, .entryCount = entries.size(), .entries = entries.data()};
    return device.CreateBindGroupLayout(&descriptor);
}

wgpu::ComputePipeline make_compute(const wgpu::Device &device, const wgpu::BindGroupLayout &layout, const char *body,
                                   const char *entry, const char *label) {
    const wgpu::PipelineLayoutDescriptor layout_descriptor{
        .label = label, .bindGroupLayoutCount = 1, .bindGroupLayouts = &layout};
    const wgpu::ComputePipelineDescriptor descriptor{
        .label = label,
        .layout = device.CreatePipelineLayout(&layout_descriptor),
        .compute = {.module = make_module(device, body, label), .entryPoint = entry},
    };
    return device.CreateComputePipeline(&descriptor);
}

/* The layouts, the shaders and the compute pipelines (look_pipelines.hpp). */
void make_shaders(const wgpu::Device &device) {
    constexpr auto C = wgpu::ShaderStage::Compute;
    constexpr auto F = wgpu::ShaderStage::Fragment;
    using Buffer = wgpu::BufferBindingType;
    once_layout = make_layout(device, C, {buffer_entry(5, C, Buffer::Storage, OnceSize)}, "skies god rays once");
    once_pipeline = make_compute(device, once_layout, OnceShader, "find_once", "skies god rays once");
    source_layout = make_layout(device, C, {buffer_entry(5, C, Buffer::ReadOnlyStorage, OnceSize), storage_entry(6)},
                                "skies god rays source");
    source_pipeline = make_compute(device, source_layout, SourceShader, "find_source", "skies god rays source");
    march_layout = make_layout(device, C, {texture_entry(7, C), storage_entry(8)}, "skies god rays march");
    march_pipeline = make_compute(device, march_layout, MarchShader, "march", "skies god rays march");
    composite_layout = make_layout(device, F, {buffer_entry(5, F, Buffer::ReadOnlyStorage, OnceSize), texture_entry(9, F)},
                                   "skies god rays");
    composite_module = make_module(device, CompositeShader, "skies god rays");
    clouded_module = make_module(device, CompositeShader, "skies god rays, clouded", true);
}

/* What the passes share, once. Render worker. */
void make_resources(const wgpu::Device &device) {
    if (once) {
        return;
    }
    const wgpu::BufferDescriptor once_descriptor{
        .label = "skies god rays once", .usage = wgpu::BufferUsage::Storage, .size = OnceSize};
    once = device.CreateBuffer(&once_descriptor);

    const wgpu::TextureDescriptor texture_descriptor{
        .label = "skies god rays no normals",
        .usage = wgpu::TextureUsage::TextureBinding | wgpu::TextureUsage::CopyDst,
        .size = {1, 1, 1},
        .format = wgpu::TextureFormat::RGBA8Unorm,
    };
    const wgpu::Texture texture = device.CreateTexture(&texture_descriptor);
    /* No normal, nothing fogged: (1, 0, 0) with alpha 0, as aurora writes for a draw
     * without a normal and without fog. */
    const uint8_t texel[4] = {255, 128, 128, 0};
    const wgpu::TexelCopyTextureInfo destination{.texture = texture};
    const wgpu::TexelCopyBufferLayout data_layout{.bytesPerRow = 4, .rowsPerImage = 1};
    const wgpu::Extent3D extent{1, 1, 1};
    device.GetQueue().WriteTexture(&destination, texel, sizeof(texel), &data_layout, &extent);
    no_normals = texture.CreateView();
}

/* A picture's size in about `lines` lines: a whole number of its pixels to each place. */
wgpu::Extent3D part_of(uint32_t width, uint32_t height, uint32_t lines) {
    const uint32_t by = std::max(1u, (height + lines / 2) / lines);
    return {std::max(1u, width / by), std::max(1u, height / by), 1};
}
constexpr uint32_t SourceLines = 480, MarchLines = 240;

/* The source's and the march's targets for a picture's size. Render worker. */
void make_targets(const wgpu::Device &device, uint32_t width, uint32_t height) {
    if (sum_view && targets_width == width && targets_height == height) {
        return;
    }
    targets_width = width;
    targets_height = height;
    wgpu::TextureDescriptor descriptor{
        .label = "skies god rays source",
        .usage = wgpu::TextureUsage::StorageBinding | wgpu::TextureUsage::TextureBinding,
        .size = part_of(width, height, SourceLines),
        .format = wgpu::TextureFormat::R32Float,
    };
    source_view = device.CreateTexture(&descriptor).CreateView();
    descriptor.label = "skies god rays march";
    descriptor.size = part_of(width, height, MarchLines);
    sum_view = device.CreateTexture(&descriptor).CreateView();
}

/* A pass's bind group: the picture's (make_layout), then its own. */
wgpu::BindGroup make_group(const wgpu::Device &device, const wgpu::BindGroupLayout &layout, const Views &views,
                           const wgpu::Buffer &uniforms, const Rays &rays,
                           std::initializer_list<wgpu::BindGroupEntry> own) {
    const wgpu::TextureView clouds = skies_real_clouds_behind();
    std::vector<wgpu::BindGroupEntry> entries = {
        {.binding = 0, .textureView = views.color},
        {.binding = 1, .textureView = views.depth},
        {.binding = 2, .buffer = uniforms, .offset = rays.uniforms.offset, .size = UniformSize},
        {.binding = 3, .textureView = views.normal ? views.normal : no_normals},
        {.binding = 4, .textureView = clouds ? clouds : no_normals}, /* read only with a cover */
    };
    entries.insert(entries.end(), own.begin(), own.end());
    const wgpu::BindGroupDescriptor descriptor{
        .label = "skies god rays", .layout = layout, .entryCount = entries.size(), .entries = entries.data()};
    return device.CreateBindGroup(&descriptor);
}

/* The draw's pipeline for a layout (look_pipelines.hpp). */
template <bool Clouded> wgpu::RenderPipeline make_drawing(const wgpu::Device &device, const aurora::gfx::RenderTargetLayout &layout) {
    const wgpu::ShaderModule &module = Clouded ? clouded_module : composite_module;
    const wgpu::PipelineLayoutDescriptor pipeline_layout_descriptor{
        .label = "skies god rays", .bindGroupLayoutCount = 1, .bindGroupLayouts = &composite_layout};
    const wgpu::PipelineLayout pipeline_layout = device.CreatePipelineLayout(&pipeline_layout_descriptor);

    /* The light added to the scene colour, which the source alpha darkens first; the
     * scene's alpha is kept. (Screened, s + d - s d, the shafts all but vanished over the
     * world map's bright sky.) */
    static const wgpu::BlendState add_blend{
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
            targets[i].blend = &add_blend;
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
    const wgpu::RenderPipelineDescriptor descriptor{
        .label = "skies god rays",
        .layout = pipeline_layout,
        .vertex = {.module = module, .entryPoint = "vs"},
        .primitive = {.topology = wgpu::PrimitiveTopology::TriangleList},
        .depthStencil = layout.depthStencilFormat != wgpu::TextureFormat::Undefined ? &depth : nullptr,
        .multisample = {.count = layout.sampleCount},
        .fragment = &fragment,
    };
    return device.CreateRenderPipeline(&descriptor);
}

LookPipelines pipelines("god rays", skies_god_rays_enabled, make_shaders, make_drawing<false>);
void make_no_shaders(const wgpu::Device &) {}
int clouded_wanted() { return skies_god_rays_enabled() && skies_real_clouds_wanted(); }
/* The draw for a picture with the real clouds; until it is built the other draws. */
LookPipelines clouded_pipelines("god rays, clouded", clouded_wanted, make_no_shaders, make_drawing<true>);

/* The encoder task, before the picture's draw: what is found once, the source and the march. Render
 * worker. */
void run_task(const aurora::gfx::EncoderTaskContext &ctx, const wgpu::CommandEncoder &cmd, const void *payload, size_t,
              void *) {
    Rays rays;
    memcpy(&rays, payload, sizeof(rays));
    Views views;
    {
        std::lock_guard lock(slot_mutex);
        views = slot_views[rays.slot];
    }
    if (!views.color || !views.depth || !pipelines.shared_ready(ctx.device)) {
        return;
    }
    make_resources(ctx.device);
    make_targets(ctx.device, rays.width, rays.height);
    const wgpu::BindGroupEntry found{.binding = 5, .buffer = once, .size = OnceSize};
    const auto group = [&](const wgpu::BindGroupLayout &layout, std::initializer_list<wgpu::BindGroupEntry> own) {
        return make_group(ctx.device, layout, views, ctx.uniformBuffer, rays, own);
    };
    const wgpu::ComputePassDescriptor timed{
        .label = "God rays march",
        .timestampWrites = aurora::webgpu::gpu_prof::pass_writes("God rays march"), /* null unless AURORA_GPU_TIMES is set */
    };
    const wgpu::ComputePassEncoder pass = cmd.BeginComputePass(&timed);
    pass.SetPipeline(once_pipeline);
    pass.SetBindGroup(0, group(once_layout, {found}));
    pass.DispatchWorkgroups(1);
    const wgpu::Extent3D source = part_of(rays.width, rays.height, SourceLines);
    pass.SetPipeline(source_pipeline);
    pass.SetBindGroup(0, group(source_layout, {found, {.binding = 6, .textureView = source_view}}));
    pass.DispatchWorkgroups((source.width + 7) / 8, (source.height + 7) / 8);
    const wgpu::Extent3D sums = part_of(rays.width, rays.height, MarchLines);
    pass.SetPipeline(march_pipeline);
    pass.SetBindGroup(0, group(march_layout, {{.binding = 7, .textureView = source_view},
                                              {.binding = 8, .textureView = sum_view}}));
    pass.DispatchWorkgroups((sums.width + 7) / 8, (sums.height + 7) / 8);
    pass.End();
}

/* The shafts' draw, after the encoder task. Render worker. */
void draw(const aurora::gfx::DrawContext &ctx, const wgpu::RenderPassEncoder &pass, const void *payload, size_t,
          void *) {
    Rays rays;
    memcpy(&rays, payload, sizeof(rays));
    Views views;
    {
        std::lock_guard lock(slot_mutex);
        views = std::move(slot_views[rays.slot]);
        slot_views[rays.slot] = {};
    }
    if (!views.color || !views.depth || !sum_view) {
        return;
    }
    wgpu::RenderPipeline pipeline = rays.clouded != 0 ? clouded_pipelines.drawing_for(ctx.device, ctx.layout) : nullptr;
    if (!pipeline) {
        pipeline = pipelines.drawing_for(ctx.device, ctx.layout);
    }
    if (!pipeline) {
        return;
    }
    pass.SetPipeline(pipeline);
    pass.SetBindGroup(0, make_group(ctx.device, composite_layout, views, ctx.uniformBuffer, rays,
                                    {{.binding = 5, .buffer = once, .size = OnceSize},
                                     {.binding = 9, .textureView = sum_view}}));
    pass.SetViewport(0.0f, 0.0f, float(rays.width), float(rays.height), 0.0f, 1.0f);
    pass.SetScissorRect(0, 0, rays.width, rays.height);
    pass.Draw(3);
}

float smoothstep(float lo, float hi, float x) {
    const float s = std::clamp((x - lo) / (hi - lo), 0.0f, 1.0f);
    return s * s * (3.0f - 2.0f * s);
}

void normalise(float v[3]) {
    const float length = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (length > 1e-6f) {
        v[0] /= length;
        v[1] /= length;
        v[2] /= length;
    }
}

float dot(const float a[3], const float b[3]) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

/* Holds a screen position past the frame's edge at Reach from its centre; returns how
 * far out (uv from the centre) it was. */
float hold_in_reach(float &u, float &v) {
    const float du = u - 0.5f, dv = v - 0.5f;
    const float out = std::sqrt(du * du + dv * dv);
    if (out > Reach) {
        u = 0.5f + du * Reach / out;
        v = 0.5f + dv * Reach / out;
    }
    return out;
}

/*
 * Light 0 itself, through GX's perspective (w = -z) to the screen (--god-rays=light).
 * Out: the uv and the shafts' strength (0 when the light is behind the camera).
 */
float place_light(const float *m, float &u, float &v) {
    const float x = sun_pos[0], y = sun_pos[1], z = sun_pos[2];
    const float length = std::sqrt(x * x + y * y + z * z);
    if (!have_sun || length <= 0.0f || z >= 0.0f) {
        return 0.0f;
    }
    const float w = -z;
    u = 0.5f + 0.5f * (m[0] * x + m[2] * z) / w;
    v = 0.5f - 0.5f * (m[5] * y + m[6] * z) / w;
    /* The game's sun stands high (about 70 degrees in the scenes tried), so it is mostly
     * above the screen. Off screen, the shafts come from where it is, held just past the
     * edge, and weaken the farther out it is; they fade out as it nears the camera's
     * side. */
    const float out = hold_in_reach(u, v);
    const float ahead = smoothstep(0.0f, 0.2f, w / length);
    return ahead * (1.0f - 0.6f * smoothstep(0.7f, 4.0f, out));
}

/*
 * The virtual sun (--god-rays): a fixed direction in the world, `elevation` degrees
 * above the horizon at light 0's heading (turned by `azimuth` degrees), in view space
 * through the view's rotation alone: light 0's world direction and world up, both
 * rotated into view space, so nothing depends on the world's axis convention or the
 * camera's position (the ship climbing or diving does not move it). Out: the uv (held within Reach when off screen) and the strength,
 * fading as the sun leaves the camera's forward half and when far off screen.
 */
float place_virtual_sun(const float *m, float &u, float &v, float dir[3], float elevation, float azimuth) {
    if (up_axis < 0) {
        return 0.0f;
    }
    const float *r = view_rotation;
    float up[3] = {up_sign * r[up_axis], up_sign * r[3 + up_axis], up_sign * r[6 + up_axis]};
    normalise(up);
    float light[3];
    for (int i = 0; i < 3; i++) {
        light[i] = dot(&r[i * 3], light_world);
    }
    normalise(light);
    /* The light's heading: its direction flattened onto the horizon, turned about up. */
    const float rise = dot(light, up);
    float heading[3] = {light[0] - rise * up[0], light[1] - rise * up[1], light[2] - rise * up[2]};
    if (heading[0] * heading[0] + heading[1] * heading[1] + heading[2] * heading[2] < 1e-6f) {
        /* A light straight overhead (the Dark Rift's, at world (0, 1048576, 0)) has no
         * heading: take the next world axis after up's instead. */
        const int axis = (up_axis + 1) % 3;
        for (int i = 0; i < 3; i++) {
            heading[i] = r[i * 3 + axis];
        }
        const float rise2 = dot(heading, up);
        for (int i = 0; i < 3; i++) {
            heading[i] -= rise2 * up[i];
        }
        if (heading[0] * heading[0] + heading[1] * heading[1] + heading[2] * heading[2] < 1e-6f) {
            return 0.0f;
        }
    }
    normalise(heading);
    const float side[3] = {up[1] * heading[2] - up[2] * heading[1], up[2] * heading[0] - up[0] * heading[2],
                           up[0] * heading[1] - up[1] * heading[0]};
    const float ca = std::cos(azimuth * Degree), sa = std::sin(azimuth * Degree);
    const float ce = std::cos(elevation * Degree), se = std::sin(elevation * Degree);
    for (int i = 0; i < 3; i++) {
        dir[i] = ce * (ca * heading[i] + sa * side[i]) + se * up[i];
    }
    if (dir[2] >= -0.02f) {
        return 0.0f;
    }
    const float w = -dir[2];
    u = 0.5f + 0.5f * (m[0] * dir[0] + m[2] * dir[2]) / w;
    v = 0.5f - 0.5f * (m[5] * dir[1] + m[6] * dir[2]) / w;
    const float out = hold_in_reach(u, v);
    return smoothstep(0.02f, 0.3f, w) * (1.0f - 0.7f * smoothstep(0.7f, 2.5f, out));
}

/* Where the horizon crosses the screen under or over the sun: its uv y at the sun's u, through the
 * view's rotation and the projection. Off the bottom while the view stands on its side. */
float horizon_v(const float *m, float u) {
    if (up_axis < 0 || m[0] == 0.0f) {
        return 2.0f;
    }
    const float *r = view_rotation;
    float up[3] = {up_sign * r[up_axis], up_sign * r[3 + up_axis], up_sign * r[6 + up_axis]};
    normalise(up);
    if (up[1] < 0.2f) {
        return 2.0f;
    }
    const float x = (2.0f * u - 1.0f + m[2]) / m[0];
    const float y = (up[2] - up[0] * x) / up[1];
    return 0.5f - 0.5f * (m[5] * y - m[6]);
}

/*
 * submit (port; from skies_god_rays_scene and rays_again).
 * In: the pass's uniforms but for the target's size.
 * Out: none.
 * Side effects: snapshots aurora's colour, depth and (with the `fog` tunable) normal
 *   targets and queues the encoder task (what is found once, the source and the march) and the
 *   full-screen draw that adds the shafts over them. Game thread.
 */
void submit(const float *uniforms) {
    aurora::gfx::ResolvedTargets snapshot;
    /* The normals carry each pixel's fog; the first frame that asks has none (aurora
     * turns its normal target on for the next). */
    const bool normals = uniforms[UniformSize / 4 - 4] > 0.5f;
    if (!aurora::gfx::resolve_pass({.color = true, .depth = true, .normal = normals}, snapshot) || !snapshot.color ||
        !snapshot.depth) {
        return;
    }
    if (task_type == aurora::gfx::InvalidEncoderTask) {
        task_type = aurora::gfx::register_encoder_task_type({.label = "skies god rays", .callback = run_task});
        draw_type = aurora::gfx::register_draw_type({.label = "skies god rays", .draw = draw, .colorOnly = true});
    }
    float params[UniformSize / 4];
    memcpy(params, uniforms, sizeof(params));
    params[16] = float(snapshot.width);
    params[17] = float(snapshot.height);
    params[37] = skies_real_clouds_cover();
    params[39] = params[37] > 0.0f && skies_real_clouds_draw_sun() ? 1.0f : 0.0f;
    Rays rays{
        .uniforms = aurora::gfx::push_uniform(reinterpret_cast<const uint8_t *>(params), sizeof(params)),
        .width = snapshot.width,
        .height = snapshot.height,
        /* No debug view (size.w), the clouds there (fog.y), the sun theirs (fog.w) and no lit edges of the shafts' own (mood.y). */
        .clouded = params[19] < 0.5f && params[37] > 0.0f && params[39] >= 1.0f && params[25] <= 0.0f ? 1u : 0u,
    };
    {
        std::lock_guard lock(slot_mutex);
        rays.slot = next_slot++ % Slots;
        slot_views[rays.slot] = {snapshot.color, snapshot.depth, snapshot.normal};
    }
    aurora::gfx::push_encoder_task(task_type, &rays, sizeof(rays));
    aurora::gfx::push_custom_draw(draw_type, &rays, sizeof(rays));
}

/* What a tick's mark keeps for its replays: the pass's uniforms, and what the sun is placed
 * from, for a picture with another camera or at another hour. */
struct Kept {
    float params[UniformSize / 4];
    float projection[6]; /* the projection's entries 0, 5, 2, 6, 10 and 11 */
    float strength;      /* the sun's before the daylight and the ease */
    float daylight;
    float sun[3];      /* sun_pos */
    float rotation[9]; /* view_rotation */
    float elevation;   /* the virtual sun's */
};

/* place_sun: where the shafts come from and how strong, by the preset's kind of sun. */
float place_sun(const float *m, float &u, float &v, float dir[3], float elevation) {
    return virtual_sun ? place_virtual_sun(m, u, v, dir, elevation, t.azimuth) : place_light(m, u, v);
}

/* The clock's sun: `height` on its arc (skies_day_night_sun) and the daylight. */
struct ClockSun {
    float height, daylight;
};

/* The virtual sun's elevation by the clock: from `low` on the horizon to `noon`, and on down behind
 * the horizon as the daylight goes. */
float clock_elevation(const Tunables &by, const ClockSun &sun) {
    return by.low + (by.noon - by.low) * sun.height - 10.0f * (1.0f - sun.daylight);
}

/* The same for the light on the clouds, which at night comes from the moon: high, not from under
 * the horizon. */
float clock_cloud_elevation(const Tunables &by, const ClockSun &sun) {
    const float moon = 25.0f;
    return moon + (std::max(clock_elevation(by, sun), 2.0f) - moon) * sun.daylight;
}

/* How near the horizon it is: 1 on it, falling fast as it climbs; 0 at night. */
float sun_low(const ClockSun &sun) {
    const float down = 1.0f - sun.height;
    return down * down * down * sun.daylight;
}

/* How much of the sun itself there is: all of it by day, none by night. */
float sun_shown(const ClockSun &sun) {
    const float u = std::min(sun.daylight / 0.35f, 1.0f);
    return u * u * (3.0f - 2.0f * u);
}

/* The tick's sun by the clock; false with none. */
bool tick_sun(ClockSun &sun) {
    sun.daylight = skies_day_night_daylight();
    return virtual_sun && skies_day_night_sun(&sun.height);
}

/* The shafts' colour (uniforms 4 to 6) and how far they go to it from white (30): the light's hue at a
 * fixed brightness, warmed toward sunlight; the virtual sun's further, toward a late-afternoon gold,
 * and by the clock to orange with the sun low. */
void colour_shafts(float *params, const float light[3], float low) {
    const float peak = std::max({light[0], light[1], light[2], 0.05f});
    const float warm[3] = {1.0f, 0.93f, 0.78f};
    const float gold[3] = {1.0f, 0.78f, 0.5f};
    const float sunset[3] = {1.0f, 0.5f, 0.2f};
    for (int i = 0; i < 3; i++) {
        params[4 + i] = virtual_sun ? 0.25f * light[i] / peak + 0.75f * (gold[i] + (sunset[i] - gold[i]) * low)
                                    : 0.5f * warm[i] + 0.5f * light[i] / peak;
    }
    params[30] = virtual_sun ? t.warmth + (std::max(t.warmth, 0.85f) - t.warmth) * low : 0.0f;
}

/*
 * rays_again (port; an aurora_replay_mark callback, game thread, inside aurora_replay_draw).
 * Game: none; the shafts of a picture replayed from a tick (--fps, photo mode).
 * In: the tick's Kept.
 * Out: none.
 * Side effects: draws the tick's shafts over the replay's own scene, skipped in an offscreen
 *   pass. Under a camera of the picture's own (photo mode) the sun is placed again by that camera
 *   and its lens, and at photo mode's hour the sun stands where that hour's does, in its colour and
 *   daylight.
 * Confirmed: the tick's shafts between ticks (docs/god-rays.md); the picture's camera and hour not
 *   yet run.
 */
void rays_again(const void *data, size_t size) {
    Kept kept;
    if (size != sizeof(kept) || aurora::gfx::is_offscreen()) {
        return;
    }
    memcpy(&kept, data, sizeof(kept));
    float *params = kept.params;
    const float *entries = kept.projection;
    float projection[16] = {entries[0], 0.0f, entries[2], 0.0f, 0.0f, entries[1], entries[3], 0.0f,
                            0.0f, 0.0f, entries[4], entries[5], 0.0f, 0.0f, -1.0f, 0.0f};
    aurora_replay_picture(nullptr, projection);
    if (projection[10] != entries[4] && projection[10] != 0.0f && entries[5] != 0.0f) {
        /* The far plane moved out: how depth reads, and the distances that go by the far plane. */
        const float further = (projection[11] / projection[10]) / (entries[5] / entries[4]);
        params[8] = projection[10];
        params[9] = projection[11];
        params[14] *= further;
        params[18] *= further;
    }
    const float hour_daylight = skies_day_night_photo_daylight();
    const float daylight = hour_daylight >= 0.0f ? hour_daylight : kept.daylight;
    float move[12];
    const bool moved = aurora_replay_picture_move(move);
    float toward[3], light[3];
    ClockSun hour = {0.0f, daylight};
    const bool hour_sun = virtual_sun && skies_day_night_photo_sun(toward, light, &hour.height);
    if (moved || hour_sun || projection[0] != entries[0]) {
        float now_sun[3], now_rotation[9], now_light[3], dir[3];
        memcpy(now_light, light_world, sizeof(now_light));
        if (hour_sun) {
            memcpy(light_world, toward, sizeof(light_world));
            colour_shafts(params, light, sun_low(hour));
        }
        memcpy(now_sun, sun_pos, sizeof(now_sun));
        memcpy(now_rotation, view_rotation, sizeof(now_rotation));
        memcpy(sun_pos, kept.sun, sizeof(sun_pos));
        memcpy(view_rotation, kept.rotation, sizeof(view_rotation));
        for (int row = 0; moved && row < 3; row++) {
            const float *by = &move[row * 4];
            sun_pos[row] = dot(by, kept.sun) + by[3];
            for (int column = 0; column < 3; column++) {
                view_rotation[row * 3 + column] = by[0] * kept.rotation[column] + by[1] * kept.rotation[3 + column] +
                                                  by[2] * kept.rotation[6 + column];
            }
        }
        params[2] = place_sun(projection, params[0], params[1], dir,
                              hour_sun ? clock_elevation(t, hour) : kept.elevation) *
                    daylight;
        params[38] = horizon_v(projection, params[0]);
        memcpy(light_world, now_light, sizeof(light_world));
        memcpy(sun_pos, now_sun, sizeof(sun_pos));
        memcpy(view_rotation, now_rotation, sizeof(view_rotation));
    } else if (hour_daylight >= 0.0f) {
        params[2] = kept.strength * daylight;
    }
    if (params[2] > 0.0f) {
        submit(params);
    }
}

} // namespace

/*
 * Turns the god rays on (--god-rays[=sun|storm|light]); mode is null for the default,
 * sun. Returns 0, having logged why, for an unknown mode.
 */
extern "C" int skies_god_rays_configure(const char *mode) {
    if (mode == nullptr || strcmp(mode, "sun") == 0) {
        t = SunPreset;
        virtual_sun = true;
    } else if (strcmp(mode, "storm") == 0) {
        t = StormPreset;
        virtual_sun = true;
    } else if (strcmp(mode, "light") == 0) {
        t = LightPreset;
        virtual_sun = false;
    } else {
        skies_log(SKIES_LOG_ERROR, MODULE, "--god-rays=%s: expected sun, storm or light", mode);
        return 0;
    }
    enabled = true;
    if (const char *view = getenv("SKIES_GOD_RAYS_DEBUG")) {
        debug_view = float(atoi(view));
    }
    if (const char *tune = getenv("SKIES_GOD_RAYS")) {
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
                skies_log(SKIES_LOG_WARNING, MODULE, "SKIES_GOD_RAYS: ignoring %s", item.c_str());
            }
        }
    }
    t.samples = std::clamp(t.samples, 8.0f, 256.0f);
    skies_log(SKIES_LOG_INFO, MODULE,
              "god rays on (%s): exposure %.2f, decay %.3f, weight %.3f, samples %.0f, streaks %.2f, darken %.2f, "
              "rim %.2f",
              mode ? mode : "sun", t.exposure, t.decay, t.weight, t.samples, t.streaks, t.darken, t.rim);
    return 1;
}

extern "C" void skies_god_rays_off(void) {
    enabled = false;
}

extern "C" int skies_god_rays_enabled(void) {
    return enabled;
}

/*
 * skies_world_sun (port; from fld_lightch_task, once a tick on the world map).
 * Game: blends its seven regions' lights by the ship's distance to each. They stand near overhead and their
 *   sideways parts partly cancel, so the heading of the blend swings as the ship sails.
 * In: the sum of the seven directions as they are in memory (by the clock's hour, with --day-night), which does
 *   not depend on where the ship is.
 * Out: none.
 * Side effects: sets the way to the virtual sun for this scene, which update_sun takes for light 0's. Light 0 itself, which
 *   the game's models are lit by, is as it was.
 * Confirmed: along Glacia's ice (ticks 2940 to 3100, 1ee2625c, Mac, 2026-12-27) light 0 stood 1.5 degrees off
 *   overhead and its heading went round by 55 degrees: a white cloud wall was grey within four seconds, as if it went
 *   out. With the heading held it stayed white. This function has not been run in the game yet.
 */
extern "C" void skies_world_sun(float x, float y, float z) {
    int32_t route;
    memcpy(&route, party_route + 4, sizeof(route));
    if (x * x + y * y + z * z < 1e-6f) {
        return;
    }
    world_sun[0] = -x;
    world_sun[1] = -y;
    world_sun[2] = -z;
    world_sun_scene = route * 2 + (main_mode == 7 ? 1 : 0);
}

/*
 * update_sun (port; from skies_god_rays_scene and skies_sky_frame).
 * Game: the sun and the view the shafts and the real clouds (src/features/graphics/real_clouds.cpp)
 *   are placed from, once a frame, for whichever of them draws first. Game thread.
 * In: the frame's loads of light 0 (candidates, from fn_8024F838).
 * Out: none.
 * Side effects: sets sun_pos, sun_colour, light_world, and view_rotation and view_matrix
 *   from the scene's copy of the light: the candidate loaded most often under the view's own
 *   rotation (the matrix stack's base), else, with none, the most frequent; latches world
 *   up; clears the candidates.
 * Confirmed: session 23's replay at dusk (ticks 21700-21850, --god-rays --real-clouds
 *   --day-night, SKIES_GOD_RAYS_SUN_TRACE): beside the scene's copy of the light (13 to 26
 *   loads a frame) came copies turned 180 degrees about up as Ixa'taka's islands filled the
 *   frame (1 to 65 loads), and the most frequent alone switched between them 9 times from
 *   21721 to 21773, then stayed on the turned one: the sun leapt from ahead (strength 0.94
 *   to 1.00) to behind the camera (0) and back, and the real clouds were drawn from the
 *   turned view. The ship's track (--trace-pos) heads where the scene's copy looks. Chosen
 *   by the view's rotation, every frame took the scene's copy, the sun's spot ran smoothly
 *   and the strength changed by at most 0.058 a tick; the Yafutoma gate and Crescent Isle
 *   stills are identical to the pixel.
 */
static void update_sun(void) {
    static unsigned updated = ~0u;
    if (updated == skies_vi_frames()) {
        return;
    }
    updated = skies_vi_frames();
    if (candidate_count > 0) {
        /* The scene's copy: the one loaded under the view's own rotation (the matrix stack's
         * base), most often; else, with none, the most frequent. Not the most frequent
         * alone: Ixa'taka's islands are drawn under the view turned 180 degrees about up,
         * and where they fill the frame their copy outnumbers the scene's, so the sun
         * jumped behind the camera and back from tick to tick (session 23, 21720-21775). */
        const Candidate *best = &candidates[0];
        for (unsigned i = 1; i < candidate_count; i++) {
            const Candidate &c = candidates[i];
            if (c.view_count > best->view_count || (c.view_count == best->view_count && c.count > best->count)) {
                best = &c;
            }
        }
        memcpy(sun_pos, best->pos, sizeof(sun_pos));
        memcpy(sun_colour, best->colour, sizeof(sun_colour));
        /* The view's rotation: the scene's copy's, when a load matched it (else last
         * frame's stands). */
        if (best->matched) {
            memcpy(view_rotation, best->rotation, sizeof(view_rotation));
            memcpy(view_matrix, best->matrix, sizeof(view_matrix));
            stale_frames = 0;
        } else {
            stale_frames++;
        }
        memcpy(light_world, best->world, sizeof(light_world));
        /* World up: the world axis the view takes most nearly to its up (the rotation's
         * column with the largest y). The first sighting latches it; after that a new
         * axis must hold for UpHoldFrames frames of a near-level view (its up within
         * about 25 degrees of the axis) to replace it. The first frame of a field can load
         * the light under a passing matrix (the Dark Rift's first frame takes world -z to
         * view up, every later frame +y), and a steep camera is ambiguous. So is one that looks
         * straight up or down: its up lies along a horizontal axis and passes for level. Within a
         * scene whose up is known, a view along that up is therefore no sign of another (the
         * opening's mast, frame 7320: the clouds stood on their side until 30 level frames after
         * the cut; Mac, 2026-12-25). */
        int32_t route;
        memcpy(&route, party_route + 4, sizeof(route));
        const int scene = route * 2 + (main_mode == 7 ? 1 : 0);
        if (scene != up_scene) {
            up_scene = scene;
            up_known_in = -1;
            up_seen_frames = 0;
        }
        if (scene == OpeningRoute * 2) {
            up_axis = 1;
            up_sign = 1.0f;
            pending_up_frames = 0;
        } else if (best->matched) {
            int axis = 0;
            for (int k = 1; k < 3; k++) {
                if (std::fabs(best->rotation[3 + k]) > std::fabs(best->rotation[3 + axis])) {
                    axis = k;
                }
            }
            const float sign = best->rotation[3 + axis] < 0.0f ? -1.0f : 1.0f;
            const bool level = std::fabs(best->rotation[3 + axis]) >= 0.9f;
            const bool same = up_axis == axis && up_sign == sign;
            const bool along_up = up_known_in == scene && std::fabs(best->rotation[6 + up_axis]) >= 0.7f;
            if (same && level && ++up_seen_frames >= UpHoldFrames) {
                up_known_in = scene;
            }
            if (same || !level || along_up) {
                pending_up_frames = 0;
            } else if (up_axis < 0 || ++pending_up_frames >= UpHoldFrames) {
                up_axis = axis;
                up_sign = sign;
                pending_up_frames = 0;
                up_seen_frames = 0;
                skies_log(SKIES_LOG_DEBUG, MODULE, "frame %u: world up %c%c (light 0 world (%.0f, %.0f, %.0f))",
                          skies_vi_frames(), up_sign < 0.0f ? '-' : '+', "xyz"[axis], best->world[0], best->world[1],
                          best->world[2]);
            }
        }
        if (scene == world_sun_scene) {
            memcpy(light_world, world_sun, sizeof(light_world));
        }
        have_sun = true;
    }
    /* SKIES_GOD_RAYS_SUN_TRACE=1 logs every frame's candidates and the sun it placed. */
    static const bool sun_trace = getenv("SKIES_GOD_RAYS_SUN_TRACE") != nullptr;
    if (sun_trace) {
        for (unsigned i = 0; i < candidate_count; i++) {
            const Candidate &c = candidates[i];
            skies_log(SKIES_LOG_INFO, MODULE,
                      "trace %u: candidate %u x%u (as view x%u)%s view (%.0f, %.0f, %.0f) world (%.0f, %.0f, %.0f) rows (%.2f %.2f %.2f | "
                      "%.2f %.2f %.2f | %.2f %.2f %.2f)",
                      skies_vi_frames(), i, c.count, c.view_count, c.matched ? " matched" : "", c.pos[0], c.pos[1], c.pos[2], c.world[0], c.world[1], c.world[2],
                      c.rotation[0], c.rotation[1], c.rotation[2], c.rotation[3], c.rotation[4], c.rotation[5],
                      c.rotation[6], c.rotation[7], c.rotation[8]);
        }
    }
    candidate_count = 0;
}

/*
 * skies_god_rays_scene (port; from the post pass, src/features/graphics/cel_shade.cpp, at the
 *   frame's switch to 2D).
 * Game: draws the shafts over the 3D scene drawn so far. Game thread.
 * In: the frame's last perspective projection (row-major Mtx44).
 * Out: none.
 * Side effects: places the sun (update_sun), eases the strength the shafts are drawn at
 *   toward the sun's by at most 1/EaseFrames a frame (shown_strength; they fade out from
 *   the sun's last spot), marks the pass for the pictures replayed from the tick (--fps, photo
 *   mode; in photo mode's tick also with no sun in view, since its camera may find it) and
 *   queues it.
 * Confirmed: session 23 at dusk (ticks 21700-21850, --fps 60, every picture): with the
 *   view chosen by update_sun the strength runs smoothly; the ease keeps a jump in what it
 *   is made from (a camera cut) to a half-second fade.
 */
extern "C" void skies_god_rays_scene(const float *m) {
    update_sun();
    float u = 0.5f, v = 0.0f;
    float dir[3] = {0.0f, 0.0f, 0.0f};
    /* With --day-night the shafts go with the sun: low and orange at dawn and dusk, none at
     * night (the development notes, step 3). */
    ClockSun clock;
    const bool clocked = tick_sun(clock);
    const float elevation = clocked ? clock_elevation(t, clock) : t.elevation;
    const float placed = place_sun(m, u, v, dir, elevation);
    /* Under a storm (--weather) the sun is behind the cloud. */
    const float daylight = clock.daylight * (1.0f - 0.92f * skies_weather_storm());
    const float target = placed * daylight;
    /* Eased: the strength moves toward the sun's by at most 1/EaseFrames a frame, so the
     * shafts fade in and out over half a second rather than pop when something the sun's
     * strength is made from jumps (a camera cut). After a gap of EaseFrames or more
     * (a battle, a menu) they start at the sun's. While they fade out with no sun placed,
     * they come from where it was last. */
    const unsigned frame = skies_vi_frames();
    const float step = std::min(float(frame - shown_frame), EaseFrames) / EaseFrames;
    shown_frame = frame;
    shown_strength = std::clamp(target, shown_strength - step, shown_strength + step);
    if (target > 0.0f) {
        shown_uv[0] = u;
        shown_uv[1] = v;
    } else {
        u = shown_uv[0];
        v = shown_uv[1];
    }
    const float strength = shown_strength;
    static const bool sun_trace = getenv("SKIES_GOD_RAYS_SUN_TRACE") != nullptr;
    if (sun_trace) {
        skies_log(SKIES_LOG_INFO, MODULE,
                  "trace %u: up %c%c sun view (%.3f, %.3f, %.3f) -> uv (%.3f, %.3f) strength %.3f (sun's %.3f)",
                  skies_vi_frames(), up_sign < 0.0f ? '-' : '+', up_axis >= 0 ? "xyz"[up_axis] : '?', dir[0], dir[1],
                  dir[2], u, v, strength, target);
    }
    if (skies_vi_frames() / 60 != logged_frame) {
        logged_frame = skies_vi_frames() / 60;
        skies_log(SKIES_LOG_DEBUG, MODULE,
                  "frame %u: sun %s view (%.0f, %.0f, %.0f) world (%.0f, %.0f, %.0f) view up (%.2f, %.2f, %.2f) colour "
                  "(%.2f, %.2f, %.2f) -> uv (%.2f, %.2f) strength %.2f, far %.0f",
                  skies_vi_frames(), have_sun ? "light 0" : "none", sun_pos[0], sun_pos[1], sun_pos[2],
                  light_world[0], light_world[1], light_world[2], view_rotation[1], view_rotation[4],
                  view_rotation[7], sun_colour[0], sun_colour[1], sun_colour[2], u, v, strength,
                  m[10] != 0.0f ? m[11] / m[10] : 0.0f);
    }
    if (strength <= 0.0f && !skies_photo_show_everything) {
        return;
    }
    const float far = m[10] != 0.0f ? m[11] / m[10] : 10000.0f;
    /* The target's size (16, 17) and the clouds' cover (37) are filled in by submit, the colour (4 to 6,
     * 30) by colour_shafts. */
    float params[UniformSize / 4] = {
        u, v, strength, t.samples,
        0.0f, 0.0f, 0.0f, t.exposure,
        m[10], m[11], aurora::gfx::uses_reversed_z() ? 1.0f : 0.0f, t.density,
        t.decay, t.weight, far * t.sky_near, t.gate_lo,
        0.0f, 0.0f, far * t.sky_cap, debug_view,
        t.glow, t.bright, t.core, t.streaks,
        t.darken, t.rim, t.halo, t.gate_hi,
        float(skies_vi_frames()) / 60.0f, t.shoulder, 0.0f, t.near,
        t.clouds, t.cloud_scale, t.cover, t.fade,
        t.fog > 0.5f ? 1.0f : 0.0f, 0.0f, 0.0f, 0.0f,
    };
    params[38] = horizon_v(m, u);
    colour_shafts(params, sun_colour, clocked ? sun_low(clock) : 0.0f);
    Kept kept{.projection = {m[0], m[5], m[2], m[6], m[10], m[11]}, .strength = placed, .daylight = daylight,
              .elevation = elevation};
    memcpy(kept.params, params, sizeof(kept.params));
    memcpy(kept.sun, sun_pos, sizeof(kept.sun));
    memcpy(kept.rotation, view_rotation, sizeof(kept.rotation));
    static_assert(sizeof(kept) <= 256, "aurora_replay_mark copies at most 256 bytes");
    skies_gx_end();
    aurora_replay_mark(rays_again, &kept, sizeof(kept));
    if (strength > 0.0f) {
        submit(params);
    }
}

/*
 * skies_god_rays_light_transformed (port; called by light_bank1_to_view_space,
 * src/engine/render/light.c).
 * Game: light_bank1_to_view_space has just transformed light 0 of the scene's light table.
 * In: the matrix it used (3x4, row-major), the light's world position and the view
 *   position it wrote (three floats each).
 * Out: none.
 * Side effects: with --god-rays or --real-clouds, keeps them among the recent transforms,
 *   with whether the matrix turned as the view (the matrix stack's base) does, for
 *   GXLoadLightObjImm's adapter to match a load to its matrix. Game thread.
 * Confirmed: as the adapter.
 */
extern "C" void skies_god_rays_light_transformed(const void *matrix, const void *world, const void *view) {
    if (!tracking()) {
        return;
    }
    const auto *m = static_cast<const float(*)[4]>(matrix);
    Transform &transform = transforms[next_transform++ % Transforms];
    memcpy(transform.view, view, sizeof(transform.view));
    memcpy(transform.matrix, matrix, sizeof(transform.matrix));
    memcpy(transform.world, world, sizeof(transform.world));
    memcpy(last_world, world, sizeof(last_world));
    for (int row = 0; row < 3; row++) {
        for (int column = 0; column < 3; column++) {
            transform.rotation[row * 3 + column] = m[row][column];
        }
        normalise(&transform.rotation[row * 3]);
    }
    /* Whether the model was drawn unturned, under the view's own rotation: the base of the
     * matrix stack, which camera_reset_view_from_eye resets to the view each frame. */
    transform.as_view = false;
    if (const auto *base = static_cast<const float(*)[4]>(matrix_stack_base)) {
        float agree = 0.0f;
        for (int row = 0; row < 3; row++) {
            float axis[3] = {base[row][0], base[row][1], base[row][2]};
            normalise(axis);
            agree += dot(axis, &transform.rotation[row * 3]);
        }
        transform.as_view = agree > 2.997f;
    }
    if (skies_scene_live != 0) {
        kept_transform(transform.view) = transform;
    }
}

/*
 * GXLoadLightObjImm (bridge adapter, config/bridge.json).
 * Game: chunk_gpu_load_material_bank1 and chunk_gpu_load_material_bank2 load the scene's light table (light_bank1) into
 *   the eight hardware lights when it changed; the battle effects' light pair
 *   (chunk_gpu_load_material_simple_light1).
 * In: an initialised light object; the light's mask bit (GX_LIGHT0..7).
 * Out: none.
 * Side effects: loads the light into aurora. With --god-rays, counts the view-space
 *   position and colour of each load of the scene table's light 0 (the object at
 *   light_bank1_objects), with the rotation of the matrix light_bank1_to_view_space transformed it by (matched
 *   by the exact view position among its recent transforms) and the light's world
 *   position (that transform's, else the last one's), and how many of its loads came
 *   under the view's own rotation; update_sun takes the scene's copy from them.
 * Confirmed: read from chunk_gpu_load_material_bank1's decomp source and
 *   light_bank1_to_view_space (the position, transformed by the matrix stack's top).
 *   SKIES_GOD_RAYS_TRACE=<frame> logs each load with its callers: on the world map
 *   (Endymion's "Mid Ocean" save, frame 2600) ten loads by chunk_cpu_walk_tree_without_motion and the field
 *   draws shared one position and the Little Jack's eight each another; the model
 *   walkers (chunk_cpu_walk_strips_effect, chunk_cpu_walk_strips_plain) load their own light objects.
 */
extern "C" void fn_8024F838(GXLightObj *light, GXLightID id) {
    skies_gx_end();
    if (tracking() && id == GX_LIGHT0 && light == &light_bank1_objects[0]) {
        const auto *mirror = reinterpret_cast<const AuroraLight *>(light);
        /* The matrix light_bank1_to_view_space transformed this position with, if it is recent. */
        const float *rotation = nullptr;
        const float *matrix = nullptr;
        const float *source = last_world;
        bool as_view = false;
        const auto take = [&](const Transform &transform) {
            if (transform.view[0] == mirror->px && transform.view[1] == mirror->py && transform.view[2] == mirror->pz) {
                rotation = transform.rotation;
                matrix = transform.matrix;
                source = transform.world;
                as_view = transform.as_view;
            }
        };
        for (const Transform &transform : transforms) {
            take(transform);
        }
        if (rotation == nullptr) {
            const float view[3] = {mirror->px, mirror->py, mirror->pz};
            take(kept_transform(view)); /* a zero one matches only a light at the camera itself */
        }
        float world[3];
        memcpy(world, source, sizeof(world));
        const float view_up[3] = {rotation ? rotation[1] : 0.0f, rotation ? rotation[4] : 0.0f,
                                  rotation ? rotation[7] : 0.0f};
#if defined(SKIES_HAVE_BACKTRACE)
        static const char *trace = getenv("SKIES_GOD_RAYS_TRACE");
        if (trace != nullptr && skies_vi_frames() == unsigned(atoi(trace))) {
            void *frames[6];
            const int depth = backtrace(frames, 6);
            std::string chain;
            for (int i = 1; i < depth; i++) {
                Dl_info info{};
                dladdr(frames[i], &info);
                chain += " < ";
                chain += info.dli_sname ? info.dli_sname : "?";
            }
            skies_log(SKIES_LOG_INFO, MODULE, "light 0: (%.0f, %.0f, %.0f) colour (%u, %u, %u) world (%.0f, %.0f, %.0f) view up (%.2f, %.2f, %.2f)%s",
                      mirror->px, mirror->py, mirror->pz, mirror->color.r, mirror->color.g, mirror->color.b, world[0],
                      world[1], world[2], view_up[0], view_up[1], view_up[2], chain.c_str());
        }
#else
        (void)view_up;
#endif
        const float pos[3] = {mirror->px, mirror->py, mirror->pz};
        unsigned i = 0;
        while (i < candidate_count && std::fabs(candidates[i].pos[0] - pos[0]) + std::fabs(candidates[i].pos[1] - pos[1]) +
                                              std::fabs(candidates[i].pos[2] - pos[2]) > 1000.0f) {
            i++;
        }
        if (i == candidate_count && candidate_count < MaxCandidates) {
            candidates[candidate_count++] = {{pos[0], pos[1], pos[2]},
                                             {mirror->color.r / 255.0f, mirror->color.g / 255.0f,
                                              mirror->color.b / 255.0f},
                                             {},
                                             {},
                                             {world[0], world[1], world[2]},
                                             0,
                                             0,
                                             false};
        }
        if (i < candidate_count) {
            candidates[i].count++;
            if (as_view && rotation != nullptr) {
                /* Take the view's own copy's rotation over a turned model's that came first. */
                if (candidates[i].view_count++ == 0) {
                    candidates[i].matched = false;
                }
            }
            if (!candidates[i].matched && rotation != nullptr && (as_view || candidates[i].view_count == 0)) {
                memcpy(candidates[i].rotation, rotation, sizeof(candidates[i].rotation));
                memcpy(candidates[i].matrix, matrix, sizeof(candidates[i].matrix));
                candidates[i].matched = true;
            }
        }
    }
    GXLoadLightObjImm(light, id);
}

/*
 * The view and the sun for --real-clouds (src/features/graphics/real_clouds.cpp): the view matrix
 * light 0 was last matched to, world up, and the virtual sun's view-space direction (the
 * god rays' elevation and azimuth when they are on, else the sun preset's), so the
 * clouds are lit from where the shafts come from. Returns 0 until the scene's light and
 * view have been seen. Game thread, at the post pass.
 */
extern "C" int skies_sky_frame(SkiesSkyFrame *out) {
    update_sun();
    if (up_axis < 0 || !have_sun) {
        return 0;
    }
    memcpy(out->view, view_matrix, sizeof(out->view));
    out->up_axis = up_axis;
    out->up_sign = up_sign;
    const float identity[16] = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
                                0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};
    float u, v;
    const Tunables &by = enabled && virtual_sun ? t : SunPreset;
    ClockSun clock = {0.0f, skies_day_night_daylight()};
    const bool clocked = skies_day_night_sun(&clock.height);
    out->sun_low = clocked ? sun_low(clock) : 0.0f;
    out->sun_dir[0] = out->sun_dir[1] = out->sun_dir[2] = 0.0f;
    /* The direction is set whenever the light has a heading, even behind the camera. */
    place_virtual_sun(identity, u, v, out->sun_dir, clocked ? clock_cloud_elevation(by, clock) : by.elevation,
                      by.azimuth);
    if (dot(out->sun_dir, out->sun_dir) < 0.5f) {
        return 0;
    }
    place_virtual_sun(identity, u, v, out->disc_dir, clocked ? clock_elevation(by, clock) : by.elevation, by.azimuth);
    out->disc = clocked ? sun_shown(clock) : 1.0f;
    memcpy(out->sun_colour, sun_colour, sizeof(out->sun_colour));
    return 1;
}

/*
 * skies_sky_photo_sun (port; from the real clouds' look_from_picture).
 * Game: none; the sun of a picture at photo mode's hour, as skies_sky_frame gives the tick's.
 * In: the world's up (a unit axis).
 * Out: the way to the sun in the world, its light's colour and how near the horizon it is, and the way to
 *   the sun itself with how much of it there is (SkiesSkyFrame's disc_dir and disc); returns 0
 *   when no hour is set or the light has no heading.
 * Side effects: none.
 * Confirmed: read from code; not yet run.
 */
extern "C" int skies_sky_photo_sun(const float up[3], float direction[3], float colour[3], float *low,
                                   float disc[4]) {
    const Tunables &by = enabled && virtual_sun ? t : SunPreset;
    float toward[3];
    ClockSun sun = {0.0f, skies_day_night_photo_daylight()};
    if (!skies_day_night_photo_sun(toward, colour, &sun.height)) {
        return 0;
    }
    const float rise = dot(toward, up);
    float heading[3] = {toward[0] - rise * up[0], toward[1] - rise * up[1], toward[2] - rise * up[2]};
    if (dot(heading, heading) < 1e-6f) {
        return 0;
    }
    normalise(heading);
    const float side[3] = {up[1] * heading[2] - up[2] * heading[1], up[2] * heading[0] - up[0] * heading[2],
                           up[0] * heading[1] - up[1] * heading[0]};
    const float azimuth = by.azimuth * Degree;
    const auto place = [&](float degrees, float out[3]) {
        const float elevation = degrees * Degree;
        for (int i = 0; i < 3; i++) {
            out[i] = std::cos(elevation) * (std::cos(azimuth) * heading[i] + std::sin(azimuth) * side[i]) +
                     std::sin(elevation) * up[i];
        }
    };
    place(clock_cloud_elevation(by, sun), direction);
    place(clock_elevation(by, sun), disc);
    disc[3] = sun_shown(sun);
    *low = sun_low(sun);
    return 1;
}

/* Save states (src/features/savestate): the sun and the view as last followed, and how strong the
 * shafts are by now. */
extern "C" void skies_state_god_rays(SkiesState *state) {
    SKIES_STATE_VALUE(state, have_sun);
    SKIES_STATE_VALUE(state, sun_pos);
    SKIES_STATE_VALUE(state, sun_colour);
    SKIES_STATE_VALUE(state, view_rotation);
    SKIES_STATE_VALUE(state, view_matrix);
    SKIES_STATE_VALUE(state, light_world);
    SKIES_STATE_VALUE(state, world_sun);
    SKIES_STATE_VALUE(state, world_sun_scene);
    SKIES_STATE_VALUE(state, candidates);
    SKIES_STATE_VALUE(state, candidate_count);
    SKIES_STATE_VALUE(state, up_axis);
    SKIES_STATE_VALUE(state, stale_frames);
    SKIES_STATE_VALUE(state, up_sign);
    SKIES_STATE_VALUE(state, pending_up_frames);
    SKIES_STATE_VALUE(state, shown_strength);
    SKIES_STATE_VALUE(state, shown_uv);
    SKIES_STATE_VALUE(state, shown_frame);
    SKIES_STATE_VALUE(state, transforms);
    SKIES_STATE_VALUE(state, next_transform);
    SKIES_STATE_VALUE(state, kept_transforms);
    SKIES_STATE_VALUE(state, last_world);
}
