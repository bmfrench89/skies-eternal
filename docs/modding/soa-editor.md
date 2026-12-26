# Mods made with soa-editor

[soa-editor](https://github.com/franadoriv/soa-editor) (MIT) is a scene editor for the USA
release: it moves and adds objects on a map, edits field scripts and dialogue, swaps
textures and makes new scenes. What it builds are files laid out as the disc is, which this
port reads as any mod's ([files.md](files.md)):

    skies-eternal --disc <disc> --files <project>/build

or copy what is in `<project>/build` into `mods/<mod>/files/` to install it. A built file
that started from the disc's is retail data: don't share it.

**New scenes.** A new scene borrows an existing scene's map, and the editor writes that down
in `build/aliases.txt`, one `new existing` pair a line
(`field/a201z.mld field/a201a.mld`). The port reads that file at the top of any mod's
`files/` folder or of `--files`, and gives the new name the existing file's contents: the
mod's version when a mod replaces it, else the disc's. A real file of the new name wins.

## Play in this port

Our fork of the editor, [itsendymion/soa-editor](https://github.com/itsendymion/soa-editor),
starts this port itself, on Windows, macOS and Linux. In **Editor → Editor Settings…**, under
Play, choose **Skies of Arcadia Eternal**, its program (`skies-eternal.exe`,
`Skies Eternal.app` or `skies-eternal`) and your disc image. Play then starts the open scene
([start-scene.md](../start-scene.md)) with the project's files, its window size and a card
folder of its own, and Stop closes the game. The port has to be newer than 1.6.1, the last
release without `--start-scene`; the editor says so when it isn't. For its `--play` option,
`SKIES_ETERNAL` and `SKIES_DISC` name the two instead.

The original editor starts the program `SOAL_PORT` names. `tools/mods/soa_editor_play.py`
passes what it asks for on to this port (macOS and Linux):

    export SKIES_DISC=<your disc image>
    export SKIES_ETERNAL=<the skies-eternal program>
    export SOAL_PORT=<this checkout>/tools/mods/soa_editor_play.py
    cargo run --release --manifest-path tools/soa-editor/Cargo.toml

Left out for now, either way: the lines the script has run are not coloured in the editor (it
reads them from a trace its own port writes), and the project's key settings are not used.

## Things to know

- **Text does not wrap.** A line longer than the screen (about 50 characters is the disc's
  longest in the scene tried) runs off its right edge, and a page has room for four lines
  under the speaker's name. Break lines yourself and keep to three a page, as the disc does.
- **Textures** go into the game's own texture memory, which is 12 MB, twice the console's.
  One 1024 x 1024 image is 2 MB of it. The log says when one did not fit.
- **Coming back from a new scene,** Vyse stands where the old scene's script puts him when
  it doesn't know where he came from, unless its script is told.

## What has been tried

2026-12-22, on the Mac, soa-editor at 7e1a975, all in the hideout under Pirate Isle
(`me002d`): a person moved, a line changed, a person added (drawn, solid, talks), imported
textures of 128 x 128 and 1024 x 1024 on the floor, a message of four pages, and a new scene
(`me002z`, by `aliases.txt`) entered and left. Play from the editor's command line and window
starts this port in the scene, and killing what it started, as its Stop does, closes the game.

2026-12-23, the fork: `--play` on the Mac with a moved person, and on Windows 11 (the Plex PC)
`--play`, then Editor Settings, Play and Stop clicked in the window. The Windows project was
empty, so an edited scene has not been played there. On Linux only the editor was run, with a
stand-in for the game.
