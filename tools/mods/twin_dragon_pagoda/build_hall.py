#!/usr/bin/env python3
"""Builds the Great Gate Hall, the Twin Dragon Pagoda's room 362b (docs/twin-dragon-pagoda.md,
slice 5): its pictures (gate_hall_textures.py), its scene (gate_hall.py) and the room's model
file (tools/models/models.py room, docs/modding/rooms.md). No game data goes in.

    python tools/mods/twin_dragon_pagoda/build_hall.py --blender <blender> [--write]

A Python with the bpy module does for Blender. The files go to build/gate_hall: pictures/,
gate_hall.blend, plan.png (the floor from above, with where the player gets to) and
a362b.mld, which --write copies into the mod.

To change the hall by hand, open gate_hall.blend in Blender, save it under another name, and
give it back with --scene. The things to touch and the start are objects of the scene too;
what a door does is in gen_rooms.py.
"""

import argparse
import os
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
FIELD = os.path.join(ROOT, "assets", "mods", "twin_dragon_pagoda", "files", "field")
NAME = "a362b.mld"
SAMPLES, DETAIL = 64, 16.0          # of the light at each corner; the longest edge light changes along
sys.path[:0] = [HERE, os.path.join(ROOT, "tools", "models")]
import gate_hall_textures   # noqa: E402
import ground               # noqa: E402
import room                 # noqa: E402


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--blender", help="Blender, or a Python with the bpy module")
    parser.add_argument("--scene", metavar="FILE.blend", help="a scene saved by hand, in place of gate_hall.py's")
    parser.add_argument("--samples", type=int, default=SAMPLES, help=f"of the light at each corner (default {SAMPLES})")
    parser.add_argument("-o", "--output", default=os.path.join(ROOT, "build", "gate_hall"))
    parser.add_argument("--write", action="store_true", help="copy the room's file into the mod")
    args = parser.parse_args()
    out = os.path.abspath(args.output)
    os.makedirs(out, exist_ok=True)
    scene = args.scene
    try:
        if scene is None:
            scene = os.path.join(out, "gate_hall.blend")
            pictures = os.path.join(out, "pictures")
            gate_hall_textures.write(pictures)
            said = room.run_blender(args.blender, os.path.join(HERE, "gate_hall.py"), [pictures, scene])
            print(next((line for line in said.splitlines() if line.startswith("wrote ")), said))
        made = os.path.join(out, NAME)
        whole = room.command_room(argparse.Namespace(
            scene=scene, output=made, name=None, start=None, plan=os.path.join(out, "plan.png"), blender=args.blender,
            bake=args.samples, detail=DETAIL, least=None, cell=None, texture_size=room.MAX_TEXTURE),
            ground.decompiled_ones())
    except room.RoomError as e:
        sys.exit(f"build_hall.py: {e}")
    if not whole:
        sys.exit("build_hall.py: the room cannot be played as it is, so nothing goes to the mod")
    if args.write:
        shutil.copyfile(made, os.path.join(FIELD, NAME))
        print(f"wrote {os.path.relpath(os.path.join(FIELD, NAME), ROOT)}")


if __name__ == "__main__":
    main()
