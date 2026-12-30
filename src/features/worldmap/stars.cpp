/*
 * Stars over the world map at night (--day-night, the development notes, "Step 3
 * results"). Off with the feature off; a port enhancement with no console counterpart and
 * no retail art: the field is made here from a fixed seed.
 *
 * The game has no stars and no hook where they would go (the dome, fldColorsky, is one
 * vertex-coloured model), so they are drawn from the host side, where the cel-shading
 * ink and the bloom are (src/features/graphics/cel_shade.cpp): over the 3D scene drawn
 * so far, before the 2D overlay, as one full-screen draw.
 *
 * Fixed to the sky: each pixel's view ray is turned into a world direction with the
 * projection the game loaded and the camera's view, the base of the Ninja matrix stack
 * (matrix_stack_base, which camera_reset_view_from_eye resets to the view each frame before anything is
 * pushed on it). The sky is a cube of 192 x 192 cells a face; a cell holds a star when
 * its hash (the fixed seed, the face and the cell) says so, at a point inside the cell,
 * with a brightness (mostly faint, a few bright) and a colour between blue-white and
 * warm white. A star is a small round dot about a console pixel across.
 *
 * Hidden by what is in front of the sky, without knowing what that is:
 * - Depth: only on the sky. That is where nothing wrote depth (a band at the horizon)
 *   or a cloud layer: the layers (fldCloud2) are flat sheets above the ship that do
 *   write depth, so a pixel counts as sky when the point its depth gives is on a
 *   level plane (the neighbouring pixels' points agree, two pixels each way) some way
 *   above the camera. Islands, rocks, the ship and the sea are not.
 * - In photo mode, also the depth from just before the first cloud layer above the camera's
 *   floor was drawn (skies_stars_before_clouds): only where nothing solid had been. A layer
 *   writes its own depth over a rock behind it, and from another place or through a longer
 *   lens a rock's top can look as level as a layer, so the depth at the end can't tell a
 *   misted cliff from the sky. The game draws every solid object (task priority 0) before
 *   the layers (priority -10000, or -245 with the camera in one). Only in photo mode,
 *   because the copy of the depth breaks the render pass, a cost each frame of play.
 * - Brightness: only where the pixel is about as dark as the fog colour, which is the
 *   dome's colour (fade_layer_apply_fog reads it from fade_layer_current). The clouds are lighter than
 *   the sky between them, so a star fades out behind a cloud.
 * - The level from day_night.c: in with the night, out over storm-dark regions (Valua's
 *   own sky is near black) and inside rain zones.
 * - Near the horizon, where haze would be.
 *
 * SKIES_DAY_NIGHT=stars.debug=1 shows the mask (red: depth stops it, green: brightness,
 * blue: where stars may show); 2 the depth packed into the colour; 3 the field alone on
 * black, with no mask; 4 that earlier depth, packed the same way (black without one).
 */

#include <aurora/gfx.h>
#include <aurora/gfx.hpp>

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

extern "C" {
#include "platform.h"
void skies_gx_end(void); /* src/sdk/gx_draw.c */
extern void *matrix_stack_base; /* the Ninja matrix stack's base: the view (3 x 4 floats, world to view) */
extern unsigned char fade_layer_current[]; /* the fog record: +0x10 its colour, 0x00RRGGBB (fog_fade.c) */
}

#define MODULE "skies::stars"

namespace {

/* The draw's payload: the snapshot's slot and its uniforms. */
struct Stars {
    uint32_t slot;
    aurora::gfx::Range uniforms;
    float width, height;
};

constexpr uint32_t Slots = 4;
std::mutex slot_mutex;
struct Views {
    wgpu::TextureView color, depth, solid;
};
Views slot_views[Slots];
uint32_t next_slot;

/* Game thread: the depth before the cloud layers of the picture being drawn, or null. */
wgpu::TextureView solid_depth;
bool solid_kept; /* this frame's first cloud layer has been met */

struct Pipeline {
    aurora::gfx::RenderTargetLayout layout;
    wgpu::RenderPipeline pipeline;
};

/* Render worker only. */
std::vector<Pipeline> pipelines;
wgpu::BindGroupLayout bind_layout;
wgpu::ShaderModule module;
aurora::gfx::DrawTypeId draw_type;

constexpr uint32_t UniformBytes = 128;

const char *const Shader = R"(
struct Params {
    proj: vec4f,   // m00, m11, m02, m12 of the loaded projection
    depth: vec4f,  // reversed (0 or 1), the brightness over the fog's at which a star starts
                   // to fade, at which it is gone, debug
    row0: vec4f,   // the view's rows (world to view)
    row1: vec4f,
    row2: vec4f,
    look: vec4f,   // level, density, dot size in pixels, seed
    size: vec4f,   // target width, height, the lens' zoom, 1 when solid_tex holds the depth
                   // from before the cloud layers
    clip: vec4f,   // m22, m23 of the projection (GX: z' = m22 z + m23, w = -z), the
                   // height above the camera a sky plane starts at, the fog's brightness
};
@group(0) @binding(0) var depth_tex: texture_2d<f32>;
@group(0) @binding(1) var color_tex: texture_2d<f32>;
@group(0) @binding(2) var<uniform> p: Params;
@group(0) @binding(3) var solid_tex: texture_2d<f32>;

@vertex
fn vs(@builtin(vertex_index) index: u32) -> @builtin(position) vec4f {
    var corners = array<vec2f, 3>(vec2f(-1.0, -1.0), vec2f(3.0, -1.0), vec2f(-1.0, 3.0));
    return vec4f(corners[index], 0.0, 1.0);
}

fn hash(v: vec4u) -> u32 {
    var h = (v.x * 0x9E3779B1u) ^ (v.y * 0x85EBCA77u) ^ (v.z * 0xC2B2AE3Du) ^ (v.w * 0x27D4EB2Fu);
    h = (h ^ (h >> 15u)) * 0x2C1B3C6Du;
    h = (h ^ (h >> 12u)) * 0x297A2D39u;
    return h ^ (h >> 15u);
}

fn unit(h: u32) -> f32 {
    return f32(h & 0xFFFFFFu) / 16777216.0;
}

// The world direction of a cube face's point (face 0..5: +x, -x, +y, -y, +z, -z).
fn face_dir(face: u32, uv: vec2f) -> vec3f {
    switch face {
        case 0u: { return vec3f(1.0, uv.y, -uv.x); }
        case 1u: { return vec3f(-1.0, uv.y, uv.x); }
        case 2u: { return vec3f(uv.x, 1.0, -uv.y); }
        case 3u: { return vec3f(uv.x, -1.0, uv.y); }
        case 4u: { return vec3f(uv.x, uv.y, 1.0); }
        default: { return vec3f(-uv.x, uv.y, -1.0); }
    }
}

// The depth at a pixel, 0 near and 1 far whichever way the target stores it.
fn depth_at(c: vec2i) -> f32 {
    let at = clamp(c, vec2i(0, 0), vec2i(p.size.xy) - vec2i(1, 1));
    let g = textureLoad(depth_tex, at, 0).r;
    return select(g, 1.0 - g, p.depth.x > 0.5);
}

// The same from before the cloud layers were drawn: far where nothing solid is.
fn solid_at(c: vec2i) -> f32 {
    let g = textureLoad(solid_tex, c, 0).r;
    return select(g, 1.0 - g, p.depth.x > 0.5);
}

// The view ray through a pixel centre, on the plane z = -1. GX's projection is
// x' = m00 x + m02 z, w = -z, so there x = (ndc x + m02) / m00. Screen y grows down,
// GX's y up.
fn ray_at(xy: vec2f) -> vec3f {
    let ndc = vec2f(xy.x / p.size.x * 2.0 - 1.0, 1.0 - xy.y / p.size.y * 2.0);
    return vec3f((ndc.x + p.proj.z) / p.proj.x, (ndc.y + p.proj.w) / p.proj.y, -1.0);
}

// What a pixel shows, relative to the camera, in world axes (the view matrix's
// rotation transposed). GX depth runs from -1 at the near plane to 0 at the far one
// (z' / w), which the target holds as that plus 1, so z = m23 / (1 - depth - m22).
fn world_at(xy: vec2f, g: f32) -> vec3f {
    let z = p.clip.y / (1.0 - g - p.clip.x);
    let v = ray_at(xy) * -z;
    return p.row0.xyz * v.x + p.row1.xyz * v.y + p.row2.xyz * v.z;
}

@fragment
fn fs(@builtin(position) pos: vec4f) -> @location(0) vec4f {
    let c = vec2i(pos.xy);
    let g = depth_at(c);
    let scene = textureLoad(color_tex, c, 0).rgb;
    let luma = dot(scene, vec3f(0.30, 0.59, 0.11));

    // The sky is what nothing was drawn over (the far plane) or the cloud layers, which
    // are flat sheets above the ship (fldCloud2) that write depth. A surface counts as
    // one when it is level (its normal, from the neighbouring pixels, within about 14
    // degrees of vertical) and stands clip.z or more above the camera.
    let here = world_at(pos.xy, g);
    // Eight pixels each way (at 480 lines, scaled to the target), so a rock's flat top,
    // which is smaller than that, does not count; a cloud layer is a whole sheet.
    // size.z is how much closer than the tick a picture's lens looks.
    let k = max(1.0, round(8.0 * p.size.z * p.size.y / 1920.0));
    let ki = i32(k);
    let right = world_at(pos.xy + vec2f(k, 0.0), depth_at(c + vec2i(ki, 0)));
    let left = world_at(pos.xy - vec2f(k, 0.0), depth_at(c - vec2i(ki, 0)));
    let below = world_at(pos.xy + vec2f(0.0, k), depth_at(c + vec2i(0, ki)));
    let above = world_at(pos.xy - vec2f(0.0, k), depth_at(c - vec2i(0, ki)));
    // Level: the four points' heights agree with this one's within a fifth of their
    // spread (about 11 degrees, which the depth's precision far off needs).
    let spread = max(length(right - left), length(below - above));
    let tilt = max(max(abs(right.y - here.y), abs(left.y - here.y)), max(abs(below.y - here.y), abs(above.y - here.y)));
    let level = spread > 0.0 && tilt <= 0.2 * spread;
    let sheet = level && here.y >= p.clip.z && g < 0.99999;
    // The dome's own depth is 0.99999 in the game's view; a rock this near the far plane is all fog.
    let solid = p.size.w > 0.5 && solid_at(c) < 0.99997;
    let open = select(0.0, 1.0, (g >= 0.99999 || sheet) && !solid);
    // Brightness against the fog colour (the sky between the clouds).
    let dark = 1.0 - smoothstep(p.clip.w + p.depth.y, p.clip.w + p.depth.z, luma);

    let v = ray_at(pos.xy);
    let d = normalize(p.row0.xyz * v.x + p.row1.xyz * v.y + p.row2.xyz * v.z);
    let horizon = smoothstep(0.03, 0.22, d.y);

    if (p.depth.w > 1.5 && p.depth.w < 2.5) {
        // stars.debug=2: the depth (after the reversal) packed into 24 bits.
        let q = u32(clamp(g, 0.0, 1.0) * 16777215.0);
        return vec4f(f32(q >> 16u) / 255.0, f32((q >> 8u) & 255u) / 255.0, f32(q & 255u) / 255.0, 1.0);
    }
    if (p.depth.w > 3.5) {
        // stars.debug=4: the depth from before the cloud layers, packed the same way.
        let q = select(0u, u32(clamp(solid_at(c), 0.0, 1.0) * 16777215.0), p.size.w > 0.5);
        return vec4f(f32(q >> 16u) / 255.0, f32((q >> 8u) & 255u) / 255.0, f32(q & 255u) / 255.0, 1.0);
    }
    if (p.depth.w > 0.5 && p.depth.w < 1.5) {
        return vec4f(1.0 - open, open * (1.0 - dark), open * dark * horizon, 1.0);
    }
    // stars.debug=3: the field alone on black, with no mask, to check it holds to the sky.
    let alone = p.depth.w > 2.5;
    let strength = select(p.look.x * open * dark * horizon, 1.0, alone);
    if (strength <= 0.002) {
        if (alone) {
            return vec4f(0.0, 0.0, 0.0, 1.0);
        }
        discard;
    }

    let a = abs(d);
    var face: u32;
    var uv: vec2f;
    if (a.x >= a.y && a.x >= a.z) {
        face = select(1u, 0u, d.x > 0.0);
        uv = select(vec2f(d.z, d.y), vec2f(-d.z, d.y), d.x > 0.0) / a.x;
    } else if (a.y >= a.z) {
        face = select(3u, 2u, d.y > 0.0);
        uv = select(vec2f(d.x, d.z), vec2f(d.x, -d.z), d.y > 0.0) / a.y;
    } else {
        face = select(5u, 4u, d.z > 0.0);
        uv = select(vec2f(-d.x, d.y), vec2f(d.x, d.y), d.z > 0.0) / a.z;
    }
    let cells = 192.0;
    let cell = floor((uv * 0.5 + 0.5) * cells);
    let seed = u32(p.look.w);
    let h0 = hash(vec4u(seed, face, u32(cell.x), u32(cell.y)));
    if (unit(h0) >= p.look.y) {
        if (alone) {
            return vec4f(0.0, 0.0, 0.0, 1.0);
        }
        discard;
    }
    let h1 = hash(vec4u(h0, 1u, 2u, 3u));
    let h2 = hash(vec4u(h1, 4u, 5u, 6u));
    let at = (cell + vec2f(0.2 + 0.6 * unit(h1), 0.2 + 0.6 * unit((h1 >> 8u) ^ h2))) / cells * 2.0 - 1.0;
    let star = normalize(face_dir(face, at));
    // Angular distance in pixels: one pixel spans 2 / (height m11) radians on the
    // screen's vertical.
    let pixel = 2.0 / (p.size.y * p.proj.y);
    let apart = acos(clamp(dot(star, d), -1.0, 1.0)) / pixel;
    let radius = p.look.z;
    let shine = exp(-apart * apart / (2.0 * radius * radius));
    let b = unit(h2);
    let bright = 0.25 + 0.75 * b * b * b * b;
    let warm = unit(h2 >> 7u);
    let tone = mix(vec3f(0.78, 0.86, 1.0), vec3f(1.0, 0.92, 0.80), warm);
    let light = tone * bright * shine * strength;
    return vec4f(light, 1.0);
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

const wgpu::RenderPipeline &pipeline_for(const wgpu::Device &device, const aurora::gfx::RenderTargetLayout &layout,
                                         bool debug) {
    for (const auto &entry : pipelines) {
        if (same_layout(entry.layout, layout)) {
            return entry.pipeline;
        }
    }
    if (!module) {
        wgpu::ShaderSourceWGSL source;
        source.code = Shader;
        const wgpu::ShaderModuleDescriptor descriptor{.nextInChain = &source, .label = "skies stars"};
        module = device.CreateShaderModule(&descriptor);

        const wgpu::BindGroupLayoutEntry entries[] = {
            {.binding = 0, .visibility = wgpu::ShaderStage::Fragment,
             .texture = {.sampleType = wgpu::TextureSampleType::UnfilterableFloat,
                         .viewDimension = wgpu::TextureViewDimension::e2D}},
            {.binding = 1, .visibility = wgpu::ShaderStage::Fragment,
             .texture = {.sampleType = wgpu::TextureSampleType::UnfilterableFloat,
                         .viewDimension = wgpu::TextureViewDimension::e2D}},
            {.binding = 2, .visibility = wgpu::ShaderStage::Fragment,
             .buffer = {.type = wgpu::BufferBindingType::Uniform, .minBindingSize = UniformBytes}},
            {.binding = 3, .visibility = wgpu::ShaderStage::Fragment,
             .texture = {.sampleType = wgpu::TextureSampleType::UnfilterableFloat,
                         .viewDimension = wgpu::TextureViewDimension::e2D}},
        };
        const wgpu::BindGroupLayoutDescriptor layout_descriptor{
            .label = "skies stars", .entryCount = 4, .entries = entries};
        bind_layout = device.CreateBindGroupLayout(&layout_descriptor);
    }

    const wgpu::PipelineLayoutDescriptor pipeline_layout_descriptor{
        .label = "skies stars", .bindGroupLayoutCount = 1, .bindGroupLayouts = &bind_layout};
    const wgpu::PipelineLayout pipeline_layout = device.CreatePipelineLayout(&pipeline_layout_descriptor);

    /* Starlight adds to the scene colour (the debug view replaces it); alpha untouched. */
    static const wgpu::BlendState add{
        .color = {.operation = wgpu::BlendOperation::Add,
                  .srcFactor = wgpu::BlendFactor::One,
                  .dstFactor = wgpu::BlendFactor::One},
        .alpha = {.operation = wgpu::BlendOperation::Add,
                  .srcFactor = wgpu::BlendFactor::Zero,
                  .dstFactor = wgpu::BlendFactor::One},
    };
    static const wgpu::BlendState replace{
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
            targets[i].blend = debug ? &replace : &add;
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
        .label = "skies stars",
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

/* Tunables, from SKIES_DAY_NIGHT's stars.* entries (day_night.c parses the rest). */
struct Tuning {
    float density = 0.022f; /* of the cells that hold a star */
    float size = 0.55f;     /* the dot's radius, in console pixels (480 lines) */
    float dark = 0.01f;     /* brightness over the fog's from which a star starts to fade */
    float bright = 0.06f;   /* and by which it is gone */
    float sheet = 20.0f;    /* how far above the camera a level surface counts as sky */
    unsigned seed = 1994;
    int debug = 0; /* 1: the masks in red, green, blue; 2 and 4: the depths, packed; 3: no mask */
};
Tuning tuning;
bool tuned;
bool debug_pipeline;

void tune(void) {
    tuned = true;
    const char *text = getenv("SKIES_DAY_NIGHT");
    if (text == nullptr) {
        return;
    }
    std::string all(text);
    size_t at = 0;
    while (at < all.size()) {
        size_t end = all.find(',', at);
        if (end == std::string::npos) {
            end = all.size();
        }
        const std::string item = all.substr(at, end - at);
        const size_t equals = item.find('=');
        if (equals != std::string::npos) {
            const std::string name = item.substr(0, equals);
            const char *value = item.c_str() + equals + 1;
            if (name == "stars.density") {
                tuning.density = float(atof(value));
            } else if (name == "stars.size") {
                tuning.size = float(atof(value));
            } else if (name == "stars.dark") {
                tuning.dark = float(atof(value));
            } else if (name == "stars.bright") {
                tuning.bright = float(atof(value));
            } else if (name == "stars.sheet") {
                tuning.sheet = float(atof(value));
            } else if (name == "stars.seed") {
                tuning.seed = unsigned(strtoul(value, nullptr, 10));
            } else if (name == "stars.debug") {
                tuning.debug = atoi(value);
            }
        }
        at = end + 1;
    }
}

void draw(const aurora::gfx::DrawContext &ctx, const wgpu::RenderPassEncoder &pass, const void *payload, size_t,
          void *) {
    Stars stars;
    memcpy(&stars, payload, sizeof(stars));
    Views views;
    {
        std::lock_guard lock(slot_mutex);
        views = std::move(slot_views[stars.slot]);
        slot_views[stars.slot] = {};
    }
    if (!views.depth || !views.color) {
        return;
    }
    const wgpu::RenderPipeline &pipeline = pipeline_for(ctx.device, ctx.layout, debug_pipeline);
    const wgpu::BindGroupEntry entries[] = {
        {.binding = 0, .textureView = views.depth},
        {.binding = 1, .textureView = views.color},
        {.binding = 2, .buffer = ctx.uniformBuffer, .offset = stars.uniforms.offset, .size = UniformBytes},
        {.binding = 3, .textureView = views.solid ? views.solid : views.depth},
    };
    const wgpu::BindGroupDescriptor descriptor{
        .label = "skies stars", .layout = bind_layout, .entryCount = 4, .entries = entries};
    const wgpu::BindGroup group = ctx.device.CreateBindGroup(&descriptor);
    pass.SetPipeline(pipeline);
    pass.SetBindGroup(0, group);
    pass.SetViewport(0.0f, 0.0f, stars.width, stars.height, 0.0f, 1.0f);
    pass.SetScissorRect(0, 0, uint32_t(stars.width), uint32_t(stars.height));
    pass.Draw(3);
}

/* What a star pass needs of the tick: the camera's turn (3x3 row major, world to view), the
 * perspective projection (4x4 row major, as aurora got it), the fog colour's brightness and the
 * stars' level. A replay's picture adds its lens' zoom and how far its eye is above the tick's. */
struct Night {
    float view[9];
    float projection[16];
    float fog_luma;
    float level;
    float zoom;
    float rise;
};

/* The brightness, 0 to 1, of a colour 0x00RRGGBB. */
float luma(uint32_t rgb) {
    return (0.30f * float((rgb >> 16) & 0xFF) + 0.59f * float((rgb >> 8) & 0xFF) + 0.11f * float(rgb & 0xFF)) /
           255.0f;
}

/* Queues the pass over the scene drawn so far. Returns 1 when it did. */
int submit(const Night &night) {
    const wgpu::TextureView solid = std::move(solid_depth); /* this picture's: never kept for another */
    solid_depth = {};
    const float *view = night.view;
    const float *projection = night.projection;
    if (night.level <= 0.0f || projection[0] == 0.0f || projection[5] == 0.0f || aurora::gfx::is_offscreen()) {
        return 0;
    }
    aurora::gfx::ResolvedTargets snapshot;
    if (!aurora::gfx::resolve_pass({.color = true, .depth = true}, snapshot) || !snapshot.depth || !snapshot.color) {
        return 0;
    }
    if (draw_type == aurora::gfx::InvalidDrawType) {
        draw_type = aurora::gfx::register_draw_type({.label = "skies stars", .draw = draw, .colorOnly = true});
    }
    /* The view keeps its rows' lengths as the camera built them (unit, render_camera_build_view_matrix). */
    const float params[UniformBytes / 4] = {
        projection[0], projection[5], projection[2], projection[6],
        aurora::gfx::uses_reversed_z() ? 1.0f : 0.0f, tuning.dark, tuning.bright, float(tuning.debug),
        view[0], view[1], view[2], 0.0f,
        view[3], view[4], view[5], 0.0f,
        view[6], view[7], view[8], 0.0f,
        night.level, tuning.density, tuning.size * float(snapshot.height) / 480.0f, float(tuning.seed),
        float(snapshot.width), float(snapshot.height), night.zoom, solid ? 1.0f : 0.0f,
        projection[10], projection[11], tuning.sheet - night.rise, night.fog_luma,
    };
    Stars stars{
        .uniforms = aurora::gfx::push_uniform(reinterpret_cast<const uint8_t *>(params), sizeof(params)),
        .width = float(snapshot.width),
        .height = float(snapshot.height),
    };
    {
        std::lock_guard lock(slot_mutex);
        stars.slot = next_slot++ % Slots;
        slot_views[stars.slot] = {snapshot.color, snapshot.depth, solid};
    }
    aurora::gfx::push_custom_draw(draw_type, &stars, sizeof(stars));
    return 1;
}

/* Keeps the depth of what is drawn so far for the picture's star pass, when it will have stars. */
void keep_solid(float level) {
    unsigned int fog;
    solid_depth = {};
    skies_day_night_photo(&level, &fog);
    if (level <= 0.0f || aurora::gfx::is_offscreen()) {
        return;
    }
    aurora::gfx::ResolvedTargets snapshot;
    if (aurora::gfx::resolve_pass({.color = false, .depth = true}, snapshot)) {
        solid_depth = snapshot.depth;
    }
}

/* keep_solid for a picture replayed from photo mode's tick (an aurora_replay_mark callback, game
 * thread): in, the tick's star level. */
void solid_again(const void *data, size_t size) {
    float level;
    if (size == sizeof(level)) {
        memcpy(&level, data, sizeof(level));
        keep_solid(level);
    }
}

/* The stars of a picture replayed from the tick (--fps, photo mode; an aurora_replay_mark
 * callback, game thread): under the picture's own camera, and at photo mode's time of day. */
void stars_again(const void *data, size_t size) {
    Night night;
    uint32_t fog;
    if (size != sizeof(night)) {
        return;
    }
    memcpy(&night, data, sizeof(night));
    const float across = night.projection[0];
    aurora_replay_picture(night.view, night.projection);
    if (across != 0.0f) {
        night.zoom = night.projection[0] / across;
    }
    float move[12];
    if (aurora_replay_picture_move(move)) {
        /* The picture's eye above the tick's (the view's rows are of unit length). */
        night.rise = -(night.view[1] * move[3] + night.view[4] * move[7] + night.view[7] * move[11]);
    }
    if (skies_day_night_photo(&night.level, &fog)) {
        night.fog_luma = luma(fog);
    }
    submit(night);
}

} // namespace

/*
 * skies_stars_draw (port; --day-night, from the post pass in src/features/graphics/cel_shade.cpp).
 * Game: none; the stars over the 3D scene drawn so far, before the 2D overlay.
 * In: the perspective projection loaded last (row-major 4x4, as aurora got it).
 * Out: 1 when it queued a draw.
 * Side effects: marks its place in the tick's GX stream, so a picture replayed from the tick
 *   (--fps, photo mode) has its stars too; in photo mode's tick also with none out, since the
 *   player may turn the hour to night.
 * Confirmed: the draw, on the Mac (the development notes, "Step 3 results"); the replays'
 *   not yet run.
 */
extern "C" int skies_stars_draw(const float *projection) {
    const float *view = static_cast<const float *>(matrix_stack_base);
    Night night;
    uint32_t fog;
    if (!tuned) {
        tune();
        debug_pipeline = tuning.debug != 0;
    }
    if (view == nullptr || projection == nullptr) {
        return 0;
    }
    for (int row = 0; row < 3; row++) {
        memcpy(night.view + row * 3, view + row * 4, 3 * sizeof(float));
    }
    memcpy(night.projection, projection, sizeof(night.projection));
    memcpy(&fog, fade_layer_current + 0x10, sizeof(fog));
    night.fog_luma = luma(fog);
    night.level = skies_day_night_stars();
    night.zoom = 1.0f;
    night.rise = 0.0f;
    static_assert(sizeof(night) <= 256, "aurora_replay_mark copies at most 256 bytes");
    aurora_replay_mark(stars_again, &night, sizeof(night));
    return submit(night);
}

/*
 * skies_stars_before_clouds (port; photo mode's tick, from fld_cloud2_layer,
 *   src/game/field/effect_lighting.c).
 * Game: none; a cloud layer above the camera's floor (its task runs after every solid object's)
 *   is about to be drawn.
 * In: none.
 * Out: none.
 * Side effects: in the tick photo mode holds, before its first such layer, keeps the depth drawn
 *   so far for the star pass and marks the place in the tick's GX stream, so every picture
 *   replayed from it does the same. Nothing at any other time.
 * Confirmed: on the Mac, 2026-12-22: land, rocks and the ship are in the depth kept, the open sky is
 *   at 0.99999 or the far plane, and the stars on the misted cliff are gone (yaw 60, zoom 1, 2 and 4).
 */
extern "C" void skies_stars_before_clouds(void) {
    if (!skies_photo_capturing() || !skies_day_night_starry() || solid_kept) {
        return;
    }
    solid_kept = true;
    skies_gx_end();
    const float level = skies_day_night_stars();
    aurora_replay_mark(solid_again, &level, sizeof(level));
    keep_solid(level);
}

/* The frame is over (fn_8024F194, src/features/graphics/cel_shade.cpp): the next one's first cloud
 * layer keeps its own depth. */
extern "C" void skies_stars_frame_end(void) {
    solid_kept = false;
    solid_depth = {};
}
