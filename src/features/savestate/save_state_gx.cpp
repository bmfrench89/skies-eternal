/*
 * Save states: the graphics state (prototype, the development notes).
 *
 * aurora decodes the game's GX commands into its own copy of the GPU's registers (g_gxState)
 * and keeps the SDK's shadow of them (__gx). Both are plain data but for the texture bindings,
 * which are made again, and the EFB copies: on the console GXCopyTex leaves a picture in the
 * game's memory (a menu's backdrop, the battle swirl's frame), and here it is a texture on the
 * GPU named by the address it was copied to. Those are read back from the GPU and saved, and
 * made again on loading. Everything else on the GPU is made from the game's memory when it is
 * next drawn.
 */

#include "../../../extern/aurora/lib/dolphin/gx/__gx.h"
#include "../../../extern/aurora/lib/gfx/render_worker.hpp"
#include "../../../extern/aurora/lib/gfx/tex_copy_conv.hpp"
#include "../../../extern/aurora/lib/gfx/texture.hpp"
#include "../../../extern/aurora/lib/gx/command_processor.hpp"
#include "../../../extern/aurora/lib/gx/fifo.hpp"
#include "../../../extern/aurora/lib/gx/gx.hpp"
#include "../../../extern/aurora/lib/gx/texture.hpp"
#include "../../../extern/aurora/lib/internal.hpp"
#include "../../../extern/aurora/lib/webgpu/gpu.hpp"

#include "save_state.h"
#include "save_state_gpu.hpp"

extern "C" {
#include "../../host/platform.h"
void skies_gx_drain(void); /* src/sdk/gx_sync.cpp */
}

#include <cstddef>
#include <cstring>
#include <vector>

#define MODULE "skies::state"

using aurora::gx::g_gxState;
using aurora::gx::GXState;

extern "C" void skies_state_settle_renderer(void) {
    skies_gx_drain();
    aurora::sync_game_thread();
    aurora::gfx::render_worker::synchronize();
}

namespace {

/* One EFB copy. */
struct Copy {
    const void *dest;
    uint32_t width;
    uint32_t height;
    uint32_t gx_format;
    uint32_t revision;
    uint32_t converted; /* new_conv_texture's, not new_render_texture's */
    uint32_t bytes_per_pixel;
};

uint32_t pixel_bytes(wgpu::TextureFormat format) {
    switch (format) {
    case wgpu::TextureFormat::R8Unorm:
        return 1;
    case wgpu::TextureFormat::RG8Unorm:
    case wgpu::TextureFormat::R16Sint:
        return 2;
    default:
        return 4; /* RGBA8, BGRA8, RGB10A2 */
    }
}

/* Runs `work` on the render worker, which owns the device's queue, and waits for it. */
template <typename Work> void on_worker(Work work) {
    aurora::gfx::render_worker::enqueue_work(work);
    aurora::gfx::render_worker::synchronize();
}

/* Waits until the buffer can be read. Render worker only. */
bool map_now(wgpu::Buffer &buffer) {
    int mapped = 0;
    buffer.MapAsync(wgpu::MapMode::Read, 0, wgpu::kWholeMapSize, wgpu::CallbackMode::AllowProcessEvents,
                    [&mapped](wgpu::MapAsyncStatus status, wgpu::StringView) {
                        mapped = status == wgpu::MapAsyncStatus::Success ? 1 : -1;
                    });
    while (mapped == 0) {
        aurora::webgpu::g_instance.ProcessEvents();
    }
    return mapped > 0;
}

/* The texture's pixels, rows packed. Render worker only. */
bool read_back(const aurora::gfx::TextureRef &texture, uint32_t pixel, std::vector<uint8_t> &out) {
    const uint32_t width = texture.size.width, height = texture.size.height;
    const uint32_t stride = (width * pixel + 255u) & ~255u;
    const wgpu::BufferDescriptor descriptor{
        .label = "Save state readback",
        .usage = wgpu::BufferUsage::CopyDst | wgpu::BufferUsage::MapRead,
        .size = uint64_t(stride) * height,
    };
    wgpu::Buffer buffer = aurora::webgpu::g_device.CreateBuffer(&descriptor);
    const wgpu::TexelCopyTextureInfo source{.texture = texture.texture};
    const wgpu::TexelCopyBufferInfo destination{
        .layout = {.bytesPerRow = stride, .rowsPerImage = height},
        .buffer = buffer,
    };
    const wgpu::Extent3D size{width, height, 1};
    wgpu::CommandEncoder encoder = aurora::webgpu::g_device.CreateCommandEncoder();
    encoder.CopyTextureToBuffer(&source, &destination, &size);
    wgpu::CommandBuffer commands = encoder.Finish();
    aurora::webgpu::g_queue.Submit(1, &commands);
    if (!map_now(buffer)) {
        return false;
    }
    const auto *pixels = static_cast<const uint8_t *>(buffer.GetConstMappedRange(0, uint64_t(stride) * height));
    out.resize(size_t(width) * pixel * height);
    for (uint32_t y = 0; y < height; y++) {
        std::memcpy(out.data() + size_t(y) * width * pixel, pixels + size_t(y) * stride, size_t(width) * pixel);
    }
    buffer.Unmap();
    return true;
}

} // namespace

void skies_state_read_buffer(const wgpu::Buffer &from, void *out, size_t size) {
    std::memset(out, 0, size);
    on_worker([&] {
        const wgpu::BufferDescriptor descriptor{
            .label = "Save state readback",
            .usage = wgpu::BufferUsage::CopyDst | wgpu::BufferUsage::MapRead,
            .size = size,
        };
        wgpu::Buffer buffer = aurora::webgpu::g_device.CreateBuffer(&descriptor);
        wgpu::CommandEncoder encoder = aurora::webgpu::g_device.CreateCommandEncoder();
        encoder.CopyBufferToBuffer(from, 0, buffer, 0, size);
        wgpu::CommandBuffer commands = encoder.Finish();
        aurora::webgpu::g_queue.Submit(1, &commands);
        if (map_now(buffer)) {
            std::memcpy(out, buffer.GetConstMappedRange(0, size), size);
            buffer.Unmap();
        }
    });
}

namespace {

void save_copies(SkiesState *state) {
    uint32_t count = uint32_t(g_gxState.copyTextures.size());
    size_t bytes = 0;
    skies_state_local(state, "copy count", &count, sizeof(count));
    for (const auto &[dest, ref] : g_gxState.copyTextures) {
        std::vector<uint8_t> pixels;
        Copy copy{};
        bool read = false;
        copy.dest = dest;
        if (ref.handle) {
            const auto &texture = *ref.handle;
            copy.width = texture.size.width;
            copy.height = texture.size.height;
            copy.gx_format = texture.gxFormat;
            copy.revision = ref.revision;
            copy.bytes_per_pixel = pixel_bytes(texture.format);
            copy.converted = aurora::gfx::tex_copy_conv::needs_conversion(GXTexFmt(texture.gxFormat)) ? 1 : 0;
            on_worker([&] { read = read_back(texture, copy.bytes_per_pixel, pixels); });
            if (!read) {
                skies_state_fail(state, "a copied frame could not be read back from the GPU");
                return;
            }
        }
        bytes += pixels.size();
        skies_state_local(state, "copy", &copy, sizeof(copy));
        skies_state_local(state, "copy pixels", pixels.data(), pixels.size());
    }
    skies_log(SKIES_LOG_INFO, MODULE, "%u copied frames, %zu bytes", count, bytes);
}

void load_copies(SkiesState *state) {
    uint32_t count = 0;
    skies_state_local(state, "copy count", &count, sizeof(count));
    aurora::gx::clear_copy_texture_cache();
    for (uint32_t i = 0; i < count; i++) {
        Copy copy{};
        skies_state_local(state, "copy", &copy, sizeof(copy));
        std::vector<uint8_t> pixels(size_t(copy.width) * copy.bytes_per_pixel * copy.height);
        skies_state_local(state, "copy pixels", pixels.data(), pixels.size());
        if (pixels.empty()) {
            continue;
        }
        GXState::CopyTextureRef ref{.handle = nullptr, .revision = copy.revision};
        on_worker([&] {
            ref.handle = copy.converted != 0
                             ? aurora::gfx::new_conv_texture(copy.width, copy.height, copy.gx_format, "Loaded copy")
                             : aurora::gfx::new_render_texture(copy.width, copy.height, copy.gx_format, "Loaded copy");
            const wgpu::TexelCopyTextureInfo destination{.texture = ref.handle->texture};
            const wgpu::TexelCopyBufferLayout layout{
                .bytesPerRow = copy.width * copy.bytes_per_pixel,
                .rowsPerImage = copy.height,
            };
            const wgpu::Extent3D size{copy.width, copy.height, 1};
            aurora::webgpu::g_queue.WriteTexture(&destination, pixels.data(), pixels.size(), &layout, &size);
        });
        g_gxState.copyTextures[skies_state_pointer(state, copy.dest)] = ref;
    }
}

} // namespace

extern "C" void skies_state_renderer(SkiesState *state) {
    auto *bytes = reinterpret_cast<uint8_t *>(&g_gxState);
    const size_t before = offsetof(GXState, copyTextures);
    const size_t after = offsetof(GXState, lastVtxSize);

    /* The textures aurora made for this process's objects are filed under their ids. */
    uint32_t ids[2];
    GXGetNextObjIds(&ids[0], &ids[1]);
    skies_state_local(state, "object ids", ids, sizeof(ids));
    if (skies_state_loading(state)) {
        GXRaiseNextObjIds(ids[0], ids[1]);
        aurora::gx::clear_static_texture_cache();
    }
    skies_state_bytes(state, "GX shadow", __gx, sizeof(*__gx));
    skies_state_bytes(state, "GX state", bytes, before);
    skies_state_bytes(state, "GX registers", bytes + after, sizeof(GXState) - after);
    if (!skies_state_loading(state)) {
        save_copies(state);
        return;
    }
    for (auto &array : g_gxState.arrays) {
        array.cachedRange = {};
    }
    for (auto &texture : g_gxState.textures) {
        texture = {};
    }
    g_gxState.clearVtxSizeCache();
    g_gxState.dirty = aurora::gx::DirtyAll;
    load_copies(state);
    aurora::gx::fifo::clear_draw_cache();
    aurora::gx::texture::invalidate_bindings();
}
