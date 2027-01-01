/*
 * Bloom (--bloom, docs/bloom.md). Off by default; a port enhancement with no console
 * counterpart.
 *
 * Bright parts of the 3D scene (Moon Stones, spells, lamps, furnaces, sunlit water)
 * spill a soft glow over their surroundings. The pass reads the scene colour in place
 * (aurora::gfx::scene_color_view) and, in an encoder task between two of the frame's render
 * passes, keeps what is brighter than a threshold (a soft knee, so nothing pops in at
 * the threshold) in a half-size target, blurs it down a chain of ever smaller targets
 * (each a 13-tap filter of the one before) and back up (a tent filter, each level mixed
 * into the next larger one), then a full-screen custom draw adds the result over the
 * scene. The addition is HDR light under the 1 - e^-x tone curve the god rays use:
 * scene colour s and bloom b give 1 - (1 - s) e^-b, so the glow never clips to white
 * and a bright pixel brightens less than a dark one.
 *
 * Four things keep it off what should not glow:
 * - The threshold rises for pale colours (`white`): white sails, bright cloud and sky
 *   are near the top of the range but have little colour, while Moon Stones, spells,
 *   lamps and fire do. Pure white still blooms a little.
 * - It rises with the surroundings' brightness above a pivot (`adapt`, `pivot`; a 1/8
 *   then 1/64 size luma map, tent sampled): Skies' skies are saturated blue at 0.9 to 1,
 *   as bright and as colourful as a spell, but a spell is bright against a darker scene.
 * - Far pixels count less (`near`, `far`, `sky`), by view distance from the depth
 *   snapshot: the sky, the sea and distant islands keep a share of their glow.
 * - The first downsample weights each 2x2 block by 1 / (1 + brightness) (Karis's
 *   average), so a single bright pixel (a sparkle, a texel of a moving model) can't
 *   flare up for a frame and flicker.
 *
 * A handheld (skies_handheld) starts the chain at a quarter of the size (`first`): two
 * thirds of the blur's work are the half-size level's, and all it adds is the glow's
 * innermost two pixels (docs/bloom.md "Cost").
 *
 * The pass runs where the cel-shading outlines do (src/features/graphics/cel_shade.cpp): over the
 * 3D scene, before the 2D overlay (menus, the battle HUD, text, which never bloom),
 * never in an offscreen pass, and before the ink, so the outlines stay crisp. In the
 * field it waits out the display-list pass deferred_replay_field_lists, whose 2D load comes before the save
 * crystals and other effects are drawn (docs/bloom.md "When it runs").
 *
 * SKIES_BLOOM="name=value,..." overrides the preset's constants (the tunables table);
 * SKIES_BLOOM_DEBUG=1 shows the bloom alone, 2 what passes the threshold (at half size,
 * unblurred), 3 the view distance (log scale, black at 1e-4 of the far plane).
 * SKIES_BLOOM_SURVEY=1 logs (info), each frame that has any, how many times the 3D
 * scene switched to an additive blend (destination factor one): the game's own glow
 * sprites, which bloom stacks on.
 */

#include <aurora/gfx.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

#include "look_pipelines.hpp"
#include "../../../extern/aurora/lib/webgpu/gpu_prof.hpp"

extern "C" {
#include "platform.h"
}

#define MODULE "skies::bloom"

namespace {

bool enabled;

/* Constants: a preset's, then SKIES_BLOOM's overrides. */
struct Tunables {
    float threshold; /* brightness (the largest of r, g, b, 0 to 1) from which a pixel blooms */
    float knee;      /* the soft knee's half width round the threshold */
    float white;     /* how much higher the threshold is for a colourless pixel */
    float intensity; /* the bloom's scale (HDR, before the tone curve) */
    float scatter;   /* how much each smaller (wider) level counts against the larger one, 0 to 1 */
    float levels;    /* blur levels below the half-size one; the smallest is 1/2^(levels+1) of the height */
    float near;      /* view distance, as a fraction of the far plane, from which a pixel's light */
    float far;       /*   counts less, down to `sky` of it from `far` on */
    float sky;       /* the far scene's (sky, sea, distant islands) share of the light, 0 to 1 */
    float adapt;     /* how much higher the threshold is per unit of the surroundings' brightness */
    float pivot;     /*   above this (luma, 0 to 1): open sky and lit walls, not a spell over a dark deck */
    float first;     /* the largest level's share of the picture's size: 2 for half, 4 for a quarter */
    float cells;     /* 0: a quarter-size level looks at every pixel, also where nothing blooms (to compare) */
};
Tunables t;

/* subtle: glow round the brightest, most colourful things only. dreamy: a lower
 * threshold and a wider, stronger glow, for a soft-focus look. */
constexpr Tunables SubtlePreset = {
    .threshold = 0.62f, .knee = 0.18f, .white = 0.25f, .intensity = 3.5f, .scatter = 0.65f, .levels = 5.0f,
    .near = 0.003f, .far = 0.009f, .sky = 0.25f, .adapt = 1.2f, .pivot = 0.4f, .first = 2.0f, .cells = 1.0f,
};
constexpr Tunables DreamyPreset = {
    .threshold = 0.45f, .knee = 0.3f, .white = 0.2f, .intensity = 4.0f, .scatter = 0.8f, .levels = 5.0f,
    .near = 0.003f, .far = 0.009f, .sky = 0.4f, .adapt = 1.2f, .pivot = 0.4f, .first = 2.0f, .cells = 1.0f,
};

struct Tunable {
    const char *name;
    float Tunables::*field;
};
const Tunable tunables[] = {
    {"threshold", &Tunables::threshold}, {"knee", &Tunables::knee},       {"white", &Tunables::white},
    {"intensity", &Tunables::intensity}, {"scatter", &Tunables::scatter}, {"levels", &Tunables::levels},
    {"near", &Tunables::near},           {"far", &Tunables::far},         {"sky", &Tunables::sky},
    {"adapt", &Tunables::adapt},         {"pivot", &Tunables::pivot},
    {"first", &Tunables::first},         {"cells", &Tunables::cells},
};
float debug_view; /* SKIES_BLOOM_DEBUG */

/* SKIES_BLOOM_SURVEY. Game thread. */
bool survey;
unsigned additive_switches, survey_frame = ~0u;

constexpr uint32_t MaxLevels = 8;
constexpr uint32_t UniformSize = 80;

/* The encoder task's payload: the snapshot's slot, its size and each pass's uniforms
 * (the downsamples, then the upsamples from the smallest level up). */
struct Chain {
    uint32_t slot;
    uint32_t width, height;
    uint32_t levels;
    uint32_t down[MaxLevels];
    uint32_t up[MaxLevels];
    uint32_t luma[2];
    float scatter;
    uint8_t raw;     /* debug views 2 and 3: the prefilter's output alone */
    uint8_t quarter; /* levels[0] is a quarter of the snapshot's size, not half */
};
static_assert(sizeof(Chain) <= aurora::gfx::InlineDrawPayloadSize, "the encoder task's payload");

/* The composite's payload. */
struct Composite {
    aurora::gfx::Range uniforms;
    float width, height;
};

/* Snapshots waiting for their blur: a frame takes one, and with --fps a tick makes several
 * frames (aurora's replays), some before the render worker has drawn the one before. */
constexpr uint32_t Slots = 16;
std::mutex slot_mutex;
struct Views {
    wgpu::TextureView color, depth;
};
Views slot_views[Slots];
uint32_t next_slot;


/* Render worker only. */
wgpu::ShaderModule module;
wgpu::BindGroupLayout bind_layout;
wgpu::PipelineLayout pipeline_layout;
wgpu::Sampler sampler;
wgpu::TextureView no_depth; /* 1x1, far */
wgpu::TextureView no_luma;  /* 1x1, black */
wgpu::RenderPipeline prefilter_pipeline, prefilter_quarter_pipeline, luma_pipeline, down_pipeline, up_pipeline;
struct Level {
    wgpu::Texture texture;
    wgpu::TextureView view;
    uint32_t width, height;
};
Level levels[MaxLevels];
uint32_t level_count;
Level luma_maps[2]; /* 1/8 and 1/64 of the snapshot's size */
wgpu::TextureView result; /* levels[0] after the upsamples, for this frame's composite */
aurora::gfx::DrawTypeId draw_type;
aurora::gfx::EncoderTaskId task_type;

constexpr wgpu::TextureFormat ChainFormat = wgpu::TextureFormat::RGBA16Float;

/*
 * Every pass is a full-screen triangle sampling one texture (the snapshot or a level)
 * with a bilinear sampler. The offsets are in the source's texels.
 *
 * fs_prefilter: the first downsample, from the scene to half size. Each of the 13 taps
 * keeps only its light above the threshold, and the five 2x2 boxes of Jimenez's
 * filter (the centre one, weight 1/2, and the four corner ones, 1/8 each) are each
 * weighted by 1 / (1 + brightness), against fireflies.
 * fs_prefilter_quarter: in its place where the chain starts at a quarter of the size.
 * Sixteen taps, each the mean of a 2x2 block, under a tent two target texels wide: every
 * pixel of the picture counts, and one that moves fades from texel to texel. Where the
 * brightness map says that none of them blooms it takes none (docs/bloom.md "Cost").
 * fs_down: the same filter as fs_prefilter without threshold or weights.
 * fs_up: a 3x3 tent over the smaller level; the pipeline mixes it into the larger
 * level with the blend constant (scatter).
 * fs_composite: the bloom over the scene, tone mapped; with the screen blend
 * (src + dst (1 - src)) that is 1 - (1 - s) e^-b.
 */
const char *const Shader = R"(
struct Params {
    texel: vec4f, // the source's texel size, the target's width and height
    curve: vec4f, // threshold, knee, white, adapt
    look: vec4f,  // intensity, debug view (SKIES_BLOOM_DEBUG), pivot, 1: cell_tex tells where nothing blooms
    proj: vec4f,  // m22, m23, reversed (0 or 1), unused
    fade: vec4f,  // near, far (fractions of the far plane), the far scene's share, the far plane
};
@group(0) @binding(0) var src: texture_2d<f32>;
@group(0) @binding(1) var smp: sampler;
@group(0) @binding(2) var<uniform> p: Params;
@group(0) @binding(3) var depth_tex: texture_2d<f32>;
@group(0) @binding(4) var local_tex: texture_2d<f32>;
@group(0) @binding(5) var cell_tex: texture_2d<f32>; // fs_luma's map of the scene

fn luma(c: vec3f) -> f32 {
    return dot(c, vec3f(0.299, 0.587, 0.114));
}

struct Out {
    @builtin(position) pos: vec4f,
    @location(0) uv: vec2f,
};

@vertex
fn vs(@builtin(vertex_index) index: u32) -> Out {
    var corners = array<vec2f, 3>(vec2f(-1.0, -1.0), vec2f(3.0, -1.0), vec2f(-1.0, 3.0));
    var o: Out;
    o.pos = vec4f(corners[index], 0.0, 1.0);
    o.uv = vec2f(corners[index].x * 0.5 + 0.5, 0.5 - corners[index].y * 0.5);
    return o;
}

fn tap(uv: vec2f, dx: f32, dy: f32) -> vec3f {
    return textureSampleLevel(src, smp, uv + vec2f(dx, dy) * p.texel.xy, 0.0).rgb;
}

// View distance as a fraction of the far plane at a source texel; 1 where nothing was
// drawn. Aurora stores GX's depth d = 1 - m22 - m23 / z (reversed when uses_reversed_z).
fn distance_at(uv: vec2f) -> f32 {
    let size = vec2i(textureDimensions(depth_tex));
    let c = clamp(vec2i(uv * vec2f(size)), vec2i(0), size - vec2i(1));
    let d = textureLoad(depth_tex, c, 0).r;
    let g = select(d, 1.0 - d, p.proj.z > 0.5);
    if (g >= 1.0) {
        return 1.0;
    }
    let inv = -(1.0 - p.proj.x - g) / p.proj.y;
    return 1.0 / max(inv, 1e-6) / p.fade.w;
}

// The share of a pixel's light that blooms by its distance: all of it near, `sky` of
// it from `far` on.
fn by_distance(uv: vec2f) -> f32 {
    if (p.fade.y <= 0.0) {
        return 1.0;
    }
    return mix(1.0, p.fade.z, smoothstep(p.fade.x, p.fade.y, distance_at(uv)));
}

// A colour's largest channel, less what the threshold rises by for its paleness.
fn over_pale(c: vec3f) -> f32 {
    let hi = max(c.r, max(c.g, c.b));
    let lo = min(c.r, min(c.g, c.b));
    return hi - p.curve.z * (1.0 - (hi - lo) / max(hi, 1e-4));
}

// A prefilter tap: its light above the threshold, scaled by its distance. Most of a
// picture is below the threshold, and its distance is never looked up.
fn lit(uv: vec2f, dx: f32, dy: f32, local: f32) -> vec3f {
    let at = uv + vec2f(dx, dy) * p.texel.xy;
    let light = bright(textureSampleLevel(src, smp, at, 0.0).rgb, local);
    if (max(light.r, max(light.g, light.b)) <= 0.0) {
        return vec3f(0.0);
    }
    return light * by_distance(at);
}

// The luma map: the mean luma of the 8x8 source texels under a target texel (16
// bilinear taps, each the mean of a 2x2 block). Its alpha is the most any of the sixteen has
// over what a pale colour adds to the threshold, for fs_prefilter_quarter.
@fragment
fn fs_luma(in: Out) -> @location(0) vec4f {
    var sum = 0.0;
    var most = -1.0;
    for (var y = -3; y <= 3; y += 2) {
        for (var x = -3; x <= 3; x += 2) {
            let c = tap(in.uv, f32(x), f32(y));
            sum += luma(c);
            most = max(most, over_pale(c));
        }
    }
    return vec4f(vec3f(sum / 16.0), most);
}

// The surroundings' brightness: the 1/64-size luma map, tent filtered.
fn local_luma(uv: vec2f) -> f32 {
    let t = 1.0 / vec2f(textureDimensions(local_tex));
    var sum = textureSampleLevel(local_tex, smp, uv, 0.0).r * 4.0;
    sum += (textureSampleLevel(local_tex, smp, uv + vec2f(-t.x, 0.0), 0.0).r +
        textureSampleLevel(local_tex, smp, uv + vec2f(t.x, 0.0), 0.0).r +
        textureSampleLevel(local_tex, smp, uv + vec2f(0.0, -t.y), 0.0).r +
        textureSampleLevel(local_tex, smp, uv + vec2f(0.0, t.y), 0.0).r) * 2.0;
    sum += textureSampleLevel(local_tex, smp, uv - t, 0.0).r + textureSampleLevel(local_tex, smp, uv + t, 0.0).r +
        textureSampleLevel(local_tex, smp, uv + vec2f(t.x, -t.y), 0.0).r +
        textureSampleLevel(local_tex, smp, uv + vec2f(-t.x, t.y), 0.0).r;
    return sum / 16.0;
}

// The light above the threshold, which rises for pale colours and bright surroundings
// (`local`); a soft knee round it.
fn bright(c: vec3f, local: f32) -> vec3f {
    let hi = max(c.r, max(c.g, c.b));
    let lo = min(c.r, min(c.g, c.b));
    let sat = (hi - lo) / max(hi, 1e-4);
    let th = p.curve.x + p.curve.z * (1.0 - sat) + p.curve.w * max(local - p.look.z, 0.0);
    let k = max(p.curve.y, 1e-4);
    var soft = clamp(hi - th + k, 0.0, 2.0 * k);
    soft = soft * soft / (4.0 * k);
    return c * (max(soft, hi - th) / max(hi, 1e-4));
}

fn karis(a: vec3f, b: vec3f, c: vec3f, d: vec3f) -> vec4f {
    let m = (a + b + c + d) * 0.25;
    let w = 1.0 / (1.0 + max(m.r, max(m.g, m.b)));
    return vec4f(m * w, w);
}

@fragment
fn fs_prefilter(in: Out) -> @location(0) vec4f {
    let uv = in.uv;
    if (p.look.y == 3.0) {
        // The distance, log scale: black at 1e-4 of the far plane, white at the far plane.
        return vec4f(vec3f(clamp(log2(distance_at(uv)) / 13.3 + 1.0, 0.0, 1.0)), 1.0);
    }
    let n = local_luma(uv);
    let a = lit(uv, -2.0, -2.0, n);
    let b = lit(uv, 0.0, -2.0, n);
    let c = lit(uv, 2.0, -2.0, n);
    let d = lit(uv, -2.0, 0.0, n);
    let e = lit(uv, 0.0, 0.0, n);
    let f = lit(uv, 2.0, 0.0, n);
    let g = lit(uv, -2.0, 2.0, n);
    let h = lit(uv, 0.0, 2.0, n);
    let i = lit(uv, 2.0, 2.0, n);
    let j = lit(uv, -1.0, -1.0, n);
    let k = lit(uv, 1.0, -1.0, n);
    let l = lit(uv, -1.0, 1.0, n);
    let m = lit(uv, 1.0, 1.0, n);
    let sum = karis(j, k, l, m) * 0.5 + (karis(a, b, d, e) + karis(b, c, e, f) + karis(d, e, g, h) +
        karis(e, f, h, i)) * 0.125;
    return vec4f(sum.rgb / max(sum.a, 1e-4), 1.0);
}

@fragment
fn fs_prefilter_quarter(in: Out) -> @location(0) vec4f {
    // The sixteen blocks lie in these four cells of 8x8, and fs_luma looked at the same blocks. Where none of them
    // reaches the knee every tap below is 0: most of a picture, and nearly all of a stormy one. (At the picture's rim the
    // outer taps are of its last pixels alone, which the map doesn't know.)
    let cells = textureGather(3, cell_tex, smp, in.uv);
    let inside = all(in.pos.xy > vec2f(1.0)) && all(in.pos.xy < p.texel.zw - vec2f(1.0));
    let most = select(1e9, max(max(cells.x, cells.y), max(cells.z, cells.w)) + 0.002, p.look.w > 0.5 && inside);
    if (most < p.curve.x - p.curve.y) {
        return vec4f(0.0, 0.0, 0.0, 1.0);
    }
    let n = local_luma(in.uv);
    if (most < p.curve.x - p.curve.y + p.curve.w * max(n - p.look.z, 0.0)) {
        return vec4f(0.0, 0.0, 0.0, 1.0);
    }
    var sum = vec3f(0.0);
    for (var y = -3; y <= 3; y += 2) {
        for (var x = -3; x <= 3; x += 2) {
            sum += lit(in.uv, f32(x), f32(y), n) * f32((4 - abs(x)) * (4 - abs(y)));
        }
    }
    return vec4f(sum / 64.0, 1.0);
}

@fragment
fn fs_down(in: Out) -> @location(0) vec4f {
    let uv = in.uv;
    let a = tap(uv, -2.0, -2.0);
    let b = tap(uv, 0.0, -2.0);
    let c = tap(uv, 2.0, -2.0);
    let d = tap(uv, -2.0, 0.0);
    let e = tap(uv, 0.0, 0.0);
    let f = tap(uv, 2.0, 0.0);
    let g = tap(uv, -2.0, 2.0);
    let h = tap(uv, 0.0, 2.0);
    let i = tap(uv, 2.0, 2.0);
    let j = tap(uv, -1.0, -1.0);
    let k = tap(uv, 1.0, -1.0);
    let l = tap(uv, -1.0, 1.0);
    let m = tap(uv, 1.0, 1.0);
    let sum = e * 0.125 + (a + c + g + i) * 0.03125 + (b + d + f + h) * 0.0625 + (j + k + l + m) * 0.125;
    return vec4f(sum, 1.0);
}

@fragment
fn fs_up(in: Out) -> @location(0) vec4f {
    let uv = in.uv;
    var sum = tap(uv, 0.0, 0.0) * 4.0;
    sum += (tap(uv, -1.0, 0.0) + tap(uv, 1.0, 0.0) + tap(uv, 0.0, -1.0) + tap(uv, 0.0, 1.0)) * 2.0;
    sum += tap(uv, -1.0, -1.0) + tap(uv, 1.0, -1.0) + tap(uv, -1.0, 1.0) + tap(uv, 1.0, 1.0);
    return vec4f(sum / 16.0, 1.0);
}

@fragment
fn fs_composite(in: Out) -> @location(0) vec4f {
    let uv = in.pos.xy / p.texel.zw;
    let b = textureSampleLevel(src, smp, uv, 0.0).rgb;
    if (p.look.y >= 2.0) {
        return vec4f(b, 1.0);
    }
    return vec4f(1.0 - exp(-b * p.look.x), 1.0);
}
)";

wgpu::RenderPipeline make_pipeline(const wgpu::Device &device, const char *entry, wgpu::TextureFormat format,
                                   const wgpu::BlendState *blend, uint32_t sample_count,
                                   const aurora::gfx::RenderTargetLayout *layout) {
    wgpu::ColorTargetState targets[aurora::gfx::MaxColorAttachments];
    uint32_t count = 1;
    if (layout != nullptr) {
        /* Over the scene colour; the other attachments untouched. */
        count = layout->colorAttachmentCount;
        for (uint32_t i = 0; i < count; i++) {
            targets[i].format = layout->colorAttachments[i].format;
            if (i == aurora::gfx::SceneColorAttachmentIndex) {
                targets[i].blend = blend;
                targets[i].writeMask = wgpu::ColorWriteMask::All;
            } else {
                targets[i].writeMask = wgpu::ColorWriteMask::None;
            }
        }
    } else {
        targets[0].format = format;
        targets[0].blend = blend;
    }
    const wgpu::FragmentState fragment{.module = module, .entryPoint = entry, .targetCount = count, .targets = targets};
    wgpu::DepthStencilState depth{
        .format = layout != nullptr ? layout->depthStencilFormat : wgpu::TextureFormat::Undefined,
        .depthWriteEnabled = wgpu::OptionalBool::False,
        .depthCompare = wgpu::CompareFunction::Always,
    };
    const wgpu::RenderPipelineDescriptor descriptor{
        .label = "skies bloom",
        .layout = pipeline_layout,
        .vertex = {.module = module, .entryPoint = "vs"},
        .primitive = {.topology = wgpu::PrimitiveTopology::TriangleList},
        .depthStencil = depth.format != wgpu::TextureFormat::Undefined ? &depth : nullptr,
        .multisample = {.count = sample_count},
        .fragment = &fragment,
    };
    return device.CreateRenderPipeline(&descriptor);
}

/* The shaders and the blur's pipelines (look_pipelines.hpp). */
void make_shaders(const wgpu::Device &device) {
    wgpu::ShaderSourceWGSL source;
    source.code = Shader;
    const wgpu::ShaderModuleDescriptor descriptor{.nextInChain = &source, .label = "skies bloom"};
    module = device.CreateShaderModule(&descriptor);

    const wgpu::BindGroupLayoutEntry entries[] = {
        {.binding = 0, .visibility = wgpu::ShaderStage::Fragment,
         .texture = {.sampleType = wgpu::TextureSampleType::Float, .viewDimension = wgpu::TextureViewDimension::e2D}},
        {.binding = 1, .visibility = wgpu::ShaderStage::Fragment,
         .sampler = {.type = wgpu::SamplerBindingType::Filtering}},
        {.binding = 2, .visibility = wgpu::ShaderStage::Fragment,
         .buffer = {.type = wgpu::BufferBindingType::Uniform, .minBindingSize = UniformSize}},
        {.binding = 3, .visibility = wgpu::ShaderStage::Fragment,
         .texture = {.sampleType = wgpu::TextureSampleType::UnfilterableFloat,
                     .viewDimension = wgpu::TextureViewDimension::e2D}},
        {.binding = 4, .visibility = wgpu::ShaderStage::Fragment,
         .texture = {.sampleType = wgpu::TextureSampleType::Float, .viewDimension = wgpu::TextureViewDimension::e2D}},
        {.binding = 5, .visibility = wgpu::ShaderStage::Fragment,
         .texture = {.sampleType = wgpu::TextureSampleType::Float, .viewDimension = wgpu::TextureViewDimension::e2D}},
    };
    const wgpu::BindGroupLayoutDescriptor layout_descriptor{.label = "skies bloom", .entryCount = 6, .entries = entries};
    bind_layout = device.CreateBindGroupLayout(&layout_descriptor);
    const wgpu::PipelineLayoutDescriptor pipeline_layout_descriptor{
        .label = "skies bloom", .bindGroupLayoutCount = 1, .bindGroupLayouts = &bind_layout};
    pipeline_layout = device.CreatePipelineLayout(&pipeline_layout_descriptor);

    /* The upsample: level = tent(smaller) * scatter + level * (1 - scatter). */
    static const wgpu::BlendState mix_blend{
        .color = {.operation = wgpu::BlendOperation::Add,
                  .srcFactor = wgpu::BlendFactor::Constant,
                  .dstFactor = wgpu::BlendFactor::OneMinusConstant},
        .alpha = {.operation = wgpu::BlendOperation::Add,
                  .srcFactor = wgpu::BlendFactor::Zero,
                  .dstFactor = wgpu::BlendFactor::One},
    };
    prefilter_pipeline = make_pipeline(device, "fs_prefilter", ChainFormat, nullptr, 1, nullptr);
    if (t.first == 4.0f) {
        prefilter_quarter_pipeline = make_pipeline(device, "fs_prefilter_quarter", ChainFormat, nullptr, 1, nullptr);
    }
    luma_pipeline = make_pipeline(device, "fs_luma", ChainFormat, nullptr, 1, nullptr);
    down_pipeline = make_pipeline(device, "fs_down", ChainFormat, nullptr, 1, nullptr);
    up_pipeline = make_pipeline(device, "fs_up", ChainFormat, &mix_blend, 1, nullptr);
}

/* The sampler and what stands in for a depth or a luma map, once. Render worker. */
void make_stand_ins(const wgpu::Device &device) {
    if (sampler) {
        return;
    }
    const wgpu::SamplerDescriptor sampler_descriptor{
        .label = "skies bloom",
        .addressModeU = wgpu::AddressMode::ClampToEdge,
        .addressModeV = wgpu::AddressMode::ClampToEdge,
        .magFilter = wgpu::FilterMode::Linear,
        .minFilter = wgpu::FilterMode::Linear,
    };
    sampler = device.CreateSampler(&sampler_descriptor);

    /* The depth for the passes that don't read it, and for a frame without one: far. */
    const wgpu::TextureDescriptor texture_descriptor{
        .label = "skies bloom no depth",
        .usage = wgpu::TextureUsage::TextureBinding | wgpu::TextureUsage::CopyDst,
        .size = {1, 1, 1},
        .format = wgpu::TextureFormat::R32Float,
    };
    const wgpu::Texture texture = device.CreateTexture(&texture_descriptor);
    const float texel = aurora::gfx::uses_reversed_z() ? 0.0f : 1.0f;
    const wgpu::TexelCopyTextureInfo destination{.texture = texture};
    const wgpu::TexelCopyBufferLayout data_layout{.bytesPerRow = 4, .rowsPerImage = 1};
    const wgpu::Extent3D extent{1, 1, 1};
    device.GetQueue().WriteTexture(&destination, &texel, sizeof(texel), &data_layout, &extent);
    no_depth = texture.CreateView();

    /* The luma map for the passes that don't read it: black. */
    const wgpu::TextureDescriptor black_descriptor{
        .label = "skies bloom no luma",
        .usage = wgpu::TextureUsage::TextureBinding | wgpu::TextureUsage::CopyDst,
        .size = {1, 1, 1},
        .format = wgpu::TextureFormat::RGBA8Unorm,
    };
    const wgpu::Texture black = device.CreateTexture(&black_descriptor);
    const uint8_t zero[4] = {0, 0, 0, 255};
    const wgpu::TexelCopyTextureInfo black_destination{.texture = black};
    device.GetQueue().WriteTexture(&black_destination, zero, sizeof(zero), &data_layout, &extent);
    no_luma = black.CreateView();
}

/* The composite's pipeline for a layout (look_pipelines.hpp). */
wgpu::RenderPipeline make_composite(const wgpu::Device &device, const aurora::gfx::RenderTargetLayout &layout) {
    /* Screen: src + dst (1 - src), keeping the scene's alpha; the debug views replace. */
    static const wgpu::BlendState screen_blend{
        .color = {.operation = wgpu::BlendOperation::Add,
                  .srcFactor = wgpu::BlendFactor::One,
                  .dstFactor = wgpu::BlendFactor::OneMinusSrc},
        .alpha = {.operation = wgpu::BlendOperation::Add,
                  .srcFactor = wgpu::BlendFactor::Zero,
                  .dstFactor = wgpu::BlendFactor::One},
    };
    static const wgpu::BlendState replace_blend{
        .color = {.operation = wgpu::BlendOperation::Add,
                  .srcFactor = wgpu::BlendFactor::One,
                  .dstFactor = wgpu::BlendFactor::Zero},
        .alpha = {.operation = wgpu::BlendOperation::Add,
                  .srcFactor = wgpu::BlendFactor::Zero,
                  .dstFactor = wgpu::BlendFactor::One},
    };
    return make_pipeline(device, "fs_composite", wgpu::TextureFormat::Undefined,
                         debug_view > 0.0f ? &replace_blend : &screen_blend, layout.sampleCount, &layout);
}

LookPipelines pipelines("bloom", skies_bloom_enabled, make_shaders, make_composite);

/* The chain's levels for a snapshot of this size: 1/first of it, then halving. */
void size_levels(const wgpu::Device &device, uint32_t width, uint32_t height, uint32_t first, uint32_t count) {
    uint32_t w = std::max(1u, (width + first - 1) / first), h = std::max(1u, (height + first - 1) / first);
    if (count == level_count && levels[0].width == w && levels[0].height == h) {
        return;
    }
    level_count = count;
    uint32_t lw = width, lh = height;
    for (Level &map : luma_maps) {
        lw = std::max(1u, (lw + 7) / 8);
        lh = std::max(1u, (lh + 7) / 8);
        const wgpu::TextureDescriptor descriptor{
            .label = "skies bloom luma",
            .usage = wgpu::TextureUsage::RenderAttachment | wgpu::TextureUsage::TextureBinding,
            .size = {lw, lh, 1},
            .format = ChainFormat,
        };
        map.texture = device.CreateTexture(&descriptor);
        map.view = map.texture.CreateView();
        map.width = lw;
        map.height = lh;
    }
    for (uint32_t i = 0; i < count; i++) {
        const wgpu::TextureDescriptor descriptor{
            .label = "skies bloom",
            .usage = wgpu::TextureUsage::RenderAttachment | wgpu::TextureUsage::TextureBinding,
            .size = {w, h, 1},
            .format = ChainFormat,
        };
        levels[i].texture = device.CreateTexture(&descriptor);
        levels[i].view = levels[i].texture.CreateView();
        levels[i].width = w;
        levels[i].height = h;
        w = std::max(1u, (w + 1) / 2);
        h = std::max(1u, (h + 1) / 2);
    }
}

void run_pass(const wgpu::Device &device, const wgpu::CommandEncoder &cmd, const char *name,
              const wgpu::RenderPipeline &pipeline, const wgpu::TextureView &source, const wgpu::TextureView &depth,
              const wgpu::TextureView &local, const wgpu::TextureView &cells, const Level &target, const wgpu::Buffer &uniforms,
              uint32_t offset, bool load, float blend_constant) {
    const wgpu::RenderPassColorAttachment attachment{
        .view = target.view,
        .loadOp = load ? wgpu::LoadOp::Load : wgpu::LoadOp::Clear,
        .storeOp = wgpu::StoreOp::Store,
        .clearValue = {0.0, 0.0, 0.0, 1.0},
    };
    const wgpu::RenderPassDescriptor descriptor{
        .label = name,
        .colorAttachmentCount = 1,
        .colorAttachments = &attachment,
        .timestampWrites = aurora::webgpu::gpu_prof::pass_writes(name), /* null unless AURORA_GPU_TIMES is set */
    };
    const wgpu::RenderPassEncoder pass = cmd.BeginRenderPass(&descriptor);
    const wgpu::BindGroupEntry entries[] = {
        {.binding = 0, .textureView = source},
        {.binding = 1, .sampler = sampler},
        {.binding = 2, .buffer = uniforms, .offset = offset, .size = UniformSize},
        {.binding = 3, .textureView = depth},
        {.binding = 4, .textureView = local},
        {.binding = 5, .textureView = cells},
    };
    const wgpu::BindGroupDescriptor group_descriptor{
        .label = "skies bloom", .layout = bind_layout, .entryCount = 6, .entries = entries};
    const wgpu::BindGroup group = device.CreateBindGroup(&group_descriptor);
    pass.SetPipeline(pipeline);
    pass.SetBindGroup(0, group);
    if (load) {
        const wgpu::Color constant{blend_constant, blend_constant, blend_constant, blend_constant};
        pass.SetBlendConstant(&constant);
    }
    pass.Draw(3);
    pass.End();
}

/* Encoder task: the threshold, the downsamples and the upsamples. Render worker. */
void blur(const aurora::gfx::EncoderTaskContext &ctx, const wgpu::CommandEncoder &cmd, const void *payload, size_t,
          void *) {
    Chain chain;
    memcpy(&chain, payload, sizeof(chain));
    Views scene;
    {
        std::lock_guard lock(slot_mutex);
        scene = std::move(slot_views[chain.slot]);
        slot_views[chain.slot] = {};
    }
    result = {};
    if (!scene.color || !pipelines.shared_ready(ctx.device)) {
        return;
    }
    make_stand_ins(ctx.device);
    size_levels(ctx.device, chain.width, chain.height, chain.quarter ? 4 : 2, chain.levels);
    run_pass(ctx.device, cmd, "Bloom luma", luma_pipeline, scene.color, no_depth, no_luma, no_luma, luma_maps[0],
             ctx.uniformBuffer, chain.luma[0], false, 0.0f);
    run_pass(ctx.device, cmd, "Bloom luma", luma_pipeline, luma_maps[0].view, no_depth, no_luma, no_luma, luma_maps[1],
             ctx.uniformBuffer, chain.luma[1], false, 0.0f);
    /* Debug view 3 (the distance) is fs_prefilter's. */
    const bool quarter_filter = chain.quarter && debug_view != 3.0f;
    run_pass(ctx.device, cmd, "Bloom prefilter", quarter_filter ? prefilter_quarter_pipeline : prefilter_pipeline,
             scene.color, scene.depth ? scene.depth : no_depth, luma_maps[1].view, luma_maps[0].view, levels[0],
             ctx.uniformBuffer, chain.down[0], false, 0.0f);
    /* Debug views 2 and 3 show the first level as the prefilter left it. */
    if (chain.raw) {
        result = levels[0].view;
        return;
    }
    for (uint32_t i = 1; i < chain.levels; i++) {
        run_pass(ctx.device, cmd, "Bloom down", down_pipeline, levels[i - 1].view, no_depth, no_luma, no_luma, levels[i],
                 ctx.uniformBuffer, chain.down[i], false, 0.0f);
    }
    for (uint32_t i = chain.levels - 1; i-- > 0;) {
        /* Without a half-size level the quarter-size one takes its share too, so that every
         * wider level keeps the share it has with one. */
        const float scatter = i == 0 && chain.quarter ? chain.scatter * chain.scatter : chain.scatter;
        run_pass(ctx.device, cmd, "Bloom up", up_pipeline, levels[i + 1].view, no_depth, no_luma, no_luma, levels[i],
                 ctx.uniformBuffer, chain.up[i], true, scatter);
    }
    result = levels[0].view;
}

/* Custom draw: the bloom over the scene. Render worker. */
void composite(const aurora::gfx::DrawContext &ctx, const wgpu::RenderPassEncoder &pass, const void *payload, size_t,
               void *) {
    Composite c;
    memcpy(&c, payload, sizeof(c));
    if (!result) {
        return;
    }
    const wgpu::RenderPipeline pipeline = pipelines.drawing_for(ctx.device, ctx.layout);
    if (!pipeline) {
        return;
    }
    const wgpu::BindGroupEntry entries[] = {
        {.binding = 0, .textureView = result},
        {.binding = 1, .sampler = sampler},
        {.binding = 2, .buffer = ctx.uniformBuffer, .offset = c.uniforms.offset, .size = UniformSize},
        {.binding = 3, .textureView = no_depth},
        {.binding = 4, .textureView = no_luma},
        {.binding = 5, .textureView = no_luma},
    };
    const wgpu::BindGroupDescriptor descriptor{
        .label = "skies bloom", .layout = bind_layout, .entryCount = 6, .entries = entries};
    const wgpu::BindGroup group = ctx.device.CreateBindGroup(&descriptor);
    pass.SetPipeline(pipeline);
    pass.SetBindGroup(0, group);
    pass.SetViewport(0.0f, 0.0f, c.width, c.height, 0.0f, 1.0f);
    pass.SetScissorRect(0, 0, uint32_t(c.width), uint32_t(c.height));
    pass.Draw(3);
}

/* Game thread. The last perspective projection's depth row and far plane, for the pass's
 * uniforms. */
float proj_m22, proj_m23;

aurora::gfx::Range push_params(float texel_x, float texel_y, float width, float height, bool cells = false) {
    const float far = proj_m22 != 0.0f ? proj_m23 / proj_m22 : 10000.0f;
    const float params[20] = {
        texel_x, texel_y, width, height,
        t.threshold, t.knee, t.white, t.adapt,
        t.intensity, debug_view, t.pivot, cells ? 1.0f : 0.0f,
        proj_m22, proj_m23, aurora::gfx::uses_reversed_z() ? 1.0f : 0.0f, 0.0f,
        t.near, t.far, t.sky, far,
    };
    return aurora::gfx::push_uniform(reinterpret_cast<const uint8_t *>(params), sizeof(params));
}

} // namespace

extern "C" int skies_bloom_configure(const char *mode) {
    if (mode == nullptr || strcmp(mode, "subtle") == 0) {
        t = SubtlePreset;
    } else if (strcmp(mode, "dreamy") == 0) {
        t = DreamyPreset;
    } else {
        skies_log(SKIES_LOG_ERROR, MODULE, "--bloom=%s: expected subtle or dreamy", mode);
        return 0;
    }
    if (skies_handheld()) {
        t.first = 4.0f;
    }
    if (const char *view = getenv("SKIES_BLOOM_DEBUG")) {
        debug_view = float(atoi(view));
    }
    survey = getenv("SKIES_BLOOM_SURVEY") != nullptr;
    if (const char *tune = getenv("SKIES_BLOOM")) {
        std::string list = tune;
        size_t start = 0;
        while (start < list.size()) {
            size_t end = list.find(',', start);
            if (end == std::string::npos) {
                end = list.size();
            }
            const std::string item = list.substr(start, end - start);
            const size_t eq = item.find('=');
            bool known = false;
            if (eq != std::string::npos) {
                for (const Tunable &tunable : tunables) {
                    if (item.compare(0, eq, tunable.name) == 0 && strlen(tunable.name) == eq) {
                        t.*tunable.field = strtof(item.c_str() + eq + 1, nullptr);
                        known = true;
                    }
                }
            }
            if (!known) {
                skies_log(SKIES_LOG_WARNING, MODULE, "SKIES_BLOOM: ignored %s", item.c_str());
            }
            start = end + 1;
        }
    }
    t.levels = std::clamp(std::round(t.levels), 1.0f, float(MaxLevels - 1));
    t.first = t.first >= 4.0f ? 4.0f : 2.0f;
    t.scatter = std::clamp(t.scatter, 0.0f, 1.0f);
    enabled = true;
    skies_log(SKIES_LOG_INFO, MODULE,
              "bloom %s: threshold %.2f, knee %.2f, white %.2f, adapt %.2f over %.2f, intensity %.2f, scatter %.2f, %d levels from 1/%d size, "
              "far scene %.2f from %.4f to %.4f of the far plane%s",
              mode != nullptr ? mode : "subtle", t.threshold, t.knee, t.white, t.adapt, t.pivot, t.intensity, t.scatter,
              int(t.levels), int(t.first), t.sky, t.near, t.far, debug_view > 0.0f ? " (debug view)" : "");
    return 1;
}

extern "C" void skies_bloom_off(void) { enabled = false; }

extern "C" int skies_bloom_enabled(void) { return enabled; }

/*
 * skies_bloom_scene (port; called by the cel-shading pass, src/features/graphics/cel_shade.cpp).
 * Game: none; runs over the 3D scene before the 2D overlay, as the ink does.
 * In: none.
 * Out: none.
 * Side effects: snapshots the scene's depth (a pass break, unless an earlier pass's copy
 *   still holds), records the blur as an encoder task (another) and the composite as a
 *   custom draw.
 * Confirmed: Mac runs, 2026-11-06 (docs/bloom.md "Testing"): a battle with Pyri and
 *   Wevli, the Nasrad Inn's save crystal, the Lower City, the world map, Crescent
 *   Isle and the telescope, each against the same frames without --bloom; the HUD, text
 *   boxes and minimap draw after it (debug view 1).
 */
extern "C" void skies_bloom_scene(float m22, float m23) {
    if (!enabled) {
        return;
    }
    aurora::gfx::ResolvedTargets snapshot;
    /* The colour is read where the scene was drawn, inside the encoder task: no copy. */
    if (!aurora::gfx::resolve_pass({.color = false, .depth = true}, snapshot)) {
        return;
    }
    snapshot.color = aurora::gfx::scene_color_view(snapshot.width, snapshot.height);
    if (!snapshot.color) {
        return;
    }
    proj_m22 = m22;
    proj_m23 = m23;
    if (task_type == aurora::gfx::InvalidEncoderTask) {
        task_type = aurora::gfx::register_encoder_task_type({.label = "skies bloom", .callback = blur});
        draw_type = aurora::gfx::register_draw_type({.label = "skies bloom", .draw = composite, .colorOnly = true});
    }
    /* The smallest level is the same either way: a chain from a quarter has one fewer. */
    const uint32_t first = uint32_t(t.first), count = uint32_t(t.levels) + (first == 4 ? 0 : 1);
    Chain chain{.width = snapshot.width,
                .height = snapshot.height,
                .levels = count,
                .scatter = t.scatter,
                .raw = debug_view >= 2.0f,
                .quarter = first == 4};
    /* Each pass's source texel: the snapshot's for the first downsample, then each
     * level's, which halve (rounding up) from half or a quarter of the snapshot's size. */
    uint32_t sizes[MaxLevels + 1][2] = {{snapshot.width, snapshot.height}};
    for (uint32_t i = 1; i <= count; i++) {
        const uint32_t step = i == 1 ? first : 2;
        sizes[i][0] = std::max(1u, (sizes[i - 1][0] + step - 1) / step);
        sizes[i][1] = std::max(1u, (sizes[i - 1][1] + step - 1) / step);
    }
    /* The brightness map speaks for the same 2x2 blocks as the quarter-size level's taps where the picture's size is a multiple of
     * its cells'. */
    const bool cells = t.cells > 0.5f && snapshot.width % 8 == 0 && snapshot.height % 8 == 0 && t.white >= 0.0f && t.adapt >= 0.0f;
    for (uint32_t i = 0; i < count; i++) {
        chain.down[i] = push_params(1.0f / float(sizes[i][0]), 1.0f / float(sizes[i][1]), float(sizes[i + 1][0]),
                                    float(sizes[i + 1][1]), i == 0 && cells)
                            .offset;
        /* The upsample into level i reads level i + 1 (sizes[i + 2]). */
        if (i + 1 < count) {
            chain.up[i] = push_params(1.0f / float(sizes[i + 2][0]), 1.0f / float(sizes[i + 2][1]),
                                      float(sizes[i + 1][0]), float(sizes[i + 1][1]))
                              .offset;
        }
    }
    /* The luma maps: 1/8 of the snapshot, then 1/8 of that. */
    const uint32_t luma_w = std::max(1u, (snapshot.width + 7) / 8), luma_h = std::max(1u, (snapshot.height + 7) / 8);
    chain.luma[0] = push_params(1.0f / float(snapshot.width), 1.0f / float(snapshot.height), float(luma_w),
                                float(luma_h))
                        .offset;
    chain.luma[1] = push_params(1.0f / float(luma_w), 1.0f / float(luma_h), float(std::max(1u, (luma_w + 7) / 8)),
                                float(std::max(1u, (luma_h + 7) / 8)))
                        .offset;
    {
        std::lock_guard lock(slot_mutex);
        chain.slot = next_slot++ % Slots;
        slot_views[chain.slot] = {snapshot.color, snapshot.depth};
    }
    if (!aurora::gfx::push_encoder_task(task_type, &chain, sizeof(chain))) {
        return;
    }
    const float width = float(snapshot.width), height = float(snapshot.height);
    const Composite c{
        .uniforms = push_params(1.0f / float(sizes[1][0]), 1.0f / float(sizes[1][1]), width, height),
        .width = width,
        .height = height,
    };
    aurora::gfx::push_custom_draw(draw_type, &c, sizeof(c));
}

/*
 * skies_bloom_note_blend (port; called by GXSetBlendMode's adapter, src/sdk/gx_objects.c).
 * Game: every blend mode switch.
 * In: the mode and its source and destination factors; whether a perspective projection
 *   is loaded.
 * Out: none.
 * Side effects: with SKIES_BLOOM_SURVEY, counts the 3D scene's switches to an additive
 *   blend and logs the frame's count once a frame.
 * Confirmed: debug tooling only.
 */
extern "C" void skies_bloom_note_blend(int mode, int source, int destination, int perspective) {
    if (!survey) {
        return;
    }
    const unsigned frame = skies_vi_frames();
    if (frame != survey_frame) {
        if (additive_switches != 0) {
            skies_log(SKIES_LOG_INFO, MODULE, "survey: frame %u, %u switches to an additive blend in 3D", survey_frame,
                      additive_switches);
        }
        survey_frame = frame;
        additive_switches = 0;
    }
    (void)source;
    if (perspective && mode == 1 /* GX_BM_BLEND */ && destination == 1 /* GX_BL_ONE */) {
        additive_switches++;
    }
}
