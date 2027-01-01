/*
 * Touch controls (docs/controls.md, "Touch controls"): a GameCube pad drawn over the game on a
 * touch screen, for phones and tablets with no controller. A port feature with no console
 * counterpart. Where each control sits, and how it is drawn, is touch_layout.cpp's.
 *
 * The left thumb has the main stick: a finger anywhere on the stick's half of the screen (off
 * the buttons and the D-pad, below the top row) takes it, the stick's ring jumping under the
 * finger unless the finger landed on the ring, and the stick goes back home when the finger
 * lifts. The C-stick (the camera's turn on foot, the ship's climb, the battle camera) works the
 * same way on its half. The D-pad rolls between its eight directions under a finger that
 * started on it. A finger slides from one button to another without lifting. With Fast-forward
 * while held on (--fast-forward), a ">>" button holds it. --touch-style gamecube|diamond picks
 * the face buttons' arrangement, and the launcher's Arrange the touch controls moves, resizes
 * and hides them (touch_layout.txt in the port's folder).
 *
 * --touch-controls auto (Android's default) shows the pad when the game starts with no
 * controller connected, hides it the moment a controller or the keyboard is used, and brings it
 * back at the next touch (that touch only shows it, so nothing is pressed blind). on always
 * shows it; off (the desktop's default) never does. --touch-size small|medium|large scales it
 * and --touch-opacity <percent> sets how much it shows.
 *
 * vi.c hands every window event to skies_touch_event (on the game thread, from aurora's event
 * poll), and PADRead (src/sdk/pad.c) adds what the fingers hold to controller 1 through
 * skies_touch_pad, first, before --press, --replay-pad and the overlays that take the pad, so a
 * --record-pad recording of a touch session replays the same with a controller. A button tapped
 * and let go between two of the game's reads (30 a second) is still read once: each press is
 * latched until the next read. L and R press their analog triggers as a keyboard's key does
 * (aurora's 180), and a stick reaches 127 at its ring's edge, as a controller's does (the game
 * clamps the main stick to its run, 72).
 *
 * Only a touch screen counts (SDL's direct touch devices): a Mac's trackpad also reports
 * fingers, at their place on the pad. SKIES_TOUCH_MOUSE=1 lets the left mouse button stand in
 * for one finger, to try the pad on a desktop.
 */

#include "touch_layout.h"

#include <aurora/aurora.h>
#include <aurora/imgui.h>
#include <dolphin/pad.h>

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gamepad.h>
#include <SDL3/SDL_touch.h>
#include <SDL3/SDL_video.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>

extern "C" {
#include "../dialogue/auto_advance.h"
#include "../options/options.h"
#include "platform.h"
extern const unsigned char skies_launcher_fredoka_medium_ttf[];
extern const unsigned long skies_launcher_fredoka_medium_ttf_size;
}

#define MODULE "skies::touch"

namespace {

using namespace skies::touch;

enum class Mode { Off, Auto, On };

#ifdef __ANDROID__
Mode mode = Mode::Auto;
#else
Mode mode = Mode::Off;
#endif
Style style = kGameCube;
float size_scale = 1.0f;
float opacity = 0.6f;
bool mouse_finger; /* SKIES_TOUCH_MOUSE=1 */
Layout layout = defaults(kGameCube);

bool visible;
bool visibility_decided; /* auto: whether a controller was there is read at the first event or read */

constexpr uint16_t kButtonBits[kButtonCount] = {
    PAD_BUTTON_A, PAD_BUTTON_B, PAD_BUTTON_X, PAD_BUTTON_Y, PAD_TRIGGER_Z, PAD_TRIGGER_L, PAD_TRIGGER_R,
    PAD_BUTTON_START, 0, /* fast-forward is the port's, read by fast_forward.cpp */
};

uint16_t dpad_bits(uint8_t dirs) {
  return (uint16_t)(((dirs & kUp) ? PAD_BUTTON_UP : 0) | ((dirs & kDown) ? PAD_BUTTON_DOWN : 0) |
                    ((dirs & kLeft) ? PAD_BUTTON_LEFT : 0) | ((dirs & kRight) ? PAD_BUTTON_RIGHT : 0));
}

Screen screen() {
  Screen s;
  SDL_Window *window = aurora_get_window();
  int w = 0, h = 0;
  if (window != nullptr && SDL_GetWindowSize(window, &w, &h) && w > 0 && h > 0) {
    s.width = 100.0f * (float)w / (float)h;
  }
  s.size = size_scale;
  s.fast_forward = skies_fast_forward_hold_speed() > 1;
  return s;
}

struct Finger {
  bool used;
  SDL_FingerID id;
  Control control;
  Vec at;
};

constexpr int kFingers = 10;
Finger fingers[kFingers];
Vec ring[2]; /* each stick's ring, while a finger holds it */
Vec stick_at[2];
bool latched[kButtonCount]; /* pressed since the game's last read */
uint8_t latched_dpad;

int stick_index(Control control) { return control == kStick ? 0 : 1; }

void release_all() {
  for (Finger &f : fingers) {
    f.used = false;
  }
}

void decide_visibility() {
  if (visibility_decided) {
    return;
  }
  visibility_decided = true;
  visible = mode == Mode::On || (mode == Mode::Auto && !SDL_HasGamepad());
  skies_log(SKIES_LOG_INFO, MODULE, "touch controls %s (%s, %s)", visible ? "shown" : "hidden",
            mode == Mode::On ? "always" : (SDL_HasGamepad() ? "a controller is connected" : "no controller"),
            style_name(style));
}

void hide(const char *why) {
  if (!visible || mode != Mode::Auto) {
    return;
  }
  visible = false;
  release_all();
  skies_log(SKIES_LOG_INFO, MODULE, "touch controls hidden: %s", why);
}

Finger *finger_for(SDL_FingerID id) {
  for (Finger &f : fingers) {
    if (f.used && f.id == id) {
      return &f;
    }
  }
  return nullptr;
}

bool held(Control control) {
  for (const Finger &f : fingers) {
    if (f.used && f.control == control) {
      return true;
    }
  }
  return false;
}

void finger_down(SDL_FingerID id, Vec at) {
  if (finger_for(id) != nullptr) {
    return;
  }
  Finger *slot = nullptr;
  for (Finger &f : fingers) {
    if (!f.used) {
      slot = &f;
      break;
    }
  }
  if (slot == nullptr) {
    return;
  }
  slot->used = true;
  slot->id = id;
  slot->at = at;
  slot->control = kNone;
  if (!visible) {
    visible = true; /* this touch only shows the pad */
    skies_log(SKIES_LOG_INFO, MODULE, "touch controls shown");
    return;
  }
  const Screen s = screen();
  const Control button = button_at(layout, s, at);
  if (button != kNone) {
    slot->control = button;
    latched[button] = true;
    return;
  }
  /* --auto-dialogue's own button, after the pad's: a player may have moved one of those there. */
  if (skies_auto_dialogue_button_at(at.x / s.width, at.y / 100.0f)) {
    skies_auto_dialogue_tap();
    return;
  }
  if (on_dpad(layout, s, at)) {
    slot->control = kDpad;
    latched_dpad |= dpad_dirs(layout, s, at);
    return;
  }
  const Control stick = stick_zone(layout, s, at);
  if (stick == kNone || held(stick)) {
    return;
  }
  const int i = stick_index(stick);
  slot->control = stick;
  const Vec home = centre(layout, s, stick);
  const float r = stick_radius(layout, s, stick);
  const float dx = at.x - home.x, dy = at.y - home.y;
  if (dx * dx + dy * dy <= r * r) {
    ring[i] = home; /* on the ring: push from where it is */
  } else {
    /* Elsewhere the ring comes under the finger, kept on the screen. */
    ring[i].x = std::clamp(at.x, r + 1.0f, s.width - r - 1.0f);
    ring[i].y = std::clamp(at.y, r + 1.0f, 100.0f - r - 1.0f);
  }
  stick_at[i] = at;
}

void finger_moved(SDL_FingerID id, Vec at) {
  Finger *f = finger_for(id);
  if (f == nullptr) {
    return;
  }
  f->at = at;
  const Screen s = screen();
  if (f->control == kStick || f->control == kCStick) {
    stick_at[stick_index(f->control)] = at;
  } else if (f->control == kDpad) {
    latched_dpad |= dpad_dirs(layout, s, at);
  } else if (f->control < kButtonCount) {
    /* A finger on a button slides onto the next one, and lets go once well off it. A finger
     * that only showed the pad, or landed on nothing, presses nothing until it lifts. */
    const Control button = button_at(layout, s, at);
    if (button != kNone && button != f->control) {
      f->control = button;
      latched[button] = true;
    } else if (button == kNone && reach(layout, s, f->control, at) > 1.8f) {
      f->control = kNone;
    }
  }
}

void finger_up(SDL_FingerID id) {
  Finger *f = finger_for(id);
  if (f != nullptr) {
    f->used = false;
  }
}

/* A finger's place, from SDL's 0 to 1 across the window, in units. */
Vec to_units(float x, float y) { return {x * screen().width, y * 100.0f}; }

/* The held buttons, and the D-pad's directions. */
uint16_t held_bits(uint8_t *dirs) {
  uint16_t bits = 0;
  uint8_t d = 0;
  const Screen s = screen();
  for (const Finger &f : fingers) {
    if (!f.used) {
      continue;
    }
    if (f.control < kButtonCount) {
      bits |= kButtonBits[f.control];
    } else if (f.control == kDpad) {
      d |= dpad_dirs(layout, s, f.at);
    }
  }
  if (dirs != nullptr) {
    *dirs = d;
  }
  return bits | dpad_bits(d);
}

/* A stick's push, -1 to 1 each way (up positive), from the finger's place in its ring. */
Vec stick_push(Control stick) {
  if (!held(stick)) {
    return {0.0f, 0.0f};
  }
  const int i = stick_index(stick);
  const float r = stick_radius(layout, screen(), stick);
  float dx = (stick_at[i].x - ring[i].x) / r, dy = -(stick_at[i].y - ring[i].y) / r;
  const float length = std::sqrt(dx * dx + dy * dy);
  if (length > 1.0f) {
    dx /= length;
    dy /= length;
  }
  return {dx, dy};
}

/* Puts a stick's push on a pad's axes where it is further over than the controller's. */
void push_axes(Vec push, s8 *x_axis, s8 *y_axis) {
  const long x = std::lround(push.x * 127.0f), y = std::lround(push.y * 127.0f);
  if (x * x + y * y > (long)*x_axis * *x_axis + (long)*y_axis * *y_axis) {
    *x_axis = (s8)x;
    *y_axis = (s8)y;
  }
}

ImFont *label_font;

void read_layout() {
  const char *folder = skies_user_folder();
  layout = folder != nullptr ? load(std::string(folder) + "/touch_layout.txt", style) : defaults(style);
}

} // namespace

extern "C" {

int skies_touch_controls_set(const char *value) {
  if (std::strcmp(value, "on") == 0) {
    mode = Mode::On;
  } else if (std::strcmp(value, "off") == 0) {
    mode = Mode::Off;
  } else if (std::strcmp(value, "auto") == 0) {
    mode = Mode::Auto;
  } else {
    return 0;
  }
  return 1;
}

int skies_touch_size_set(const char *value) {
  if (std::strcmp(value, "small") == 0) {
    size_scale = 0.85f;
  } else if (std::strcmp(value, "medium") == 0) {
    size_scale = 1.0f;
  } else if (std::strcmp(value, "large") == 0) {
    size_scale = 1.15f;
  } else {
    return 0;
  }
  return 1;
}

int skies_touch_opacity_set(int percent) {
  if (percent < 10 || percent > 100) {
    return 0;
  }
  opacity = (float)percent / 100.0f;
  return 1;
}

int skies_touch_style_set(const char *value) {
  const auto before = style;
  if (!parse_style(value, &style)) {
    return 0;
  }
  if (label_font != nullptr && style != before) {
    read_layout(); /* while playing: each style has its own arrangement */
  }
  return 1;
}

/*
 * skies_touch_prepare (port; touch controls).
 * Game: none.
 * In: --touch-controls (on, or auto, Android's default), --touch-style, and touch_layout.txt in
 *   the port's folder.
 * Out: none.
 * Side effects: reads the player's layout for the style; adds the launcher's Fredoka to ImGui's
 *   font atlas at 64 pixels for the buttons' letters (ImGui's own font is a 13-pixel bitmap
 *   that blurs when drawn that big), while no frame holds the atlas (main.c calls it beside
 *   skies_dialogue_log_prepare). Reads SKIES_TOUCH_MOUSE.
 * Confirmed: Odin 3 Portal, 2026-12-20.
 */
void skies_touch_prepare(void) {
  const char *mouse = std::getenv("SKIES_TOUCH_MOUSE");
  mouse_finger = mouse != nullptr && std::strcmp(mouse, "1") == 0;
  if ((mode == Mode::Off && !skies_options_available()) || label_font != nullptr) {
    return;
  }
  read_layout();
  ImFontAtlas *atlas = ImGui::GetIO().Fonts;
  if (atlas->Locked) {
    skies_log(SKIES_LOG_WARNING, MODULE, "the font atlas is in use: the buttons use ImGui's font");
    return;
  }
  if (atlas->Fonts.empty()) {
    atlas->AddFontDefault(); /* stays the first font, which the other overlays use */
  }
  ImFontConfig config;
  config.FontDataOwnedByAtlas = false; /* compiled-in bytes */
  config.PixelSnapH = false;
  static const ImWchar kAscii[] = {0x20, 0x7E, 0};
  label_font = atlas->AddFontFromMemoryTTF(const_cast<unsigned char *>(skies_launcher_fredoka_medium_ttf),
                                           (int)skies_launcher_fredoka_medium_ttf_size, 64.0f, &config, kAscii);
}

/*
 * skies_touch_event (port; touch controls).
 * Game: none.
 * In: event, a window event from aurora's poll (vi.c, the game thread).
 * Out: none.
 * Side effects: follows the touch screen's fingers onto the pad's controls, latching each press
 *   until the next skies_touch_pad; under auto, a controller's button or stick, or a key, hides
 *   the pad and lets go of everything, and a touch shows it again.
 * Confirmed: Odin 3 Portal, 2026-12-20.
 */
void skies_touch_event(const union SDL_Event *event) {
  if (mode == Mode::Off) {
    return;
  }
  decide_visibility();
  switch (event->type) {
  case SDL_EVENT_FINGER_DOWN:
  case SDL_EVENT_FINGER_MOTION:
  case SDL_EVENT_FINGER_UP:
  case SDL_EVENT_FINGER_CANCELED: {
    if (SDL_GetTouchDeviceType(event->tfinger.touchID) != SDL_TOUCH_DEVICE_DIRECT) {
      return; /* a trackpad */
    }
    const Vec at = to_units(event->tfinger.x, event->tfinger.y);
    if (event->type == SDL_EVENT_FINGER_DOWN) {
      finger_down(event->tfinger.fingerID, at);
    } else if (event->type == SDL_EVENT_FINGER_MOTION) {
      finger_moved(event->tfinger.fingerID, at);
    } else {
      finger_up(event->tfinger.fingerID);
    }
    break;
  }
  case SDL_EVENT_MOUSE_BUTTON_DOWN:
  case SDL_EVENT_MOUSE_BUTTON_UP:
  case SDL_EVENT_MOUSE_MOTION: {
    SDL_Window *window = aurora_get_window();
    int w = 0, h = 0;
    if (!mouse_finger || event->motion.which == SDL_TOUCH_MOUSEID || window == nullptr ||
        !SDL_GetWindowSize(window, &w, &h) || w <= 0 || h <= 0) {
      return;
    }
    constexpr SDL_FingerID kMouse = (SDL_FingerID)-2;
    if (event->type == SDL_EVENT_MOUSE_MOTION) {
      if ((event->motion.state & SDL_BUTTON_LMASK) != 0) {
        finger_moved(kMouse, to_units(event->motion.x / (float)w, event->motion.y / (float)h));
      }
    } else if (event->button.button == SDL_BUTTON_LEFT) {
      if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        finger_down(kMouse, to_units(event->button.x / (float)w, event->button.y / (float)h));
      } else {
        finger_up(kMouse);
      }
    }
    break;
  }
  case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
    hide("a controller's button");
    break;
  case SDL_EVENT_GAMEPAD_AXIS_MOTION:
    /* A stick pushed well over, or a trigger pulled: not a resting stick's drift. */
    if (std::abs((int)event->gaxis.value) > 16000) {
      hide("a controller's stick");
    }
    break;
  case SDL_EVENT_KEY_DOWN:
    /* Android's back gesture and the volume keys come as keys too, and are not playing. */
    if (event->key.scancode != SDL_SCANCODE_AC_BACK && event->key.scancode != SDL_SCANCODE_VOLUMEUP &&
        event->key.scancode != SDL_SCANCODE_VOLUMEDOWN && event->key.scancode != SDL_SCANCODE_MUTE) {
      hide("a key");
    }
    break;
  default:
    break;
  }
}

/*
 * skies_touch_pad (port; touch controls, from PADRead).
 * Game: none.
 * In: pad, controller 1 as aurora read it.
 * Out: 1 while the pad is shown (controller 1 then reads as connected), else 0.
 * Side effects: adds the held and latched buttons to pad->button (L and R with their triggers
 *   at 180, as a key presses them), and each stick's push where it is further over than the
 *   controller's; clears the latches.
 * Confirmed: Odin 3 Portal, 2026-12-20.
 */
int skies_touch_pad(struct PADStatus *pad) {
  if (mode == Mode::Off) {
    return 0;
  }
  decide_visibility();
  const int shown = skies_touch_pad_peek(pad);
  /* The fast-forward latch is read by skies_touch_fast_forward_held, a tick at a time too. */
  const bool fast_forward = shown != 0 && latched[kFastForward];
  std::memset(latched, 0, sizeof(latched));
  latched[kFastForward] = fast_forward;
  latched_dpad = 0;
  return shown;
}

/*
 * skies_touch_pad_peek (port; touch controls, for skies_pad_now between two ticks).
 * Game: none.
 * In: pad, controller 1 as aurora read it.
 * Out: as skies_touch_pad.
 * Side effects: on pad, as skies_touch_pad; the latches stay for the game's own read.
 * Confirmed: read from code.
 */
int skies_touch_pad_peek(struct PADStatus *pad) {
  if (mode == Mode::Off || !visible) {
    return 0;
  }
  if (pad->err != PAD_ERR_NONE) {
    std::memset(pad, 0, sizeof(*pad));
    pad->err = PAD_ERR_NONE;
  }
  uint16_t bits = held_bits(nullptr) | dpad_bits(latched_dpad);
  for (int c = 0; c < kButtonCount; ++c) {
    if (latched[c]) {
      bits |= kButtonBits[c];
    }
  }
  pad->button |= bits;
  if (bits & PAD_TRIGGER_L) {
    pad->triggerLeft = std::max<u8>(pad->triggerLeft, 180);
  }
  if (bits & PAD_TRIGGER_R) {
    pad->triggerRight = std::max<u8>(pad->triggerRight, 180);
  }
  push_axes(stick_push(kStick), &pad->stickX, &pad->stickY);
  push_axes(stick_push(kCStick), &pad->substickX, &pad->substickY);
  return 1;
}

int skies_touch_shown(void) { return mode != Mode::Off && visible; }

int skies_touch_fast_forward_held(void) {
  if (mode == Mode::Off || !visible) {
    return 0;
  }
  const bool on = held(kFastForward) || latched[kFastForward];
  latched[kFastForward] = false;
  return on;
}

/*
 * skies_touch_draw (port; touch controls).
 * Game: none.
 * In: the fingers (skies_touch_event).
 * Out: none.
 * Side effects: draws the pad on ImGui's background list (under the port's own overlays, over
 *   the game), each control brighter while a finger holds it.
 * Confirmed: Odin 3 Portal, 2026-12-20.
 */
void skies_touch_draw(void) {
  if (mode == Mode::Off || skies_background_mode()) {
    return;
  }
  decide_visibility();
  if (!visible) {
    return;
  }
  const ImGuiIO &io = ImGui::GetIO();
  if (io.DisplaySize.x <= 0.0f || io.DisplaySize.y <= 0.0f) {
    return;
  }
  Live live;
  for (int c = 0; c < kControlCount; ++c) {
    live.held[c] = held((Control)c);
  }
  held_bits(&live.dpad);
  for (Control stick : {kStick, kCStick}) {
    const int i = stick_index(stick);
    live.ring[i] = ring[i];
    live.push[i] = stick_push(stick);
  }
  Look look;
  look.opacity = opacity;
  look.font = label_font;
  draw(ImGui::GetBackgroundDrawList(), io.DisplaySize.x, io.DisplaySize.y, layout, screen(), look, live);
}

} // extern "C"
