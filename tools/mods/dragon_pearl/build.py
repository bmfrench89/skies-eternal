#!/usr/bin/env python3
"""Builds the Dragon Pearl's battle-effect archive, d240630000.mlk: ten models that move (ids
5001100 to 5001400) and seven cameras (5001600 to 5001606).

Everything is made here: the pictures are drawn (pearl_textures.py), the dragons' solid parts
modelled in Blender (pearl_models.py), the bodies, the flight, the light and the cameras worked
out in numpy, and all of it written in the game's own model format (pearl_file.py). No game data
goes in. The same bytes come out every time.

    python tools/mods/dragon_pearl/build.py --blender <blender, or a python with bpy>
        [-o build/dragon_pearl] [--write] [--look]

Output folder: parts.json (Blender's parts), tex/ (the pictures), parts/ (the 17 files that go
in), beff/ (the archive). --look adds storyboard.png, the scene through its own cameras with
stand-ins for Aika and three enemies, and models.png, each model alone (pearl_look.py, about a
minute; no game and no Blender needed).
--write copies the archive into the mod, assets/mods/twin_dragon_pagoda/files/beff/.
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
if str(HERE) not in sys.path:
    sys.path.insert(0, str(HERE))
import pearl_cameras as C       # noqa: E402
import pearl_dragon as D        # noqa: E402
import pearl_flight as F        # noqa: E402
import pearl_layout as L        # noqa: E402
import pearl_pieces as P        # noqa: E402
import pearl_textures as T      # noqa: E402
from pearl_file import COLOURED, FADING, LIT, MOST_PARTS, model_file, ninja, nw, room      # noqa: E402

MOD = REPO / "assets" / "mods" / "twin_dragon_pagoda"
SCENE, HIT = MOD / "effects" / "bchara" / "ma0010_std.lua", MOD / "effects" / "bchara" / "damage_std.lua"
MOST_BYTES = 1_500_000
# What a piece's corners carry, and how far its keys may be from its track: places (units),
# angles (0x10000 a turn) and sizes. A dragon is close to no camera and has the most of them.
KINDS = {"night": FADING, "pearl": LIT, "gold dragon": LIT, "silver dragon": LIT, "gold scales": LIT,
         "silver scales": LIT}
FINE, DRAGON = (0.05, 180.0, 0.01), (0.12, 220.0, 0.02)


def stem(model_id):
    return f"e{model_id:07d}"


def pieces():
    return {**L.PIECES, **L.STRIKE_PIECES}


def all_ids():
    return sorted([*pieces(), *(beat[3] for beat in L.BEATS)])


def piece(model_id, solids, pictures):
    """(bytes, report) of a piece's model file. Its motion has a row for every frame its command
    shows it, and one more, since the player goes back to row 0 at the last."""
    what, start, finish, _, fade_out = pieces()[model_id]
    last, words = finish + fade_out + 1, what.split()
    if words[-1] == "dragon":
        roots, frames = D.dragon(words[0], solids, F.Flight(words[0], start, finish), start, last)
    elif words[-1] == "scales":
        roots, frames = P.scales(words[0], start, last)
    else:
        roots, frames = getattr(P, what)(start, last)
    return model_file(stem(model_id), roots, pictures, frames, KINDS.get(what, COLOURED),
                      DRAGON if words[-1] == "dragon" else FINE)


def check_archive(data):
    """It reads back: header, keys, every model with its pictures and a motion that lasts as long
    as it is shown, every camera (pearl_cameras.check). Returns the views' greatest turns."""
    members = ninja.archive_members(data)
    header = struct.unpack_from(">hhhh", data, 0)
    if header != (0x18, L.MOVE_ID, len(members), -1) or [k for k, _ in members] != all_ids():
        raise SystemExit("the archive's header or keys are wrong")
    pictures, turns, beats = {}, {}, {beat[3]: beat for beat in L.BEATS}
    for key, blob in members:
        if key in beats:
            turns[key] = C.check(beats[key], blob)
            continue
        _, start, finish, _, fade_out = pieces()[key]
        back = ninja.ModelFile(blob, stem(key))
        record = back.records[0]
        if record.motions[0].frames < finish + fade_out - start + 2 or len(record.motions[0].nodes) > MOST_PARTS:
            raise SystemExit(f"{key}: its motion is too short, or it has too many parts")
        for picture in back.textures:
            if not picture.name.startswith("dp_"):
                raise SystemExit(f"{key}: the picture {picture.name} does not have a name of this move")
            if pictures.setdefault(picture.name, picture.image) != picture.image:
                raise SystemExit(f"{key}: the picture {picture.name} is another one elsewhere")
    if len(data) > MOST_BYTES:
        raise SystemExit(f"{len(data)} bytes, more than {MOST_BYTES}")
    return turns


def check_scene():
    """The scene's and the hit scene's Lua files show the pieces and the cameras at the frames of
    pearl_layout.py, and nothing else."""
    def rows(path):
        found = re.findall(r"^\s*\{\s*(5001\d{3})\s*,([\s\d,]+)\}", path.read_text(encoding="utf-8"), re.M)
        return {int(model): tuple(int(n) for n in rest.split(",")) for model, rest in found}

    if rows(SCENE) != {**{k: v[1:] for k, v in L.PIECES.items()}, **{b[3]: b[1:3] for b in L.BEATS}}:
        raise SystemExit(f"{SCENE.name}: its rows are not pearl_layout.py's PIECES and BEATS")
    if rows(HIT) != {k: v[1:] for k, v in L.STRIKE_PIECES.items()}:
        raise SystemExit(f"{HIT.name}: its rows are not pearl_layout.py's STRIKE_PIECES")


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--blender", required=True, help="the Blender program (5.x), or a Python with the bpy module")
    p.add_argument("-o", "--output", default=str(REPO / "build" / "dragon_pearl"))
    p.add_argument("--write", action="store_true", help="copy the archive into the mod")
    p.add_argument("--look", action="store_true", help="draw storyboard.png and models.png")
    a = p.parse_args()
    out = Path(a.output).resolve()
    for folder in ("tex", "parts", "beff"):
        (out / folder).mkdir(parents=True, exist_ok=True)

    room.run_blender(a.blender, str(HERE / "pearl_models.py"), [str(out / "parts.json")])
    solids = json.loads((out / "parts.json").read_text(encoding="utf-8"))
    counts = [f"{name} {sum(len(q['faces']) for q in part)}" for name, part in solids.items() if name != "hinge"]
    print("parts.json:", ", ".join(counts), "triangles")
    pictures = T.pictures()
    for name, picture in pictures.items():
        T.save(picture, out / "tex" / f"{name}.png")
    print(f"tex/: {len(pictures)} pictures, {sum(len(q.image()) for q in pictures.values())} bytes")

    members, triangles = [], 0
    for model_id in pieces():
        data, report = piece(model_id, solids, pictures)
        members.append((model_id, data))
        triangles += report["triangles"]
        what, start, finish, _, fade_out = pieces()[model_id]
        print(f"{model_id} {what:13s} {start:3d} to {finish + fade_out:3d} {report['parts']:4d} parts"
              f" {report['corners']:5d} corners {report['triangles']:6d} triangles {report['keys']:6d} keys"
              f" {report['bytes']:7d} bytes")
    for beat in L.BEATS:
        members.append((beat[3], C.camera_file(beat)))
    for model_id, data in members:
        (out / "parts" / f"{stem(model_id)}.mld").write_bytes(data)
    data = nw.archive(sorted(members), struct.pack(">hhhh", 0x18, L.MOVE_ID, 0, -1))
    turns = check_archive(data)
    aika, spine = C.clearance()
    for name, first, last, model_id in L.BEATS:
        print(f"{model_id} camera {name:12s} {first:3d} to {last:3d}, {last - first + 1} keys,"
              f" turns {turns[model_id]:.1f} degrees a frame at most")
    print(f"the eyes keep {aika:.1f} units from Aika and {spine:.1f} from the dragons' spines, or more")
    check_scene()
    archive = out / "beff" / L.ARCHIVE_NAME
    archive.write_bytes(data)
    print(f"{archive}: {len(members)} members, {triangles} triangles, {len(data)} bytes,"
          f" sha256 {hashlib.sha256(data).hexdigest()[:16]}")

    if a.look:
        import pearl_look
        print("wrote", pearl_look.storyboard(data, out))
        print("wrote", pearl_look.portraits(data, out))
    if a.write:
        beff = MOD / "files" / "beff"
        beff.mkdir(parents=True, exist_ok=True)
        (beff / L.ARCHIVE_NAME).write_bytes(data)
        print("wrote", (beff / L.ARCHIVE_NAME).relative_to(REPO))


if __name__ == "__main__":
    main()
