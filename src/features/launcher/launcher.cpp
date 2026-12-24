/*
 * The launcher (docs/launcher.md): when the game starts without --disc (a double-click,
 * or Android, where there is no command line) or with --launcher, it opens in the game's
 * own window before anything of the game runs, and turns the player's choices into the
 * command line the game then starts with, exactly as if it had been typed. The choices
 * are kept in launcher.ini in the port's own folder (SDL's pref path, beside the scripts
 * folder), and a soft reset restarts the process with the command line the launcher made,
 * so the launcher shows once a session.
 *
 * The screen itself is launcher_ui.cpp and the options launcher_model.cpp; this file is
 * the host side: aurora's frame loop, SDL's file dialogs, the settings file, finding the
 * font, checking the disc, the Dreamcast music import (dc_import.cpp) and handing the
 * command line back to main.
 */

#include "dc_import.h"
#include "second_disc_import.h"
#include "launcher_model.h"
#include "launcher_ui.h"

#include "../scenes/scenes.h"

#include <aurora/aurora.h>
#include <aurora/dvd.h>
#include <aurora/event.h>
#include <aurora/gfx.h>
#include <aurora/imgui.h>
#include <dolphin/pad.h>
#include <imgui_internal.h>

#include <SDL3/SDL.h>

#ifdef __ANDROID__
#include <jni.h>
#endif

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <type_traits>
#include <vector>

#define MODULE "skies::launcher"

#include "../language/disc_import.h"
#include "../language/disc_source.h"

extern "C" {
#include "platform.h"
extern const unsigned char skies_eternal_logo_png[];
extern const unsigned long skies_eternal_logo_png_size;
extern const unsigned char skies_launcher_fredoka_medium_ttf[];
extern const unsigned long skies_launcher_fredoka_medium_ttf_size;
extern const unsigned char skies_launcher_fredoka_semibold_ttf[];
extern const unsigned long skies_launcher_fredoka_semibold_ttf_size;
extern const unsigned char skies_launcher_fell_ttf[];
extern const unsigned long skies_launcher_fell_ttf_size;
extern const unsigned char skies_changelog_md[];
extern const unsigned long skies_changelog_md_size;
extern const char skies_version[];
}

extern "C" void skies_launcher_save_setting(const char *id, const char *value); /* below */

namespace fs = std::filesystem;
using namespace skies::launcher;

namespace {

Fonts g_fonts;

std::string pref_folder() {
  const char *own = skies_user_folder();
  return own != nullptr ? own : "";
}

/* Paths are UTF-8 std::strings throughout; C++20's u8path and u8string traffic in
 * char8_t, so these convert at the filesystem calls. */
fs::path to_path(const std::string &path) { return fs::path(std::u8string(path.begin(), path.end())); }

std::string from_path(const fs::path &path) {
  const std::u8string text = path.u8string();
  return std::string(text.begin(), text.end());
}

bool is_file(const std::string &path) {
  std::error_code error;
  return !path.empty() && fs::is_regular_file(to_path(path), error);
}

/* A file the Android file picker gave: a content:// address, which SDL opens (and so
 * aurora's disc reader and the font loader, which read through SDL) but the filesystem
 * calls don't (docs/android.md). */
bool is_document(const std::string &path) { return path.rfind("content://", 0) == 0; }

/* Whether a file option's file is there to read: a picked document that still opens (the
 * player may have deleted it, or taken the grant away), or a file on disk. */
bool readable(const std::string &path) {
  if (!is_document(path)) {
    return is_file(path);
  }
  SDL_IOStream *io = SDL_IOFromFile(path.c_str(), "rb");
  if (io == nullptr) {
    return false;
  }
  SDL_CloseIO(io);
  return true;
}

#ifdef __ANDROID__
/* SkiesActivity's static methods (platforms/android), called from the game's thread. One
 * taking a string or nothing and answering a string, a boolean or nothing. */
template <typename Answer> Answer call_activity(const char *method, const char *signature, const char *argument) {
  auto *env = static_cast<JNIEnv *>(SDL_GetAndroidJNIEnv());
  auto activity = static_cast<jobject>(SDL_GetAndroidActivity());
  Answer answer{};
  if (env == nullptr || activity == nullptr) {
    return answer;
  }
  jclass type = env->GetObjectClass(activity);
  jstring text = argument != nullptr ? env->NewStringUTF(argument) : nullptr;
  jmethodID id = env->GetStaticMethodID(type, method, signature);
  if (id != nullptr) {
    if constexpr (std::is_same_v<Answer, std::string>) {
      auto result = static_cast<jstring>(argument != nullptr ? env->CallStaticObjectMethod(type, id, text)
                                                             : env->CallStaticObjectMethod(type, id));
      if (result != nullptr && !env->ExceptionCheck()) {
        if (const char *chars = env->GetStringUTFChars(result, nullptr)) {
          answer = chars;
          env->ReleaseStringUTFChars(result, chars);
        }
      }
      if (result != nullptr) {
        env->DeleteLocalRef(result);
      }
    } else if constexpr (std::is_same_v<Answer, bool>) {
      answer = env->CallStaticBooleanMethod(type, id) != JNI_FALSE;
    } else {
      env->CallStaticVoidMethod(type, id);
    }
  }
  if (env->ExceptionCheck()) {
    env->ExceptionClear();
    skies_log(SKIES_LOG_WARNING, MODULE, "SkiesActivity.%s threw", method);
  }
  if (text != nullptr) {
    env->DeleteLocalRef(text);
  }
  env->DeleteLocalRef(type);
  env->DeleteLocalRef(activity);
  return answer;
}

struct Nothing {};

/* A picked document's name as the system's picker shows it, or "" when its provider won't say. */
std::string document_name(const std::string &address) {
  return call_activity<std::string>("documentName", "(Ljava/lang/String;)Ljava/lang/String;", address.c_str());
}

/* The path on the device of a picked document, or "" when it has none (a cloud app's). */
std::string document_path(const std::string &address) {
  return call_activity<std::string>("documentPath", "(Ljava/lang/String;)Ljava/lang/String;", address.c_str());
}

/* Whether the game may read any file by path: Android's All files access. Folders, a
 * Dolphin card and the Dreamcast discs are read by path, so picking them needs it. */
bool all_files_access() { return call_activity<bool>("allFilesAccess", "()Z", nullptr); }
#endif

/* Where the GameCube font may already be: beside the game, in the folder it started
 * from, or in Dolphin's GC folder, where Dolphin keeps the copy it dumps. */
std::vector<std::pair<std::string, const char *>> font_candidates() {
  std::vector<std::pair<std::string, const char *>> out;
  out.push_back({pref_folder() + "font_western.bin", "Found in the game's own folder."});
  out.push_back({"font_western.bin", "Found in the folder the game started from."});
  if (const char *base = SDL_GetBasePath()) {
    out.push_back({std::string(base) + "font_western.bin", "Found beside the game."});
  }
  const char *dolphin = "Found in Dolphin's GC folder.";
  if (const char *home = SDL_GetUserFolder(SDL_FOLDER_HOME)) {
    std::string h = home;
    out.push_back({h + "Library/Application Support/Dolphin/GC/font_western.bin", dolphin});
    out.push_back({h + ".local/share/dolphin-emu/GC/font_western.bin", dolphin});
    out.push_back({h + ".dolphin-emu/GC/font_western.bin", dolphin});
    out.push_back({h + ".var/app/org.DolphinEmu.dolphin-emu/data/dolphin-emu/GC/font_western.bin", dolphin});
  }
#ifndef __APPLE__
  /* Dolphin's folder in Documents (Windows, and some Linux setups). Not on the Mac, where
   * Dolphin never uses it and merely looking in Documents makes macOS ask the player to
   * let the app see that folder, on the launcher's first start (docs/macos.md). */
  if (const char *documents = SDL_GetUserFolder(SDL_FOLDER_DOCUMENTS)) {
    out.push_back({std::string(documents) + "Dolphin Emulator/GC/font_western.bin", dolphin});
  }
#endif
  if (const char *appdata = SDL_getenv("APPDATA")) {
    out.push_back({std::string(appdata) + "/Dolphin Emulator/GC/font_western.bin", dolphin});
  }
  return out;
}

/* The disc images in a folder, by name. With `named`, only those whose file name says
 * Skies of Arcadia ("arcadia", any case), for a folder that holds other games' discs. */
std::vector<std::string> discs_in(const std::string &folder, bool named) {
  static const char *const extensions[] = {".iso", ".gcm", ".rvz", ".ciso", ".gcz", ".wbfs", ".nfs"};
  std::vector<std::string> found;
  std::error_code error;
  for (const auto &entry : fs::directory_iterator(to_path(folder), error)) {
    if (!entry.is_regular_file(error)) {
      continue;
    }
    std::string extension = from_path(entry.path().extension());
    std::string name = from_path(entry.path().filename());
    auto lower = [](std::string &text) {
      std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return (char)std::tolower(c); });
    };
    lower(extension);
    lower(name);
    if (named && name.find("arcadia") == std::string::npos) {
      continue;
    }
    for (const char *wanted : extensions) {
      if (extension == wanted) {
        found.push_back(from_path(entry.path()));
      }
    }
  }
  std::sort(found.begin(), found.end());
  return found;
}

#if defined(__linux__) && !defined(__ANDROID__)
/* A Steam Deck emulation setup's folders for one system's discs (roms/gc, roms/dreamcast),
 * as they exist: EmuDeck's Emulation folder in the home folder, then on each microSD card or
 * drive SteamOS mounts under /run/media, in name order. Both spellings, Emulation and
 * emulation: an OLED Deck's EmuDeck on its microSD card had the lowercase one, with
 * ~/emulation linking to it (2026-12-08). Each folder once, though a case-insensitive card
 * or the link answers to two names. */
std::vector<std::string> emulation_folders(const char *system) {
  std::vector<std::string> roots;
  if (const char *home = SDL_GetUserFolder(SDL_FOLDER_HOME)) {
    roots.push_back(home);
  }
  std::error_code error;
  std::vector<std::string> media;
  for (const char *mounts : {"/run/media", "/run/media/deck"}) {
    for (const auto &entry : fs::directory_iterator(mounts, error)) {
      media.push_back(from_path(entry.path()) + "/");
    }
  }
  std::sort(media.begin(), media.end());
  roots.insert(roots.end(), media.begin(), media.end());
  std::vector<std::string> folders;
  std::vector<fs::path> seen;
  for (const std::string &root : roots) {
    for (const char *name : {"Emulation", "emulation"}) {
      std::string folder = root + name + "/roms/" + system;
      fs::path real = fs::canonical(to_path(folder), error);
      if (error || !fs::is_directory(real, error) ||
          std::find(seen.begin(), seen.end(), real) != seen.end()) {
        continue;
      }
      seen.push_back(real);
      folders.push_back(folder);
    }
  }
  return folders;
}
#endif

/* A disc image the player has put where the game can find it: the first by name in the
 * port's own folder (on Android, the way to give the game its disc without the file
 * picker) or beside the game (an unpacked download), else
 * one named for Skies of Arcadia in a Steam Deck emulation setup's GameCube folder
 * (EmuDeck's ~/Emulation/roms/gc, on the Deck or on its microSD card, which SteamOS mounts
 * under /run/media: emulation_folders). The same choice every time. */
std::string found_disc() {
  std::vector<std::pair<std::string, bool>> folders = {{pref_folder(), false}};
  if (const char *base = SDL_GetBasePath()) {
    folders.push_back({base, false});
  }
#if defined(__linux__) && !defined(__ANDROID__)
  for (const std::string &folder : emulation_folders("gc")) {
    folders.push_back({folder, true});
  }
#endif
  for (const auto &[folder, named] : folders) {
    std::vector<std::string> found = discs_in(folder, named);
    if (!found.empty()) {
      return found.front();
    }
  }
  return std::string();
}

/* Where Dreamcast discs may be, for the music import: the port's own folder (where an
 * Android player copies them; any .chd or .gdi there counts), beside the game, the folder
 * of the GameCube disc, and a Steam Deck emulation setup's Dreamcast folder (EmuDeck's
 * ~/Emulation/roms/dreamcast, on the Deck or its microSD card), where only those named for
 * Skies of Arcadia count. */
std::vector<std::pair<std::string, bool>> dreamcast_folders(const std::string &gamecube_disc) {
  std::vector<std::pair<std::string, bool>> folders = {{pref_folder(), true}};
  if (const char *base = SDL_GetBasePath()) {
    folders.push_back({base, false});
  }
  if (!gamecube_disc.empty() && !is_document(gamecube_disc)) {
    folders.push_back({from_path(to_path(gamecube_disc).parent_path()), false});
  }
#if defined(__linux__) && !defined(__ANDROID__)
  for (const std::string &folder : emulation_folders("dreamcast")) {
    folders.push_back({folder, false});
  }
#endif
  return folders;
}

/* The ids a disc dialog's answer comes back under: the Dreamcast discs to import, and what
 * from. */
const char *const kDreamcastDiscs = "#dreamcast-discs";
const char *const kDreamcastTextureDiscs = "#dreamcast-texture-discs";

/* The font row's line when no font is chosen (or it is switched off). */
const char *const kBuiltInFont = "Using the built-in font, a free look-alike from Dolphin. Nothing to do here.";

class AuroraHost : public Host {
public:
  /* A dialog's answer, set from SDL's callback (which may run on another thread). */
  struct Pick {
    std::string id;
    std::string path;
    std::vector<std::string> more; /* the rest of a multiple choice */
  };
  std::mutex lock;
  std::vector<Pick> picks;
  DreamcastImport dc_import;
  DreamcastTextures dc_textures;
  SecondDiscImport eu_import{SKIES_DISC_EU};
  SecondDiscImport jp_import{SKIES_DISC_JP};
  std::string eu_disc, jp_disc;             /* those rows' discs, as of the last take_picks */
  std::map<std::string, int> import_versions; /* path -> skies_disc_import_version */
  std::string gamecube_disc;               /* the disc chosen, whose folder may hold the Dreamcast's */
  std::vector<std::string> dreamcast_discs; /* found, as of dreamcast_scanned */
  Uint64 dreamcast_scanned = 0;
  std::map<std::string, bool> disc_checked; /* path -> whether aurora opened it */
  std::map<std::string, bool> font_checked; /* path -> whether it reads as the console's font */
  std::map<std::string, std::string> document_names; /* content:// address -> its name */
  std::map<std::string, std::string> notes; /* option id -> what its row says until the next pick */
  /* The Dreamcast soundtrack's folder as last checked for an opening song at the
   * Dreamcast's own tempo, its manifest's time then, and the answer. */
  std::string opening_checked;
  fs::file_time_type opening_checked_time{};
  bool opening_old = false;
#ifdef __ANDROID__
  std::string folder_pending;  /* the folder option the system's folder picker is open for */
  std::string access_for;      /* the option waiting on All files access, picked once it is on */
  std::optional<Import> access_for_import; /* the Dreamcast discs' picker waits on it, for this */
#endif
  std::string found_font, found_font_where;
  bool dvd_open = false;

  /* A dialog's request, and the callback that files its answer (SDL may call it on
   * another thread). */
  struct Request {
    AuroraHost *host;
    std::string id;
  };
  static void SDLCALL picked(void *data, const char *const *files, int) {
    auto *request = static_cast<Request *>(data);
    if (files == nullptr) {
      skies_log(SKIES_LOG_WARNING, MODULE, "the file dialog failed: %s", SDL_GetError());
    } else if (files[0] != nullptr) {
      Pick pick{request->id, files[0], {}};
      for (int i = 1; files[i] != nullptr; ++i) {
        pick.more.push_back(files[i]);
      }
      std::lock_guard<std::mutex> guard(request->host->lock);
      request->host->picks.push_back(pick);
    }
    delete request;
  }

  void pick(const Option &option) override {
    notes.erase(option.id);
#ifdef __ANDROID__
    /* The disc and the font are read through their content:// addresses; the rest by path
     * (docs/android.md, "Folders, saves and Dreamcast discs"), which needs All files access
     * first. Android's settings page for it opens; the picker follows when the player is back
     * with it on (take_picks). */
    const std::string id = option.id;
    if (id != "disc" && id != "font" && id != "eu_disc" && id != "jp_disc") {
      if (!all_files_access()) {
        access_for = id;
        notes[id] = "Turn on All files access for Skies Eternal, then come back: the picker opens.";
        call_activity<Nothing>("askAllFilesAccess", "()V", nullptr);
        return;
      }
      if (option.kind == Kind::Folder) {
        folder_pending = id;
        if (!call_activity<bool>("pickFolder", "()Z", nullptr)) {
          folder_pending.clear();
        }
        return;
      }
    }
#endif
    auto *request = new Request{this, option.id};
    SDL_Window *window = aurora_get_window();
    if (option.kind == Kind::Folder) {
      SDL_ShowOpenFolderDialog(picked, request, window, nullptr, false);
    } else if (std::string(option.id) == "disc" || std::string(option.id) == "eu_disc" ||
               std::string(option.id) == "jp_disc") {
      static const SDL_DialogFileFilter filters[] = {
          {"GameCube disc images", "iso;gcm;rvz;ciso;gcz;wbfs;nfs"},
          {"All files", "*"},
      };
      static const SDL_DialogFileFilter second[] = {
          {"GameCube disc images and imported discs", "iso;gcm;rvz;ciso;gcz;wbfs;nfs;skiesdisc"},
          {"All files", "*"},
      };
      SDL_ShowOpenFileDialog(picked, request, window, std::string(option.id) == "disc" ? filters : second, 2, nullptr,
                             false);
    } else if (std::string(option.id) == "font") {
      static const SDL_DialogFileFilter filters[] = {{"GameCube font", "bin"}, {"All files", "*"}};
      SDL_ShowOpenFileDialog(picked, request, window, filters, 2, nullptr, false);
    } else if (std::string(option.id) == "import_card") {
      static const SDL_DialogFileFilter filters[] = {{"Dolphin memory cards and saves", "raw;gcp;gci"},
                                                     {"All files", "*"}};
      SDL_ShowOpenFileDialog(picked, request, window, filters, 2, nullptr, false);
    } else {
      SDL_ShowOpenFileDialog(picked, request, window, nullptr, 0, nullptr, false);
    }
  }

  void open_folder(const std::string &path) override {
    std::error_code error;
    fs::create_directories(to_path(path), error);
    std::string url = "file://" + path;
    if (!SDL_OpenURL(url.c_str())) {
      skies_log(SKIES_LOG_WARNING, MODULE, "could not open %s: %s", path.c_str(), SDL_GetError());
    }
  }

  void open_url(const std::string &url) override {
    /* SDL hands it to the system: the default browser, or on Android an ACTION_VIEW
     * intent (the Discord app when it is installed). */
    if (!SDL_OpenURL(url.c_str())) {
      skies_log(SKIES_LOG_WARNING, MODULE, "could not open %s: %s", url.c_str(), SDL_GetError());
    }
  }

  /* Whether the image at `path` is the disc with game id `id`, checked once a path. It is read
   * through SDL as the disc is, so a content:// address does. */
  bool is_disc(const char *id, const std::string &path) {
    const std::string key = std::string(id) + ":" + path;
    auto it = disc_checked.find(key);
    if (it == disc_checked.end()) {
      it = disc_checked.emplace(key, readable(path) && skies_disc_check(id, path.c_str())).first;
    }
    return it->second;
  }

  /* The version of the import at `path`, 0 for a disc image; read once a path. */
  int import_version(const std::string &path) {
    auto it = import_versions.find(path);
    if (it == import_versions.end()) {
      it = import_versions.emplace(path, skies_disc_import_version(path.c_str())).first;
    }
    return it->second;
  }

  std::string status(const Option &option, const Settings &settings, bool *good) override {
    std::string id = option.id;
    std::string path = settings.get(option);
    if (id == "disc") {
      /* The European disc holds French, German and Spanish itself (decision 0047), so the Text
       * language row offers them without a second disc. */
      set_disc_european(!path.empty() && is_disc(SKIES_DISC_EU, path));
    }
    if (auto note = notes.find(id); note != notes.end()) {
      *good = false;
      return note->second;
    }
    /* The font is optional: without one, the game uses the free stand-in built into it. */
    if (id == "font" && (path.empty() || settings.get("font.use") == "off")) {
      *good = true;
      return kBuiltInFont;
    }
    if (path.empty()) {
      *good = false;
#ifdef __ANDROID__
      /* The picker works; copying the file into the app's folder does too. */
      if (id == "disc") {
        return "Choose it on this device, or copy it into " + pref_folder() + " (adb push, or a computer's "
               "USB file transfer) and open the game again.";
      }
#else
      /* On a Steam Deck the picker may not show in Game Mode: say where the game looks. */
      if (skies_steam_deck() && id == "disc") {
        return "Copy it into " + pref_folder() + " or Emulation/roms/gc (EmuDeck's), or pick it in Desktop Mode.";
      }
#endif
      return "";
    }
    if (id == "disc") {
      if (import_version(path) != 0) {
        *good = false;
        return "This is an imported disc: it holds only what the game borrows. Choose a full disc image to play from.";
      }
      auto it = disc_checked.find(path);
      if (it == disc_checked.end()) {
        /* Opening it is the check main makes too; close it again so main opens it fresh. */
        bool opened = readable(path) && aurora_dvd_open(path.c_str());
        if (opened) {
          aurora_dvd_close();
        }
        it = disc_checked.emplace(path, opened).first;
      }
      *good = it->second;
      return it->second ? "Aboard: the disc opens." : "This doesn't open as a GameCube disc image.";
    }
    if (id == "eu_disc") {
      *good = is_disc(SKIES_DISC_EU, path);
      return *good ? import_version(path) != 0 ? "Aboard: the European disc, imported." : "Aboard: the European disc opens."
                   : "This isn't Skies of Arcadia Legends from Europe (GEAP8P).";
    }
    if (id == "jp_disc") {
      *good = is_disc(SKIES_DISC_JP, path);
      return *good ? import_version(path) != 0 ? "Aboard: the Japanese disc, imported." : "Aboard: the Japanese disc opens."
                   : "This isn't Eternal Arcadia Legends for the GameCube (GEAJ8P).";
    }
    if (option.kind == Kind::File) {
      /* Only the discs and the font are read through SDL; the rest want a path, which a
       * file in a cloud app doesn't have. */
      if (is_document(path) && id != "font") {
        *good = false;
        return "This file has no path the game can read: choose one on this device or its microSD card.";
      }
      *good = readable(path);
      if (!*good) {
        return id == "font" ? "There's no file here any more: the game will use its built-in font instead."
                            : "There's no file here any more.";
      }
      if (id == "font") {
        auto it = font_checked.find(path);
        if (it == font_checked.end()) {
          it = font_checked.emplace(path, skies_font_check(path.c_str()) != 0).first;
        }
        *good = it->second;
        if (!it->second) {
          return "This isn't a GameCube font: the game will use its built-in one instead.";
        }
        return path == found_font ? found_font_where : "Aboard.";
      }
      return "Aboard.";
    }
    std::error_code error;
    if (!fs::is_directory(to_path(path), error)) {
      *good = false;
#ifdef __ANDROID__
      if (path.rfind(pref_folder(), 0) != 0 && !all_files_access()) {
        return "Skies Eternal needs All files access to read this folder: press Choose folder... to allow it.";
      }
#endif
      return "This folder isn't there any more.";
    }
    *good = true;
    return "";
  }

  std::string hint(const Option &option, const Settings &settings) override {
    const std::string path = settings.get(option);
    if ((std::string(option.id) == "eu_disc" || std::string(option.id) == "jp_disc") && !path.empty()) {
      const int version = import_version(path);
      return version != 0 && version < SKIES_DISC_IMPORT_VERSION
                 ? "Imported by an older version of the game, so some of it is missing: choose the full disc image and "
                   "import it again."
                 : "";
    }
    if (std::string(option.id) != "dreamcast_music" || path.empty() || settings.on("gamecube_intro_music")) {
      return "";
    }
    /* A stat a frame; the manifest is read again only when it changes (an import). */
    std::error_code error;
    const fs::file_time_type written = fs::last_write_time(to_path(path) / "manifest.json", error);
    if (error) {
      return "";
    }
    if (path != opening_checked || written != opening_checked_time) {
      opening_checked = path;
      opening_checked_time = written;
      opening_old = opening_at_dreamcast_tempo(path);
    }
    return opening_old ? kOldOpeningHint : "";
  }

  std::string shown_path(const std::string &path) override {
#ifdef __ANDROID__
    /* A picked document by its name, not its content:// address. */
    if (is_document(path)) {
      auto it = document_names.find(path);
      if (it == document_names.end()) {
        it = document_names.emplace(path, document_name(path)).first;
      }
      if (!it->second.empty()) {
        return it->second;
      }
    }
#endif
    return path;
  }

  unsigned shaders_queued() override { return aurora_get_stats()->queuedPipelines; }

  /* The imports (second_disc_import.cpp, dc_import.cpp). */
  DiscImport import_state(Import what) override {
    if (what == Import::European || what == Import::Japanese) {
      const bool european = what == Import::European;
      const std::string &path = european ? eu_disc : jp_disc;
      DiscImport state = (european ? eu_import : jp_import).state();
      state.available = !path.empty() && is_disc(european ? SKIES_DISC_EU : SKIES_DISC_JP, path) &&
                        import_version(path) == 0;
      return state;
    }
    DiscImport state = what == Import::Textures ? dc_textures.state() : dc_import.state();
    state.available = !dcaudio_path_found.empty();
#ifdef __ANDROID__
    /* dcaudio reads the discs by path (and a .gdi's tracks beside it), so picking them needs
     * All files access, which the button asks for first. */
    state.hint = "Choose your Skies of Arcadia Dreamcast discs (.chd files, or a .gdi with its tracks beside "
                 "it), or copy them into " + pref_folder() + " and they show up here.";
    if (access_for_import == what) {
      state.hint = "Turn on All files access for Skies Eternal, then come back: the picker opens.";
    }
#endif
    /* Looked for again every few seconds, so discs copied in while the launcher is open
     * show up. */
    const Uint64 now = SDL_GetTicksNS();
    if (dreamcast_scanned == 0 || now - dreamcast_scanned > 3000000000ull) {
      dreamcast_discs = find_dreamcast_discs(dreamcast_folders(gamecube_disc));
      dreamcast_scanned = now;
    }
    state.discs = dreamcast_discs;
    return state;
  }

  /* Starts one on these discs. */
  void import_from(Import what, const std::vector<std::string> &discs) {
    if (what == Import::Textures) {
      dc_textures.start(gamecube_disc, discs, pref_folder() + "dctextures");
    } else {
      dc_import.start(discs, pref_folder() + "dcmusic");
    }
  }

  void start_import(Import what, bool choose) override {
    if (what == Import::European) {
      eu_import.start(eu_disc, pref_folder() + "discs");
      return;
    }
    if (what == Import::Japanese) {
      jp_import.start(jp_disc, pref_folder() + "discs");
      return;
    }
    if (!choose) {
      import_from(what, dreamcast_discs);
      return;
    }
#ifdef __ANDROID__
    if (!all_files_access()) {
      access_for_import = what;
      call_activity<Nothing>("askAllFilesAccess", "()V", nullptr);
      return;
    }
    access_for_import.reset();
#endif
    static const SDL_DialogFileFilter filters[] = {{"Dreamcast disc images (.chd, .gdi)", "chd;gdi"},
                                                   {"All files", "*"}};
    SDL_ShowOpenFileDialog(picked, new Request{this, what == Import::Textures ? kDreamcastTextureDiscs : kDreamcastDiscs},
                           aurora_get_window(), filters, 2, nullptr, true);
  }

  void cancel_import(Import what) override {
    if (what == Import::European) {
      eu_import.cancel();
    } else if (what == Import::Japanese) {
      jp_import.cancel();
    } else if (what == Import::Textures) {
      dc_textures.cancel();
    } else {
      dc_import.cancel();
    }
  }

  /* The Controls deck (controls.h). A row listens for the next key from the window's events
   * (key_down) or the next button controller 1 presses (poll); either goes on the row and is
   * saved at once. Six seconds without one, or a click elsewhere, and it stops listening. */
  int listen_row = -1;
  bool listen_button = false;
  Uint64 listen_since = 0;
  bool button_released = false; /* the button that chose the row has been let go */
  bool settling = false;        /* the answer is still held: the launcher's keys wait */

  ControlsView controls() override {
    ControlsView view;
    view.layout = skies_controls_layout_in_use();
    if (const char *name = PADGetName(0)) {
      view.controller = name;
    }
    SDL_Gamepad *pad = nullptr;
    if (const s32 index = PADGetIndexForPort(0); index >= 0) {
      pad = PADGetSDLGamepadForIndex((u32)index);
    }
    for (int control = 0; control < SKIES_CONTROL_COUNT; ++control) {
      ControlRow row;
      row.key = key_name(skies_controls_key(control));
      row.button_settable = !view.controller.empty() && skies_controls_button_settable(control);
      row.button = row.button_settable ? button_name(pad, skies_controls_button(control)) : fixed_name(control);
      view.rows.push_back(row);
    }
    view.listening = listen_row;
    view.listening_button = listen_button;
    return view;
  }

  void listen(int row, bool button) override {
    listen_row = row;
    listen_button = button;
    listen_since = SDL_GetTicksNS();
    button_released = false;
  }

  void stop_listening() override { listen_row = -1; }

  bool capturing() override { return listen_row >= 0 || settling; }

  void use_layout(int layout) override {
    skies_controls_use_layout(layout);
    skies_controls_save();
  }

  void reset_controller() override {
    skies_controls_reset_controller();
    skies_controls_save();
  }

  /* A key pressed in the window (not a repeat). */
  void key_down(SDL_Scancode scancode) {
    if (listen_row < 0 || listen_button) {
      return;
    }
    skies_log(SKIES_LOG_INFO, MODULE, "controls: %s on %s", key_name(scancode).c_str(),
              control_label(listen_row).name);
    skies_controls_set_key(listen_row, (int)scancode);
    skies_controls_save();
    listen_row = -1;
    settling = true;
  }

  /* Once a frame: controller 1's next button for a listening row, the time limit, and
   * whether the answer is let go yet. */
  void poll() {
    if (listen_row >= 0 && SDL_GetTicksNS() - listen_since > 6000000000ull) {
      listen_row = -1;
    }
    const s32 held = PADGetNativeButtonPressed(0);
    if (listen_row >= 0 && listen_button) {
      if (held < 0) {
        button_released = true;
      } else if (button_released) {
        skies_log(SKIES_LOG_INFO, MODULE, "controls: controller button %d on %s", (int)held,
                  control_label(listen_row).name);
        skies_controls_set_button(listen_row, (int)held);
        skies_controls_save();
        listen_row = -1;
        settling = true;
      }
    }
    if (settling) {
      int count = 0;
      const bool *keys = SDL_GetKeyboardState(&count);
      bool any = held >= 0;
      for (int i = 0; keys != nullptr && i < count && !any; ++i) {
        any = keys[i];
      }
      settling = any;
    }
  }

  static std::string key_name(int scancode) {
    if (scancode < 0) {
      return "";
    }
    switch (scancode) {
    case SDL_SCANCODE_RETURN:
      return "Enter";
    case SDL_SCANCODE_GRAVE:
      return "`";
    case SDL_SCANCODE_UP:
      return "Up arrow";
    case SDL_SCANCODE_DOWN:
      return "Down arrow";
    case SDL_SCANCODE_LEFT:
      return "Left arrow";
    case SDL_SCANCODE_RIGHT:
      return "Right arrow";
    default:
      break;
    }
    const char *name = SDL_GetScancodeName((SDL_Scancode)scancode);
    return name != nullptr && name[0] != '\0' ? name : "Key " + std::to_string(scancode);
  }

  /* A controller button by what is printed on it where SDL knows (A, Cross), else where it is. */
  static std::string button_name(SDL_Gamepad *pad, int button) {
    if (button < 0) {
      return "";
    }
    if (pad != nullptr) {
      switch (SDL_GetGamepadButtonLabel(pad, (SDL_GamepadButton)button)) {
      case SDL_GAMEPAD_BUTTON_LABEL_A:
        return "A";
      case SDL_GAMEPAD_BUTTON_LABEL_B:
        return "B";
      case SDL_GAMEPAD_BUTTON_LABEL_X:
        return "X";
      case SDL_GAMEPAD_BUTTON_LABEL_Y:
        return "Y";
      case SDL_GAMEPAD_BUTTON_LABEL_CROSS:
        return "Cross";
      case SDL_GAMEPAD_BUTTON_LABEL_CIRCLE:
        return "Circle";
      case SDL_GAMEPAD_BUTTON_LABEL_SQUARE:
        return "Square";
      case SDL_GAMEPAD_BUTTON_LABEL_TRIANGLE:
        return "Triangle";
      default:
        break;
      }
    }
    /* Start and Back by the names printed on the pad's own type. */
    const SDL_GamepadType type = pad != nullptr ? SDL_GetGamepadType(pad) : SDL_GAMEPAD_TYPE_UNKNOWN;
    const bool playstation = type == SDL_GAMEPAD_TYPE_PS3 || type == SDL_GAMEPAD_TYPE_PS4 || type == SDL_GAMEPAD_TYPE_PS5;
    const bool xbox = type == SDL_GAMEPAD_TYPE_XBOX360 || type == SDL_GAMEPAD_TYPE_XBOXONE;
    const bool nintendo = type == SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO ||
                          type == SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR;
    if (button == SDL_GAMEPAD_BUTTON_START && (playstation || xbox || nintendo)) {
      return type == SDL_GAMEPAD_TYPE_PS3 ? "Start" : playstation ? "Options" : xbox ? "Menu" : "Plus";
    }
    if (button == SDL_GAMEPAD_BUTTON_BACK && (playstation || xbox || nintendo)) {
      return type == SDL_GAMEPAD_TYPE_PS3   ? "Select"
             : type == SDL_GAMEPAD_TYPE_PS4 ? "Share"
             : type == SDL_GAMEPAD_TYPE_PS5 ? "Create"
             : xbox                         ? "View"
                                            : "Minus";
    }
    switch (button) {
    case SDL_GAMEPAD_BUTTON_SOUTH:
      return "Bottom face button";
    case SDL_GAMEPAD_BUTTON_EAST:
      return "Right face button";
    case SDL_GAMEPAD_BUTTON_WEST:
      return "Left face button";
    case SDL_GAMEPAD_BUTTON_NORTH:
      return "Top face button";
    case SDL_GAMEPAD_BUTTON_BACK:
      return "Back";
    case SDL_GAMEPAD_BUTTON_GUIDE:
      return "Home";
    case SDL_GAMEPAD_BUTTON_START:
      return "Start";
    case SDL_GAMEPAD_BUTTON_LEFT_STICK:
      return "Left stick click";
    case SDL_GAMEPAD_BUTTON_RIGHT_STICK:
      return "Right stick click";
    case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:
      return "Left shoulder";
    case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:
      return "Right shoulder";
    case SDL_GAMEPAD_BUTTON_DPAD_UP:
      return "D-pad up";
    case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
      return "D-pad down";
    case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
      return "D-pad left";
    case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
      return "D-pad right";
    case SDL_GAMEPAD_BUTTON_MISC1:
      return playstation ? "Mute" : xbox ? "Share" : nintendo ? "Capture" : "Extra button";
    case SDL_GAMEPAD_BUTTON_TOUCHPAD:
      return "Touchpad";
    default:
      return "Button " + std::to_string(button);
    }
  }

  /* Where a control a controller button can't be put on stays. */
  static std::string fixed_name(int control) {
    switch (control) {
    case SKIES_CONTROL_L:
      return "Left trigger";
    case SKIES_CONTROL_R:
      return "Right trigger";
    case SKIES_CONTROL_STICK_UP:
    case SKIES_CONTROL_STICK_DOWN:
    case SKIES_CONTROL_STICK_LEFT:
    case SKIES_CONTROL_STICK_RIGHT:
      return "Left stick";
    case SKIES_CONTROL_C_UP:
    case SKIES_CONTROL_C_DOWN:
    case SKIES_CONTROL_C_LEFT:
    case SKIES_CONTROL_C_RIGHT:
      return "Right stick";
    default:
      return "";
    }
  }

  /* Points option `id` at a finished import, switched on, and saves that much at once: the other
   * settings wait for Set Sail, but the player may now put the discs away and stay ashore. */
  void keep_import(Settings &settings, const std::string &id, const std::string &path) {
    for (const auto &[key, value] : {std::pair{id, path}, std::pair{id + ".use", std::string("on")}}) {
      settings.set(key, value);
      skies_launcher_save_setting(key.c_str(), value.c_str());
    }
  }

  /* Moves the dialogs' answers into the settings, starts an import the player picked discs
   * for, and points a finished one's option at its folder. The imports' folders are in the
   * port's own, under the names an Android player would copy them to (own_folders). */
  void take_picks(Settings &settings) {
    std::vector<Pick> taken;
    {
      std::lock_guard<std::mutex> guard(lock);
      taken.swap(picks);
    }
#ifdef __ANDROID__
    android_picks(settings, taken);
#endif
    for (const Pick &pick : taken) {
      if (pick.id == kDreamcastDiscs || pick.id == kDreamcastTextureDiscs) {
        std::vector<std::string> discs = {pick.path};
        discs.insert(discs.end(), pick.more.begin(), pick.more.end());
        import_from(pick.id == kDreamcastTextureDiscs ? Import::Textures : Import::Music, with_other_disc(discs));
        continue;
      }
      settings.set(pick.id, pick.path);
      settings.set(pick.id + ".use", "on");
    }
    std::string folder;
    if (dc_import.take_finished(&folder)) {
      keep_import(settings, "dreamcast_music", folder);
    }
    if (dc_textures.take_finished(&folder)) {
      keep_import(settings, "dreamcast_textures", folder);
    }
    /* An imported disc takes its image's place in the row. */
    auto take_disc = [&](SecondDiscImport &import, const char *id, std::string *shown) {
      std::string file;
      if (import.take_finished(&file)) {
        import_versions.erase(file);
        disc_checked.clear();
        keep_import(settings, id, file);
      }
      const Option *option = find(id);
      *shown = option != nullptr ? settings.get(*option) : std::string();
    };
    take_disc(eu_import, "eu_disc", &eu_disc);
    take_disc(jp_import, "jp_disc", &jp_disc);
    const Option *disc = find("disc");
    gamecube_disc = disc != nullptr ? settings.get(*disc) : std::string();
#ifdef __ANDROID__
    /* A picked disc's folder, for the Dreamcast discs beside it, when it has a path. */
    if (is_document(gamecube_disc)) {
      gamecube_disc = gamecube_disc == disc_path_of.first ? disc_path_of.second : document_path(gamecube_disc);
      disc_path_of = {settings.get(*disc), gamecube_disc};
    }
#endif
  }

#ifdef __ANDROID__
  std::pair<std::string, std::string> disc_path_of; /* a picked disc's address and its path */

  /* Android's side of the picks: the folder picker's answer, the picker opened once All
   * files access is on, and the content:// answers of the files read by path (a Dolphin
   * card, the Dreamcast discs) turned into their paths. */
  void android_picks(Settings &settings, std::vector<Pick> &taken) {
    if (!folder_pending.empty()) {
      std::string folder = call_activity<std::string>("takePickedFolder", "()Ljava/lang/String;", nullptr);
      /* null (still open) and "" (cancelled) both come back empty; a cancel leaves it open
       * until the next pick, which does no harm. */
      if (!folder.empty()) {
        if (folder[0] == '?') {
          notes[folder_pending] = "That folder has no path the game can read (a cloud app's?): choose one on "
                                  "this device or its microSD card.";
        } else {
          taken.push_back({folder_pending, folder, {}});
        }
        folder_pending.clear();
      }
    }
    if ((!access_for.empty() || access_for_import) && all_files_access()) {
      std::string id = access_for;
      access_for.clear();
      notes.erase(id);
      if (access_for_import) {
        start_import(*access_for_import, true);
      } else if (const Option *option = find(id.c_str())) {
        pick(*option);
      }
    }
    for (Pick &pick : taken) {
      if (pick.id == "disc" || pick.id == "font" || pick.id == "eu_disc" || pick.id == "jp_disc") {
        continue;
      }
      auto to_path_of = [](std::string &file) {
        if (is_document(file)) {
          std::string path = document_path(file);
          if (!path.empty()) {
            file = path;
          }
        }
      };
      to_path_of(pick.path);
      for (std::string &more : pick.more) {
        to_path_of(more);
      }
    }
  }
#endif

  std::string dcaudio_path_found = dcaudio_path();
};

/* The logo at about twice the width it is drawn, averaged down from the 4K-window copy
 * the title screen uses (ImGui samples without mipmaps). */
ImTextureID load_logo(float *width, float *height) {
  unsigned w = 0, h = 0;
  unsigned char *pixels = skies_png_rgba(skies_eternal_logo_png, skies_eternal_logo_png_size, &w, &h);
  if (pixels == nullptr) {
    return 0;
  }
  const unsigned factor = w >= 2200 ? 2 : 1;
  const unsigned ow = w / factor, oh = h / factor;
  std::vector<unsigned char> out((size_t)ow * oh * 4);
  for (unsigned y = 0; y < oh; ++y) {
    for (unsigned x = 0; x < ow; ++x) {
      /* Average with premultiplied alpha, so transparent pixels don't darken the edge. */
      unsigned sum[4] = {0, 0, 0, 0};
      for (unsigned dy = 0; dy < factor; ++dy) {
        for (unsigned dx = 0; dx < factor; ++dx) {
          const unsigned char *p = &pixels[(((size_t)y * factor + dy) * w + x * factor + dx) * 4];
          for (int k = 0; k < 3; ++k) {
            sum[k] += p[k] * p[3];
          }
          sum[3] += p[3];
        }
      }
      unsigned char *q = &out[((size_t)y * ow + x) * 4];
      for (int k = 0; k < 3; ++k) {
        q[k] = (unsigned char)(sum[3] != 0 ? sum[k] / sum[3] : 0);
      }
      q[3] = (unsigned char)(sum[3] / (factor * factor));
    }
  }
  free(pixels);
  *width = (float)ow;
  *height = (float)oh;
  return aurora_imgui_add_texture(ow, oh, out.data());
}

std::string scripts_folder_for(const State &state, const std::string &pref) {
  std::string given = state.base.value("--scripts");
  if (!given.empty()) {
    return given;
  }
  const Option *folder = find("scripts_folder");
  if (folder != nullptr && !state.settings.get(*folder).empty() && state.settings.get("scripts_folder.use") != "off") {
    return state.settings.get(*folder);
  }
  return pref + "scripts";
}

std::string join(const std::vector<std::string> &args) {
  std::string line;
  for (const std::string &arg : args) {
    if (!line.empty()) {
      line += ' ';
    }
    line += arg.find(' ') != std::string::npos ? "\"" + arg + "\"" : arg;
  }
  return line;
}

/* --launcher-record <file>: adds the launcher's flags to the end of the file's first line
 * (play.sh's argsN.txt, the flags a session replays with). */
void record(const std::string &path, const std::vector<std::string> &args) {
  std::string line;
  {
    std::ifstream in(path);
    std::getline(in, line);
  }
  for (const std::string &arg : args) {
    line += (line.empty() ? "" : " ") + arg;
  }
  std::ofstream out(path, std::ios::trunc);
  out << line << "\n";
}

/* A touch screen (the Android handhelds'). aurora turns SDL's touch-to-mouse events off
 * and hands ImGui only its mouse and keyboard events, so the launcher takes the finger
 * events itself: SDL's event watch collects them as they come (on Android from the UI
 * thread, so under a lock, and none is missed however quick the tap), and each frame
 * gives ImGui the first finger as a touch-screen mouse.
 *
 * A finger lifted near where it went down is a tap (a click where it lifted). One that
 * travels further drags what is under it, as a phone would: the list follows the finger
 * one to one, keeps gliding when the finger flicks off, and nothing is clicked. A finger
 * that lands on a scrollbar, or a thumb's width beside it, holds the scrollbar itself:
 * the grab jumps under it and follows it up and down. A touch on a gliding list stops
 * it without clicking. */
class TouchFeed {
public:
  void start() {
    ImGuiIO &io = ImGui::GetIO();
    saved_by_page_ = io.ConfigScrollbarScrollByPage;
    SDL_AddEventWatch(&TouchFeed::watch, this);
  }
  void stop() {
    SDL_RemoveEventWatch(&TouchFeed::watch, this);
    ImGui::GetIO().ConfigScrollbarScrollByPage = saved_by_page_;
  }

  /* `direct`: the first finger is the mouse with its button held, as the touch controls'
   * editor wants for dragging (no scrolling, no click on lifting). */
  void feed(bool direct) {
    std::vector<SDL_TouchFingerEvent> events;
    {
      std::lock_guard<std::mutex> guard(lock_);
      events.swap(queue_);
    }
    ImGuiIO &io = ImGui::GetIO();
    for (const SDL_TouchFingerEvent &event : events) {
      const ImVec2 at(event.x * io.DisplaySize.x, event.y * io.DisplaySize.y);
      if (direct) {
        if (event.type == SDL_EVENT_FINGER_DOWN && !active_) {
          active_ = true;
          finger_ = event.fingerID;
          mode_ = Mode::Bar; /* lifted as a held button, below and in non-direct frames */
          glide_ = 0.0f;
          point(io, at);
          io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
          io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
        } else if (active_ && event.fingerID == finger_ && event.type != SDL_EVENT_FINGER_DOWN) {
          point(io, at);
          if (event.type != SDL_EVENT_FINGER_MOTION) {
            io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
            io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
            active_ = false;
          }
        }
        continue;
      }
      if (event.type == SDL_EVENT_FINGER_DOWN) {
        if (active_) {
          continue; /* a second finger: only the first one points */
        }
        active_ = true;
        finger_ = event.fingerID;
        start_ = at;
        caught_ = glide_ != 0.0f; /* a touch that stops a gliding list clicks nothing */
        glide_ = 0.0f;
        samples_.clear();
        samples_.push_back({event.timestamp, at.y});
        mode_ = Mode::Press;
        /* A finger on a scrollbar drags its grab, which jumps to where the finger is
         * rather than paging (ImGui's mouse default). */
        io.ConfigScrollbarScrollByPage = false;
        if (scrollbar_under(at, &bar_)) {
          mode_ = Mode::Bar;
          point(io, bar_point(at));
          io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
          io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
        } else {
          point(io, at);
        }
        continue;
      }
      if (!active_ || event.fingerID != finger_) {
        continue;
      }
      const bool lifted = event.type != SDL_EVENT_FINGER_MOTION;
      if (mode_ == Mode::Bar) {
        point(io, bar_point(at));
        if (lifted) {
          io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
          io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
          active_ = false;
        }
        continue;
      }
      samples_.push_back({event.timestamp, at.y});
      while (samples_.size() > 2 && event.timestamp - samples_.front().time > 100000000ull) {
        samples_.erase(samples_.begin());
      }
      if (mode_ == Mode::Press && std::hypot(at.x - start_.x, at.y - start_.y) > 10.0f * ui_scale()) {
        mode_ = Mode::Drag;
        target_ = 0;
        if (ImGuiWindow *window = scrollable_under(start_)) {
          target_ = window->ID;
          scroll_ = window->Scroll.y;
        }
        drag_from_ = start_.y;
        scroll_from_ = scroll_;
      }
      if (mode_ == Mode::Drag) {
        /* One to one: the line under the finger stays under it. */
        scroll_to(scroll_from_ - (at.y - drag_from_));
      } else {
        point(io, at);
      }
      if (lifted) {
        if (mode_ == Mode::Drag) {
          glide_ = event.type == SDL_EVENT_FINGER_UP ? flick_speed(event.timestamp) : 0.0f;
          glide_at_ = SDL_GetTicksNS();
        } else if (event.type == SDL_EVENT_FINGER_UP && !caught_) {
          io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
          io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
          io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
          io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
        }
        active_ = false;
      }
    }
    glide();
  }

private:
  enum class Mode { Press, Drag, Bar };
  struct Sample {
    Uint64 time;
    float y;
  };

  static void point(ImGuiIO &io, ImVec2 at) {
    io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
    io.AddMousePosEvent(at.x, at.y);
  }

  /* The front-most vertical scrollbar under the finger, its touch area widened by about a
   * thumb's width towards the content (the bar itself, 18 units wide on a handheld, is
   * too thin to hit reliably with a finger). */
  static bool scrollbar_under(ImVec2 at, ImRect *out) {
    ImGuiContext &g = *GImGui;
    const float inward = 24.0f * ui_scale();
    const float outward = 8.0f * ui_scale();
    for (int i = g.Windows.Size - 1; i >= 0; --i) {
      ImGuiWindow *window = g.Windows[i];
      if (!window->Active || window->Hidden || !window->ScrollbarY) {
        continue;
      }
      ImRect bar = ImGui::GetWindowScrollbarRect(window, ImGuiAxis_Y);
      ImRect area(bar.Min.x - inward, bar.Min.y, bar.Max.x + outward, bar.Max.y);
      if (area.Contains(at) && window->OuterRectClipped.Contains(ImVec2(bar.GetCenter().x, at.y))) {
        *out = bar;
        return true;
      }
    }
    return false;
  }

  /* Where ImGui is told the finger is while it holds a scrollbar: its height, on the bar's
   * centre line, so the press lands on the bar however far beside it the finger is. */
  ImVec2 bar_point(ImVec2 at) const { return ImVec2(bar_.GetCenter().x, at.y); }

  /* The window a drag scrolls: the one under the finger, or the nearest parent that can
   * scroll, as ImGui picks for the mouse wheel. */
  static ImGuiWindow *scrollable_under(ImVec2 at) {
    ImGuiWindow *window = nullptr;
    ImGuiWindow *under_moving = nullptr;
    ImGui::FindHoveredWindowEx(at, false, &window, &under_moving);
    while (window != nullptr && (window->ScrollMax.y <= 0.0f || (window->Flags & ImGuiWindowFlags_NoScrollWithMouse))) {
      window = (window->Flags & ImGuiWindowFlags_ChildWindow) ? window->ParentWindow : nullptr;
    }
    return window;
  }

  /* Scrolls the dragged window to y, clamped to its extent; false at either end. */
  bool scroll_to(float y) {
    ImGuiWindow *window = target_ != 0 ? ImGui::FindWindowByID(target_) : nullptr;
    if (window == nullptr) {
      return false;
    }
    const float clamped = std::clamp(y, 0.0f, window->ScrollMax.y);
    scroll_ = clamped;
    ImGui::SetScrollY(window, clamped);
    return clamped == y;
  }

  /* The finger's speed over its last tenth of a second, in units a second (positive moves
   * the content down). A finger that stopped before lifting has none. */
  float flick_speed(Uint64 lifted) const {
    if (samples_.size() < 2 || lifted - samples_.back().time > 60000000ull) {
      return 0.0f;
    }
    const Sample &first = samples_.front();
    const Sample &last = samples_.back();
    const double seconds = (double)(last.time - first.time) / 1e9;
    return seconds > 0.005 ? (float)((last.y - first.y) / seconds) : 0.0f;
  }

  /* After a flick the list keeps moving and slows like a phone's (speed falls by e every
   * 0.325 s, so it travels about a third of a second's worth of the flick). */
  void glide() {
    if (glide_ == 0.0f) {
      return;
    }
    const Uint64 now = SDL_GetTicksNS();
    const float dt = (float)((double)(now - glide_at_) / 1e9);
    glide_at_ = now;
    if (!scroll_to(scroll_ - glide_ * dt)) {
      glide_ = 0.0f; /* reached the top or the bottom */
      return;
    }
    glide_ *= std::exp(-dt / 0.325f);
    if (std::fabs(glide_) < 20.0f * ui_scale()) {
      glide_ = 0.0f;
    }
  }

  static bool SDLCALL watch(void *data, SDL_Event *event) {
    /* Only a touch screen points. SDL on macOS also reports a trackpad's fingers, at
     * their place on the pad (an indirect device), which would click and drag wherever
     * that place falls in the window; the trackpad already moves and scrolls the mouse. */
    if ((event->type == SDL_EVENT_FINGER_DOWN || event->type == SDL_EVENT_FINGER_MOTION ||
         event->type == SDL_EVENT_FINGER_UP || event->type == SDL_EVENT_FINGER_CANCELED) &&
        SDL_GetTouchDeviceType(event->tfinger.touchID) == SDL_TOUCH_DEVICE_DIRECT) {
      auto *feed = static_cast<TouchFeed *>(data);
      std::lock_guard<std::mutex> guard(feed->lock_);
      feed->queue_.push_back(event->tfinger);
    }
    return true;
  }

  std::mutex lock_;
  std::vector<SDL_TouchFingerEvent> queue_;
  bool active_ = false;
  bool caught_ = false;
  bool saved_by_page_ = true;
  Mode mode_ = Mode::Press;
  SDL_FingerID finger_ = 0;
  ImVec2 start_;
  ImRect bar_;
  std::vector<Sample> samples_;
  ImGuiID target_ = 0;
  float scroll_ = 0.0f, scroll_from_ = 0.0f, drag_from_ = 0.0f;
  float glide_ = 0.0f;
  Uint64 glide_at_ = 0;
};

bool shift_held() {
  const bool *keys = SDL_GetKeyboardState(nullptr);
  return (SDL_GetModState() & SDL_KMOD_SHIFT) != 0 ||
         (keys != nullptr && (keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT]));
}


/* A controller's Select held as the game starts (View on a Steam Deck, Back on an Xbox
 * pad): in the Deck's Game Mode there is no Shift to hold. aurora opens each controller as
 * SDL announces it (aurora_update, before this is asked); one it hasn't is opened here. */
bool select_held() {
  int count = 0;
  SDL_JoystickID *ids = SDL_GetGamepads(&count);
  bool held = false;
  if (ids == nullptr) {
    return false;
  }
  SDL_UpdateGamepads();
  for (int i = 0; i < count && !held; ++i) {
    SDL_Gamepad *pad = SDL_GetGamepadFromID(ids[i]);
    const bool opened_here = pad == nullptr;
    if (opened_here) {
      pad = SDL_OpenGamepad(ids[i]);
    }
    if (pad != nullptr) {
      held = SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_BACK);
      if (opened_here) {
        SDL_CloseGamepad(pad);
      }
    }
  }
  SDL_free(ids);
  return held;
}

} // namespace

/* The launcher's typefaces for the overlays drawn over the game (the dialogue log): Fredoka
 * for text, IM Fell for a heading. nullptr when the launcher never loaded them (a run started
 * with --disc), and the overlay keeps ImGui's default font. */
ImFont *skies_launcher_overlay_font(bool heading) { return heading ? g_fonts.heading : g_fonts.body; }

/* One saved setting, for main before aurora starts (the renderer: launcher_model.h's
 * saved_setting). The text lives until the next call. */
extern "C" const char *skies_launcher_saved_setting(const char *id) {
  static std::string value;
  value = saved_setting(pref_folder(), id);
  return value.c_str();
}

/* Changes one saved setting (the renderer, back to Automatic after a start that failed). */
extern "C" void skies_launcher_save_setting(const char *id, const char *value) {
  const std::string path = pref_folder() + "launcher.ini";
  Settings settings;
  settings.load(path);
  settings.set(id, value);
  if (!settings.save(path)) {
    skies_log(SKIES_LOG_WARNING, MODULE, "could not save %s", path.c_str());
  }
}

extern "C" int skies_launcher_wanted(int argc, char *argv[]) {
  bool disc = false;
  for (int i = 1; i < argc; ++i) {
    /* --play: the launcher's saved settings, without its window (docs/launchers.md). */
    if (std::strcmp(argv[i], "--launcher") == 0 || std::strcmp(argv[i], "--play") == 0) {
      return 1;
    }
    if (std::strcmp(argv[i], "--no-launcher") == 0 || std::strcmp(argv[i], "--background") == 0 ||
        std::strcmp(argv[i], "--help") == 0) {
      return 0;
    }
    if (std::strcmp(argv[i], "--disc") == 0 || std::strncmp(argv[i], "--disc=", 7) == 0) {
      disc = true;
    }
  }
  return disc ? 0 : 1;
}

extern "C" void skies_launcher_imgui_init(const AuroraWindowSize *size) {
  set_handheld(skies_handheld() != 0);
  ImGuiIO &io = ImGui::GetIO();
  io.Fonts->AddFontDefault(); /* stays the first font, which the cheats menu and the rest use */
  /* SDL's display scale is the pixels a point times what the system asks for on top: on a
   * Retina Mac the first alone (2 and 2), on Android the second alone (the window is in
   * pixels, and a 7-inch 1080p screen asks for about 2.6). The fonts are rasterized for the
   * pixels; the launcher grows by what is asked on top, to fill the screen
   * (launcher_ui.cpp's ui_scale_for). */
  const float display = size != nullptr && size->scale > 0.0f ? size->scale : 1.0f;
  SDL_Window *window = aurora_get_window();
  float density = window != nullptr ? SDL_GetWindowPixelDensity(window) : 0.0f;
  if (!(density > 0.0f)) {
    density = display;
  }
  const float scale = density;
  if (size != nullptr) {
    /* A Steam Deck asks for nothing on top (gamescope and KDE both say 1), but its 7-inch
     * 1280x800 screen is held close: a handheld asks for at least 2, so the fit's cap
     * decides, 1.33x there (about the Odin 2's 2x at 1080p, held at the same distance). */
    float asks = display / density;
    if (handheld()) {
      asks = std::max(asks, 2.0f);
    }
    const float ui = ui_scale_for((float)size->width, (float)size->height, asks);
    set_ui_scale(ui);
    skies_log(SKIES_LOG_INFO, MODULE, "window %ux%u, display scale %.2f, pixel density %.2f: launcher at %.2fx",
              size->width, size->height, display, density, ui);
  }
  g_fonts = add_fonts(io.Fonts,
                      {skies_launcher_fredoka_medium_ttf, skies_launcher_fredoka_medium_ttf_size,
                       skies_launcher_fredoka_semibold_ttf, skies_launcher_fredoka_semibold_ttf_size,
                       skies_launcher_fell_ttf, skies_launcher_fell_ttf_size},
                      scale);
}

/* Which of the Cutscenes section's scenes some save on the card has seen (scenes.h). */
static std::vector<bool> scenes_reached(const State &state, const std::string &pref) {
  std::vector<bool> reached((size_t)skies_scene_count(), false);
  const std::string own = state.base.value("--card-dir");
  std::error_code error;
  for (const auto &entry : fs::directory_iterator(to_path(own.empty() ? pref : own) / "USA" / "Card A", error)) {
    if (entry.path().extension() != ".gci") {
      continue;
    }
    std::ifstream in(entry.path(), std::ios::binary);
    const std::string file((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    for (int i = 0; file.size() > 0x40 && i < skies_scene_count(); ++i) {
      if (skies_scene_flag_in_save(reinterpret_cast<const unsigned char *>(file.data()) + 0x40,
                                   (unsigned)file.size() - 0x40, skies_scene_at(i)->seen)) {
        reached[(size_t)i] = true;
      }
    }
  }
  return reached;
}

extern "C" int skies_launcher_run(int argc, char *argv[], int *out_argc, char ***out_argv) {
  set_handheld(skies_handheld() != 0); /* before options() is read (launcher_model.h) */
  State state;
  AuroraHost host;
  std::string record_path;
  bool asked = false;
  bool play = false;
  for (int i = 1; i < argc; ++i) {
    if (std::strcmp(argv[i], "--launcher") == 0 || std::strcmp(argv[i], "--no-launcher") == 0 ||
        std::strcmp(argv[i], "--play") == 0) {
      asked = asked || std::strcmp(argv[i], "--launcher") == 0;
      play = play || std::strcmp(argv[i], "--play") == 0;
      continue;
    }
    if (std::strcmp(argv[i], "--launcher-record") == 0 && i + 1 < argc) {
      record_path = argv[++i];
      continue;
    }
    state.base.args.push_back(argv[i]);
  }

  const std::string pref = pref_folder();
  const std::string settings_path = pref + "launcher.ini";
  bool first_run = !state.settings.load(settings_path);
  skies_log(SKIES_LOG_INFO, MODULE, "%s %s", first_run ? "no settings yet at" : "settings from",
            settings_path.c_str());

  /* What's new (docs/launcher.md): this build's version and notes. The first time a player
   * who has sailed before opens a new release, the launcher opens on its notes. */
  state.version = skies_version;
  state.whats_new.assign(reinterpret_cast<const char *>(skies_changelog_md), skies_changelog_md_size);
  skies_log(SKIES_LOG_INFO, MODULE, "Skies Eternal %s", state.version.c_str());
  if (!first_run && is_release(state.version) && state.settings.get(kSeenVersion) != state.version) {
    state.deck = kNews;
  }
  /* Back from a scene (skies_restart_launcher): on the list it was chosen from, whatever the
   * command line and the settings say about showing the window. */
  const bool from_scene = SDL_getenv_unsafe("SKIES_LAUNCHER_DECK") != nullptr;
  if (from_scene) {
    state.deck = kCutscenes;
    SDL_unsetenv_unsafe("SKIES_LAUNCHER_DECK");
  }
  state.scenes_reached = scenes_reached(state, pref);

  /* The font, found for the player where it can be. */
  const Option *font = find("font");
  if (font != nullptr && !locked(*font, state.base) && !readable(state.settings.get(*font))) {
    for (const auto &[path, where] : font_candidates()) {
      if (is_file(path)) {
        std::error_code error;
        fs::path absolute = fs::absolute(to_path(path), error);
        host.found_font = error ? path : from_path(absolute);
        host.found_font_where = where;
        state.settings.set("font", host.found_font);
        skies_log(SKIES_LOG_INFO, MODULE, "font found at %s", host.found_font.c_str());
        break;
      }
    }
    if (host.found_font.empty()) {
      skies_log(SKIES_LOG_INFO, MODULE, "font_western.bin not found beside the game, in the folder it started from "
                                        "or in Dolphin's GC folder: the player chooses it");
    }
  }

  /* The disc, if the player put one where found_disc looks (their own folder, beside the
   * game, a Deck emulation setup's GameCube folder). */
  const Option *disc = find("disc");
  if (disc != nullptr && !locked(*disc, state.base) && !readable(state.settings.get(*disc))) {
    const std::string found = found_disc();
    if (!found.empty()) {
      state.settings.set("disc", found);
      skies_log(SKIES_LOG_INFO, MODULE, "disc found at %s", found.c_str());
    }
  }

  /* Folders copied into the port's own folder under these names (on Android, the way to
   * give them without All files access and the folder picker). */
  static const std::pair<const char *, const char *> own_folders[] = {
      {"textures", "textures"}, {"lip_sync", "lipsync"}, {"dreamcast_music", "dcmusic"},
      {"dreamcast_textures", "dctextures"}};
  for (const auto &[id, name] : own_folders) {
    const Option *option = find(id);
    if (option == nullptr || locked(*option, state.base) || !state.settings.get(*option).empty()) {
      continue;
    }
    std::error_code error;
    const fs::path folder = to_path(pref + name);
    if (fs::is_directory(folder, error) && !fs::is_empty(folder, error)) {
      state.settings.set(id, from_path(folder));
      skies_log(SKIES_LOG_INFO, MODULE, "%s found at %s", id, from_path(folder).c_str());
    }
  }

  state.scripts_folder = scripts_folder_for(state, pref);
  state.touch_layout_path = pref + "touch_layout.txt"; /* the game's touch controls read it (touch_controls.cpp) */
  if (state.scripts_folder == pref + "scripts") { /* the port's own folder, as the game's */
    skies_bundled_mods_install(state.scripts_folder.c_str());
  }
  bool has_order = false;
  state.mods = read_mods(state.scripts_folder, &has_order);
  state.lookout = (int)(SDL_GetTicks() % lookout_lines().size());
  state.logo = load_logo(&state.logo_width, &state.logo_height);

#ifndef __ANDROID__
  /* A game launcher's controller view (RecompLauncher's Big Picture mode) plays full
   * screen, unless the command line chose (docs/launchers.md). */
  const char *mode = SDL_getenv("RECOMPLAUNCHER_MODE");
  const Option *display = find("display");
  if (mode != nullptr && std::strcmp(mode, "bigpicture") == 0 && display != nullptr && !locked(*display, state.base)) {
    state.base.args.push_back("--fullscreen");
    skies_log(SKIES_LOG_INFO, MODULE, "full screen: RECOMPLAUNCHER_MODE is bigpicture");
  }
#endif

  /* Straight to the skies: the player turned the launcher off, didn't ask for it with
   * --launcher or by holding Shift or a controller's Select, and the disc still opens.
   * --play (a game launcher's Play: docs/launchers.md) sails straight on whatever the
   * settings say about showing the launcher, and on the first run too, with the console's
   * own settings; Shift or Select still bring the window. */
  aurora_update();
  std::string why;
  const bool wanted_straight = !from_scene && (play || (!asked && !first_run && !state.settings.on(kShowEveryTime)));
  const bool straight = wanted_straight && !shift_held() && !select_held() && can_sail(state, host, &why);

  if (!straight) {
    ImGuiStyle saved_style = ImGui::GetStyle();
    ImGuiIO &io = ImGui::GetIO();
    const ImGuiConfigFlags saved_flags = io.ConfigFlags;
    apply_style(ImGui::GetStyle());
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
    const Uint64 start = SDL_GetTicksNS();
    Uint64 last = start;
    int frames_shown = 0;
    std::string shown_folder = state.scripts_folder;
    TouchFeed touch;
    touch.start();
    /* The Controls deck reads and sets controller 1's keys (controls.h): the same keys the
     * game gets, so they are aurora's, loaded by PADInit (which the game's own call then
     * finds done). */
    PADInit();
    skies_controls_apply_default();
    while (state.result == Result::Stay) {
      const AuroraEvent *event = aurora_update();
      for (; event != nullptr && event->type != AURORA_NONE; ++event) {
        if (event->type == AURORA_EXIT) {
          state.result = Result::Quit;
        } else if (event->type == AURORA_SDL_EVENT && event->sdl.type == SDL_EVENT_KEY_DOWN && !event->sdl.key.repeat) {
          host.key_down(event->sdl.key.scancode);
        }
      }
      host.poll();
      /* While a row listens, and until its answer is let go, the keys and the controller
       * don't move round the launcher (an Enter given to a row would press it again). */
      if (host.capturing()) {
        io.ConfigFlags &= ~(ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad);
      } else {
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
      }
      if (state.result != Result::Stay) {
        break;
      }
      host.take_picks(state.settings);
      touch.feed(state.touch_editing);
      std::string folder = scripts_folder_for(state, pref);
      if (folder != shown_folder) {
        state.scripts_folder = shown_folder = folder;
        if (folder == pref + "scripts") {
          skies_bundled_mods_install(folder.c_str());
        }
        state.mods = read_mods(folder, &has_order);
        state.mods_changed = false;
      }
      if (!aurora_begin_frame()) {
        SDL_Delay(10);
        continue;
      }
      state.time = (double)(SDL_GetTicksNS() - start) / 1e9;
      draw(state, host, g_fonts);
      aurora_end_frame();
      if (++frames_shown == 30) {
        skies_renderer_started(); /* the chosen renderer shows frames (render_options.cpp) */
      }
      /* No vsync here (the game paces itself), so hold the launcher to about 60 frames. */
      const Uint64 now = SDL_GetTicksNS();
      const Uint64 frame = 16666666ull;
      if (now - last < frame) {
        SDL_DelayNS(frame - (now - last));
      }
      last = SDL_GetTicksNS();
    }
    touch.stop();
    ImGui::GetStyle() = saved_style;
    io.ConfigFlags = saved_flags;
    if (state.result == Result::Quit) {
      skies_log(SKIES_LOG_INFO, MODULE, "stayed ashore");
      return 0;
    }
  }

  if (is_release(state.version)) {
    state.settings.set(kSeenVersion, state.version);
  }
  if (state.mods_changed && !write_mods(state.scripts_folder, state.mods)) {
    skies_log(SKIES_LOG_WARNING, MODULE, "could not write %s/mods/load_order.txt", state.scripts_folder.c_str());
  }
  if (!state.settings.save(settings_path)) {
    skies_log(SKIES_LOG_WARNING, MODULE, "could not save %s", settings_path.c_str());
  }

  /* Which languages count depends on whether the disc is the European one: set it here too,
   * for a run that sails straight on without drawing Disc & Setup. */
  const std::string disc_path =
      disc != nullptr && locked(*disc, state.base) ? state.base.value("--disc") : state.settings.get("disc");
  set_disc_european(!disc_path.empty() && host.is_disc(SKIES_DISC_EU, disc_path));
  std::vector<std::string> added = settings_args(state.settings, state.base);
  skies_log(SKIES_LOG_INFO, MODULE, "setting sail with: %s", join(added).c_str());
  if (!record_path.empty()) {
    record(record_path, added);
  }

  /* The game's command line: the one given, then the launcher's flags. It lives for the
   * rest of the process (main and the soft reset keep pointers into it). */
  std::vector<std::string> all = state.base.args;
  all.insert(all.end(), added.begin(), added.end());
  if (!state.scene.empty()) { /* Cutscenes: for this run only, so never in the settings */
    all.insert(all.end(), {"--scene", state.scene});
  }
  char **args = static_cast<char **>(calloc(all.size() + 2, sizeof(char *)));
  args[0] = argv[0];
  for (size_t i = 0; i < all.size(); ++i) {
    args[i + 1] = strdup(all[i].c_str());
  }
  *out_argc = (int)all.size() + 1;
  *out_argv = args;

  /* The launcher's window is 16:9; the game's is 4:3 unless it is widescreen. */
  BaseArgs chosen{all};
  if (chosen.has("--window-size")) {
    unsigned w = 0, h = 0;
    if (std::sscanf(chosen.value("--window-size").c_str(), "%ux%u", &w, &h) == 2) {
      SDL_SetWindowSize(aurora_get_window(), (int)w, (int)h);
    }
  } else if (!chosen.has("--widescreen")) {
    int w = 0, h = 0;
    SDL_GetWindowSize(aurora_get_window(), &w, &h);
    if (h > 0 && !(SDL_GetWindowFlags(aurora_get_window()) & SDL_WINDOW_FULLSCREEN)) {
      SDL_SetWindowSize(aurora_get_window(), h * 4 / 3, h);
    }
  }
  /* "Window or full screen": SDL's full screen with no display mode chosen is the
   * borderless kind at the desktop's resolution. */
  if (chosen.has("--fullscreen") || chosen.has("--windowed")) {
    SDL_SetWindowFullscreen(aurora_get_window(), chosen.has("--fullscreen"));
  }
  return 1;
}
