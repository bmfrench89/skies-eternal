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
 * backdrops at the far plane). SKIES_REAL_CLOUDS_TRACE logs the camera, sun and sky
 * draws each frame; SKIES_REAL_CLOUDS_MTX_TRACE=<frame> logs that frame's draws (each
 * change of model matrix, or every draw with SKIES_REAL_CLOUDS_MTX_TRACE_ALL), with
 * their callers and viewports, and each backdrop test; SKIES_REAL_CLOUDS_SKY_AT=<z>
 * loads the backdrops at depth z instead of the clear depth; SKIES_REAL_CLOUDS_NOSKY
 * leaves the backdrops alone but still moves the frame's first quad;
 * SKIES_REAL_CLOUDS_SKY_LOG logs, once per size, each model that holds the camera and
 * whether it was taken for a backdrop.
 */

#include <aurora/gfx.h>
#include <aurora/gfx.hpp>

#include <dolphin/gx/GXFrameBuffer.h>
#include <dolphin/gx/GXPixel.h>
#include <dolphin/gx/GXStruct.h>
#include <dolphin/gx/GXTransform.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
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

#include "look_pipelines.hpp"

extern "C" {
#include "platform.h"
extern unsigned char party_route[]; /* +0x04: the route's mode word (99: the world map; task_run_deferred_queue) */
extern float (*matrix_stack_top)[4];     /* the matrix stack's top (src/engine/render/matrix.c) */
void skies_gx_end(void);             /* src/sdk/gx_draw.c */
int skies_strips_wait;               /* look_hooks.h: near things without depth are drawn after the clouds */
extern int main_mode;                /* 7: a battle */
}

#define MODULE "skies::clouds"

namespace {

bool wanted; /* --real-clouds is given, or its row is on in the options */
bool enabled; /* and its shaders are built: it is drawn (skies_real_clouds_frame_begin) */
constexpr int WorldMapRoute = 99;
/* The smallest bounding sphere a backdrop has (skies_real_clouds_sky_model): between the
 * largest interior piece that held the camera (256) and the smallest sky (1,312). */
constexpr float MinBackdropRadius = 1000.0f;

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
    float unit;       /* on foot: world units per scene unit (the slab heights' scale) */
    float erode;      /* how much the detail noise eats the edges */
    float extinction; /* density to extinction */
    float keep_sky;   /* 1: over open sky, draw over the game's own sky, not a gradient */
    float tint_r, tint_g, tint_b; /* the clouds' albedo */
    float soft;       /* 1: blended 3D draws (the game's fog sprites) leave depth alone */
    float opacity;    /* the clouds' cover scaled, so the game's own sky and fog show through */
    float fog_fill;   /* 1: scenery fades into the clouds and sky behind it, not the game's fog colour */
};
/* The world map: the Little Jack flies between -150 and 150 (lbl_80349E04,
 * lbl_80349E00), above a sea of cloud and under open sky. The default elsewhere too. */
constexpr Tunables Default = {
    .deck_base = -2200.0f, .deck_top = -420.0f, .deck_cover = 0.82f, .deck_density = 1.0f,
    .cu_base = 900.0f, .cu_top = 2300.0f, .cu_cover = 0.35f, .cu_density = 0.8f,
    .shape = 4800.0f, .detail = 5.0f, .weather = 8400.0f, .wind = 12.0f,
    .steps = 56.0f, .light_steps = 5.0f, .reach = 30000.0f, .haze = 9000.0f,
    .sun = 0.8f, .ambient = 0.75f, .res = 0.5f, .unit = 1.0f, .erode = 0.35f, .extinction = 0.02f,
    .keep_sky = 0.0f, .tint_r = 1.0f, .tint_g = 1.0f, .tint_b = 1.0f, .soft = 0.0f, .opacity = 1.0f,
    .fog_fill = 1.0f,
};
/* The Dark Rift (route 122): the game's own dark, swirling sky stays; storm cloud, tinted
 * its purple, banks below the ship and towers round it. The light is straight overhead. */
constexpr int DarkRiftRoute = 122;
constexpr Tunables DarkRift = {
    .deck_base = -2600.0f, .deck_top = -500.0f, .deck_cover = 0.6f, .deck_density = 2.0f,
    .cu_base = 500.0f, .cu_top = 3200.0f, .cu_cover = 0.5f, .cu_density = 1.0f,
    .shape = 2400.0f, .detail = 3.0f, .weather = 7000.0f, .wind = 30.0f,
    .steps = 56.0f, .light_steps = 5.0f, .reach = 30000.0f, .haze = 8000.0f,
    .sun = 0.9f, .ambient = 0.6f, .res = 0.5f, .unit = 1.0f, .erode = 0.6f, .extinction = 0.02f,
    .keep_sky = 1.0f, .tint_r = 0.5f, .tint_g = 0.4f, .tint_b = 0.56f, .soft = 1.0f, .opacity = 0.75f,
    .fog_fill = 1.0f,
};
Tunables t = Default;
int tuned_route = -1; /* the route t was chosen for */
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
    {"res", &Tunables::res},             {"unit", &Tunables::unit},
    {"erode", &Tunables::erode},         {"extinction", &Tunables::extinction},
    {"keep_sky", &Tunables::keep_sky},   {"tint_r", &Tunables::tint_r},
    {"tint_g", &Tunables::tint_g},       {"tint_b", &Tunables::tint_b},
    {"soft", &Tunables::soft},           {"opacity", &Tunables::opacity},
    {"fog_fill", &Tunables::fog_fill},
};

/* Chooses the route's tunables, then SKIES_REAL_CLOUDS's overrides. */
void tune_for(int route) {
    t = route == DarkRiftRoute ? DarkRift : Default;
    for (const auto &[field, value] : overrides) {
        t.*field = value;
    }
    t.steps = std::clamp(t.steps, 4.0f, 256.0f);
    t.light_steps = std::clamp(t.light_steps, 0.0f, 12.0f);
    tuned_route = route;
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
bool sky_last_frame;     /* the last frame drew the sky */
bool perspective;
/* The perspective projection loaded last, and this frame's farthest-seeing one that a draw
 * wrote depth under (its far plane 0 while none has): see scene_projection. */
float loaded_projection[16];
float drawn_projection[16];
float drawn_far;
bool sky_model;      /* inside a backdrop model's draw (src/engine/render/chunk_cpu.c) */
bool field_model;    /* inside any model's draw through chunk_cpu_draw_model_plain */
unsigned sky_draws;  /* its primitives since the last post pass */
float last_rows[9]; /* last frame's view rotation, unit rows */
bool have_rows;

/* Game thread: the route and world up the camera height was latched for, and that
 * height. It is latched on the first frame that draws a backdrop: a field's first frames
 * can carry a passing view (the Dark Rift's starts at the origin). */
int latched_route = -1;
int latched_up = -1;
float route_height;

constexpr uint32_t UniformSize = 304;
constexpr uint32_t NoiseSize = 128;
constexpr uint32_t StateSize = 64;

struct Payload {
    uint32_t slot;
    aurora::gfx::Range uniforms;
    uint32_t width, height;
};

/* As many as the ink's: with --fps a tick makes several pictures (aurora's replays). */
constexpr uint32_t Slots = 16;
std::mutex slot_mutex;
struct Views {
    wgpu::TextureView color, depth, normal;
};
Views slot_views[Slots];
uint32_t next_slot;

wgpu::ComputePipeline noise_pipeline, sky_pipeline, march_pipeline;
wgpu::BindGroupLayout noise_layout, sky_layout, march_layout, composite_layout;
wgpu::ShaderModule composite_module;
wgpu::Texture noise;
wgpu::TextureView noise_view;
wgpu::Sampler noise_sampler;
wgpu::Buffer state;
wgpu::Texture cloud, distance, behind;
wgpu::TextureView cloud_view, distance_view, behind_view;
wgpu::TextureView no_normals; /* 1x1, unfogged: before aurora's normal buffer exists */
uint32_t cloud_width, cloud_height;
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
struct KeptTick {
    float params[UniformSize / 4];
    Camera before; /* the tick before's camera */
    bool paired;   /* the tick before drew the clouds in the same route */
};
constexpr uint32_t Kept = 4;
KeptTick kept_ticks[Kept];
uint32_t next_kept;
Camera last_camera;
unsigned last_camera_frame = ~0u;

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
    look2: vec4f,  // the clouds' opacity
    fog: vec4f,    // the scene's fog colour, whether fogged scenery fades into the clouds behind it
};
struct State {
    route: f32,    // the route the colour was taken in
    spare: vec3f,
    sky: vec4f,    // the sky's average colour (smoothed), and whether it was seen
    seen: vec4f,   // whether the sky was drawn this frame, the grid's sky samples
    spare2: vec4f,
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

// The clean gradient that replaces the game's sky behind the clouds, in its colour.
fn sky_gradient(uv: vec2f) -> vec3f {
    let dir = normalize(to_world(view_ray(uv)));
    let h = max(dot(dir, p.up.xyz), 0.0);
    let zenith = st.sky.rgb * vec3f(0.78, 0.86, 1.0);
    let horizon = mix(st.sky.rgb, vec3f(1.0), 0.35);
    return mix(horizon, zenith, pow(h, 0.45));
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

fn remap(v: f32, lo: f32, hi: f32) -> f32 {
    return clamp((v - lo) / max(hi - lo, 1e-5), 0.0, 1.0);
}

// The two horizontal world axes (the ones that aren't up) and up, as indices.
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

// Cloud density at a world point inside a layer (cheap: no detail, for light rays).
fn density(w: vec3f, alt: f32, l: Layer, cheap: bool) -> f32 {
    let hf = clamp((alt - l.base) / (l.top - l.base), 0.0, 1.0);
    let wq = noise_coords(w, 0.0, p.wrap.zw);
    let weather = textureSampleLevel(noise_tex, noise_smp, vec3f(wq.x, 0.37, wq.z), 0.0);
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
    let q = noise_coords(w, alt, p.wrap.xy);
    let n = textureSampleLevel(noise_tex, noise_smp, q, 0.0);
    let fbm = n.g * 0.625 + n.b * 0.25 + n.a * 0.125;
    let shape = remap(n.r, fbm - 1.0, 1.0);
    var dens = remap(shape * profile, 1.0 - cover, 1.0) * cover;
    if (cheap || dens <= 0.0) {
        return dens * l.density;
    }
    let dq = q * p.scale.y + vec3f(0.0, 0.0, p.depth.w * 0.002);
    let d = textureSampleLevel(noise_tex, noise_smp, dq, 0.0);
    let hfbm = d.g * 0.625 + d.b * 0.25 + d.a * 0.125;
    let erode = mix(hfbm, 1.0 - hfbm, clamp(hf * 6.0, 0.0, 1.0));
    dens = remap(dens, erode * p.misc.z, 1.0);
    return dens * l.density;
}

fn hg(c: f32, g: f32) -> f32 {
    let g2 = g * g;
    return (1.0 - g2) / (12.566 * pow(1.0 + g2 - 2.0 * g * c, 1.5));
}

struct Result {
    colour: vec3f,
    trans: f32,
    dist: f32,   // the transmittance-weighted distance of the cloud, for haze
    weight: f32,
};

// Marches one layer between t0 and t1 along the ray, front to back.
fn march_layer(o: vec3f, dir: vec3f, alt0: f32, dir_up: f32, t0: f32, t1: f32, l: Layer, jitter: f32,
               res_in: Result) -> Result {
    var r = res_in;
    if (t1 <= t0 || r.trans < 0.01) {
        return r;
    }
    let steps = i32(p.march.x);
    let dt = (t1 - t0) / f32(steps);
    let sun = p.sun.xyz;
    let cos_t = dot(dir, sun);
    let phase = mix(hg(cos_t, -0.2), hg(cos_t, 0.65), 0.7);
    let sigma_scale = p.misc.w;
    let light_steps = i32(p.march.y);
    let thick = l.top - l.base;
    let sky = st.sky.rgb;
    var t = t0 + dt * jitter;
    for (var i = 0; i < steps; i++) {
        let w = o + dir * t;
        let alt = alt0 + dir_up * t;
        let dens = density(w, alt, l, false);
        if (dens > 0.001) {
            // Light: optical depth toward the sun over growing steps.
            var od = 0.0;
            var ls = thick * 0.04;
            var lt = ls * 0.5;
            let sun_up = dot(sun, p.up.xyz);
            for (var k = 0; k < light_steps; k++) {
                let lw = w + sun * lt;
                let la = alt + sun_up * lt;
                if (la > l.top || la < l.base) {
                    break;
                }
                od += density(lw, la, l, true) * ls;
                lt += ls * 1.5;
                ls *= 2.0;
            }
            let sigma = dens * sigma_scale;
            // Light toward the sun is absorbed less than the view's extinction says: the
            // multiple scattering the octaves below don't carry.
            od *= sigma_scale * 0.5;
            // Multiple scattering, three octaves (Wrenninge): each fainter, less absorbed,
            // less forward.
            var sunlight = 0.0;
            var a = 1.0;
            var b = 1.0;
            var c = 1.0;
            for (var o2 = 0; o2 < 3; o2++) {
                sunlight += a * exp(-od * b) * mix(hg(cos_t, -0.2 * c), hg(cos_t, 0.65 * c), 0.7);
                a *= 0.5;
                b *= 0.4;
                c *= 0.5;
            }
            // Darker in the crevices near the surface: the powder term.
            let powder = 1.0 - exp(-sigma * 2.0 * thick * 0.02);
            let hf = clamp((alt - l.base) / thick, 0.0, 1.0);
            let ambient = mix(sky * 0.75, mix(sky, vec3f(1.0), 0.35), hf) * p.sunc.w;
            let lum = (p.sunc.rgb * p.sun.w * sunlight * 12.566 * mix(0.6, 1.0, powder) + ambient) * p.look.rgb;
            let ext = exp(-sigma * dt);
            let piece = r.trans * (1.0 - ext);
            r.colour += lum * piece;
            r.dist += t * piece;
            r.weight += piece;
            r.trans *= ext;
            if (r.trans < 0.01) {
                break;
            }
        }
        t += dt;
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

// The clouds along a ray between t_lo and t_hi (world units from the camera): both slabs
// front to back, far cloud hazed toward the sky's colour.
fn march_span(o: vec3f, dir: vec3f, alt0: f32, dir_up: f32, t_lo: f32, t_hi: f32, jitter: f32) -> Result {
    var res = Result(vec3f(0.0), 1.0, 0.0, 0.0);
    let deck = Layer(p.deck.x, p.deck.y, p.deck.z, p.deck.w, true);
    let cu = Layer(p.cu.x, p.cu.y, p.cu.z, p.cu.w, false);
    var sd = slab(alt0, dir_up, deck.base, deck.top, t_hi);
    var sc = slab(alt0, dir_up, cu.base, cu.top, t_hi);
    sd.x = max(sd.x, t_lo);
    sc.x = max(sc.x, t_lo);
    if (sd.x <= sc.x) {
        res = march_layer(o, dir, alt0, dir_up, sd.x, sd.y, deck, jitter, res);
        res = march_layer(o, dir, alt0, dir_up, sc.x, sc.y, cu, jitter, res);
    } else {
        res = march_layer(o, dir, alt0, dir_up, sc.x, sc.y, cu, jitter, res);
        res = march_layer(o, dir, alt0, dir_up, sd.x, sd.y, deck, jitter, res);
    }
    // Haze: far cloud takes the sky's colour.
    if (res.weight > 0.0) {
        let d = res.dist / res.weight;
        let fog = 1.0 - exp(-d / p.march.w);
        if (p.look.w > 0.5) {
            // Over the game's own sky, far cloud thins out into it instead.
            res.colour *= 1.0 - fog;
            res.trans = mix(res.trans, 1.0, fog);
        } else {
            res.colour = mix(res.colour, st.sky.rgb * (1.0 - res.trans), fog);
        }
    }
    // A soft shoulder for the sunlit tops, so they keep their shape instead of clipping
    // to white (the colour is premultiplied by the cover).
    let cover = 1.0 - res.trans;
    if (cover > 1e-4) {
        let c = res.colour / cover;
        res.colour = (1.0 - exp(-c * 1.4)) / (1.0 - exp(-1.4)) * cover;
        res.colour = min(res.colour, vec3f(cover));
    }
    return res;
}

@compute @workgroup_size(8, 8)
fn march(@builtin(global_invocation_id) id: vec3u) {
    let lw = u32(p.size.z);
    let lh = u32(p.size.w);
    if (id.x >= lw || id.y >= lh) {
        return;
    }
    let uv = (vec2f(id.xy) + 0.5) / p.size.zw;
    let full = clamp(vec2i(uv * p.size.xy), vec2i(0), vec2i(p.size.xy) - vec2i(1));
    let vd = view_distance_of(textureLoad(depth_tex, full, 0).r);
    textureStore(dist_out, id.xy, vec4f(vd, 0.0, 0.0, 0.0));
    if (st.seen.x < 0.5) {
        textureStore(cloud_out, id.xy, vec4f(0.0, 0.0, 0.0, 1.0));
        textureStore(behind_out, id.xy, vec4f(0.0, 0.0, 0.0, 1.0));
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
    var res = march_span(o, dir, alt0, dir_up, 0.0, reach, jitter);
    // What lies behind the pixel: over open sky the clouds just marched; behind scenery
    // the fog has begun to hide, the clouds from it on (the composite fades the scenery
    // into them as the fog would into the sky); elsewhere none.
    var behind = vec4f(0.0, 0.0, 0.0, 1.0);
    if (sky) {
        behind = vec4f(res.colour, res.trans);
    } else {
        let nfull = clamp(vec2i(uv * vec2f(textureDimensions(normal_tex))), vec2i(0),
                          vec2i(textureDimensions(normal_tex)) - vec2i(1));
        if (fog_of(textureLoad(normal_tex, nfull, 0)) > 0.004) {
            let back = march_span(o, dir, alt0, dir_up, reach, p.march.z, jitter);
            behind = vec4f(back.colour, back.trans);
        }
    }
    if (p.row2.w > 5.5 && (any(res.colour != res.colour) || res.trans != res.trans)) {
        res.colour = vec3f(1.0, 0.0, 1.0);
        res.trans = 0.0;
    }
    textureStore(cloud_out, id.xy, vec4f(res.colour, res.trans));
    textureStore(behind_out, id.xy, behind);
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
@group(0) @binding(4) var<storage, read> st: State;
@group(0) @binding(5) var color_tex: texture_2d<f32>;
@group(0) @binding(6) var normal_tex: texture_2d<f32>;
@group(0) @binding(7) var behind_tex: texture_2d<f32>;

@vertex
fn vs(@builtin(vertex_index) index: u32) -> @builtin(position) vec4f {
    var corners = array<vec2f, 3>(vec2f(-1.0, -1.0), vec2f(3.0, -1.0), vec2f(-1.0, 3.0));
    return vec4f(corners[index], 0.0, 1.0);
}

fn closeness(a: f32, b: f32) -> f32 {
    if (a >= 1e29 && b >= 1e29) {
        return 1.0;
    }
    let r = abs(a - b) / max(min(a, b), 1e-3);
    return exp(-r * 8.0);
}

@fragment
fn fs(@builtin(position) pos: vec4f) -> @location(0) vec4f {
    let full = vec2i(pos.xy);
    let vd = view_distance_of(textureLoad(depth_tex, full, 0).r);
    let uv = pos.xy / p.size.xy;
    if (p.row2.w > 0.5 && p.row2.w < 1.5) {
        // World altitude, as 16 bits in r and g; b: sky.
        let vray = view_ray(uv);
        let dir = normalize(to_world(vray));
        var alt = 32767.0;
        if (!is_sky(vd)) {
            let t = vd / max(-vray.z, 1e-4) / p.row0.w;
            alt = dot(p.cam.xyz + dir * t, p.up.xyz);
        }
        let a = u32(clamp(alt + 32768.0, 0.0, 65535.0));
        return vec4f(f32(a >> 8u) / 255.0, f32(a & 255u) / 255.0, select(0.0, 1.0, is_sky(vd)), 1.0);
    }
    if (p.row2.w > 1.5 && p.row2.w < 2.5) {
        let raw = textureLoad(depth_tex, vec2i(pos.xy), 0).r;
        return vec4f(select(0.0, 1.0, is_sky(vd)), clamp(raw * 1000.0, 0.0, 1.0), clamp(raw * 1e6, 0.0, 1.0), 1.0);
    }
    let lo = vec2i(textureDimensions(cloud_tex));
    let q = uv * vec2f(lo) - 0.5;
    let base = vec2i(floor(q));
    let f = fract(q);
    var sum = vec4f(0.0);
    var total = 0.0;
    var best = vec4f(0.0, 0.0, 0.0, 1.0);
    var best_w = -1.0;
    for (var k = 0; k < 4; k++) {
        let o = vec2i(k & 1, k >> 1);
        let c = clamp(base + o, vec2i(0), lo - vec2i(1));
        let bw = select(1.0 - f.x, f.x, o.x == 1) * select(1.0 - f.y, f.y, o.y == 1);
        let near = closeness(vd, textureLoad(dist_tex, c, 0).r);
        let s = textureLoad(cloud_tex, c, 0);
        let w = bw * near + 1e-5 * bw;
        sum += s * w;
        total += w;
        if (near > best_w) {
            best_w = near;
            best = s;
        }
    }
    var cl = sum / total;
    if (best_w < 0.05) {
        cl = best;
    }
    cl = vec4f(cl.rgb * p.look2.x, 1.0 - (1.0 - cl.a) * p.look2.x);
    if (p.row2.w > 6.5) {
        discard;
    }
    if (p.row2.w > 2.5 && p.row2.w < 3.5) {
        return vec4f(cl.rgb, 1.0);
    }
    if (is_sky(vd) && st.seen.x > 0.5 && p.look.w < 0.5) {
        // Open sky: a clean gradient in the game's sky colour replaces its painted
        // cloud layers, so only the real clouds show.
        return vec4f(cl.rgb + sky_gradient(uv) * cl.a, 1.0);
    }
    if (!is_sky(vd) && st.seen.x > 0.5 && p.look.w < 0.5) {
        // Scenery in the fog: the game faded it toward its fog colour, which is its own
        // sky's, gone from behind it. Fade it toward what now lies behind it (the clouds
        // past it over the gradient) by as much, so a far island melts into the clouds
        // as it did into the game's sky, instead of standing out as a flat fog-coloured
        // shape that blinks as the far plane culls its parts.
        let nd = vec2i(textureDimensions(normal_tex));
        let fog = fog_of(textureLoad(normal_tex, clamp(full, vec2i(0), nd - vec2i(1)), 0));
        if (fog > 0.002) {
            var b = vec4f(0.0);
            for (var k = 0; k < 4; k++) {
                let o = vec2i(k & 1, k >> 1);
                let c = clamp(base + o, vec2i(0), lo - vec2i(1));
                let bw = select(1.0 - f.x, f.x, o.x == 1) * select(1.0 - f.y, f.y, o.y == 1);
                b += textureLoad(behind_tex, c, 0) * bw;
            }
            b = vec4f(b.rgb * p.look2.x, 1.0 - (1.0 - b.a) * p.look2.x);
            let behind = b.rgb + sky_gradient(uv) * b.a;
            let scene = textureLoad(color_tex, full, 0).rgb;
            let faded = max(scene + fog * (behind - p.fog.rgb), vec3f(0.0));
            return vec4f(cl.rgb + faded * cl.a, 1.0);
        }
    }
    if (cl.a > 0.998) {
        discard;
    }
    return vec4f(cl.rgb, 1.0 - cl.a);
}
)";

/* A shader with the common declarations (WGSL's module scope is order-free); the noise
 * shader, which has no uniforms, goes alone. */
wgpu::ShaderModule make_module(const wgpu::Device &device, const char *body, const char *label) {
    const std::string code = body == NoiseShader ? std::string(body) : std::string(Common) + body;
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

/* The shaders and the compute pipelines (look_pipelines.hpp). */
void make_shaders(const wgpu::Device &device) {
    constexpr auto C = wgpu::ShaderStage::Compute;
    constexpr auto F = wgpu::ShaderStage::Fragment;
    {
        const wgpu::BindGroupLayoutEntry entries[] = {
            storage_entry(0, wgpu::TextureFormat::RGBA8Unorm, wgpu::TextureViewDimension::e3D)};
        noise_layout = make_layout(device, entries, 1, "skies clouds noise");
        noise_pipeline = make_compute(device, noise_layout, NoiseShader, "make_noise", "skies clouds noise");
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
        };
        march_layout = make_layout(device, entries, 9, "skies clouds march");
        march_pipeline = make_compute(device, march_layout, MarchShader, "march", "skies clouds march");
    }
    {
        const wgpu::BindGroupLayoutEntry entries[] = {
            texture_entry(0, F, wgpu::TextureSampleType::UnfilterableFloat),
            texture_entry(1, F, wgpu::TextureSampleType::UnfilterableFloat),
            texture_entry(2, F, wgpu::TextureSampleType::UnfilterableFloat),
            buffer_entry(3, F, wgpu::BufferBindingType::Uniform, UniformSize),
            buffer_entry(4, F, wgpu::BufferBindingType::ReadOnlyStorage, StateSize),
            texture_entry(5, F, wgpu::TextureSampleType::UnfilterableFloat),
            texture_entry(6, F, wgpu::TextureSampleType::UnfilterableFloat),
            texture_entry(7, F, wgpu::TextureSampleType::UnfilterableFloat),
        };
        composite_layout = make_layout(device, entries, 8, "skies clouds composite");
        composite_module = make_module(device, CompositeShader, "skies clouds composite");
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
    const wgpu::BufferDescriptor state_descriptor{
        .label = "skies clouds state",
        .usage = wgpu::BufferUsage::Storage | wgpu::BufferUsage::CopyDst,
        .size = StateSize,
    };
    state = device.CreateBuffer(&state_descriptor);
    const float zero[StateSize / 4] = {};
    device.GetQueue().WriteBuffer(state, 0, zero, sizeof(zero));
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
}

/* The march's targets at its size. Render worker. */
void make_targets(const wgpu::Device &device, uint32_t width, uint32_t height) {
    if (cloud && cloud_width == width && cloud_height == height) {
        return;
    }
    cloud_width = width;
    cloud_height = height;
    wgpu::TextureDescriptor descriptor{
        .label = "skies clouds",
        .usage = wgpu::TextureUsage::StorageBinding | wgpu::TextureUsage::TextureBinding,
        .size = {width, height, 1},
        .format = wgpu::TextureFormat::RGBA16Float,
    };
    cloud = device.CreateTexture(&descriptor);
    cloud_view = cloud.CreateView();
    descriptor.label = "skies clouds distance";
    descriptor.format = wgpu::TextureFormat::R32Float;
    distance = device.CreateTexture(&descriptor);
    distance_view = distance.CreateView();
    descriptor.label = "skies clouds behind";
    descriptor.format = wgpu::TextureFormat::RGBA16Float;
    behind = device.CreateTexture(&descriptor);
    behind_view = behind.CreateView();
}

uint32_t march_size(uint32_t full) {
    return std::max(1u, uint32_t(std::lround(float(full) * std::clamp(t.res, 0.125f, 1.0f))));
}

/* The composite's pipeline for a layout (look_pipelines.hpp). */
wgpu::RenderPipeline make_composite(const wgpu::Device &device, const aurora::gfx::RenderTargetLayout &layout) {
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
        .module = composite_module, .entryPoint = "fs", .targetCount = layout.colorAttachmentCount, .targets = targets};
    wgpu::DepthStencilState depth{
        .format = layout.depthStencilFormat,
        .depthWriteEnabled = wgpu::OptionalBool::False,
        .depthCompare = wgpu::CompareFunction::Always,
    };
    const wgpu::RenderPipelineDescriptor descriptor{
        .label = "skies clouds composite",
        .layout = pipeline_layout,
        .vertex = {.module = composite_module, .entryPoint = "vs"},
        .primitive = {.topology = wgpu::PrimitiveTopology::TriangleList},
        .depthStencil = layout.depthStencilFormat != wgpu::TextureFormat::Undefined ? &depth : nullptr,
        .multisample = {.count = layout.sampleCount},
        .fragment = &fragment,
    };
    return device.CreateRenderPipeline(&descriptor);
}

LookPipelines pipelines("real clouds", skies_real_clouds_wanted, make_shaders, make_composite);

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
    const uint32_t lw = march_size(payload.width), lh = march_size(payload.height);
    make_targets(ctx.device, lw, lh);
    const wgpu::ComputePassEncoder pass = cmd.BeginComputePass();
    if (!noise_made) {
        noise_made = true;
        const wgpu::BindGroupEntry entries[] = {{.binding = 0, .textureView = noise_view}};
        const wgpu::BindGroupDescriptor descriptor{
            .label = "skies clouds noise", .layout = noise_layout, .entryCount = 1, .entries = entries};
        pass.SetPipeline(noise_pipeline);
        pass.SetBindGroup(0, ctx.device.CreateBindGroup(&descriptor));
        pass.DispatchWorkgroups(NoiseSize / 4, NoiseSize / 4, NoiseSize / 4);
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
    {
        const wgpu::BindGroupEntry entries[] = {
            {.binding = 0, .textureView = views.depth},
            {.binding = 1, .textureView = noise_view},
            {.binding = 2, .sampler = noise_sampler},
            {.binding = 3, .buffer = ctx.uniformBuffer, .offset = payload.uniforms.offset, .size = UniformSize},
            {.binding = 4, .buffer = state, .size = StateSize},
            {.binding = 5, .textureView = cloud_view},
            {.binding = 6, .textureView = distance_view},
            {.binding = 7, .textureView = views.normal ? views.normal : no_normals},
            {.binding = 8, .textureView = behind_view},
        };
        const wgpu::BindGroupDescriptor descriptor{
            .label = "skies clouds march", .layout = march_layout, .entryCount = 9, .entries = entries};
        pass.SetPipeline(march_pipeline);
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
    const wgpu::RenderPipeline pipeline = pipelines.drawing_for(ctx.device, ctx.layout);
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
    };
    const wgpu::BindGroupDescriptor descriptor{
        .label = "skies clouds composite", .layout = composite_layout, .entryCount = 8, .entries = entries};
    pass.SetPipeline(pipeline);
    pass.SetBindGroup(0, ctx.device.CreateBindGroup(&descriptor));
    pass.SetViewport(0.0f, 0.0f, float(payload.width), float(payload.height), 0.0f, 1.0f);
    pass.SetScissorRect(0, 0, payload.width, payload.height);
    pass.Draw(3);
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
 * submit (port; from skies_real_clouds_scene and clouds_again).
 * In: the pass's uniforms but for the sizes.
 * Out: none.
 * Side effects: snapshots aurora's colour, depth and (for the fog fill) normal targets
 *   and queues the encoder task
 *   (the sky test and the march) and the full-screen draw that lays the clouds over the
 *   scene. Game thread.
 */
void submit(const float *uniforms) {
    aurora::gfx::ResolvedTargets snapshot;
    /* The normals carry each pixel's fog (the fog fill, Tunables::fog_fill); the first
     * frame that asks has none (aurora turns its normal target on for the next). */
    const bool normals = uniforms[UniformSize / 4 - 1] > 0.5f;
    if (!aurora::gfx::resolve_pass({.color = true, .depth = true, .normal = normals}, snapshot) || !snapshot.color ||
        !snapshot.depth) {
        return;
    }
    if (task_type == aurora::gfx::InvalidEncoderTask) {
        task_type = aurora::gfx::register_encoder_task_type({.label = "skies clouds", .callback = run_task});
        draw_type = aurora::gfx::register_draw_type({.label = "skies clouds", .draw = draw});
    }
    float params[UniformSize / 4];
    memcpy(params, uniforms, sizeof(params));
    params[8] = float(snapshot.width);
    params[9] = float(snapshot.height);
    params[10] = float(march_size(snapshot.width));
    params[11] = float(march_size(snapshot.height));
    Payload payload{
        .uniforms = aurora::gfx::push_uniform(reinterpret_cast<const uint8_t *>(params), sizeof(params)),
        .width = snapshot.width,
        .height = snapshot.height,
    };
    {
        std::lock_guard lock(slot_mutex);
        payload.slot = next_slot++ % Slots;
        slot_views[payload.slot] = {snapshot.color, snapshot.depth, snapshot.normal};
    }
    aurora::gfx::push_encoder_task(task_type, &payload, sizeof(payload));
    aurora::gfx::push_custom_draw(draw_type, &payload, sizeof(payload));
}

/* The clouds of a picture replayed between ticks under --fps (an aurora_replay_mark
 * callback, game thread, inside aurora_replay_draw): the tick's uniforms, from the copy
 * the mark names, over the replay's own scene; skipped in an offscreen pass. In a tick the
 * replay takes for a camera cut they stand where the tick has them, as its whole scene
 * does: with a limit of their own (60 degrees; the scene's is 20 to 30) they were drawn half
 * way between two shots for one picture at the ship battle's cuts of 23 to 52 degrees. */
void clouds_again(const void *data, size_t size) {
    uint32_t kept;
    if (size != sizeof(kept) || aurora::gfx::is_offscreen()) {
        return;
    }
    memcpy(&kept, data, sizeof(kept));
    const KeptTick &tick = kept_ticks[kept % Kept];
    float params[UniformSize / 4];
    memcpy(params, tick.params, sizeof(params));
    const float motion = skies_frame_rate_step_clock()->motion;
    if (tick.paired && motion != 1.0f && !aurora_replay_stats()->cut) {
        place_camera(params, tick.before, motion);
    }
    submit(params);
}

} // namespace

/*
 * Turns the real clouds on (--real-clouds); mode is null (there are no presets yet).
 * Returns 0, having logged why, for an unknown mode. Before aurora starts.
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
    tune_for(WorldMapRoute);
    skies_log(SKIES_LOG_INFO, MODULE, "real clouds on: deck %.0f..%.0f, cumulus %.0f..%.0f, %.0f steps at %.2f size",
              t.deck_base, t.deck_top, t.cu_base, t.cu_top, t.steps, t.res);
    return 1;
}

extern "C" int skies_real_clouds_enabled(void) {
    return enabled;
}

/* Port. Whether the clouds are asked for, drawn yet or not (skies_real_clouds_frame_begin). */
extern "C" int skies_real_clouds_wanted(void) {
    return wanted;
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
    int32_t route;
    memcpy(&route, party_route + 4, sizeof(route));
    /* (In the fields and battles the sorted lists come after the clouds as it is.) */
    skies_strips_wait = drawn && route == WorldMapRoute && main_mode != 7;
    if (drawn != enabled) {
        enabled = drawn;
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
 * Draws the clouds over the 3D scene drawn so far (src/features/graphics/cel_shade.cpp calls it
 * at the frame's switch to 2D, before the god rays). Game thread.
 * In: the frame's last perspective projection (row-major Mtx44).
 */
extern "C" void skies_real_clouds_scene(const float *last_projection) {
    const float *m = scene_projection(last_projection);
    SkiesSkyFrame sky;
    if (!skies_sky_frame(&sky)) {
        return;
    }
    int32_t route;
    memcpy(&route, party_route + 4, sizeof(route));
    if (route != tuned_route) {
        tune_for(route);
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
    memcpy(last_rows, rows, sizeof(last_rows));
    have_rows = true;
    const float camera_height = camera[0] * up[0] + camera[1] * up[1] + camera[2] * up[2];
    /* On foot the slabs stand at heights above the route's first camera height, in scene
     * units; the world map's are altitudes. */
    const int up_key = sky.up_axis * 2 + (sky.up_sign < 0.0f);
    if ((route != latched_route || up_key != latched_up) && sky_draws > 0) {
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

    const bool sky_drawn = sky_draws > 0;
    sky_last_frame = sky_drawn;
    sky_draws = 0;
    const float far = m[10] != 0.0f ? m[11] / m[10] : 10000.0f;
    /* With --day-night the sunlight goes with the sun, down to a moonlit 0.3 at night;
     * with the sky's own light alone (measured from the frame) night clouds all but
     * vanished into the sky (Mac, 2026-11-24, SKIES_DAY_NIGHT=hold=night). */
    const float daylight = std::max(skies_day_night_daylight(), 0.3f);
    const float peak = std::max({sky.sun_colour[0], sky.sun_colour[1], sky.sun_colour[2], 0.05f});
    const float gold[3] = {1.0f, 0.9f, 0.75f};
    float sun_colour[3];
    for (int i = 0; i < 3; i++) {
        sun_colour[i] = 0.3f * sky.sun_colour[i] / peak + 0.7f * gold[i];
    }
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
    const bool fog_fill = t.fog_fill > 0.5f && t.keep_sky < 0.5f && scene_fog != nullptr;
    if (scene_fog != nullptr) {
        fog[0] = scene_fog->colour.r / 255.0f;
        fog[1] = scene_fog->colour.g / 255.0f;
        fog[2] = scene_fog->colour.b / 255.0f;
    }
    /* The target's and the march's sizes (8 to 11) are filled in by submit. */
    const float params[UniformSize / 4] = {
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
        t.opacity, 0.0f, 0.0f, 0.0f,
        fog[0], fog[1], fog[2], fog_fill ? 1.0f : 0.0f,
    };
    /* With --fps, the replays between ticks march again over their own scenes from a
     * copy of these uniforms (more than a mark carries, so the mark carries its index),
     * from a camera blended between the tick before's and this one's. */
    const uint32_t kept = next_kept++ % Kept;
    KeptTick &tick = kept_ticks[kept];
    memcpy(tick.params, params, sizeof(params));
    tick.before = last_camera;
    /* The game draws a picture every other field (30 a second); a longer gap is a pause or a load. */
    tick.paired = last_camera.route == route && skies_vi_frames() - last_camera_frame <= 4;
    memcpy(last_camera.rows, rows, sizeof(rows));
    memcpy(last_camera.position, camera, sizeof(camera));
    last_camera.scale = scale;
    last_camera.route = route;
    last_camera_frame = skies_vi_frames();
    skies_gx_end();
    aurora_replay_mark(clouds_again, &kept, sizeof(kept));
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
    game_zmode = {compare != 0, int(func), update != 0};
    if (enabled) {
        apply_zmode(soft_depth);
        return;
    }
    GXSetZMode(GXBool(compare), func, GXBool(update));
}

/*
 * GXSetFog (bridge adapter, config/bridge.json).
 * Game: the field's and the world map's fog (src/game/field/fog_fade.c), GX_FOG_NONE for
 *   the ship and the HUD.
 * In: the fog's type, its start and end, the projection's near and far, its colour.
 * Out: none.
 * Side effects: loads it into aurora; with --real-clouds, tallies the colour of a fog
 *   that fades (any type but none), for the fog fill (skies_real_clouds_scene).
 * Confirmed: forwarded unchanged without --real-clouds.
 */
extern "C" void fn_802517A8(GXFogType type, f32 start, f32 end, f32 near, f32 far, GXColor colour) {
    skies_gx_end();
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
 * Confirmed: the opening at ticks 7320, 7340 and 7360 on the 2.0 branch, where the clouds draw nothing: identical to
 *   the picture without the look (Mac, 2026-12-26, a151a954); before, a white cloud and the hull's lit windows were gone.
 */
extern "C" void skies_real_clouds_recording(int on) {
    settle();
    if (on) {
        outer_viewport = game_viewport;
        outer_zmode = game_zmode;
    } else {
        game_viewport = outer_viewport;
        game_zmode = outer_zmode;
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
    drawn_far = 0.0f;
}

/*
 * skies_real_clouds_sky_model (port; called by src/engine/render/chunk_cpu.c): a Ninja chunk
 * model is drawing (drawing 1) or done (0), with its bounding sphere (the model's
 * centre and radius). It is a backdrop (the world map's sky dome and sea of cloud, a
 * field's sky layers) when the camera is well inside the sphere and the sphere is at
 * least MinBackdropRadius across; the same path also draws ordinary models, such as the
 * Valuan ship in the telescope (route 17), and an interior's walls, which hold the camera.
 * Confirmed: session 31 aboard the Delphinus (2026-12-07): the bridge's walls and floor
 *   draw as scenery again; Crescent Isle's and the world map's skies are still backdrops.
 */
extern "C" void skies_real_clouds_sky_model(int drawing, const float *centre, float radius) {
    sky_model = false;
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
    // map's 3,332 to 39,884. Every other model that held the camera was 256 or less.
    const float size = radius * scale;
    sky_model = distance < size * 0.5f && size >= MinBackdropRadius;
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

/*
 * skies_real_clouds_over_sheets (port; from map_cell_follower_delayed, src/game/field/map_cells.c).
 * Game: none. A flat dark roof and floor make Valua's black sky on the world map.
 * In: none.
 * Out: 1 when the clouds go over them: on the world map, with clouds drawn.
 * Side effects: none.
 * Confirmed: writing depth, as the game has them, they stand among the clouds as two slabs with straight edges from tick
 *   2640 of the flight to Valua on (Mac, 2026-12-26, a151a954 of the 2.0 branch). Before, a depth mode left from a recorded list kept them
 *   from writing it but for a second at 2915 to 2975. Drawn without, they are gone from 2640 to 2980, clear and in a
 *   storm, and Valua is as dark as it was (9b5943e3).
 */
extern "C" int skies_real_clouds_over_sheets(void) {
    int32_t route;
    memcpy(&route, party_route + 4, sizeof(route));
    return enabled && route == WorldMapRoute;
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
    // A frame with sky starts with a 2D quad over the screen (from primitive_coloured_strip_2d) that
    // leaves depth a little short of the far plane (raw 1.2e-5 under reversed Z on the
    // world map), so a sky at the far plane would fail the depth test against it. That
    // quad goes to the far plane too, and only that one: a menu over the whole screen has no 3D, and
    // all of its quads went there with it, so the page in front (Items, say) hid none of those
    // behind it, whose lists showed through.
    const bool fill = frame_start && !perspective && vertices == 4 && sky_last_frame && debug_view != 4.0f;
    frame_start = frame_start && !perspective && !fill;
    // Only a draw that has a depth range or mode of its own loads one, and the next one puts the game's back, as the
    // end of a list being recorded does (skies_real_clouds_recording), so none carries into the next list's scenery.
    // Loaded for every draw, the modes went into the recorded lists: the field's shadow volumes then wrote depth
    // where they are played without, and hid what is drawn after them.
    sky_depth = sky || fill;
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
