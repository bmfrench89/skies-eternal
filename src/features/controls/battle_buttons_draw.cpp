/*
 * Battle buttons' pictures (docs/controls.md, "Battle buttons"): over the battle's command
 * wheel, each command's button on the outer edge of its gear with its name beside it, so every
 * choice can be read at once, and to the right of the wheel the buttons for going back, the weapon's colour and the status window. A ship battle's wheel has the same, and its turn grid
 * the button of each round a command can be given. battle_buttons.c reads them.
 *
 * The pictures are the ones on whatever the player last pressed: the controller's own labels
 * (A, Cross, RB, R1) wherever the player has put each control, the keyboard's keys, or the
 * GameCube's names while the touch controls show.
 */

#include "battle_buttons.h"

#include <aurora/imgui.h>
#include <dolphin/pad.h>

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gamepad.h>
#include <SDL3/SDL_keyboard.h>

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <string>

extern "C" {
#include "../language/language.h"
#include "../options/options.h"
#include "platform.h"
extern const unsigned char skies_launcher_fredoka_medium_ttf[];
extern const unsigned long skies_launcher_fredoka_medium_ttf_size;
}

#define MODULE "skies::battlebuttons"

namespace {

/* The kind of thing the player last pressed. */
enum class Device { Unknown, Pad, Keyboard };
Device device = Device::Unknown;

ImFont *font;

} // namespace

extern "C" {

/* The last thing pressed, from the window's events (vi.c). */
void skies_battle_buttons_event(const union SDL_Event *event) {
  if (!skies_battle_buttons()) {
    return;
  }
  if (event->type == SDL_EVENT_KEY_DOWN) {
    device = Device::Keyboard;
  } else if (event->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN ||
             (event->type == SDL_EVENT_GAMEPAD_AXIS_MOTION && std::abs((int)event->gaxis.value) > 16000)) {
    device = Device::Pad;
  }
}

/* Adds the launcher's font at a size the buttons' letters are sharp at, while no frame holds
 * ImGui's font atlas (main.c, beside skies_touch_prepare). */
void skies_battle_buttons_prepare(void) {
  if ((!skies_battle_buttons() && !skies_battle_bar() && !skies_options_available()) || font != nullptr) {
    return;
  }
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
  static const ImWchar kLatin[] = {0x20, 0x7E, 0xA0, 0xFF, 0};
  font = atlas->AddFontFromMemoryTTF(const_cast<unsigned char *>(skies_launcher_fredoka_medium_ttf),
                                     (int)skies_launcher_fredoka_medium_ttf_size, 48.0f, &config, kLatin);
}

} // extern "C"

namespace {

enum class Shape { Letter, Cross, Circle, Square, Triangle, Dpad, Menu, Wide };

struct Glyph {
  Shape shape = Shape::Letter;
  std::string text;
  ImU32 ink = IM_COL32(255, 255, 255, 255);
  bool key = false;
};

constexpr ImU32 kGreen = IM_COL32(122, 214, 92, 255), kRed = IM_COL32(255, 104, 92, 255),
                kBlue = IM_COL32(96, 172, 255, 255), kYellow = IM_COL32(255, 212, 70, 255),
                kPink = IM_COL32(240, 150, 210, 255), kWhite = IM_COL32(245, 247, 250, 255);

int dpad_arm(int control) {
  return control >= SKIES_CONTROL_DPAD_UP && control <= SKIES_CONTROL_DPAD_RIGHT ? control - SKIES_CONTROL_DPAD_UP : -1;
}

Glyph letter(const char *text, ImU32 ink) { return {Shape::Letter, text, ink, false}; }
Glyph wide(const std::string &text, bool key = false) { return {Shape::Wide, text, kWhite, key}; }

/* The GameCube's own names: the touch controls' pad, or a scripted run with no device. */
Glyph gamecube_glyph(int control) {
  if (dpad_arm(control) >= 0) {
    return {Shape::Dpad, "", kWhite, false};
  }
  switch (control) {
  case SKIES_CONTROL_A:
    return letter("A", kGreen);
  case SKIES_CONTROL_B:
    return letter("B", kRed);
  case SKIES_CONTROL_X:
    return letter("X", kWhite);
  case SKIES_CONTROL_Y:
    return letter("Y", kWhite);
  case SKIES_CONTROL_Z:
    return letter("Z", IM_COL32(180, 160, 255, 255));
  default:
    return wide("Start");
  }
}

Glyph key_glyph(int control) {
  const int scancode = skies_controls_key(control);
  switch (scancode) {
  case SDL_SCANCODE_RETURN:
    return wide("Enter", true);
  case SDL_SCANCODE_ESCAPE:
    return wide("Esc", true);
  case SDL_SCANCODE_BACKSPACE:
    return wide("Bksp", true);
  default:
    break;
  }
  const char *name = scancode > 0 ? SDL_GetScancodeName((SDL_Scancode)scancode) : "";
  return wide(name != nullptr && name[0] != '\0' ? name : "?", true);
}

/* A controller's button by what is printed on it, wherever the player has put the control. */
Glyph pad_glyph(int control, SDL_Gamepad *pad, SDL_GamepadType type, bool as_type) {
  const int button = skies_controls_button(control);
  const bool playstation = type == SDL_GAMEPAD_TYPE_PS3 || type == SDL_GAMEPAD_TYPE_PS4 || type == SDL_GAMEPAD_TYPE_PS5;
  const bool nintendo = type == SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO ||
                        type == SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR;
  if (button < 0) {
    return gamecube_glyph(control);
  }
  switch (as_type ? SDL_GetGamepadButtonLabelForType(type, (SDL_GamepadButton)button)
                  : SDL_GetGamepadButtonLabel(pad, (SDL_GamepadButton)button)) {
  case SDL_GAMEPAD_BUTTON_LABEL_A:
    return letter("A", nintendo ? kWhite : kGreen);
  case SDL_GAMEPAD_BUTTON_LABEL_B:
    return letter("B", nintendo ? kWhite : kRed);
  case SDL_GAMEPAD_BUTTON_LABEL_X:
    return letter("X", nintendo ? kWhite : kBlue);
  case SDL_GAMEPAD_BUTTON_LABEL_Y:
    return letter("Y", nintendo ? kWhite : kYellow);
  case SDL_GAMEPAD_BUTTON_LABEL_CROSS:
    return {Shape::Cross, "", kBlue, false};
  case SDL_GAMEPAD_BUTTON_LABEL_CIRCLE:
    return {Shape::Circle, "", kRed, false};
  case SDL_GAMEPAD_BUTTON_LABEL_SQUARE:
    return {Shape::Square, "", kPink, false};
  case SDL_GAMEPAD_BUTTON_LABEL_TRIANGLE:
    return {Shape::Triangle, "", kGreen, false};
  default:
    break;
  }
  switch (button) {
  case SDL_GAMEPAD_BUTTON_SOUTH:
    return letter("A", kGreen);
  case SDL_GAMEPAD_BUTTON_EAST:
    return letter("B", kRed);
  case SDL_GAMEPAD_BUTTON_WEST:
    return letter("X", kBlue);
  case SDL_GAMEPAD_BUTTON_NORTH:
    return letter("Y", kYellow);
  case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:
    return wide(playstation ? "L1" : nintendo ? "L" : "LB");
  case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:
    return wide(playstation ? "R1" : nintendo ? "R" : "RB");
  case SDL_GAMEPAD_BUTTON_LEFT_STICK:
    return wide(playstation ? "L3" : "LS");
  case SDL_GAMEPAD_BUTTON_RIGHT_STICK:
    return wide(playstation ? "R3" : "RS");
  case SDL_GAMEPAD_BUTTON_START:
    return nintendo ? letter("+", kWhite) : Glyph{Shape::Menu, "", kWhite, false};
  case SDL_GAMEPAD_BUTTON_BACK:
    return nintendo ? letter("-", kWhite) : wide("Back");
  case SDL_GAMEPAD_BUTTON_DPAD_UP:
  case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
  case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
  case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
    return {Shape::Dpad, "", kWhite, false};
  default:
    return wide("?");
  }
}

/* Which arm of a D-pad picture is lit: the button's, which the player may have moved. */
int lit_arm(int control, bool on_pad) {
  const int button = on_pad ? skies_controls_button(control) : -1;
  if (button >= SDL_GAMEPAD_BUTTON_DPAD_UP && button <= SDL_GAMEPAD_BUTTON_DPAD_RIGHT) {
    return button - SDL_GAMEPAD_BUTTON_DPAD_UP;
  }
  return dpad_arm(control);
}

struct Pictures {
  SDL_Gamepad *pad = nullptr;
  bool keyboard = false;
  bool gamecube = false;
  SDL_GamepadType as = SDL_GAMEPAD_TYPE_UNKNOWN; /* the connected controller, drawn as this one */

  Pictures() {
    /* For captures: keyboard, gamecube, or the connected controller drawn as another's. */
    static const char *const forced = std::getenv("SKIES_BATTLE_BUTTONS");
    if (forced != nullptr) {
      as = std::strcmp(forced, "xbox") == 0          ? SDL_GAMEPAD_TYPE_XBOXONE
           : std::strcmp(forced, "playstation") == 0 ? SDL_GAMEPAD_TYPE_PS5
           : std::strcmp(forced, "switch") == 0      ? SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO
                                                     : SDL_GAMEPAD_TYPE_UNKNOWN;
      keyboard = std::strcmp(forced, "keyboard") == 0;
      gamecube = !keyboard && as == SDL_GAMEPAD_TYPE_UNKNOWN;
      return;
    }
    if (skies_touch_shown()) {
      gamecube = true;
      return;
    }
    if (const s32 index = PADGetIndexForPort(0); index >= 0) {
      pad = PADGetSDLGamepadForIndex((u32)index);
    }
    keyboard = device == Device::Keyboard || pad == nullptr;
  }

  Glyph of(int control) const {
    const bool as_type = as != SDL_GAMEPAD_TYPE_UNKNOWN;
    return gamecube   ? gamecube_glyph(control)
           : keyboard ? key_glyph(control)
                      : pad_glyph(control, pad, as_type ? as : SDL_GetGamepadType(pad), as_type);
  }
};

ImU32 faded(ImU32 c, float alpha) {
  const unsigned a = (unsigned)((float)(c >> IM_COL32_A_SHIFT) * alpha);
  return (c & ~IM_COL32_A_MASK) | (a << IM_COL32_A_SHIFT);
}

/* Draws a button's picture, `r` its half height, with its middle at `at`; returns its half
 * width. With measure, only that. */
float picture(ImDrawList *dl, const Glyph &g, int arm, ImVec2 at, float r, float alpha, bool measure = false) {
  ImFont *f = font != nullptr ? font : ImGui::GetFont();
  const float text_size = g.shape == Shape::Wide ? r * 1.35f : r * 1.65f;
  const ImVec2 text = g.text.empty() ? ImVec2(0.0f, 0.0f) : f->CalcTextSizeA(text_size, FLT_MAX, 0.0f, g.text.c_str());
  const float half = g.shape == Shape::Wide ? std::max(r, text.x * 0.5f + r * 0.45f) : r;
  if (measure) {
    return half;
  }
  const ImU32 plate = faded(IM_COL32(18, 22, 32, 240), alpha), ink = faded(g.ink, alpha);
  const ImU32 rim = faded(IM_COL32(236, 214, 160, 255), alpha), shade = faded(IM_COL32(0, 0, 0, 130), alpha);
  const float line = std::max(1.0f, r * 0.14f);

  if (g.shape == Shape::Dpad) {
    const float t = r * 0.36f;
    dl->AddCircleFilled(at, r + line, shade, 32);
    dl->AddCircleFilled(at, r, plate, 32);
    dl->AddCircle(at, r, rim, 32, line);
    const float e = r * 0.74f;
    const ImU32 dull = faded(IM_COL32(120, 128, 144, 255), alpha);
    dl->AddRectFilled(ImVec2(at.x - t * 0.7f, at.y - e), ImVec2(at.x + t * 0.7f, at.y + e), dull);
    dl->AddRectFilled(ImVec2(at.x - e, at.y - t * 0.7f), ImVec2(at.x + e, at.y + t * 0.7f), dull);
    static const float kDirection[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}}; /* up, down, left, right */
    if (arm >= 0 && arm < 4) {
      const float dx = kDirection[arm][0], dy = kDirection[arm][1];
      const ImVec2 tip(at.x + dx * r * 0.86f, at.y + dy * r * 0.86f);
      const ImVec2 base(at.x + dx * r * 0.18f, at.y + dy * r * 0.18f);
      const float w = r * 0.46f;
      dl->AddTriangleFilled(tip, ImVec2(base.x - dy * w, base.y + dx * w), ImVec2(base.x + dy * w, base.y - dx * w),
                            faded(kYellow, alpha));
    }
    return half;
  }

  if (g.shape == Shape::Wide) {
    const float round = g.key ? r * 0.35f : r * 0.7f;
    const ImVec2 lo(at.x - half, at.y - r), hi(at.x + half, at.y + r);
    dl->AddRectFilled(ImVec2(lo.x - line, lo.y - line), ImVec2(hi.x + line, hi.y + line), shade, round);
    dl->AddRectFilled(lo, hi, plate, round);
    dl->AddRect(lo, hi, rim, round, 0, line);
  } else {
    dl->AddCircleFilled(at, r + line, shade, 32);
    dl->AddCircleFilled(at, r, plate, 32);
    dl->AddCircle(at, r, rim, 32, line);
  }
  const float s = r * 0.46f, stroke = std::max(1.5f, r * 0.2f);
  switch (g.shape) {
  case Shape::Cross:
    dl->AddLine(ImVec2(at.x - s, at.y - s), ImVec2(at.x + s, at.y + s), ink, stroke);
    dl->AddLine(ImVec2(at.x + s, at.y - s), ImVec2(at.x - s, at.y + s), ink, stroke);
    break;
  case Shape::Circle:
    dl->AddCircle(at, s * 1.1f, ink, 24, stroke);
    break;
  case Shape::Square:
    dl->AddRect(ImVec2(at.x - s, at.y - s), ImVec2(at.x + s, at.y + s), ink, 0.0f, 0, stroke);
    break;
  case Shape::Triangle:
    dl->AddTriangle(ImVec2(at.x, at.y - s * 1.2f), ImVec2(at.x + s * 1.15f, at.y + s * 0.8f),
                    ImVec2(at.x - s * 1.15f, at.y + s * 0.8f), ink, stroke);
    break;
  case Shape::Menu:
    for (int i = -1; i <= 1; ++i) {
      const float y = at.y + (float)i * r * 0.34f;
      dl->AddLine(ImVec2(at.x - s, y), ImVec2(at.x + s, y), ink, std::max(1.0f, r * 0.15f));
    }
    break;
  default:
    dl->AddText(f, text_size, ImVec2(at.x - text.x * 0.5f, at.y - text.y * 0.5f), ink, g.text.c_str());
    break;
  }
  return half;
}

struct Words {
  const char *code;
  const char *commands[SKIES_BATTLE_COMMANDS]; /* Focus, Magic, S-Move, Attack, Guard, Items, Run */
  const char *special, *back, *weapon, *status;
  const char *ship[SKIES_SHIP_COMMANDS]; /* Run, Items, Guard, Attack, Magic, Focus, special cannon, crew */
};
/* The commands' names as each language's disc has them, in the wheel's middle, where they are
 * pictures. The launcher's font has no kana, so Japanese reads the English. */
constexpr Words kWords[] = {
    {"en", {"Focus", "Magic", "S-Move", "Attack", "Guard", "Item", "Run"}, "Crew Sp.", "Back", "Weapon", "Status",
     {"Run", "Item", "Guard", "Attack", "Magic", "Focus", "S-Cannon", "Crew"}},
    {"fr",
     {"Focus", "Magie", "Attaq.S", "Attaque", "Garde", "Article", "Fuite"},
     "Capitaine", "Retour", "Arme", "\xC3\x89tat",
     {"Fuite", "Article", "Garde", "Attaque", "Magie", "Focus", "S-Canon", "\xC3\x89quipage"}},
    {"de",
     {"Fokus", "Magie", "SuperZug", "Angriff", "Schutz", "Objekt", "Rennen"},
     "Kapit\xC3\xA4n", "Zur\xC3\xBC" "ck", "Waffe", "Status",
     {"Rennen", "Objekt", "Schutz", "Angriff", "Magie", "Fokus", "S-Kanone", "Crew"}},
    {"es",
     {"Enfoque", "Magia", "S\xC3\xBAperM", "Ataque", "Guardia", "Objeto", "Huida"},
     "Capit\xC3\xA1n", "Atr\xC3\xA1s", "Arma", "Estado",
     {"Huida", "Objeto", "Guardia", "Ataque", "Magia", "Enfoque", "Ca\xC3\xB1\xC3\xB3n-S", "Equipo"}},
};

const Words &words() {
  const char *code = skies_language_code();
  for (const Words &w : kWords) {
    if (code != nullptr && std::strcmp(code, w.code) == 0) {
      return w;
    }
  }
  return kWords[0];
}

/* The wheel's middle and its gears' distance from it (title_text_radial_layout). */
constexpr float kWheelX = 102.0f, kWheelY = 381.0f;

/* The ship battle's turn grid (ship_grid_panel_draw_cells): a square for each round and member. */
constexpr float kGridX = 250.0f, kGridY = 109.0f, kGridCell = 25.0f;

} // namespace

/* The battle bar's (battle_bar_draw.cpp), which has the same words and letters. */
ImFont *skies_battle_font(void) { return font != nullptr ? font : ImGui::GetFont(); }

extern "C" const char *skies_battle_word(int which) {
  const Words &w = words();
  return which == SKIES_WORD_SPECIAL  ? w.special
         : which == SKIES_WORD_BACK   ? w.back
         : which == SKIES_WORD_WEAPON ? w.weapon
                                      : w.commands[std::clamp(which, 0, SKIES_BATTLE_COMMANDS - 1)];
}

extern "C" const char *skies_ship_word(int place) { return words().ship[std::clamp(place, 0, SKIES_SHIP_COMMANDS - 1)]; }

/* The turn grid, as a command is given its round: on each round it can have, that round's button.
 * Rounds the command covers now show its icon, so there the button is a small one in the corner. */
static void draw_grid(const BattleGrid &grid, float left, float top, float scale) {
  ImDrawList *dl = ImGui::GetBackgroundDrawList();
  const Pictures pictures;
  const bool on_pad = !pictures.keyboard && !pictures.gamecube;
  for (int round = 0; round < SKIES_GRID_ROUNDS; ++round) {
    if (grid.buttons[round] == nullptr) {
      continue;
    }
    const int control = grid.buttons[round]->control;
    const Glyph glyph = pictures.of(control);
    const bool covered = round >= grid.first && round <= grid.last;
    float radius = covered ? 5.5f : 9.0f;
    const float widest = covered ? 9.0f : 11.5f;
    const float half = picture(dl, glyph, -1, ImVec2(), radius, 1.0f, true);
    radius *= std::min(1.0f, widest / half); /* a key's name fits its square */
    float x = kGridX + kGridCell * ((float)round + 0.5f), y = kGridY + kGridCell * ((float)grid.member + 0.5f);
    if (covered) {
      x += kGridCell * 0.5f - std::min(half, widest) - 0.5f;
      y += kGridCell * 0.5f - radius - 0.5f;
    }
    picture(dl, glyph, lit_arm(control, on_pad), ImVec2(left + x * scale, top + y * scale), radius * scale, 1.0f);
  }
}

/*
 * skies_battle_buttons_draw (port; --battle-buttons, called before each present, vi.c).
 * Game: none.
 * In: the wheel as its task last drew it (skies_battle_buttons_wheel, or a ship battle's,
 *   skies_battle_buttons_ship_wheel); the ship battle's grid (skies_battle_buttons_rounds).
 * Out: none.
 * Side effects: while the command wheel takes input, draws each command's button on the outer
 *   edge of its gear and its name beside that (A and a gold name on the selected one; faint
 *   where the command can't be chosen), and to the right of the wheel the buttons
 *   for going back, the weapon's colour and the status window. While the grid asks for a round,
 *   draws each round's button on its square.
 */
extern "C" void skies_battle_buttons_draw(void) {
  const BattleWheel *shown = skies_battle_buttons_shown();
  const BattleGrid *grid = skies_battle_buttons_grid();
  if (shown == nullptr && grid == nullptr) {
    return;
  }
  const ImGuiIO &io = ImGui::GetIO();
  if (io.DisplaySize.x <= 0.0f || io.DisplaySize.y <= 0.0f) {
    return;
  }
  /* The game's 640x480 screen: the largest 4:3 in the window, in its middle. */
  const float scale = std::min(io.DisplaySize.x / 640.0f, io.DisplaySize.y / 480.0f);
  const float left = (io.DisplaySize.x - 640.0f * scale) * 0.5f, top = (io.DisplaySize.y - 480.0f * scale) * 0.5f;
  if (grid != nullptr) {
    draw_grid(*grid, left, top, scale);
  }
  if (shown == nullptr) {
    return;
  }
  const BattleWheel &wheel = *shown;
  auto place = [&](float x, float y) { return ImVec2(left + x * scale, top + y * scale); };
  ImDrawList *dl = ImGui::GetBackgroundDrawList();
  const Pictures pictures;
  const bool on_pad = !pictures.keyboard && !pictures.gamecube;

  const Words &w = words();
  ImFont *f = font != nullptr ? font : ImGui::GetFont();

  constexpr float kRadius = 9.0f, kGear = 17.0f, kSelectedGear = 33.0f, kEdge = 2.0f;
  constexpr float kName = 12.0f, kPlate = 16.0f, kPad = 5.0f, kGap = 2.5f, kTop = 287.0f;
  auto name_width = [&](const char *name) {
    return f->CalcTextSizeA(kName * scale, FLT_MAX, 0.0f, name).x / scale + 2.0f * kPad;
  };
  int final_gear = 0;
  for (int i = 0; i < wheel.count; ++i) {
    final_gear = wheel.there[i] ? i : final_gear;
  }
  for (int i = 0; i < wheel.count; ++i) {
    if (!wheel.there[i]) {
      continue;
    }
    const bool selected = i == wheel.selection;
    int control = selected ? SKIES_CONTROL_A : -1;
    for (int b = 0; b < wheel.button_count; ++b) {
      const BattleButton &s = wheel.buttons[b];
      if (control < 0 && s.command == i) {
        control = s.control;
      }
    }
    const float alpha = wheel.ready[i] ? 1.0f : 0.5f;
    const float dx = wheel.x[i] - kWheelX, dy = wheel.y[i] - kWheelY;
    const float reach = std::max(1.0f, std::sqrt(dx * dx + dy * dy));
    const float out = (reach + (selected ? kSelectedGear : kGear)) / reach;
    /* Attack has no button of its own while another command has A: its name alone. */
    const Glyph glyph = control >= 0 ? pictures.of(control) : Glyph{};
    const float half = control >= 0 ? picture(dl, glyph, -1, ImVec2(), kRadius * scale, 1.0f, true) / scale : 0.0f;
    const float edge = kEdge - left / scale; /* the window's, in the game's units */
    /* At the wheel's foot there is only room beside the button: it stands a little to the left,
     * for its name to end before the next gear's button, and further on a ship's fuller wheel. */
    const bool foot = dy > 60.0f && dx >= 0.0f && dx < 25.0f;
    const float foot_x = wheel.ship && i != final_gear ? 67.0f : 79.0f;
    const float x = foot ? foot_x + half + wheel.shift : std::max(half + edge, kWheelX + dx * out + wheel.shift);
    /* kTop keeps the topmost button's name under the party's panel. */
    const float y = std::clamp(kWheelY + dy * out, kTop, 480.0f - kRadius - kEdge);
    if (control >= 0) {
      picture(dl, glyph, lit_arm(control, on_pad), place(x, y), kRadius * scale, alpha);
    }

    /* The name: right of the button on the wheel's right side and foot, above it on the left
     * and at the top, where the window's edge or the next gear is in the way; left of it at the
     * lower left, if it fits. */
    const char *name = wheel.ship ? w.ship[i] : i == SKIES_BATTLE_RUN && wheel.special ? w.special : w.commands[i];
    const float width = name_width(name);
    float name_x = x + half + kGap, name_y = y;
    /* Nothing is to the left of the first command at the foot, nor of a ship's last. */
    if (dx < 0.0f || (foot && (i == 0 || (wheel.ship && i == final_gear)))) {
      const float beside = x - half - kGap - width;
      if (dy > 60.0f && beside >= edge) {
        name_x = beside;
      } else {
        name_x = std::max(edge, x - width * 0.5f);
        name_y = y - (control >= 0 ? kRadius + kGap + kPlate * 0.5f : 0.0f);
      }
    }
    const ImVec2 lo = place(name_x, name_y - kPlate * 0.5f), hi = place(name_x + width, name_y + kPlate * 0.5f);
    const float round = 4.0f * scale, line = std::max(1.0f, 0.8f * scale);
    dl->AddRectFilled(lo, hi, faded(IM_COL32(18, 22, 32, 225), alpha), round);
    dl->AddRect(lo, hi, faded(selected ? kYellow : IM_COL32(96, 112, 136, 255), alpha), round, 0, line);
    dl->AddText(f, kName * scale, ImVec2(lo.x + kPad * scale, (lo.y + hi.y - kName * scale) * 0.5f),
                faded(selected ? kYellow : kWhite, alpha), name);
  }

  /* What else the buttons do here: clear of the longest name wherever the wheel has turned. */
  float extras_x = 0.0f;
  for (int i = 0; i < wheel.count; ++i) {
    extras_x = std::max(extras_x, name_width(wheel.ship ? w.ship[i] : w.commands[i]));
  }
  extras_x += 212.0f;
  struct Extra {
    int control;
    const char *word;
    bool shown;
  };
  const Extra extras[] = {
      {SKIES_CONTROL_DPAD_LEFT, w.back, wheel.back != 0},
      {SKIES_CONTROL_DPAD_RIGHT, w.weapon, wheel.colour != 0 && !wheel.ship},
      {SKIES_CONTROL_START, w.status, !wheel.ship},
  };
  constexpr float kSmall = 7.0f;
  const float size = 13.0f * scale;
  float y = 466.0f;
  for (int i = 2; i >= 0; --i) {
    if (!extras[i].shown) {
      continue;
    }
    const Glyph glyph = pictures.of(extras[i].control);
    const float half = picture(dl, glyph, -1, ImVec2(), kSmall * scale, 1.0f, true);
    ImVec2 at = place(extras_x + wheel.shift, y);
    at.x += half;
    picture(dl, glyph, lit_arm(extras[i].control, on_pad), at, kSmall * scale, 1.0f);
    const ImVec2 corner(at.x + half + 4.0f * scale, at.y - size * 0.5f);
    dl->AddText(f, size, ImVec2(corner.x + scale, corner.y + scale), IM_COL32(0, 0, 0, 200), extras[i].word);
    dl->AddText(f, size, corner, kWhite, extras[i].word);
    y -= 18.0f;
  }
}
