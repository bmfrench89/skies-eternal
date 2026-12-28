/*
 * PlayStation look (--psx, docs/psx.md). Off by default; a port enhancement with no
 * console counterpart: Skies as if it had been a PlayStation game.
 *
 * Two halves:
 * - aurora's (aurora::gfx::set_psx_mode, the itsendymion/aurora fork): perspective draws
 *   snap their vertices to the pixels of a 240-line screen (the console's GTE gave
 *   whole-pixel screen coordinates, so geometry jitters and wobbles as it moves),
 *   interpolate texture coordinates without perspective correction (affine mapping:
 *   textures bend and swim on large triangles near the camera) and sample textures
 *   nearest, without mipmaps.
 * - this file's: a post pass over the 3D scene that brings it down to 240 lines (each
 *   cell of the grid shows the scene's colour at its centre, unfiltered) and to the
 *   console's 15-bit colour (5 bits a channel) through its 4x4 ordered dither.
 *
 * The pass runs at the cel-shading pass's point (src/features/graphics/cel_shade.cpp), last,
 * after the bloom and the ink: over the 3D scene, before the 2D overlay (menus, the
 * battle HUD, text), which stays sharp, never in an offscreen pass. In the field it waits
 * out the display-list pass as the bloom does, so the save crystals and other effects
 * drawn after it are brought down with the rest.
 *
 * SKIES_PSX_LINES=<n> sets the post pass's lines (240 by default; aurora's snap grid
 * stays at 240). SKIES_PSX_DITHER=0 truncates to 15 bits without the dither.
 */

#include <aurora/gfx.h>
#include <aurora/gfx.hpp>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <vector>

extern "C" {
#include "platform.h"
int battle_running(void); /* src/game/battle/battle_access.c */
}

#define MODULE "skies::psx"

namespace {

bool enabled; /* the post pass (low resolution, 15-bit colour) */
aurora::gfx::PsxMode geometry_mode; /* aurora's half as configured */

/* The draw's payload: the snapshot's slot and its uniforms. */
struct Post {
    uint32_t slot;
    aurora::gfx::Range uniforms;
    float width, height;
};

/* Snapshots waiting for their draw (see cel_shade.cpp's Slots). */
constexpr uint32_t Slots = 16;
std::mutex slot_mutex;
wgpu::TextureView slot_views[Slots];
uint32_t next_slot;

struct Pipeline {
    aurora::gfx::RenderTargetLayout layout;
    wgpu::RenderPipeline pipeline;
};

/* Render worker only. */
std::vector<Pipeline> pipelines;
wgpu::BindGroupLayout bind_layout;
wgpu::ShaderModule module;
aurora::gfx::DrawTypeId draw_type;

/*
 * Each cell of a grid of `lines` rows (square cells) shows the scene's colour at the
 * cell's centre, as the console would have drawn it at that resolution with no
 * filtering. The colour is then brought to 5 bits a channel the way the GPU's dither
 * did: a 4x4 offset (-4 to +3, in 8-bit steps) by the cell's position, added before the
 * low three bits are dropped.
 */
const char *const Shader = R"(
struct Params {
    size: vec4f,  // target width, height, cell size in pixels, dither (0 or 1)
};
@group(0) @binding(0) var color_tex: texture_2d<f32>;
@group(0) @binding(1) var<uniform> p: Params;

@vertex
fn vs(@builtin(vertex_index) index: u32) -> @builtin(position) vec4f {
    var corners = array<vec2f, 3>(vec2f(-1.0, -1.0), vec2f(3.0, -1.0), vec2f(-1.0, 3.0));
    return vec4f(corners[index], 0.0, 1.0);
}

@fragment
fn fs(@builtin(position) pos: vec4f) -> @location(0) vec4f {
    let cell = p.size.z;
    let lp = floor(pos.xy / cell);
    let src = clamp(vec2i((lp + 0.5) * cell), vec2i(0), vec2i(p.size.xy) - vec2i(1));
    let c = textureLoad(color_tex, src, 0).rgb;
    var dither = array<f32, 16>(-4.0, 0.0, -3.0, 1.0,
                                2.0, -2.0, 3.0, -1.0,
                                -3.0, 1.0, -4.0, 0.0,
                                3.0, -1.0, 2.0, -2.0);
    let i = (u32(lp.y) & 3u) * 4u + (u32(lp.x) & 3u);
    let c8 = clamp(floor(c * 255.0 + 0.5) + dither[i] * p.size.w, vec3f(0.0), vec3f(255.0));
    let c5 = floor(c8 / 8.0);
    return vec4f(c5 / 31.0, 1.0);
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
        const wgpu::ShaderModuleDescriptor descriptor{.nextInChain = &source, .label = "skies psx"};
        module = device.CreateShaderModule(&descriptor);

        const wgpu::BindGroupLayoutEntry entries[] = {
            {.binding = 0, .visibility = wgpu::ShaderStage::Fragment,
             .texture = {.sampleType = wgpu::TextureSampleType::UnfilterableFloat,
                         .viewDimension = wgpu::TextureViewDimension::e2D}},
            {.binding = 1, .visibility = wgpu::ShaderStage::Fragment,
             .buffer = {.type = wgpu::BufferBindingType::Uniform, .minBindingSize = 16}},
        };
        const wgpu::BindGroupLayoutDescriptor layout_descriptor{
            .label = "skies psx", .entryCount = 2, .entries = entries};
        bind_layout = device.CreateBindGroupLayout(&layout_descriptor);
    }

    const wgpu::PipelineLayoutDescriptor pipeline_layout_descriptor{
        .label = "skies psx", .bindGroupLayoutCount = 1, .bindGroupLayouts = &bind_layout};
    const wgpu::PipelineLayout pipeline_layout = device.CreatePipelineLayout(&pipeline_layout_descriptor);

    /* The scene colour replaced, its alpha kept; other attachments untouched. */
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
        .label = "skies psx",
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
    Post post;
    memcpy(&post, payload, sizeof(post));
    wgpu::TextureView color;
    {
        std::lock_guard lock(slot_mutex);
        color = std::move(slot_views[post.slot]);
        slot_views[post.slot] = {};
    }
    if (!color) {
        return;
    }
    const wgpu::RenderPipeline &pipeline = pipeline_for(ctx.device, ctx.layout);
    const wgpu::BindGroupEntry entries[] = {
        {.binding = 0, .textureView = color},
        {.binding = 1, .buffer = ctx.uniformBuffer, .offset = post.uniforms.offset, .size = 16},
    };
    const wgpu::BindGroupDescriptor descriptor{
        .label = "skies psx", .layout = bind_layout, .entryCount = 2, .entries = entries};
    const wgpu::BindGroup group = ctx.device.CreateBindGroup(&descriptor);
    pass.SetPipeline(pipeline);
    pass.SetBindGroup(0, group);
    pass.SetViewport(0.0f, 0.0f, post.width, post.height, 0.0f, 1.0f);
    pass.SetScissorRect(0, 0, uint32_t(post.width), uint32_t(post.height));
    pass.Draw(3);
}

float env_float(const char *name, float fallback) {
    const char *value = getenv(name);
    return value != nullptr && *value != '\0' ? float(atof(value)) : fallback;
}

} // namespace

/*
 * skies_psx_configure (port; called by main for --psx, src/app/main.c).
 * Game: none.
 * In: mode: NULL for the whole look, "steady" for the look without the wobble (the post
 *   pass and nearest sampling, no snapping and no affine textures), "geometry" for
 *   aurora's half alone (snapping, affine textures, nearest sampling), "screen" for the
 *   post pass alone (240 lines, dithered 15-bit colour).
 * Out: 1, or 0 having logged why for another mode.
 * Side effects: turns the halves on.
 * Confirmed: prototype (docs/psx.md).
 */
extern "C" int skies_psx_configure(const char *mode) {
    const bool steady = mode != nullptr && strcmp(mode, "steady") == 0;
    const bool geometry = mode == nullptr || steady || strcmp(mode, "geometry") == 0;
    const bool screen = mode == nullptr || steady || strcmp(mode, "screen") == 0;
    if (!geometry && !screen) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--psx=%s: expected steady, geometry or screen", mode);
        return 0;
    }
    enabled = screen;
    geometry_mode = {};
    geometry_mode.enabled = geometry;
    /* Steady: the console's pixels and textures without its wobble. */
    geometry_mode.snap = !steady;
    geometry_mode.affine = !steady;
    aurora::gfx::set_psx_mode(geometry_mode);
    skies_log(SKIES_LOG_INFO, MODULE, "PlayStation look: wobble %s, nearest textures %s, screen %s",
              geometry && !steady ? "on" : "off", geometry ? "on" : "off", screen ? "on" : "off");
    return 1;
}

extern "C" void skies_psx_off(void) {
    enabled = false;
    geometry_mode = {};
    aurora::gfx::set_psx_mode(geometry_mode);
}

extern "C" int skies_psx_enabled(void) { return enabled; }

/*
 * skies_psx_scene (port; called by the cel-shading pass, src/features/graphics/cel_shade.cpp).
 * Game: none; the post pass of --psx.
 * In: none.
 * Out: none.
 * Side effects: snapshots the scene colour and queues a full-screen draw that replaces
 *   it with the scene at 240 lines (SKIES_PSX_LINES), point sampled, in dithered 15-bit
 *   colour (SKIES_PSX_DITHER=0 leaves the dither out). The caller skips offscreen passes.
 * Confirmed: prototype (docs/psx.md).
 */
extern "C" void skies_psx_scene(void) {
    aurora::gfx::ResolvedTargets snapshot;
    if (!aurora::gfx::resolve_pass({.color = true}, snapshot) || !snapshot.color) {
        return;
    }
    if (draw_type == aurora::gfx::InvalidDrawType) {
        draw_type = aurora::gfx::register_draw_type({.label = "skies psx", .draw = draw});
    }
    static const float lines = std::max(env_float("SKIES_PSX_LINES", 240.0f), 1.0f);
    static const float dither = env_float("SKIES_PSX_DITHER", 1.0f) != 0.0f ? 1.0f : 0.0f;
    const float cell = std::max(float(snapshot.height) / lines, 1.0f);
    const float params[4] = {float(snapshot.width), float(snapshot.height), cell, dither};
    Post post{
        .uniforms = aurora::gfx::push_uniform(reinterpret_cast<const uint8_t *>(params), sizeof(params)),
        .width = float(snapshot.width),
        .height = float(snapshot.height),
    };
    {
        std::lock_guard lock(slot_mutex);
        post.slot = next_slot++ % Slots;
        slot_views[post.slot] = snapshot.color;
    }
    aurora::gfx::push_custom_draw(draw_type, &post, sizeof(post));
}

/*
 * skies_psx_frame (port; called by GXCopyDisp's adapter, src/features/graphics/cel_shade.cpp).
 * Game: none; a frame ends.
 * In: none.
 * Out: none.
 * Side effects: with the geometry half on, tells aurora whether a battle runs
 *   (battle_running): in battle, draws with at most two TEV stages go
 *   unsnapped (aurora::gfx::PsxMode::simpleDrawsUnsnapped), which keeps a spell's stacked
 *   layers whole. Outside battle the same rule would catch most of the scenery.
 * Confirmed: Mac 2026-12-11, trial of the rule: Noxus's rings whole at frames 15900, 16650
 *   and 16950, the battle deck's wobble kept (0.03% of pixels changed); the world map and
 *   Crescent Isle lost most of theirs with it on, hence battle only (docs/psx.md).
 */
extern "C" void skies_psx_frame(void) {
    if (!geometry_mode.enabled || !geometry_mode.snap) {
        return;
    }
    const bool battle = battle_running() != 0;
    if (battle != geometry_mode.simpleDrawsUnsnapped) {
        geometry_mode.simpleDrawsUnsnapped = battle;
        aurora::gfx::set_psx_mode(geometry_mode);
    }
}
