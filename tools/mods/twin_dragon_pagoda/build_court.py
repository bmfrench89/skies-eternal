#!/usr/bin/env python3
"""Builds the Moon Court, the battle stage of the Twin Dragon Pagoda's seven fights
(docs/twin-dragon-pagoda.md): its pictures (moon_court_textures.py), its scene (moon_court.py)
and the stage's two files (tools/models/models.py stage, docs/modding/stages.md). No game data
goes in.

    python tools/mods/twin_dragon_pagoda/build_court.py --blender <blender> [--write]

A Python with the bpy module does for Blender. The files go to build/moon_court: pictures/,
moon_court.blend, and s200.sml and s200.sst, which --write copies into the mod.

To change the court by hand, open moon_court.blend in Blender, save it under another name, and
give it back with --scene. The rooms ask for the stage by its number, in gen_rooms.py.
"""

import argparse
import os
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
BATTLE = os.path.join(ROOT, "assets", "mods", "twin_dragon_pagoda", "files", "battle")
# Of the light at each corner; the longest edge light changes along; the largest side of a picture.
SAMPLES, DETAIL, LARGEST = 64, 14.0, 512
sys.path[:0] = [HERE, os.path.join(ROOT, "tools", "models")]
import gen_rooms            # noqa: E402
import moon_court_textures  # noqa: E402
import room                 # noqa: E402
import stage                # noqa: E402

NAME = f"s{gen_rooms.STAGE}"


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--blender", help="Blender, or a Python with the bpy module")
    parser.add_argument("--scene", metavar="FILE.blend", help="a scene saved by hand, in place of moon_court.py's")
    parser.add_argument("--samples", type=int, default=SAMPLES,
                        help=f"of the light at each corner (default {SAMPLES})")
    parser.add_argument("-o", "--output", default=os.path.join(ROOT, "build", "moon_court"))
    parser.add_argument("--write", action="store_true", help="copy the stage's files into the mod")
    args = parser.parse_args()
    out = os.path.abspath(args.output)
    os.makedirs(out, exist_ok=True)
    scene = args.scene
    try:
        if scene is None:
            scene = os.path.join(out, "moon_court.blend")
            pictures = os.path.join(out, "pictures")
            moon_court_textures.write(pictures)
            said = room.run_blender(args.blender, os.path.join(HERE, "moon_court.py"), [pictures, scene])
            print(next((line for line in said.splitlines() if line.startswith("wrote ")), said))
        stage.command_stage(argparse.Namespace(
            scene=scene, output=os.path.join(out, NAME + ".sml"), blender=args.blender, bake=args.samples,
            detail=DETAIL, least=None, texture_size=LARGEST))
    except room.RoomError as e:
        sys.exit(f"build_court.py: {e}")
    if args.write:
        os.makedirs(BATTLE, exist_ok=True)
        for name in (NAME + ".sml", NAME + ".sst"):
            shutil.copyfile(os.path.join(out, name), os.path.join(BATTLE, name))
            print(f"wrote {os.path.relpath(os.path.join(BATTLE, name), ROOT)}")


if __name__ == "__main__":
    main()
