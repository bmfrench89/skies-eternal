/*
 * The game held under a page of the port's (hold.h): its frames and its picture.
 */

#include "hold.h"
#include "save_state.h"
#include "save_state_file.h"

#include <aurora/aurora.h>
#include <aurora/imgui.h>
#include <dolphin/pad.h>

#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <cstring>
#include <mutex>

extern "C" {
#include "../../host/platform.h"
#include "../controls/mouse.h"
}

namespace {

constexpr int kBackdropWidth = 960, kBackdropHeight = 720;

enum class Picture { None, Wanted, Reading, Ready, Failed };

struct {
    std::mutex lock;
    Picture stage = Picture::None;
    uint32_t width = 0, height = 0;
    std::vector<uint8_t> small;    /* RGB, SKIES_STATE_PICTURE_WIDTH by _HEIGHT */
    std::vector<uint8_t> backdrop; /* RGBA, kBackdropWidth by kBackdropHeight */
} picture;
ImTextureID backdrop;

/* The picture at another size, each pixel the mean of those it covers. */
void shrink(const uint8_t *rgb, uint32_t width, uint32_t height, uint8_t *out, uint32_t out_width, uint32_t out_height,
            uint32_t out_pixel) {
    for (uint32_t y = 0; y < out_height; y++) {
        const uint32_t top = uint32_t(uint64_t(y) * height / out_height);
        const uint32_t bottom = std::max(top + 1, uint32_t(uint64_t(y + 1) * height / out_height));
        for (uint32_t x = 0; x < out_width; x++, out += out_pixel) {
            const uint32_t left = uint32_t(uint64_t(x) * width / out_width);
            const uint32_t right = std::max(left + 1, uint32_t(uint64_t(x + 1) * width / out_width));
            uint32_t sum[3] = {};
            for (uint32_t row = top; row < bottom; row++) {
                const uint8_t *in = rgb + (size_t(row) * width + left) * 3;
                for (uint32_t column = left; column < right; column++, in += 3) {
                    sum[0] += in[0];
                    sum[1] += in[1];
                    sum[2] += in[2];
                }
            }
            const uint32_t count = (bottom - top) * (right - left);
            for (int i = 0; i < 3; i++) {
                out[i] = uint8_t(sum[i] / count);
            }
            if (out_pixel == 4) {
                out[3] = 255;
            }
        }
    }
}

/* On a thread of the renderer's, once the GPU has copied the picture. */
void take_picture(const unsigned char *rgb, unsigned int width, unsigned int height) {
    std::lock_guard guard(picture.lock);
    if (picture.stage != Picture::Reading) {
        return; /* given up on */
    }
    if (rgb == nullptr || width == 0 || height == 0) {
        picture.stage = Picture::Failed;
        return;
    }
    picture.small.resize(SKIES_STATE_PICTURE_BYTES);
    picture.backdrop.resize(size_t(kBackdropWidth) * kBackdropHeight * 4);
    shrink(rgb, width, height, picture.small.data(), SKIES_STATE_PICTURE_WIDTH, SKIES_STATE_PICTURE_HEIGHT, 3);
    shrink(rgb, width, height, picture.backdrop.data(), kBackdropWidth, kBackdropHeight, 4);
    picture.width = width;
    picture.height = height;
    picture.stage = Picture::Ready;
}

/* What ImGui is about to draw, as a number: the same for a page that looks the same. */
uint64_t drawn() {
    uint64_t hash = 0xCBF29CE484222325ull;
    const auto add = [&hash](const void *data, size_t size) {
        const auto *bytes = static_cast<const uint8_t *>(data);
        for (; size > 0; bytes += std::min(size, sizeof(uint64_t)), size -= std::min(size, sizeof(uint64_t))) {
            uint64_t word = 0;
            std::memcpy(&word, bytes, std::min(size, sizeof(word)));
            hash = (hash ^ word) * 0x9E3779B97F4A7C15ull;
            hash ^= hash >> 32;
        }
    };
    ImGui::Render(); /* aurora_end_frame's own call finds it done */
    const ImDrawData *data = ImGui::GetDrawData();
    add(&data->DisplaySize, sizeof(data->DisplaySize));
    for (const ImDrawList *list : data->CmdLists) {
        add(list->VtxBuffer.Data, size_t(list->VtxBuffer.Size) * sizeof(ImDrawVert));
        add(list->IdxBuffer.Data, size_t(list->IdxBuffer.Size) * sizeof(ImDrawIdx));
        for (const ImDrawCmd &command : list->CmdBuffer) {
            const ImTextureID texture = command.GetTexID();
            add(&command.ClipRect, sizeof(command.ClipRect));
            add(&texture, sizeof(texture));
            add(&command.ElemCount, sizeof(command.ElemCount));
        }
    }
    return hash;
}

/* Pictures shown after the last change. The first is not enough: a slot's new picture and a window's
 * new size come a frame after the press. */
constexpr int kShownAfterChange = 4;
/* And one now and then, should the window have lost its picture some way not foreseen here. */
constexpr Uint64 kShownAnyway = 1000000000ull;

} // namespace

void hold_picture_ask() {
    std::lock_guard guard(picture.lock);
    picture.stage = Picture::Wanted;
}

bool hold_picture_waiting() {
    std::lock_guard guard(picture.lock);
    return picture.stage == Picture::Wanted || picture.stage == Picture::Reading;
}

bool hold_picture_small(std::vector<uint8_t> &rgb, uint32_t &width, uint32_t &height) {
    std::lock_guard guard(picture.lock);
    if (picture.stage != Picture::Ready) {
        return false;
    }
    width = picture.width;
    height = picture.height;
    rgb = picture.small;
    return true;
}

void hold_picture_done() {
    std::lock_guard guard(picture.lock);
    picture.stage = Picture::None;
}

void hold_fit(ImVec2 &from, ImVec2 &to, float shape) {
    const float width = to.x - from.x, height = to.y - from.y;
    const float used_width = std::min(width, height * shape), used_height = std::min(height, width / shape);
    from = ImVec2(from.x + (width - used_width) * 0.5f, from.y + (height - used_height) * 0.5f);
    to = ImVec2(from.x + used_width, from.y + used_height);
}

void hold_picture_draw(ImDrawList *list, ImVec2 size, ImU32 shade) {
    list->AddRectFilled(ImVec2(0, 0), size, IM_COL32(0, 0, 0, 255));
    if (backdrop != 0) {
        ImVec2 a(0, 0), b = size;
        hold_fit(a, b, float(picture.width) / float(picture.height));
        list->AddImage(backdrop, a, b);
    }
    list->AddRectFilled(ImVec2(0, 0), size, shade);
}

void hold_game(const HoldPage &page) {
    uint32_t bindings = 0;
    const bool keyboard_pad = page.keyboard && PADGetKeyButtonBindings(0, &bindings) != nullptr;

    skies_mouse_hold(0); /* the page wants the pointer */
    skies_state_settle_renderer();
    skies_barrier_lift();
    skies_frame_rate_restart(); /* aurora keeps no stream of these frames */
    {
        std::lock_guard guard(picture.lock);
        if (picture.stage == Picture::Ready) {
            if (backdrop == 0) {
                backdrop = aurora_imgui_add_texture(kBackdropWidth, kBackdropHeight, picture.backdrop.data());
            } else {
                aurora_imgui_update_texture(backdrop, picture.backdrop.data());
            }
        }
    }
    if (keyboard_pad) {
        PADSetKeyboardActive(0, FALSE); /* its keys would press the pad's buttons too */
    }
    uint64_t last = 0;
    int same = 0;
    Uint64 shown = 0;
    for (bool open = true; open;) {
        const Uint64 begun = SDL_GetTicksNS();
        /* The frame open now shows the page; the one after it stays open for the game. */
        page.draw();
        if (page.touch_buttons) {
            skies_touch_draw();
        }
        /* A page that hasn't changed isn't shown again: its last picture stays on the screen. Under
         * Direct3D some of these pictures came out black when they followed fast on one another
         * (the development notes), and showing the same one again costs power for nothing. */
        const uint64_t now = drawn();
        same = now == last ? std::min(same + 1, kShownAfterChange) : 0;
        last = now;
        const bool show = same < kShownAfterChange || begun - shown >= kShownAnyway;
        if (show) {
            shown = begun;
        }
        aurora_end_frame_present(show);
        for (;;) {
            skies_crash_heartbeat();
            if (skies_vi_poll_events()) {
                page.feed();
                if (aurora_begin_frame()) {
                    break;
                }
            }
            SDL_Delay(10); /* minimized */
            shown = 0;     /* the window may come back empty */
        }
        skies_interrupt_poll(); /* the sound frames: the music plays on */
        open = page.step();
        if (open) {
            skies_vi_pace_held(begun); /* a present waits for the display only with V-Sync */
        }
    }
    if (keyboard_pad) {
        PADSetKeyboardActive(0, TRUE);
    }
    skies_mouse_forget_click(); /* the page's, not the game's */
}

void hold_resume() {
    skies_state_settle_renderer();
    skies_vi_restart_tick();
}

/* Before the frame about to be shown gets its overlays (src/host/vi.c). */
extern "C" void skies_hold_picture_point(void) {
    {
        std::lock_guard guard(picture.lock);
        if (picture.stage != Picture::Wanted) {
            return;
        }
        picture.stage = Picture::Reading;
    }
    if (!skies_capture_pixels(take_picture)) {
        take_picture(nullptr, 0, 0);
    }
}
