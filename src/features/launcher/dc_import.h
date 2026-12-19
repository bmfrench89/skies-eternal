/*
 * Importing the Dreamcast soundtrack and textures from the player's own discs
 * (docs/launcher.md, "Dreamcast soundtrack"; docs/restorations.md): the launcher runs
 * dcaudio (tools/dcaudio), a separate program shipped beside the game, on the discs, shows
 * its progress, and points the row the import is for at what it wrote. dcaudio is GPLv3 because it links
 * Highly Theoretical; the game only starts it and reads its output, and links none of it
 * (decision 0018). The textures also take the GameCube disc
 * (src/features/restorations/dreamcast_textures.cpp).
 */
#pragma once

#include "launcher_ui.h"

#include <memory>
#include <string>
#include <vector>

namespace skies::launcher {

/* Where dcaudio is: beside the game (dcaudio, dcaudio.exe), or on Android in the app's
 * native library folder as libdcaudio.so. Empty when it isn't there. */
std::string dcaudio_path();

/* Dreamcast disc images (.chd, or .gdi with its tracks) for Skies of Arcadia in these
 * folders and their subfolders, by path: in a folder `any` is true for, every image;
 * elsewhere only those whose path says "arcadia". */
std::vector<std::string> find_dreamcast_discs(const std::vector<std::pair<std::string, bool>> &folders);

/* The discs to import when the player picked these: the picks, and for a lone "Disc 1"
 * the "Disc 2" beside it. */
std::vector<std::string> with_other_disc(const std::vector<std::string> &picked);

/* The new game's opening scene is cut to the GameCube's m0372, which the Dreamcast plays
 * 1.6% faster, so the import renders the opening's song at this beat instead of its own
 * 722 ms: 734 ms stays within 0.07 s of the GameCube's through the scene (docs/audio.md,
 * "The opening's song"). dcaudio itself renders what the discs hold unless told. */
inline constexpr const char *kOpeningTempo = "m0372_0=734";

/* dcaudio's command line for importing the music from `discs` into `out`. */
std::vector<std::string> music_import_args(const std::vector<std::string> &discs, const std::string &out);

/* Whether the soundtrack in `folder` has the opening's song at the Dreamcast's own tempo:
 * an import from before 1.4.2, whose manifest gives m0372_0 no "tempo_ms". False when the
 * folder has no manifest or no m0372_0. */
bool opening_at_dreamcast_tempo(const std::string &folder);

class DreamcastImport {
public:
  DreamcastImport();
  ~DreamcastImport(); /* stops a running import */

  /* Runs dcaudio on the discs into <folder>.importing, and on success puts it in place of
   * <folder>. Does nothing while one runs. */
  void start(const std::vector<std::string> &discs, const std::string &folder);
  void cancel();
  /* The phase, the count, the last song and the message (DiscImport's other fields are
   * the host's). */
  DiscImport state() const;
  /* The folder once, the first time it is asked after an import finished. */
  bool take_finished(std::string *folder);

private:
  struct Run;
  std::unique_ptr<Run> run_;
};

/* The texture import (skies::restorations::import_textures), as DreamcastImport runs the
 * music's: in the background, into <folder>.importing, then in <folder>'s place. */
class DreamcastTextures {
public:
  DreamcastTextures();
  ~DreamcastTextures(); /* stops a running import */

  void start(const std::string &gamecube_disc, const std::vector<std::string> &discs, const std::string &folder);
  void cancel();
  DiscImport state() const; /* done of total is how far it is, song what it is doing */
  bool take_finished(std::string *folder);

private:
  struct Run;
  std::unique_ptr<Run> run_;
};

} // namespace skies::launcher
