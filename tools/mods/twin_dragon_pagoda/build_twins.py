#!/usr/bin/env python3
"""Builds the fight files of the pagoda's twin dragons: Kinryu, model 300, and Ginryu, model 301.

    python tools/mods/twin_dragon_pagoda/build_twins.py --blender <blender, or a python with bpy>
        [--parts parts.json] [-o build/twin_dragons] [--write]

Four files come out, each in the game's own format, all from this repository: mg300.mld and mg301.mld,
the two bodies with their twelve motions (twins.py, twin_poses.py), and f050001ac.mlk and
f050001ad.mlk, the lights each brings to a battle (twin_lights.py). The same bytes come out every
time. The cameras of their moves are with the lights (twin_cameras.py). --parts takes the parts
Blender made in an earlier run instead of starting it. --write copies the files into the mod.

What the battle does with them is in the mod's effects/bchara/: mg300_std.lua and mg301_std.lua say
which motion an action plays, mg3000_std.lua, mg3010_std.lua and damage_std.lua which light is shown
when. This script reads them and stops when one asks for something the files here do not hold.
"""

import argparse
import hashlib
import json
import re
import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
for folder in (HERE, HERE.parent / "dragon_pearl"):
    if str(folder) not in sys.path:
        sys.path.insert(0, str(folder))
import pearl_textures as T      # noqa: E402
import twin_cameras     # noqa: E402
import twin_lights      # noqa: E402
import twin_poses       # noqa: E402
import twin_tags        # noqa: E402
import twins        # noqa: E402
from pearl_file import MOST_PARTS, model_file, ninja, nw, room      # noqa: E402

MOD = REPO / "assets" / "mods" / "twin_dragon_pagoda"
SCRIPTS = MOD / "effects" / "bchara"
TWINS = {"gold": (300, 5001700), "silver": (301, 5001800)}      # tone: its model, the first id of its lights
# A record's `motion` is a place in this list.
MOTIONS = ["stand", "tired", "come", "fly", "bite", "call", "breathe", "guard", "hit", "great hit", "fall", "dodge"]
# The frames of its action a light is shown for. Its id is its twin's first one and its place here.
SHOWN = {"breath": (twin_poses.BREATH_OUT, 104), "bite": (28, 44), "roar": (14, 58), "landing": (52, 86),
         "passing": (70, 146), "balm": (0, 60),
         "jaws": (0, 26)}
ONLY = {"balm": "silver"}
CAMERAS_AT = 50     # a twin's first camera is this many ids after its first light
FINE = (0.05, 180.0, 0.01)
MOST_BODY, MOST_LIGHTS = 700_000, 400_000


def kind(model):
    """The battle's kind of an enemy model: what its archive is named by."""
    return model + 0x80


def light_ids(tone):
    return {name: TWINS[tone][1] + k for k, name in enumerate(SHOWN) if ONLY.get(name, tone) == tone}


def shot_ids(tone):
    return {name: TWINS[tone][1] + CAMERAS_AT + k for k, name in enumerate(twin_cameras.SHOTS)
            if twin_cameras.ONLY.get(name, tone) == tone}


def body(tone, solids, pictures):
    model = TWINS[tone][0]
    data, report = twins.fighter(f"mg{model}", tone, solids, pictures, MOTIONS, twin_tags.tag_name(model))
    back = ninja.ModelFile(data, f"mg{model}")
    lengths = [m.frames for m in back.records[0].motions]
    if lengths != [twin_poses.MOTIONS[m].frames for m in MOTIONS] or len(back.records) != 1:
        raise SystemExit(f"{tone}: its motions read back as {lengths}")
    if len(back.records[0].motions[0].nodes) > MOST_PARTS or len(data) > MOST_BODY:
        raise SystemExit(f"{tone}: too large, {report}")
    return data, report


def lights(tone, pictures):
    members = []
    for name, key in light_ids(tone).items():
        first, last = SHOWN[name]
        roots, frames = twin_lights.PIECES[name](tone, first, last + 1)
        data, _ = model_file(f"e{key}", roots, pictures, frames, tolerance=FINE)
        if ninja.ModelFile(data, f"e{key}").records[0].motions[0].frames < last - first + 2:
            raise SystemExit(f"{tone} {name}: its motion is shorter than it is shown")
        members.append((key, data))
    members += [(key, twin_cameras.shot_file(name, tone, key)) for name, key in shot_ids(tone).items()]
    data = nw.archive(members, struct.pack(">hhhh", -1, -1, 0, -1))
    if ninja.archive_members(data) != members or len(data) > MOST_LIGHTS:
        raise SystemExit(f"{tone}: its lights' archive does not read back, or is too large ({len(data)})")
    return data


def check_scripts():
    """The mod's Lua files ask for motions and lights that are here, at the frames they were made for."""
    for tone, (model, _) in TWINS.items():
        records = (SCRIPTS / f"mg{model}_std.lua").read_text(encoding="utf-8")
        names = re.findall(r'^local MOTIONS = \{(.*?)\}', records, re.M | re.S)
        if not names or re.findall(r'"([^"]+)"', names[0]) != MOTIONS:
            raise SystemExit(f"mg{model}_std.lua: its MOTIONS are not this script's")
        scenes = (SCRIPTS / f"mg{model}0_std.lua").read_text(encoding="utf-8")
        hits = (SCRIPTS / "damage_std.lua").read_text(encoding="utf-8")
        first = TWINS[tone][1]
        rows = re.findall(r"\{ (\d{7}), (\d+), (\d+) \}", scenes) + re.findall(
            r"model = (\d{7}), flags = \w+, start = (\d+), finish = (\d+)", scenes + hits)
        asked = {(int(k), int(a), int(b)) for k, a, b in rows if first <= int(k) < first + 100}
        made = {key: SHOWN[name] for name, key in light_ids(tone).items()}
        made.update({key: twin_cameras.SHOTS[name][:2] for name, key in shot_ids(tone).items()})
        if {k for k, _, _ in asked} != set(made):
            raise SystemExit(f"{tone}: the scripts show {sorted(asked)}, and the files here are {sorted(made)}")
        for key, a, b in asked:
            lasts, made_for = b - a, made[key][1] - made[key][0]
            cut = lasts < made_for and key < first + CAMERAS_AT  # (a shot may be left early, a light not)
            if lasts > made_for or cut or (key == first and a != made[key][0]):
                raise SystemExit(f"{tone}: {key} is shown from {a} to {b}, and was made for {made[key]}")


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--blender", help="the Blender program (5.x), or a Python with the bpy module")
    p.add_argument("--parts", help="the solid parts, from an earlier run")
    p.add_argument("-o", "--output", default=str(REPO / "build" / "twin_dragons"))
    p.add_argument("--write", action="store_true", help="copy the files into the mod")
    args = p.parse_args()
    if not args.blender and not args.parts:
        p.error("name Blender (--blender), or the parts it made (--parts)")
    out = Path(args.output)
    out.mkdir(parents=True, exist_ok=True)
    parts = Path(args.parts) if args.parts else out / "parts.json"
    if not args.parts:
        room.run_blender(args.blender, HERE.parent / "dragon_pearl" / "pearl_models.py", [str(parts)])
    solids, pictures = json.loads(parts.read_text(encoding="utf-8")), T.pictures()
    check_scripts()
    files = {}
    for tone, (model, _) in TWINS.items():
        data, report = body(tone, solids, pictures)
        files[f"bchara/mg{model}.mld"] = data
        files[f"beff/f0500{kind(model):04x}.mlk"] = lights(tone, pictures)
        print(f"{tone}: {report['parts']} parts, {report['corners']} corners, {report['triangles']} triangles, "
              f"{len(MOTIONS)} motions")
    for name, data in files.items():
        for root in [out] + ([MOD / "files"] if args.write else []):
            (root / name).parent.mkdir(parents=True, exist_ok=True)
            (root / name).write_bytes(data)
        print(f"{name}: {len(data)} bytes, sha1 {hashlib.sha1(data).hexdigest()}")


if __name__ == "__main__":
    main()
