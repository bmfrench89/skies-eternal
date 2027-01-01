/*
 * light_beams.cpp: the beams of lamps under the real clouds (docs/real-clouds.md, "Beams of light").
 *
 * The game's beam is a cone of additive strips with a hard far end, and it writes depth: the clouds took it for
 * scenery and left the plain sky's colour behind it, a flat blue-green shape. With the real clouds on, such a model
 * (skies_light_beam: every strip additive, a cone two times as long as it is wide or more) is not drawn. Its lamp,
 * axis, widths and colour come here instead, and after the clouds they are drawn as light in the air: brightest at
 * the lamp, soft at the sides, thinning out to nothing with no end to see, stopped by the scenery it falls on and
 * brighter when it points at the camera.
 *
 * With --fps every picture between ticks draws the beams where they were then, from its own camera (the clouds'
 * picture's). Nothing is written to the game's data. SKIES_BEAMS="name=value,..." overrides the constants;
 * SKIES_BEAMS_TRACE logs each beam model as it is first seen.
 */

#include "light_beams.hpp"

#include <aurora/gfx.h>
#include <aurora/gfx.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <mutex>
#include <string>
#include <vector>

#include "../worldmap/weather.hpp"
#include "look_pipelines.hpp"
#include "real_clouds.hpp"

#define _Static_assert static_assert /* njobject.h is a C header */
extern "C" {
extern float skies_weather_sight(void); /* weather.cpp: how many times as far as the game one sees over the world map */
#include "../../game/include/guest.h"
#include "../../game/include/look_hooks.h"
#include "../../game/include/njobject.h"
#include "../../host/platform.h"
void skies_gx_end(void);        /* src/sdk/gx_draw.c */
int skies_real_clouds_enabled(void);
extern int main_mode;           /* 7: a battle */
extern void *matrix_stack_top;  /* src/engine/render/matrix.c: the matrix in force, 3 rows of 4 */
int skies_list_texture_colour(uint32_t index, float colour[3]); /* src/engine/render/material.c */
extern float model_projection[16]; /* src/engine/render/view.c: 4x4, row-major */
extern int skies_scene_posing;  /* scene_hooks.h */
int skies_light_beams_on;       /* look_hooks.h; set by skies_real_clouds_frame_begin */
}

#define MODULE "skies::beams"

namespace {

struct Tunables {
    float strength; /* how bright a beam is */
    float reach;    /* how far it goes, in lengths of the game's cone */
    float width;    /* and how wide, in widths of it */
    float lamp;     /* how bright the glow round the lamp is */
    float white;    /* how much of the lamp's colour is white */
};
constexpr Tunables Default = {.strength = 0.6f, .reach = 1.9f, .width = 1.0f, .lamp = 0.7f, .white = 0.45f};
Tunables t = Default;
struct Tunable {
    const char *name;
    float Tunables::*field;
};
const Tunable tunables[] = {
    {"strength", &Tunables::strength}, {"reach", &Tunables::reach}, {"width", &Tunables::width},
    {"lamp", &Tunables::lamp},         {"white", &Tunables::white},
};

constexpr int BeamsMost = 12;

/* A beam as its model gives it. In the view while the tick draws, then in the world. */
struct Beam {
    const void *model;
    float lamp[3], axis[3]; /* the axis a unit vector, away from the lamp */
    float length, near_radius, far_radius;
    float colour[3];
    float clear;   /* how much of it the game's fog leaves, where the lamp stands */
    float strength;
    float lens[2]; /* m22 and m23 of the projection it is drawn under, and what it stands on with it */
};

/* What a tick's pictures share: each beam at the tick, and at the one before. */
struct Tick {
    int count;
    Beam now[BeamsMost], before[BeamsMost];
};

/* The shader's: one beam, one instance. */
struct Shown {
    float rect[4];   /* what it covers of the picture, in clip space: left, bottom, right, top */
    float lamp[4];   /* world; length */
    float axis[4];   /* world; radius at the lamp */
    float colour[4]; /* radius at the end */
    float lens[4];   /* as Beam's; clear; strength */
};
constexpr uint32_t ShownSize = uint32_t(sizeof(Shown)) * BeamsMost;

struct Payload {
    aurora::gfx::Range clouds, beams;
    uint32_t slot, count;
    float width, height;
};

bool over_clouds;          /* whether the last scene had clouds, for the beams to be drawn over */
std::vector<Beam> drawing; /* handed over this tick, in the view */
std::vector<Beam> last;    /* the tick before's, in the world */
unsigned last_frame;

constexpr int Slots = 8;
constexpr int Kept = 8;
std::mutex slot_mutex;
struct Views {
    wgpu::TextureView depth, normal;
};
Views slot_views[Slots];
uint32_t next_slot;
Tick kept_ticks[Kept]; /* game thread */
uint32_t next_kept;
aurora::gfx::DrawTypeId draw_type = aurora::gfx::InvalidDrawType;
wgpu::ShaderModule module;
wgpu::BindGroupLayout bind_layout;

const char *const Shader = R"(
struct Beam {
    rect: vec4f,
    lamp: vec4f,   // world; length
    axis: vec4f,   // world, a unit vector; radius at the lamp
    colour: vec4f, // radius at the end
    lens: vec4f,   // m22 and m23 of the projection its ship or tower was drawn under; how much the game's fog leaves; strength
};
@group(0) @binding(0) var depth_tex: texture_2d<f32>;
@group(0) @binding(1) var cloud_tex: texture_2d<f32>; // its alpha: how much light passes the clouds before the scenery
@group(0) @binding(2) var<uniform> p: Params;
@group(0) @binding(3) var<storage, read> st: State;
@group(0) @binding(4) var<uniform> beams: array<Beam, BeamsMost>;
@group(0) @binding(5) var dist_tex: texture_2d<f32>;
@group(0) @binding(6) var normal_tex: texture_2d<f32>;

struct Corner {
    @builtin(position) pos: vec4f,
    @location(0) @interpolate(flat) which: u32,
    @location(1) @interpolate(flat) seen: f32, // how much light the cloud and haze before the lamp let through
};

fn in_view(world: vec3f) -> vec3f {
    let v = (world - p.cam.xyz) * p.row0.w;
    return vec3f(dot(p.row0.xyz, v), dot(p.row1.xyz, v), dot(p.row2.xyz, v));
}

// What the clouds' march found on what stands at the lamp's distance, the tower itself, within a few of its
// pixels. The sky's pixels have the cloud behind the lamp in them.
fn lamp_seen(lamp: vec3f) -> f32 {
    let v = in_view(lamp);
    if (v.z > -1e-3) {
        return 1.0;
    }
    let lo = vec2i(textureDimensions(cloud_tex));
    let ndc = vec2f(v.x * p.proj.x + v.z * p.proj.z, v.y * p.proj.y + v.z * p.proj.w) / -v.z;
    let at = vec2i((ndc * vec2f(0.5, -0.5) + 0.5) * vec2f(lo));
    var sum = 0.0;
    var count = 0.0;
    var least = 0.0;
    for (var y = -3; y <= 5; y++) {
        for (var x = -3; x <= 3; x++) {
            let c = at + vec2i(x, y);
            if (any(c < vec2i(0)) || any(c >= lo)) {
                continue;
            }
            let a = textureLoad(cloud_tex, c, 0).a;
            least = max(least, a);
            if (abs(textureLoad(dist_tex, c, 0).r + v.z) < -0.15 * v.z) {
                sum += a;
                count += 1.0;
            }
        }
    }
    if (count > 0.0) {
        return sum / count;
    }
    return max(least, 0.6); // no tower in sight: at least what is seen past it
}

@vertex
fn vs(@builtin(vertex_index) index: u32, @builtin(instance_index) which: u32) -> Corner {
    var corners = array<vec2f, 6>(vec2f(0.0, 0.0), vec2f(1.0, 0.0), vec2f(0.0, 1.0), vec2f(0.0, 1.0), vec2f(1.0, 0.0),
                                  vec2f(1.0, 1.0));
    let rect = beams[which].rect;
    return Corner(vec4f(mix(rect.xy, rect.zw, corners[index]), 0.0, 1.0), which, lamp_seen(beams[which].lamp.xyz));
}

// How far off a pixel is, read back as the beam's own ship or tower wrote it. The world map draws ships under a
// nearer far plane than the frame's (p.depth), and read with that one a stern 113 units off seemed 125, behind the lamp
// at the bow, whose light shone through the ship.
fn distance_in(lens: vec2f, d: f32) -> f32 {
    let g = select(d, 1.0 - d, p.depth.z > 0.5);
    if (g >= p.misc.y - 2e-7) {
        return 1e30;
    }
    return 1.0 / max(-(1.0 - lens.x - g) / lens.y, 1e-6);
}

// The stretch of a ray from `o` (the cone's tip its origin) along `d` that is in the cone round `a`; k2: the
// square of the cosine of its half angle.
fn in_cone(o: vec3f, d: vec3f, a: vec3f, k2: f32) -> vec2f {
    let da = dot(d, a);
    let oa = dot(o, a);
    let qa = da * da - k2;
    let qb = da * oa - k2 * dot(d, o);
    let qc = oa * oa - k2 * dot(o, o);
    let disc = qb * qb - qa * qc;
    if (abs(qa) < 1e-7 || (disc < 0.0 && qa < 0.0)) {
        return vec2f(1.0, 0.0);
    }
    let root = sqrt(max(disc, 0.0)); // a ray along the cone that meets its tip rounds to a little below 0
    let t0 = min((-qb - root) / qa, (-qb + root) / qa);
    let t1 = max((-qb - root) / qa, (-qb + root) / qa);
    if (qa < 0.0) {
        return select(vec2f(1.0, 0.0), vec2f(t0, t1), oa + da * 0.5 * (t0 + t1) > 0.0);
    }
    return select(vec2f(-1e9, t0), vec2f(t1, 1e9), da > 0.0);
}

@fragment
fn fs(in: Corner) -> @location(0) vec4f {
    let b = beams[in.which];
    let uv = in.pos.xy / p.size.xy;
    let ray = view_ray(uv);
    let d = to_world(ray);
    // What the fog hides wholly stops no light: nobody sees it (distance_seen, in the clouds' part).
    let hidden = lost_in(fog_of(textureLoad(normal_tex, vec2i(in.pos.xy), 0))) >= 1.0;
    let there = select(distance_in(b.lens.xy, textureLoad(depth_tex, vec2i(in.pos.xy), 0).r), 1e30, hidden);
    let far = there / max(-ray.z, 1e-4) / p.row0.w;
    let eye = p.cam.xyz - b.lamp.xyz;
    let a = b.axis.xyz;
    let len = b.lamp.w;
    let near_r = b.axis.w;
    let spread = max(b.colour.w - near_r, 1e-3) / len; // the radius a unit further along
    let back = near_r / spread;                        // from the tip to the lamp
    // The cone's near end stands clear of the tower: from a little behind it, in the lamp room, the light swells
    // to its full, so no flat edge and no gap show beside the lamp.
    let start = -min(2.2 * near_r, 0.7 * back);
    var light = 0.0;
    var part = in_cone(eye + a * back, d, a, 1.0 / (1.0 + spread * spread));
    // Between the lamp and where the light has thinned out.
    let da = dot(d, a);
    let fa = dot(eye, a);
    if (abs(da) > 1e-5) {
        let s0 = (start - fa) / da;
        let s1 = (len - fa) / da;
        part = vec2f(max(part.x, min(s0, s1)), min(part.y, max(s0, s1)));
    } else if (fa < start || fa > len) {
        part = vec2f(1.0, 0.0);
    }
    part = vec2f(max(part.x, 0.0), min(part.y, far));
    if (part.y > part.x) {
        let step = (part.y - part.x) / 12.0;
        for (var i = 0; i < 12; i++) {
            let at = eye + d * (part.x + (f32(i) + 0.5) * step);
            let s = dot(at, a);
            let r = near_r + spread * s;
            let off = at - a * s;
            let side = max(1.0 - dot(off, off) / (r * r), 0.0);
            let left = 1.0 - max(s, 0.0) / len;
            let swell = smoothstep(start, 0.2 * start, s);
            // Per unit of its width, so that a wide place shines no more than a narrow one.
            light += swell * side * left * left * (0.45 + 0.55 * exp(-4.0 * max(s, 0.0) / len)) / r * step;
        }
        // It shines forward: brighter when it comes toward the camera.
        let toward = max(-da, 0.0);
        light *= 0.85 + 1.5 * toward * toward * toward * toward;
    }
    // The glow round the lamp, before what stands behind it only.
    let to = -eye;
    let along = dot(to, d);
    let glow_r = max(near_r * 1.3, min(0.4 * b.colour.w, 3.6 * near_r));
    let miss = length(to - d * along) / glow_r;
    let facing = max(dot(a, normalize(eye)), 0.0);
    // A lamp as wide as a floodlight, looked into from near by, is little haze: the deck's hid the whole picture. The
    // lighthouse's and the ships' are never that large in the view. Nearer yet the game's own stays (looked_into).
    let large = smoothstep(0.05, 0.2, near_r / max(length(eye), 1e-3));
    let clear = smoothstep(-0.6 * glow_r, 0.6 * glow_r, far - along) * step(0.0, along);
    let glow = (0.9 * exp(-9.0 * miss * miss) + 0.35 * exp(-3.0 * miss)) * smoothstep(1.6, 0.8, miss) * clear *
               LampGlow * (0.5 + 1.0 * facing * facing) * (1.0 - 0.9 * large);
    // The game's fog and the clouds' haze take it with the scenery, and it is not there where the scenery isn't.
    let dazzle = 1.0 - large * mix(0.4, 0.94, smoothstep(0.2, 0.7, facing));
    let shown = dazzle * b.lens.z * in.seen * (1.0 - smoothstep(0.75, 1.0, length(eye) * p.row0.w / p.up.w)) * p.look2.x;
    // In the dark a lamp is all there is; at noon it is faint against the sky.
    let dark = 1.0 + 0.3 * (1.0 - smoothstep(0.15, 0.6, luma(st.sky.rgb))) + 0.5 * p.weather.x;
    let white = clamp(0.6 * exp(-6.0 * max(fa + da * 0.5 * (part.x + part.y), 0.0) / len) + glow, 0.0, 1.0);
    let c = mix(b.colour.rgb, vec3f(max(b.colour.r, max(b.colour.g, b.colour.b))), 0.6 * white);
    // Light hides what is behind it a little, or by day it would not show against the white cloud at all.
    let bright = 1.0 - exp(-(light * Strength + glow) * shown * dark * b.lens.w);
    return vec4f(c * bright, bright * 0.85);
}
)";

wgpu::BindGroupLayoutEntry texture_entry(uint32_t binding) {
    wgpu::BindGroupLayoutEntry entry{.binding = binding,
                                     .visibility = wgpu::ShaderStage::Vertex | wgpu::ShaderStage::Fragment};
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
        buffer_entry(4, wgpu::BufferBindingType::Uniform, ShownSize),
        texture_entry(5),
        texture_entry(6),
    };
    const wgpu::BindGroupLayoutDescriptor layout{
        .label = "skies beams", .entryCount = std::size(entries), .entries = entries};
    bind_layout = device.CreateBindGroupLayout(&layout);
    const std::string code = "const BeamsMost = " + std::to_string(BeamsMost) + ";\nconst LampGlow = " +
                             std::to_string(t.lamp) + ";\nconst Strength = " + std::to_string(t.strength) +
                             ";\n" + skies_real_clouds_shader_common() + Shader;
    wgpu::ShaderSourceWGSL source;
    source.code = code.c_str();
    const wgpu::ShaderModuleDescriptor descriptor{.nextInChain = &source, .label = "skies beams"};
    module = device.CreateShaderModule(&descriptor);
}

wgpu::RenderPipeline make_drawing(const wgpu::Device &device, const aurora::gfx::RenderTargetLayout &layout) {
    const wgpu::PipelineLayoutDescriptor layout_descriptor{
        .label = "skies beams", .bindGroupLayoutCount = 1, .bindGroupLayouts = &bind_layout};
    /* Premultiplied, as the weather's: mostly light added, a little of what is behind it hidden. */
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
    const wgpu::RenderPipelineDescriptor descriptor{
        .label = "skies beams",
        .layout = device.CreatePipelineLayout(&layout_descriptor),
        .vertex = {.module = module, .entryPoint = "vs"},
        .primitive = {.topology = wgpu::PrimitiveTopology::TriangleList},
        .depthStencil = layout.depthStencilFormat != wgpu::TextureFormat::Undefined ? &depth : nullptr,
        .multisample = {.count = layout.sampleCount},
        .fragment = &fragment,
    };
    return device.CreateRenderPipeline(&descriptor);
}

LookPipelines pipelines("beams", skies_real_clouds_enabled, make_shared, make_drawing);

/* The draw. Render worker, after the picture's clouds. */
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
    const wgpu::TextureView cloud = skies_real_clouds_marched(), distance = skies_real_clouds_marched_to();
    if (!views.depth || !views.normal || !state || !cloud || !distance || !pipelines.shared_ready(ctx.device)) {
        return;
    }
    const wgpu::RenderPipeline pipeline = pipelines.drawing_for(ctx.device, ctx.layout);
    if (!pipeline) {
        return;
    }
    const wgpu::BindGroupEntry entries[] = {
        {.binding = 0, .textureView = views.depth},
        {.binding = 1, .textureView = cloud},
        {.binding = 2, .buffer = ctx.uniformBuffer, .offset = payload.clouds.offset, .size = CloudUniformSize},
        {.binding = 3, .buffer = state, .size = CloudStateSize},
        {.binding = 4, .buffer = ctx.uniformBuffer, .offset = payload.beams.offset, .size = ShownSize},
        {.binding = 5, .textureView = distance},
        {.binding = 6, .textureView = views.normal},
    };
    const wgpu::BindGroupDescriptor descriptor{
        .label = "skies beams", .layout = bind_layout, .entryCount = std::size(entries), .entries = entries};
    pass.SetPipeline(pipeline);
    pass.SetBindGroup(0, ctx.device.CreateBindGroup(&descriptor));
    pass.SetViewport(0.0f, 0.0f, payload.width, payload.height, 0.0f, 1.0f);
    pass.SetScissorRect(0, 0, uint32_t(payload.width), uint32_t(payload.height));
    pass.Draw(6, payload.count);
}

float dot(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

/*
 * cover (port; from submit).
 * Game: none.
 * In: the picture's clouds' uniforms, a beam (its reach and radii in it), and the rectangle to fill.
 * Out: whether any of it can be on the picture.
 * Side effects: none.
 *
 * The rectangle holds the balls round the lamp's glow and the beam's end; the cone between them is in it too.
 * All of the picture when either reaches the camera's plane.
 */
bool cover(const float *clouds, const Shown &beam, float rect[4]) {
    const float scale = clouds[15];
    const float *rows[3] = {&clouds[12], &clouds[16], &clouds[20]};
    rect[0] = rect[1] = 1.0f;
    rect[2] = rect[3] = -1.0f;
    int behind = 0;
    for (const bool end : {false, true}) {
        const float radius = scale * (end ? beam.colour[3] : std::max(3.6f * beam.axis[3], 0.7f * beam.colour[3]));
        float from[3], view[3];
        for (int c = 0; c < 3; c++) {
            from[c] = (beam.lamp[c] + (end ? beam.axis[c] * beam.lamp[3] : 0.0f) - clouds[24 + c]) * scale;
        }
        for (int c = 0; c < 3; c++) {
            view[c] = dot(rows[c], from);
        }
        const float nearest = -view[2] - radius;
        if (nearest <= 1.0f) {
            behind += -view[2] + radius <= 0.0f;
            rect[0] = rect[1] = -1.0f;
            rect[2] = rect[3] = 1.0f;
            continue;
        }
        const float x = (view[0] * clouds[0] + view[2] * clouds[2]) / -view[2];
        const float y = (view[1] * clouds[1] + view[2] * clouds[3]) / -view[2];
        const float wide = radius * clouds[0] / nearest * (1.0f + std::fabs(x) / clouds[0]);
        const float high = radius * clouds[1] / nearest * (1.0f + std::fabs(y) / clouds[1]);
        rect[0] = std::min(rect[0], x - wide);
        rect[1] = std::min(rect[1], y - high);
        rect[2] = std::max(rect[2], x + wide);
        rect[3] = std::max(rect[3], y + high);
    }
    for (int i = 0; i < 4; i++) {
        rect[i] = std::clamp(rect[i], -1.0f, 1.0f);
    }
    return behind < 2 && rect[0] < rect[2] && rect[1] < rect[3];
}

/*
 * submit (port; from skies_light_beams_scene and beams_again).
 * Game: none.
 * In: the tick's beams, and how far the picture is from the tick (in ticks: 0 the tick, -1 the one before).
 * Out: none.
 * Side effects: snapshots aurora's depth and normal targets and queues the draw, from the camera the picture's clouds were drawn
 *   from. Game thread.
 */
void submit(const Tick &tick, float off) {
    const float *clouds = skies_real_clouds_picture();
    if (clouds == nullptr) {
        return;
    }
    Shown shown[BeamsMost] = {};
    uint32_t count = 0;
    for (int i = 0; i < tick.count; i++) {
        const Beam &now = tick.now[i], &before = tick.before[i];
        Shown &to = shown[count];
        float axis[3];
        for (int c = 0; c < 3; c++) {
            to.lamp[c] = now.lamp[c] + off * (now.lamp[c] - before.lamp[c]);
            axis[c] = now.axis[c] + off * (now.axis[c] - before.axis[c]);
            to.colour[c] = now.colour[c];
        }
        const float length = std::sqrt(dot(axis, axis));
        for (int c = 0; c < 3; c++) {
            to.axis[c] = length > 1e-3f ? axis[c] / length : now.axis[c];
        }
        to.lens[0] = now.lens[0];
        to.lens[1] = now.lens[1];
        to.lens[3] = now.strength;
        to.lens[2] = now.clear + off * (now.clear - before.clear);
        to.lamp[3] = now.length * t.reach;
        to.axis[3] = now.near_radius * t.width;
        to.colour[3] = (now.near_radius + (now.far_radius - now.near_radius) * t.reach) * t.width;
        count += to.lens[2] > 0.01f && cover(clouds, to, to.rect);
    }
    if (count == 0) {
        return;
    }
    aurora::gfx::ResolvedTargets snapshot;
    if (!aurora::gfx::resolve_pass({.color = false, .depth = true, .normal = true}, snapshot) || !snapshot.depth ||
        !snapshot.normal) {
        return;
    }
    if (draw_type == aurora::gfx::InvalidDrawType) {
        draw_type = aurora::gfx::register_draw_type({.label = "skies beams", .draw = draw, .colorOnly = true});
    }
    Payload payload{
        .clouds = aurora::gfx::push_uniform(reinterpret_cast<const uint8_t *>(clouds), CloudUniformSize),
        .beams = aurora::gfx::push_uniform(reinterpret_cast<const uint8_t *>(shown), ShownSize),
        .count = count,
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

/* The beams of a picture replayed from the tick (--fps, photo mode; an aurora_replay_mark callback, game
 * thread). In a tick the replay takes for a camera cut they stand where the tick has them. */
void beams_again(const void *data, size_t size) {
    uint32_t kept;
    if (size != sizeof(kept) || aurora::gfx::is_offscreen()) {
        return;
    }
    memcpy(&kept, data, sizeof(kept));
    submit(kept_ticks[kept % Kept], aurora_replay_stats()->cut ? 0.0f : skies_frame_rate_step_clock()->motion - 1.0f);
}

/* Whether every strip of a model adds its colour to the picture (the blend chunk or the material's own bits: to
 * what is there, one), the last material's own colour, and the last texture's word (-1: none). */
bool all_additive(const int16_t *at, float colour[3], int &texture) {
    bool additive = false, any = false;
    for (int chunks = 0; (*at & 0xFF) != 0xFF; chunks++) {
        const int word = uint16_t(*at++), type = word & 0xFF;
        if (chunks > 64) {
            return false;
        }
        if (type < 8) {
            if (type == 4 || type == 5) {
                return false;
            }
            if (type == 1) {
                additive = ((word >> 8) & 7) == 1;
            }
        } else if (type < 0x10) {
            texture = uint16_t(*at++);
        } else if (type < 0x40) {
            const int size = uint16_t(*at++);
            additive = ((word >> 8) & 7) == 1;
            if ((type & 1) != 0 && type < 0x18) {
                /* Halfwords of green and blue, then red and alpha (material_apply_material_chunk). */
                colour[0] = float(uint16_t(at[1]) >> 8) / 255.0f;
                colour[1] = float(at[0] & 0xFF) / 255.0f;
                colour[2] = float(uint16_t(at[0]) >> 8) / 255.0f;
            }
            at += size;
        } else {
            if (!additive || (word & 0x800) == 0) {
                return false;
            }
            any = true;
            at += 1 + uint16_t(*at);
        }
    }
    return any;
}

struct Point {
    float at[3];
};

/* The points at one end of a beam: their middle, and how far the farthest is from it. */
float end_of(const Point *points, int count, const float *axis, float from, float to, float middle[3]) {
    float radius = 0.0f;
    int found = 0;
    middle[0] = middle[1] = middle[2] = 0.0f;
    for (int i = 0; i < count; i++) {
        const float s = dot(points[i].at, axis);
        if (s >= from && s <= to) {
            found++;
            for (int c = 0; c < 3; c++) {
                middle[c] += points[i].at[c];
            }
        }
    }
    for (int c = 0; c < 3; c++) {
        middle[c] /= float(std::max(found, 1));
    }
    for (int i = 0; i < count; i++) {
        const float s = dot(points[i].at, axis);
        if (s >= from && s <= to) {
            const float off[3] = {points[i].at[0] - middle[0], points[i].at[1] - middle[1], points[i].at[2] - middle[2]};
            radius = std::max(radius, std::sqrt(dot(off, off)));
        }
    }
    return radius;
}

/*
 * read_beam (port; from skies_light_beam).
 * Game: none.
 * In: a model all of whose strips are additive, under the matrix in force; the beam's colour is its material's.
 * Out: whether it is a cone at least twice as long as its wide end; the beam, in the view.
 * Side effects: none.
 */
bool read_beam(const NjChunkModel *model, Beam &beam) {
    constexpr int PointsMost = 128;
    static Point points[PointsMost];
    int count = 0;
    float middle[3] = {};
    float brightest = 0.0f, vertex_colour[3] = {1.0f, 1.0f, 1.0f};
    const float *m = static_cast<const float *>(matrix_stack_top);
    const uint32_t *list = static_cast<const uint32_t *>(HOST(model->vlist));
    for (int chunks = 0; (list[0] & 0xFF) != 0xFF; chunks++) {
        const uint32_t type = list[0] & 0xFF, words = list[0] >> 16, here = list[1] >> 16;
        const uint32_t each = here > 0 ? (words - 1) / here : 0;
        if (type < 0x20 || type >= 0x38 || each < 3 || count + here > PointsMost || chunks > 16) {
            return false;
        }
        const float *from = reinterpret_cast<const float *>(list + 2);
        for (uint32_t i = 0; i < here; i++, from += each) {
            float *to = points[count++].at;
            for (int c = 0; c < 3; c++) {
                to[c] = m[c * 4] * from[0] + m[c * 4 + 1] * from[1] + m[c * 4 + 2] * from[2] + m[c * 4 + 3];
                middle[c] += to[c];
            }
            if (type == 0x23 || type == 0x2A) {
                uint32_t argb;
                memcpy(&argb, from + (type == 0x23 ? 3 : 6), sizeof(argb));
                const float colour[3] = {float(argb >> 16 & 0xFF) / 255.0f, float(argb >> 8 & 0xFF) / 255.0f,
                                         float(argb & 0xFF) / 255.0f};
                const float bright = colour[0] + colour[1] + colour[2] + float(argb >> 24) / 255.0f;
                if (bright > brightest) {
                    brightest = bright;
                    memcpy(vertex_colour, colour, sizeof(colour));
                }
            }
        }
        list += words + 1;
    }
    if (count < 5) {
        return false;
    }
    /* Its long axis: the direction its points spread most along. */
    float spread[3][3] = {};
    for (int c = 0; c < 3; c++) {
        middle[c] /= float(count);
    }
    for (int i = 0; i < count; i++) {
        for (int a = 0; a < 3; a++) {
            for (int b = 0; b < 3; b++) {
                spread[a][b] += (points[i].at[a] - middle[a]) * (points[i].at[b] - middle[b]);
            }
        }
    }
    float axis[3] = {spread[0][0], spread[1][1], spread[2][2]};
    const int largest = int(std::max_element(axis, axis + 3) - axis);
    memcpy(axis, spread[largest], sizeof(axis));
    for (int turn = 0; turn < 24; turn++) {
        const float next[3] = {dot(spread[0], axis), dot(spread[1], axis), dot(spread[2], axis)};
        const float length = std::sqrt(dot(next, next));
        if (!(length > 0.0f)) {
            return false;
        }
        for (int c = 0; c < 3; c++) {
            axis[c] = next[c] / length;
        }
    }
    float first = 1e30f, end = -1e30f;
    for (int i = 0; i < count; i++) {
        const float s = dot(points[i].at, axis);
        first = std::min(first, s);
        end = std::max(end, s);
    }
    const float length = end - first;
    float ends[2][3];
    const float radii[2] = {end_of(points, count, axis, first, first + 0.15f * length, ends[0]),
                            end_of(points, count, axis, end - 0.15f * length, end, ends[1])};
    const int lamp = radii[0] <= radii[1] ? 0 : 1;
    const float narrow = radii[lamp], wide = radii[1 - lamp];
    float along[3];
    for (int c = 0; c < 3; c++) {
        beam.lamp[c] = ends[lamp][c];
        along[c] = ends[1 - lamp][c] - ends[lamp][c];
    }
    beam.length = std::sqrt(dot(along, along));
    if (!(beam.length > 4.0f * narrow) || !(beam.length > 2.0f * wide) || !(wide > 1.4f * narrow)) {
        return false;
    }
    for (int c = 0; c < 3; c++) {
        beam.axis[c] = along[c] / beam.length;
        beam.colour[c] *= vertex_colour[c];
    }
    beam.near_radius = std::max(narrow, 0.01f * beam.length);
    beam.far_radius = wide;
    return true;
}

/* The lamp's light in its brightest colour, part of it white. A white one stays white: the searchlights of Alfonso's ship
 * and the deck's floodlights are, and were yellow while a white lamp was taken for a warm one (Mac, 2026-12-26, 9c41d770). */
void lamp_colour(float colour[3]) {
    const float most = std::max({colour[0], colour[1], colour[2]});
    const bool plain = most < 0.05f;
    for (int c = 0; c < 3; c++) {
        colour[c] = plain ? 1.0f : colour[c] / most + (1.0f - colour[c] / most) * t.white;
    }
    if (!plain && colour[2] < 0.9f && colour[0] >= colour[1]) {
        colour[1] = std::min(colour[1], 0.96f); /* against a blue sky a pure yellow light looks green */
    }
}

/* How much the game's fog, as it stands for the draws now, covers of what is that far off. */
float fog_at(float distance) {
    float projection[16], fog[6];
    skies_scene_view_now(projection, fog);
    const int type = int(fog[0]) & 7; /* GXFogType: 2 linear, 4 and 5 exponential, 6 and 7 the same from the far end */
    if (type == 0 || fog[2] == fog[1]) {
        return 0.0f;
    }
    const float along = std::clamp((distance - fog[1]) / (fog[2] - fog[1]), 0.0f, 1.0f), back = 1.0f - along;
    switch (type) {
    case 4:
        return 1.0f - std::exp2(-8.0f * along);
    case 5:
        return 1.0f - std::exp2(-8.0f * along * along);
    case 6:
        return std::exp2(-8.0f * back);
    case 7:
        return std::exp2(-8.0f * back * back);
    default:
        return along;
    }
}

/* Whether the fog in force hardly rises on the way to `distance`: a ship's coming and going (skies_real_clouds_veil), or a lamp too near
 * for the scene's fog to matter. */
bool fog_is_level(float distance) {
    float projection[16], fog[6];
    skies_scene_view_now(projection, fog);
    return fog[2] - fog[1] > 16.0f * distance;
}

/* Whether the camera looks into a lamp that is large in the view: the deck's floodlight in the opening. The game's cone
 * lights its glass there, bars and all, with scenery behind it and no sky for the clouds to miss, so it stays. Soft light in
 * its place left the lamp grey, and a disc laid over it hid the bars (Mac, 2026-12-26, c06586a7 and fc0ffc74). */
bool looked_into(const Beam &beam) {
    const float away = std::sqrt(dot(beam.lamp, beam.lamp));
    return beam.near_radius > 0.07f * away && dot(beam.axis, beam.lamp) < -0.3f * away;
}

} // namespace

/*
 * skies_light_beam (port; from the chunk model drawers, src/engine/render/chunk_cpu.c, in the passes that record
 *   see-through strips).
 * Game: none.
 * In: a chunk model about to be drawn under the matrix in force.
 * Out: 1 when it is a lamp's beam (and not one looked into from near by): it is drawn after the clouds, and the drawer
 *   leaves it out. Else 0, and always in a battle: a blast's tall column of light is such a cone, 139 long, and was left out of a deck
 *   fight in a storm, the figures in it dark (Mac, 2026-12-31, ticks 3452 to 3480, 2ebe3593, and as far
 *   back as d08f1503). The game's own cone shows over the clouds there (skies_list_over_clouds).
 * Side effects: keeps the beam until the clouds are drawn.
 * Confirmed: see docs/real-clouds.md, "Beams of light".
 */
extern "C" int skies_light_beam(const void *drawn) {
    const NjChunkModel *model = static_cast<const NjChunkModel *>(drawn);
    if (skies_light_beams_on == 0 || main_mode == 7 || model->vlist == 0 || model->plist == 0 || aurora::gfx::is_offscreen()) {
        return 0;
    }
    Beam beam{.model = drawn, .colour = {1.0f, 1.0f, 1.0f}};
    int texture = -1;
    if (!all_additive(static_cast<const int16_t *>(HOST(model->plist)), beam.colour, texture) || !read_beam(model, beam) ||
        looked_into(beam)) {
        return 0;
    }
    if (skies_scene_posing != 0) {
        return 1; /* a pose of a moment between ticks (scene_hooks.h): the beam is the tick's */
    }
    float painted[3];
    const int read = texture >= 0 ? skies_list_texture_colour(uint32_t(texture), painted) : 0;
    /* A picture with a palette counts when its colour is a strong one: the alarm lamps in the Delphinus's corridor (me035b) are pure
     * red, and were white. The searchlights and floodlights of the opening have a pale yellow one (blue 0.46 to 0.93 of the red),
     * but look blue-white in the game, and stay as they are (Mac, 2026-12-31). */
    const bool has_picture = read == 1 || (read == 2 && std::min({painted[0], painted[1], painted[2]}) <
                                                            0.3f * std::max({painted[0], painted[1], painted[2]}));
    if (has_picture) {
        for (int c = 0; c < 3; c++) {
            beam.colour[c] *= painted[c];
        }
    }
    beam.lens[0] = model_projection[10];
    beam.lens[1] = model_projection[11];
    /* Fog turns the game's additive strips toward its own colour, not to nothing, so they are seen further into it than
     * scenery is: Valua's at tick 2640, where a plain share left nearly none (Mac, 2026-12-26, 9c41d770). */
    beam.clear = 1.0f - fog_at(-beam.lamp[2]);
    /* But the lamp of a ship that comes or goes does so with the ship: by the root it still shone where the ship was gone
     * (by Sailors' Island, ticks 3428 and 3444: Mac, 2026-12-28, 2ad21959). */
    if (!fog_is_level(-beam.lamp[2])) {
        beam.clear = std::sqrt(beam.clear);
    }
    static const bool trace = getenv("SKIES_BEAMS_TRACE") != nullptr;
    static std::vector<const void *> traced;
    if (trace && std::find(traced.begin(), traced.end(), drawn) == traced.end() && traced.size() < 256) {
        traced.push_back(drawn);
        skies_log(SKIES_LOG_INFO, MODULE,
                  "frame %u: a beam, length %.1f, radius %.1f to %.1f, colour (%.2f, %.2f, %.2f), %.0f from the camera, %.2f of it clear of the fog, picture %s",
                  skies_vi_frames(), beam.length, beam.near_radius, beam.far_radius, beam.colour[0], beam.colour[1],
                  beam.colour[2], std::sqrt(dot(beam.lamp, beam.lamp)), beam.clear,
                  has_picture ? "read" : texture >= 0 ? "not read" : "none");
    }
    lamp_colour(beam.colour);
    /* A white light shows more than a yellow one, and Alfonso's stood out from the storm more than the game's do. Theirs
     * are blue-white, by a picture that isn't read here (Mac, 2026-12-26, c06586a7). */
    beam.strength = 1.0f;
    if (beam.colour[2] > 0.95f * beam.colour[0]) {
        beam.strength = 0.65f;
        if (!has_picture) {
            beam.colour[0] *= 0.84f;
            beam.colour[1] *= 0.92f;
        }
    }
    if (skies_weather_sight() > 1.0f) {
        /* On the world map, with the weather's longer sight, a lamp comes with its map cell and would light up at once, 2,400 units
         * off (Mac, 2026-12-26, 1bd0a8d2). */
        const float along = std::clamp((std::sqrt(dot(beam.lamp, beam.lamp)) - 1400.0f) / 800.0f, 0.0f, 1.0f);
        beam.strength *= 1.0f - along * along * (3.0f - 2.0f * along);
    }
    /* A model comes once for each see-through pass. */
    const bool known = std::any_of(drawing.begin(), drawing.end(), [&](const Beam &other) {
        return other.model == beam.model && std::fabs(other.lamp[0] - beam.lamp[0]) < 1e-2f &&
               std::fabs(other.lamp[1] - beam.lamp[1]) < 1e-2f && std::fabs(other.lamp[2] - beam.lamp[2]) < 1e-2f &&
               dot(other.axis, beam.axis) > 0.9999f;
    });
    if (!known) {
        drawing.push_back(beam);
    }
    return 1;
}

/*
 * skies_light_beams_scene (port; from cloud_scene in src/features/graphics/cel_shade.cpp, after the clouds).
 * Game: none; the tick's beams, over the scene and the clouds drawn so far.
 * In: none.
 * Out: none.
 * Side effects: marks its place in the tick's GX stream, so each picture replayed from the tick has them too.
 * Confirmed: see docs/real-clouds.md, "Beams of light".
 */
void skies_light_beams_scene() {
    const float *clouds = skies_real_clouds_picture();
    const unsigned frame = skies_vi_frames();
    over_clouds = clouds != nullptr;
    if (clouds == nullptr || drawing.empty()) {
        drawing.clear();
        return;
    }
    /* From the view to the world, through the clouds' own camera. */
    const float scale = clouds[15];
    for (Beam &beam : drawing) {
        const Beam seen = beam;
        for (int c = 0; c < 3; c++) {
            beam.lamp[c] = clouds[24 + c] + (clouds[12 + c] * seen.lamp[0] + clouds[16 + c] * seen.lamp[1] +
                                             clouds[20 + c] * seen.lamp[2]) / scale;
            beam.axis[c] = clouds[12 + c] * seen.axis[0] + clouds[16 + c] * seen.axis[1] + clouds[20 + c] * seen.axis[2];
        }
        beam.length /= scale;
        beam.near_radius /= scale;
        beam.far_radius /= scale;
    }
    const auto away = [&](const Beam &beam) {
        const float to[3] = {beam.lamp[0] - clouds[24], beam.lamp[1] - clouds[25], beam.lamp[2] - clouds[26]};
        return dot(to, to);
    };
    /* When there are more than are drawn, those that look largest and brightest, wherever the camera points (photo mode turns it on
     * a kept tick). By nearness alone twelve ships' lamps, 2 units long, put out the four searchlights of Valua's gate, 184 long,
     * each time they blinked on (Mac, 2026-12-27, 9655390a under SKIES_STRETCH, which draws the ships outside the view too). */
    const auto seen_size = [&](const Beam &beam) {
        return beam.length * beam.far_radius * beam.strength * beam.clear / std::max(away(beam), beam.length * beam.length);
    };
    const auto shown_end = drawing.begin() + std::min(drawing.size(), size_t(BeamsMost));
    if (shown_end != drawing.end()) {
        std::stable_sort(drawing.begin(), drawing.end(),
                         [&](const Beam &a, const Beam &b) { return seen_size(a) > seen_size(b); });
    }
    std::stable_sort(drawing.begin(), shown_end, [&](const Beam &a, const Beam &b) { return away(a) < away(b); });
    const uint32_t kept = next_kept++ % Kept;
    Tick &tick = kept_ticks[kept];
    tick.count = int(std::min(drawing.size(), size_t(BeamsMost)));
    for (int i = 0; i < tick.count; i++) {
        tick.now[i] = tick.before[i] = drawing[i];
        /* The same beam a tick ago: of the same model, the nearest that points nearly the same way. */
        float nearest = 0.25f * drawing[i].length;
        for (const Beam &other : last) {
            const float to[3] = {other.lamp[0] - drawing[i].lamp[0], other.lamp[1] - drawing[i].lamp[1],
                                 other.lamp[2] - drawing[i].lamp[2]};
            const float gap = std::sqrt(dot(to, to));
            if (frame - last_frame <= 4 && other.model == drawing[i].model && gap < nearest &&
                dot(other.axis, drawing[i].axis) > 0.7f) {
                nearest = gap;
                tick.before[i] = other;
            }
        }
    }
    last = std::move(drawing);
    drawing.clear();
    last_frame = frame;
    skies_gx_end();
    aurora_replay_mark(beams_again, &kept, sizeof(kept));
    submit(tick, 0.0f);
}

/*
 * skies_light_beams_frame_begin (port; from skies_real_clouds_frame_begin).
 * Game: none.
 * In: whether the clouds are on, with beams of their own.
 * Out: none.
 * Side effects: the beams are taken from the game's drawers from here on, or no more; those of a frame whose
 *   clouds were never drawn are forgotten. Reads SKIES_BEAMS once.
 */
void skies_light_beams_frame_begin(bool on) {
    static bool read;
    if (!read) {
        read = true;
        std::string rest = getenv("SKIES_BEAMS") != nullptr ? getenv("SKIES_BEAMS") : "";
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
                skies_log(SKIES_LOG_WARNING, MODULE, "SKIES_BEAMS: ignoring %s", item.c_str());
            }
        }
    }
    drawing.clear();
    /* Where no clouds are drawn (the opening's sets without --weather) the game's cones stay: taken away, nothing took their
     * place (Mac, 2026-12-26, 9c41d770). A set's first tick goes by the one before. */
    skies_light_beams_on = on && over_clouds && (skies_fast() || pipelines.drawable());
}
