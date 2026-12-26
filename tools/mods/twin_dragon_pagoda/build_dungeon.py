#!/usr/bin/env python3
"""Builds the Twin Dragon Pagoda's dungeon rooms and the patches the mod ships for them.

The pagoda's 26 rooms began as copies of three disc rooms, the shells (gen_rooms.py SHELLS;
shells.py). The dock on 028g is the last of them: all others are rooms of the mod's own
(build_rooms.py). For each shell this builds new walls, floors, ceiling and fittings on the
room's own walkable floor (dungeon_build.py, in Blender), textured with pictures drawn from
scratch, each the name and size of one of the room's textures (dungeon_textures.py), and
puts them in place of the room's own geometry (dungeon_graft.py). The mod carries each as
one patch from the disc's file that every room of the shell shares
(files/field/pagoda_<shell>.mld.patch, named on the second line of each room's
a362?.mld.from; docs/modding/files.md, "A copy with a patch").

    python3 tools/mods/twin_dragon_pagoda/build_dungeon.py --disc <extracted disc>/files --blender <blender>
                                                           [--shell 028g ...] [-o build/pagoda_dungeon]
                                                           [--write-patch] [--look]

Steps for each shell, in <output>/<shell>: the room exported to glTF (models.py export), the
textures (tex/), the dungeon (dungeon.glb, preview_*.png), the room with the dungeon in place
of its geometry (room_dungeon.glb), the model file (pagoda_<shell>.mld, models.py import) and
the patch (pagoda_<shell>.mld.patch, tools/models/patch.py). --write-patch puts the patches
into the mod and runs gen_rooms.py so the rooms name them; --look renders each model file as
the game draws it (look_*.png, tools/mods/six_moon_ring/hall_look.py).
"""

import argparse
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
MODELS = REPO / "tools" / "models"
MOD_FIELD = REPO / "assets" / "mods" / "twin_dragon_pagoda" / "files" / "field"
SHELLS = ("028g",)


def run(*args):
    print("+", " ".join(str(a) for a in args), flush=True)
    subprocess.run([str(a) for a in args], check=True)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--disc", required=True, help="the extracted disc's files folder (holding field/a028g.mld)")
    p.add_argument("--blender", required=True, help="the Blender executable (5.x)")
    p.add_argument("--shell", action="append", choices=SHELLS, help="build only this shell (again for more)")
    p.add_argument("-o", "--output", default=str(REPO / "build" / "pagoda_dungeon"))
    p.add_argument("--write-patch", action="store_true", help="put the patches into the mod")
    p.add_argument("--look", action="store_true", help="render each model file as the game draws it")
    a = p.parse_args()
    disc = Path(a.disc)
    py = sys.executable
    for shell in a.shell or SHELLS:
        out = Path(a.output) / shell
        out.mkdir(parents=True, exist_ok=True)
        room_file = disc / "field" / f"a{shell}.mld"
        if not room_file.is_file():
            raise SystemExit(f"{room_file}: not found (give the extracted disc's files folder)")
        model = out / f"pagoda_{shell}.mld"
        patch = out / f"pagoda_{shell}.mld.patch"
        run(py, MODELS / "models.py", "export", room_file, "-o", out / "room", "--root", disc)
        run(py, HERE / "dungeon_textures.py", shell, out / "tex")
        run(a.blender, "-b", "--python", HERE / "dungeon_build.py", "--", shell, out / "tex", out / "dungeon.glb",
            out / "preview.png")
        run(py, HERE / "dungeon_graft.py", shell, out / "room" / "field" / f"a{shell}.glb", out / "dungeon.glb", out / "tex",
            out / "room_dungeon.glb")
        run(py, MODELS / "models.py", "import", room_file, out / "room_dungeon.glb", "-o", model)
        run(py, MODELS / "patch.py", "make", room_file, model, "-o", patch)
        if a.look:
            look = out / "look"
            (look / "field").mkdir(parents=True, exist_ok=True)
            shutil.copyfile(model, look / "field" / f"a{shell}.mld")
            run(py, MODELS / "models.py", "export", look / "field" / f"a{shell}.mld", "-o", out / "look_glb", "--root", look)
            run(a.blender, "-b", "--python", REPO / "tools" / "mods" / "six_moon_ring" / "hall_look.py", "--",
                out / "look_glb" / "field" / f"a{shell}.glb", out / "look.png")
        if a.write_patch:
            shutil.copyfile(patch, MOD_FIELD / patch.name)
            print("wrote", MOD_FIELD / patch.name)
    if a.write_patch:
        run(py, HERE / "gen_rooms.py")


if __name__ == "__main__":
    main()
