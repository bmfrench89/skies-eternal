/*
 * GameCube softening (--soften, docs/graphics-options.md). Off by default: the port shows
 * the picture as it was drawn.
 *
 * The console never did. The copy that takes a finished frame to the screen (GXCopyDisp)
 * blends each line with the ones above and below it, to calm an interlaced television's
 * flicker: the game's render mode gives GXSetCopyFilter the weights 8, 8, 10, 12, 10, 8, 8
 * (of 64), of which the first two fall on the line above, the middle three on the line
 * itself and the last two on the line below. So each line shown is a quarter of its
 * neighbours and half of itself. aurora leaves the filter out (its GXSetCopyFilter is
 * empty), and this pass puts it back.
 *
 * It runs on the finished picture, menus and text included, as the console's does, just
 * before the picture is captured or shown and before the port's own overlays. Above 480
 * lines three single lines would leave a double image, so the weights become the tent they
 * sample: 1 at the pixel, falling to 0 two console lines away. At 480 lines that is exactly
 * the console's quarter, half and quarter.
 */

#include <aurora/gfx.h>
#include <aurora/gfx.hpp>

#include <algorithm>
#include <cstring>
#include <mutex>
#include <vector>

extern "C" {
#include "platform.h"
void skies_gx_drain(void); /* src/sdk/gx_sync.cpp */
}

#define MODULE "skies::soften"

namespace {

bool enabled;

constexpr float ConsoleLines = 480.0f;

/* The draw's payload: the snapshot's slot and its uniforms. */
struct Soften {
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

const char *const Shader = R"(
struct Params {
    size: vec4f,  // target width, height, the tent's half width in pixels, unused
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
    let at = vec2i(pos.xy);
    let last = i32(p.size.y) - 1;
    let reach = i32(ceil(p.size.z)) - 1;
    var sum = vec3f(0.0);
    var weights = 0.0;
    for (var k = -reach; k <= reach; k++) {
        let weight = 1.0 - abs(f32(k)) / p.size.z;
        sum += weight * textureLoad(color_tex, vec2i(at.x, clamp(at.y + k, 0, last)), 0).rgb;
        weights += weight;
    }
    return vec4f(sum / weights, 1.0);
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
        const wgpu::ShaderModuleDescriptor descriptor{.nextInChain = &source, .label = "skies soften"};
        module = device.CreateShaderModule(&descriptor);

        const wgpu::BindGroupLayoutEntry entries[] = {
            {.binding = 0, .visibility = wgpu::ShaderStage::Fragment,
             .texture = {.sampleType = wgpu::TextureSampleType::UnfilterableFloat,
                         .viewDimension = wgpu::TextureViewDimension::e2D}},
            {.binding = 1, .visibility = wgpu::ShaderStage::Fragment,
             .buffer = {.type = wgpu::BufferBindingType::Uniform, .minBindingSize = 16}},
        };
        const wgpu::BindGroupLayoutDescriptor layout_descriptor{
            .label = "skies soften", .entryCount = 2, .entries = entries};
        bind_layout = device.CreateBindGroupLayout(&layout_descriptor);
    }

    const wgpu::PipelineLayoutDescriptor pipeline_layout_descriptor{
        .label = "skies soften", .bindGroupLayoutCount = 1, .bindGroupLayouts = &bind_layout};
    const wgpu::PipelineLayout pipeline_layout = device.CreatePipelineLayout(&pipeline_layout_descriptor);

    /* The picture's colour replaced, its alpha kept; other attachments untouched. */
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
        .label = "skies soften",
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
    Soften soften;
    memcpy(&soften, payload, sizeof(soften));
    wgpu::TextureView color;
    {
        std::lock_guard lock(slot_mutex);
        color = std::move(slot_views[soften.slot]);
        slot_views[soften.slot] = {};
    }
    if (!color) {
        return;
    }
    const wgpu::RenderPipeline &pipeline = pipeline_for(ctx.device, ctx.layout);
    const wgpu::BindGroupEntry entries[] = {
        {.binding = 0, .textureView = color},
        {.binding = 1, .buffer = ctx.uniformBuffer, .offset = soften.uniforms.offset, .size = 16},
    };
    const wgpu::BindGroupDescriptor descriptor{
        .label = "skies soften", .layout = bind_layout, .entryCount = 2, .entries = entries};
    const wgpu::BindGroup group = ctx.device.CreateBindGroup(&descriptor);
    pass.SetPipeline(pipeline);
    pass.SetBindGroup(0, group);
    pass.SetViewport(0.0f, 0.0f, soften.width, soften.height, 0.0f, 1.0f);
    pass.SetScissorRect(0, 0, uint32_t(soften.width), uint32_t(soften.height));
    pass.Draw(3);
}

} // namespace

/* --soften. */
extern "C" void skies_soften_enable(int on) {
    enabled = on != 0;
    if (on) {
        skies_log(SKIES_LOG_INFO, MODULE, "the GameCube's softening is on");
    }
}

/*
 * skies_soften_picture (port; --soften), once a picture about to be shown is drawn and before
 *   it is captured and overlaid: src/host/vi.c for a tick's frame and for --fps's pictures,
 *   src/features/photo/photo_mode.cpp for photo mode's.
 * Game: none; the vertical filter GXCopyDisp applies on the console (the top of this file).
 * In: none.
 * Out: none.
 * Side effects: with --soften, snapshots the picture's colour and queues a full-screen draw
 *   that replaces it with each line blended with its neighbours. Not called for a frame that
 *   is drawn only to be replayed (--fps): the snapshot would make aurora draw it.
 * Confirmed: Mac beside Dolphin with its copy filter on, 2026-12-23: menus, the shop and two
 *   saves at 640x480 and 2560x1920 (docs/graphics-options.md, "Evidence").
 */
extern "C" void skies_soften_picture(void) {
    if (!enabled) {
        return;
    }
    skies_gx_drain();
    aurora::gfx::ResolvedTargets snapshot;
    if (!aurora::gfx::resolve_pass({.color = true}, snapshot) || !snapshot.color) {
        return;
    }
    if (draw_type == aurora::gfx::InvalidDrawType) {
        draw_type = aurora::gfx::register_draw_type({.label = "skies soften", .draw = draw, .colorOnly = true});
    }
    const float half_width = 2.0f * std::max(float(snapshot.height) / ConsoleLines, 1.0f);
    const float params[4] = {float(snapshot.width), float(snapshot.height), half_width, 0.0f};
    Soften soften{
        .uniforms = aurora::gfx::push_uniform(reinterpret_cast<const uint8_t *>(params), sizeof(params)),
        .width = float(snapshot.width),
        .height = float(snapshot.height),
    };
    {
        std::lock_guard lock(slot_mutex);
        soften.slot = next_slot++ % Slots;
        slot_views[soften.slot] = snapshot.color;
    }
    aurora::gfx::push_custom_draw(draw_type, &soften, sizeof(soften));
}
