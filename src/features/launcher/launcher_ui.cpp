/*
 * The launcher's screen (launcher_ui.h, docs/launcher.md). Everything is drawn with
 * ImGui's draw lists: the sky is gradients, the clouds and the cloud sea are circles, the
 * ship and the islands are polygons, so the screen needs no art beyond the Eternal logo
 * and two fonts (assets/launcher).
 */

#include "launcher_ui.h"

#include "../scenes/scenes.h"

#include <imgui_internal.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>
#include <string>

namespace skies::launcher {

namespace {

constexpr float kPi = 3.14159265f;

ImU32 rgba(int r, int g, int b, float a = 1.0f) { return IM_COL32(r, g, b, (int)(std::clamp(a, 0.0f, 1.0f) * 255)); }

ImU32 with_alpha(ImU32 colour, float a) {
  ImVec4 c = ImGui::ColorConvertU32ToFloat4(colour);
  c.w *= std::clamp(a, 0.0f, 1.0f);
  return ImGui::ColorConvertFloat4ToU32(c);
}

/* The six decks, each under a Moon's colour, then Controls under a ship's wheel, and Cutscenes
 * and What's new under compass stars. */
struct DeckLook {
  const char *name;
  const char *intro;
  ImU32 moon;
};

const DeckLook kDecks[kDeckCount] = {
    {"Disc & Setup", "Everything the voyage can't start without.", rgba(222, 226, 236)},
    {"Graphics",
     "How the skies look. With all of these off, the game draws as the GameCube did.", rgba(86, 170, 255)},
    {"Gameplay", "How the voyage plays.", rgba(255, 98, 88)},
    {"Sound", "What you hear on deck.", rgba(92, 214, 132)},
    {"Prototypes",
     "Features still being built. Here be sky whales: expect the odd bump, and tell the crew.",
     rgba(190, 136, 255)},
    {"Mods",
     "Mods live in the scripts folder's mods folder. Tick the ones to load; lower in the list wins.",
     rgba(255, 214, 72)},
    {"Controls",
     "Every key and controller button the game reads. Click one, then press the key or button you want.",
     rgba(214, 168, 112)},
    {"Cutscenes",
     "An early version: five of the story's scenes to watch again. Hold Start to leave one; your saves are left alone. "
     "Tell us on Discord what you think, and which scenes to add next.",
     rgba(130, 214, 226)},
    {"What's new", "What changed in this version, and where to hear of the next one.", rgba(255, 178, 112)},
};

const ImU32 kCream = rgba(255, 246, 224);
const ImU32 kDim = rgba(176, 198, 230);
const ImU32 kGold = rgba(242, 193, 78);
const ImU32 kPanel = rgba(13, 32, 64, 0.90f);
const ImU32 kGood = rgba(126, 226, 150);
const ImU32 kBad = rgba(255, 140, 120);

/* ---- The sky ---------------------------------------------------------------------- */

/* The launcher's size (set_ui_scale): every length below is given at 1, the size it
 * has in a 1280x720 window, and drawn at U(length). */
float g_ui = 1.0f;
inline float U(float length) { return length * g_ui; }
inline ImVec2 U(float x, float y) { return ImVec2(x * g_ui, y * g_ui); }

/* A cheap repeatable noise for placing things. */
float hash(int n) {
  unsigned int x = (unsigned int)n * 747796405u + 2891336453u;
  x = ((x >> ((x >> 28u) + 4u)) ^ x) * 277803737u;
  x = (x >> 22u) ^ x;
  return (float)(x & 0xFFFFFF) / (float)0xFFFFFF;
}

void puff(ImDrawList *dl, ImVec2 c, float scale, float alpha, int seed) {
  /* A cloud: a few overlapping circles, a soft blue underside first. */
  const int count = 6;
  for (int pass = 0; pass < 2; ++pass) {
    for (int i = 0; i < count; ++i) {
      float u = (float)i / (count - 1) - 0.5f;
      float r = scale * (22.0f + 18.0f * hash(seed * 31 + i)) * (1.0f - std::fabs(u) * 0.9f);
      ImVec2 p(c.x + u * scale * 120.0f, c.y - r * 0.35f + hash(seed * 17 + i) * scale * 6.0f);
      if (pass == 0) {
        dl->AddCircleFilled(ImVec2(p.x, p.y + r * 0.28f), r, rgba(170, 196, 232, alpha * 0.85f), 40);
      } else {
        dl->AddCircleFilled(p, r, rgba(255, 255, 255, alpha), 40);
      }
    }
  }
}

void island(ImDrawList *dl, ImVec2 c, float w, ImU32 rock, ImU32 grass, int seed) {
  /* A floating island: a grassy cap over a jagged rock that tapers to a point. */
  const int teeth = 7;
  ImVec2 points[teeth + 4];
  int n = 0;
  points[n++] = ImVec2(c.x - w * 0.5f, c.y);
  for (int i = 1; i <= teeth; ++i) {
    float u = (float)i / (teeth + 1);
    float depth = std::sin(u * kPi) * w * (0.45f + 0.25f * hash(seed + i));
    points[n++] = ImVec2(c.x - w * 0.5f + u * w + (hash(seed * 7 + i) - 0.5f) * w * 0.05f, c.y + depth);
  }
  points[n++] = ImVec2(c.x + w * 0.5f, c.y);
  dl->AddConcavePolyFilled(points, n, rock);
  dl->AddRectFilled(ImVec2(c.x - w * 0.52f, c.y - w * 0.06f), ImVec2(c.x + w * 0.52f, c.y + w * 0.03f), grass,
                    w * 0.05f);
  /* A tree or two. */
  for (int i = 0; i < 2; ++i) {
    float x = c.x + (hash(seed * 13 + i) - 0.5f) * w * 0.7f;
    float r = w * (0.06f + 0.04f * hash(seed * 3 + i));
    dl->AddCircleFilled(ImVec2(x, c.y - w * 0.06f - r * 0.8f), r, grass, 16);
  }
}

/* The ship, about 120 pixels long at scale 1, bow to the right. `spin` turns the
 * propeller, `flap` the pennant. The Android app icon is this ship at these coordinates
 * (tools/android/app_icon.py): change one, change the other. */
void ship(ImDrawList *dl, ImVec2 at, float scale, float tilt, float spin, float flap, float alpha) {
  auto P = [&](float x, float y) {
    float cs = std::cos(tilt), sn = std::sin(tilt);
    return ImVec2(at.x + (x * cs - y * sn) * scale, at.y + (x * sn + y * cs) * scale);
  };
  const ImU32 wood = rgba(122, 74, 42, alpha);
  const ImU32 dark = rgba(84, 52, 30, alpha);
  const ImU32 trim = rgba(236, 186, 74, alpha);
  const ImU32 sail = rgba(255, 246, 222, alpha);
  const ImU32 sail_shade = rgba(226, 214, 190, alpha);

  /* The wing under the hull, behind it. */
  ImVec2 wing[] = {P(-6, 8), P(-46, 26), P(-30, 28), P(18, 12)};
  dl->AddConvexPolyFilled(wing, 4, rgba(214, 160, 64, alpha * 0.9f));
  /* Masts. */
  dl->AddLine(P(2, 0), P(2, -50), dark, 3.0f * scale);
  dl->AddLine(P(-26, 0), P(-26, -30), dark, 2.5f * scale);
  /* Sails, bellied forward. */
  ImVec2 main_sail[] = {P(5, -48), P(34, -43), P(38, -24), P(33, -7), P(5, -5)};
  dl->AddConvexPolyFilled(main_sail, 5, sail);
  ImVec2 main_shade[] = {P(5, -48), P(14, -46), P(14, -6), P(5, -5)};
  dl->AddConvexPolyFilled(main_shade, 4, sail_shade);
  ImVec2 back_sail[] = {P(-24, -29), P(-6, -9), P(-24, -6)};
  dl->AddConvexPolyFilled(back_sail, 3, sail);
  /* The pennant. */
  ImVec2 pennant[] = {P(2, -50), P(18 + flap * 3.0f, -47 + flap), P(2, -44)};
  dl->AddConvexPolyFilled(pennant, 3, rgba(228, 72, 62, alpha));
  /* Hull. */
  ImVec2 hull[] = {P(-50, -2), P(46, -2), P(62, -7), P(48, 10), P(14, 18), P(-28, 15), P(-50, 6)};
  dl->AddConvexPolyFilled(hull, 7, wood);
  dl->AddLine(P(-48, 3), P(52, 3), trim, 2.0f * scale);
  ImVec2 cabin[] = {P(-46, -14), P(-28, -14), P(-28, -2), P(-46, -2)};
  dl->AddConvexPolyFilled(cabin, 4, rgba(156, 107, 66, alpha));
  dl->AddCircleFilled(P(-37, -8), 2.5f * scale, rgba(255, 220, 140, alpha), 10);
  /* Port holes. */
  for (int i = 0; i < 3; ++i) {
    dl->AddCircleFilled(P(-14 + i * 16, 8), 2.2f * scale, rgba(60, 38, 22, alpha), 10);
  }
  /* The propeller at the stern, seen edge-on as it turns. */
  float blade = 12.0f * std::cos(spin);
  dl->AddLine(P(-54, 4 - blade), P(-54, 4 + blade), rgba(120, 128, 140, alpha), 3.0f * scale);
  dl->AddCircleFilled(P(-54, 4), 2.5f * scale, rgba(90, 96, 108, alpha), 10);
}

/* A Moon Stone: a faceted gem with a glow that breathes while it is the current deck. */
void moon_stone(ImDrawList *dl, ImVec2 c, float r, ImU32 colour, float glow) {
  if (glow > 0.0f) {
    for (int i = 3; i >= 1; --i) {
      dl->AddCircleFilled(c, r * (1.0f + 0.55f * i), with_alpha(colour, glow * 0.10f), 32);
    }
  }
  ImVec2 gem[] = {ImVec2(c.x, c.y - r), ImVec2(c.x + r * 0.78f, c.y - r * 0.1f), ImVec2(c.x, c.y + r),
                  ImVec2(c.x - r * 0.78f, c.y - r * 0.1f)};
  dl->AddConvexPolyFilled(gem, 4, colour);
  ImVec2 facet[] = {ImVec2(c.x, c.y - r), ImVec2(c.x + r * 0.78f, c.y - r * 0.1f), ImVec2(c.x, c.y + r * 0.05f)};
  dl->AddConvexPolyFilled(facet, 3, rgba(255, 255, 255, 0.35f));
  dl->AddPolyline(gem, 4, rgba(255, 255, 255, 0.55f), ImDrawFlags_Closed, U(1.2f));
}

/* What's new's mark: a compass star, four long points and four short. */
void compass_star(ImDrawList *dl, ImVec2 c, float r, ImU32 colour, float glow) {
  if (glow > 0.0f) {
    for (int i = 3; i >= 1; --i) {
      dl->AddCircleFilled(c, r * (1.0f + 0.55f * i), with_alpha(colour, glow * 0.10f), 32);
    }
  }
  ImVec2 points[16];
  for (int k = 0; k < 16; ++k) {
    float angle = -kPi * 0.5f + (float)k * kPi / 8.0f;
    float radius = k % 4 == 0 ? r * 1.08f : (k % 2 == 0 ? r * 0.55f : r * 0.30f);
    points[k] = ImVec2(c.x + std::cos(angle) * radius, c.y + std::sin(angle) * radius);
  }
  dl->AddConcavePolyFilled(points, 16, colour);
  ImVec2 facet[] = {points[0], points[1], c, points[15]};
  dl->AddConcavePolyFilled(facet, 4, rgba(255, 255, 255, 0.35f));
  dl->AddPolyline(points, 16, rgba(255, 255, 255, 0.55f), ImDrawFlags_Closed, U(1.2f));
  dl->AddCircleFilled(c, r * 0.16f, rgba(255, 255, 255, 0.85f), 12);
}

/* Controls' mark: a ship's wheel, a rim and eight spokes with their handles. */
void ship_wheel(ImDrawList *dl, ImVec2 c, float r, ImU32 colour, float glow) {
  if (glow > 0.0f) {
    for (int i = 3; i >= 1; --i) {
      dl->AddCircleFilled(c, r * (1.0f + 0.55f * i), with_alpha(colour, glow * 0.10f), 32);
    }
  }
  for (int k = 0; k < 8; ++k) {
    float angle = (float)k * kPi / 4.0f;
    ImVec2 d(std::cos(angle), std::sin(angle));
    dl->AddLine(ImVec2(c.x + d.x * r * 0.2f, c.y + d.y * r * 0.2f), ImVec2(c.x + d.x * r * 1.02f, c.y + d.y * r * 1.02f),
                colour, r * 0.16f);
    dl->AddCircleFilled(ImVec2(c.x + d.x * r * 1.05f, c.y + d.y * r * 1.05f), r * 0.14f, colour, 10);
  }
  dl->AddCircle(c, r * 0.68f, colour, 32, r * 0.2f);
  dl->AddCircle(c, r * 0.68f, rgba(255, 255, 255, 0.35f), 32, U(1.0f));
  dl->AddCircleFilled(c, r * 0.26f, colour, 16);
  dl->AddCircleFilled(c, r * 0.11f, rgba(255, 255, 255, 0.8f), 12);
}

void deck_mark(ImDrawList *dl, int deck, ImVec2 c, float r, float glow) {
  if (deck == kControls) {
    ship_wheel(dl, c, r, kDecks[deck].moon, glow);
  } else if (deck == kCutscenes || deck == kNews) {
    compass_star(dl, c, r, kDecks[deck].moon, glow);
  } else {
    moon_stone(dl, c, r, kDecks[deck].moon, glow);
  }
}

void draw_sky(ImDrawList *dl, ImVec2 size, double t, float hurry) {
  const float W = size.x, H = size.y;
  const float horizon = H * 0.80f;
  const ImU32 top = rgba(38, 104, 206), mid = rgba(118, 178, 238), low = rgba(214, 234, 252),
              warm = rgba(252, 236, 210);
  dl->AddRectFilledMultiColor(ImVec2(0, 0), ImVec2(W, H * 0.45f), top, top, mid, mid);
  dl->AddRectFilledMultiColor(ImVec2(0, H * 0.45f), ImVec2(W, H * 0.70f), mid, mid, low, low);
  dl->AddRectFilledMultiColor(ImVec2(0, H * 0.70f), ImVec2(W, horizon), low, low, warm, warm);
  dl->AddRectFilled(ImVec2(0, horizon), ImVec2(W, H), rgba(220, 230, 248));

  /* The sun, high on the right, in a soft haze. */
  ImVec2 sun(W * 0.84f, H * 0.17f);
  for (int i = 14; i >= 1; --i) {
    dl->AddCircleFilled(sun, U(30.0f + i * 13.0f), rgba(255, 246, 214, 0.035f), 64);
  }
  dl->AddCircleFilled(sun, U(34), rgba(255, 250, 230, 0.6f), 48);
  dl->AddCircleFilled(sun, U(28), rgba(255, 252, 238), 48);

  /* Far islands, hazy, bobbing a little. */
  struct Far {
    float x, y, w;
    int seed;
  };
  const Far fars[] = {{0.10f, 0.60f, 120, 3}, {0.27f, 0.66f, 64, 9}, {0.70f, 0.63f, 90, 5}, {0.92f, 0.57f, 150, 11}};
  for (const Far &f : fars) {
    float bob = (float)std::sin(t * 0.35 + f.seed) * U(4.0f);
    island(dl, ImVec2(W * f.x, H * f.y + bob), U(f.w), rgba(128, 150, 196, 0.55f), rgba(126, 170, 160, 0.55f), f.seed);
  }

  /* Clouds drifting by, the near ones faster. */
  for (int i = 0; i < 9; ++i) {
    float depth = 0.45f + 0.55f * hash(i * 5 + 1);
    float speed = U(6.0f + 16.0f * depth) * (1.0f + hurry * 14.0f);
    float span = W + U(360.0f);
    float x = std::fmod((float)(hash(i * 3 + 2) * span + t * speed), span) - U(180.0f);
    float y = H * (0.08f + 0.55f * hash(i * 11 + 4));
    puff(dl, ImVec2(x, y), U(0.55f + 0.75f * depth), 0.55f + 0.4f * depth, i + 1);
  }

  /* A few gulls, flapping their way across. */
  for (int i = 0; i < 4; ++i) {
    float span = W + U(200.0f);
    float x = std::fmod((float)(hash(i * 19 + 7) * span + t * U(28.0f + 8.0f * i) * (1.0f + hurry * 6.0f)), span) -
              U(100.0f);
    float y = H * (0.06f + 0.18f * hash(i * 23 + 5)) + (float)std::sin(t * 0.7 + i * 2.0) * U(8.0f);
    float flap = (float)std::sin(t * (7.0 + i)) * 4.0f;
    float k = U(1.3f + 0.4f * hash(i * 29 + 3));
    ImVec2 wing[] = {ImVec2(x - 9.0f * k, y - flap * k), ImVec2(x - 3.0f * k, y - 1.0f * k), ImVec2(x, y + 1.5f * k),
                     ImVec2(x + 3.0f * k, y - 1.0f * k), ImVec2(x + 9.0f * k, y - flap * k)};
    dl->AddPolyline(wing, 5, rgba(52, 78, 128, 0.75f), 0, 1.8f * k);
  }

  /* The cloud sea at the horizon: a hazy back row, then a white front row rolling by. */
  for (int row = 0; row < 2; ++row) {
    float base = horizon + U(row == 0 ? -4.0f : 30.0f);
    float speed = U(row == 0 ? 5.0f : 9.0f) * (1.0f + hurry * 10.0f);
    float step = U(row == 0 ? 64.0f : 84.0f);
    float travelled = (float)(t * speed);
    int first = (int)std::floor(travelled / step);
    float shift = travelled - first * step;
    for (int i = -1; i * step < W + step * 2; ++i) {
      int id = i + first; /* each puff keeps its size as it rolls along */
      float r = U((row == 0 ? 44.0f : 58.0f) + 18.0f * hash(id * 13 + row * 101));
      float x = i * step - shift;
      float y = base + U(10.0f * hash(id * 7 + row) + (float)std::sin(t * 0.6 + id) * 2.0f);
      dl->AddCircleFilled(ImVec2(x, y), r, row == 0 ? rgba(214, 226, 248) : rgba(250, 252, 255), 48);
    }
  }
  dl->AddRectFilled(ImVec2(0, horizon + U(34.0f)), ImVec2(W, H), rgba(250, 252, 255));
}

/* The ship's place: it crosses the sky in about a minute, and on Set Sail it leaves. */
void draw_ship(ImDrawList *dl, ImVec2 size, double t, double sail_time) {
  const float W = size.x, H = size.y;
  float span = W + U(300.0f);
  float x = std::fmod((float)(t * U(22.0f) + W * 0.18), span) - U(150.0f);
  float y = H * 0.15f + (float)std::sin(t * 0.9) * U(6.0f);
  float tilt = (float)std::sin(t * 0.9 + 1.2) * 0.03f;
  float scale = 1.2f;
  if (sail_time >= 0.0) {
    float k = (float)(t - sail_time);
    x += k * k * U(900.0f);
    y -= k * k * U(160.0f);
    tilt -= std::min(k * 0.25f, 0.18f);
    scale += k * 0.6f;
  }
  scale = U(scale);
  /* A contrail behind the stern. */
  for (int i = 1; i <= 10; ++i) {
    float back = i * 13.0f * scale;
    float wobble = (float)std::sin(t * 2.0 + i) * 1.5f;
    dl->AddCircleFilled(ImVec2(x - 58.0f * scale - back, y + 4.0f + wobble + i * 0.6f), (3.0f + i * 0.9f) * scale,
                        rgba(255, 255, 255, 0.5f * (1.0f - i / 11.0f)), 20);
  }
  ship(dl, ImVec2(x, y), scale, tilt, (float)(t * 18.0), (float)std::sin(t * 7.0), 1.0f);
}

/* ---- Widgets ---------------------------------------------------------------------- */

bool toggle(const char *id, bool *value) {
  ImDrawList *dl = ImGui::GetWindowDrawList();
  ImVec2 p = ImGui::GetCursorScreenPos();
  const float w = U(54.0f), h = U(28.0f);
  /* EnableNav: ImGui leaves an invisible button out of the keyboard's and the controller's
   * reach unless asked. */
  bool pressed = ImGui::InvisibleButton(id, ImVec2(w, h), ImGuiButtonFlags_EnableNav);
  if (pressed) {
    *value = !*value;
  }
  ImGuiID gid = ImGui::GetItemID();
  float shown = ImGui::GetStateStorage()->GetFloat(gid, *value ? 1.0f : 0.0f);
  float target = *value ? 1.0f : 0.0f;
  shown += (target - shown) * std::min(1.0f, ImGui::GetIO().DeltaTime * 14.0f);
  ImGui::GetStateStorage()->SetFloat(gid, shown);
  bool hovered = ImGui::IsItemHovered();
  ImU32 off = rgba(58, 80, 116), on = kGold;
  ImVec4 a = ImGui::ColorConvertU32ToFloat4(off), b = ImGui::ColorConvertU32ToFloat4(on);
  ImVec4 c(a.x + (b.x - a.x) * shown, a.y + (b.y - a.y) * shown, a.z + (b.z - a.z) * shown, 1.0f);
  if (ImGui::GetCurrentContext()->CurrentItemFlags & ImGuiItemFlags_Disabled) {
    c.w = 0.4f;
  }
  dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), ImGui::ColorConvertFloat4ToU32(c), h * 0.5f);
  if (hovered) {
    dl->AddRect(p, ImVec2(p.x + w, p.y + h), rgba(255, 255, 255, 0.5f), h * 0.5f, 0, U(1.5f));
  }
  float knob = p.x + h * 0.5f + shown * (w - h);
  dl->AddCircleFilled(ImVec2(knob, p.y + h * 0.5f + U(1.0f)), h * 0.5f - U(3.0f), rgba(0, 0, 0, 0.25f), 24);
  dl->AddCircleFilled(ImVec2(knob, p.y + h * 0.5f), h * 0.5f - U(3.0f), rgba(255, 252, 244), 24);
  return pressed;
}

/* A row of buttons, one lit; a choice that can't be made (`met` false) is greyed. Returns
 * true when the choice changed. */
bool choices(const char *id, const std::vector<Choice> &list, const std::vector<bool> &met, std::string *value,
             ImU32 moon) {
  bool changed = false;
  ImGui::PushID(id);
  for (size_t i = 0; i < list.size(); ++i) {
    bool lit = *value == list[i].value;
    if (i > 0) {
      ImGui::SameLine(0.0f, U(6.0f));
    }
    ImGui::BeginDisabled(!met[i]);
    ImGui::PushStyleColor(ImGuiCol_Button, lit ? with_alpha(moon, 0.85f) : rgba(40, 62, 100));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, lit ? moon : rgba(58, 86, 132));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, moon);
    ImGui::PushStyleColor(ImGuiCol_Text, lit ? rgba(16, 28, 52) : kCream);
    if (ImGui::Button(list[i].label, U(0.0f, 30.0f)) && !lit) {
      *value = list[i].value;
      changed = true;
    }
    ImGui::PopStyleColor(4);
    ImGui::EndDisabled();
  }
  ImGui::PopID();
  return changed;
}

void tag(const char *text, ImU32 colour, const Fonts &fonts) {
  ImGui::PushFont(fonts.small);
  ImVec2 size = ImGui::CalcTextSize(text);
  ImVec2 p = ImGui::GetCursorScreenPos();
  p.y += U(3.0f);
  ImDrawList *dl = ImGui::GetWindowDrawList();
  dl->AddRectFilled(p, ImVec2(p.x + size.x + U(14.0f), p.y + size.y + U(4.0f)), with_alpha(colour, 0.22f), U(9.0f));
  dl->AddRect(p, ImVec2(p.x + size.x + U(14.0f), p.y + size.y + U(4.0f)), with_alpha(colour, 0.7f), U(9.0f));
  dl->AddText(ImVec2(p.x + U(7.0f), p.y + U(2.0f)), colour, text);
  ImGui::Dummy(ImVec2(size.x + U(14.0f), size.y + U(6.0f)));
  ImGui::PopFont();
}

std::string shorten(const std::string &path, float width) {
  if (ImGui::CalcTextSize(path.c_str()).x <= width) {
    return path;
  }
  std::string tail = path;
  while (tail.size() > 4 && ImGui::CalcTextSize(("..." + tail).c_str()).x > width) {
    tail.erase(0, 1);
  }
  return "..." + tail;
}

/* ---- Rows ------------------------------------------------------------------------- */

std::string value_label(const Option &option, const BaseArgs &base) {
  /* What the command line says, for a locked option. */
  for (const char *owner : option.owners) {
    if (base.has(owner)) {
      std::string v = base.value(owner);
      if (v.empty() || (v.size() > 1 && v[0] == '-' && v[1] == '-')) {
        return owner;
      }
      return std::string(owner) + " " + v;
    }
  }
  return {};
}

/* The value a locked option shows: what the command line's flags say, not the saved one. */
std::string shown_value(const Option &option, const State &state) {
  if (!locked(option, state.base)) {
    return effective(option, state.settings, state.base);
  }
  if (option.kind == Kind::Toggle) {
    return option.flag != nullptr && state.base.has(option.flag) ? "on" : "off";
  }
  if (option.kind == Kind::Choice) {
    /* A choice that is one flag and its value ("--fast-forward 4") lights only when the
     * command line gives the flag that value; the pass after it, by the flag alone, would
     * light the first choice naming the flag (2x) whatever the value. */
    for (const Choice &choice : option.choices) {
      std::string args = choice.args;
      size_t space = args.find(' ');
      if (space == std::string::npos || args.compare(space + 1, 2, "--") == 0 ||
          args.find(' ', space + 1) != std::string::npos) {
        continue;
      }
      std::string first = args.substr(0, space);
      if (state.base.has(first.c_str()) && state.base.value(first.c_str()) == args.substr(space + 1)) {
        return choice.value;
      }
    }
    for (const Choice &choice : option.choices) {
      std::string args = choice.args;
      std::string first = args.substr(0, args.find(' '));
      if (!first.empty() && std::find(state.base.args.begin(), state.base.args.end(), first) != state.base.args.end()) {
        return choice.value;
      }
    }
    return {}; /* a flag no choice stands for, such as --sparring-from: none lit */
  }
  for (const char *owner : option.owners) {
    if (state.base.has(owner)) {
      return state.base.value(owner);
    }
  }
  return {};
}

void row_text(const Option &option, const State &state, const Fonts &fonts, float width, bool show_prototype) {
  ImGui::PushFont(fonts.bold);
  ImGui::PushStyleColor(ImGuiCol_Text, kCream);
  ImGui::TextUnformatted(option.label);
  ImGui::PopStyleColor();
  ImGui::PopFont();
  if (show_prototype && option.prototype) {
    ImGui::SameLine(0.0f, U(10.0f));
    tag("prototype", rgba(206, 160, 255), fonts);
  }
  if (locked(option, state.base)) {
    ImGui::SameLine(0.0f, U(10.0f));
    tag(("set on the command line: " + value_label(option, state.base)).c_str(), rgba(255, 196, 110), fonts);
  }
  /* On Android, Fewer draws is urged, and Smooth motion without it warned of (advice). */
  bool warning = false;
  if (const char *word = advice(option, state.settings, state.base, &warning)) {
    ImGui::SameLine(0.0f, U(10.0f));
    tag(word, warning ? rgba(255, 128, 102) : kGold, fonts);
  }
  /* Greyed while an option it can't be used with is on (blocker): say which. */
  if (const Option *other = blocker(option, state.settings, state.base)) {
    ImGui::SameLine(0.0f, U(10.0f));
    tag((std::string("off while ") + other->label + " is on").c_str(), rgba(255, 196, 110), fonts);
  } else if (option.kind == Kind::Choice) {
    /* Or some of its choices, by name. */
    std::string greyed;
    const Option *by = nullptr;
    for (const Choice &choice : option.choices) {
      if (const Option *other = choice_blocker(option, choice, state.settings, state.base)) {
        greyed += (greyed.empty() ? "" : " and ") + std::string(choice.label);
        by = other;
      }
    }
    if (by != nullptr) {
      ImGui::SameLine(0.0f, U(10.0f));
      tag((greyed + " off while " + by->label + " is on").c_str(), rgba(255, 196, 110), fonts);
    }
  }
  ImGui::PushFont(fonts.body);
  ImGui::PushStyleColor(ImGuiCol_Text, kDim);
  ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
  ImGui::TextUnformatted(option.help);
  ImGui::PopTextWrapPos();
  ImGui::PopStyleColor();
  ImGui::PopFont();
}

/* A running import's bar, with Cancel beside it. */
void import_bar(Import what, const DiscImport &import, Host &host, const Fonts &fonts, float width, ImU32 moon) {
  ImGui::PushFont(fonts.body);
  const float cancel_w = ImGui::CalcTextSize("Cancel").x + ImGui::GetStyle().FramePadding.x * 2.0f;
  ImGui::PopFont();
  const float bar_w = std::max(U(80.0f), width - cancel_w - U(12.0f));
  const float bar_h = U(14.0f);
  ImVec2 p = ImGui::GetCursorScreenPos();
  p.y += U(8.0f);
  ImDrawList *dl = ImGui::GetWindowDrawList();
  const float fraction = import.total > 0 ? std::clamp((float)import.done / (float)import.total, 0.0f, 1.0f) : 0.0f;
  dl->AddRectFilled(p, ImVec2(p.x + bar_w, p.y + bar_h), rgba(40, 62, 100), bar_h * 0.5f);
  if (fraction > 0.0f) {
    dl->AddRectFilled(p, ImVec2(p.x + std::max(bar_h, bar_w * fraction), p.y + bar_h), with_alpha(moon, 0.9f),
                      bar_h * 0.5f);
  }
  /* A glint running along the filled part, so the bar shows life between songs. */
  const float glint = (float)std::fmod(ImGui::GetTime() * 0.6, 1.0) * std::max(bar_h, bar_w * fraction);
  dl->AddCircleFilled(ImVec2(p.x + glint, p.y + bar_h * 0.5f), bar_h * 0.35f, rgba(255, 255, 255, 0.35f), 16);
  ImGui::Dummy(ImVec2(bar_w, U(30.0f)));
  ImGui::SameLine(0.0f, U(12.0f));
  ImGui::PushFont(fonts.body);
  ImGui::PushStyleColor(ImGuiCol_Button, rgba(40, 62, 100));
  ImGui::PushStyleColor(ImGuiCol_ButtonHovered, rgba(58, 86, 132));
  if (ImGui::Button("Cancel", U(0.0f, 30.0f))) {
    host.cancel_import(what);
  }
  ImGui::PopStyleColor(2);
  ImGui::PopFont();
}

/* A Dreamcast import (dc_import.h), under its option's row: a button that makes the music or
 * the textures from the player's own Dreamcast discs, then a progress bar while it runs. */
void import_panel(Import what, Host &host, const Fonts &fonts, float width, ImU32 moon) {
  const bool textures = what == Import::Textures;
  const DiscImport import = host.import_state(what);
  ImGui::PushID(textures ? "texture_import" : "music_import");
  ImGui::Dummy(U(0.0f, 4.0f));
  ImGui::PushFont(fonts.small);
  if (import.phase == DiscImport::Phase::Running) {
    char line[160];
    if (textures && import.total > 0) {
      std::snprintf(line, sizeof line, "%s...", import.song.c_str());
    } else if (import.total > 0) {
      std::snprintf(line, sizeof line, "Recording the Dreamcast's music: %d of %d (%s)", import.done, import.total,
                    import.song.c_str());
    } else {
      std::snprintf(line, sizeof line, "Reading your Dreamcast discs...");
    }
    ImGui::PushStyleColor(ImGuiCol_Text, kCream);
    ImGui::TextUnformatted(line);
    ImGui::PopStyleColor();
    import_bar(what, import, host, fonts, width, moon);
    ImGui::PushStyleColor(ImGuiCol_Text, kDim);
    if (textures) {
      std::snprintf(line, sizeof line, "The launcher stays open while it works.");
    } else if (import.done >= 2 && import.seconds > 10.0 && import.done < import.total) {
      const double left = import.seconds / import.done * (import.total - import.done);
      if (left < 60.0) {
        std::snprintf(line, sizeof line, "Under a minute to go.");
      } else {
        std::snprintf(line, sizeof line, "About %d minute%s to go.", (int)(left / 60.0 + 0.5),
                      (int)(left / 60.0 + 0.5) == 1 ? "" : "s");
      }
    } else {
      std::snprintf(line, sizeof line, "The first songs take longest. The launcher stays open while it works.");
    }
    ImGui::TextUnformatted(line);
    ImGui::PopStyleColor();
    ImGui::PopFont();
    ImGui::PopID();
    return;
  }
  if (!import.message.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text, import.phase == DiscImport::Phase::Done     ? kGood
                                         : import.phase == DiscImport::Phase::Failed ? kBad
                                                                                     : kDim);
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
    ImGui::TextUnformatted(import.message.c_str());
    ImGui::PopTextWrapPos();
    ImGui::PopStyleColor();
  }
  if (!import.available) {
    ImGui::PushStyleColor(ImGuiCol_Text, kDim);
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
    ImGui::TextUnformatted(textures ? "This copy of the game has no importer beside it (dcaudio), so the textures "
                                      "can't be made here."
                                    : "This copy of the game has no importer beside it (dcaudio), so the music can't "
                                      "be made here.");
    ImGui::PopTextWrapPos();
    ImGui::PopStyleColor();
    ImGui::PopFont();
    ImGui::PopID();
    return;
  }
  ImGui::PushStyleColor(ImGuiCol_Text, kDim);
  ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
  if (!import.discs.empty()) {
    std::string names;
    for (const std::string &disc : import.discs) {
      size_t slash = disc.find_last_of("/\\");
      std::string name = slash == std::string::npos ? disc : disc.substr(slash + 1);
      /* A .gdi is often just "disc.gdi": its folder says which. */
      if (name.size() > 4 && name.find("arcadia") == std::string::npos && name.find("Arcadia") == std::string::npos &&
          slash != std::string::npos && slash > 0) {
        size_t up = disc.find_last_of("/\\", slash - 1);
        name = disc.substr(up == std::string::npos ? 0 : up + 1);
      }
      names += (names.empty() ? "" : ", ") + name;
    }
    ImGui::TextUnformatted(("Found your Dreamcast discs: " + names + ".").c_str());
  } else if (import.can_choose) {
    ImGui::TextUnformatted(textures
                               ? "Make them from your own Skies of Arcadia Dreamcast discs (.chd, or .gdi with its "
                                 "tracks) and the GameCube disc you play from. The textures stay on this machine."
                               : "Make it from your own Skies of Arcadia Dreamcast discs (.chd, or .gdi with its "
                                 "tracks): the Dreamcast's sound driver plays every song once, on every core, and the "
                                 "recordings stay on this machine.");
  } else {
    ImGui::TextUnformatted(import.hint.c_str());
  }
  ImGui::PopTextWrapPos();
  ImGui::PopStyleColor();
  ImGui::PopFont();
  ImGui::PushFont(fonts.body);
  ImGui::PushStyleColor(ImGuiCol_Button, rgba(40, 62, 100));
  ImGui::PushStyleColor(ImGuiCol_ButtonHovered, rgba(58, 86, 132));
  ImGui::PushStyleColor(ImGuiCol_ButtonActive, moon);
  bool any = false;
  if (!import.discs.empty()) {
    if (ImGui::Button(import.phase == DiscImport::Phase::Done ? "Import again"
                      : textures                              ? "Import the Dreamcast textures"
                                                              : "Import the Dreamcast music",
                      U(0.0f, 30.0f))) {
      host.start_import(what, false);
    }
    any = true;
  }
  if (import.can_choose) {
    if (any) {
      ImGui::SameLine(0.0f, U(8.0f));
    }
    if (ImGui::Button(import.discs.empty() ? "Import from my Dreamcast discs..." : "Other discs...",
                      U(0.0f, 30.0f))) {
      host.start_import(what, true);
    }
  }
  ImGui::PopStyleColor(3);
  ImGui::PopFont();
  ImGui::PopID();
}

/* Importing the European or Japanese disc (second_disc_import.h), under its row: offered while
 * the row holds a disc image, and gone once it holds the import, but for what it said. */
void second_disc_panel(Import what, Host &host, const Fonts &fonts, float width, ImU32 moon) {
  const DiscImport import = host.import_state(what);
  const bool european = what == Import::European;
  const bool running = import.phase == DiscImport::Phase::Running;
  if (!running && !import.available && import.message.empty()) {
    return;
  }
  ImGui::PushID("disc_import");
  ImGui::Dummy(U(0.0f, 4.0f));
  ImGui::PushFont(fonts.small);
  ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
  if (running) {
    ImGui::PushStyleColor(ImGuiCol_Text, kCream);
    ImGui::TextUnformatted(import.done < 500 ? "Copying what the game uses..." : "Checking the copy against the disc...");
    ImGui::PopStyleColor();
    import_bar(what, import, host, fonts, width, moon);
  } else {
    if (!import.message.empty()) {
      ImGui::PushStyleColor(ImGuiCol_Text, import.phase == DiscImport::Phase::Done     ? kGood
                                           : import.phase == DiscImport::Phase::Failed ? kBad
                                                                                       : kDim);
      ImGui::TextUnformatted(import.message.c_str());
      ImGui::PopStyleColor();
    }
    if (import.available) {
      ImGui::PushStyleColor(ImGuiCol_Text, kDim);
      ImGui::TextUnformatted(european ? "Short of space? The game uses only a small part of this disc. Import it once "
                                        "and the full image isn't needed to play."
                                      : "Short of space? The game uses only the voices and text of this disc. Import "
                                        "it once and the full image isn't needed to play.");
      ImGui::PopStyleColor();
    }
  }
  ImGui::PopTextWrapPos();
  ImGui::PopFont();
  if (!running && import.available) {
    ImGui::PushFont(fonts.body);
    ImGui::PushStyleColor(ImGuiCol_Button, rgba(40, 62, 100));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, rgba(58, 86, 132));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, moon);
    if (ImGui::Button("Import what the game needs", U(0.0f, 30.0f))) {
      host.start_import(what, false);
    }
    ImGui::PopStyleColor(3);
    ImGui::PopFont();
  }
  ImGui::PopID();
}

void option_row(const Option &option, State &state, Host &host, const Fonts &fonts, float width) {
  ImGui::PushID(option.id);
  bool is_locked = locked(option, state.base);
  bool needed = needs_met(option, state.settings, state.base);
  bool blocked = blocker(option, state.settings, state.base) != nullptr;
  const ImU32 moon = kDecks[option.deck].moon;
  ImGui::BeginDisabled(is_locked || !needed || blocked);
  float top = ImGui::GetCursorPosY();
  if (option.kind == Kind::Toggle) {
    row_text(option, state, fonts, width - U(80.0f), true);
    float bottom = ImGui::GetCursorPosY();
    ImGui::SetCursorPos(ImVec2(ImGui::GetCursorPosX() + width - U(56.0f), top + U(4.0f)));
    bool on = shown_value(option, state) == "on";
    if (toggle("##toggle", &on)) {
      state.settings.set(option.id, on ? "on" : "off");
    }
    ImGui::SetCursorPosY(std::max(bottom, ImGui::GetCursorPosY()));
  } else if (option.kind == Kind::Choice) {
    row_text(option, state, fonts, width, true);
    ImGui::Dummy(U(0.0f, 2.0f));
    std::string value = shown_value(option, state);
    std::vector<bool> met;
    for (const Choice &choice : option.choices) {
      met.push_back(choice_met(choice, state.settings, state.base) &&
                    choice_blocker(option, choice, state.settings, state.base) == nullptr);
    }
    ImGui::PushFont(fonts.body);
    if (choices("##choices", option.choices, met, &value, moon)) {
      state.settings.set(option.id, value);
    }
    ImGui::PopFont();
  } else {
    /* The disc is never optional. The font is: without one the game uses its built-in stand-in. */
    bool always = std::string(option.id) == "disc";
    row_text(option, state, fonts, always ? width : width - U(80.0f), true);
    float bottom = ImGui::GetCursorPosY();
    std::string path = shown_value(option, state);
    std::string use_id = std::string(option.id) + ".use";
    if (!always) {
      ImGui::SetCursorPos(ImVec2(ImGui::GetCursorPosX() + width - U(56.0f), top + U(4.0f)));
      bool use = !path.empty() && state.settings.get(use_id) != "off";
      bool before = use;
      ImGui::BeginDisabled(path.empty());
      if (toggle("##use", &use) && use != before) {
        state.settings.set(use_id, use ? "on" : "off");
      }
      ImGui::EndDisabled();
      ImGui::SetCursorPosY(std::max(bottom, ImGui::GetCursorPosY()));
    }
    ImGui::Dummy(U(0.0f, 2.0f));
    ImGui::PushFont(fonts.body);
    ImGui::PushStyleColor(ImGuiCol_Button, rgba(40, 62, 100));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, rgba(58, 86, 132));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, moon);
    if (ImGui::Button(option.kind == Kind::Folder ? "Choose folder..." : "Choose file...", U(0.0f, 30.0f))) {
      host.pick(option);
    }
    ImGui::PopStyleColor(3);
    ImGui::SameLine(0.0f, U(12.0f));
    float left = width - ImGui::GetCursorPosX() + ImGui::GetWindowContentRegionMin().x;
    ImGui::AlignTextToFramePadding();
    if (path.empty()) {
      ImGui::PushStyleColor(ImGuiCol_Text, always ? kBad : kDim);
      ImGui::TextUnformatted(always ? "Not chosen yet" : std::string(option.id) == "font" ? "Built in" : "None");
      ImGui::PopStyleColor();
    } else {
      ImGui::PushStyleColor(ImGuiCol_Text, kCream);
      ImGui::TextUnformatted(shorten(host.shown_path(path), std::max(U(80.0f), left - U(8.0f))).c_str());
      ImGui::PopStyleColor();
    }
    ImGui::PopFont();
    bool good = false;
    std::string status = host.status(option, state.settings, &good);
    if (!status.empty()) {
      ImGui::PushFont(fonts.small);
      ImGui::PushStyleColor(ImGuiCol_Text, good ? kGood : kBad);
      ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
      ImGui::TextUnformatted(status.c_str());
      ImGui::PopTextWrapPos();
      ImGui::PopStyleColor();
      ImGui::PopFont();
    }
    if (std::string hint = host.hint(option, state.settings); !hint.empty()) {
      ImGui::PushFont(fonts.small);
      ImGui::PushStyleColor(ImGuiCol_Text, kDim);
      ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
      ImGui::TextUnformatted(hint.c_str());
      ImGui::PopTextWrapPos();
      ImGui::PopStyleColor();
      ImGui::PopFont();
    }
    if (std::string(option.id) == "dreamcast_music") {
      import_panel(Import::Music, host, fonts, width, moon);
    } else if (std::string(option.id) == "dreamcast_textures") {
      import_panel(Import::Textures, host, fonts, width, moon);
    } else if (std::string(option.id) == "eu_disc") {
      second_disc_panel(Import::European, host, fonts, width, moon);
    } else if (std::string(option.id) == "jp_disc") {
      second_disc_panel(Import::Japanese, host, fonts, width, moon);
    }
  }
  ImGui::EndDisabled();
  ImGui::Dummy(U(0.0f, 6.0f));
  ImVec2 p = ImGui::GetCursorScreenPos();
  ImGui::GetWindowDrawList()->AddLine(p, ImVec2(p.x + width, p.y), rgba(255, 255, 255, 0.10f), U(1.0f));
  ImGui::Dummy(U(0.0f, 8.0f));
  ImGui::PopID();
}

void mods_section(State &state, Host &host, const Fonts &fonts, float width) {
  ImGui::PushFont(fonts.heading);
  ImGui::PushStyleColor(ImGuiCol_Text, kCream);
  ImGui::TextUnformatted("Installed mods");
  ImGui::PopStyleColor();
  ImGui::PopFont();
  ImGui::PushFont(fonts.body);
  const Option *scripts = find("scripts");
  bool scripts_on = scripts != nullptr && !locked(*scripts, state.base) ? state.settings.get(*scripts) == "on"
                                                                        : !state.base.has("--no-scripts");
  if (!scripts_on) {
    ImGui::PushStyleColor(ImGuiCol_Text, kDim);
    ImGui::TextWrapped("Enemy scripts are off, so the mods stay ashore.");
    ImGui::PopStyleColor();
  } else if (state.mods.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text, kDim);
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
    ImGui::TextUnformatted("No mods yet. A mod is a folder inside the mods folder; the game fills the scripts "
                           "folder from your disc the first time it sails.");
    ImGui::PopTextWrapPos();
    ImGui::PopStyleColor();
  } else {
    for (size_t i = 0; i < state.mods.size(); ++i) {
      ImGui::PushID((int)i);
      Mod &mod = state.mods[i];
      if (toggle("##mod", &mod.enabled)) {
        state.mods_changed = true;
      }
      ImGui::SameLine(0.0f, U(12.0f));
      const float text_x = ImGui::GetCursorPosX();
      ImGui::AlignTextToFramePadding();
      ImGui::PushStyleColor(ImGuiCol_Text, mod.enabled ? kCream : kDim);
      ImGui::TextUnformatted(mod.title.empty() ? mod.name.c_str() : mod.title.c_str());
      ImGui::PopStyleColor();
      const float row_end_y = ImGui::GetCursorPosY();
      ImGui::SameLine(width - U(74.0f));
      ImGui::BeginDisabled(i == 0);
      if (ImGui::ArrowButton("##up", ImGuiDir_Up)) {
        std::swap(state.mods[i], state.mods[i - 1]);
        state.mods_changed = true;
      }
      ImGui::EndDisabled();
      ImGui::SameLine(0.0f, U(6.0f));
      ImGui::BeginDisabled(i + 1 == state.mods.size());
      if (ImGui::ArrowButton("##down", ImGuiDir_Down)) {
        std::swap(state.mods[i], state.mods[i + 1]);
        state.mods_changed = true;
      }
      ImGui::EndDisabled();
      /* Who made it, and a button to the original's page (mod.txt's author: and link:,
       * which the bundled mods carry as their credit). */
      if (!mod.author.empty() || !mod.link.empty()) {
        ImGui::SetCursorPos(ImVec2(text_x, row_end_y));
        if (!mod.author.empty()) {
          ImGui::PushStyleColor(ImGuiCol_Text, kDim);
          ImGui::AlignTextToFramePadding();
          ImGui::TextUnformatted(("by " + mod.author).c_str());
          ImGui::PopStyleColor();
          if (!mod.link.empty()) {
            ImGui::SameLine(0.0f, U(8.0f));
          }
        }
        if (!mod.link.empty() && ImGui::SmallButton("Original page")) {
          host.open_url(mod.link);
        }
        if (ImGui::IsItemHovered() && !mod.link.empty()) {
          ImGui::SetTooltip("%s", mod.link.c_str());
        }
      }
      ImGui::PopID();
    }
  }
  ImGui::Dummy(U(0.0f, 4.0f));
  ImGui::PushStyleColor(ImGuiCol_Button, rgba(40, 62, 100));
  ImGui::PushStyleColor(ImGuiCol_ButtonHovered, rgba(58, 86, 132));
  if (ImGui::Button("Open the mods folder", U(0.0f, 30.0f))) {
    host.open_folder(state.scripts_folder + "/mods");
  }
  ImGui::PopStyleColor(2);
  ImGui::SameLine(0.0f, U(12.0f));
  ImGui::AlignTextToFramePadding();
  ImGui::PushFont(fonts.small);
  ImGui::PushStyleColor(ImGuiCol_Text, kDim);
  ImGui::TextUnformatted(shorten(state.scripts_folder + "/mods", width - U(150.0f)).c_str());
  ImGui::PopStyleColor();
  ImGui::PopFont();
  ImGui::PopFont();
  ImGui::Dummy(U(0.0f, 14.0f));
}

/* ---- Controls ------------------------------------------------------------------- */

/* A key's or a button's cell: its name on a button, or a gold "press" while it listens. */
bool binding_cell(const char *id, const std::string &name, bool listening, const char *ask, float w, double t,
                  ImU32 moon) {
  ImGui::PushID(id);
  const float pulse = 0.55f + 0.45f * (float)std::sin(t * 6.0);
  ImGui::PushStyleColor(ImGuiCol_Button, listening ? with_alpha(moon, 0.35f + 0.4f * pulse) : rgba(40, 62, 100));
  ImGui::PushStyleColor(ImGuiCol_ButtonHovered, listening ? with_alpha(moon, 0.8f) : rgba(58, 86, 132));
  ImGui::PushStyleColor(ImGuiCol_ButtonActive, moon);
  ImGui::PushStyleColor(ImGuiCol_Text, listening ? kCream : (name.empty() ? kDim : kCream));
  const std::string label = listening ? std::string(ask) : (name.empty() ? std::string("none") : name);
  bool pressed = ImGui::Button((label + "##cell").c_str(), ImVec2(w, U(30.0f)));
  ImGui::PopStyleColor(4);
  ImGui::PopID();
  return pressed;
}

void controls_section(State &state, Host &host, const Fonts &fonts, float width) {
  const ControlsView view = host.controls();
  const ImU32 moon = kDecks[kControls].moon;
  const double t = state.time;
  bool cell_clicked = false;

  /* The keyboard: its layouts, then the table of every control. */
  ImGui::PushFont(fonts.heading);
  ImGui::PushStyleColor(ImGuiCol_Text, kCream);
  ImGui::TextUnformatted("Keyboard layout");
  ImGui::PopStyleColor();
  ImGui::PopFont();
  ImGui::PushFont(fonts.body);
  ImGui::PushStyleColor(ImGuiCol_Text, kDim);
  ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
  ImGui::TextUnformatted("Dolphin's is the emulator's own (arrows move, X and Z confirm and cancel). WASD puts "
                         "the left hand on W, A, S and D, Space confirms and Escape cancels. Start from either and "
                         "change any key below; it all saves as you go.");
  ImGui::PopTextWrapPos();
  ImGui::PopStyleColor();
  ImGui::Dummy(U(0.0f, 2.0f));
  ImGui::PushID("layouts");
  for (int layout = 0; layout < SKIES_LAYOUT_COUNT; ++layout) {
    if (layout > 0) {
      ImGui::SameLine(0.0f, U(6.0f));
    }
    const bool lit = view.layout == layout;
    ImGui::PushID(layout);
    ImGui::PushStyleColor(ImGuiCol_Button, lit ? with_alpha(moon, 0.85f) : rgba(40, 62, 100));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, lit ? moon : rgba(58, 86, 132));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, moon);
    ImGui::PushStyleColor(ImGuiCol_Text, lit ? rgba(16, 28, 52) : kCream);
    if (ImGui::Button(layout_label(layout), U(0.0f, 30.0f)) && !lit) {
      host.use_layout(layout);
      cell_clicked = true;
    }
    ImGui::PopStyleColor(4);
    ImGui::PopID();
  }
  ImGui::PopID();
  if (view.layout < 0 && !view.rows.empty()) {
    ImGui::SameLine(0.0f, U(10.0f));
    tag("your own", moon, fonts);
  }
  ImGui::PopFont();
  ImGui::Dummy(U(0.0f, 8.0f));

  /* The table: the GameCube control and what it does, its key, its controller button. */
  const float gap = U(10.0f), name_w = U(64.0f);
  /* The keys and the buttons get narrower where a small window has no room beside the names. */
  const float narrower = std::min((width - name_w - 2.0f * gap) / U(320.0f), 1.0f);
  const float pad_w = U(170.0f) * narrower, key_w = U(150.0f) * narrower;
  const float pad_x = width - pad_w;
  const float key_x = pad_x - gap - key_w;
  const float what_x = name_w + gap;
  const bool show_what = key_x - gap - what_x >= U(90.0f);
  const float x0 = ImGui::GetCursorPosX();
  const char *group = "";
  ImGui::PushFont(fonts.body);
  for (int row = 0; row < (int)view.rows.size() && row < SKIES_CONTROL_COUNT; ++row) {
    const ControlLabel &label = control_label(row);
    const ControlRow &cells = view.rows[row];
    ImGui::PushID(row);
    if (std::string(label.group) != group) {
      group = label.group;
      ImGui::Dummy(U(0.0f, row == 0 ? 0.0f : 6.0f));
      ImGui::PushFont(fonts.bold);
      ImGui::PushStyleColor(ImGuiCol_Text, kGold);
      ImGui::SetCursorPosX(x0);
      ImGui::TextUnformatted(group);
      ImGui::PopStyleColor();
      ImGui::PopFont();
      if (row == 0) {
        ImGui::PushFont(fonts.small);
        ImGui::PushStyleColor(ImGuiCol_Text, kDim);
        ImGui::SameLine(x0 + key_x);
        ImGui::TextUnformatted("Keyboard");
        ImGui::SameLine(x0 + pad_x);
        ImGui::TextUnformatted("Controller");
        ImGui::PopStyleColor();
        ImGui::PopFont();
      }
    }
    ImGui::SetCursorPosX(x0);
    ImGui::AlignTextToFramePadding();
    ImGui::PushStyleColor(ImGuiCol_Text, kCream);
    ImGui::TextUnformatted(label.name);
    ImGui::PopStyleColor();
    if (show_what && label.what[0] != '\0') {
      ImGui::SameLine(x0 + what_x);
      ImGui::PushStyleColor(ImGuiCol_Text, kDim);
      ImGui::TextUnformatted(shorten(label.what, key_x - gap - what_x).c_str());
      ImGui::PopStyleColor();
    }
    ImGui::SameLine(x0 + key_x);
    const bool key_listening = view.listening == row && !view.listening_button;
    if (binding_cell("key", cells.key, key_listening, "Press a key", key_w, t, moon)) {
      cell_clicked = true;
      if (key_listening) {
        host.stop_listening();
      } else {
        host.listen(row, false);
      }
    }
    ImGui::SameLine(x0 + pad_x);
    if (cells.button_settable) {
      const bool pad_listening = view.listening == row && view.listening_button;
      if (binding_cell("pad", cells.button, pad_listening, "Press a button", pad_w, t, moon)) {
        cell_clicked = true;
        if (pad_listening) {
          host.stop_listening();
        } else {
          host.listen(row, true);
        }
      }
    } else {
      ImGui::AlignTextToFramePadding();
      ImGui::PushStyleColor(ImGuiCol_Text, kDim);
      ImGui::TextUnformatted(shorten(cells.button, pad_w).c_str());
      ImGui::PopStyleColor();
    }
    ImGui::PopID();
  }
  ImGui::PopFont();
  /* A click anywhere else stops a row listening. */
  if (view.listening >= 0 && !cell_clicked && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
    host.stop_listening();
  }
  ImGui::Dummy(U(0.0f, 12.0f));

  /* The controller. */
  ImGui::PushFont(fonts.heading);
  ImGui::PushStyleColor(ImGuiCol_Text, kCream);
  ImGui::TextUnformatted("Controller");
  ImGui::PopStyleColor();
  ImGui::PopFont();
  ImGui::PushFont(fonts.body);
  ImGui::PushStyleColor(ImGuiCol_Text, kDim);
  ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
  if (view.controller.empty()) {
    ImGui::TextUnformatted("No controller connected. Plug one in to change its buttons here; the game takes it "
                           "as a GameCube pad, by position, until you do.");
  } else {
    ImGui::TextUnformatted(("Controller 1 is " + view.controller +
                            ". Its buttons are matched to the GameCube pad's by position; the sticks and triggers "
                            "stay where they are.")
                               .c_str());
  }
  ImGui::PopTextWrapPos();
  ImGui::PopStyleColor();
  if (!view.controller.empty()) {
    ImGui::Dummy(U(0.0f, 2.0f));
    ImGui::PushStyleColor(ImGuiCol_Button, rgba(40, 62, 100));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, rgba(58, 86, 132));
    if (ImGui::Button("Put its buttons back", U(0.0f, 30.0f))) {
      host.reset_controller();
    }
    ImGui::PopStyleColor(2);
  }
  ImGui::PopFont();
  ImGui::Dummy(U(0.0f, 12.0f));

  /* The port's own keys, which no GameCube button has. */
  ImGui::PushFont(fonts.heading);
  ImGui::PushStyleColor(ImGuiCol_Text, kCream);
  ImGui::TextUnformatted("The port's own keys");
  ImGui::PopStyleColor();
  ImGui::PopFont();
  ImGui::PushFont(fonts.body);
  static const std::pair<const char *, const char *> own[] = {
      {"Tab", "Fast-forward while held (Gameplay: Fast-forward while held)"},
      {"Backtick (`)", "Battle speed on or off, in a battle (Gameplay: Battle speed)"},
      {"Backspace", "The dialogue log"},
      {"P", "Photo mode"},
      {"F12", "Save a screenshot"},
      {"F11", "Full screen or a window"},
  };
  for (const auto &[key, what] : own) {
    ImGui::SetCursorPosX(x0);
    ImGui::PushStyleColor(ImGuiCol_Text, kCream);
    ImGui::TextUnformatted(key);
    ImGui::PopStyleColor();
    ImGui::SameLine(x0 + U(130.0f));
    ImGui::PushStyleColor(ImGuiCol_Text, kDim);
    ImGui::PushTextWrapPos(x0 + width);
    ImGui::TextUnformatted(what);
    ImGui::PopTextWrapPos();
    ImGui::PopStyleColor();
  }
  ImGui::PushFont(fonts.small);
  ImGui::PushStyleColor(ImGuiCol_Text, kDim);
  ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
  ImGui::TextUnformatted("Tab, the backtick, Backspace and P step aside for a GameCube button you put on them "
                         "above. On a controller, the left shoulder fast-forwards, the right stick's click switches "
                         "battle speed and Back opens the log, unless you put a GameCube button there.");
  ImGui::PopTextWrapPos();
  ImGui::PopStyleColor();
  ImGui::PopFont();
  ImGui::PopFont();
}

/* ---- What's new ------------------------------------------------------------------ */

/* Release notes, drawn from their Markdown (release_notes.h). `from_heading` skips what
 * comes before the first version heading (CHANGELOG.md's own introduction). */
void notes(const std::string &markdown, const Fonts &fonts, float width, bool from_heading) {
  ImDrawList *dl = ImGui::GetWindowDrawList();
  bool started = !from_heading;
  NoteBlock::Kind last = NoteBlock::Kind::Gap;
  for (const NoteBlock &block : parse_notes(markdown)) {
    if (!started && block.kind != NoteBlock::Kind::Heading) {
      continue;
    }
    started = true;
    /* A heading keeps its lines close: no blank line's gap under it. */
    const bool under_heading = last == NoteBlock::Kind::Heading || last == NoteBlock::Kind::Subheading;
    last = block.kind;
    if (block.kind == NoteBlock::Kind::Gap && under_heading) {
      continue;
    }
    const float x0 = ImGui::GetCursorPosX();
    switch (block.kind) {
    case NoteBlock::Kind::Heading:
      ImGui::Dummy(U(0.0f, 4.0f));
      ImGui::PushFont(fonts.bold);
      ImGui::PushStyleColor(ImGuiCol_Text, kGold);
      ImGui::PushTextWrapPos(x0 + width);
      ImGui::TextUnformatted(block.text.c_str());
      ImGui::PopTextWrapPos();
      ImGui::PopStyleColor();
      ImGui::PopFont();
      ImGui::Dummy(U(0.0f, 2.0f));
      break;
    case NoteBlock::Kind::Subheading:
      ImGui::PushFont(fonts.bold);
      ImGui::PushTextWrapPos(x0 + width);
      ImGui::TextUnformatted(block.text.c_str());
      ImGui::PopTextWrapPos();
      ImGui::PopFont();
      break;
    case NoteBlock::Kind::Bullet: {
      ImGui::PushFont(fonts.body);
      const float indent = U(20.0f + 18.0f * (float)block.indent);
      ImVec2 p = ImGui::GetCursorScreenPos();
      ImVec2 c(p.x + indent - U(11.0f), p.y + ImGui::GetFontSize() * 0.55f);
      ImVec2 diamond[] = {ImVec2(c.x, c.y - U(3.5f)), ImVec2(c.x + U(3.5f), c.y), ImVec2(c.x, c.y + U(3.5f)),
                          ImVec2(c.x - U(3.5f), c.y)};
      dl->AddConvexPolyFilled(diamond, 4, block.indent > 0 ? with_alpha(kGold, 0.6f) : kGold);
      ImGui::SetCursorPosX(x0 + indent);
      ImGui::PushTextWrapPos(x0 + width);
      ImGui::TextUnformatted(block.text.c_str());
      ImGui::PopTextWrapPos();
      ImGui::PopFont();
      ImGui::Dummy(U(0.0f, 1.0f));
      break;
    }
    case NoteBlock::Kind::Paragraph:
      ImGui::PushFont(fonts.body);
      ImGui::PushStyleColor(ImGuiCol_Text, kDim);
      ImGui::PushTextWrapPos(x0 + width);
      ImGui::TextUnformatted(block.text.c_str());
      ImGui::PopTextWrapPos();
      ImGui::PopStyleColor();
      ImGui::PopFont();
      break;
    case NoteBlock::Kind::Gap:
      ImGui::Dummy(U(0.0f, 6.0f));
      break;
    }
  }
}

/* A dim line of the look's news. */
void news_line(const Fonts &fonts, float width, ImU32 colour, const std::string &text) {
  ImGui::PushFont(fonts.body);
  ImGui::PushStyleColor(ImGuiCol_Text, colour);
  ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
  ImGui::TextUnformatted(text.c_str());
  ImGui::PopTextWrapPos();
  ImGui::PopStyleColor();
  ImGui::PopFont();
}

/* The top of What's new: where new versions are announced. The launcher never goes online
 * itself (Endymion, 2026-12-13), so these open the website and the Discord in the browser. */
void news_links(Host &host, const Fonts &fonts, float width) {
  news_line(fonts, width, kDim,
            "New versions are announced on the website and the Discord, with their downloads. The launcher "
            "never goes online by itself.");
  ImGui::Dummy(U(0.0f, 2.0f));
  ImGui::PushFont(fonts.body);
  ImGui::PushStyleColor(ImGuiCol_Button, rgba(226, 152, 42));
  ImGui::PushStyleColor(ImGuiCol_ButtonHovered, rgba(255, 190, 80));
  ImGui::PushStyleColor(ImGuiCol_ButtonActive, rgba(255, 214, 120));
  ImGui::PushStyleColor(ImGuiCol_Border, rgba(255, 244, 200));
  ImGui::PushStyleColor(ImGuiCol_Text, rgba(60, 30, 4));
  if (ImGui::Button("skieseternal.com", U(0.0f, 34.0f))) {
    host.open_url(kWebsiteUrl);
  }
  ImGui::PopStyleColor(5);
  ImGui::PopFont();
  if (ImGui::IsItemHovered() && ImGui::BeginTooltip()) {
    ImGui::PushFont(fonts.small);
    ImGui::Text("Opens %s in your browser.", kWebsiteUrl);
    ImGui::PopFont();
    ImGui::EndTooltip();
  }
  ImGui::SameLine(0.0f, U(12.0f));
  ImGui::PushFont(fonts.body);
  ImGui::PushStyleColor(ImGuiCol_Button, rgba(88, 101, 242, 0.85f));
  ImGui::PushStyleColor(ImGuiCol_ButtonHovered, rgba(118, 130, 255, 0.95f));
  ImGui::PushStyleColor(ImGuiCol_ButtonActive, rgba(64, 78, 220));
  ImGui::PushStyleColor(ImGuiCol_Border, rgba(214, 220, 255, 0.7f));
  ImGui::PushStyleColor(ImGuiCol_Text, rgba(255, 255, 255));
  if (ImGui::Button("Discord", U(0.0f, 34.0f))) {
    host.open_url(kDiscordUrl);
  }
  ImGui::PopStyleColor(5);
  ImGui::PopFont();
  if (ImGui::IsItemHovered() && ImGui::BeginTooltip()) {
    ImGui::PushFont(fonts.small);
    ImGui::Text("Opens %s in your browser.", kDiscordUrl);
    ImGui::PopFont();
    ImGui::EndTooltip();
  }
  ImGui::Dummy(U(0.0f, 10.0f));
  ImVec2 p = ImGui::GetCursorScreenPos();
  ImGui::GetWindowDrawList()->AddLine(p, ImVec2(p.x + width, p.y), rgba(255, 255, 255, 0.10f), U(1.0f));
  ImGui::Dummy(U(0.0f, 10.0f));
}

/* The bottom of What's new: this version's notes and the ones before (CHANGELOG.md). */
void news_changelog(const State &state, const Fonts &fonts, float width) {
  ImGui::PushFont(fonts.heading);
  ImGui::PushStyleColor(ImGuiCol_Text, kCream);
  ImGui::TextUnformatted("In this version");
  ImGui::PopStyleColor();
  ImGui::PopFont();
  ImGui::PushFont(fonts.small);
  ImGui::PushStyleColor(ImGuiCol_Text, kDim);
  std::string line = "This build: " + (state.version.empty() ? std::string("unknown") : state.version);
  if (!state.version.empty() && !is_release(state.version)) {
    line += parse_version(state.version).valid ? " (a build after that release: its notes may run ahead)"
                                               : " (a build between releases)";
  }
  ImGui::TextUnformatted(line.c_str());
  ImGui::PopStyleColor();
  ImGui::PopFont();
  if (state.whats_new.empty()) {
    news_line(fonts, width, kDim, "No notes came with this build.");
  } else {
    notes(state.whats_new, fonts, width, true);
  }
}

void deck_header(int deck, const Fonts &fonts, float width, double t) {
  ImDrawList *dl = ImGui::GetWindowDrawList();
  ImVec2 p = ImGui::GetCursorScreenPos();
  /* The mark's glow reaches past the options' window, into the panel's margin; above it only
   * as far as the header still is, once it scrolls away. */
  const float top = ImGui::GetWindowPos().y;
  const float above = std::clamp(U(16.0f) - (top - p.y), 0.0f, U(16.0f));
  dl->PushClipRect(ImVec2(p.x - U(20.0f), top - above), ImVec2(p.x + width, p.y + U(52.0f)), false);
  deck_mark(dl, deck, ImVec2(p.x + U(13.0f), p.y + U(17.0f)), U(12.0f), 0.7f + 0.3f * (float)std::sin(t * 2.0));
  dl->PopClipRect();
  ImGui::SetCursorScreenPos(ImVec2(p.x + U(36.0f), p.y));
  ImGui::PushFont(fonts.heading);
  ImGui::PushStyleColor(ImGuiCol_Text, kCream);
  ImGui::TextUnformatted(kDecks[deck].name);
  ImGui::PopStyleColor();
  ImGui::PopFont();
  ImGui::PushFont(fonts.body);
  ImGui::PushStyleColor(ImGuiCol_Text, kDim);
  ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
  ImGui::TextUnformatted(kDecks[deck].intro);
  ImGui::PopTextWrapPos();
  ImGui::PopStyleColor();
  ImGui::PopFont();
  ImGui::Dummy(U(0.0f, 6.0f));
  ImVec2 q = ImGui::GetCursorScreenPos();
  dl->AddLine(ImVec2(p.x, q.y), ImVec2(p.x + width, q.y), with_alpha(kGold, 0.5f), U(1.5f));
  ImGui::Dummy(U(0.0f, 10.0f));
}

void course_plotted(State &state, Host &host, const Fonts &fonts, float width) {
  (void)host;
  ImGui::PushFont(fonts.heading);
  ImGui::PushStyleColor(ImGuiCol_Text, kCream);
  ImGui::TextUnformatted("Course plotted");
  ImGui::PopStyleColor();
  ImGui::PopFont();
  std::string line;
  for (const std::string &arg : state.base.args) {
    line += (arg.find(' ') != std::string::npos ? "\"" + arg + "\"" : arg) + " ";
  }
  for (const std::string &arg : settings_args(state.settings, state.base)) {
    line += (arg.find(' ') != std::string::npos ? "\"" + arg + "\"" : arg) + " ";
  }
  ImGui::PushFont(fonts.small);
  ImGui::PushStyleColor(ImGuiCol_Text, kDim);
  ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
  ImGui::TextUnformatted("The command line these settings sail with, for the log book:");
  ImGui::PushStyleColor(ImGuiCol_Text, kCream);
  ImGui::TextUnformatted(line.empty() ? "(nothing yet)" : line.c_str());
  ImGui::PopStyleColor();
  ImGui::PopTextWrapPos();
  ImGui::PopStyleColor();
  ImGui::PopFont();
}

/* Takes the focus to the next item, when it is on its way to the options. */
void enter_options(State &state) {
  if (state.entering_options) {
    ImGui::SetKeyboardFocusHere(0);
    state.entering_options = false;
  }
}

bool small_button(const char *label, const Fonts &fonts);

/* Cutscenes: a row a scene, in the story's order. One no save has reached keeps its name to
 * itself until the switch is on. */
void scenes_section(State &state, const Fonts &fonts, float width, bool ready) {
  bool all = state.settings.on(kShowAllScenes);
  if (toggle("##all_scenes", &all)) {
    state.settings.set(kShowAllScenes, all ? "on" : "off");
  }
  const float right = ImGui::GetCursorPosX() + width;
  ImGui::SameLine(0.0f, U(12.0f));
  ImGui::PushFont(fonts.body);
  ImGui::PushTextWrapPos(right);
  ImGui::TextUnformatted("Show scenes my saves haven't reached (spoilers)");
  ImGui::PopTextWrapPos();
  ImGui::PopFont();
  ImGui::Dummy(U(0.0f, 10.0f));
  for (int i = 0; i < skies_scene_count(); ++i) {
    const SkiesScene &scene = *skies_scene_at(i);
    const bool known = all || (i < (int)state.scenes_reached.size() && state.scenes_reached[i]);
    ImGui::PushID(i);
    const ImVec2 p = ImGui::GetCursorPos();
    ImGui::PushFont(fonts.heading);
    ImGui::PushStyleColor(ImGuiCol_Text, known ? kCream : kDim);
    ImGui::TextUnformatted(known ? scene.title : "Not reached yet");
    ImGui::PopStyleColor();
    ImGui::PopFont();
    ImGui::PushFont(fonts.body);
    ImGui::PushStyleColor(ImGuiCol_Text, kDim);
    ImGui::PushTextWrapPos(p.x + width - U(110.0f));
    ImGui::TextUnformatted(known ? scene.about : "It opens once a save of yours has seen it.");
    ImGui::PopTextWrapPos();
    ImGui::PopStyleColor();
    ImGui::PopFont();
    const float end = ImGui::GetCursorPosY();
    if (known) {
      ImGui::SetCursorPos(ImVec2(p.x + width - U(90.0f), p.y + U(4.0f)));
      ImGui::BeginDisabled(!ready || state.sail_time >= 0.0);
      if (small_button("Watch", fonts)) {
        state.scene = scene.id;
        state.sail_time = state.time;
      }
      ImGui::EndDisabled();
    }
    ImGui::SetCursorPos(ImVec2(p.x, std::max(end, p.y + U(48.0f)) + U(10.0f)));
    ImGui::Dummy(ImVec2(0.0f, 0.0f));
    ImGui::PopID();
  }
}

/* Android can't start itself again, so a scene would close the app rather than come back to the
 * list: no Cutscenes there. */
bool deck_shown(int deck) { return deck != kCutscenes || !android(); }

/* The list of decks down the panel's left side. */
void deck_list(State &state, const Fonts &fonts, ImVec2 size, double t) {
  ImDrawList *dl = ImGui::GetWindowDrawList();
  /* Nine rows in the panel's height, with the spacing between them: shorter rows where it
   * is short (a handheld's). */
  const float spacing = ImGui::GetStyle().ItemSpacing.y;
  const int rows = kDeckCount - (deck_shown(kCutscenes) ? 0 : 1);
  const float h = std::clamp((ImGui::GetContentRegionAvail().y - U(4.0f) - spacing * (rows - 1)) / (float)rows,
                             U(26.0f), U(46.0f));
  /* Coming from elsewhere, the focus lands on the nearest row. The deck stays as it is, and the
   * focus is taken to its row; only then does moving change it. */
  bool walking = false;
  for (int deck = 0; deck < kDeckCount; ++deck) {
    if (!deck_shown(deck)) {
      continue;
    }
    ImGui::PushID(deck);
    ImVec2 p = ImGui::GetCursorScreenPos();
    if (ImGui::InvisibleButton("##deck", ImVec2(size.x, h), ImGuiButtonFlags_EnableNav)) {
      state.deck = deck;
    }
    /* A click gives its row the focus too, on its way to choosing the deck. */
    if (ImGui::IsItemFocused() && ImGui::GetIO().NavVisible && !ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
      walking = true;
      if (state.walking_decks) {
        state.deck = deck; /* a controller walks the decks by moving onto them */
      }
    }
    if (state.deck == deck && state.entering_decks) {
      /* At once: a SetKeyboardFocusHere() is dropped when an option, drawn later in its own
       * window, still has the focus. */
      ImGui::SetFocusID(ImGui::GetItemID(), ImGui::GetCurrentWindow());
      ImGui::SetNavCursorVisible(true); /* SetFocusID hides it */
      ImGui::ScrollToItem();
    }
    bool current = state.deck == deck;
    bool hovered = ImGui::IsItemHovered();
    if (current) {
      dl->AddRectFilled(p, ImVec2(p.x + size.x, p.y + h), with_alpha(kDecks[deck].moon, 0.16f), U(10.0f));
      dl->AddRectFilled(ImVec2(p.x, p.y + U(10.0f)), ImVec2(p.x + U(4.0f), p.y + h - U(10.0f)), kDecks[deck].moon,
                        U(2.0f));
    } else if (hovered) {
      dl->AddRectFilled(p, ImVec2(p.x + size.x, p.y + h), rgba(255, 255, 255, 0.06f), U(10.0f));
    }
    float glow = current ? 0.75f + 0.25f * (float)std::sin(t * 2.4) : (hovered ? 0.4f : 0.0f);
    deck_mark(dl, deck, ImVec2(p.x + U(26.0f), p.y + h * 0.5f), U(current ? 11.0f : 9.0f), glow);
    ImGui::PushFont(fonts.heading);
    dl->AddText(ImVec2(p.x + U(48.0f), p.y + (h - ImGui::GetFontSize()) * 0.5f),
                current ? kCream : with_alpha(kCream, 0.8f), kDecks[deck].name);
    ImGui::PopFont();
    ImGui::PopID();
  }
  if (state.entering_decks) {
    state.walking_decks = true;
  } else if (!walking) {
    state.walking_decks = false;
  }
  const bool arrived = walking && !state.walking_decks;
  /* Under a deck's last option is Set Sail, but ImGui may find a deck's row nearer. */
  state.entering_sail = arrived && state.leaving_down;
  state.entering_decks = arrived && !state.leaving_down;
  state.leaving_down = false;
}

/* A big gold button with a gentle shine sweeping across it. */
bool sail_button(const char *label, ImVec2 size, const Fonts &fonts, double t, bool enabled) {
  ImDrawList *dl = ImGui::GetWindowDrawList();
  ImVec2 p = ImGui::GetCursorScreenPos();
  ImGui::PushStyleColor(ImGuiCol_NavCursor, rgba(0, 0, 0, 0.0f)); /* it draws its own, below */
  bool pressed = ImGui::InvisibleButton("##sail", size, ImGuiButtonFlags_EnableNav) && enabled;
  ImGui::PopStyleColor();
  bool hovered = ImGui::IsItemHovered() && enabled;
  bool held = ImGui::IsItemActive() && enabled;
  float lift = U(held ? 1.0f : (hovered ? -2.0f : 0.0f));
  ImVec2 a(p.x, p.y + lift), b(p.x + size.x, p.y + size.y + lift);
  float alpha = (enabled ? 1.0f : 0.45f) * ImGui::GetStyle().Alpha;
  dl->AddRectFilled(ImVec2(a.x + U(2), a.y + U(5)), ImVec2(b.x + U(2), b.y + U(5)), rgba(0, 0, 0, 0.25f * alpha),
                    U(14.0f));
  dl->AddRectFilled(a, b, rgba(226, 152, 42, alpha), U(14.0f));
  dl->AddRectFilled(a, ImVec2(b.x, a.y + size.y * 0.55f), rgba(255, 210, 104, alpha), U(14.0f),
                    ImDrawFlags_RoundCornersTop);
  dl->AddRect(a, b, rgba(255, 244, 200, alpha), U(14.0f), 0, U(2.0f));
  if (enabled) {
    float sweep = (float)std::fmod(t * 0.45, 1.6) - 0.3f;
    float sx = a.x + sweep * size.x;
    ImVec2 shine[] = {ImVec2(sx, a.y), ImVec2(sx + U(26), a.y), ImVec2(sx + U(6), b.y), ImVec2(sx - U(20), b.y)};
    if (sx > a.x - U(20) && sx < b.x) {
      dl->PushClipRect(a, b, true);
      dl->AddConvexPolyFilled(shine, 4, rgba(255, 255, 255, 0.35f));
      dl->PopClipRect();
    }
  }
  if (ImGui::IsItemFocused() && ImGui::GetIO().NavVisible) {
    /* Navy, not white: Set Sail sits on the pale cloud sea. */
    dl->AddRect(ImVec2(a.x - U(5), a.y - U(5)), ImVec2(b.x + U(5), b.y + U(5)), rgba(20, 44, 92, 0.9f), U(18.0f), 0,
                U(3.0f));
  }
  ImGui::PushFont(fonts.title);
  ImVec2 ts = ImGui::CalcTextSize(label);
  ImVec2 tp(a.x + (size.x - ts.x) * 0.5f, a.y + (size.y - ts.y) * 0.5f);
  dl->AddText(ImVec2(tp.x + U(1), tp.y + U(2)), rgba(140, 80, 10, 0.5f * alpha), label);
  dl->AddText(tp, rgba(60, 30, 4, alpha), label);
  ImGui::PopFont();
  return pressed;
}

bool small_button(const char *label, const Fonts &fonts) {
  ImGui::PushFont(fonts.body);
  ImGui::PushStyleColor(ImGuiCol_Button, rgba(13, 32, 64, 0.75f));
  ImGui::PushStyleColor(ImGuiCol_ButtonHovered, rgba(40, 70, 120, 0.9f));
  ImGui::PushStyleColor(ImGuiCol_ButtonActive, kGold);
  ImGui::PushStyleColor(ImGuiCol_Border, with_alpha(kGold, 0.6f));
  bool pressed = ImGui::Button(label, U(0.0f, 40.0f));
  ImGui::PopStyleColor(4);
  ImGui::PopFont();
  return pressed;
}

/* The Discord button: small_button's shape in Discord's blurple, so it reads as a link out
 * of the launcher rather than one of its own controls. */
bool discord_button(const char *label, const Fonts &fonts) {
  ImGui::PushFont(fonts.body);
  ImGui::PushStyleColor(ImGuiCol_Button, rgba(88, 101, 242, 0.85f));
  ImGui::PushStyleColor(ImGuiCol_ButtonHovered, rgba(118, 130, 255, 0.95f));
  ImGui::PushStyleColor(ImGuiCol_ButtonActive, rgba(64, 78, 220));
  ImGui::PushStyleColor(ImGuiCol_Border, rgba(214, 220, 255, 0.7f));
  ImGui::PushStyleColor(ImGuiCol_Text, rgba(255, 255, 255));
  bool pressed = ImGui::Button(label, U(0.0f, 40.0f));
  ImGui::PopStyleColor(5);
  ImGui::PopFont();
  return pressed;
}

void shadow_text(ImDrawList *dl, ImFont *font, ImVec2 p, ImU32 colour, const char *text) {
  dl->AddText(font, font->FontSize * font->Scale, ImVec2(p.x + U(1), p.y + U(1)), rgba(20, 40, 80, 0.55f), text);
  dl->AddText(font, font->FontSize * font->Scale, p, colour, text);
}

} // namespace

void set_ui_scale(float scale) { g_ui = scale > 0.0f ? scale : 1.0f; }

float ui_scale() { return g_ui; }

float ui_scale_for(float width, float height, float content_scale) {
  /* The layout is made for a 1280x720 window; a bigger screen whose system asks for bigger
   * things (a handheld's: Android's density, about 2.6 on a 7-inch 1080p screen) gets the
   * layout grown to fill it, and no further than the system asks. */
  /* Past the fit by up to a third: a handheld's 1080p screen gets 2x, and the layout goes
   * compact (draw) to make room. */
  float fit = std::min(width / 1280.0f, height / 720.0f);
  return std::max(1.0f, std::min(fit * (4.0f / 3.0f), content_scale));
}

Fonts add_fonts(ImFontAtlas *atlas, const FontFiles &files, float scale) {
  auto add = [&](const void *data, size_t size, float points) {
    const float pixels = U(points);
    ImFontConfig config;
    config.FontDataOwnedByAtlas = false; /* compiled-in bytes */
    config.OversampleH = 2;
    config.PixelSnapH = false;
    ImFont *font =
        atlas->AddFontFromMemoryTTF(const_cast<void *>(data), (int)size, pixels * scale, &config, nullptr);
    if (font != nullptr) {
      font->Scale = 1.0f / scale;
    }
    return font;
  };
  Fonts fonts;
  fonts.body = add(files.medium, files.medium_size, 17.0f);
  fonts.small = add(files.medium, files.medium_size, 14.0f);
  fonts.bold = add(files.semibold, files.semibold_size, 19.0f);
  fonts.heading = add(files.fell, files.fell_size, 25.0f);
  fonts.title = add(files.fell, files.fell_size, 34.0f);
  return fonts;
}

void apply_style(ImGuiStyle &style) {
  style.WindowRounding = 14.0f;
  style.ChildRounding = 10.0f;
  style.FrameRounding = 10.0f;
  style.GrabRounding = 10.0f;
  style.ScrollbarRounding = 10.0f;
  style.ScrollbarSize = handheld() ? 18.0f : 12.0f; /* on a handheld a finger holds it (the touch area is wider still) */
  style.FramePadding = ImVec2(14.0f, 6.0f);
  style.ItemSpacing = ImVec2(10.0f, 6.0f);
  style.WindowPadding = ImVec2(9.0f, 6.0f); /* the tooltips' */
  style.FrameBorderSize = 1.0f;
  style.WindowBorderSize = 0.0f;
  style.ChildBorderSize = 0.0f;
  style.ScaleAllSizes(g_ui);
  ImVec4 *c = style.Colors;
  c[ImGuiCol_Text] = ImGui::ColorConvertU32ToFloat4(kCream);
  c[ImGuiCol_TextDisabled] = ImVec4(0.6f, 0.66f, 0.76f, 1.0f);
  c[ImGuiCol_Border] = ImVec4(1.0f, 1.0f, 1.0f, 0.10f);
  c[ImGuiCol_Button] = ImVec4(0.16f, 0.24f, 0.39f, 1.0f);
  c[ImGuiCol_ButtonHovered] = ImVec4(0.23f, 0.34f, 0.52f, 1.0f);
  c[ImGuiCol_ButtonActive] = ImGui::ColorConvertU32ToFloat4(kGold);
  c[ImGuiCol_ScrollbarBg] = ImVec4(0, 0, 0, 0);
  c[ImGuiCol_ScrollbarGrab] = ImVec4(1.0f, 1.0f, 1.0f, 0.18f);
  c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(1.0f, 1.0f, 1.0f, 0.28f);
  c[ImGuiCol_ScrollbarGrabActive] = ImGui::ColorConvertU32ToFloat4(kGold);
  c[ImGuiCol_NavHighlight] = ImVec4(1.0f, 1.0f, 1.0f, 0.85f);
  c[ImGuiCol_ChildBg] = ImVec4(0, 0, 0, 0);
  c[ImGuiCol_WindowBg] = ImVec4(0, 0, 0, 0);
  c[ImGuiCol_PopupBg] = ImGui::ColorConvertU32ToFloat4(kPanel);
}

bool can_sail(const State &state, Host &host, std::string *why) {
  const Option *disc = find("disc");
  if (disc == nullptr) {
    return false;
  }
  if (host.import_state(Import::Textures).phase == DiscImport::Phase::Running) {
    *why = "The Dreamcast textures are still coming aboard: let them finish, or cancel them under Graphics.";
    return false;
  }
  if (host.import_state(Import::Music).phase == DiscImport::Phase::Running) {
    *why = "The Dreamcast music is still coming aboard: let it finish, or cancel it under Sound.";
    return false;
  }
  if (host.import_state(Import::European).phase == DiscImport::Phase::Running ||
      host.import_state(Import::Japanese).phase == DiscImport::Phase::Running) {
    *why = "A disc is still being imported: let it finish, or cancel it under Disc & Setup.";
    return false;
  }
  if (locked(*disc, state.base)) {
    return true;
  }
  if (state.settings.get(*disc).empty()) {
    *why = "Every ship needs papers: choose your disc under Disc & Setup.";
    return false;
  }
  bool good = true;
  std::string status = host.status(*disc, state.settings, &good);
  if (!good) {
    *why = status;
    return false;
  }
  return true;
}

/* The touch controls as the game will place them: the screen's shape is the window's (the
 * launcher's window is the game's on a handheld) and the size the player chose. */
skies::touch::Screen touch_screen(const State &state) {
  skies::touch::Screen screen;
  const ImVec2 size = ImGui::GetIO().DisplaySize;
  if (size.y > 0.0f) {
    screen.width = 100.0f * size.x / size.y;
  }
  const std::string chosen = state.settings.get("touch_size");
  screen.size = chosen == "small" ? 0.85f : (chosen == "large" ? 1.15f : 1.0f);
  screen.fast_forward = true; /* the editor shows every control */
  return screen;
}

skies::touch::Style touch_style(const State &state) {
  skies::touch::Style style = skies::touch::kGameCube;
  skies::touch::parse_style(state.settings.get("touch_style").c_str(), &style);
  return style;
}

/* Under the touch controls' options on Android: the button that opens the editor. */
void touch_section(State &state, const Fonts &fonts, float width) {
  ImGui::PushFont(fonts.heading);
  ImGui::PushStyleColor(ImGuiCol_Text, kCream);
  ImGui::TextUnformatted("Arrange the touch controls");
  ImGui::PopStyleColor();
  ImGui::PopFont();
  ImGui::PushFont(fonts.body);
  ImGui::PushStyleColor(ImGuiCol_Text, kDim);
  ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
  ImGui::TextUnformatted("Drag each button, the D-pad and the sticks where your thumbs want them, make any of them "
                         "bigger or smaller, or hide one you never use. Each face-button style keeps its own "
                         "arrangement.");
  ImGui::PopTextWrapPos();
  ImGui::PopStyleColor();
  ImGui::PopFont();
  ImGui::Dummy(U(0.0f, 4.0f));
  if (small_button("Arrange...", fonts)) {
    state.touch_layout = skies::touch::load(state.touch_layout_path, touch_style(state));
    state.touch_editor = skies::touch::Editor();
    state.touch_editing = true;
  }
  ImGui::Dummy(U(0.0f, 14.0f));
}

void draw(State &state, Host &host, const Fonts &fonts) {
  ImGuiIO &io = ImGui::GetIO();
  const ImVec2 size = io.DisplaySize;
  if (state.touch_editing) {
    if (skies::touch::edit(state.touch_editor, state.touch_layout, touch_screen(state), fonts.bold, fonts.body,
                           g_ui)) {
      state.touch_editing = false;
      if (state.touch_editor.changed && !state.touch_layout_path.empty()) {
        skies::touch::save(state.touch_layout_path, state.touch_layout);
      }
    }
    return;
  }
  const double t = state.time;
  float hurry = 0.0f;
  if (state.sail_time >= 0.0) {
    hurry = (float)std::min(1.0, (t - state.sail_time) / 0.8);
  }

  ImDrawList *back = ImGui::GetBackgroundDrawList();
  draw_sky(back, size, t, hurry);
  draw_ship(back, size, t, state.sail_time);

  ImGui::SetNextWindowPos(ImVec2(0, 0));
  ImGui::SetNextWindowSize(size);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
  ImGui::Begin("##launcher", nullptr,
               ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoSavedSettings |
                   ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoScrollWithMouse);
  ImGui::PopStyleVar();
  ImDrawList *dl = ImGui::GetWindowDrawList();
  float fade = 1.0f - hurry;

  /* The logo, floating a little. */
  /* Compact: a window smaller than the 1280x720 layout in the launcher's own units (a
   * handheld, whose text is grown past what fits that layout): a smaller logo and footer,
   * and the panel takes the width. */
  const bool compact = size.x < U(1180.0f) || size.y < U(660.0f);
  float logo_w = compact ? std::min(U(250.0f), size.x * 0.26f) : std::min(U(460.0f), size.x * 0.36f);
  float logo_h = state.logo_width > 0 ? logo_w * state.logo_height / state.logo_width : 0.0f;
  float logo_y = U((compact ? 4.0f : 10.0f) + (float)std::sin(t * 1.1) * (compact ? 2.0f : 3.0f));
  if (state.logo != 0) {
    ImVec2 a((size.x - logo_w) * 0.5f, logo_y);
    dl->AddImage(state.logo, a, ImVec2(a.x + logo_w, a.y + logo_h), ImVec2(0, 0), ImVec2(1, 1),
                 rgba(255, 255, 255, fade));
  }

  /* The panel. */
  const float footer = U(compact ? 70.0f : 100.0f);
  float panel_w = compact ? size.x - U(24.0f) : std::min(size.x - U(48.0f), U(1080.0f));
  ImVec2 pa((size.x - panel_w) * 0.5f, U(compact ? 6.0f : 14.0f) + logo_h);
  ImVec2 pb(pa.x + panel_w, size.y - footer);
  const float least = U(compact ? 240.0f : 300.0f);
  if (pb.y - pa.y < least) {
    pa.y = pb.y - least;
  }
  if (fade > 0.0f) {
    dl->AddRectFilled(ImVec2(pa.x + U(4), pa.y + U(8)), ImVec2(pb.x + U(4), pb.y + U(8)),
                      rgba(10, 30, 70, 0.25f * fade), U(18.0f));
    dl->AddRectFilled(pa, pb, with_alpha(kPanel, fade), U(18.0f));
    dl->AddRect(pa, pb, with_alpha(kGold, 0.85f * fade), U(18.0f), 0, U(2.0f));
    dl->AddRect(ImVec2(pa.x + U(5), pa.y + U(5)), ImVec2(pb.x - U(5), pb.y - U(5)), with_alpha(kGold, 0.25f * fade),
                U(14.0f), 0, U(1.0f));
  }

  ImGui::PushStyleVar(ImGuiStyleVar_Alpha, std::max(0.0f, fade));
  /* ImGui moves the focus sideways only to something level with it, and the decks' rows are
   * rarely level with an option. When a press has moved nothing, the focus is taken across. */
  if (state.crossing && ImGui::GetCurrentContext()->NavId == state.crossing_from) {
    state.entering_decks = !state.crossing_to_options;
    state.entering_options = state.crossing_to_options;
  }
  state.crossing = false;
  const bool moves = ImGui::GetIO().NavVisible && !host.capturing();
  auto cross = [&](bool to_options) {
    state.crossing = true;
    state.crossing_to_options = to_options;
    state.crossing_from = ImGui::GetCurrentContext()->NavId;
  };
  const float list_w = U(compact ? 214.0f : 250.0f);
  ImGui::SetCursorScreenPos(ImVec2(pa.x + U(16.0f), pa.y + U(18.0f)));
  /* NavFlattened: the arrows and the D-pad go in and out of the decks and the options as if they
   * were one window. */
  ImGui::BeginChild("##decks", ImVec2(list_w, pb.y - pa.y - U(36.0f)), ImGuiChildFlags_NavFlattened,
                    ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoBackground);
  deck_list(state, fonts, ImVec2(list_w, 0.0f), t);
  ImGui::EndChild();
  if (moves && state.walking_decks &&
      (ImGui::IsKeyPressed(ImGuiKey_RightArrow) || ImGui::IsKeyPressed(ImGuiKey_GamepadDpadRight))) {
    cross(true);
  }
  dl->AddLine(ImVec2(pa.x + list_w + U(30.0f), pa.y + U(22.0f)), ImVec2(pa.x + list_w + U(30.0f), pb.y - U(22.0f)),
              with_alpha(kGold, 0.35f * fade), U(1.0f));

  ImVec2 ca(pa.x + list_w + U(50.0f), pa.y + U(16.0f));
  ImVec2 csize(pb.x - ca.x - U(14.0f), pb.y - ca.y - U(12.0f));
  ImGui::SetCursorScreenPos(ca);
  /* Each deck is its own scrolled window, so it keeps its own place: another deck opens
   * where it was left (at the top the first time), not where this one was scrolled to. */
  ImGui::PushID(state.deck);
  ImGui::BeginChild("##options", csize, ImGuiChildFlags_NavFlattened, ImGuiWindowFlags_NoBackground);
  float width = csize.x - U(26.0f);
  deck_header(state.deck, fonts, width, t);
  if (state.deck == kNews) {
    enter_options(state);
    news_links(host, fonts, width);
  }
  for (const Option &option : options()) {
    if (option.deck != state.deck) {
      continue;
    }
    if (std::string(option.id) == "scripts_folder") {
      /* The mod list comes right after the scripts switch, the modders' folders after it. */
      mods_section(state, host, fonts, width);
      ImGui::PushFont(fonts.heading);
      ImGui::TextUnformatted("For mod makers");
      ImGui::PopFont();
      ImGui::PushFont(fonts.body);
      ImGui::PushStyleColor(ImGuiCol_Text, kDim);
      ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
      ImGui::TextUnformatted("For making mods: folders that stand in for parts of the disc.");
      ImGui::PopTextWrapPos();
      ImGui::PopStyleColor();
      ImGui::PopFont();
      ImGui::Dummy(U(0.0f, 8.0f));
    }
    if (ImGui::GetCursorScreenPos().y >= ImGui::GetWindowPos().y) {
      enter_options(state);
    }
    option_row(option, state, host, fonts, width);
  }
  enter_options(state);
  if (state.deck == kControls) {
    if (android()) {
      touch_section(state, fonts, width);
    }
    controls_section(state, host, fonts, width);
  }
  if (state.deck == kCutscenes) {
    std::string unready;
    scenes_section(state, fonts, width, can_sail(state, host, &unready));
  }
  if (state.deck == kSetup) {
    course_plotted(state, host, fonts, width);
  }
  if (state.deck == kNews) {
    news_changelog(state, fonts, width);
  }
  ImGui::Dummy(U(0.0f, 10.0f));
  if (moves && ImGui::IsWindowFocused() &&
      (ImGui::IsKeyPressed(ImGuiKey_LeftArrow) || ImGui::IsKeyPressed(ImGuiKey_GamepadDpadLeft))) {
    cross(false);
  }
  state.leaving_down = moves && ImGui::IsWindowFocused() &&
                       (ImGui::IsKeyPressed(ImGuiKey_DownArrow) || ImGui::IsKeyPressed(ImGuiKey_GamepadDpadDown));
  ImGui::EndChild();
  ImGui::PopID();

  /* The bar under the panel: Stay ashore and the Discord button on the left, Set Sail on
   * the right. */
  float bar_y = pb.y + U(compact ? 10.0f : 16.0f);
  std::string why;
  bool ready = can_sail(state, host, &why);
  const ImVec2 sail_size = compact ? U(200.0f, 50.0f) : U(230.0f, 56.0f);
  ImGui::SetCursorScreenPos(ImVec2(pa.x, bar_y + U(compact ? 5.0f : 8.0f)));
  if (small_button("Stay ashore", fonts)) {
    state.result = Result::Quit;
  }
  ImGui::SameLine(0.0f, U(12.0f));
  if (discord_button(compact ? "Discord" : "Join us on Discord", fonts)) {
    host.open_url(kDiscordUrl);
  }
  if (ImGui::IsItemHovered() && ImGui::BeginTooltip()) {
    ImGui::PushFont(fonts.small);
    ImGui::Text("Opens the Skies Eternal Discord in your browser: %s", kDiscordUrl);
    ImGui::PopFont();
    ImGui::EndTooltip();
  }
  /* The lookout's line keeps to the gap between these buttons and Set Sail. */
  const float gap_left = ImGui::GetItemRectMax().x + U(14.0f);
  const float gap_right = pb.x - sail_size.x - U(14.0f);
  ImGui::SetCursorScreenPos(ImVec2(pb.x - sail_size.x, bar_y));
  if (sail_button("Set Sail!", sail_size, fonts, t, ready && state.sail_time < 0.0)) {
    state.sail_time = t;
  }
  if (state.entering_sail) {
    state.entering_sail = false;
    ImGui::SetFocusID(ImGui::GetItemID(), ImGui::GetCurrentWindow());
    ImGui::SetNavCursorVisible(true); /* SetFocusID hides it */
  }
  /* Up is the deck list at every size of window; ImGui may find an option nearer. */
  if (moves && ImGui::IsItemFocused() &&
      (ImGui::IsKeyPressed(ImGuiKey_UpArrow) || ImGui::IsKeyPressed(ImGuiKey_GamepadDpadUp))) {
    state.entering_decks = true;
  }
  /* Keyboard and controller focus starts on Set Sail, so Enter, Space or the controller's
   * A sails straight away. A SetKeyboardFocusHere() before the button on the first frame
   * lost to ImGui's nav init, which took the window's first item (Stay ashore, which
   * quits): so Set Sail is the window's default
   * focus, and focus is asked for again until it holds (or a second passes, so it never
   * fights the player). ImGui activates only under a visible nav cursor, which focus given
   * by the API leaves hidden, so it is shown; a mouse click hides it again. */
  ImGui::SetItemDefaultFocus();
  if (state.focus_sail) {
    if (ImGui::IsItemFocused()) {
      ImGui::SetNavCursorVisible(true);
      state.focus_sail = false;
    } else if (t > 1.0) {
      state.focus_sail = false;
    } else {
      ImGui::SetKeyboardFocusHere(-1);
    }
  }
  if (!ready && ImGui::IsItemHovered()) {
    ImGui::SetTooltip("%s", why.c_str());
  }
  ImGui::PopStyleVar();

  /* The lookout's line, or the crew at work while shaders compile. */
  char line[160];
  unsigned queued = host.shaders_queued();
  if (!ready) {
    std::snprintf(line, sizeof(line), "%s", why.c_str());
  } else if (queued > 0) {
    std::snprintf(line, sizeof(line), "The crew is caulking the hull: %u shader%s to go.", queued,
                  queued == 1 ? "" : "s");
  } else {
    const auto &lines = lookout_lines();
    size_t index = (size_t)(state.lookout + (int)(t / 9.0)) % lines.size();
    std::snprintf(line, sizeof(line), "%s", lines[index]);
  }
  /* Centred on the window, moved right to clear the buttons where it would run into them;
   * in the small font when even the gap is too narrow (a phone). */
  ImFont *font = fonts.body;
  ImVec2 ts = font->CalcTextSizeA(font->FontSize * font->Scale, FLT_MAX, 0.0f, line);
  if (ts.x > gap_right - gap_left) {
    font = fonts.small;
    ts = font->CalcTextSizeA(font->FontSize * font->Scale, FLT_MAX, 0.0f, line);
  }
  /* Where even that is too wide (640x480), the lookout's is left out, and what the player needs
   * to know goes on more than one line. */
  const float gap = gap_right - gap_left;
  if (ts.x <= gap || !ready || queued > 0) {
    const float font_size = font->FontSize * font->Scale;
    std::vector<std::string> rows{""};
    std::istringstream words(line);
    for (std::string word; words >> word;) {
      std::string longer = rows.back().empty() ? word : rows.back() + " " + word;
      if (rows.back().empty() || font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, longer.c_str()).x <= gap) {
        rows.back() = longer;
      } else {
        rows.push_back(word);
      }
    }
    float line_y = size.y - U(compact ? 38.0f : 28.0f) - (float)(rows.size() - 1) * font_size * 0.5f;
    for (const std::string &row : rows) {
      const float row_width = font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, row.c_str()).x;
      const float line_x = std::max(gap_left, std::min((size.x - row_width) * 0.5f, gap_right - row_width));
      shadow_text(dl, font, ImVec2(line_x, line_y), rgba(36, 70, 128, std::max(0.0f, fade)), row.c_str());
      line_y += font_size;
    }
  }
  ImGui::End();

  if (state.sail_time >= 0.0) {
    /* The departure: the ship leaves, the clouds rush, the sky goes white. */
    float k = (float)((t - state.sail_time - 0.5) / 0.7);
    if (k > 0.0f) {
      ImGui::GetForegroundDrawList()->AddRectFilled(ImVec2(0, 0), size, rgba(255, 255, 255, std::min(1.0f, k)));
    }
    if (t - state.sail_time >= 1.25) {
      state.result = Result::Sail;
    }
  }
  if (ImGui::IsKeyPressed(ImGuiKey_Escape) && state.sail_time < 0.0 && !host.capturing()) {
    state.result = Result::Quit;
  }
}

} // namespace skies::launcher
