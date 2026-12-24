/*
 * The Dreamcast music import (dc_import.h): finding dcaudio and the discs, running it in
 * the background and reading its progress, and putting its folder in place.
 *
 * dcaudio writes one line a step to its standard output (tools/dcaudio/dcaudio.c):
 * "renders N" once, "done K/N LABEL: ..." as each song or stem is written, "error MESSAGE"
 * if it fails, and "finished ..." at the end. A thread here reads them; the launcher's
 * frame asks for the state.
 */

#include "dc_import.h"
#include "../../host/child_process.h"
#include "../restorations/dreamcast_textures.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstring>
#include <filesystem>
#include <functional>
#include <mutex>
#include <thread>

#ifdef __ANDROID__
#include <dlfcn.h>
#endif

extern "C" {
#include "platform.h"
}

#define MODULE "skies::launcher"

namespace fs = std::filesystem;

namespace skies::launcher {

namespace {

fs::path to_path(const std::string &path) { return fs::path(std::u8string(path.begin(), path.end())); }

std::string from_path(const fs::path &path) {
  const std::u8string text = path.u8string();
  return std::string(text.begin(), text.end());
}

std::string lower(std::string text) {
  std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return (char)std::tolower(c); });
  return text;
}

bool is_file(const fs::path &path) {
  std::error_code error;
  return fs::is_regular_file(path, error);
}

} // namespace

/* ---- Finding things ------------------------------------------------------------------- */

std::string dcaudio_path() {
  std::vector<fs::path> candidates;
#ifdef __ANDROID__
  /* The app's native library folder, where libmain.so is. */
  Dl_info info{};
  if (dladdr(reinterpret_cast<void *>(&dcaudio_path), &info) != 0 && info.dli_fname != nullptr) {
    candidates.push_back(fs::path(info.dli_fname).parent_path() / "libdcaudio.so");
  }
#else
  if (const char *base = SDL_GetBasePath()) {
    fs::path here = to_path(base);
#ifdef _WIN32
    candidates.push_back(here / "dcaudio.exe");
#else
    candidates.push_back(here / "dcaudio");
    candidates.push_back(here / ".." / "MacOS" / "dcaudio"); /* SDL's base path is Resources in an app bundle */
#endif
  }
#endif
  for (const fs::path &path : candidates) {
    if (is_file(path)) {
      return from_path(path);
    }
  }
  return {};
}

std::vector<std::string> find_dreamcast_discs(const std::vector<std::pair<std::string, bool>> &folders) {
  std::vector<std::string> found;
  for (const auto &[folder, any] : folders) {
    std::error_code error;
    const fs::path root = to_path(folder);
    if (folder.empty() || !fs::is_directory(root, error)) {
      continue;
    }
    std::vector<std::string> here;
    /* The folder and its subfolders: a .gdi comes in a folder of its own, with its tracks. */
    for (auto it = fs::recursive_directory_iterator(root, fs::directory_options::skip_permission_denied, error);
         it != fs::recursive_directory_iterator(); it.increment(error)) {
      if (error) {
        break;
      }
      if (it.depth() >= 1) {
        it.disable_recursion_pending();
      }
      const std::string extension = lower(from_path(it->path().extension()));
      if ((extension != ".chd" && extension != ".gdi") || !it->is_regular_file(error)) {
        continue;
      }
      const std::string relative = lower(from_path(it->path().lexically_relative(root)));
      if (any || relative.find("arcadia") != std::string::npos) {
        here.push_back(from_path(it->path()));
      }
    }
    std::sort(here.begin(), here.end());
    for (const std::string &path : here) {
      if (std::find(found.begin(), found.end(), path) == found.end()) {
        found.push_back(path);
      }
    }
  }
  return found;
}

std::vector<std::string> with_other_disc(const std::vector<std::string> &picked) {
  std::vector<std::string> discs = picked;
  if (picked.size() != 1) {
    return discs;
  }
  /* "... (Disc 1).chd", or a .gdi in "... (Disc 1)/": the same with a 2. */
  const std::string path = picked[0];
  const std::string low = lower(path);
  for (const char *mark : {"disc 1", "disc1", "disc_1", "disk 1", "disk1", "cd1", "cd 1"}) {
    size_t at = low.rfind(mark);
    if (at == std::string::npos) {
      continue;
    }
    std::string other = path;
    other[at + std::strlen(mark) - 1] = '2';
    if (is_file(to_path(other))) {
      discs.push_back(other);
    } else {
      /* A .gdi in its own folder may be named for nothing: the other folder's .gdi. */
      fs::path folder = to_path(other).parent_path();
      std::error_code error;
      for (const auto &entry : fs::directory_iterator(folder, error)) {
        if (lower(from_path(entry.path().extension())) == lower(from_path(to_path(path).extension()))) {
          discs.push_back(from_path(entry.path()));
          break;
        }
      }
    }
    break;
  }
  return discs;
}

/* Moves a finished import into place: the old folder aside, the new one in, the old one
 * gone. False with the reason when it can't. */
static bool put_in_place(const fs::path &staging, const fs::path &out, std::string *why) {
  std::error_code error;
  fs::path old = out;
  old += ".old";
  fs::remove_all(old, error);
  if (fs::exists(out, error)) {
    fs::rename(out, old, error);
  }
  fs::rename(staging, out, error);
  if (error) {
    *why = error.message();
    return false;
  }
  fs::remove_all(old, error);
  return true;
}

/* ---- The music ------------------------------------------------------------------------- */

std::vector<std::string> music_import_args(const std::vector<std::string> &discs, const std::string &out) {
  std::vector<std::string> args;
  for (const std::string &disc : discs) {
    args.push_back("--disc");
    args.push_back(disc);
  }
  args.push_back("--out");
  args.push_back(out);
  args.push_back("--tempo");
  args.push_back(kOpeningTempo);
  return args;
}

bool opening_at_dreamcast_tempo(const std::string &folder) {
  std::error_code error;
  const fs::path path = to_path(folder) / "manifest.json";
  const auto size = fs::file_size(path, error);
  if (error || size == 0 || size > (16u << 20)) {
    return false;
  }
  std::string text((size_t)size, '\0');
  SDL_IOStream *file = SDL_IOFromFile(from_path(path).c_str(), "rb");
  if (file == nullptr) {
    return false;
  }
  const bool read = SDL_ReadIO(file, text.data(), text.size()) == text.size();
  SDL_CloseIO(file);
  if (!read) {
    return false;
  }
  /* "m0372_0": {...}: dcaudio writes a song's entry as one flat object. */
  size_t at = text.find("\"m0372_0\"");
  if (at == std::string::npos || (at = text.find('{', at)) == std::string::npos) {
    return false;
  }
  const size_t end = text.find('}', at);
  return end != std::string::npos && text.substr(at, end - at).find("\"tempo_ms\"") == std::string::npos;
}

struct DreamcastImport::Run {
  mutable std::mutex lock;
  DiscImport state;
  std::string folder;
  bool finished_unread = false;
  bool cancelled = false;
  int songs = 0; /* from dcaudio's "finished" line */
  double started = 0.0;
  Child child;
  std::thread thread;

  /* One line of dcaudio's output. */
  void line(const std::string &text, std::string *last_error, std::string *last_line) {
    std::lock_guard<std::mutex> guard(lock);
    int done = 0, total = 0, songs = 0;
    char label[64] = {0};
    if (std::sscanf(text.c_str(), "finished %d songs", &songs) == 1) {
      this->songs = songs;
    } else if (std::sscanf(text.c_str(), "renders %d", &total) == 1) {
      state.total = total;
    } else if (std::sscanf(text.c_str(), "done %d/%d %63[^ :]", &done, &total, label) >= 2) {
      state.done = done;
      state.total = total;
      state.song = label;
    } else if (text.compare(0, 6, "error ") == 0) {
      if (last_error->empty()) {
        *last_error = text.substr(6);
      }
    }
    if (!text.empty()) {
      *last_line = text;
    }
  }

  void work(std::string program, std::vector<std::string> args, fs::path out, fs::path staging) {
    std::string error, last_error, last_line, pending;
    bool started_ok;
    {
      std::lock_guard<std::mutex> guard(lock);
      started_ok = !cancelled && child.start(program, args, &error);
    }
    int status = -1;
    if (started_ok) {
      std::string chunk;
      while (child.read(&chunk)) {
        pending += chunk;
        size_t newline;
        while ((newline = pending.find('\n')) != std::string::npos) {
          std::string text = pending.substr(0, newline);
          if (!text.empty() && text.back() == '\r') {
            text.pop_back();
          }
          pending.erase(0, newline + 1);
          skies_log(SKIES_LOG_INFO, MODULE, "dcaudio: %s", text.c_str());
          line(text, &last_error, &last_line);
        }
      }
    }
    std::error_code fs_error;
    std::lock_guard<std::mutex> guard(lock);
    if (started_ok) {
      /* Under the lock, so cancel() never signals a process already reaped. Its output has
       * ended, so it is exiting. */
      status = child.wait();
    }
    if (cancelled) {
      fs::remove_all(staging, fs_error);
      state.phase = DiscImport::Phase::Idle;
      state.message = "Import cancelled.";
      return;
    }
    if (!started_ok || status != 0) {
      fs::remove_all(staging, fs_error);
      state.phase = DiscImport::Phase::Failed;
      state.message = !error.empty()        ? error
                      : !last_error.empty() ? last_error
                      : !last_line.empty()  ? "The importer stopped (" + last_line + ")."
                                            : "The importer stopped without a word (exit status " +
                                                  std::to_string(status) + ").";
      skies_log(SKIES_LOG_WARNING, MODULE, "the Dreamcast music import failed: %s", state.message.c_str());
      return;
    }
    std::string moved;
    if (!put_in_place(staging, out, &moved)) {
      state.phase = DiscImport::Phase::Failed;
      state.message = "The music was made, but couldn't be moved into " + from_path(out) + ": " + moved;
      return;
    }
    state.phase = DiscImport::Phase::Done;
    state.message = "The Dreamcast soundtrack is aboard: " + std::to_string(songs > 0 ? songs : state.total) +
                    " songs from your discs, which the game no longer needs.";
    finished_unread = true;
    skies_log(SKIES_LOG_INFO, MODULE, "the Dreamcast music is in %s", from_path(out).c_str());
  }
};

DreamcastImport::DreamcastImport() : run_(std::make_unique<Run>()) {}

DreamcastImport::~DreamcastImport() {
  cancel();
  if (run_->thread.joinable()) {
    run_->thread.join();
  }
}

void DreamcastImport::start(const std::vector<std::string> &discs, const std::string &folder) {
  {
    std::lock_guard<std::mutex> guard(run_->lock);
    if (run_->state.phase == DiscImport::Phase::Running) {
      return;
    }
  }
  if (run_->thread.joinable()) {
    run_->thread.join();
  }
  const std::string program = dcaudio_path();
  std::lock_guard<std::mutex> guard(run_->lock);
  run_->state = DiscImport{};
  run_->cancelled = false;
  run_->finished_unread = false;
  run_->songs = 0;
  if (program.empty()) {
    run_->state.phase = DiscImport::Phase::Failed;
    run_->state.message = "The importer (dcaudio) isn't beside the game.";
    return;
  }
  if (discs.empty()) {
    run_->state.phase = DiscImport::Phase::Failed;
    run_->state.message = "No Dreamcast discs to import from.";
    return;
  }
  const fs::path out = to_path(folder);
  fs::path staging = out;
  staging += ".importing";
  std::error_code error;
  fs::remove_all(staging, error);
  fs::create_directories(staging, error);
  const std::vector<std::string> args = music_import_args(discs, from_path(staging));
  run_->folder = folder;
  run_->state.phase = DiscImport::Phase::Running;
  run_->started = (double)SDL_GetTicksNS() / 1e9;
  skies_log(SKIES_LOG_INFO, MODULE, "importing the Dreamcast music from %zu disc(s) with %s", discs.size(),
            program.c_str());
  Run *run = run_.get();
  run_->thread = std::thread([run, program, args, out, staging] { run->work(program, args, out, staging); });
}

void DreamcastImport::cancel() {
  std::lock_guard<std::mutex> guard(run_->lock);
  if (run_->state.phase == DiscImport::Phase::Running) {
    run_->cancelled = true;
    run_->child.kill();
  }
}

DiscImport DreamcastImport::state() const {
  std::lock_guard<std::mutex> guard(run_->lock);
  DiscImport state = run_->state;
  if (state.phase == DiscImport::Phase::Running) {
    state.seconds = (double)SDL_GetTicksNS() / 1e9 - run_->started;
  }
  return state;
}

bool DreamcastImport::take_finished(std::string *folder) {
  std::lock_guard<std::mutex> guard(run_->lock);
  if (!run_->finished_unread) {
    return false;
  }
  run_->finished_unread = false;
  *folder = run_->folder;
  return true;
}

/* ---- The textures ---------------------------------------------------------------------- */

/* Runs dcaudio, handing `line` what it prints a line at a time. Its exit status, or -1 with
 * the reason. `child` is started and reaped under `lock`, so another thread that holds it may
 * kill the child while `*cancelled` says not to start one. */
static int run_dcaudio(const std::vector<std::string> &args, const std::function<void(const std::string &)> &line,
                       std::string *error, Child *child, std::mutex *lock, const std::atomic<bool> *cancelled) {
  const std::string program = dcaudio_path();
  if (program.empty()) {
    *error = "The importer (dcaudio) isn't beside the game.";
    return -1;
  }
  {
    std::lock_guard<std::mutex> guard(*lock);
    if (*cancelled || !child->start(program, args, error)) {
      return -1;
    }
  }
  std::string chunk, pending;
  while (child->read(&chunk)) {
    pending += chunk;
    size_t newline;
    while ((newline = pending.find('\n')) != std::string::npos) {
      std::string text = pending.substr(0, newline);
      if (!text.empty() && text.back() == '\r') {
        text.pop_back();
      }
      pending.erase(0, newline + 1);
      line(text);
    }
  }
  std::lock_guard<std::mutex> guard(*lock);
  return child->wait();
}

struct DreamcastTextures::Run {
  mutable std::mutex lock;
  DiscImport state;
  std::string folder;
  bool finished_unread = false;
  std::atomic<bool> cancelled{false};
  double started = 0.0;
  Child child;
  std::mutex child_lock;
  std::thread thread;

  void work(restorations::TextureImport import, fs::path out, fs::path staging) {
    import.cancelled = &cancelled;
    import.dcaudio = [this](const auto &args, const auto &line, std::string *error) {
      return run_dcaudio(args, line, error, &child, &child_lock, &cancelled);
    };
    import.progress = [this](float part, const char *doing) {
      std::lock_guard<std::mutex> guard(lock);
      state.total = 1000;
      state.done = std::max(state.done, (int)(part * 1000.0f));
      state.song = doing;
    };
    const restorations::TextureImportResult result = restorations::import_textures(import);
    std::error_code error;
    std::lock_guard<std::mutex> guard(lock);
    if (cancelled || !result.error.empty()) {
      fs::remove_all(staging, error);
      state.phase = cancelled ? DiscImport::Phase::Idle : DiscImport::Phase::Failed;
      state.message = cancelled ? "Import cancelled." : result.error;
      if (!cancelled) {
        skies_log(SKIES_LOG_WARNING, MODULE, "the Dreamcast texture import failed: %s", result.error.c_str());
      }
      return;
    }
    std::string moved;
    if (!put_in_place(staging, out, &moved)) {
      state.phase = DiscImport::Phase::Failed;
      state.message = "The textures were made, but couldn't be moved into " + from_path(out) + ": " + moved;
      return;
    }
    state.phase = DiscImport::Phase::Done;
    state.message = "The Dreamcast's textures are aboard: " + std::to_string(result.originals) + " originals, " +
                    std::to_string(result.full_size) + " in full size, " + std::to_string(result.faces) +
                    " faces and " + std::to_string(result.clouds) + " skies" +
                    (result.pose ? ", with Gilder's smoking victory pose," : "") +
                    " from your discs, which the game no longer needs.";
    finished_unread = true;
    skies_log(SKIES_LOG_INFO, MODULE,
              "the Dreamcast textures are in %s: %d originals, %d in full size, %d faces, %d clouds%s",
              from_path(out).c_str(), result.originals, result.full_size, result.faces, result.clouds,
              result.pose ? " and the victory pose" : "");
  }
};

DreamcastTextures::DreamcastTextures() : run_(std::make_unique<Run>()) {}

DreamcastTextures::~DreamcastTextures() {
  cancel();
  if (run_->thread.joinable()) {
    run_->thread.join();
  }
}

void DreamcastTextures::start(const std::string &gamecube_disc, const std::vector<std::string> &discs,
                              const std::string &folder) {
  if (state().phase == DiscImport::Phase::Running) {
    return;
  }
  if (run_->thread.joinable()) {
    run_->thread.join();
  }
  std::lock_guard<std::mutex> guard(run_->lock);
  run_->state = DiscImport{};
  run_->cancelled = false;
  run_->finished_unread = false;
  if (gamecube_disc.empty() || discs.empty()) {
    run_->state.phase = DiscImport::Phase::Failed;
    run_->state.message = discs.empty() ? "No Dreamcast discs to import from."
                                        : "Choose your GameCube disc first (Disc & Setup): the textures are "
                                          "matched to its own.";
    return;
  }
  const fs::path out = to_path(folder);
  fs::path staging = out;
  staging += ".importing";
  std::error_code error;
  fs::remove_all(staging, error);
  restorations::TextureImport import;
  import.gamecube = gamecube_disc;
  import.dreamcast = discs;
  import.folder = from_path(staging);
  run_->folder = folder;
  run_->state.phase = DiscImport::Phase::Running;
  run_->started = (double)SDL_GetTicksNS() / 1e9;
  Run *run = run_.get();
  run_->thread = std::thread([run, import, out, staging] { run->work(import, out, staging); });
}

void DreamcastTextures::cancel() {
  run_->cancelled = true;
  std::lock_guard<std::mutex> guard(run_->child_lock);
  run_->child.kill();
}

DiscImport DreamcastTextures::state() const {
  std::lock_guard<std::mutex> guard(run_->lock);
  DiscImport state = run_->state;
  if (state.phase == DiscImport::Phase::Running) {
    state.seconds = (double)SDL_GetTicksNS() / 1e9 - run_->started;
  }
  return state;
}

bool DreamcastTextures::take_finished(std::string *folder) {
  std::lock_guard<std::mutex> guard(run_->lock);
  if (!run_->finished_unread) {
    return false;
  }
  run_->finished_unread = false;
  *folder = run_->folder;
  return true;
}

} // namespace skies::launcher

/*
 * skies_import_dreamcast_textures (port; --import-dreamcast-textures, main.c).
 * In: the folder to make, and the command line, whose --disc is the GameCube disc and each
 *   --dreamcast-disc a Dreamcast one.
 * Out: 1 when the textures were made.
 * Side effects: writes the folder, over what it held.
 */
extern "C" int skies_import_dreamcast_textures(const char *folder, int argc, char **argv) {
  using namespace skies;
  restorations::TextureImport import;
  import.folder = folder;
  for (int i = 1; i + 1 < argc; i++) {
    if (std::strcmp(argv[i], "--disc") == 0) {
      import.gamecube = argv[i + 1];
    } else if (std::strcmp(argv[i], "--dreamcast-disc") == 0) {
      import.dreamcast.push_back(argv[i + 1]);
    }
  }
  if (import.gamecube.empty() || import.dreamcast.empty()) {
    skies_log(SKIES_LOG_ERROR, MODULE, "--import-dreamcast-textures needs --disc and a --dreamcast-disc");
    return 0;
  }
  Child child;
  std::mutex lock;
  const std::atomic<bool> never{false};
  import.dcaudio = [&](const auto &args, const auto &line, std::string *error) {
    return launcher::run_dcaudio(args, line, error, &child, &lock, &never);
  };
  const restorations::TextureImportResult result = restorations::import_textures(import);
  if (!result.error.empty()) {
    skies_log(SKIES_LOG_ERROR, MODULE, "the Dreamcast texture import failed: %s", result.error.c_str());
    return 0;
  }
  skies_log(SKIES_LOG_INFO, MODULE, "the Dreamcast textures are in %s: %d originals, %d in full size, %d faces, %d clouds%s",
            folder, result.originals, result.full_size, result.faces, result.clouds,
              result.pose ? " and the victory pose" : "");
  return 1;
}

/*
 * skies_import_dreamcast_music (port; --import-dreamcast-music, main.c).
 * In: the folder to make, and the command line, whose each --dreamcast-disc is a Dreamcast
 *   disc.
 * Out: 1 when the music was made.
 * Side effects: runs dcaudio as the launcher's import does (music_import_args) and writes
 *   the folder, over what it held.
 */
extern "C" int skies_import_dreamcast_music(const char *folder, int argc, char **argv) {
  using namespace skies::launcher;
  std::vector<std::string> discs;
  for (int i = 1; i + 1 < argc; i++) {
    if (std::strcmp(argv[i], "--dreamcast-disc") == 0) {
      discs.push_back(argv[i + 1]);
    }
  }
  DreamcastImport import;
  import.start(discs, folder);
  DiscImport state;
  while ((state = import.state()).phase == DiscImport::Phase::Running) {
    SDL_Delay(100);
  }
  if (state.phase != DiscImport::Phase::Done) {
    skies_log(SKIES_LOG_ERROR, MODULE, "the Dreamcast music import failed: %s", state.message.c_str());
    return 0;
  }
  skies_log(SKIES_LOG_INFO, MODULE, "%s", state.message.c_str());
  return 1;
}
