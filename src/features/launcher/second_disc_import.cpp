/* Importing the European or Japanese disc from the launcher (second_disc_import.h). */

#include "second_disc_import.h"

#include "../language/disc_import.h"

#include <SDL3/SDL_filesystem.h>

#include <atomic>
#include <cstdio>
#include <mutex>
#include <thread>

namespace skies::launcher {

struct SecondDiscImport::Run {
  const char *id;
  mutable std::mutex lock;
  DiscImport state;
  std::string file;
  bool finished_unread = false;
  std::atomic<bool> cancelled{false};
  std::thread thread;

  static int progress(void *context, float part) {
    Run *run = static_cast<Run *>(context);
    std::lock_guard<std::mutex> guard(run->lock);
    run->state.total = 1000;
    run->state.done = (int)(part * 1000.0f);
    return !run->cancelled;
  }

  void work(const std::string &disc, const std::string &folder) {
    const std::string to = folder + "/" + skies_disc_import_name(id);
    SkiesDiscImportResult result{};
    SDL_CreateDirectory(folder.c_str()); /* a failure shows as the file's */
    const bool imported = skies_disc_import(id, disc.c_str(), to.c_str(), progress, this, &result) != 0;
    std::lock_guard<std::mutex> guard(lock);
    if (!imported) {
      state.phase = result.cancelled ? DiscImport::Phase::Idle : DiscImport::Phase::Failed;
      state.message = result.cancelled ? "Import cancelled." : result.error;
      return;
    }
    char line[256];
    std::snprintf(line, sizeof line,
                  "Imported and checked: %d files, %.0f MB. The game no longer reads the original image, so you can "
                  "move it off this device. Keep a copy: a later version may need to import again.",
                  result.files, (double)result.bytes / 1e6);
    state.phase = DiscImport::Phase::Done;
    state.message = line;
    file = to;
    finished_unread = true;
  }
};

SecondDiscImport::SecondDiscImport(const char *id) : run_(std::make_unique<Run>()) { run_->id = id; }

SecondDiscImport::~SecondDiscImport() {
  cancel();
  if (run_->thread.joinable()) {
    run_->thread.join();
  }
}

void SecondDiscImport::start(const std::string &disc, const std::string &folder) {
  if (state().phase == DiscImport::Phase::Running) {
    return;
  }
  if (run_->thread.joinable()) {
    run_->thread.join();
  }
  std::lock_guard<std::mutex> guard(run_->lock);
  run_->state = DiscImport{};
  run_->state.phase = DiscImport::Phase::Running;
  run_->cancelled = false;
  run_->finished_unread = false;
  Run *run = run_.get();
  run_->thread = std::thread([run, disc, folder] { run->work(disc, folder); });
}

void SecondDiscImport::cancel() { run_->cancelled = true; }

DiscImport SecondDiscImport::state() const {
  std::lock_guard<std::mutex> guard(run_->lock);
  return run_->state;
}

bool SecondDiscImport::take_finished(std::string *file) {
  std::lock_guard<std::mutex> guard(run_->lock);
  if (!run_->finished_unread) {
    return false;
  }
  run_->finished_unread = false;
  *file = run_->file;
  return true;
}

} // namespace skies::launcher
