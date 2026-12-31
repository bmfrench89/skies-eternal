/*
 * Frame capture for comparing the port's output with an emulator's.
 *
 * --capture <frame,...> saves the listed frames (counted as --frames counts them,
 * from 1) as PNG files, frame_<n>.png, in --capture-dir (default "captures"). At the
 * end of a listed frame the capture drains aurora's FIFO so its recording is current,
 * snapshots the frame's colour target (aurora::gfx::resolve_pass), and has the render
 * worker copy the snapshot into a buffer; once the frame is submitted the buffer is
 * mapped and written out. The session waits for outstanding captures before it ends.
 *
 * skies_capture_to saves the frame being drawn to a path of its own, compressed (photo
 * mode's pictures and F12, src/features/photo/photo_mode.cpp, docs/photo-mode.md).
 * skies_capture_screen saves what ImGui drew instead: aurora draws that on the window itself,
 * after the colour target, so the launcher (a launcher script's captures) isn't in the others.
 * SKIES_CAPTURE=words saves that beside each of --capture's pictures, see-through, as
 * frame_<n>_words.png, to lay over it (--battle-bar's words, say).
 */

#include <aurora/gfx.hpp>

#include <imgui.h>
#define IMGUI_IMPL_WEBGPU_BACKEND_DAWN
#include <backends/imgui_impl_wgpu.h>
#include <png.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <thread>
#include <vector>

extern "C" {
#include "../features/savestate/save_state.h"
#include "platform.h"
void skies_gx_drain(void); /* src/sdk/gx_sync.cpp */
}

#define MODULE "skies::capture"

namespace {

struct Capture {
    unsigned int frame;
    int picture; /* --fps: the tick's k-th picture (frame_<n>_<k>.png), or -1 */
    int loads = skies_state_loads; /* save states loaded by then, named too: _load<n> */
    std::string path; /* skies_capture_to: its own path, compressed; empty for --capture's */
    bool see_through = false; /* saved with its alpha */
    skies_capture_taker taker = nullptr; /* skies_capture_pixels: takes the pixels, and nothing is saved */
    wgpu::Texture texture;
    wgpu::Buffer buffer;
    wgpu::TextureFormat format;
    uint32_t width;
    uint32_t height;
    uint32_t row_stride;
    std::atomic_bool done{false};
};

std::vector<unsigned int> frames;
std::string directory = "captures";
std::vector<Capture *> captures;
aurora::gfx::EncoderTaskId task;

uint32_t crc_table[256];

uint32_t crc32(uint32_t crc, const uint8_t *data, size_t length) {
    if (crc_table[1] == 0) {
        for (uint32_t n = 0; n < 256; n++) {
            uint32_t c = n;
            for (int k = 0; k < 8; k++) {
                c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            }
            crc_table[n] = c;
        }
    }
    crc = ~crc;
    for (size_t i = 0; i < length; i++) {
        crc = crc_table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
    }
    return ~crc;
}

void put_be32(std::vector<uint8_t> &out, uint32_t value) {
    out.push_back(uint8_t(value >> 24));
    out.push_back(uint8_t(value >> 16));
    out.push_back(uint8_t(value >> 8));
    out.push_back(uint8_t(value));
}

void put_chunk(FILE *file, const char *type, const std::vector<uint8_t> &data) {
    std::vector<uint8_t> chunk;
    put_be32(chunk, uint32_t(data.size()));
    chunk.insert(chunk.end(), type, type + 4);
    chunk.insert(chunk.end(), data.begin(), data.end());
    put_be32(chunk, crc32(0, chunk.data() + 4, chunk.size() - 4));
    fwrite(chunk.data(), 1, chunk.size(), file);
}

/* An RGB PNG with stored (uncompressed) deflate blocks. */
bool write_png(const char *path, const uint8_t *rgb, uint32_t width, uint32_t height) {
    FILE *file = fopen(path, "wb");
    if (file == nullptr) {
        return false;
    }
    static const uint8_t signature[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    fwrite(signature, 1, sizeof(signature), file);

    std::vector<uint8_t> header;
    put_be32(header, width);
    put_be32(header, height);
    header.insert(header.end(), {8, 2, 0, 0, 0}); /* 8-bit RGB */
    put_chunk(file, "IHDR", header);

    std::vector<uint8_t> raw;
    raw.reserve(size_t(height) * (width * 3 + 1));
    for (uint32_t y = 0; y < height; y++) {
        raw.push_back(0);
        raw.insert(raw.end(), rgb + size_t(y) * width * 3, rgb + size_t(y + 1) * width * 3);
    }
    std::vector<uint8_t> zlib = {0x78, 0x01};
    uint32_t a = 1, b = 0;
    for (size_t offset = 0; offset < raw.size(); offset += 65535) {
        size_t length = std::min<size_t>(65535, raw.size() - offset);
        zlib.push_back(offset + length == raw.size() ? 1 : 0);
        zlib.push_back(uint8_t(length));
        zlib.push_back(uint8_t(length >> 8));
        zlib.push_back(uint8_t(~length));
        zlib.push_back(uint8_t(~length >> 8));
        zlib.insert(zlib.end(), raw.begin() + offset, raw.begin() + offset + length);
    }
    for (uint8_t byte : raw) {
        a = (a + byte) % 65521;
        b = (b + a) % 65521;
    }
    put_be32(zlib, (b << 16) | a);
    put_chunk(file, "IDAT", zlib);
    put_chunk(file, "IEND", {});
    return fclose(file) == 0;
}

void save(Capture *capture) {
    const auto *pixels = static_cast<const uint8_t *>(
        capture->buffer.GetConstMappedRange(0, size_t(capture->row_stride) * capture->height));
    const bool bgra = capture->format == wgpu::TextureFormat::BGRA8Unorm ||
                      capture->format == wgpu::TextureFormat::BGRA8UnormSrgb;
    const size_t channels = capture->see_through ? 4 : 3;
    std::vector<uint8_t> rgb(size_t(capture->width) * capture->height * channels);
    for (uint32_t y = 0; y < capture->height; y++) {
        const uint8_t *row = pixels + size_t(y) * capture->row_stride;
        uint8_t *out = rgb.data() + size_t(y) * capture->width * channels;
        for (uint32_t x = 0; x < capture->width; x++) {
            out[x * channels + 0] = row[x * 4 + (bgra ? 2 : 0)];
            out[x * channels + 1] = row[x * 4 + 1];
            out[x * channels + 2] = row[x * 4 + (bgra ? 0 : 2)];
            if (capture->see_through) {
                out[x * channels + 3] = row[x * 4 + 3];
            }
        }
    }
    capture->buffer.Unmap();
    if (capture->taker != nullptr) {
        capture->taker(rgb.data(), capture->width, capture->height);
        capture->buffer = nullptr;
        capture->texture = nullptr;
        return;
    }
    if (!capture->path.empty()) {
        /* A picture the player keeps: compressed (libpng, as the title logo reads PNGs). */
        png_image image;
        memset(&image, 0, sizeof(image));
        image.version = PNG_IMAGE_VERSION;
        image.width = capture->width;
        image.height = capture->height;
        image.format = capture->see_through ? PNG_FORMAT_RGBA : PNG_FORMAT_RGB;
#ifdef PNG_IMAGE_FLAG_FAST
        image.flags |= PNG_IMAGE_FLAG_FAST; /* F12 during play: a short write over a small file */
#endif
        if (png_image_write_to_file(&image, capture->path.c_str(), 0, rgb.data(), 0, nullptr) != 0) {
            skies_log(SKIES_LOG_INFO, MODULE, "saved %s (%ux%u)", capture->path.c_str(), capture->width,
                      capture->height);
        } else {
            skies_log(SKIES_LOG_ERROR, MODULE, "could not write %s: %s", capture->path.c_str(), image.message);
        }
        capture->buffer = nullptr;
        capture->texture = nullptr;
        return;
    }
    std::string path = directory + "/frame_" + std::to_string(capture->frame) +
                       (capture->picture >= 0 ? "_" + std::to_string(capture->picture) : std::string()) +
                       (capture->loads > 0 ? "_load" + std::to_string(capture->loads) : std::string()) + ".png";
    if (write_png(path.c_str(), rgb.data(), capture->width, capture->height)) {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s (%ux%u)", capture->frame, path.c_str(), capture->width,
                  capture->height);
    } else {
        skies_log(SKIES_LOG_ERROR, MODULE, "frame %u: could not write %s", capture->frame, path.c_str());
    }
}

void copy(const aurora::gfx::EncoderTaskContext &, const wgpu::CommandEncoder &cmd, const void *payload, size_t,
          void *) {
    Capture *capture = *static_cast<Capture *const *>(payload);
    const wgpu::TexelCopyTextureInfo source{.texture = capture->texture};
    const wgpu::TexelCopyBufferInfo destination{
        .layout = {.bytesPerRow = capture->row_stride, .rowsPerImage = capture->height},
        .buffer = capture->buffer,
    };
    const wgpu::Extent3D size{capture->width, capture->height, 1};
    cmd.CopyTextureToBuffer(&source, &destination, &size);
}

/* Its copy has been submitted: writes the picture out once the buffer can be read. */
void map(Capture *capture) {
    capture->buffer.MapAsync(wgpu::MapMode::Read, 0, wgpu::kWholeMapSize, wgpu::CallbackMode::AllowSpontaneous,
                             [capture](wgpu::MapAsyncStatus status, wgpu::StringView message) {
                                 if (status == wgpu::MapAsyncStatus::Success) {
                                     save(capture);
                                 } else {
                                     skies_log(SKIES_LOG_ERROR, MODULE, "frame %u: mapping failed: %.*s",
                                               capture->frame, int(message.length), message.data);
                                     if (capture->taker != nullptr) {
                                         capture->taker(nullptr, 0, 0);
                                     }
                                 }
                                 capture->done = true;
                             });
}

void submitted(const aurora::gfx::EncoderTaskCompletionContext &, const void *payload, size_t, void *) {
    map(*static_cast<Capture *const *>(payload));
}

bool readable(wgpu::TextureFormat format) {
    return format == wgpu::TextureFormat::BGRA8Unorm || format == wgpu::TextureFormat::BGRA8UnormSrgb ||
           format == wgpu::TextureFormat::RGBA8Unorm || format == wgpu::TextureFormat::RGBA8UnormSrgb;
}

/* The texture's size and format, and the buffer its pixels are copied to. */
void take(Capture *capture, wgpu::Texture texture, wgpu::TextureFormat format, uint32_t width, uint32_t height) {
    capture->texture = std::move(texture);
    capture->format = format;
    capture->width = width;
    capture->height = height;
    capture->row_stride = (width * 4 + 255) & ~255u;
    const wgpu::BufferDescriptor descriptor{
        .label = "skies capture",
        .usage = wgpu::BufferUsage::MapRead | wgpu::BufferUsage::CopyDst,
        .size = uint64_t(capture->row_stride) * height,
    };
    capture->buffer = aurora::gfx::device().CreateBuffer(&descriptor);
    captures.push_back(capture);
}

} // namespace

extern "C" int skies_capture_configure(const char *list, const char *dir) {
    const char *cursor = list;
    while (*cursor != '\0') {
        char *end;
        unsigned long frame = strtoul(cursor, &end, 10);
        if (end == cursor || frame == 0 || (*end != ',' && *end != '\0')) {
            skies_log(SKIES_LOG_ERROR, MODULE, "--capture: expected FRAME[,FRAME...] at \"%s\"", cursor);
            return 0;
        }
        frames.push_back(unsigned(frame));
        cursor = *end == ',' ? end + 1 : end;
    }
    if (dir != nullptr) {
        directory = dir;
    }
    std::error_code error;
    std::filesystem::create_directories(directory, error);
    if (error) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--capture-dir: could not create %s: %s", directory.c_str(),
                  error.message().c_str());
        return 0;
    }
    return 1;
}

/* --capture-dir's folder (default captures): photo mode's scripted shots go there too. */
extern "C" const char *skies_capture_directory(void) { return directory.c_str(); }

/* The pilot (pilot.c): capture `frame` as well, into --capture-dir (default captures/),
 * for a goal that failed. */
extern "C" void skies_capture_request(unsigned int frame) {
    std::error_code error;
    std::filesystem::create_directories(directory, error);
    frames.push_back(frame);
}

static void capture_frame(unsigned int frame, int picture);

/* Called at the end of each frame, before aurora_end_frame; `frame` counts from 1. */
extern "C" void skies_capture_frame(unsigned int frame) { capture_frame(frame, -1); }

/* --fps (src/host/vi.c): the k-th picture shown of tick `frame`, a replay of its GX
 * stream, saved as frame_<frame>_<k>.png when the tick is one --capture lists, to diff
 * against the tick's own frame_<frame>.png. */
extern "C" void skies_capture_picture(unsigned int frame, int picture) { capture_frame(frame, picture); }

static Capture *start_capture(unsigned int frame, int picture, const char *path);

/* Photo mode and F12: the frame being drawn, to `path` (its folder must exist). Returns 0,
 * having logged why, when the frame cannot be read. */
extern "C" int skies_capture_to(const char *path) { return start_capture(skies_vi_frames() + 1, -1, path) != nullptr; }

/* Save states: the frame being drawn, to `taker` once the GPU has copied it: RGB rows from the
 * top, or NULL when it could not be read. It is called on a thread of the renderer's. Returns 0,
 * with no call, when the frame cannot be read. */
extern "C" int skies_capture_pixels(skies_capture_taker taker) {
    Capture *capture = start_capture(skies_vi_frames() + 1, -1, nullptr);
    if (capture == nullptr) {
        return 0;
    }
    capture->taker = taker; /* before the frame ends, so before it can be called */
    return 1;
}

static void capture_frame(unsigned int frame, int picture) {
    /* SKIES_CAPTURE=pictures saves only --fps's pictures, not the tick's own frame, whose
     * readback would make aurora draw a hidden frame it otherwise skips (gx/replay.cpp). */
    static const bool pictures_only = [] {
        const char *env = getenv("SKIES_CAPTURE");
        return env != nullptr && strcmp(env, "pictures") == 0;
    }();
    if (pictures_only && picture < 0) {
        return;
    }
    bool wanted = false;
    for (unsigned int listed : frames) {
        wanted |= listed == frame;
    }
    if (!wanted) {
        return;
    }
    start_capture(frame, picture, nullptr);
}

static Capture *start_capture(unsigned int frame, int picture, const char *path) {
    if (task == aurora::gfx::InvalidEncoderTask) {
        task = aurora::gfx::register_encoder_task_type({
            .label = "skies capture",
            .callback = copy,
            .afterSubmit = submitted,
        });
    }

    skies_gx_drain();
    aurora::gfx::ResolvedTargets targets;
    if (!aurora::gfx::resolve_pass({.color = true}, targets) || !targets.colorTexture) {
        skies_log(SKIES_LOG_ERROR, MODULE, "frame %u: could not resolve the frame", frame);
        return nullptr;
    }
    if (!readable(targets.colorFormat)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "frame %u: unsupported colour format %d", frame,
                  int(targets.colorFormat));
        return nullptr;
    }

    auto *capture = new Capture;
    capture->frame = frame;
    capture->picture = picture;
    if (path != nullptr) {
        capture->path = path;
    }
    take(capture, targets.colorTexture, targets.colorFormat, targets.width, targets.height);
    aurora::gfx::push_encoder_task(task, &capture, sizeof(capture));
    return capture;
}

/*
 * skies_capture_screen (port).
 * Game: none.
 * In: path, where the PNG goes (its folder must exist). Between aurora_end_frame and the next
 *   aurora_begin_frame, on ImGui's thread.
 * Out: 1, or 0 with the reason logged.
 * Side effects: draws ImGui's last frame again, on black, into a texture the window's size, and
 *   saves that as skies_capture_to does. Waits for the render worker first: ImGui's renderer has
 *   one set of buffers, which the worker uses for the frame just ended.
 * Confirmed: this Mac, 2026-12-24: the launcher's captures, which skies_capture_to saved black.
 */
static int capture_screen(const char *path, bool see_through) {
    ImDrawData *drawn = ImGui::GetDrawData();
    const wgpu::Device device = aurora::gfx::device();
    const wgpu::TextureFormat format = aurora::gfx::color_format(); /* the window's, which ImGui draws in */
    if (drawn == nullptr || !device || !readable(format)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: the window can't be read", path);
        return 0;
    }
    const wgpu::Extent3D size{uint32_t(drawn->DisplaySize.x * drawn->FramebufferScale.x),
                              uint32_t(drawn->DisplaySize.y * drawn->FramebufferScale.y), 1};
    if (size.width == 0 || size.height == 0) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: the window has no size", path);
        return 0;
    }
    aurora::gfx::synchronize();

    const wgpu::TextureDescriptor descriptor{
        .label = "skies screen capture",
        .usage = wgpu::TextureUsage::RenderAttachment | wgpu::TextureUsage::CopySrc,
        .size = size,
        .format = format,
    };
    auto *capture = new Capture;
    capture->path = path;
    capture->see_through = see_through;
    take(capture, device.CreateTexture(&descriptor), format, size.width, size.height);

    const wgpu::CommandEncoder encoder = device.CreateCommandEncoder();
    const wgpu::RenderPassColorAttachment attachment{
        .view = capture->texture.CreateView(),
        .loadOp = wgpu::LoadOp::Clear,
        .storeOp = wgpu::StoreOp::Store,
    };
    const wgpu::RenderPassDescriptor pass_descriptor{.colorAttachmentCount = 1, .colorAttachments = &attachment};
    const wgpu::RenderPassEncoder pass = encoder.BeginRenderPass(&pass_descriptor);
    ImGui_ImplWGPU_RenderDrawData(drawn, pass.Get());
    pass.End();
    copy({}, encoder, &capture, sizeof(capture), nullptr);
    const wgpu::CommandBuffer commands = encoder.Finish();
    aurora::gfx::queue().Submit(1, &commands);
    map(capture);
    return 1;
}

extern "C" int skies_capture_screen(const char *path) { return capture_screen(path, false); }

/* SKIES_CAPTURE=words: once frame `frame` has ended, what ImGui drew over it, when --capture lists it.
 * Its colours are already multiplied by its alpha: picture * (1 - alpha) + words. */
extern "C" void skies_capture_words(unsigned int frame) {
    static const bool words = [] {
        const char *env = getenv("SKIES_CAPTURE");
        return env != nullptr && strcmp(env, "words") == 0;
    }();
    if (words && std::find(frames.begin(), frames.end(), frame) != frames.end()) {
        capture_screen((directory + "/frame_" + std::to_string(frame) + "_words.png").c_str(), true);
    }
}

/* Waits for outstanding captures (at most a few seconds). */
extern "C" void skies_capture_finish(void) {
    if (captures.empty()) {
        return;
    }
    aurora::gfx::synchronize();
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    for (;;) {
        bool pending = false;
        for (Capture *capture : captures) {
            pending |= !capture->done;
        }
        if (!pending || std::chrono::steady_clock::now() > deadline) {
            break;
        }
        aurora::gfx::device().Tick();
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}
