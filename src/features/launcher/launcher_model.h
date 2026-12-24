/*
 * The launcher's model (docs/launcher.md): the options it offers, each tied to the
 * command-line flags it stands for, the choices saved between runs, and the command line
 * they make. Nothing here draws or touches SDL, so the preview tool
 * (tools/launcher/preview.cpp) builds it as is.
 */
#pragma once

#include "../controls/controls.h"

#include <map>
#include <string>
#include <vector>

namespace skies::launcher {

/* The launcher's sections (decks): six under a Moon's colour, then Controls under a ship's
 * wheel, Cutscenes and What's new under compass stars. */
enum Deck { kSetup, kGraphics, kGameplay, kSound, kPrototypes, kMods, kControls, kCutscenes, kNews, kDeckCount };

enum class Kind {
  Toggle, /* "on" or "off" */
  Choice, /* one of `choices` */
  File,   /* a path, empty when unset */
  Folder, /* a path, empty when unset */
};

struct Choice {
  const char *value; /* what the settings file keeps */
  const char *label; /* what the button says */
  const char *args;  /* the flags it stands for, space-separated (none for the default) */
  const char *needs = nullptr; /* an option that must be set for this choice to count, or null */
};

struct Option {
  const char *id;    /* the settings file's key */
  Deck deck;
  Kind kind;
  const char *label;
  const char *help;   /* what it does, plainly, with a little salt */
  const char *flag;   /* Toggle: its flag when on; File and Folder: the flag before the path */
  std::vector<Choice> choices;
  const char *initial; /* the value before anything is saved (the console's way) */
  /* Flags that, given on the command line, decide this option instead (shown locked). */
  std::vector<const char *> owners;
  bool prototype;      /* shows a "prototype" tag */
  const char *needs;   /* an option that must be on (or set) for this one to count, or null */
  const char *off_flag = nullptr; /* Toggle: its flag when off, where the game's own default is on */
  /* Options this one can't be used with: an id ("cel_shade", on in any way) or an id and one
   * of its values ("texture_filter=sharp"). The other way round too: while one of them is on,
   * this one is greyed and makes no flag, and while this one is on, they are (blocker()).
   * "!psx" is one way: this one does nothing while the other is on, so it is greyed then,
   * and never greys the other. */
  std::vector<const char *> clashes = {};
};

/* Whether the game runs on a handheld (Android, a Steam Deck: skies_handheld in
 * src/host/handheld.c), whose screen is wide, is the whole window and is held close:
 * widescreen starts on, and the launcher is laid out bigger with a scrollbar a finger can
 * hold. Set before options() is first read. */
void set_handheld(bool on);
bool handheld();

/* Whether the launcher runs on Android, whose handhelds have tile-based GPUs that pay for
 * every draw in each bin: Fewer draws is what lets smooth motion keep up there
 * (docs/fps.md), so the launcher urges it (advice, below). Set before options() is first
 * read; the preview tool sets it to draw the Android launcher on a desktop. */
void set_android(bool on);
bool android();

/* Whether the chosen disc is the European one (GEAP8P), which holds French, German and
 * Spanish itself (decision 0047), so they need no European disc beside it. The host sets
 * it once it has read the disc's id. */
void set_disc_european(bool on);

/* Reads one saved setting from launcher.ini in `folder` (the port's own folder), or the
 * option's initial value when the file or the line is missing; for main, before aurora
 * starts (the renderer is chosen as aurora opens the window). */
std::string saved_setting(const std::string &folder, const std::string &id);

/* Every option, in the order the decks list them. Adding a flag to the launcher is a row
 * here (and its line in docs/launcher.md). */
const std::vector<Option> &options();

const Option *find(const std::string &id);

/* The launcher's own settings, which make no flag. */
inline constexpr const char *kShowEveryTime = "launcher.every_time";
inline constexpr const char *kShowAllScenes = "launcher.all_scenes"; /* Cutscenes names the ones not reached yet too */
inline constexpr const char *kSeenVersion = "launcher.seen_version"; /* the last version whose notes opened */

struct Settings {
  std::map<std::string, std::string> values;

  std::string get(const Option &option) const;
  std::string get(const std::string &id) const;
  void set(const std::string &id, const std::string &value) { values[id] = value; }
  bool on(const std::string &id) const;

  /* key = value lines; # starts a comment. Unknown keys are kept, so an older build
   * never drops a newer one's choices. */
  bool load(const std::string &path);
  bool save(const std::string &path) const;
};

/* The command line given to the game, split into tokens. */
struct BaseArgs {
  std::vector<std::string> args;
  bool has(const char *flag) const;          /* --flag or --flag=... */
  std::string value(const char *flag) const; /* --flag v or --flag=v */
};

/* Whether the command line decides this option (it names one of its owners). */
bool locked(const Option &option, const BaseArgs &base);

/* Whether the option this one `needs` is on (always, for one that needs nothing). */
bool needs_met(const Option &option, const Settings &settings, const BaseArgs &base);

/* Whether a choice can be made: what it `needs` is set (a choice that needs the European
 * disc also can when the disc itself is European). One that can't is shown greyed, and the
 * option makes no flag while it is the saved one. */
bool choice_met(const Choice &choice, const Settings &settings, const BaseArgs &base);

/* The option that keeps this one from being used, or null: one it clashes with (Option::clashes,
 * either side naming the other) that is on. When both are on, the one listed first in
 * options() wins, so the player can always turn the winner off and free the other. */
const Option *blocker(const Option &option, const Settings &settings, const BaseArgs &base);

/* The same for one of a choice option's choices, where the clash names that value
 * ("cel_shade=lines": while MSAA is on, Ink only is greyed but Bands only is not). A saved
 * choice that is blocked counts as the initial (effective). */
const Option *choice_blocker(const Option &option, const Choice &choice, const Settings &settings,
                             const BaseArgs &base);

/* The option's value as it counts: a saved choice that can't be made (or is blocked) counts
 * as the initial. */
std::string effective(const Option &option, const Settings &settings, const BaseArgs &base);

/* A word of advice shown as a tag beside an option's name, or null. On Android, where
 * Fewer draws starts on, it is marked recommended once turned off, and Smooth motion above
 * 30 with Fewer draws off asks for it: without it a busy scene can't keep up, and the game slows and its sound
 * crackles (docs/fps.md, docs/android.md). `warning` says which of the two it is. */
const char *advice(const Option &option, const Settings &settings, const BaseArgs &base, bool *warning);

/* The flags the settings add to the command line (none for an option the command line
 * decides, nor for one whose `needs` is off or that another blocks). */
std::vector<std::string> settings_args(const Settings &settings, const BaseArgs &base);

/* A mod in the scripts folder's mods/ (docs/modding/enemy-scripts.md, "Load order"). */
struct Mod {
  std::string name;
  bool enabled;
  std::string title;  /* mod.txt's `name:` line, or empty */
  std::string author; /* its `author:` line (who made it), or empty */
  std::string link;   /* its `link:` line (the original's page), or empty */
};

/* The mods in <scripts>/mods, in load order: load_order.txt's list first (enabled), then
 * the other folders (off when the file exists; otherwise on unless named . or _ first, or
 * its mod.txt says `starts: off`, as the bundled mods' do). */
std::vector<Mod> read_mods(const std::string &scripts_folder, bool *has_order_file);

/* Writes <scripts>/mods/load_order.txt listing the enabled mods in order. */
bool write_mods(const std::string &scripts_folder, const std::vector<Mod> &mods);

/* The Controls deck's rows (controls.h's SKIES_CONTROL_*): the GameCube control's name, the
 * group it is listed under, and what it does in the game ("" where that is not known for
 * sure). */
struct ControlLabel {
  const char *name;  /* "A", "Up" */
  const char *group; /* "Buttons", "Stick", "D-pad", "C-stick" */
  const char *what;
};
const ControlLabel &control_label(int control);

/* A keyboard layout's name on its button (controls.h's SKIES_LAYOUT_*). */
const char *layout_label(int layout);

/* Lines the lookout calls down while the launcher is open. */
const std::vector<const char *> &lookout_lines();

} // namespace skies::launcher
