/*
 * The touch controls' layout (docs/controls.md, "Touch controls"): where each control sits, in
 * which button style, how it is drawn, and the editor that moves and resizes them. Shared by the
 * game's touch controls (touch_controls.cpp) and the launcher (launcher_ui.cpp), so it needs only
 * ImGui and the standard library: the launcher's preview tool builds it as it is.
 *
 * Places are in units of a hundredth of the screen's height, so the pad keeps its size in the
 * hand on any screen shape, measured from the corner each control is anchored to (the nearer
 * one, once the player has moved it). The face buttons are the GameCube's A, B, X and Y in
 * both styles: the GameCube's own arrangement (a big A, B below and left of it, X to its right,
 * Y above it), or a diamond like a Switch's, an Xbox's or a PlayStation's, by position as the port
 * maps those pads (aurora's defaults: bottom A, left B, right X, top Y), still lettered A, B, X
 * and Y (Endymion, 2026-12-20: the layout matters, not the other pads' glyphs).
 */
#pragma once

#include <imgui.h>

#include <cstdint>
#include <string>

namespace skies::touch {

/* The pad's parts. The buttons come first, in the order the hit test prefers on a tie. */
enum Control {
  kA,
  kB,
  kX,
  kY,
  kZ,
  kL,
  kR,
  kStart,
  kFastForward,
  kButtonCount,
  kDpad = kButtonCount,
  kStick,
  kCStick,
  kControlCount,
  kNone = kControlCount,
};

enum Style { kGameCube, kDiamond, kStyleCount };

/* The D-pad's directions. */
enum : uint8_t { kUp = 1, kDown = 2, kLeft = 4, kRight = 8 };

struct Vec {
  float x, y;
};

/* Which edge a place counts from: across, the left, the right or the middle (x then counts
 * right of it); down, the top or the bottom. */
enum Edge : uint8_t { kFromLeft, kFromRight, kFromMiddle };
enum Rise : uint8_t { kFromTop, kFromBottom };

/* A control's place: its middle, `x` units from the `across` edge and `y` from the `down` one,
 * its size against the default, and whether the player hid it. */
struct Place {
  float x, y;
  Edge across;
  Rise down;
  float scale;
  bool hidden;
};

struct Layout {
  Style style = kGameCube;
  Place place[kControlCount];
};

/* The style's own arrangement. */
Layout defaults(Style style);

/* "gamecube", "diamond". */
bool parse_style(const char *name, Style *style);
const char *style_name(Style style);

/* The layout file (touch_layout.txt in the port's folder): lines "<style>.<control> = x y
 * left|right|middle top|bottom scale [hidden]". Missing lines keep the style's defaults; a line that doesn't
 * read is skipped. save rewrites the style's lines and keeps the others' (and the comments). */
Layout load(const std::string &path, Style style);
bool save(const std::string &path, const Layout &layout);

/* The screen as the pad sees it: its width in units (its height is 100), the player's size
 * choice (--touch-size, 1 is medium) and whether the fast-forward button shows. */
struct Screen {
  float width = 177.8f;
  float size = 1.0f;
  bool fast_forward = false;
};

Vec centre(const Layout &layout, const Screen &screen, Control control);
/* A round control's radius, or a box's half-width and half-height (equal for a round one). */
Vec extent(const Layout &layout, const Screen &screen, Control control);
bool round(const Layout &layout, Control control);
bool shown(const Screen &screen, Control control);

/* The button under `at`, or kNone. */
Control button_at(const Layout &layout, const Screen &screen, Vec at);
/* How far `at` is inside a button, as a fraction of its size (1 at its edge, padded). */
float reach(const Layout &layout, const Screen &screen, Control control, Vec at);
bool on_dpad(const Layout &layout, const Screen &screen, Vec at);
/* The D-pad's directions for a finger at `at`: eight round its middle. */
uint8_t dpad_dirs(const Layout &layout, const Screen &screen, Vec at);
/* The stick (kStick or kCStick) a finger landing at `at` takes, or kNone: the side of the screen
 * its home is on, below the top 30 units, off every button and the D-pad. */
Control stick_zone(const Layout &layout, const Screen &screen, Vec at);
/* A stick's ring radius and knob radius. */
float stick_radius(const Layout &layout, const Screen &screen, Control stick);
float knob_radius(const Layout &layout, const Screen &screen, Control stick);

/* What the fingers hold, for drawing. */
struct Live {
  bool held[kControlCount] = {};
  uint8_t dpad = 0;
  Vec ring[2] = {};  /* kStick's and kCStick's ring, while held */
  Vec push[2] = {};  /* -1 to 1 each way, up positive */
};

struct Look {
  float opacity = 0.6f;
  ImFont *font = nullptr; /* the letters (null: ImGui's current font) */
  int selected = -1;      /* the editor's chosen control, outlined */
};

/* Draws the pad into `dl`, over a screen `w` by `h` points. */
void draw(ImDrawList *dl, float w, float h, const Layout &layout, const Screen &screen, const Look &look,
          const Live &live);

/* The editor: the pad over the whole window, each control dragged with the mouse (a finger, in
 * the launcher) and the chosen one made smaller or bigger; Reset puts the style's arrangement
 * back. Returns true once Done is pressed. `changed` is set when anything moved. */
struct Editor {
  int selected = -1;
  bool dragging = false;
  Vec grab = {};
  bool changed = false;
  Vec tools = {}; /* the toolbar's size at the last frame, in units */
};
bool edit(Editor &editor, Layout &layout, const Screen &screen, ImFont *letters, ImFont *text, float ui_scale);

} // namespace skies::touch
