#!/usr/bin/env python3
"""Builds the fight files of the pagoda's guardians, each a fighter of the mod's own.

    python tools/mods/twin_dragon_pagoda/build_guardians.py --blender <blender, or a python with bpy>
        [--only ikazuchi] [--skins FOLDER] [-o build/guardians] [--write]

For each guardian of GUARDIANS two files come out in the game's own format, all from this repository:
mg<model>.mld, the body with its motions, and f0500<kind>.mlk, the lights and the cameras it brings to a
battle. What makes one is in guardians/: <name>_shape.py is its body in clay, which sculpt_blender.py turns into a
skin of triangles, <name>_body.py paints it, dresses it and hangs it on its joints, <name>_moves.py moves it,
<name>_lights.py makes its lights and says from where they are seen. docs/modding/models.md, "A body made of clay",
tells how the tools work. The same skin gives the same bytes every time. --skins takes the skins Blender made in an
earlier run (<name>.json) instead of starting it. --write copies the files into the mod.

What the battle does with them is in the mod's effects/bchara/: mg<model>_std.lua says which motion an action
plays, mg<model>0_std.lua which light is shown when. This script reads both and stops when one asks for something
the files here do not hold.
"""

import argparse
import hashlib
import importlib
import json
import re
import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
for folder in (HERE, HERE / "guardians", HERE.parent / "dragon_pearl"):
    if str(folder) not in sys.path:
        sys.path.insert(0, str(folder))
import pearl_textures as T      # noqa: E402
import shots        # noqa: E402
import twin_tags        # noqa: E402
from pearl_file import FADING, MOST_PARTS, model_file, ninja, nw, preorder, room      # noqa: E402

MOD = REPO / "assets" / "mods" / "twin_dragon_pagoda"
# Each guardian, and the crows and the shades that serve one: its model, and the first id of its lights.
GUARDIANS = {"ikazuchi": (302, 5001900), "utsusemi": (303, 5002000), "hayate": (304, 5002100), "crow": (305, 5002200),
             "shirasagi": (306, 5002300), "raikirin": (307, 5002400), "kiri": (308, 5002500), "shade": (309, 5002600)}
CAMERAS_AT = 50     # its first camera is this many ids after its first light
BODY_FINE, LIGHT_FINE = (0.03, 100.0, 0.01), (0.05, 180.0, 0.01)
MOST_BODY, MOST_LIGHTS = 1_150_000, 1_000_000


def kind(model):
    """The battle's kind of an enemy model: what its archive is named by."""
    return model + 0x80


class Guardian:
    """A fighter of a mod's own, from what makes one to its two files. Another mod's are a class of their own with these
    said anew (crewless_ship/build_crew.py)."""
    ALL, MOD, TAGS, SHAPES = GUARDIANS, MOD, twin_tags.NAMES, HERE / "guardians"

    def __init__(self, name):
        self.name = name
        self.model, self.first = self.ALL[name]
        self.body, self.moves, self.lights = (importlib.import_module(f"{name}_{what}")
                                              for what in ("body", "moves", "lights"))
        self.light_ids = {n: self.first + k for k, n in enumerate(self.lights.SHOWN)}
        self.shot_ids = {n: self.first + CAMERAS_AT + k for k, n in enumerate(self.lights.SHOTS)}

    def skin(self, folder, blender):
        """What Blender makes of its clay: from an earlier run, or now."""
        path = Path(folder) / f"{self.name}.json"
        if blender:
            path.parent.mkdir(parents=True, exist_ok=True)
            room.run_blender(blender, HERE / "guardians" / "sculpt_blender.py", [f"{self.name}_shape", str(path),
                                                                                                 str(self.SHAPES)])
        return json.loads(path.read_text(encoding="utf-8"))

    def model_file(self, skin):
        tag = twin_tags.tag_name(self.model)
        pictures = {**self.body.pictures(skin), tag: twin_tags.tag(self.name, self.TAGS)}
        rig = self.body.build(skin)
        self.check_parts(rig)
        motions = [self.moves.play(rig, m) for m in self.moves.MOTIONS]
        data, report = model_file(f"mg{self.model}", [rig.root], pictures, kind=FADING,
                                  tolerance=getattr(self.moves, "FINE", BODY_FINE), motions=motions, also=[tag])
        back = ninja.ModelFile(data, f"mg{self.model}")
        lengths = [m.frames for m in back.records[0].motions]
        if lengths != [m.frames for m in self.moves.MOTIONS.values()] or len(back.records) != 1:
            raise SystemExit(f"{self.name}: its motions read back as {lengths}")
        if len(back.records[0].motions[0].nodes) > MOST_PARTS or len(data) > MOST_BODY:
            raise SystemExit(f"{self.name}: too large, {report}, {len(data)} bytes")
        return data, report

    def archive(self):
        pictures, members = T.pictures(), []
        for name, key in self.light_ids.items():
            make, first, last = self.lights.SHOWN[name]
            roots, frames = make(first, last + 1)
            data, _ = model_file(f"e{key}", roots, pictures, frames, tolerance=LIGHT_FINE)
            if ninja.ModelFile(data, f"e{key}").records[0].motions[0].frames < last - first + 2:
                raise SystemExit(f"{self.name}: the motion of {name} is shorter than it is shown")
            members.append((key, data))
        for name, key in self.shot_ids.items():
            members.append((key, shots.shot_file(name, key, *self.lights.SHOTS[name], self.lights.MIDDLE,
                                                 self.lights.NEAREST)))
        data = nw.archive(members, struct.pack(">hhhh", -1, -1, 0, -1))
        if ninja.archive_members(data) != members or len(data) > MOST_LIGHTS:
            raise SystemExit(f"{self.name}: its lights' archive does not read back, or is too large ({len(data)})")
        return data

    def files(self, skin):
        """{path in the mod's files: what it holds}, and the report of the model."""
        data, report = self.model_file(skin)
        return {f"bchara/mg{self.model}.mld": data, f"beff/f0500{kind(self.model):04x}.mlk": self.archive()}, report

    def check_parts(self, rig):
        """Where the guardian's program finds the parts it shows and hides (self.show_part): by their number in the
        model. The body's ASKED says which name in enemies.lua stands for which part."""
        found = {part.name: n for n, part in enumerate(preorder([rig.root]))}
        program = (self.MOD / "enemies.lua").read_text(encoding="utf-8")
        for name, part in getattr(self.body, "ASKED", {}).items():
            asked = re.findall(rf"^local {name} = (\d+)", program, re.M)
            if asked != [str(found[part])]:
                raise SystemExit(f"enemies.lua: {name} is {asked}, and {part} is the part {found[part]} of the model")
        if self.name == "shirasagi":
            row = [found[f"moonfeather{k + 1}"] for k in range(3)]
            if row != list(range(row[0], row[0] + 3)) or found["halo"] != row[2] + 1:
                raise SystemExit(f"enemies.lua counts on from FIRST_FEATHER, and the halo is next; they are {row} "
                                 f"and {found['halo']} of the model")
        if self.name != "utsusemi":
            return
        moons = [found[f"moon{k + 1}"] for k in range(len(self.body.MOONS))]
        if moons != list(range(moons[0], moons[0] + len(moons))):
            raise SystemExit(f"enemies.lua counts on from FIRST_MOON; the moons are the parts {moons} of the model")
        moves = (self.MOD / "tables" / "guardians.lua").read_text(encoding="utf-8")
        beams = re.findall(r"^local MOONS = \{(.*?)\}", moves, re.M)
        if [re.findall(r'"([^"]+)"', b.lower()) for b in beams] != [list(self.body.MOONS)]:
            raise SystemExit(f"tables/guardians.lua: the beams are {beams}, and the mirror turns {self.body.MOONS}")

    def check_scripts(self):
        """The mod's Lua files ask for motions and lights that are here, at the frames they were made for."""
        scripts = self.MOD / "effects" / "bchara"
        records = (scripts / f"mg{self.model}_std.lua").read_text(encoding="utf-8")
        names = re.findall(r'^local MOTIONS = \{(.*?)\}', records, re.M | re.S)
        if not names or re.findall(r'"([^"]+)"', names[0]) != list(self.moves.MOTIONS):
            raise SystemExit(f"mg{self.model}_std.lua: its MOTIONS are not {list(self.moves.MOTIONS)}")
        scenes = (scripts / f"mg{self.model}0_std.lua").read_text(encoding="utf-8")
        made = {key: self.lights.SHOWN[n][1:] for n, key in self.light_ids.items()}
        made.update({key: self.lights.SHOTS[n][:2] for n, key in self.shot_ids.items()})
        asked = {(int(k), int(a), int(b)) for k, a, b in re.findall(r"\{ (\d{7}), (\d+), (\d+) \}", scenes)}
        if {k for k, _, _ in asked} != set(made):
            raise SystemExit(f"{self.name}: the scenes show {sorted(asked)}, and the files here are {sorted(made)}")
        for key, a, b in asked:
            if (a, b) != made[key] and key < self.first + CAMERAS_AT or b - a > made[key][1] - made[key][0]:
                raise SystemExit(f"{self.name}: {key} is shown from {a} to {b}, and was made for {made[key]}")


def main(fighters=Guardian, about=__doc__, folder="guardians"):
    p = argparse.ArgumentParser(description=about, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--blender", help="the Blender program (5.x), or a Python with the bpy module")
    p.add_argument("--skins", help="a folder with the skins of an earlier run")
    p.add_argument("--only", choices=list(fighters.ALL), action="append", help="this fighter alone")
    p.add_argument("-o", "--output", default=str(REPO / "build" / folder))
    p.add_argument("--write", action="store_true", help="copy the files into the mod")
    args = p.parse_args()
    if not args.blender and not args.skins:
        p.error("name Blender (--blender), or the folder of the skins it made (--skins)")
    out = Path(args.output)
    for name in args.only or fighters.ALL:
        one = fighters(name)
        one.check_scripts()
        files, report = one.files(one.skin(args.skins or out / "skins", args.blender))
        print(f"{name}: {report['parts']} parts, {report['corners']} corners, {report['triangles']} triangles, "
              f"{len(one.moves.MOTIONS)} motions")
        for path, content in files.items():
            for root in [out] + ([one.MOD / "files"] if args.write else []):
                (root / path).parent.mkdir(parents=True, exist_ok=True)
                (root / path).write_bytes(content)
            print(f"{path}: {len(content)} bytes, sha1 {hashlib.sha1(content).hexdigest()}")


if __name__ == "__main__":
    main()
