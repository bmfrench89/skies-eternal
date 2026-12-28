/*
 * look_pipelines: a look's own shaders, built before the look first draws (look_pipelines.hpp).
 */

#include "look_pipelines.hpp"

#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <deque>
#include <mutex>
#include <thread>

extern "C" {
#include "../../host/platform.h"
}

namespace {

constexpr const char *MODULE = "skies::looks";

struct Job {
    LookPipelines *look;
    wgpu::Device device;
    bool drawing;
    aurora::gfx::RenderTargetLayout layout; /* the drawing's */
};

/* All of it, and every look's state, under the mutex. */
std::mutex mutex;
std::condition_variable changed;
std::deque<Job> jobs;
std::thread builder;
bool stopping;

std::vector<LookPipelines *> &looks() {
    static std::vector<LookPipelines *> all; /* the looks are made before main, in any order */
    return all;
}

} // namespace

bool same_render_layout(const aurora::gfx::RenderTargetLayout &a, const aurora::gfx::RenderTargetLayout &b) {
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

/* The building thread. */
void build_looks() {
    std::unique_lock lock(mutex);
    while (true) {
        changed.wait(lock, [] { return stopping || !jobs.empty(); });
        if (stopping) {
            return;
        }
        const Job job = std::move(jobs.front());
        jobs.pop_front();
        lock.unlock();
        /* SKIES_LOOKS_LATE=<seconds>: each shader comes that much later, to see a look come in. */
        static const char *late = getenv("SKIES_LOOKS_LATE");
        if (late != nullptr) {
            std::this_thread::sleep_for(std::chrono::duration<double>(atof(late)));
        }
        const auto start = std::chrono::steady_clock::now();
        wgpu::RenderPipeline pipeline;
        if (job.drawing) {
            pipeline = job.look->make_drawing(job.device, job.layout);
        } else {
            job.look->make_shared(job.device);
        }
        const std::chrono::duration<double> took = std::chrono::steady_clock::now() - start;
        skies_log(SKIES_LOG_INFO, MODULE, "%s: %s built in %.2f s, by frame %u", job.look->name,
                  job.drawing ? "the draw's shader" : "the shaders before the draw", took.count(), skies_vi_frames());
        lock.lock();
        if (job.drawing) {
            job.look->find(job.layout)->pipeline = std::move(pipeline);
        } else {
            job.look->ready = true;
        }
        changed.notify_all();
    }
}

LookPipelines::LookPipelines(const char *name, int (*enabled)(void), Shared shared, Drawing drawing)
    : name(name), enabled(enabled), make_shared(shared), make_drawing(drawing) {
    looks().push_back(this);
}

LookPipelines::Built *LookPipelines::find(const aurora::gfx::RenderTargetLayout &layout) {
    for (Built &built : drawings) {
        if (same_render_layout(built.layout, layout)) {
            return &built;
        }
    }
    return nullptr;
}

/* Under the mutex. Queues what is missing for `layout`, or for none; whether anything was. */
bool LookPipelines::ask(const wgpu::Device &device, const aurora::gfx::RenderTargetLayout *layout) {
    bool queued = false;
    if (stopping) {
        return false;
    }
    if (!asked) {
        asked = queued = true;
        jobs.push_back({this, device, false, {}});
    }
    if (layout != nullptr && find(*layout) == nullptr) {
        queued = true;
        drawings.push_back({*layout, nullptr});
        jobs.push_back({this, device, true, *layout});
    }
    if (queued) {
        if (!builder.joinable()) {
            builder = std::thread(build_looks);
        }
        changed.notify_all();
    }
    return queued;
}

void LookPipelines::prepare() {
    if (!enabled()) {
        return;
    }
    const aurora::gfx::RenderTargetLayout layout = aurora::gfx::scene_render_target_layout();
    std::lock_guard lock(mutex);
    ask(aurora::gfx::device(), &layout);
}

bool LookPipelines::drawable() {
    const aurora::gfx::RenderTargetLayout layout = aurora::gfx::scene_render_target_layout();
    std::lock_guard lock(mutex);
    const Built *built = find(layout);
    return ready && built != nullptr && built->pipeline != nullptr;
}

bool LookPipelines::shared_ready(const wgpu::Device &device) {
    std::unique_lock lock(mutex);
    ask(device, nullptr);
    if (skies_fast()) {
        changed.wait(lock, [this] { return ready || stopping; });
    }
    return ready;
}

wgpu::RenderPipeline LookPipelines::drawing_for(const wgpu::Device &device,
                                                const aurora::gfx::RenderTargetLayout &layout) {
    std::unique_lock lock(mutex);
    if (ask(device, &layout)) {
        skies_log(SKIES_LOG_INFO, MODULE, "%s: drawn into a layout not asked for ahead (%u colours, %u samples)", name,
                  layout.colorAttachmentCount, layout.sampleCount);
    }
    if (skies_fast()) {
        changed.wait(lock, [&] { return stopping || find(layout)->pipeline != nullptr; });
    }
    const Built *built = find(layout);
    return built != nullptr ? built->pipeline : nullptr;
}

/*
 * skies_look_pipelines_prepare (port; called as each of the game's frames opens, src/host/vi.c).
 * In: none.
 * Out: none.
 * Side effects: for each look that is on, asks the building thread for the shaders the scene's render layout
 *   needs and that nobody asked for yet: at the first frame, when a look is switched on, and
 *   when the layout changes (cel shading's normals, MSAA). Then real clouds are turned on
 *   once theirs are built (skies_real_clouds_frame_begin).
 * Confirmed: Mac 2026-12-25, an empty shader cache: the opening's first 3D scene took 4.5 s with four
 *   looks on, and 0.18 s with their shaders built by frame 106 of 389 (docs/graphics-options.md).
 */
extern "C" void skies_look_pipelines_prepare(void) {
    for (LookPipelines *look : looks()) {
        look->prepare();
    }
    skies_real_clouds_frame_begin();
}

/*
 * skies_look_pipelines_stop (port; called before aurora shuts down, src/host/log.c).
 * In: none.
 * Out: none.
 * Side effects: forgets what waits to be built and waits for the one being built (the device
 *   must outlive it). No look is built after it.
 * Confirmed: Mac 2026-12-25: every measured run ended with status 0.
 */
extern "C" void skies_look_pipelines_stop(void) {
    {
        std::lock_guard lock(mutex);
        stopping = true;
        jobs.clear();
        changed.notify_all();
    }
    if (builder.joinable()) {
        builder.join();
    }
}
