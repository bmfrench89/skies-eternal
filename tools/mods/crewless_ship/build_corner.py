#!/usr/bin/env python3
"""Builds the lamplighter's corner on Sailors' Island: the old man, his board of six posters, and the lanterns on its hooks.

    python tools/mods/crewless_ship/build_corner.py --blender <blender, or a python with bpy>
        [--skins FOLDER] [-o build/corner] [--write]

One small file comes out, files/field/a004acm.mld, which the mod's script asks for as the party enters the town
(events/add/me004a.lua, written by gen_towns.py). The man is made as one of the crew is, but never fights: crew/tallow_shape.py,
_body.py and _moves.py. The board and the lanterns are crew/board.py, what is drawn on the posters is crew/posters.py.
--skins takes the skin Blender made in an earlier run (tallow.json).
"""

import argparse
import hashlib
import importlib
import json
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
PAGODA = HERE.parent / "twin_dragon_pagoda"
for folder in (PAGODA, HERE / "crew"):
    if str(folder) not in sys.path:
        sys.path.insert(0, str(folder))
import people       # noqa: E402,F401  (it finds the folders of the next)
from pearl_file import FADING, model_file, room      # noqa: E402

FILE = "a004acm"
FINE = (0.03, 100.0, 0.01)
MOST = 700_000


def skin(folder, blender):
    path = Path(folder) / "tallow.json"
    if blender:
        path.parent.mkdir(parents=True, exist_ok=True)
        room.run_blender(blender, PAGODA / "guardians" / "sculpt_blender.py", ["tallow_shape", str(path), str(HERE / "crew")])
    return json.loads(path.read_text(encoding="utf-8"))


def man(made):
    """(the model file of the old man, its report)."""
    body, moves = importlib.import_module("tallow_body"), importlib.import_module("tallow_moves")
    rig = body.build(made)
    return model_file("tallow", [rig.root], body.pictures(made), kind=FADING, tolerance=FINE,
                      motions=[moves.play(rig, m) for m in moves.MOTIONS])


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--blender", help="the Blender program (5.x), or a Python with the bpy module")
    p.add_argument("--skins", help="a folder with the skin of an earlier run")
    p.add_argument("--man", action="store_true", help="the old man alone: his model file, to look at")
    p.add_argument("-o", "--output", default=str(REPO / "build" / "corner"))
    p.add_argument("--write", action="store_true", help="copy the file into the mod")
    a = p.parse_args()
    if not a.blender and not a.skins:
        p.error("name Blender (--blender), or the folder of the skin it made (--skins)")
    out = Path(a.output)
    data, report = man(skin(a.skins or out / "skins", a.blender))
    print(f"tallow: {report['parts']} parts, {report['corners']} corners, {report['triangles']} triangles, "
          f"{len(data)} bytes")
    if a.man:
        (out / "tallow.mld").write_bytes(data)
        return
    corner = importlib.import_module("board")
    made = corner.town_file_of(data)
    if len(made) > MOST:
        raise SystemExit(f"{FILE}.mld is too large: {len(made)} bytes")
    for root in [out] + ([REPO / "assets" / "mods" / "crewless_ship" / "files"] if a.write else []):
        (root / "field").mkdir(parents=True, exist_ok=True)
        (root / "field" / f"{FILE}.mld").write_bytes(made)
    print(f"field/{FILE}.mld: {len(made)} bytes, sha1 {hashlib.sha1(made).hexdigest()}")


if __name__ == "__main__":
    main()
