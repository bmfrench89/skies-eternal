/*
 * The live battles prototype's debug overlay (--live-battles; docs/live-battles.md): a
 * panel in the ImGui overlay the cheats menu uses, with everyone's readiness, the
 * leader's command charge, the round's progress to its bell, what is acting and what is
 * queued, Spirit by where it came from, and the strike's damage scale. An enemy winding
 * up shows a banner with its move and its target, and, while the follow camera is on, a
 * line from it to the one it means to hit.
 *
 * It only reads what live_battle.c publishes (skies_live_battle_hud); it never touches
 * the game.
 */

#include <aurora/imgui.h>

#include <cmath>
#include <cstdio>

extern "C" {
#include "platform.h"
}

#include "live_battle.h"

namespace {

const ImU32 kParty = IM_COL32(110, 190, 255, 255);
const ImU32 kEnemy = IM_COL32(255, 140, 110, 255);
const ImU32 kFull = IM_COL32(255, 230, 120, 255);
const ImU32 kTrack = IM_COL32(255, 255, 255, 40);
const ImU32 kWindup = IM_COL32(255, 80, 60, 230);

void bar(float fraction, ImU32 colour, float width) {
    ImDrawList *draw = ImGui::GetWindowDrawList();
    ImVec2 at = ImGui::GetCursorScreenPos();
    float height = ImGui::GetTextLineHeight() * 0.6f;
    float top = at.y + ImGui::GetTextLineHeight() * 0.2f;

    if (fraction < 0.0f) {
        fraction = 0.0f;
    }
    if (fraction > 1.0f) {
        fraction = 1.0f;
    }
    draw->AddRectFilled(ImVec2(at.x, top), ImVec2(at.x + width, top + height), kTrack);
    draw->AddRectFilled(ImVec2(at.x, top), ImVec2(at.x + width * fraction, top + height), colour);
    ImGui::Dummy(ImVec2(width, ImGui::GetTextLineHeight()));
}

/* The overlay's guess at where a battle point is on screen: the follow camera's eye and
 * look-at, with the reach of the game's own picture, in the game picture's aspect, centred in the
 * window. Only for the debug line, so a near guess is enough. */
bool project(const LiveHud &hud, float x, float y, float z, ImVec2 *out) {
    const ImGuiIO &io = ImGui::GetIO();
    float f[3] = {hud.look[0] - hud.eye[0], hud.look[1] - hud.eye[1], hud.look[2] - hud.eye[2]};
    float length = std::sqrt(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]);

    if (length < 0.001f) {
        return false;
    }
    for (float &v : f) {
        v /= length;
    }
    /* right = forward x up, up' = right x forward */
    float r[3] = {-f[2], 0.0f, f[0]};
    float rl = std::sqrt(r[0] * r[0] + r[2] * r[2]);
    if (rl < 0.001f) {
        return false;
    }
    r[0] /= rl;
    r[2] /= rl;
    float u[3] = {r[1] * f[2] - r[2] * f[1], r[2] * f[0] - r[0] * f[2], r[0] * f[1] - r[1] * f[0]};
    float d[3] = {x - hud.eye[0], y - hud.eye[1], z - hud.eye[2]};
    float depth = d[0] * f[0] + d[1] * f[1] + d[2] * f[2];
    if (depth < 1.0f) {
        return false;
    }
    float sx = d[0] * r[0] + d[1] * r[1] + d[2] * r[2];
    float sy = d[0] * u[0] + d[1] * u[1] + d[2] * u[2];
    float picture_h = io.DisplaySize.y;
    float picture_w = picture_h * hud.aspect;
    if (picture_w > io.DisplaySize.x) {
        picture_w = io.DisplaySize.x;
        picture_h = picture_w / hud.aspect;
    }
    float nx = sx / (depth * hud.across);
    float ny = sy / (depth * hud.up);
    out->x = io.DisplaySize.x * 0.5f + nx * picture_w * 0.5f;
    out->y = io.DisplaySize.y * 0.5f - ny * picture_h * 0.5f;
    return true;
}

void windup_lines(const LiveHud &hud) {
    ImDrawList *draw = ImGui::GetForegroundDrawList();

    for (int slot = 0; slot < 12; slot++) {
        const LiveHudSlot &s = hud.slots[slot];
        if (!s.winding || s.target < 0 || s.target >= 12) {
            continue;
        }
        const LiveHudSlot &t = hud.slots[s.target];
        ImVec2 from;
        ImVec2 to;
        if (!s.has_position || !t.has_position || !project(hud, s.x, 10.0f, s.z, &from) ||
            !project(hud, t.x, 10.0f, t.z, &to)) {
            continue;
        }
        draw->AddLine(from, to, kWindup, 3.0f);
        draw->AddCircleFilled(to, 6.0f, kWindup);
        draw->AddText(ImVec2(from.x - 30.0f, from.y - 40.0f), kWindup, s.move != nullptr ? s.move : "");
    }
}

void banners(const LiveHud &hud) {
    const ImGuiIO &io = ImGui::GetIO();
    int shown = 0;

    for (int slot = 4; slot < 12; slot++) {
        const LiveHudSlot &s = hud.slots[slot];
        if (!s.winding) {
            continue;
        }
        char title[32];
        snprintf(title, sizeof(title), "LiveWindup%d", slot);
        /* Below the game's own action-name window, which is top centre too. */
        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.2f + 44.0f * shown), ImGuiCond_Always,
                                ImVec2(0.5f, 0.0f));
        ImGui::SetNextWindowBgAlpha(0.75f);
        ImGui::Begin(title, nullptr,
                     ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoDecoration |
                         ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings |
                         ImGuiWindowFlags_NoFocusOnAppearing);
        ImGui::SetWindowFontScale(1.3f);
        const char *target = s.target >= 0 && s.target < 12 ? hud.slots[s.target].name : "?";
        ImGui::TextColored(ImVec4(1.0f, 0.55f, 0.45f, 1.0f), "%s: %s  >  %s", s.name != nullptr ? s.name : "?",
                           s.move != nullptr && s.move[0] != '\0' ? s.move : "attack", target != nullptr ? target : "?");
        bar(s.windup, kWindup, 220.0f);
        ImGui::End();
        shown++;
    }
}

} // namespace

/*
 * skies_live_battle_draw (port; --live-battles, called by the VI present after the cheats
 * menu, src/host/vi.c).
 * Game: none.
 * In: skies_live_battle_hud.
 * Out: none.
 * Side effects: draws the live battle's debug panel, the wind-up banners and lines.
 * Confirmed: prototype, 2026-11-16 (docs/live-battles.md).
 */
extern "C" void skies_live_battle_draw(void) {
    const LiveHud &hud = *skies_live_battle_hud();
    if (!hud.active) {
        return;
    }
    const ImGuiIO &io = ImGui::GetIO();

    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x - 12.0f, 12.0f), ImGuiCond_Always, ImVec2(1.0f, 0.0f));
    ImGui::SetNextWindowBgAlpha(0.6f);
    ImGui::Begin("Live battle", nullptr,
                 ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoDecoration |
                     ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoFocusOnAppearing);
    ImGui::Text("round %d  bell", hud.bells + 1);
    ImGui::SameLine();
    bar(hud.round, kFull, 120.0f);
    for (int slot = 0; slot < 12; slot++) {
        const LiveHudSlot &s = hud.slots[slot];
        if (!s.present) {
            continue;
        }
        bool party = slot < 4;
        const char *mark = slot == hud.leader ? ">" : slot == hud.lock ? "*" : " ";
        ImGui::Text("%s %-12.12s %4d/%-4d", mark, s.name != nullptr ? s.name : "?", s.hp, s.hp_max);
        ImGui::SameLine();
        bar(s.readiness, s.charge || s.readiness >= 1.0f ? kFull : party ? kParty : kEnemy, 90.0f);
        if (s.queued || slot == hud.running_slot || s.winding || s.swinging) {
            static const char *const kSwing[] = {"", "swing", "recover", "walk"};
            ImGui::SameLine();
            ImGui::TextUnformatted(slot == hud.running_slot ? hud.running_what
                                   : s.winding                ? "winding"
                                   : s.queued                 ? "queued"
                                                              : kSwing[s.swinging & 3]);
        }
    }
    ImGui::Separator();
    ImGui::Text("phase %d  queue %d  %s", hud.phase, hud.queue_length, hud.ring_open ? "RING (slow)" : "");
    ImGui::Text("Spirit %d/%d: bell +%d, Focus +%d, other +%d, spent %d", hud.spirit, hud.spirit_limit,
                hud.spirit_bell, hud.spirit_focus, hud.spirit_other, hud.spirit_spent);
    ImGui::Text("strike = %.2f of a classic attack", hud.strike_scale);
    if (hud.guarding) {
        ImGui::TextColored(ImVec4(0.6f, 0.9f, 1.0f, 1.0f), "GUARD");
    }
    if (hud.frame < hud.timed_guard_until) {
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(1.0f, 0.9f, 0.4f, 1.0f), "TIMED GUARD: counter");
    }
    if (hud.message != nullptr && hud.frame < hud.message_until) {
        ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.5f, 1.0f), "%s", hud.message);
    }
    ImGui::End();

    banners(hud);
    if (hud.camera_active) {
        windup_lines(hud);
    }
}
