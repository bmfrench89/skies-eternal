/*
 * Cutscene bars (--cutscene-bars, docs/widescreen.md "Sets that end at the old edges"):
 * the draw that blacks out the sides of a wide frame down to the centred 4:3 area, for the
 * shots skies_widescreen_bars_wanted (widescreen.c) picks.
 *
 * It runs from GXCopyDisp's adapter (cel_shade.cpp), after the post passes, as the last
 * draw before the frame is copied for display: everything the game drew at the sides,
 * 3D and 2D, is covered, and captures (src/devtools/capture.cpp) and screenshots, which
 * read the frame's colour target, have the bars too. Only the scene colour is written;
 * depth and the other attachments are left as they are.
 */

#include <aurora/gfx.h>
#include <aurora/gfx.hpp>

#include <dolphin/gx/GXAurora.h>

#include <cstring>
#include <vector>

extern "C" {
#include "platform.h"
}

#define MODULE "skies::widescreen"

namespace {

/* The draw's payload: the two side bands, in the target's pixels. */
struct Bars {
    uint32_t left_width;  /* the left band: 0 to left_width */
    uint32_t right_start; /* the right band: right_start to width */
    uint32_t width, height;
};

struct Pipeline {
    aurora::gfx::RenderTargetLayout layout;
    wgpu::RenderPipeline pipeline;
};

/* Render worker only. */
std::vector<Pipeline> pipelines;
wgpu::ShaderModule module;
aurora::gfx::DrawTypeId draw_type;

const char *const Shader = R"(
@vertex
fn vs(@builtin(vertex_index) index: u32) -> @builtin(position) vec4f {
    var corners = array<vec2f, 3>(vec2f(-1.0, -1.0), vec2f(3.0, -1.0), vec2f(-1.0, 3.0));
    return vec4f(corners[index], 0.0, 1.0);
}

@fragment
fn fs() -> @location(0) vec4f {
    return vec4f(0.0, 0.0, 0.0, 1.0);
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
        const wgpu::ShaderModuleDescriptor descriptor{.nextInChain = &source, .label = "skies cutscene bars"};
        module = device.CreateShaderModule(&descriptor);
    }
    const wgpu::PipelineLayoutDescriptor pipeline_layout_descriptor{.label = "skies cutscene bars"};
    const wgpu::PipelineLayout pipeline_layout = device.CreatePipelineLayout(&pipeline_layout_descriptor);

    /* The scene colour made black, its alpha kept; other attachments untouched. */
    static const wgpu::BlendState black_blend{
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
            targets[i].blend = &black_blend;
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
        .label = "skies cutscene bars",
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
    Bars bars;
    memcpy(&bars, payload, sizeof(bars));
    if (bars.left_width == 0 || bars.right_start >= bars.width) {
        return;
    }
    pass.SetPipeline(pipeline_for(ctx.device, ctx.layout));
    pass.SetViewport(0.0f, 0.0f, float(bars.width), float(bars.height), 0.0f, 1.0f);
    pass.SetScissorRect(0, 0, bars.left_width, bars.height);
    pass.Draw(3);
    pass.SetScissorRect(bars.right_start, 0, bars.width - bars.right_start, bars.height);
    pass.Draw(3);
}

} // namespace

/*
 * skies_widescreen_bars (port; called by GXCopyDisp's adapter, src/features/graphics/cel_shade.cpp).
 * Game: none; a frame ends.
 * In: none. Reads skies_widescreen_bars_wanted and aurora's render size.
 * Out: none.
 * Side effects: in a shot that wants them, queues a draw that blacks out the frame outside
 *   its centred 4:3 area (the scene colour only), after everything the frame drew.
 */
extern "C" void skies_widescreen_bars(void) {
    uint32_t width = 0;
    uint32_t height = 0;

    if (!skies_widescreen_bars_wanted()) {
        return;
    }
    AuroraGetRenderSize(&width, &height);
    const uint32_t inner = (height * 4 + 1) / 3;
    if (width == 0 || height == 0 || inner >= width) {
        return;
    }
    if (draw_type == aurora::gfx::InvalidDrawType) {
        draw_type = aurora::gfx::register_draw_type({.label = "skies cutscene bars", .draw = draw});
    }
    const Bars bars{
        .left_width = (width - inner) / 2,
        .right_start = (width - inner) / 2 + inner,
        .width = width,
        .height = height,
    };
    aurora::gfx::push_custom_draw(draw_type, &bars, sizeof(bars));
}
