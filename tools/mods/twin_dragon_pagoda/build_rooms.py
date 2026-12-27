#!/usr/bin/env python3
"""Builds the Twin Dragon Pagoda's rooms and its rock in the sky (docs/twin-dragon-pagoda.md): each
one's pictures, its scene, and its model file (tools/models/models.py room and island,
docs/modding/rooms.md and islands.md). No game data goes in.

    python tools/mods/twin_dragon_pagoda/build_rooms.py --blender <blender> [ROOM...] [--write]

ROOM is a room's letter (b is the Great Gate Hall, 362b), or `isle` for the rock on the world
map; without one they are all built. A Python with the bpy module does for Blender. For room b the
files go to build/pagoda/b: pictures/, b.blend, plan.png (the floor from above, with where the player
gets to) and a362b.mld, which --write copies into the mod.

To change a room by hand, open its .blend in Blender, save it under another name, and give it
back with --scene. The things to touch and the start are objects of the scene too; what a door
does is in gen_rooms.py.
"""

import argparse
import contextlib
import importlib
import io
import os
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
FIELD = os.path.join(ROOT, "assets", "mods", "twin_dragon_pagoda", "files", "field")
SAMPLES, DETAIL = 64, 16.0          # of the light at each corner; the longest edge light changes along
# Each room: the script of its scene, what that is told, and the module that draws its pictures.
ROOMS = {"a": ("dock.py", [], "dock_textures"),
         "b": ("gate_hall.py", [], "gate_hall_textures"),
         **{letter: ("floor_one.py", [letter], "floor_one_textures") for letter in "cdefghi"},
         **{letter: ("floor_two.py", [letter], "floor_two_textures") for letter in "jklmnopq"},
         **{letter: ("floor_three.py", [letter], "floor_three_textures") for letter in "rstuvwxy"},
         "z": ("summit.py", [], "summit_textures"),
         "isle": ("isle.py", [], "isle_textures")}
ISLE_PICTURES = 128                 # the largest side: it is there beside the disc's whole map
sys.path[:0] = [HERE, os.path.join(ROOT, "tools", "models")]
import ground               # noqa: E402
import island               # noqa: E402
import room                 # noqa: E402


def build(letter, out, args, scene=None):
    """The file of a room or of the isle, made in the folder `out`; raises room.RoomError if it cannot be
    played."""
    os.makedirs(out, exist_ok=True)
    if scene is None:
        script, told, pictures = ROOMS[letter]
        scene, folder = os.path.join(out, letter + ".blend"), os.path.join(out, "pictures")
        importlib.import_module(pictures).write(folder)
        said = room.run_blender(args.blender, os.path.join(HERE, script), [*told, folder, scene])
        print(next((line for line in said.splitlines() if line.startswith("wrote ")), said))
    if letter == "isle":
        made = os.path.join(out, "isle362.mld")
        island.command_island(argparse.Namespace(scene=scene, output=made, blender=args.blender, bake=args.samples,
                                                 detail=DETAIL, least=None, texture_size=ISLE_PICTURES))
        return made
    made = os.path.join(out, f"a362{letter}.mld")
    said = io.StringIO()
    with contextlib.redirect_stdout(said):
        whole = room.command_room(argparse.Namespace(
            scene=scene, output=made, name=None, start=None, plan=os.path.join(out, "plan.png"), blender=args.blender,
            bake=args.samples, detail=DETAIL, least=None, cell=None, texture_size=room.MAX_TEXTURE),
            ground.decompiled_ones())
    print(said.getvalue(), end="")
    if "its see-through part is an object of its own" in said.getvalue():
        # The rooms' scripts show and hide things by the keys gen_rooms.py has, and would leave that part there.
        raise room.RoomError(f"room {letter}: a thing with a key has a see-through part; make that its own object")
    if not whole:
        raise room.RoomError(f"room {letter} cannot be played as it is, so it does not go to the mod")
    return made


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("rooms", nargs="*", metavar="ROOM", help=f"which rooms: {' '.join(ROOMS)} (default all)")
    parser.add_argument("--blender", help="Blender, or a Python with the bpy module")
    parser.add_argument("--scene", metavar="FILE.blend", help="a scene saved by hand, in place of the one room's own")
    parser.add_argument("--samples", type=int, default=SAMPLES,
                        help=f"of the light at each corner (default {SAMPLES})")
    parser.add_argument("-o", "--output", default=os.path.join(ROOT, "build", "pagoda"))
    parser.add_argument("--write", action="store_true", help="copy the rooms' files into the mod")
    args = parser.parse_args()
    unknown = [r for r in args.rooms if r not in ROOMS]
    if unknown:
        parser.error(f"no room {', '.join(unknown)} here; there are {' '.join(ROOMS)}")
    if args.scene and len(args.rooms) != 1:
        parser.error("--scene is for one room: say which")
    for letter in args.rooms or ROOMS:
        try:
            made = build(letter, os.path.join(os.path.abspath(args.output), letter), args, args.scene)
        except room.RoomError as e:
            sys.exit(f"build_rooms.py: {e}")
        if args.write:
            to = os.path.join(FIELD, os.path.basename(made))
            shutil.copyfile(made, to)
            print(f"wrote {os.path.relpath(to, ROOT)}")


if __name__ == "__main__":
    main()
