/*
 * look_pipelines: a look's own shaders, built before the look first draws (docs/graphics-options.md).
 *
 * Cel shading, bloom, god rays and real clouds draw with shaders of their own, which no list of the game's can
 * hold. Built at their first draw, on the render worker, they held up the first 3D scene of a first start for
 * 4 to 5 seconds. A look gives the two halves of that work here, and one thread builds them from the
 * game's first frame, or from the frame the look is switched on in.
 *
 * Until a look's are built it isn't drawn, and the game doesn't wait. Real clouds change how the game's own sky
 * is drawn too, so they ask drawable() as a frame opens. --fast waits for the shaders instead, so
 * that captures and replays don't depend on how long a build took.
 */
#pragma once

#include <vector>

#include <aurora/gfx.hpp>

class LookPipelines {
public:
    /* `shared` makes what every picture uses: shader modules, layouts and the pipelines of the passes before
     * the draw. `drawing` makes the draw's pipeline for a render layout, after `shared`. Both run on the
     * building thread and may only create modules, layouts and pipelines: what goes through the queue
     * (a texture's or a buffer's first content) is the render worker's. */
    using Shared = void (*)(const wgpu::Device &device);
    using Drawing = wgpu::RenderPipeline (*)(const wgpu::Device &device, const aurora::gfx::RenderTargetLayout &layout);

    LookPipelines(const char *name, int (*enabled)(void), Shared shared, Drawing drawing);

    /* Game thread, every frame: asks for what the scene's layout needs while the look is on. */
    void prepare();
    /* Game thread: whether all the scene's layout needs is built. */
    bool drawable();
    /* Render worker: whether what `shared` makes is there; asks for it when it isn't. */
    bool shared_ready(const wgpu::Device &device);
    /* Render worker: the draw's pipeline, null until it is built; asks for it when it isn't. */
    wgpu::RenderPipeline drawing_for(const wgpu::Device &device, const aurora::gfx::RenderTargetLayout &layout);

private:
    friend void build_looks();
    struct Built {
        aurora::gfx::RenderTargetLayout layout;
        wgpu::RenderPipeline pipeline; /* null while it waits */
    };
    bool ask(const wgpu::Device &device, const aurora::gfx::RenderTargetLayout *layout);
    Built *find(const aurora::gfx::RenderTargetLayout &layout);

    const char *name;
    int (*enabled)(void);
    Shared make_shared;
    Drawing make_drawing;
    bool asked = false, ready = false;
    std::vector<Built> drawings;
};

/* A picture with this layout can be drawn with a pipeline made for the other. */
bool same_render_layout(const aurora::gfx::RenderTargetLayout &a, const aurora::gfx::RenderTargetLayout &b);
