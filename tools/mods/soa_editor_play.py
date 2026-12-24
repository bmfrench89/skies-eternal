#!/usr/bin/env python3
"""Lets soa-editor's Play start this port (docs/modding/soa-editor.md).

soa-editor (https://github.com/franadoriv/soa-editor) starts the program SOAL_PORT names and
tells it what to play in the environment: the scene, the project's built files and more. This
is that program: it turns them into this port's options and becomes the port, so the editor's
Stop closes the game.

    export SKIES_DISC=<your disc image>
    export SKIES_ETERNAL=<the skies-eternal program>     # default: this checkout's newest build
    SOAL_PORT=tools/mods/soa_editor_play.py soa-editor

SKIES_ARGS adds options of the port's own ("--widescreen --bloom"). macOS and Linux: Windows
starts only an .exe this way.
"""

import os
import shlex
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def newest_build(root):
    names = ("skies-eternal", "Skies Eternal.app/Contents/MacOS/skies-eternal")
    found = [p for name in names for p in (root / "build").glob(f"*/{name}") if p.is_file()]
    return max(found, key=lambda p: p.stat().st_mtime, default=None)


def command(env, root=ROOT):
    """The port's command line for what the editor asked for; ValueError says what is missing."""
    program = env.get("SKIES_ETERNAL") or newest_build(root)
    if not program or not Path(program).is_file():
        raise ValueError("no skies-eternal program: set SKIES_ETERNAL to it")
    disc = env.get("SKIES_DISC")
    if not disc or not Path(disc).exists():
        raise ValueError("no disc image: set SKIES_DISC to it (the port reads the image, not an extracted disc)")
    # The editor gives paths from its own checkout, where it also starts this.
    arguments = [str(program), "--disc", disc, "--no-scripts"]
    if env.get("SOAL_SCT_DIR"):
        files = Path(env["SOAL_SCT_DIR"]).absolute()
        if files.is_dir():  # none until the project has something built
            arguments += ["--files", str(files)]
    if env.get("SOAL_SCENE"):
        arguments += ["--start-scene", env["SOAL_SCENE"]]
    if env.get("SOAL_CARD"):  # a card of its own, so the player's saves are not touched
        card = Path(env["SOAL_CARD"]).absolute().parent / "skies-card"
        arguments += ["--card-dir", str(card)]
    return arguments + shlex.split(env.get("SKIES_ARGS", ""))


def main():
    try:
        arguments = command(os.environ)
    except ValueError as error:
        sys.exit(f"soa_editor_play: {error}")
    if "--card-dir" in arguments:
        Path(arguments[arguments.index("--card-dir") + 1]).mkdir(parents=True, exist_ok=True)
    print("soa_editor_play:", shlex.join(arguments), flush=True)
    os.execv(arguments[0], arguments)


if __name__ == "__main__":
    main()
