/*
 * The Dreamcast's textures, from the player's own discs (docs/restorations.md).
 *
 * Legends changed some of the Dreamcast game's pictures and shrank others. The import makes
 * a texture pack (docs/texture-packs.md) that puts them back, in four folders, and keeps the
 * files of a pose Legends replaced in a fifth:
 *
 *   originals/  the pictures Legends repainted to take out drink, tobacco and bare skin,
 *               by name (dreamcast_textures.cpp's list)
 *   full-size/  every picture the Dreamcast has in a larger size, most of them the battle
 *               effects'
 *   faces/      the 64x64 faces and their expressions that kept their size, which the
 *               GameCube's block compression (CMPR) smudged round the eyes
 *   clouds/     the opening's clouds and sky, whose GameCube palettes have half the
 *               Dreamcast's steps of transparency, so they look blotchy (by name, the
 *               clouds[] list)
 *   pose/       the three files Gilder's smoking victory pose is in, as they are on the
 *               disc (smoking_pose.c makes the GameCube's from them as the game starts)
 *
 * A pack names a texture by the hash of the GameCube's data, so the import reads both games'
 * discs: the names and hashes from the GameCube's, the pictures from the Dreamcast's. It
 * holds no list of hashes, and works for a disc of any region.
 */
#pragma once

#include <atomic>
#include <functional>
#include <string>
#include <vector>

namespace skies::restorations {

struct TextureImport {
  std::string gamecube;               /* the GameCube disc image: a path or an address SDL opens */
  std::vector<std::string> dreamcast; /* the Dreamcast disc images (.chd, .gdi) */
  std::string folder;                 /* where the four folders go; made if missing */
  /* Runs dcaudio with these arguments, handing each line it prints to `line`, and returns
   * its exit status, or -1 with the reason. */
  std::function<int(const std::vector<std::string> &args, const std::function<void(const std::string &)> &line,
                    std::string *error)>
      dcaudio;
  /* How far it is, 0 to 1, and what it is doing. Called from the thread that imports. */
  std::function<void(float part, const char *doing)> progress;
  const std::atomic<bool> *cancelled = nullptr; /* checked between files */
};

struct TextureImportResult {
  int originals = 0; /* files written to each folder */
  int full_size = 0;
  int faces = 0;
  int clouds = 0;
  bool pose = false; /* the smoking victory pose's files were on the discs */
  std::string error; /* why it failed, or empty */
};

/* Makes the pack. Runs for some seconds; not for the game thread. */
TextureImportResult import_textures(const TextureImport &import);

} // namespace skies::restorations
