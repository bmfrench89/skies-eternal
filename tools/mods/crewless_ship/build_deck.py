#!/usr/bin/env python3
"""Builds the deck of the ghost ship (docs/crewless-ship.md): its pictures (deck_textures.py), its scene
(deck.py), and from that room 363a (tools/models/models.py room, docs/modding/rooms.md) and battle stage
s201 (models.py stage, docs/modding/stages.md). No game data goes in.

    python tools/mods/crewless_ship/build_deck.py --blender <blender> [room] [stage] [--write]

Without a part both are built. A Python with the bpy module does for Blender. The files go to
build/crewless_deck: pictures/, room.blend, stage.blend, plan.png (the room's floor from above, with where
the player gets to), a363a.mld, s201.sml and s201.sst, which --write copies into the mod.
"""

import argparse
import contextlib
import io
import os
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
FILES = os.path.join(ROOT, "assets", "mods", "crewless_ship", "files")
SAMPLES = 64                        # of the light at each corner
ROOM_DETAIL, STAGE_DETAIL = 13.0, 14.0      # the longest edge light changes along
LARGEST = 256                       # the largest side of a picture
MADE = {"room": ("a363a.mld",), "stage": ("s201.sml", "s201.sst")}
PLACE = {"room": "field", "stage": "battle"}
sys.path[:0] = [HERE, os.path.join(ROOT, "tools", "models")]
import deck_textures        # noqa: E402
import ground               # noqa: E402
import room                 # noqa: E402
import stage                # noqa: E402


def build(what, out, args):
    """The files of the room or of the stage, made in the folder `out`; raises room.RoomError if they
    cannot be used."""
    scene, pictures = os.path.join(out, what + ".blend"), os.path.join(out, "pictures")
    said = room.run_blender(args.blender, os.path.join(HERE, "deck.py"), [what, pictures, scene])
    print(next((line for line in said.splitlines() if line.startswith("wrote ")), said))
    if what == "stage":
        stage.command_stage(argparse.Namespace(
            scene=scene, output=os.path.join(out, "s201.sml"), blender=args.blender, bake=args.samples,
            detail=STAGE_DETAIL, least=None, texture_size=LARGEST))
        return
    printed = io.StringIO()
    with contextlib.redirect_stdout(printed):
        whole = room.command_room(argparse.Namespace(
            scene=scene, output=os.path.join(out, "a363a.mld"), name=None, start=None,
            plan=os.path.join(out, "plan.png"), blender=args.blender, bake=args.samples, detail=ROOM_DETAIL,
            least=None, cell=None, texture_size=LARGEST), ground.decompiled_ones())
    print(printed.getvalue(), end="")
    if "its see-through part is an object of its own" in printed.getvalue():
        # A script that shows and hides a lantern by its key would leave that part there.
        raise room.RoomError("a thing with a key has a see-through part; make that its own object")
    if not whole:
        raise room.RoomError("the room cannot be played as it is, so it does not go to the mod")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("parts", nargs="*", metavar="PART", help="room, stage (default both)")
    parser.add_argument("--blender", help="Blender, or a Python with the bpy module")
    parser.add_argument("--samples", type=int, default=SAMPLES,
                        help=f"of the light at each corner (default {SAMPLES})")
    parser.add_argument("-o", "--output", default=os.path.join(ROOT, "build", "crewless_deck"))
    parser.add_argument("--write", action="store_true", help="copy the files into the mod")
    args = parser.parse_args()
    if set(args.parts) - set(MADE):
        parser.error(f"the parts are {' and '.join(MADE)}")
    out = os.path.abspath(args.output)
    os.makedirs(out, exist_ok=True)
    deck_textures.write(os.path.join(out, "pictures"))
    for what in args.parts or MADE:
        try:
            build(what, out, args)
        except room.RoomError as e:
            sys.exit(f"build_deck.py: {e}")
        if args.write:
            to = os.path.join(FILES, PLACE[what])
            os.makedirs(to, exist_ok=True)
            for name in MADE[what]:
                shutil.copyfile(os.path.join(out, name), os.path.join(to, name))
                print(f"wrote {os.path.relpath(os.path.join(to, name), ROOT)}")


if __name__ == "__main__":
    main()
