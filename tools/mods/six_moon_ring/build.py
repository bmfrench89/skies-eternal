#!/usr/bin/env python3
"""Builds the Six-Moon Ring's hall and the patch the Sky Sanctum mod ships for it.

The Ring (room 360d) is a copy of the disc's room 028e (assets/mods/sky_sanctum/files/
field/a360d.mld.from) whose walls, floors and fittings are all new: modelled in Blender by
hall_build.py on the room's own walkable floor, textured with hall_textures.py's pictures
(drawn from scratch, each the name and size of one of the room's textures, so the file's
texture memory stays the disc's). The mod carries them as a patch from the disc's file
(a360d.mld.patch, docs/modding/files.md "A copy with a patch"), which holds only what is new.

    python3 tools/mods/six_moon_ring/build.py --disc <extracted disc>/files --blender <blender> [-o build/six_moon_ring]
                                              [--write-patch] [--look]

Steps, each in the output folder: the room exported to glTF (models.py export), the
textures (tex/), the hall (hall.glb), the room with the hall in place of its geometry
(a028e_hall.glb, hall_graft.py), the model file (a360d.mld, models.py import), and the
patch (a360d.mld.patch, tools/models/patch.py). --write-patch puts the patch into the mod;
--look renders the model file as the game draws it (look_*.png, hall_look.py).
"""

import argparse
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
MODELS = REPO / "tools" / "models"
MOD_PATCH = REPO / "assets" / "mods" / "sky_sanctum" / "files" / "field" / "a360d.mld.patch"
ROOM = "field/a028e.mld"


def run(*args):
    print("+", " ".join(str(a) for a in args), flush=True)
    subprocess.run([str(a) for a in args], check=True)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--disc", required=True, help="the extracted disc's files folder (holding field/a028e.mld)")
    p.add_argument("--blender", required=True, help="the Blender executable (5.x)")
    p.add_argument("-o", "--output", default=str(REPO / "build" / "six_moon_ring"))
    p.add_argument("--write-patch", action="store_true", help="put the patch into the mod")
    p.add_argument("--look", action="store_true", help="render the model file as the game draws it")
    a = p.parse_args()
    disc = Path(a.disc)
    out = Path(a.output)
    out.mkdir(parents=True, exist_ok=True)
    py = sys.executable
    room_file = disc / ROOM
    if not room_file.is_file():
        raise SystemExit(f"{room_file}: not found (give the extracted disc's files folder)")

    run(py, MODELS / "models.py", "export", room_file, "-o", out / "room", "--root", disc)
    run(py, HERE / "hall_textures.py", out / "tex")
    run(a.blender, "-b", "--python", HERE / "hall_build.py", "--", out / "tex", out / "hall.glb")
    run(py, HERE / "hall_graft.py", out / "room" / "field" / "a028e.glb", out / "hall.glb", out / "tex",
        out / "a028e_hall.glb")
    run(py, MODELS / "models.py", "import", room_file, out / "a028e_hall.glb", "-o", out / "a360d.mld")
    run(py, MODELS / "patch.py", "make", room_file, out / "a360d.mld", "-o", out / "a360d.mld.patch")
    if a.look:
        (out / "check" / "field").mkdir(parents=True, exist_ok=True)
        (out / "check" / "field" / "a360d.mld").write_bytes((out / "a360d.mld").read_bytes())
        run(py, MODELS / "models.py", "export", out / "check" / "field" / "a360d.mld", "-o", out / "check" / "glb",
            "--root", out / "check")
        run(a.blender, "-b", "--python", HERE / "hall_look.py", "--", out / "check" / "glb" / "field" / "a360d.glb",
            out / "look.png")
    if a.write_patch:
        MOD_PATCH.write_bytes((out / "a360d.mld.patch").read_bytes())
        print(f"wrote {MOD_PATCH.relative_to(REPO)}")


if __name__ == "__main__":
    main()
