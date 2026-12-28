/*
 * Painterly mode (--valkyria, docs/valkyria.md). Off by default; a port enhancement with
 * no console counterpart, after the look of Valkyria Chronicles' CANVAS engine: the 3D
 * scene as a coloured sketch on paper.
 *
 * One full-screen pass over the 3D scene, from snapshots of the scene colour, depth and
 * view-space normals (aurora::gfx::resolve_pass), replacing the scene colour:
 *
 * - paint: a four-sector Kuwahara filter flattens texture noise into patches of colour
 *   while keeping edges, its brush wider with view distance, so the background is
 *   loosely painted and the foreground crisp;
 * - wash: colour a little desaturated, blacks lifted towards the paper and highlights
 *   washed out to it, as watercolour is;
 * - paper: a fibrous grain over everything;
 * - hatching: diagonal pencil strokes in the shadows, broken into strokes of varying
 *   length, a second, crossing set in the darkest parts;
 * - pencil: the cel-shading pass's edges (depth folds, normal creases; the same cutout and
 *   backdrop hints, docs/cel-shading.md) drawn as grainy graphite lines that wander a
 *   little and lighten where the pencil is lifted;
 * - frame: an uneven border of bare paper round the picture, with a few sketch strokes
 *   across it.
 *
 * It is drawn where the cel-shading outlines are (src/features/graphics/cel_shade.cpp):
 * after the 3D scene and its clouds, stars, rays and bloom, before the 2D overlay, never
 * in an offscreen pass, before the field's display-list pass copies the frame, and again
 * over each picture --fps replays. With --valkyria the cel-shading ink is not drawn (the
 * pencil replaces it); its light bands still are.
 *
 * SKIES_VALKYRIA="name=value,..." overrides the constants (the tunables table) for
 * tuning; the log line "painterly: ..." (module skies::paint) prints the settings in use.
 */

#include <aurora/gfx.h>
#include <aurora/gfx.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

extern "C" {
#include "platform.h"
}

#define MODULE "skies::paint"

namespace {

bool enabled;

struct Tunables {
    float paint;  /* the Kuwahara filter's sample spacing, in pixels at 480 lines (0: no paint) */
    float depth;  /* how much wider the brush gets in the distance (1: twice as wide) */
    float desat;  /* how much colour is taken out, 0 to 1 */
    float wash;   /* how much of the paper shows through highlights, 0 to 1 */
    float lift;   /* how far blacks are lifted towards the paper, 0 to 1 */
    float grain;  /* the paper grain's depth, 0 to 1 */
    float hatch;  /* the hatching's darkness, 0 to 1 */
    float shade;  /* the brightness under which hatching starts, 0 to 1 */
    float lines;  /* the pencil's darkness, 0 to 1 */
    float frame;  /* the paper border's width, as a fraction of the picture's height */
    float anchor; /* how the paper follows the camera's turn: 1 with it, 0 fixed on the screen */
};

constexpr Tunables Preset = {
    .paint = 0.75f, .depth = 0.0f, .desat = 0.25f, .wash = 0.3f, .lift = 0.12f, .grain = 0.08f,
    .hatch = 0.25f, .shade = 0.42f, .lines = 1.0f, .frame = 0.045f, .anchor = 1.0f,
};
Tunables t = Preset;

struct Tunable {
    const char *name;
    float Tunables::*field;
};
const Tunable tunables[] = {
    {"paint", &Tunables::paint}, {"depth", &Tunables::depth}, {"desat", &Tunables::desat},
    {"wash", &Tunables::wash},   {"lift", &Tunables::lift},   {"grain", &Tunables::grain},
    {"hatch", &Tunables::hatch}, {"shade", &Tunables::shade}, {"lines", &Tunables::lines},
    {"frame", &Tunables::frame}, {"anchor", &Tunables::anchor},
};

constexpr uint32_t UniformSize = 96;

struct Paint {
    uint32_t slot;
    aurora::gfx::Range uniforms;
    float width, height;
};

/* Snapshots waiting for their draw (as the ink's, cel_shade.cpp). */
constexpr uint32_t Slots = 16;
std::mutex slot_mutex;
struct Views {
    wgpu::TextureView color, depth, normal;
};
Views slot_views[Slots];
uint32_t next_slot;

struct Pipeline {
    aurora::gfx::RenderTargetLayout layout;
    wgpu::RenderPipeline pipeline;
};

/* Render worker only. */
std::vector<Pipeline> pipelines;
wgpu::BindGroupLayout bind_layout;
wgpu::ShaderModule module;
wgpu::TextureView no_normals;
wgpu::Sampler smooth_sampler;
aurora::gfx::DrawTypeId draw_type;

const char *const Shader = R"(
struct Params {
    proj: vec4f,   // m22, m23, reversed (0 or 1), scale (render height / 480)
    size: vec4f,   // width, height, fade start, fade end (view distance)
    a: vec4f,      // paint, depth, desat, wash
    b: vec4f,      // lift, grain, hatch, shade
    c: vec4f,      // lines, frame, the paper's anchor (pixels: where the camera's turn has moved it)
    d: vec4f,      // stage: 0 the whole sketch, 1 the scene's half, 2 the paper's half
};
@group(0) @binding(0) var color_tex: texture_2d<f32>;
@group(0) @binding(1) var depth_tex: texture_2d<f32>;
@group(0) @binding(2) var normal_tex: texture_2d<f32>;
@group(0) @binding(3) var<uniform> p: Params;
@group(0) @binding(4) var smooth_samp: sampler;

@vertex
fn vs(@builtin(vertex_index) index: u32) -> @builtin(position) vec4f {
    var corners = array<vec2f, 3>(vec2f(-1.0, -1.0), vec2f(3.0, -1.0), vec2f(-1.0, 3.0));
    return vec4f(corners[index], 0.0, 1.0);
}

fn clamp_px(c: vec2i) -> vec2i {
    return clamp(c, vec2i(0), vec2i(p.size.xy) - vec2i(1));
}

fn color_at(c: vec2i) -> vec3f {
    return textureLoad(color_tex, clamp_px(c), 0).rgb;
}

fn inv_dist(c: vec2i) -> f32 {
    let d = textureLoad(depth_tex, clamp_px(c), 0).r;
    let g = select(d, 1.0 - d, p.proj.z > 0.5);
    if (g >= 1.0) {
        return 0.0;
    }
    return max(-(1.0 - p.proj.x - g) / p.proj.y, 0.0);
}

fn normal_at(c: vec2i) -> vec4f {
    let n = textureLoad(normal_tex, clamp_px(c), 0);
    return vec4f(n.xyz * 2.0 - 1.0, n.w);
}

fn is_cutout(w: f32) -> bool { return w > 0.15 && w < 0.5; }
fn is_backdrop(w: f32) -> bool { return w > 0.5 && w < 0.85; }
fn has_normal(w: f32) -> bool { return w > 0.85; }
fn unit(n: vec3f) -> vec3f { return n / max(length(n), 1e-4); }

fn luma(c: vec3f) -> f32 { return dot(c, vec3f(0.299, 0.587, 0.114)); }

// Value noise and its sum over octaves, in any units.
// An integer hash (pcg2d) of a lattice point: sin-based hashes lose their randomness on
// the large coordinates the anchored paper reaches.
fn hash2(q: vec2f) -> f32 {
    var v = bitcast<vec2u>(vec2i(q));
    v = v * 1664525u + 1013904223u;
    v.x += v.y * 1664525u;
    v.y += v.x * 1664525u;
    v = v ^ (v >> vec2u(16u));
    v.x += v.y * 1664525u;
    v.y += v.x * 1664525u;
    v = v ^ (v >> vec2u(16u));
    return f32(v.x) * (1.0 / 4294967296.0);
}
fn noise(x: vec2f) -> f32 {
    let i = floor(x);
    let f = fract(x);
    let u = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash2(i), hash2(i + vec2f(1.0, 0.0)), u.x),
               mix(hash2(i + vec2f(0.0, 1.0)), hash2(i + vec2f(1.0, 1.0)), u.x), u.y);
}
fn fbm(x: vec2f) -> f32 {
    var v = 0.0;
    var a = 0.5;
    var q = x;
    for (var i = 0; i < 4; i++) {
        v += a * noise(q);
        q = q * 2.03 + vec2f(17.0, 9.0);
        a *= 0.5;
    }
    return v;
}

// One sector of the Kuwahara filter: mean and variance of a 4x4 block of samples,
// spaced `spacing` pixels apart and filtered, so a spacing over a pixel doesn't weave.
struct Sector { mean: vec3f, variance: f32 };
fn sector(centre: vec2f, dir: vec2f, spacing: f32) -> Sector {
    var sum = vec3f(0.0);
    var sq = vec3f(0.0);
    for (var y = 0; y < 4; y++) {
        for (var x = 0; x < 4; x++) {
            let at = (centre + vec2f(f32(x) * dir.x, f32(y) * dir.y) * spacing) / p.size.xy;
            let s = textureSampleLevel(color_tex, smooth_samp, at, 0.0).rgb;
            sum += s;
            sq += s * s;
        }
    }
    let mean = sum / 16.0;
    let v = sq / 16.0 - mean * mean;
    return Sector(mean, v.r + v.g + v.b);
}

fn kuwahara(centre: vec2f, spacing: f32) -> vec3f {
    var best = sector(centre, vec2f(-1.0, -1.0), spacing);
    let s1 = sector(centre, vec2f(1.0, -1.0), spacing);
    if (s1.variance < best.variance) { best = s1; }
    let s2 = sector(centre, vec2f(-1.0, 1.0), spacing);
    if (s2.variance < best.variance) { best = s2; }
    let s3 = sector(centre, vec2f(1.0, 1.0), spacing);
    if (s3.variance < best.variance) { best = s3; }
    return best.mean;
}

// A set of parallel strokes at an angle (radians): 1 on a stroke, 0 between. q is in
// pixels at 480 lines; strokes are broken into lengths by noise along each stroke.
fn strokes(q: vec2f, angle: f32, period: f32, width: f32, seed: f32) -> f32 {
    let cs = vec2f(cos(angle), sin(angle));
    let across = dot(q, vec2f(-cs.y, cs.x));
    let along = dot(q, cs);
    let id = floor(across / period);
    let phase = abs(fract(across / period) - 0.5) * 2.0;           // 1 mid-stroke, 0 between
    let aa = 1.0 / (period * p.proj.w);
    let line = smoothstep(1.0 - width - aa, 1.0 - width + aa, phase);
    let broken = smoothstep(0.30, 0.45, noise(vec2f(id * 7.31 + seed, along / 9.0 + id * 3.7)));
    let pressure = 0.55 + 0.45 * noise(vec2f(along / 23.0 + seed, id * 1.9));
    return line * broken * pressure;
}

@fragment
fn fs(@builtin(position) pos: vec4f) -> @location(0) vec4f {
    let c = vec2i(pos.xy);
    let scale = p.proj.w;
    // Pixels at the console's 480 lines, on the paper: it slides as the camera turns, so the
    // grain, hatching and pencil texture move with the scene rather than sitting on the
    // screen. The border stays on the screen (it is the page's edge).
    let q = (pos.xy - p.c.zw) / scale;
    let ic = inv_dist(c);
    let nc = normal_at(c);
    let solid = ic > 0.0 && !is_backdrop(nc.w);
    let fog_clear = select(1.0, min(length(nc.xyz), 1.0), has_normal(nc.w) || is_cutout(nc.w));
    let dist = select(1e9, 1.0 / max(ic, 1e-9), ic > 0.0);
    let near = (1.0 - smoothstep(p.size.z, p.size.w, dist)) * fog_clear;

    // Split round the world map's mist strips (skies_scene_overlay): the scene's half
    // (paint, wash, hatching, pencil) goes under the mist, so it veils the pencil with
    // the ship; the paper's half (grain, border, the pencil running on into it) over it.
    let scene_half = p.d.x < 1.5;
    let paper_half = p.d.x < 0.5 || p.d.x > 1.5;

    // Paint: the brush widens into the distance. A little of the unpainted picture is
    // kept, so small things (faces at mid distance, a far ship) keep their marks.
    let original = color_at(c);
    var col = original;
    if (scene_half && p.a.x > 0.0) {
        let far = 1.0 - near;
        let spacing = max(0.75, p.a.x * scale * 0.6 * (1.0 + p.a.y * far));
        col = mix(original, kuwahara(pos.xy, spacing), 0.8);
    }

    // Wash.
    let grain = fbm(q * vec2f(0.9, 0.35)) * 0.6 + fbm(q * 2.7) * 0.4;   // fibres run across
    let paper = vec3f(0.965, 0.95, 0.90) * (1.0 - p.b.y * 0.5 * grain);
    if (scene_half) {
        let l0 = luma(col);
        col = mix(col, vec3f(l0), p.a.z);
        col = mix(col, paper, p.b.x * (1.0 - l0));
        col = mix(col, paper, p.a.w * smoothstep(0.72, 1.0, l0));
    }
    if (paper_half) {
        col *= 1.0 - p.b.y * (grain - 0.5);
    }

    // Hatching in the shadows of solid things, fading with distance and fog.
    let l = luma(col);
    if (scene_half && solid && p.b.z > 0.0 && near > 0.0 && l < p.b.w * 1.6) {
        // Full strokes in the shadows, faint ones over the mid tones (as on Alicia's scarf).
        let dark = max(1.0 - smoothstep(p.b.w * 0.45, p.b.w, l), 0.3 * (1.0 - smoothstep(p.b.w, p.b.w * 1.6, l)));
        let darker = 1.0 - smoothstep(p.b.w * 0.15, p.b.w * 0.5, l);
        let h1 = strokes(q, 1.15, 2.6, 0.28, 0.0) * dark;
        var h2 = 0.0;
        if (darker > 0.0) {
            h2 = strokes(q, 2.45, 3.4, 0.24, 11.0) * darker;
        }
        let h = max(h1, h2 * 0.8) * p.b.z * near;
        col *= 1.0 - h * vec3f(0.82, 0.86, 0.95);
    }

    // Pencil: the cel-shading edges, grainy and wandering a little. Drawn after the frame,
    // so lines run on into the bare paper as in a sketch the colour hasn't reached (as
    // Valkyria's do).
    var ink = 0.0;
    if (ic > 0.0 && !is_backdrop(nc.w) && p.c.x > 0.0) {
        let wobble = vec2f(noise(q / 6.0) - 0.5, noise(q / 6.0 + vec2f(5.2, 1.3)) - 0.5) * 1.6 * scale;
        let cw = clamp_px(c + vec2i(round(wobble)));
        let s = max(1, i32(scale + 0.25));
        let iw = inv_dist(cw);
        let nw = normal_at(cw);
        var edge = 0.0;
        if (iw > 0.0) {
            let cut = is_cutout(nw.w);
            var il = inv_dist(cw + vec2i(-s, 0));
            var ir = inv_dist(cw + vec2i(s, 0));
            var iu = inv_dist(cw + vec2i(0, -s));
            var id = inv_dist(cw + vec2i(0, s));
            if (cut) {
                if (is_cutout(normal_at(cw + vec2i(-s, 0)).w)) { il = iw; }
                if (is_cutout(normal_at(cw + vec2i(s, 0)).w)) { ir = iw; }
                if (is_cutout(normal_at(cw + vec2i(0, -s)).w)) { iu = iw; }
                if (is_cutout(normal_at(cw + vec2i(0, s)).w)) { id = iw; }
            }
            let fold = max(2.0 * iw - il - ir, 2.0 * iw - iu - id) / iw;
            edge = smoothstep(0.025, 0.08, fold);
            if (has_normal(nw.w)) {
                let un = unit(nw.xyz);
                let nr = normal_at(cw + vec2i(s, 0));
                let nd = normal_at(cw + vec2i(0, s));
                var turn = 0.0;
                if (has_normal(nr.w)) { turn = max(turn, 1.0 - dot(un, unit(nr.xyz))); }
                if (has_normal(nd.w)) { turn = max(turn, 1.0 - dot(un, unit(nd.xyz))); }
                edge = max(edge, smoothstep(0.22, 0.38, turn));
            }
        }
        if (edge > 0.0) {
            let tooth = 0.8 + 0.2 * noise(q * 1.7);              // the paper's tooth breaks the line
            let lift = smoothstep(0.2, 0.5, noise(q / 31.0 + vec2f(3.0, 8.0)));  // pencil lifted
            // Cutouts (hanging roots, railings, leaf cards) get a lighter line, or they clutter.
            let cutout_light = select(1.0, 0.5, is_cutout(nw.w));
            ink = edge * tooth * (0.75 + 0.25 * lift) * cutout_light * p.c.x * max(near, 0.35 * fog_clear);
        }
    }

    // Frame: an uneven border of bare paper, wide and soft at the sides, narrow at the top
    // and bottom; the pencil goes on over it at full strength.
    var m = 0.0;
    if (paper_half && p.c.y > 0.0) {
        let h = p.size.y;
        let e = min(min(pos.x, p.size.x - pos.x) * 0.45, min(pos.y, h - pos.y)) / h;
        // Its inner edge at the noise's most (fbm stays under 1): most of the picture is
        // past it and needs none of the noise.
        if (e < 1.8 * (1.45 * p.c.y + 0.006)) {
            let along = (pos.x + pos.y) / h;
            let rough = fbm(vec2f(along * 9.0, e * 3.0)) - 0.5;
            let crack = fbm(pos.xy / (h * 0.012)) - 0.5;
            let border = p.c.y * (1.0 + 0.9 * rough) + 0.012 * crack;
            m = 1.0 - smoothstep(border * 0.5, border * 1.8, e);
            let bare = paper * (1.02 - 0.06 * grain);
            col = mix(col, bare, m);
        }
    }
    // The paper's half alone puts the pencil only where it covered the picture with paper
    // (the scene's half drew it inside, under the mist).
    let pencil = select(ink, ink * m, !scene_half);
    col = mix(col, vec3f(0.20, 0.19, 0.22), clamp(pencil, 0.0, 1.0));

    return vec4f(clamp(col, vec3f(0.0), vec3f(1.0)), 1.0);
}
)";

bool same_layout(const aurora::gfx::RenderTargetLayout &a, const aurora::gfx::RenderTargetLayout &b) {
    if (a.colorAttachmentCount != b.colorAttachmentCount || a.depthStencilFormat != b.depthStencilFormat ||
        a.sampleCount != b.sampleCount) {
        return false;
    }
    for (uint32_t i = 0; i < a.colorAttachmentCount; i++) {
        if (a.colorAttachments[i].format != b.colorAttachments[i].format) {
            return false;
        }
    }
    return true;
}

const wgpu::RenderPipeline &pipeline_for(const wgpu::Device &device, const aurora::gfx::RenderTargetLayout &layout) {
    for (const auto &entry : pipelines) {
        if (same_layout(entry.layout, layout)) {
            return entry.pipeline;
        }
    }
    if (!module) {
        wgpu::ShaderSourceWGSL source;
        source.code = Shader;
        const wgpu::ShaderModuleDescriptor descriptor{.nextInChain = &source, .label = "skies painterly"};
        module = device.CreateShaderModule(&descriptor);

        const wgpu::BindGroupLayoutEntry entries[] = {
            {.binding = 0, .visibility = wgpu::ShaderStage::Fragment,
             .texture = {.sampleType = wgpu::TextureSampleType::Float,
                         .viewDimension = wgpu::TextureViewDimension::e2D}},
            {.binding = 1, .visibility = wgpu::ShaderStage::Fragment,
             .texture = {.sampleType = wgpu::TextureSampleType::UnfilterableFloat,
                         .viewDimension = wgpu::TextureViewDimension::e2D}},
            {.binding = 2, .visibility = wgpu::ShaderStage::Fragment,
             .texture = {.sampleType = wgpu::TextureSampleType::UnfilterableFloat,
                         .viewDimension = wgpu::TextureViewDimension::e2D}},
            {.binding = 3, .visibility = wgpu::ShaderStage::Fragment,
             .buffer = {.type = wgpu::BufferBindingType::Uniform, .minBindingSize = UniformSize}},
            {.binding = 4, .visibility = wgpu::ShaderStage::Fragment,
             .sampler = {.type = wgpu::SamplerBindingType::Filtering}},
        };
        const wgpu::BindGroupLayoutDescriptor layout_descriptor{
            .label = "skies painterly", .entryCount = 5, .entries = entries};
        const wgpu::SamplerDescriptor sampler_descriptor{
            .label = "skies painterly",
            .addressModeU = wgpu::AddressMode::ClampToEdge,
            .addressModeV = wgpu::AddressMode::ClampToEdge,
            .magFilter = wgpu::FilterMode::Linear,
            .minFilter = wgpu::FilterMode::Linear,
        };
        smooth_sampler = device.CreateSampler(&sampler_descriptor);
        bind_layout = device.CreateBindGroupLayout(&layout_descriptor);

        const wgpu::TextureDescriptor texture_descriptor{
            .label = "skies painterly no normals",
            .usage = wgpu::TextureUsage::TextureBinding | wgpu::TextureUsage::CopyDst,
            .size = {1, 1, 1},
            .format = wgpu::TextureFormat::RGBA8Unorm,
        };
        const wgpu::Texture texture = device.CreateTexture(&texture_descriptor);
        const uint8_t texel[4] = {255, 128, 128, 0}; /* no normal, nothing fogged */
        const wgpu::TexelCopyTextureInfo destination{.texture = texture};
        const wgpu::TexelCopyBufferLayout data_layout{.bytesPerRow = 4, .rowsPerImage = 1};
        const wgpu::Extent3D extent{1, 1, 1};
        device.GetQueue().WriteTexture(&destination, texel, sizeof(texel), &data_layout, &extent);
        no_normals = texture.CreateView();
    }

    const wgpu::PipelineLayoutDescriptor pipeline_layout_descriptor{
        .label = "skies painterly", .bindGroupLayoutCount = 1, .bindGroupLayouts = &bind_layout};
    const wgpu::PipelineLayout pipeline_layout = device.CreatePipelineLayout(&pipeline_layout_descriptor);

    /* Replaces the scene colour, keeping its alpha; other attachments untouched. */
    static const wgpu::BlendState replace_blend{
        .color = {.operation = wgpu::BlendOperation::Add,
                  .srcFactor = wgpu::BlendFactor::One,
                  .dstFactor = wgpu::BlendFactor::Zero},
        .alpha = {.operation = wgpu::BlendOperation::Add,
                  .srcFactor = wgpu::BlendFactor::Zero,
                  .dstFactor = wgpu::BlendFactor::One},
    };
    wgpu::ColorTargetState targets[aurora::gfx::MaxColorAttachments];
    for (uint32_t i = 0; i < layout.colorAttachmentCount; i++) {
        targets[i].format = layout.colorAttachments[i].format;
        if (i == aurora::gfx::SceneColorAttachmentIndex) {
            targets[i].blend = &replace_blend;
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
        .label = "skies painterly",
        .layout = pipeline_layout,
        .vertex = {.module = module, .entryPoint = "vs"},
        .primitive = {.topology = wgpu::PrimitiveTopology::TriangleList},
        .depthStencil = layout.depthStencilFormat != wgpu::TextureFormat::Undefined ? &depth : nullptr,
        .multisample = {.count = layout.sampleCount},
        .fragment = &fragment,
    };
    pipelines.push_back({layout, device.CreateRenderPipeline(&descriptor)});
    return pipelines.back().pipeline;
}

void draw(const aurora::gfx::DrawContext &ctx, const wgpu::RenderPassEncoder &pass, const void *payload, size_t,
          void *) {
    Paint paint;
    memcpy(&paint, payload, sizeof(paint));
    Views views;
    {
        std::lock_guard lock(slot_mutex);
        views = std::move(slot_views[paint.slot]);
        slot_views[paint.slot] = {};
    }
    if (!views.color || !views.depth) {
        return;
    }
    const wgpu::RenderPipeline &pipeline = pipeline_for(ctx.device, ctx.layout);
    const wgpu::BindGroupEntry entries[] = {
        {.binding = 0, .textureView = views.color},
        {.binding = 1, .textureView = views.depth},
        {.binding = 2, .textureView = views.normal ? views.normal : no_normals},
        {.binding = 3, .buffer = ctx.uniformBuffer, .offset = paint.uniforms.offset, .size = UniformSize},
        {.binding = 4, .sampler = smooth_sampler},
    };
    const wgpu::BindGroupDescriptor descriptor{
        .label = "skies painterly", .layout = bind_layout, .entryCount = 5, .entries = entries};
    const wgpu::BindGroup group = ctx.device.CreateBindGroup(&descriptor);
    pass.SetPipeline(pipeline);
    pass.SetBindGroup(0, group);
    pass.SetViewport(0.0f, 0.0f, paint.width, paint.height, 0.0f, 1.0f);
    pass.SetScissorRect(0, 0, uint32_t(paint.width), uint32_t(paint.height));
    pass.Draw(3);
}

void read_overrides(void) {
    const char *spec = getenv("SKIES_VALKYRIA");
    if (spec == nullptr) {
        return;
    }
    std::string rest = spec;
    while (!rest.empty()) {
        const size_t comma = rest.find(',');
        const std::string item = rest.substr(0, comma);
        rest = comma == std::string::npos ? "" : rest.substr(comma + 1);
        const size_t equals = item.find('=');
        if (equals == std::string::npos) {
            continue;
        }
        const std::string name = item.substr(0, equals);
        bool known = false;
        for (const Tunable &tunable : tunables) {
            if (name == tunable.name) {
                t.*tunable.field = float(atof(item.c_str() + equals + 1));
                known = true;
            }
        }
        if (!known) {
            skies_log(SKIES_LOG_WARNING, MODULE, "SKIES_VALKYRIA: no tunable %s", name.c_str());
        }
    }
}

/*
 * Where the paper sits (pixels), so it turns with the camera as Valkyria's canvas does,
 * from the view the god rays track (skies_sky_frame; the real clouds use it too) and the
 * projection's focal length. Across: each frame's change of heading (the angle of a
 * world axis across up, right of the view axis) scaled by the cosine of the pitch, added
 * up; a camera looking steeply down turns the picture far less for the same heading change
 * (Noxus's swoop round the deck in battle raced the paper ahead of the deck when the whole
 * heading went across). Up and down: the horizon ahead's screen height. A heading change
 * of more than 20 degrees in a frame is a cut (the battle camera's cuts turn 30 to 60;
 * its fastest whip is about 2 a frame) and adds nothing across. With no view seen yet (a scene
 * without light 0), the paper stays where it was. Walking still slides the paper a
 * little (parallax), as does circling.
 */
void paper_anchor(const float *projection, float height, float out[2]) {
    static float across_px, up_px, last_turn;
    static bool have_turn;
    SkiesSkyFrame sky;
    if (skies_sky_frame(&sky)) {
        auto unit = [](const float *row, float v[3]) {
            const float length = std::sqrt(row[0] * row[0] + row[1] * row[1] + row[2] * row[2]);
            for (int i = 0; i < 3; i++) {
                v[i] = length > 0.0f ? row[i] / length : 0.0f;
            }
        };
        float right[3], back[3];
        unit(&sky.view[0], right); /* view x: screen right */
        unit(&sky.view[8], back);  /* view z: the camera looks down -z */
        const int across = (sky.up_axis + 2) % 3;
        const float turn = std::atan2(right[across], -back[across]);
        const float pitch = std::asin(std::clamp(-back[sky.up_axis] * sky.up_sign, -1.0f, 1.0f));
        /* Pixels are square, so the vertical focal length serves both ways (with
         * --widescreen the game's projection is still the 4:3 one). */
        const float focal = projection[5] * height * 0.5f * t.anchor;
        if (have_turn) {
            float delta = turn - last_turn;
            constexpr float Pi = 3.14159265f;
            delta = delta > Pi ? delta - 2.0f * Pi : delta < -Pi ? delta + 2.0f * Pi : delta;
            if (std::fabs(delta) < 0.35f) {
                /* Kept small, so the noise's lattice coordinates stay exact. */
                across_px = std::fmod(across_px + delta * std::cos(pitch) * focal, 65536.0f);
            }
        }
        last_turn = turn;
        have_turn = true;
        up_px = pitch * focal;
    }
    out[0] = across_px;
    out[1] = up_px;
}

} // namespace

extern "C" int skies_painterly_configure(const char *mode) {
    if (mode != nullptr && strcmp(mode, "sketch") != 0) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--valkyria=%s: expected sketch", mode);
        return 0;
    }
    enabled = true;
    read_overrides();
    /* The pencil reads the same hints as the cel-shading ink. */
    aurora::gfx::set_cutout_hints(true);
    skies_log(SKIES_LOG_INFO, MODULE,
              "painterly: paint %.2f depth %.2f desat %.2f wash %.2f lift %.2f grain %.2f hatch %.2f shade %.2f "
              "lines %.2f frame %.3f anchor %.2f",
              t.paint, t.depth, t.desat, t.wash, t.lift, t.grain, t.hatch, t.shade, t.lines, t.frame, t.anchor);
    return 1;
}

extern "C" void skies_painterly_off(void) {
    enabled = false;
    aurora::gfx::set_cutout_hints(skies_cel_shade_outlines());
}

extern "C" int skies_painterly_enabled(void) {
    return enabled;
}

/*
 * skies_painterly_scene (port; called by the cel-shading pass's hooks, cel_shade.cpp).
 * Game: none; the painterly pass of --valkyria.
 * In: the perspective projection as loaded (4x4, row-major); the stage: the whole sketch
 *   (SKIES_PAINT_WHOLE), or, split round the world map's mist strips (cel_shade.cpp), the
 *   scene's half (paint, wash, hatching, pencil) and later the paper's (grain, border, the
 *   pencil where the border covers the picture).
 * Out: none.
 * Side effects: snapshots aurora's colour, depth and normal targets and queues a
 *   full-screen draw that repaints the scene colour as a sketch on paper. The pencil and
 *   the hatching fade over 15% to 50% of the far plane and with each pixel's fog.
 * Confirmed: Mac runs (docs/valkyria.md).
 */
extern "C" void skies_painterly_scene(const float *projection, int stage) {
    const float m22 = projection[10], m23 = projection[11];
    aurora::gfx::ResolvedTargets snapshot;
    if (!aurora::gfx::resolve_pass({.color = true, .depth = true, .normal = true}, snapshot) || !snapshot.color ||
        !snapshot.depth) {
        return;
    }
    if (draw_type == aurora::gfx::InvalidDrawType) {
        draw_type = aurora::gfx::register_draw_type({.label = "skies painterly", .draw = draw});
    }
    const float scale = std::max(1.0f, float(snapshot.height) / 480.0f);
    const float far = m22 != 0.0f ? m23 / m22 : 10000.0f;
    float anchor[2];
    paper_anchor(projection, float(snapshot.height), anchor);
    const float params[UniformSize / sizeof(float)] = {
        m22, m23, aurora::gfx::uses_reversed_z() ? 1.0f : 0.0f, scale,
        float(snapshot.width), float(snapshot.height), far * 0.15f, far * 0.5f,
        t.paint, t.depth, t.desat, t.wash,
        t.lift, t.grain, t.hatch, t.shade,
        t.lines, t.frame, anchor[0], anchor[1],
        float(stage), 0.0f, 0.0f, 0.0f,
    };
    Paint paint{
        .uniforms = aurora::gfx::push_uniform(reinterpret_cast<const uint8_t *>(params), sizeof(params)),
        .width = float(snapshot.width),
        .height = float(snapshot.height),
    };
    {
        std::lock_guard lock(slot_mutex);
        paint.slot = next_slot++ % Slots;
        slot_views[paint.slot] = {snapshot.color, snapshot.depth, snapshot.normal};
    }
    aurora::gfx::push_custom_draw(draw_type, &paint, sizeof(paint));
}
