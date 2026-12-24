/*
 * The launcher's screen (docs/launcher.md): an animated sky with a ship crossing it, the
 * Eternal logo, the sections of options and the Set Sail button, drawn with Dear ImGui.
 * It draws only; launcher.cpp runs it in aurora's window, and tools/launcher/preview.cpp
 * draws it headless to PNGs.
 */
#pragma once

#include "launcher_model.h"
#include "release_notes.h"

#include "../controls/touch_layout.h"

#include <imgui.h>

#include <cstddef>
#include <string>
#include <vector>

namespace skies::launcher {

struct Fonts {
  ImFont *body = nullptr;    /* Fredoka Medium 17 */
  ImFont *bold = nullptr;    /* Fredoka SemiBold 19 */
  ImFont *small = nullptr;   /* Fredoka Medium 14 */
  ImFont *heading = nullptr; /* IM Fell English SC 25 */
  ImFont *title = nullptr;   /* IM Fell English SC 34 */
};

/* The launcher's two typefaces, as TTF bytes (assets/launcher; the caller keeps them). */
struct FontFiles {
  const void *medium;
  size_t medium_size; /* Fredoka Medium */
  const void *semibold;
  size_t semibold_size; /* Fredoka SemiBold */
  const void *fell;
  size_t fell_size; /* IM FELL English SC */
};

/* How big the launcher draws: 1 is its size in a 1280x720 window. Set it before
 * add_fonts and apply_style, which take it into the fonts' and the style's sizes. */
void set_ui_scale(float scale);
float ui_scale();

/* The size for a window of width x height (in ImGui's units) on a screen whose system asks
 * for content_scale (SDL's display scale over its pixel density: 1 on a desktop monitor,
 * 2.31 on the Odin 2's 7-inch 1080p screen): grown to fill a big window and up to a third
 * past that (where draw goes compact), never past what the system asks, never below 1. */
float ui_scale_for(float width, float height, float content_scale);

/* Adds the launcher's fonts to the atlas, rasterized at `scale` pixels a point (the
 * window's backing scale) and drawn at 1/scale so they stay sharp on a Retina screen. */
Fonts add_fonts(ImFontAtlas *atlas, const FontFiles &files, float scale);

/* The imports, each with a panel under its option's row: the Dreamcast discs' music and
 * textures, and what the game uses of the European and Japanese discs. */
enum class Import { Music, Textures, European, Japanese };

/* An import as the screen shows it (dc_import.h, second_disc_import.h). For the European and
 * Japanese discs only the phase, how far it is, the message and `available` count. */
struct DiscImport {
  enum class Phase { Idle, Running, Done, Failed };
  Phase phase = Phase::Idle;
  int done = 0, total = 0;        /* renders finished, and all of them (songs and stems); for the
                                   * others, how far along it is out of 1000 */
  std::string song;               /* the last one finished, "m0231_0"; what it is doing */
  double seconds = 0.0;           /* since it started */
  std::string message;            /* Done: what came aboard; Failed: why */
  bool available = false;         /* dcaudio is beside the game; for the European and Japanese discs,
                                   * the row's disc is an image that can be imported */
  bool can_choose = true;         /* a file dialog can give the discs (not on Android) */
  std::string hint;               /* where to put the discs, when no dialog can */
  std::vector<std::string> discs; /* Dreamcast discs found where the game looks */
};

/* The Dreamcast soundtrack row's hint (Host::hint) for a folder imported before the
 * opening's song was retimed (dc_import.h, opening_at_dreamcast_tempo). */
inline constexpr const char *kOldOpeningHint =
    "Imported before 1.4.2, so the opening's song runs a little ahead of the scene: import again to get it in time.";

/* The Controls deck as the screen shows it: controller 1's keys and buttons, one row for
 * each of controls.h's SKIES_CONTROL_*. */
struct ControlRow {
  std::string key;              /* the key's name, "" for none */
  std::string button;           /* the controller's button, or what a fixed control is on */
  bool button_settable = false; /* a controller is there and this control takes a button */
};
struct ControlsView {
  std::vector<ControlRow> rows;
  int layout = -1;              /* the keyboard layout the keys are (SKIES_LAYOUT_*), or -1 */
  std::string controller;       /* controller 1's name, "" with none */
  int listening = -1;           /* the row waiting for a key or a button, or -1 */
  bool listening_button = false; /* for a controller's button, not a key */
};

/* What the screen asks of the program running it. */
class Host {
public:
  virtual ~Host() = default;
  /* Opens a file or folder dialog for a path option; the answer is set in the settings
   * when the player picks (State::picked). */
  virtual void pick(const Option &option) = 0;
  /* Opens a folder in the system's file browser. */
  virtual void open_folder(const std::string &path) = 0;
  /* Opens a web page in the system's browser (the Discord button). */
  virtual void open_url(const std::string &url) = 0;
  /* A line on whether a path option's file will do ("" when it has nothing to say), and
   * whether that is good news. */
  virtual std::string status(const Option &option, const Settings &settings, bool *good) = 0;
  /* A quieter line under a path option's status, on something the player may want to do
   * ("" for none): a Dreamcast soundtrack imported before its opening song was retimed. */
  virtual std::string hint(const Option &, const Settings &) { return ""; }
  /* How a path option's value is shown: a file the Android picker gave by its name, not
   * its content:// address. */
  virtual std::string shown_path(const std::string &path) { return path; }
  /* Shader pipelines still compiling (shown as the crew caulking the hull). */
  virtual unsigned shaders_queued() = 0;
  /* The imports: one's state, starting it (from the discs found, or with
   * `choose` from discs the player picks in a file dialog), and stopping it. */
  virtual DiscImport import_state(Import what) = 0;
  virtual void start_import(Import what, bool choose) = 0;
  virtual void cancel_import(Import what) = 0;
  /* The Controls deck: the keys and buttons now; listening on a row for the next key (or a
   * controller's button), which goes on it and is saved; a whole keyboard layout; the
   * controller's own buttons back. capturing() is true while a row listens and until the key
   * or button that answered it is let go, so the launcher's own keys (Escape quits) wait. */
  virtual ControlsView controls() { return {}; }
  virtual void listen(int, bool) {}
  virtual void stop_listening() {}
  virtual bool capturing() { return false; }
  virtual void use_layout(int) {}
  virtual void reset_controller() {}
};

/* The players' Discord server, on the button beside Stay ashore. A permanent invite
 * (Endymion, 2026-12-10). */
inline constexpr const char *kDiscordUrl = "https://discord.gg/zcEmHNqPjn";

/* The port's website, where new versions are announced (What's new; the launcher itself
 * never goes online). */
inline constexpr const char *kWebsiteUrl = "https://www.skieseternal.com";

enum class Result { Stay, Sail, Quit };

struct State {
  Settings settings;
  BaseArgs base;
  int deck = kSetup;
  std::string version;        /* this build's (skies_version: "v1.2.0", or git describe's) */
  std::string whats_new;      /* CHANGELOG.md, the What's new deck's notes */
  std::string scripts_folder; /* the folder whose mods/ the Mods section lists */
  std::vector<Mod> mods;
  bool mods_changed = false;

  ImTextureID logo = 0;
  float logo_width = 0.0f, logo_height = 0.0f;

  double time = 0.0;       /* seconds since the launcher opened */
  double sail_time = -1.0; /* when Set Sail was pressed */
  std::vector<bool> scenes_reached; /* Cutscenes: by scene (scenes.h), whether a save has seen it */
  std::string scene;       /* the scene whose Watch was pressed: the run plays it (--scene) */
  int lookout = 0;         /* the first lookout line */
  bool focus_sail = true;  /* put keyboard and controller focus on Set Sail at the start */
  /* The keyboard's or the controller's focus is on the list of decks, or is being taken to the
   * current one's row, or to the first option in sight. */
  bool walking_decks = false, entering_decks = false, entering_options = false;
  /* Down was pressed in the options, and the focus is being taken to Set Sail. */
  bool leaving_down = false, entering_sail = false;
  /* Left out of the options or right out of the decks was pressed, with the focus on this item. */
  bool crossing = false, crossing_to_options = false;
  unsigned crossing_from = 0;
  Result result = Result::Stay;

  /* Arrange the touch controls (Android's Controls deck; touch_layout.h): while `touch_editing`,
   * the editor fills the window. The layout is read from `touch_layout_path` (touch_layout.txt
   * in the port's folder) as it opens and written back when Done is pressed. */
  std::string touch_layout_path;
  bool touch_editing = false;
  skies::touch::Editor touch_editor;
  skies::touch::Layout touch_layout;
};

/* The style the launcher draws with (rounded, gold on deep blue). */
void apply_style(ImGuiStyle &style);

/* Draws one frame of the launcher between ImGui::NewFrame and ImGui::Render. Sets
 * state.result to Sail once the departure has played, or Quit. */
void draw(State &state, Host &host, const Fonts &fonts);

/* Whether the settings can sail (a disc is chosen, no import running), and if not, why. */
bool can_sail(const State &state, Host &host, std::string *why);

} // namespace skies::launcher
