/*
 * The touch controls' layout (touch_layout.h, docs/controls.md "Touch controls"): the two
 * arrangements, the layout file, the geometry the fingers are tested against, the drawing, and
 * the editor.
 */

#include "touch_layout.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <vector>

namespace skies::touch {

namespace {

constexpr float kPi = 3.14159265f;

/* Each control's size at scale 1: a round one's radius, a box's half-width and half-height.
 * The sticks' are the ring's; the D-pad's are an arm's reach from its middle and half an arm's
 * width. */
struct Size {
  bool round;
  float rx, ry;
};

constexpr Size kSizes[kControlCount] = {
    /* A */ {true, 9.5f, 9.5f},
    /* B */ {true, 7.0f, 7.0f},
    /* X */ {true, 7.0f, 7.0f},
    /* Y */ {true, 7.0f, 7.0f},
    /* Z */ {false, 9.0f, 4.5f},
    /* L */ {false, 11.0f, 4.5f},
    /* R */ {false, 11.0f, 4.5f},
    /* Start */ {false, 8.5f, 4.2f},
    /* >> */ {false, 9.0f, 4.2f},
    /* D-pad */ {false, 11.5f, 4.5f},
    /* stick */ {true, 15.0f, 15.0f},
    /* C-stick */ {true, 10.0f, 10.0f},
};

/* The diamond's buttons are all one size. */
constexpr float kDiamondRadius = 7.0f;

constexpr const char *kNames[kControlCount] = {"a", "b",     "x",           "y",    "z",     "l",
                                               "r", "start", "fastforward", "dpad", "stick", "cstick"};

constexpr const char *kLabels[kButtonCount] = {"A", "B", "X", "Y", "Z", "L", "R", "START", ">>"};

constexpr Place at(float x, float y, Edge across, Rise down) { return {x, y, across, down, 1.0f, false}; }

float radius_scale(const Layout &layout, Control control) {
  if (layout.style == kDiamond && control <= kY) {
    return kDiamondRadius / kSizes[control].rx;
  }
  return 1.0f;
}

} // namespace

Layout defaults(Style style) {
  Layout layout;
  layout.style = style;
  Place *p = layout.place;
  /* Measured on an Odin 3 Portal's 6-inch screen (2026-12-20): the face buttons leave the
   * widescreen minimap (about the bottom 35 units of the right 30) clear, Z sits on the top row
   * beside R, and nothing meets at the large size. */
  p[kA] = at(25.0f, 46.0f, kFromRight, kFromBottom);
  p[kB] = at(43.0f, 31.0f, kFromRight, kFromBottom);
  p[kX] = at(8.5f, 56.0f, kFromRight, kFromBottom);
  p[kY] = at(32.0f, 63.0f, kFromRight, kFromBottom);
  if (style == kDiamond) {
    /* Bottom A, left B, right X, top Y, 11 from a middle 26 in and 53 up: A clears the
     * minimap, and Y the top row at the large size. */
    p[kA] = at(26.0f, 42.0f, kFromRight, kFromBottom);
    p[kB] = at(37.0f, 53.0f, kFromRight, kFromBottom);
    p[kX] = at(15.0f, 53.0f, kFromRight, kFromBottom);
    p[kY] = at(26.0f, 64.0f, kFromRight, kFromBottom);
  }
  p[kZ] = at(41.0f, 9.5f, kFromRight, kFromTop);
  p[kL] = at(15.0f, 9.5f, kFromLeft, kFromTop);
  p[kR] = at(15.0f, 9.5f, kFromRight, kFromTop);
  p[kStart] = at(0.0f, 7.0f, kFromMiddle, kFromBottom);
  p[kFastForward] = at(13.0f, 19.0f, kFromLeft, kFromTop);
  p[kDpad] = at(54.0f, 14.5f, kFromLeft, kFromBottom);
  p[kStick] = at(24.0f, 27.0f, kFromLeft, kFromBottom);
  p[kCStick] = at(66.0f, 24.0f, kFromRight, kFromBottom);
  return layout;
}

bool parse_style(const char *name, Style *style) {
  if (std::strcmp(name, "gamecube") == 0) {
    *style = kGameCube;
  } else if (std::strcmp(name, "diamond") == 0) {
    *style = kDiamond;
  } else {
    return false;
  }
  return true;
}

const char *style_name(Style style) { return style == kDiamond ? "diamond" : "gamecube"; }

namespace {

/* Reads "x y across down scale [hidden]" into `place`. */
bool read_place(const std::string &text, Place *place) {
  std::istringstream in(text);
  Place p = {};
  std::string across, down, hidden;
  if (!(in >> p.x >> p.y >> across >> down >> p.scale)) {
    return false;
  }
  if (across == "left") {
    p.across = kFromLeft;
  } else if (across == "right") {
    p.across = kFromRight;
  } else if (across == "middle") {
    p.across = kFromMiddle;
  } else {
    return false;
  }
  if (down == "top") {
    p.down = kFromTop;
  } else if (down == "bottom") {
    p.down = kFromBottom;
  } else {
    return false;
  }
  p.hidden = (in >> hidden) && hidden == "hidden";
  if (!std::isfinite(p.x) || !std::isfinite(p.y) || !(p.scale >= 0.5f && p.scale <= 2.0f)) {
    return false;
  }
  *place = p;
  return true;
}

std::string write_place(const Place &p) {
  char text[96];
  std::snprintf(text, sizeof(text), "%.2f %.2f %s %s %.2f%s", p.x, p.y,
                p.across == kFromLeft ? "left" : (p.across == kFromRight ? "right" : "middle"),
                p.down == kFromTop ? "top" : "bottom", p.scale, p.hidden ? " hidden" : "");
  return text;
}

std::string trim(const std::string &text) {
  const size_t first = text.find_first_not_of(" \t\r\n");
  if (first == std::string::npos) {
    return "";
  }
  return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
}

} // namespace

Layout load(const std::string &path, Style style) {
  Layout layout = defaults(style);
  std::ifstream in(path);
  std::string line;
  const std::string prefix = std::string(style_name(style)) + ".";
  while (std::getline(in, line)) {
    const size_t equals = line.find('=');
    if (line.empty() || line[0] == '#' || equals == std::string::npos) {
      continue;
    }
    const std::string key = trim(line.substr(0, equals));
    if (key.compare(0, prefix.size(), prefix) != 0) {
      continue;
    }
    for (int c = 0; c < kControlCount; ++c) {
      if (key.substr(prefix.size()) == kNames[c]) {
        read_place(line.substr(equals + 1), &layout.place[c]);
      }
    }
  }
  return layout;
}

bool save(const std::string &path, const Layout &layout) {
  std::vector<std::string> kept;
  const std::string prefix = std::string(style_name(layout.style)) + ".";
  {
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) {
      if (trim(line).compare(0, prefix.size(), prefix) != 0) {
        kept.push_back(line);
      }
    }
  }
  if (kept.empty()) {
    kept.push_back("# The touch controls' places (docs/controls.md, \"Touch controls\"): the launcher's");
    kept.push_back("# Arrange the touch controls writes this file. Units are hundredths of the screen's height.");
  }
  std::ofstream out(path, std::ios::trunc);
  if (!out) {
    return false;
  }
  for (const std::string &line : kept) {
    out << line << "\n";
  }
  const Layout standard = defaults(layout.style);
  for (int c = 0; c < kControlCount; ++c) {
    const std::string mine = write_place(layout.place[c]);
    if (mine != write_place(standard.place[c])) {
      out << prefix << kNames[c] << " = " << mine << "\n";
    }
  }
  return static_cast<bool>(out);
}

Vec centre(const Layout &layout, const Screen &screen, Control control) {
  const Place &p = layout.place[control];
  const float x = p.x * screen.size, y = p.y * screen.size;
  Vec v;
  v.x = p.across == kFromMiddle ? screen.width * 0.5f + x : (p.across == kFromRight ? screen.width - x : x);
  v.y = p.down == kFromBottom ? 100.0f - y : y;
  return v;
}

Vec extent(const Layout &layout, const Screen &screen, Control control) {
  const float s = layout.place[control].scale * screen.size * radius_scale(layout, control);
  return {kSizes[control].rx * s, kSizes[control].ry * s};
}

bool round(const Layout &, Control control) { return kSizes[control].round; }

bool shown(const Screen &screen, Control control) { return control != kFastForward || screen.fast_forward; }

namespace {

bool usable(const Layout &layout, const Screen &screen, Control control) {
  return shown(screen, control) && !layout.place[control].hidden;
}

} // namespace

float reach(const Layout &layout, const Screen &screen, Control control, Vec at) {
  const Vec c = centre(layout, screen, control);
  const Vec e = extent(layout, screen, control);
  const float dx = at.x - c.x, dy = at.y - c.y;
  if (kSizes[control].round) {
    return std::sqrt(dx * dx + dy * dy) / e.x;
  }
  /* A box: the larger of its two half-sizes' fractions, its short side padded more. */
  const float pad = screen.size * layout.place[control].scale;
  return std::max(std::fabs(dx) / (e.x + 1.5f * pad), std::fabs(dy) / (e.y + 2.5f * pad));
}

Control button_at(const Layout &layout, const Screen &screen, Vec at) {
  Control best = kNone;
  float best_reach = 1.3f;
  for (int c = 0; c < kButtonCount; ++c) {
    if (!usable(layout, screen, (Control)c)) {
      continue;
    }
    const float r = reach(layout, screen, (Control)c, at);
    if (r < best_reach) {
      best_reach = r;
      best = (Control)c;
    }
  }
  return best;
}

bool on_dpad(const Layout &layout, const Screen &screen, Vec at) {
  if (layout.place[kDpad].hidden) {
    return false;
  }
  const Vec c = centre(layout, screen, kDpad);
  const float arm = extent(layout, screen, kDpad).x + 2.0f * screen.size;
  return std::fabs(at.x - c.x) <= arm && std::fabs(at.y - c.y) <= arm;
}

uint8_t dpad_dirs(const Layout &layout, const Screen &screen, Vec at) {
  const Vec c = centre(layout, screen, kDpad);
  const float dx = at.x - c.x, dy = at.y - c.y;
  const float dead = extent(layout, screen, kDpad).x * 0.25f;
  if (dx * dx + dy * dy < dead * dead) {
    return 0;
  }
  /* Eight sectors of 45 degrees, the first centred on right. */
  int sector = (int)std::lround(std::atan2(-dy, dx) / (kPi / 4.0f));
  sector = (sector + 8) % 8;
  static constexpr uint8_t kSectors[8] = {
      kRight, kRight | kUp, kUp, kLeft | kUp, kLeft, kLeft | kDown, kDown, kRight | kDown,
  };
  return kSectors[sector];
}

float stick_radius(const Layout &layout, const Screen &screen, Control stick) {
  return extent(layout, screen, stick).x;
}

float knob_radius(const Layout &layout, const Screen &screen, Control stick) {
  return stick_radius(layout, screen, stick) * (stick == kStick ? 7.0f / 15.0f : 0.5f);
}

Control stick_zone(const Layout &layout, const Screen &screen, Vec at) {
  Control best = kNone;
  float best_distance = FLT_MAX;
  const bool left = at.x < screen.width * 0.5f;
  for (Control stick : {kStick, kCStick}) {
    if (layout.place[stick].hidden) {
      continue;
    }
    const Vec home = centre(layout, screen, stick);
    const float r = stick_radius(layout, screen, stick);
    const float dx = at.x - home.x, dy = at.y - home.y;
    const float distance = dx * dx + dy * dy;
    /* On its ring, always; elsewhere, on its half of the screen and below the top row. */
    const bool on_ring = distance <= r * r;
    const bool in_zone = (home.x < screen.width * 0.5f) == left && at.y > std::min(30.0f, home.y - r);
    if ((on_ring || in_zone) && distance < best_distance) {
      best = stick;
      best_distance = distance;
    }
  }
  return best;
}

namespace {

ImU32 colour(int r, int g, int b, float a, float opacity) {
  return IM_COL32(r, g, b, (int)std::lround(std::clamp(a * opacity, 0.0f, 1.0f) * 255.0f));
}

/* The letters, centred at `at`, with a dark outline unless `dark`. */
void label(ImDrawList *dl, ImFont *font, float size, ImVec2 at, const char *text, bool dark, float opacity,
           float u) {
  const ImVec2 extent_px = font->CalcTextSizeA(size, FLT_MAX, 0.0f, text);
  const ImVec2 corner(at.x - extent_px.x * 0.5f, at.y - extent_px.y * 0.5f);
  if (!dark) {
    /* Four copies a fifth of a unit off, nearly opaque whatever the pad's strength: a faint
     * shadow vanished over Soltis's sky (Odin 3 Portal, 2026-12-20). */
    const ImU32 outline = IM_COL32(0, 0, 0, (int)std::lround(std::min(0.9f, 0.45f + 0.5f * opacity) * 255.0f));
    const float d = 0.2f * u;
    const ImVec2 offsets[4] = {{-d, 0.0f}, {d, 0.0f}, {0.0f, -d}, {0.0f, d}};
    for (const ImVec2 &o : offsets) {
      dl->AddText(font, size, ImVec2(corner.x + o.x, corner.y + o.y), outline, text);
    }
  }
  dl->AddText(font, size, corner, dark ? colour(20, 28, 48, 1.0f, 1.0f) : colour(255, 255, 255, 0.95f, opacity),
              text);
}

} // namespace

void draw(ImDrawList *dl, float w, float h, const Layout &layout, const Screen &screen, const Look &look,
          const Live &live) {
  (void)w;
  const float u = h / 100.0f;
  const float op = look.opacity;
  auto px = [u](Vec v) { return ImVec2(v.x * u, v.y * u); };
  ImFont *font = look.font != nullptr ? look.font : ImGui::GetFont();
  /* A dark line under each white edge, so the pad still shows over a bright sky. */
  const ImU32 shadow = colour(0, 0, 0, 0.5f, op);
  const ImU32 edge = colour(255, 255, 255, 0.8f, op);
  const ImU32 chosen = IM_COL32(255, 204, 64, 255);
  /* Hidden controls show only in the editor, faintly. */
  auto alpha = [&](Control c) { return layout.place[c].hidden ? 0.35f : 1.0f; };
  auto visible = [&](Control c) {
    return look.selected >= 0 ? true : (shown(screen, c) && !layout.place[c].hidden);
  };

  /* The sticks: a ring, and the knob where the finger pushes it. The C-stick's knob is yellow,
   * as the GameCube's is. */
  for (Control stick : {kStick, kCStick}) {
    if (!visible(stick)) {
      continue;
    }
    const int i = stick == kStick ? 0 : 1;
    const bool active = live.held[stick];
    const Vec c = active ? live.ring[i] : centre(layout, screen, stick);
    const float r = stick_radius(layout, screen, stick), k = knob_radius(layout, screen, stick);
    const float a = alpha(stick);
    dl->AddCircleFilled(px(c), r * u, colour(20, 28, 48, (active ? 0.6f : 0.5f) * a, op), 48);
    dl->AddCircle(px(c), r * u, colour(0, 0, 0, 0.5f * a, op), 48, 0.9f * u);
    dl->AddCircle(px(c), r * u, colour(255, 255, 255, 0.75f * a, op), 48, 0.5f * u);
    const Vec knob = {c.x + live.push[i].x * r, c.y - live.push[i].y * r};
    const ImU32 knob_colour = stick == kCStick ? colour(240, 200, 40, (active ? 0.95f : 0.75f) * a, op)
                                               : colour(225, 230, 240, (active ? 0.95f : 0.75f) * a, op);
    dl->AddCircleFilled(px(knob), k * u, knob_colour, 32);
    dl->AddCircle(px(knob), k * u, shadow, 32, 0.7f * u);
    if (stick == kCStick) {
      label(dl, font, k * 1.2f * u, px(knob), "C", true, op, u);
    }
    if (look.selected == stick) {
      dl->AddCircle(px(c), (r + 1.2f) * u, chosen, 48, 0.6f * u);
    }
  }

  /* The D-pad: a cross, each arm lit while held. */
  if (visible(kDpad)) {
    const Vec c = centre(layout, screen, kDpad);
    const Vec e = extent(layout, screen, kDpad);
    const float arm = e.x, half = e.y, a = alpha(kDpad);
    const ImU32 fill = colour(20, 28, 48, 0.55f * a, op), lit = colour(235, 240, 250, 0.95f, op);
    /* The cross as three pieces that don't overlap, so its middle is no darker. */
    dl->AddRectFilled(px({c.x - arm, c.y - half}), px({c.x + arm, c.y + half}), fill, 0.6f * u);
    dl->AddRectFilled(px({c.x - half, c.y - arm}), px({c.x + half, c.y - half}), fill, 0.6f * u,
                      ImDrawFlags_RoundCornersTop);
    dl->AddRectFilled(px({c.x - half, c.y + half}), px({c.x + half, c.y + arm}), fill, 0.6f * u,
                      ImDrawFlags_RoundCornersBottom);
    struct Arm {
      uint8_t dir;
      Vec a, b;
    };
    const Arm arms[4] = {
        {kUp, {c.x - half, c.y - arm}, {c.x + half, c.y - half}},
        {kDown, {c.x - half, c.y + half}, {c.x + half, c.y + arm}},
        {kLeft, {c.x - arm, c.y - half}, {c.x - half, c.y + half}},
        {kRight, {c.x + half, c.y - half}, {c.x + arm, c.y + half}},
    };
    for (const Arm &arm_piece : arms) {
      if (live.dpad & arm_piece.dir) {
        dl->AddRectFilled(px(arm_piece.a), px(arm_piece.b), lit, 0.6f * u);
      }
    }
    const Vec outline[12] = {
        {c.x - half, c.y - arm}, {c.x + half, c.y - arm}, {c.x + half, c.y - half}, {c.x + arm, c.y - half},
        {c.x + arm, c.y + half}, {c.x + half, c.y + half}, {c.x + half, c.y + arm}, {c.x - half, c.y + arm},
        {c.x - half, c.y + half}, {c.x - arm, c.y + half}, {c.x - arm, c.y - half}, {c.x - half, c.y - half},
    };
    ImVec2 points[12];
    for (int i = 0; i < 12; ++i) {
      points[i] = px(outline[i]);
    }
    dl->AddPolyline(points, 12, colour(0, 0, 0, 0.5f * a, op), ImDrawFlags_Closed, 0.9f * u);
    dl->AddPolyline(points, 12, colour(255, 255, 255, 0.75f * a, op), ImDrawFlags_Closed, 0.4f * u);
    if (look.selected == kDpad) {
      dl->AddRect(px({c.x - arm - 1.2f, c.y - arm - 1.2f}), px({c.x + arm + 1.2f, c.y + arm + 1.2f}), chosen,
                  1.0f * u, 0, 0.6f * u);
    }
  }

  /* The buttons, in the GameCube's colours: A green, B red, Z purple, the rest grey. */
  for (int i = 0; i < kButtonCount; ++i) {
    const Control control = (Control)i;
    if (!visible(control)) {
      continue;
    }
    const Vec c = centre(layout, screen, control);
    const Vec e = extent(layout, screen, control);
    const bool down = live.held[control];
    const float a = alpha(control);
    int r = 70, g = 78, b = 96;
    if (control == kA) {
      r = 0, g = 160, b = 120;
    } else if (control == kB) {
      r = 210, g = 52, b = 52;
    } else if (control == kZ) {
      r = 96, g = 72, b = 200;
    }
    /* Held, a button turns nearly white with dark letters. */
    const ImU32 fill = down ? colour(r + (255 - r) * 3 / 4, g + (255 - g) * 3 / 4, b + (255 - b) * 3 / 4, 1.0f, op)
                            : colour(r, g, b, 0.72f * a, op);
    float text_size;
    if (kSizes[control].round) {
      dl->AddCircleFilled(px(c), e.x * u, fill, 40);
      dl->AddCircle(px(c), e.x * u, colour(0, 0, 0, 0.5f * a, op), 40, 0.9f * u);
      dl->AddCircle(px(c), e.x * u, colour(255, 255, 255, 0.8f * a, op), 40, 0.4f * u);
      text_size = e.x * 1.1f * u;
      if (look.selected == control) {
        dl->AddCircle(px(c), (e.x + 1.2f) * u, chosen, 40, 0.6f * u);
      }
    } else {
      const ImVec2 lo = px({c.x - e.x, c.y - e.y}), hi = px({c.x + e.x, c.y + e.y});
      dl->AddRectFilled(lo, hi, fill, e.y * u);
      dl->AddRect(lo, hi, colour(0, 0, 0, 0.5f * a, op), e.y * u, 0, 0.9f * u);
      dl->AddRect(lo, hi, colour(255, 255, 255, 0.8f * a, op), e.y * u, 0, 0.4f * u);
      text_size = e.y * (control == kStart ? 1.15f : 1.45f) * u;
      if (look.selected == control) {
        dl->AddRect(px({c.x - e.x - 1.2f, c.y - e.y - 1.2f}), px({c.x + e.x + 1.2f, c.y + e.y + 1.2f}), chosen,
                    (e.y + 1.2f) * u, 0, 0.6f * u);
      }
    }
    label(dl, font, text_size, px(c), kLabels[i], down, op * a, u);
  }
  (void)edge;
}

namespace {

/* The control under `at` for the editor: a button, the D-pad, or a stick's ring. */
Control pick(const Layout &layout, const Screen &screen, Vec at) {
  Control best = kNone;
  float best_reach = 1.15f;
  for (int c = 0; c < kControlCount; ++c) {
    const Control control = (Control)c;
    const Vec centre_at = centre(layout, screen, control);
    const Vec e = extent(layout, screen, control);
    float r;
    if (control == kDpad) {
      r = std::max(std::fabs(at.x - centre_at.x), std::fabs(at.y - centre_at.y)) / e.x;
    } else if (control < kButtonCount) {
      r = reach(layout, screen, control, at);
    } else {
      r = std::hypot(at.x - centre_at.x, at.y - centre_at.y) / e.x;
    }
    if (r < best_reach) {
      best_reach = r;
      best = control;
    }
  }
  return best;
}

/* Puts `control`'s middle at `c` (units), counted from the nearer edges. */
void place_at(Layout &layout, const Screen &screen, Control control, Vec c) {
  const Vec e = extent(layout, screen, control);
  c.x = std::clamp(c.x, e.x, screen.width - e.x);
  c.y = std::clamp(c.y, e.y, 100.0f - e.y);
  Place &p = layout.place[control];
  if (std::fabs(c.x - screen.width * 0.5f) < 3.0f * screen.size) {
    p.across = kFromMiddle;
    p.x = 0.0f;
  } else if (c.x > screen.width * 0.5f) {
    p.across = kFromRight;
    p.x = (screen.width - c.x) / screen.size;
  } else {
    p.across = kFromLeft;
    p.x = c.x / screen.size;
  }
  if (c.y > 50.0f) {
    p.down = kFromBottom;
    p.y = (100.0f - c.y) / screen.size;
  } else {
    p.down = kFromTop;
    p.y = c.y / screen.size;
  }
}

/* Whether a toolbar of `size` centred across the screen at height `y` would sit over the centre
 * of a control, where the control could no longer be grabbed (Odin 3, round 5: B dropped under
 * the toolbar could only be got back by "Put them all back"). */
bool covers(const Layout &layout, const Screen &screen, Vec size, float y) {
  const float half_x = size.x * 0.5f + 2.0f, half_y = size.y * 0.5f + 2.0f;
  for (int k = 0; k < kControlCount; ++k) {
    if (!shown(screen, (Control)k)) {
      continue;
    }
    const Vec c = centre(layout, screen, (Control)k);
    if (std::fabs(c.x - screen.width * 0.5f) < half_x && std::fabs(c.y - y) < half_y) {
      return true;
    }
  }
  return false;
}

constexpr const char *kTitles[kControlCount] = {"A", "B", "X", "Y", "Z", "L", "R", "Start", "Fast-forward",
                                                "D-pad", "Stick", "C-stick"};

} // namespace

bool edit(Editor &editor, Layout &layout, const Screen &screen, ImFont *letters, ImFont *text, float ui_scale) {
  ImGuiIO &io = ImGui::GetIO();
  const float w = io.DisplaySize.x, h = io.DisplaySize.y;
  const float u = h / 100.0f;
  bool done = false;

  /* The canvas: the whole window, under the toolbar. */
  ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
  ImGui::SetNextWindowSize(io.DisplaySize);
  ImGui::Begin("##touch_layout_canvas", nullptr,
               ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                   ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoBackground);
  ImDrawList *dl = ImGui::GetWindowDrawList();
  /* A dark sky and the game's frame lines, so the pad is seen as it will sit over a scene. */
  dl->AddRectFilledMultiColor(ImVec2(0, 0), ImVec2(w, h), IM_COL32(40, 74, 128, 255), IM_COL32(40, 74, 128, 255),
                              IM_COL32(18, 26, 48, 255), IM_COL32(18, 26, 48, 255));
  for (int k = 1; k < 4; ++k) {
    dl->AddLine(ImVec2(w * k / 4.0f, 0), ImVec2(w * k / 4.0f, h), IM_COL32(255, 255, 255, 18), 1.0f);
    dl->AddLine(ImVec2(0, h * k / 4.0f), ImVec2(w, h * k / 4.0f), IM_COL32(255, 255, 255, 18), 1.0f);
  }
  /* Where the game's widescreen minimap sits (towns and dungeons), so a control isn't dropped
   * on it unknowingly: about the bottom 35 units of the right 30 (Odin 3 Portal captures). */
  {
    const ImVec2 lo((screen.width - 30.0f) * u, 65.0f * u), hi(w - 1.5f * u, h - 1.5f * u);
    dl->AddRect(lo, hi, IM_COL32(255, 255, 255, 70), 1.5f * u, 0, 0.3f * u);
    const char *name = "the minimap";
    ImFont *font = text != nullptr ? text : ImGui::GetFont();
    const ImVec2 size_px = font->CalcTextSizeA(3.2f * u, FLT_MAX, 0.0f, name);
    dl->AddText(font, 3.2f * u, ImVec2((lo.x + hi.x - size_px.x) * 0.5f, hi.y - size_px.y - 1.5f * u),
                IM_COL32(255, 255, 255, 110), name);
  }
  ImGui::SetCursorPos(ImVec2(0.0f, 0.0f));
  ImGui::InvisibleButton("##canvas", io.DisplaySize);
  const Vec mouse = {io.MousePos.x / u, io.MousePos.y / u};
  if (ImGui::IsItemActivated()) {
    const Control control = pick(layout, screen, mouse);
    editor.selected = control == kNone ? -1 : control;
    editor.dragging = control != kNone;
    if (editor.dragging) {
      const Vec c = centre(layout, screen, control);
      editor.grab = {mouse.x - c.x, mouse.y - c.y};
    }
  }
  if (editor.dragging && ImGui::IsItemActive()) {
    const Vec c = centre(layout, screen, (Control)editor.selected);
    const Vec to = {mouse.x - editor.grab.x, mouse.y - editor.grab.y};
    if (std::fabs(to.x - c.x) > 0.05f || std::fabs(to.y - c.y) > 0.05f) {
      place_at(layout, screen, (Control)editor.selected, to);
      editor.changed = true;
    }
  }
  if (!ImGui::IsItemActive()) {
    editor.dragging = false;
  }
  Look look;
  look.opacity = 0.85f;
  look.font = letters;
  look.selected = editor.selected >= 0 ? editor.selected : (int)kControlCount; /* draws hidden ones too */
  Live live;
  draw(dl, w, h, layout, screen, look, live);
  ImGui::End();

  /* The toolbar steps aside while a control is dragged, so the drop can be seen. */
  if (editor.dragging) {
    return false;
  }
  /* It sits in the middle of the screen, where no control sits by default, or higher or lower
   * when a control has been moved there, so that no control is ever trapped under it. */
  float tools_y = 42.0f;
  for (const float y : {42.0f, 20.0f, 66.0f}) {
    if (!covers(layout, screen, editor.tools, y)) {
      tools_y = y;
      break;
    }
  }
  ImGui::SetNextWindowPos(ImVec2(w * 0.5f, tools_y * u), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
  ImGui::SetNextWindowBgAlpha(0.88f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18.0f * ui_scale, 14.0f * ui_scale));
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10.0f * ui_scale, 10.0f * ui_scale));
  ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(12.0f * ui_scale, 8.0f * ui_scale));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 12.0f * ui_scale);
  ImGui::Begin("##touch_layout_tools", nullptr,
               ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                   ImGuiWindowFlags_AlwaysAutoResize);
  if (text != nullptr) {
    ImGui::PushFont(text);
  }
  if (editor.selected >= 0 && editor.selected < kControlCount) {
    Place &p = layout.place[editor.selected];
    ImGui::Text("%s: %d%%%s", kTitles[editor.selected], (int)std::lround(p.scale * 100.0f),
                p.hidden ? " (hidden)" : "");
    const ImVec2 button(110.0f * ui_scale, 0.0f);
    if (ImGui::Button("Smaller", button)) {
      p.scale = std::max(0.6f, std::round((p.scale - 0.1f) * 10.0f) / 10.0f);
      editor.changed = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Bigger", button)) {
      p.scale = std::min(1.8f, std::round((p.scale + 0.1f) * 10.0f) / 10.0f);
      editor.changed = true;
    }
    ImGui::SameLine();
    if (ImGui::Button(p.hidden ? "Show" : "Hide", button)) {
      p.hidden = !p.hidden;
      editor.changed = true;
    }
  } else {
    ImGui::TextUnformatted("Drag a control to move it, or tap one to resize or hide it.");
  }
  ImGui::Separator();
  const ImVec2 wide(170.0f * ui_scale, 0.0f);
  if (ImGui::Button("Put them all back", wide)) {
    const Style style = layout.style;
    layout = defaults(style);
    editor.selected = -1;
    editor.changed = true;
  }
  ImGui::SameLine();
  /* Android's back (and Escape, and a controller's B) is Done too. */
  if (ImGui::Button("Done", wide) || ImGui::IsKeyPressed(ImGuiKey_Escape, false) ||
      ImGui::IsKeyPressed(ImGuiKey_AppBack, false) || ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false)) {
    done = true;
  }
  if (text != nullptr) {
    ImGui::PopFont();
  }
  editor.tools = {ImGui::GetWindowSize().x / u, ImGui::GetWindowSize().y / u};
  ImGui::End();
  ImGui::PopStyleVar(4);
  return done;
}

} // namespace skies::touch
