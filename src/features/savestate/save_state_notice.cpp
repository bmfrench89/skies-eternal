/*
 * Save states: the short notice in the top-right corner, "Saved" or "Loaded", as fast-forward's
 * (src/features/fastforward/fast_forward.cpp). Shown only when something asks for it
 * (save_state.c), so in a background window too: a film of a run without hands has it.
 */

#include <aurora/imgui.h>

#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <cfloat>
#include <string>

#include "save_state.h"

/* The launcher's font, or nullptr (src/launcher/c/host_layer.cpp). */
ImFont *skies_launcher_overlay_font(bool heading);

namespace {
std::string notice;
Uint64 notice_until;
} // namespace

extern "C" void skies_save_state_notice_for(const char *text, float seconds) {
    notice = text;
    notice_until = SDL_GetTicksNS() + Uint64(seconds * 1e9f);
}

extern "C" void skies_save_state_notice(const char *text) { skies_save_state_notice_for(text, 1.0f); }

extern "C" void skies_save_state_draw(void) {
    if (notice_until == 0) {
        return;
    }
    if (SDL_GetTicksNS() >= notice_until) {
        notice_until = 0;
        return;
    }
    /* Sized by the screen, as the screen of slots is, so that it can be read on a handheld. */
    const ImVec2 screen = ImGui::GetIO().DisplaySize;
    const float unit = std::min(screen.y / 720.0f, screen.x / 860.0f);
    ImFont *font = skies_launcher_overlay_font(false);
    if (font == nullptr) {
        font = ImGui::GetFont();
    }
    const float size = 22.0f * unit, margin = 14.0f * unit;
    const ImVec2 inside(12.0f * unit, 7.0f * unit);
    const ImVec2 text = font->CalcTextSizeA(size, FLT_MAX, 0.0f, notice.c_str());
    const ImVec2 to(screen.x - margin, margin + text.y + 2.0f * inside.y);
    const ImVec2 from(to.x - text.x - 2.0f * inside.x, margin);
    ImDrawList *list = ImGui::GetForegroundDrawList();
    list->AddRectFilled(from, to, IM_COL32(6, 12, 28, 170), 5.0f * unit);
    list->AddText(font, size, ImVec2(from.x + inside.x, from.y + inside.y), IM_COL32(255, 255, 255, 255),
                  notice.c_str());
}
