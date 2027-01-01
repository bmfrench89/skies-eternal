/*
 * Cel-shading outlines (--cel-shade, docs/cel-shading.md). Off by default; a port
 * enhancement with no console counterpart.
 *
 * Ink lines are drawn over the 3D scene from two of aurora's buffers: the depth buffer,
 * for silhouettes (an object in front of something farther away), and the view-space
 * normal buffer (aurora::gfx::ResolveDesc::normal; written by every depth-writing draw
 * with normals), for creases inside an object. Both are snapshotted with
 * aurora::gfx::resolve_pass, and a full-screen custom draw darkens the scene colour
 * where an edge is found.
 *
 * Outlines are half of --cel-shade; the other half, light in bands, is aurora's
 * (aurora::gfx::set_toon_lighting).
 *
 * The pass must run after the 3D scene and before the 2D overlay (menus, the battle
 * HUD, text), which writes no depth and would otherwise be inked over the scene's
 * edges. The game switches between the two through GXSetProjection: the Ninja
 * library's 3D presets (view_load_projection_lit_no_model, view_load_projection_no_model, view_load_projection_lit, view_load_projection) load the
 * perspective matrix model_projection, its 2D preset view_load_screen_projection the orthographic
 * projection_2d. So the pass runs at the first switch to an orthographic projection in
 * a frame that has used a perspective one, or, for a frame with no 2D at all, at
 * GXCopyDisp.
 *
 * Bloom (--bloom, src/features/graphics/bloom.cpp) is drawn at the same switch, before the ink,
 * except in the field: there the first 2D load belongs to the field's display-list pass
 * (deferred_replay_field_lists), which copies the frame, draws in 2D and puts the copy's red back, and
 * effects such as the save points' crystals are drawn in 3D after it. So once that pass
 * has copied the frame, the bloom waits for the first 2D load after the pass ends
 * (deferred_field_list_count, its count of recorded lists, back to 0): the menus and the HUD.
 *
 * The real clouds (--real-clouds, src/features/graphics/real_clouds.cpp) and the god rays
 * (--god-rays, src/features/graphics/god_rays.cpp) are drawn at the same points, in the
 * order clouds, the night's stars (--day-night), rays, bloom, ink: the clouds paint over
 * open sky, so the stars go over them, and the rays, bloom and ink work on the sky as it
 * ends up. All of them wait for the frame's first draw under a perspective
 * projection rather than its first load of one: a frame that ends in perspective starts
 * the next one in it, and the Dark Rift's frames (route 122) start with the 2D quad of
 * primitive_coloured_strip_2d before any 3D and never switch to 2D after, so at that first
 * switch they would draw before the scene (skies_cel_shade_draw). The bloom and the stars waited for a
 * load only until 2026-12-30: flying over the world map (ticks 2742 to 2984) the bloom ran over an empty frame, and the scene
 * covered it. Like the ink, the clouds and the rays run before the field's display-list pass copies the frame.
 *
 * The Valkyria sketch (--valkyria, src/features/graphics/painterly.cpp) splits at a 2D load
 * made for a screen-space part of the scene (skies_scene_overlay, look_hooks.h): the mist
 * strips fld_sfilter_task draws near the world map's cloud layers, after the 3D and before
 * the HUD. Run whole at their load, it left the mist unpainted over the picture and its
 * paper border; run whole after them, its pencil lay dark over the misted ship. So the
 * scene's half (paint, hatching, pencil) runs at the mist's load and the paper's half
 * (grain, border) at the next 2D load (docs/valkyria.md, "When it runs"). The PlayStation
 * look, which comes after it, waits for the second half.
 *
 * With --fps, each pass marks its place in the tick's GX stream (aurora_replay_mark), and
 * every picture replayed between ticks draws it again there over its own scene
 * (the development notes, "Bloom and outlines").
 */

#include <aurora/gfx.h>
#include <aurora/gfx.hpp>
#include <dolphin/gx/GXAurora.h>
#include <dolphin/gx/GXFrameBuffer.h>
#include <dolphin/gx/GXTransform.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
// The debug traces' backtraces: bionic has backtrace only from API 33 (the app targets 28),
// and Windows has neither backtrace nor dladdr.
#if !defined(__ANDROID__) && !defined(_WIN32)
#define SKIES_HAVE_BACKTRACE 1
#include <dlfcn.h>
#include <execinfo.h>
#endif
#include <cstring>
#include <iterator>
#include <mutex>
#include <string>
#include <vector>

#include "light_beams.hpp"
#include "look_pipelines.hpp"
#include "real_clouds.hpp"
#include "../worldmap/weather.hpp"

extern "C" {
extern float (*matrix_stack_top)[4]; /* the matrix stack's top (src/engine/render/matrix.c) */
int ship_battle_running(void);         /* src/game/shipbattle/ship_access.c */
extern int main_mode;                  /* which mode the game is in (main_mode.h) */
#include "../savestate/save_state.h"
#include "platform.h"
void skies_gx_end(void); /* src/sdk/gx_draw.c */
extern int deferred_field_list_count; /* the field's recorded display lists; 0 once deferred_replay_field_lists has drawn them */
extern unsigned int skies_scene_overlay; /* a screen-space strip of the scene is drawing (look_hooks.h) */
}

#define MODULE "skies::cel"

namespace {

bool enabled;

/* Game thread. */
bool perspective;     /* the projection loaded last is a perspective one */
bool scene_3d;        /* a perspective projection was in effect during this frame (for the log; the passes wait for drew_3d) */
bool inked;           /* the pass already ran this frame */
bool bloomed;         /* the bloom already ran this frame */
bool starred;         /* the stars (--day-night, src/features/worldmap/stars.cpp) ran this frame */
bool drew_3d;         /* the frame drew something under a perspective projection */
bool clouded;         /* the real clouds ran this frame */
bool rayed;           /* the god rays ran this frame */
bool rained;          /* the weather ran this frame */
bool psxed;           /* the PlayStation look's post pass (--psx) ran this frame */
bool painted;         /* the painterly pass (--valkyria, painterly.cpp) ran this frame, or finished */
bool painted_under;   /* its scene half ran, under the world map's mist (skies_scene_overlay) */
float persp_loaded[16]; /* the last perspective projection as aurora got it (for the stars) */
unsigned big_copies;  /* colour copies of the whole frame made before the bloom ran */
float persp_m22 = 0.0f, persp_m23 = 0.0f; /* the last perspective projection's depth row */
/* This frame's projection switches, logged (debug) whenever they differ from the last
 * frame's, to check the ink pass's switch point in a run. SKIES_CEL_TRACE_FRAME=<n>
 * logs each switch in frame n with its callers. */
unsigned to_persp, to_ortho, last_to_persp = ~0u, last_to_ortho = ~0u;

constexpr uint32_t UniformSize = 144; /* the ink's Params */

/* The draw's payload: the snapshot's slot and its uniforms. */
struct Ink {
    uint32_t slot;
    aurora::gfx::Range uniforms;
    float width, height;
};

/* Snapshots waiting for their draw: a frame takes one, and with --fps a tick makes several
 * frames (aurora's replays), some before the render worker has drawn the one before. */
constexpr uint32_t Slots = 16;
std::mutex slot_mutex;
struct Views {
    wgpu::TextureView depth, normal;
};
Views slot_views[Slots];
uint32_t next_slot;

/* Render worker only. */
wgpu::BindGroupLayout bind_layout;
wgpu::ShaderModule module;
wgpu::TextureView no_normals; /* 1x1, alpha 0, unfogged: before aurora's normal buffer exists */
aurora::gfx::DrawTypeId draw_type;

/*
 * Depth: aurora stores GX's depth (reversed when uses_reversed_z), which for a
 * perspective projection is d = 1 - m22 - m23 / z. Its inverse distance 1 / -z is
 * affine in d, and d is affine across a flat triangle on screen, so the inverse
 * distance has no second derivative on a plane: a pixel nearer than the mean of its two
 * neighbours (relative to its own inverse distance) is on a silhouette or a convex fold.
 * Only the nearer side is inked, which keeps silhouettes one line wide.
 *
 * Normals: view-space normals, alpha 1 where a draw wrote one. A pixel whose normal
 * turns away from its right or lower neighbour's by more than about 50 degrees is on a
 * crease.
 *
 * Fog: aurora scales the vector it writes by how much of the pixel the draw's fog left
 * showing (1 - fog; aurora::gfx::ResolvedTargets), so its length fades the ink as the
 * fog fades the scene. Without it, an island deep in the world map's fog (fog ends at
 * a view distance of 1280, the ink's own fade starts at 9000) was a fog-coloured shape
 * with near-black outlines, and its few-pixel silhouette came and went as the ship
 * turned.
 *
 * Cutouts: with aurora's cutout hints on, alpha-tested draws (leaf cards, grass, fences)
 * write normal alpha 1/3. Their texture edges are not geometry, and inking every leaf
 * against the leaf behind it turned the Ixa'taka village's trees into black scribbles
 * (docs/cel-shading.md), so between two cutout pixels there is no depth edge: a canopy
 * is inked along its outline against the rest of the scene.
 *
 * Backdrops: the sky and cloud layers the game draws round the camera (a model whose
 * bounding sphere holds the camera, skies_real_clouds_backdrop) write depth, and a
 * layer that covers only part of the view, or an alpha-tested cloud card on it, had
 * its edge inked against the clear depth: Crescent Isle's sky showed a big near-black
 * box and cloud shapes along the horizon where nothing visible is drawn. Their draws
 * are marked (GXSetBackdropHint, the itsendymion/aurora fork; normal alpha 2/3) and get
 * no ink; scenery in front of them keeps its silhouette.
 */
const char *const Shader = R"(
struct Params {
    proj: vec4f,  // m22, m23, reversed (0 or 1), fade into fog (0 or 1)
    look: vec4f,  // step in pixels, strength, fade start, fade end (view distance)
    size: vec4f,  // target width, height, the real clouds' cover (0 without them)
    // The clouds' own camera, for the hot air over the desert (ShimmerShader, real_clouds.cpp).
    heat: vec4f,  // how hot the air is (0: none), seconds, the view's scale
    lens: vec4f,  // m00, m11, m02, m12 of the projection
    row0: vec4f,  // world to view rotation, rows (unit)
    row1: vec4f,
    row2: vec4f,
    up: vec4f,    // world up (unit)
};
@group(0) @binding(0) var depth_tex: texture_2d<f32>;
@group(0) @binding(1) var normal_tex: texture_2d<f32>;
@group(0) @binding(2) var<uniform> p: Params;
@group(0) @binding(3) var cloud_tex: texture_2d<f32>; // its alpha: how much light passes the clouds before the scenery
@group(0) @binding(4) var cloud_to: texture_2d<f32>;  // how far off that scenery is

// The depth at which the ink has wholly faded. Drawn there, the depth test leaves the sky and the farthest scenery out
// before the shader runs (make_ink). In the hot air a pixel may show a nearer place, so there nothing is left out.
fn last_inked() -> f32 {
    let g = select(1.0 - p.proj.x + p.proj.y / max(p.look.w, 1.0), 1.0, p.heat.x > 0.0);
    return clamp(select(g, 1.0 - g, p.proj.z > 0.5), 0.0, 1.0);
}

@vertex
fn vs(@builtin(vertex_index) index: u32) -> @builtin(position) vec4f {
    var corners = array<vec2f, 3>(vec2f(-1.0, -1.0), vec2f(3.0, -1.0), vec2f(-1.0, 3.0));
    return vec4f(corners[index], last_inked(), 1.0);
}

fn clamp_px(c: vec2i) -> vec2i {
    return clamp(c, vec2i(0), vec2i(p.size.xy) - vec2i(1));
}

// GX's depth (0 near, 1 far) at a pixel.
fn gx_depth(c: vec2i) -> f32 {
    let d = textureLoad(depth_tex, clamp_px(c), 0).r;
    return select(d, 1.0 - d, p.proj.z > 0.5);
}

// 1 / view distance; 0 where nothing was drawn.
fn inv_dist(c: vec2i) -> f32 {
    let g = gx_depth(c);
    if (g >= 1.0) {
        return 0.0;
    }
    return max(-(1.0 - p.proj.x - g) / p.proj.y, 0.0);
}

fn normal_at(c: vec2i) -> vec4f {
    let n = textureLoad(normal_tex, clamp_px(c), 0);
    return vec4f(n.xyz * 2.0 - 1.0, n.w);
}

// How much of the pixel its draw's fog left showing: the length aurora wrote.
fn fog_clear(n: vec4f) -> f32 {
    return min(length(n.xyz), 1.0);
}

fn unit(n: vec3f) -> vec3f {
    return n / max(length(n), 1e-4);
}

// Aurora's cutout hint: alpha-tested draws write normal alpha 1/3 (set_cutout_hints).
fn is_cutout(w: f32) -> bool {
    return w > 0.15 && w < 0.5;
}

// GXSetBackdropHint: the scene's backdrop (sky and cloud layers) writes normal alpha 2/3.
fn is_backdrop(w: f32) -> bool {
    return w > 0.5 && w < 0.85;
}

// A draw that wrote a normal (alpha 1).
fn has_normal(w: f32) -> bool {
    return w > 0.85;
}

// A neighbour's inverse distance; on a cutout, a cutout neighbour reads as level.
fn neighbour(c: vec2i, level: f32, cut: bool) -> f32 {
    if (cut && is_cutout(textureLoad(normal_tex, clamp_px(c), 0).w)) {
        return level;
    }
    return inv_dist(c);
}

// Seen through a cutout: a pixel that isn't one, farther than the cutout pixel at ic.
fn hole(c: vec2i, ic: f32) -> bool {
    return !is_cutout(textureLoad(normal_tex, clamp_px(c), 0).w) && inv_dist(c) < ic * 0.97;
}

// Whether the scene shows through within w pixels of c along dir.
fn hole_within(c: vec2i, dir: vec2i, ic: f32, w: i32) -> bool {
    for (var k = 1; k <= w; k++) {
        if (hole(c + dir * k, ic)) {
            return true;
        }
    }
    return false;
}

// A cutout strand with the scene showing through within w pixels on both sides: a bar of
// a lattice or filigree (Nasrad's palace gate), a twig, a frond or a hanging root.
fn thin_cutout(c: vec2i, ic: f32, w: i32) -> bool {
    return (hole_within(c, vec2i(-1, 0), ic, w) && hole_within(c, vec2i(1, 0), ic, w)) ||
           (hole_within(c, vec2i(0, -1), ic, w) && hole_within(c, vec2i(0, 1), ic, w));
}

// How much of a pixel the real clouds before it leave to see. They are a smaller picture, so only its samples of
// scenery as far off as the pixel count; with none round it (a rope against the sky) the pixel keeps its line.
fn cloud_clear(pos: vec2f, dist: f32) -> f32 {
    if (p.size.z <= 0.0) {
        return 1.0;
    }
    let lo = vec2i(textureDimensions(cloud_tex));
    let at = vec2i(pos / p.size.xy * vec2f(lo));
    var sum = 0.0;
    var count = 0.0;
    for (var y = -1; y <= 1; y++) {
        for (var x = -1; x <= 1; x++) {
            let c = clamp(at + vec2i(x, y), vec2i(0), lo - vec2i(1));
            if (abs(textureLoad(cloud_to, c, 0).r - dist) < 0.15 * dist) {
                sum += textureLoad(cloud_tex, c, 0).a;
                count += 1.0;
            }
        }
    }
    return select(1.0, 1.0 - (1.0 - sum / max(count, 1.0)) * p.size.z, count > 0.0);
}

// How far off a place in the frame is, in the world's units; the sky as the clouds' composite has it.
fn world_dist(at: vec2f) -> f32 {
    return min(1.0 / max(inv_dist(vec2i(at)), 1e-6) / p.heat.z, 1e5);
}

// The place whose scenery is seen at a pixel: another than its own through the hot air over the desert, where the clouds'
// composite has moved the colour by as much.
fn seen_at(at: vec2f) -> vec2f {
    if (p.heat.x <= 0.0) {
        return at;
    }
    let ndc = vec2f(at.x / p.size.x * 2.0 - 1.0, 1.0 - at.y / p.size.y * 2.0);
    let ray = normalize(vec3f((ndc.x + p.lens.z) / p.lens.x, (ndc.y + p.lens.w) / p.lens.y, -1.0));
    let dir = ray.x * p.row0.xyz + ray.y * p.row1.xyz + ray.z * p.row2.xyz;
    let up = dot(dir, p.up.xyz);
    let d = world_dist(at);
    let air = hot_air_in(p.heat.x, d, up, 0.16);
    if (air <= 0.01) {
        return at;
    }
    let moved = clamp(at + shimmer(dir, up, air, p.heat.y, p.size.y), vec2f(0.5), p.size.xy - 0.5);
    return select(at, moved, shimmers_to(world_dist(moved), d));
}

@fragment
fn fs(@builtin(position) pos: vec4f) -> @location(0) vec4f {
    let at = seen_at(pos.xy);
    let c = vec2i(at);
    let s = i32(p.look.x);
    let ic = inv_dist(c);
    if (ic <= 0.0) {
        discard;
    }
    // On a cutout (an alpha-tested leaf card, grass, a fence), a neighbour on another
    // cutout counts as level with the pixel: leaves are inked against the rest of the
    // scene and the sky, not each against the leaf behind it.
    let nc = normal_at(c);
    if (is_backdrop(nc.w)) {
        discard;
    }
    // What the distance and the fog leave of a line here. With nothing left its neighbours need no look.
    let fade = (1.0 - smoothstep(p.look.z, p.look.w, 1.0 / ic)) * select(1.0, fog_clear(nc), p.proj.w > 0.5);
    if (fade * p.look.y <= 0.001) {
        discard;
    }
    let cut = is_cutout(nc.w);
    let il = neighbour(c + vec2i(-s, 0), ic, cut);
    let ir = neighbour(c + vec2i(s, 0), ic, cut);
    let iu = neighbour(c + vec2i(0, -s), ic, cut);
    let id = neighbour(c + vec2i(0, s), ic, cut);
    let fold = max(2.0 * ic - il - ir, 2.0 * ic - iu - id) / ic;
    var edge = smoothstep(0.04, 0.12, fold);
    // A thin strand of a cutout gets no silhouette: inking both sides of every bar of
    // the palace gate's filigree turned it into a black tangle (Nasrad, docs/cel-shading.md).
    if (cut && edge > 0.0 && thin_cutout(c, ic, 3 * s)) {
        edge = 0.0;
    }

    if (has_normal(nc.w)) {
        let nr = normal_at(c + vec2i(s, 0));
        let nd = normal_at(c + vec2i(0, s));
        let un = unit(nc.xyz);
        var turn = 0.0;
        if (has_normal(nr.w)) {
            turn = max(turn, 1.0 - dot(un, unit(nr.xyz)));
        }
        if (has_normal(nd.w)) {
            turn = max(turn, 1.0 - dot(un, unit(nd.xyz)));
        }
        edge = max(edge, smoothstep(0.30, 0.45, turn));
    }

    var ink = edge * fade * p.look.y;
    if (ink > 0.001) {
        ink *= cloud_clear(at, 1.0 / ic);
    }
    if (ink <= 0.001) {
        discard;
    }
    return vec4f(0.06, 0.05, 0.09, ink);
}
)";

/* The shader and its layout (look_pipelines.hpp). */
void make_shader(const wgpu::Device &device) {
    wgpu::ShaderSourceWGSL source;
    const std::string code = std::string(skies_real_clouds_shimmer()) + Shader;
    source.code = code.c_str();
    const wgpu::ShaderModuleDescriptor descriptor{.nextInChain = &source, .label = "skies cel ink"};
    module = device.CreateShaderModule(&descriptor);

    const wgpu::BindGroupLayoutEntry entries[] = {
        {.binding = 0, .visibility = wgpu::ShaderStage::Fragment,
         .texture = {.sampleType = wgpu::TextureSampleType::UnfilterableFloat,
                     .viewDimension = wgpu::TextureViewDimension::e2D}},
        {.binding = 1, .visibility = wgpu::ShaderStage::Fragment,
         .texture = {.sampleType = wgpu::TextureSampleType::UnfilterableFloat,
                     .viewDimension = wgpu::TextureViewDimension::e2D}},
        {.binding = 2, .visibility = wgpu::ShaderStage::Vertex | wgpu::ShaderStage::Fragment,
         .buffer = {.type = wgpu::BufferBindingType::Uniform, .minBindingSize = UniformSize}},
        {.binding = 3, .visibility = wgpu::ShaderStage::Fragment,
         .texture = {.sampleType = wgpu::TextureSampleType::UnfilterableFloat,
                     .viewDimension = wgpu::TextureViewDimension::e2D}},
        {.binding = 4, .visibility = wgpu::ShaderStage::Fragment,
         .texture = {.sampleType = wgpu::TextureSampleType::UnfilterableFloat,
                     .viewDimension = wgpu::TextureViewDimension::e2D}},
    };
    const wgpu::BindGroupLayoutDescriptor layout_descriptor{
        .label = "skies cel ink", .entryCount = std::size(entries), .entries = entries};
    bind_layout = device.CreateBindGroupLayout(&layout_descriptor);
}

/* What stands in for the normals, once. Render worker. */
void make_no_normals(const wgpu::Device &device) {
    if (no_normals) {
        return;
    }
    const wgpu::TextureDescriptor texture_descriptor{
        .label = "skies cel no normals",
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

/* The ink's pipeline for a layout (look_pipelines.hpp). */
wgpu::RenderPipeline make_ink(const wgpu::Device &device, const aurora::gfx::RenderTargetLayout &layout) {
    const wgpu::PipelineLayoutDescriptor pipeline_layout_descriptor{
        .label = "skies cel ink", .bindGroupLayoutCount = 1, .bindGroupLayouts = &bind_layout};
    const wgpu::PipelineLayout pipeline_layout = device.CreatePipelineLayout(&pipeline_layout_descriptor);

    /* Ink over the scene colour, keeping its alpha; other attachments untouched. */
    static const wgpu::BlendState ink_blend{
        .color = {.operation = wgpu::BlendOperation::Add,
                  .srcFactor = wgpu::BlendFactor::SrcAlpha,
                  .dstFactor = wgpu::BlendFactor::OneMinusSrcAlpha},
        .alpha = {.operation = wgpu::BlendOperation::Add,
                  .srcFactor = wgpu::BlendFactor::Zero,
                  .dstFactor = wgpu::BlendFactor::One},
    };
    wgpu::ColorTargetState targets[aurora::gfx::MaxColorAttachments];
    for (uint32_t i = 0; i < layout.colorAttachmentCount; i++) {
        targets[i].format = layout.colorAttachments[i].format;
        if (i == aurora::gfx::SceneColorAttachmentIndex) {
            targets[i].blend = &ink_blend;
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
        /* Only what is nearer than where the ink ends (the shader's last_inked). With MSAA an edge's pixel would get its line in part. */
        .depthCompare = layout.sampleCount > 1              ? wgpu::CompareFunction::Always
                        : aurora::gfx::uses_reversed_z() ? wgpu::CompareFunction::LessEqual
                                                            : wgpu::CompareFunction::GreaterEqual,
    };
    const wgpu::RenderPipelineDescriptor descriptor{
        .label = "skies cel ink",
        .layout = pipeline_layout,
        .vertex = {.module = module, .entryPoint = "vs"},
        .primitive = {.topology = wgpu::PrimitiveTopology::TriangleList},
        .depthStencil = layout.depthStencilFormat != wgpu::TextureFormat::Undefined ? &depth : nullptr,
        .multisample = {.count = layout.sampleCount},
        .fragment = &fragment,
    };
    return device.CreateRenderPipeline(&descriptor);
}

int ink_enabled() { return enabled; }
LookPipelines pipelines("cel shading", ink_enabled, make_shader, make_ink);

void draw(const aurora::gfx::DrawContext &ctx, const wgpu::RenderPassEncoder &pass, const void *payload, size_t,
          void *) {
    Ink ink;
    memcpy(&ink, payload, sizeof(ink));
    Views views;
    {
        std::lock_guard lock(slot_mutex);
        views = std::move(slot_views[ink.slot]);
        slot_views[ink.slot] = {};
    }
    if (!views.depth) {
        return;
    }
    const wgpu::RenderPipeline pipeline = pipelines.drawing_for(ctx.device, ctx.layout);
    if (!pipeline) {
        return;
    }
    make_no_normals(ctx.device);
    /* Without clouds, or before their shaders are built, the stand-in: scenery 1 unit off, where none is. */
    const wgpu::TextureView cloud = skies_real_clouds_marched(), cloud_to = skies_real_clouds_marched_to();
    const bool clouds = cloud && cloud_to;
    const wgpu::BindGroupEntry entries[] = {
        {.binding = 0, .textureView = views.depth},
        {.binding = 1, .textureView = views.normal ? views.normal : no_normals},
        {.binding = 2, .buffer = ctx.uniformBuffer, .offset = ink.uniforms.offset, .size = UniformSize},
        {.binding = 3, .textureView = clouds ? cloud : no_normals},
        {.binding = 4, .textureView = clouds ? cloud_to : no_normals},
    };
    const wgpu::BindGroupDescriptor descriptor{
        .label = "skies cel ink", .layout = bind_layout, .entryCount = std::size(entries), .entries = entries};
    const wgpu::BindGroup group = ctx.device.CreateBindGroup(&descriptor);
    pass.SetPipeline(pipeline);
    pass.SetBindGroup(0, group);
    pass.SetViewport(0.0f, 0.0f, ink.width, ink.height, 0.0f, 1.0f);
    pass.SetScissorRect(0, 0, uint32_t(ink.width), uint32_t(ink.height));
    pass.Draw(3);
}

/* Whether the post pass runs: for the ink, the bloom, the stars, the clouds, the rays,
 * the PlayStation look or the Valkyria sketch. */
bool post_pass(void) {
    return enabled || skies_bloom_enabled() || skies_day_night_starry() || skies_real_clouds_enabled() ||
           skies_god_rays_enabled() || skies_weather_enabled() || skies_psx_enabled() || skies_painterly_enabled();
}

/* Lays the real clouds over the 3D scene drawn so far (--real-clouds). Game thread. */
void cloud_scene(void) {
    clouded = true;
    if (persp_m23 == 0.0f || aurora::gfx::is_offscreen()) {
        return;
    }
    skies_gx_end();
    skies_real_clouds_scene(persp_loaded);
    skies_light_beams_scene();
}

} // namespace

/*
 * skies_clouds_now (port; from skies_late_lists_draw, src/engine/graphics/deferred.c).
 * Game: none.
 * In: none.
 * Out: none.
 * Side effects: draws the real clouds, and the lamps' beams with them, over the 3D scene so far, unless this tick has had
 *   them. The other passes stay where they are, at the frame's switch to 2D.
 * Confirmed: by Valua only the trails differ from the picture with the clouds at the switch (Mac, 2026-12-26, 2da5b555).
 */
extern "C" void skies_clouds_now(void) {
    if (skies_real_clouds_enabled() && drew_3d && !clouded) {
        cloud_scene();
    }
}

/* Whether the tick has had its clouds. */
extern "C" int skies_clouds_laid(void) { return clouded; }

namespace {

/* Draws the god rays over the 3D scene drawn so far (--god-rays). Game thread. */
void ray_scene(void) {
    rayed = true;
    if (persp_m23 == 0.0f || aurora::gfx::is_offscreen()) {
        return;
    }
    skies_gx_end();
    skies_god_rays_scene(persp_loaded);
}

/* Draws the rain and the lightning over the 3D scene drawn so far (--weather). Game thread. */
void rain_scene(void) {
    rained = true;
    if (persp_m23 == 0.0f || aurora::gfx::is_offscreen()) {
        return;
    }
    skies_weather_scene();
}

/* Lays the night's stars over the 3D scene drawn so far (--day-night). Game thread. */
void star_scene(void) {
    starred = true;
    if (persp_m23 == 0.0f || aurora::gfx::is_offscreen() ||
        (skies_day_night_stars() <= 0.0f && !skies_photo_capturing())) {
        return;
    }
    skies_gx_end();
    skies_stars_draw(persp_loaded);
}

/* The depth row a mark kept (m22, m23), as the picture's lens has it: photo mode moves the far
 * plane out as its camera moves away (aurora_replay_set_lens). */
void picture_row(const void *data, float row[2]) {
    float projection[16] = {};
    memcpy(&projection[10], data, 2 * sizeof(float));
    aurora_replay_picture(nullptr, projection);
    memcpy(row, &projection[10], 2 * sizeof(float));
}

/*
 * bloom_again, ink_again (port; aurora_replay_mark callbacks, src/features/graphics/frame_rate.c).
 * Game: none; the bloom and the ink of a picture replayed between ticks under --fps.
 * In: the tick's perspective depth row (m22, m23), copied when bloom_scene or ink_scene
 *   marked the stream.
 * Out: none.
 * Side effects: run inside aurora_replay_draw (game thread) where the tick's pass ran:
 *   the same pass over the replay's own scene, skipped in an offscreen pass.
 * Confirmed: Mac runs 2026-11-15 at --fps 120 on the world map, Noxus's battle and the
 *   hideout (the development notes "Bloom and outlines"): blend 0 identical to
 *   the tick with --cel-shade, stray pixels as without the options but for swinging limbs.
 */
void bloom_again(const void *data, size_t) {
    float row[2];
    picture_row(data, row);
    if (!aurora::gfx::is_offscreen()) {
        skies_bloom_scene(row[0], row[1]);
    }
}

void ink(float m22, float m23);

void ink_again(const void *data, size_t) {
    float row[2];
    picture_row(data, row);
    if (!aurora::gfx::is_offscreen()) {
        ink(row[0], row[1]);
    }
}

/* The projection, then the stage (SKIES_PAINT_WHOLE, _SCENE or _FINISH). */
void paint_again(const void *data, size_t) {
    float projection[17];
    memcpy(projection, data, sizeof(projection));
    aurora_replay_picture(nullptr, projection);
    if (!aurora::gfx::is_offscreen()) {
        skies_painterly_scene(projection, int(projection[16]));
    }
}

/* Repaints the 3D scene drawn so far as a sketch (--valkyria). Game thread. Under the
 * world map's mist strips (`under`, skies_scene_overlay) it draws the scene's half (paint,
 * hatching, pencil), so the mist veils the pencil with the ship; at the next 2D load the
 * paper's half (grain, border, the pencil running on into it) goes over the mist. */
void paint_scene(bool under) {
    int stage = SKIES_PAINT_WHOLE;
    if (under) {
        stage = SKIES_PAINT_SCENE;
        painted_under = true;
    } else {
        stage = painted_under ? SKIES_PAINT_FINISH : SKIES_PAINT_WHOLE;
        painted = true;
    }
    if (persp_m23 == 0.0f || aurora::gfx::is_offscreen()) {
        return;
    }
    skies_gx_end();
    float mark[17];
    memcpy(mark, persp_loaded, sizeof(persp_loaded));
    mark[16] = float(stage);
    aurora_replay_mark(paint_again, mark, sizeof(mark));
    skies_painterly_scene(persp_loaded, stage);
}

/* Whether the ink is drawn: --valkyria's pencil replaces it. */
bool inking(void) {
    return enabled && !skies_painterly_enabled();
}

/* Blooms the 3D scene drawn so far. Game thread. */
void bloom_scene(void) {
    bloomed = true;
    if (persp_m23 == 0.0f || aurora::gfx::is_offscreen()) {
        return;
    }
    skies_gx_end();
    const float row[2] = {persp_m22, persp_m23};
    aurora_replay_mark(bloom_again, row, sizeof(row));
    skies_bloom_scene(persp_m22, persp_m23);
}

/* The PlayStation look's post pass of a picture replayed between ticks under --fps. */
void psx_again(const void *, size_t) {
    if (!aurora::gfx::is_offscreen()) {
        skies_psx_scene();
    }
}

/* Brings the 3D scene drawn so far down to the PlayStation's 240 lines and 15-bit colour
 * (--psx). Last of the passes, so it takes in the bloom and the ink. It waits for the
 * frame's first 3D draw, as the clouds and rays do: a frame that ends in perspective
 * starts the next one in it, and a switch to 2D before anything is drawn ran the pass
 * over an empty frame and left the scene unpixelated (Crescent Isle, 42 of 121 frames).
 * Game thread. */
void psx_scene(void) {
    psxed = true;
    if (persp_m23 == 0.0f || aurora::gfx::is_offscreen()) {
        return;
    }
    skies_gx_end();
    aurora_replay_mark(psx_again, nullptr, 0);
    skies_psx_scene();
}

/* Whether the bloom (and the PlayStation look) waits: the field's display-list pass has
 * copied the frame and not ended. */
bool in_list_pass(void) {
    return big_copies > 0 && deferred_field_list_count != 0;
}

/* Inks the 3D scene drawn so far. Game thread. Its callers wait for drew_3d, the frame's
 * first draw under a perspective projection: Nasrad's upper city starts its frames with a
 * 2D quad, and inking at that first switch inked an empty frame (docs/cel-shading.md). */
void ink_scene(void) {
    inked = true;
    if (persp_m23 == 0.0f || aurora::gfx::is_offscreen()) {
        return;
    }
    skies_gx_end();
    const float row[2] = {persp_m22, persp_m23};
    aurora_replay_mark(ink_again, row, sizeof(row));
    ink(persp_m22, persp_m23);
}

/*
 * ink (port).
 * Game: none; the outline pass of --cel-shade, from ink_scene and ink_again.
 * In: the perspective projection's depth row (m22, m23).
 * Out: none.
 * Side effects: snapshots aurora's depth and normal targets and queues a full-screen
 *   draw that blends ink over the scene's edges. The lines are a pixel at 480 lines,
 *   fade over 15% to 50% of the far plane, and fade with each pixel's fog (the normal's
 *   length, aurora::gfx::ResolvedTargets; SKIES_CEL_INK_FOG=0 turns that off) and with
 *   the real clouds before it, which drew over the land and left its lines in the air. Over
 *   the desert the lines waver with the scenery in the hot air.
 * Confirmed: Mac 2026-11-24, Yafutoma Airspace and the stormy world map at 1920x1080,
 *   --fps 30 and 120: islands in the fog lose their lines with the islands, near ones
 *   keep them; the village and the rift byte-identical.
 *   Mac 2026-12-26 (f8a8adc1), a storm among the tornadoes: the lines of land the clouds hide
 *   are gone, near stones and the ship's masts keep theirs; without clouds nothing changes.
 */
void ink(float m22, float m23) {
    aurora::gfx::ResolvedTargets snapshot;
    if (!aurora::gfx::resolve_pass({.color = false, .depth = true, .normal = true}, snapshot) || !snapshot.depth) {
        return;
    }
    if (draw_type == aurora::gfx::InvalidDrawType) {
        draw_type = aurora::gfx::register_draw_type({.label = "skies cel ink", .draw = draw, .colorOnly = true});
    }
    /* Lines one pixel wide at the console's 480 lines, scaled with the render size. */
    const float step = std::max(1.0f, float(snapshot.height) / 480.0f + 0.25f);
    /* GX's far plane is m23 / m22; lines fade out over the far part of the view. */
    const float far = m22 != 0.0f ? m23 / m22 : 10000.0f;
    /* SKIES_CEL_INK_FOG=0 inks as before the fog fade, for comparing. */
    static const bool fog_fade = [] {
        const char *value = getenv("SKIES_CEL_INK_FOG");
        return value == nullptr || strcmp(value, "0") != 0;
    }();
    float params[UniformSize / 4] = {
        m22, m23, aurora::gfx::uses_reversed_z() ? 1.0f : 0.0f, fog_fade ? 1.0f : 0.0f,
        float(int(step)), 0.85f, far * 0.15f, far * 0.5f,
        float(snapshot.width), float(snapshot.height), skies_real_clouds_cover(), 0.0f,
    };
    /* The hot air over the desert moves the scenery under the ink (weather.cpp's out[56], after the clouds' own uniforms). */
    if (const float *clouds = skies_real_clouds_picture(); clouds != nullptr) {
        params[12] = clouds[CloudUniformSize / 4 - WeatherFloats + 56];
        params[13] = clouds[7];
        params[14] = clouds[15];
        memcpy(&params[16], &clouds[0], 4 * sizeof(float));
        memcpy(&params[20], &clouds[12], 12 * sizeof(float));
        memcpy(&params[32], &clouds[28], 3 * sizeof(float));
    }
    Ink ink{
        .uniforms = aurora::gfx::push_uniform(reinterpret_cast<const uint8_t *>(params), sizeof(params)),
        .width = float(snapshot.width),
        .height = float(snapshot.height),
    };
    {
        std::lock_guard lock(slot_mutex);
        ink.slot = next_slot++ % Slots;
        slot_views[ink.slot] = {snapshot.depth, snapshot.normal};
    }
    aurora::gfx::push_custom_draw(draw_type, &ink, sizeof(ink));
}

} // namespace

extern "C" int skies_cel_shade_configure(const char *mode) {
    const bool lines = mode == nullptr || strcmp(mode, "lines") == 0;
    const bool bands = mode == nullptr || strcmp(mode, "bands") == 0;
    if (!lines && !bands) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--cel-shade=%s: expected lines or bands", mode);
        return 0;
    }
    enabled = lines;
    /* Toon bands are aurora's (lib/gx/shader.cpp, the itsendymion/aurora fork): lit
     * channels lit per pixel, each light's diffuse term in three bands. */
    aurora::gfx::set_toon_lighting(bands);
    aurora::gfx::set_cutout_hints(lines || skies_painterly_enabled());
    skies_log(SKIES_LOG_INFO, MODULE, "cel shading: outlines %s, light bands %s", lines ? "on" : "off",
              bands ? "on" : "off");
    return 1;
}

extern "C" void skies_cel_shade_off(void) {
    enabled = false;
    aurora::gfx::set_toon_lighting(false);
    aurora::gfx::set_cutout_hints(skies_painterly_enabled());
}

/*
 * skies_cel_shade_passes (port; from GXSetProjection's adapter, and the 2.0 scene path's
 *   run_held in src/features/graphics/scene.c).
 * Game: none; the frame goes from 3D to 2D.
 * In: none.
 * Out: none.
 * Side effects: runs each pass (the clouds, the stars, the shafts, the bloom, the sketch, the
 *   ink, the PlayStation look) that a frame which drew 3D has not had.
 * Confirmed: as the adapter, whose code it was.
 */
extern "C" void skies_cel_shade_passes(void) {
    if (skies_real_clouds_enabled() && drew_3d && !clouded) {
        cloud_scene();
    }
    if (skies_day_night_starry() && drew_3d && !starred) {
        star_scene();
    }
    if (skies_god_rays_enabled() && drew_3d && !rayed) {
        ray_scene();
    }
    if (skies_weather_enabled() && drew_3d && !rained) {
        rain_scene();
    }
    if (skies_bloom_enabled() && drew_3d && !bloomed && !in_list_pass()) {
        bloom_scene();
    }
    /* Under a screen-space strip of the scene, the world map's mist
     * (skies_scene_overlay), the sketch draws only its scene half and finishes
     * at the next 2D load; the PlayStation look after it waits too. */
    const bool overlay = skies_scene_overlay != 0 && skies_painterly_enabled();
    if (skies_painterly_enabled() && drew_3d && !painted && !(overlay && painted_under)) {
        paint_scene(overlay);
    }
    if (inking() && drew_3d && !inked) {
        ink_scene();
    }
    if (skies_psx_enabled() && drew_3d && !psxed && !in_list_pass() && !overlay) {
        psx_scene();
    }
}

/*
 * GXSetProjection (bridge adapter, config/bridge.json).
 * Game: every 3D/2D switch of the Ninja library's render presets (view_load_projection_lit_no_model and its
 *   siblings, perspective model_projection; view_load_screen_projection, orthographic projection_2d).
 * In: the 4x4 projection, row-major as the SDK's Mtx44; the projection type.
 * Out: none.
 * Side effects: loads the projection into aurora (with --widescreen, the 2D one keeps
 *   its 4:3 shape in the wide frame: src/features/graphics/widescreen.c). With
 *   --cel-shade, remembers the perspective depth row and inks the scene at the frame's
 *   first switch from perspective to orthographic; with --valkyria, a switch made for the
 *   world map's mist strips (skies_scene_overlay) draws the sketch's scene half, and the
 *   next 2D load its paper half.
 * Confirmed (the mist): Mac trace 2026-12-13 of the Delphinus by Yafutoma at tick 2800,
 *   the frame's first 2D load from fld_sfilter_task (docs/valkyria.md).
 * Confirmed: read from the decomp's preset functions; the
 *   switch point is checked in a run with --cel-shade (docs/cel-shading.md).
 */
extern "C" void fn_80251F8C(const void *mtx, GXProjectionType type) {
    skies_gx_end();
    skies_scene_note_projection(static_cast<const float *>(mtx), int(type)); /* the scene path (scene.c) */
#if defined(SKIES_HAVE_BACKTRACE)
    static const char *trace = getenv("SKIES_CEL_TRACE_FRAME");
    if (trace != nullptr && skies_vi_frames() == unsigned(atoi(trace))) {
        void *frames[8];
        const int depth = backtrace(frames, 8);
        std::string chain;
        for (int i = 1; i < depth; i++) {
            Dl_info info{};
            dladdr(frames[i], &info);
            chain += " < ";
            chain += info.dli_sname ? info.dli_sname : "?";
        }
        skies_log(SKIES_LOG_INFO, MODULE, "trace: %s%s", type == GX_PERSPECTIVE ? "perspective" : "ortho",
                  chain.c_str());
    }
#endif
    if (skies_real_clouds_enabled()) {
        skies_real_clouds_projection(static_cast<const float *>(mtx), type == GX_PERSPECTIVE);
    }
    if (post_pass()) {
        const float *m = static_cast<const float *>(mtx);
        if (type == GX_PERSPECTIVE) {
            to_persp += !perspective;
            persp_m22 = m[10];
            persp_m23 = m[11];
            memcpy(persp_loaded, m, sizeof(persp_loaded));
            perspective = true;
            scene_3d = true;
        } else {
            to_ortho += perspective;
            perspective = false;
            if (!skies_scene_hold_passes()) { /* else the scene path runs them in their place (scene.c) */
                skies_cel_shade_passes();
            }
        }
    }
    GXSetProjection(skies_widescreen_projection(mtx, type), type);
}

namespace {

/* A chunk model's bounding sphere, after its two list pointers (NjChunkModel, src/game/include/njobject.h). */
struct NjSphere {
    uint32_t lists[2];
    float centre[3], radius;
};

/* The models the ink leaves alone though they are scenery: the swirl's two, and the frame
 * each was last named in. A model's address can be another's once its map is gone, so a name
 * holds for a few ticks only. */
struct UninkedModel {
    const void *model;
    unsigned frame;
};
UninkedModel uninked[2];
constexpr unsigned UninkedFrames = 8;
bool drawing_uninked;

/* A ship battle's sky: flat sheets of cloud over and under the ships, each of radius 16,463 or 16,779 and the camera well inside
 * that. The largest of the scenery is 11,641 (Gregorio's cliffs), and Draco's wall, 7,354, holds the camera too. */
constexpr float ShipSkyRadius = 14000.0f;

bool ship_sky(const NjSphere &sphere) {
    if (matrix_stack_top == nullptr || !ship_battle_running()) {
        return false;
    }
    float distance = 0.0f, scale = 0.0f;
    for (int row = 0; row < 3; row++) {
        const float *m = matrix_stack_top[row];
        const float c = m[0] * sphere.centre[0] + m[1] * sphere.centre[1] + m[2] * sphere.centre[2] + m[3];
        distance += c * c;
        scale += std::sqrt(m[0] * m[0] + m[1] * m[1] + m[2] * m[2]) / 3.0f;
    }
    const float radius = sphere.radius * scale;
    return radius >= ShipSkyRadius && std::sqrt(distance) < radius * 0.5f;
}

/* A battle on foot: its sky is a dome, flat sheets of cloud and a painted curtain round the middle of the place, 2,511 to 23,688
 * in radius, with the centre at most 0.64 of that from the middle (the curtain behind Yafutoma's terrace). Scenery that large has
 * its centre farther out (0.78 and more: the walls of the shaft of stage 48), and a room's own pieces are smaller (2,396 and
 * less). Where the camera is does not count: it moves, and lines would come and go. */
constexpr float FootSkyRadius = 2500.0f;
constexpr int MAIN_MODE_BATTLE = 7; /* main_mode.h */

bool foot_sky(const NjSphere &sphere) {
    if (matrix_stack_top == nullptr || main_mode != MAIN_MODE_BATTLE) {
        return false;
    }
    float scale = 0.0f, middle = 0.0f;
    for (int axis = 0; axis < 3; axis++) {
        const float *m = matrix_stack_top[axis];
        scale += std::sqrt(m[0] * m[0] + m[1] * m[1] + m[2] * m[2]) / 3.0f;
        middle += sphere.centre[axis] * sphere.centre[axis];
    }
    return sphere.radius * scale >= FootSkyRadius && std::sqrt(middle) < sphere.radius * 0.7f;
}

/* The arena a spell of a battle on foot is cast in: one set of three models for every colour, lit, round the middle of the place.
 * Its wall of haze (618.7 in radius, the centre 53 up) has rims that stand in the air against the piece behind it (623.3).
 * The rule takes that one model, known by its size, and nothing near it. */
constexpr float SpellHazeRadius = 618.7f, SpellHazeHeight = 53.0f;

bool spell_haze(const NjSphere &sphere) {
    return main_mode == MAIN_MODE_BATTLE && std::fabs(sphere.radius - SpellHazeRadius) < 0.5f &&
           std::fabs(sphere.centre[1] - SpellHazeHeight) < 1.0f;
}

} // namespace

/*
 * skies_cel_shade_leave_model (port; called by cued_scripted_actor_task, src/game/field/scripted_actors.c).
 * Game: none.
 * In: a chunk model that is about to be queued for drawing, and which of the two it is (0 or 1).
 * Out: none.
 * Side effects: the ink draws no line on it for the next few frames. The model is named, not
 *   the draw: a see-through strip is drawn from the staged list after its task has returned.
 * Confirmed: see skies_cel_shade_model.
 */
extern "C" void skies_cel_shade_leave_model(int which, const void *model) {
    uninked[which & 1] = {model, skies_vi_frames()};
}

/*
 * skies_cel_shade_model (port; called by chunk_cpu_draw_model_lit_bank1, src/engine/render/chunk_cpu.c).
 * Game: none.
 * In: the chunk model that starts drawing, or null when it is done.
 * Out: none.
 * Side effects: while a model skies_cel_shade_leave_model named draws, or a sheet of a ship
 *   battle's sky (ship_sky) or the haze round a spell's arena (spell_haze), skies_cel_shade_draw marks its draws as it
 *   marks a backdrop's.
 *   Its depth stays, so nothing else changes. The real clouds' own test for a backdrop
 *   (skies_real_clouds_sky_model) is not asked for a lit model without the weather, and is
 *   left as it is: what it takes goes to the far plane.
 * Confirmed: with --real-clouds the line across the foot of the picture is gone in 18 frames of
 *   sailing (2270 to 2670), and where it was the picture is that of the clouds without the
 *   ink; with the outlines alone or no option nothing changes (Mac, 2026-12-23).
 *   The ship battle's sky: the stair-stepped lines are gone in battles 530 and 520, the ships, Draco's wall and
 *   Gregorio's cliffs keep their outlines, and without the outlines nothing changes (Mac, 2026-12-30, be9e1a64).
 *   The spells' haze: its thin lines are gone in Pyrum, Pyrulen, Crystalum, Wevlum and Riselem, the caster and the
 *   enemies keep theirs, Electrum is the same to the pixel, and so is Pyrum without the outlines (Mac, 2027-01-01).
 */
extern "C" void skies_cel_shade_model(const void *model) {
    drawing_uninked = false;
    for (const UninkedModel &named : uninked) {
        drawing_uninked |= model != nullptr && named.model == model && skies_vi_frames() - named.frame <= UninkedFrames;
    }
    if (model != nullptr && !drawing_uninked) {
        const NjSphere &sphere = *static_cast<const NjSphere *>(model);
        drawing_uninked = ship_sky(sphere) || spell_haze(sphere);
    }
}

/*
 * skies_cel_shade_battle_model (port; called by chunk_cpu_draw_model_effect, src/engine/render/chunk_cpu.c).
 * Game: none.
 * In: the chunk model that starts drawing, or null when it is done.
 * Out: none.
 * Side effects: while the sky of a battle on foot draws (foot_sky), skies_cel_shade_draw marks its draws as it marks
 *   a backdrop's, so the ink draws no line on it. Its depth stays, so nothing else changes.
 * Confirmed: the line round the sheet of cloud is gone on Yafutoma's terrace (stage 76) and two ships' decks (72 and 1); the
 *   characters, railings, cliffs and masts keep theirs; an indoor battle (8) and a ship battle (530) are the same to
 *   the pixel (Mac, 2027-01-01).
 */
extern "C" void skies_cel_shade_battle_model(const void *model) {
    drawing_uninked = model != nullptr && foot_sky(*static_cast<const NjSphere *>(model));
}

/*
 * skies_cel_shade_draw (port; called by GXBegin's and GXCallDisplayList's adapters,
 *   src/sdk/gx_draw.c).
 * Game: none; a draw is about to start.
 * In: none.
 * Out: none.
 * Side effects: notes that the frame drew 3D when a perspective projection is loaded,
 *   which the real clouds and the god rays wait for (the Dark Rift's frames start with a
 *   2D quad before any 3D; see the top of this file). With the outlines on, tells aurora
 *   whether the draw is a backdrop (GXSetBackdropHint), which the ink leaves alone
 *   (SKIES_CEL_BACKDROP=0 leaves the hint off, for comparing).
 * Confirmed: SKIES_CEL_TRACE_FRAME=2790 on the Dark Rift save: the frame's only switch to
 *   2D came from primitive_coloured_strip_2d ahead of every 3D draw, and --real-clouds
 *   drew nothing there until this ran (a development branch, 2026-11-12).
 *   Backdrop hint: Crescent Isle's walk to the cliff, 2026-12-07 (docs/cel-shading.md).
 */
extern "C" void skies_cel_shade_draw(void) {
    drew_3d = drew_3d || perspective;
    /* SKIES_CEL_BACKDROP=0 inks backdrops as before the hint, for comparing. */
    static const bool backdrops = [] {
        const char *value = getenv("SKIES_CEL_BACKDROP");
        return value == nullptr || strcmp(value, "0") != 0;
    }();
    if ((enabled || skies_painterly_enabled()) && backdrops) {
        /* Every draw says whether it is a backdrop: the field records its draws into
         * display lists and replays them sorted, so the hint must travel with each. */
        GXSetBackdropHint(perspective && (skies_real_clouds_backdrop() || drawing_uninked) ? 1 : 0);
    }
}

/*
 * skies_cel_shade_outlines (port; called by chunk_cpu_draw_model_plain, src/engine/render/chunk_cpu.c).
 * Game: none.
 * In: none.
 * Out: 1 when --cel-shade's outlines are on, else 0.
 * Side effects: none; with it on, chunk_cpu_draw_model_plain tracks which models are
 *   backdrops (skies_real_clouds_sky_model) for skies_cel_shade_draw's hint.
 * Confirmed: Crescent Isle walk to the cliff (2026-12-07, docs/cel-shading.md).
 */
extern "C" int skies_cel_shade_outlines(void) {
    return enabled || skies_painterly_enabled();
}

/*
 * skies_cel_shade_before_copy (port; called by GXCopyTex's adapter, src/sdk/gx_copy.cpp).
 * Game: the field's post pass deferred_replay_field_lists copies the frame's red channel (GX_CTF_R8, in
 *   screen_filter_clear_and_copy) before it loads the 2D projection, and screen_filter_apply composites the copy
 *   back over the frame.
 * In: none; called before a colour copy of 90% of the EFB or more.
 * Out: none.
 * Side effects: with --real-clouds, --god-rays and --cel-shade, draws the clouds and
 *   rays and inks a frame that drew 3D and has not had them yet, so the copy carries
 *   them. With --bloom, counts the copy, so the bloom waits out the field's display-list
 *   pass.
 * Confirmed: in the Lower City Inn the outlines kept the red channel exactly (off
 *   (79, 90, 88), lines (79, 24, 33)) until this ran; SKIES_CEL_TRACE_FRAME's backtraces
 *   put the frame's first 2D load in screen_filter_clear_and_copy.
 */
extern "C" void skies_cel_shade_before_copy(void) {
    if (skies_real_clouds_enabled() && drew_3d && !clouded) {
        cloud_scene();
    }
    if (skies_god_rays_enabled() && drew_3d && !rayed) {
        ray_scene();
    }
    if (skies_weather_enabled() && drew_3d && !rained) {
        rain_scene();
    }
    if (skies_painterly_enabled() && drew_3d && !painted) {
        paint_scene(false);
    }
    if (inking() && drew_3d && !inked) {
        ink_scene();
    }
    if ((skies_bloom_enabled() && drew_3d && !bloomed) || (skies_psx_enabled() && drew_3d && !psxed)) {
        big_copies++;
    }
}

/* Whether the projection loaded last is a perspective one (tracked while the post pass
 * is on), for SKIES_BLOOM_SURVEY. */
extern "C" int skies_cel_shade_perspective(void) {
    return perspective;
}

/*
 * GXCopyDisp (bridge adapter, config/bridge.json).
 * Game: the end of every frame (frame_pacing_wait), and the boot-time clears.
 * In: the external frame buffer; whether to clear the EFB.
 * Out: none.
 * Side effects: copies the EFB for display. With the post pass's options (--cel-shade,
 *   --bloom, --day-night, --real-clouds, --god-rays), first runs the passes a frame that
 *   drew 3D has not had (it never switched to 2D after it), then starts the next frame's
 *   bookkeeping; with --real-clouds, tells the clouds a frame starts; with --widescreen,
 *   blacks out the sides of a shot --cutscene-bars shows at 4:3 (widescreen_bars.cpp).
 * Confirmed: as GXSetProjection's adapter.
 */
extern "C" void fn_8024F194(void *dest, int clear) {
    skies_gx_end();
    skies_frame_rate_note_copy_disp();
    skies_fine_rocks_frame_end();
    if (post_pass()) {
        if (skies_real_clouds_enabled() && drew_3d && !clouded) {
            cloud_scene();
        }
        if (skies_day_night_starry() && drew_3d && !starred) {
            star_scene();
        }
        if (skies_god_rays_enabled() && drew_3d && !rayed) {
            ray_scene();
        }
        if (skies_weather_enabled() && drew_3d && !rained) {
            rain_scene();
        }
        if (skies_bloom_enabled() && drew_3d && !bloomed) {
            bloom_scene();
        }
        if (skies_painterly_enabled() && drew_3d && !painted) {
            paint_scene(false);
        }
        if (inking() && drew_3d && !inked) {
            ink_scene();
        }
        if (skies_psx_enabled() && drew_3d && !psxed) {
            psx_scene();
        }
        /* The presets load a projection only when it changes, so a frame starts in
         * the projection the last one ended with. */
        if (to_persp != last_to_persp || to_ortho != last_to_ortho) {
            skies_log(SKIES_LOG_DEBUG, MODULE, "frame %u: %u switches to perspective, %u to ortho%s",
                      skies_vi_frames(), to_persp, to_ortho, scene_3d ? "" : " (no 3D)");
            last_to_persp = to_persp;
            last_to_ortho = to_ortho;
        }
        to_persp = to_ortho = 0;
        scene_3d = perspective;
        inked = false;
        bloomed = false;
        starred = false;
        skies_stars_frame_end();
        drew_3d = false;
        clouded = false;
        rayed = false;
        rained = false;
        psxed = false;
        painted = false;
        painted_under = false;
        big_copies = 0;
    }
    if (skies_real_clouds_enabled()) {
        skies_real_clouds_frame_end();
    }
    skies_psx_frame();
    skies_widescreen_bars(); /* --cutscene-bars: the frame at 4:3 in a listed shot */
    GXCopyDisp(dest, GXBool(clear));
}

/* Save states (src/features/savestate): the 3D projection loaded last, and which passes the frame has had. */
extern "C" void skies_state_passes(SkiesState *state) {
    SKIES_STATE_VALUE(state, perspective);
    SKIES_STATE_VALUE(state, scene_3d);
    SKIES_STATE_VALUE(state, inked);
    SKIES_STATE_VALUE(state, bloomed);
    SKIES_STATE_VALUE(state, starred);
    SKIES_STATE_VALUE(state, drew_3d);
    SKIES_STATE_VALUE(state, clouded);
    SKIES_STATE_VALUE(state, rayed);
    SKIES_STATE_VALUE(state, psxed);
    SKIES_STATE_VALUE(state, painted);
    SKIES_STATE_VALUE(state, painted_under);
    SKIES_STATE_VALUE(state, persp_loaded);
    SKIES_STATE_VALUE(state, big_copies);
    SKIES_STATE_VALUE(state, persp_m22);
    SKIES_STATE_VALUE(state, persp_m23);
    SKIES_STATE_VALUE(state, uninked);
}
