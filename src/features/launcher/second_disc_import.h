/*
 * Importing the European or Japanese disc from the launcher (docs/language.md, "Importing a
 * disc"): skies_disc_import (../language/disc_import.h) on a thread of its own, with its
 * progress for the panel under the disc's row.
 */
#pragma once

#include "launcher_ui.h"

#include <memory>
#include <string>

namespace skies::launcher {

class SecondDiscImport {
public:
  /* `id`: the disc's game id (SKIES_DISC_EU, SKIES_DISC_JP). */
  explicit SecondDiscImport(const char *id);
  ~SecondDiscImport(); /* stops a running import */

  /* Imports the image at `disc` (a path or a content:// address) into `folder`, made if
   * missing. Does nothing while one runs. */
  void start(const std::string &disc, const std::string &folder);
  void cancel();
  DiscImport state() const; /* done of total is how far it is */
  /* The imported file once, the first time it is asked after an import finished. */
  bool take_finished(std::string *file);

private:
  struct Run;
  std::unique_ptr<Run> run_;
};

} // namespace skies::launcher
