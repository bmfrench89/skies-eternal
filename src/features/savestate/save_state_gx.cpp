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

/* The EFB copies on their way from the GPU: asked for together before the game's memory is copied
 * (skies_state_renderer_begin) and waited for once, after it, so the GPU works meanwhile. */
struct Picture {
    aurora::gfx::TextureHandle texture;
    Copy copy{};
    uint32_t stride = 0;
    size_t buffer = 0;
    uint64_t offset = 0;
    const uint8_t *pixels = nullptr; /* once it is mapped */
};
struct Readback {
    bool begun = false;
    std::vector<Picture> pictures; /* as g_gxState.copyTextures has them */
    std::vector<uint64_t> sizes;   /* of the buffers */
    std::vector<wgpu::Buffer> buffers;
} readback;

/* One buffer holds as many as fit in this, for devices that allow no larger one than 256 MB. */
constexpr uint64_t kBufferMost = 128ull * 1024 * 1024;

/* Render worker only. */
void read_pictures() {
    wgpu::CommandEncoder encoder = aurora::webgpu::g_device.CreateCommandEncoder();
    for (const uint64_t size : readback.sizes) {
        const wgpu::BufferDescriptor descriptor{
            .label = "Save state readback",
            .usage = wgpu::BufferUsage::CopyDst | wgpu::BufferUsage::MapRead,
            .size = size,
        };
        readback.buffers.push_back(aurora::webgpu::g_device.CreateBuffer(&descriptor));
    }
    for (const Picture &picture : readback.pictures) {
        if (!picture.texture) {
            continue;
        }
        const wgpu::TexelCopyTextureInfo source{.texture = picture.texture->texture};
        const wgpu::TexelCopyBufferInfo destination{
            .layout = {.offset = picture.offset, .bytesPerRow = picture.stride, .rowsPerImage = picture.copy.height},
            .buffer = readback.buffers[picture.buffer],
        };
        const wgpu::Extent3D size{picture.copy.width, picture.copy.height, 1};
        encoder.CopyTextureToBuffer(&source, &destination, &size);
    }
    wgpu::CommandBuffer commands = encoder.Finish();
    aurora::webgpu::g_queue.Submit(1, &commands);
    std::vector<const uint8_t *> mapped;
    for (wgpu::Buffer &buffer : readback.buffers) {
        mapped.push_back(map_now(buffer) ? static_cast<const uint8_t *>(buffer.GetConstMappedRange()) : nullptr);
    }
    for (Picture &picture : readback.pictures) {
        if (picture.texture && mapped[picture.buffer] != nullptr) {
            picture.pixels = mapped[picture.buffer] + picture.offset;
        }
    }
}

} // namespace

extern "C" void skies_state_renderer_begin(void) {
    if (readback.begun) {
        return;
    }
    readback.begun = true;
    for (const auto &[dest, ref] : g_gxState.copyTextures) {
        Picture picture;
        picture.copy.dest = dest;
        if (ref.handle) {
            const auto &texture = *ref.handle;
            Copy &copy = picture.copy;
            copy.width = texture.size.width;
            copy.height = texture.size.height;
            copy.gx_format = texture.gxFormat;
            copy.revision = ref.revision;
            copy.bytes_per_pixel = pixel_bytes(texture.format);
            copy.converted = aurora::gfx::tex_copy_conv::needs_conversion(GXTexFmt(texture.gxFormat)) ? 1 : 0;
            picture.texture = ref.handle;
            picture.stride = (copy.width * copy.bytes_per_pixel + 255u) & ~255u;
            const uint64_t size = uint64_t(picture.stride) * copy.height;
            if (readback.sizes.empty() || readback.sizes.back() + size > kBufferMost) {
                readback.sizes.push_back(0);
            }
            picture.buffer = readback.sizes.size() - 1;
            picture.offset = readback.sizes.back();
            readback.sizes.back() += size;
        }
        readback.pictures.push_back(std::move(picture));
    }
    if (!readback.sizes.empty()) {
        aurora::gfx::render_worker::enqueue_work([] { read_pictures(); });
    }
}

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
    skies_state_renderer_begin(); /* nothing when it has begun */
    aurora::gfx::render_worker::synchronize();
    uint32_t count = uint32_t(readback.pictures.size());
    size_t bytes = 0;
    std::vector<uint8_t> packed;
    skies_state_local(state, "copy count", &count, sizeof(count));
    for (Picture &picture : readback.pictures) {
        Copy &copy = picture.copy;
        const size_t row = size_t(copy.width) * copy.bytes_per_pixel, size = row * copy.height;
        const uint8_t *pixels = picture.pixels;
        if (picture.texture && pixels == nullptr) {
            skies_state_fail(state, "a copied frame could not be read back from the GPU");
            break;
        }
        if (size != 0 && row != picture.stride) {
            packed.resize(size);
            for (uint32_t y = 0; y < copy.height; y++) {
                std::memcpy(packed.data() + y * row, pixels + size_t(y) * picture.stride, row);
            }
            pixels = packed.data();
        }
        bytes += size;
        skies_state_local(state, "copy", &copy, sizeof(copy));
        skies_state_local(state, "copy pixels", const_cast<uint8_t *>(pixels), size); /* only read: saving */
    }
    on_worker([] { readback = {}; });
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
