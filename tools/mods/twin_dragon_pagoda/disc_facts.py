#!/usr/bin/env python3
"""What the Twin Dragon Pagoda was built without knowing, read from the player's own disc in one go:

  python tools/mods/twin_dragon_pagoda/disc_facts.py <the disc's files folder> [--dol <main.dol>]

- the battle stages: whether 200 is free, how large they are, and what stages 62 and 76 hold
- the ground records of the rooms the pagoda borrows
- Aika's S-moves, the motions her records name for them, and how her scenes fade the stage
- how large the creatures are whose looks the pagoda's fights borrow
- the sky the pagoda's rock hangs in: where Yafutoma's landing is, what of the disc's is near the rock, and
  how the map's light falls on it
- four of the program's tables

It changes nothing of the disc's or the repository's (tools/models may keep the unpacker it builds
in ~/.cache/skies-models). What it prints is made of the disc's numbers: read it or send it to
whoever asked, and keep it out of the repository. Needs numpy. The program (sys/main.dol) is
looked for beside the files folder, and has to be the USA release's.
"""

import argparse
import hashlib
import json
import math
import os
import re
import struct
import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "tools" / folder) for folder in ("models", "effects", "scripting")]
import effects  # noqa: E402
import fieldscript  # noqa: E402
import gltf_export  # noqa: E402
import ninja  # noqa: E402

STAGE = 200                                 # the pagoda's own
LOOKED_AT = (62, 76)                        # stages lit as a fight should be
ROOMS = ("a028e", "a028f", "a028g")
MOD = ROOT / "assets" / "mods" / "twin_dragon_pagoda"
AIKA = 1
MOVE, CAST, APPROACH, STAND = 0x18, 0x15, 0x1E, 1       # action kinds (docs/effect-scripts.md)
LAST = 3                                    # the type of the record behind the last one
OWN_FILE = 0x80000                          # a record's flag: its motion is in a file of the move's own
FIRST_MOVE, PEARL = 36, 63                  # magic ids of the S-moves
NEARBY = 500                                # how far round the pagoda's rock to look
CASTING = 100                               # added to a move's number while the party casts it
TABLES = ((0x802DAFA8, 14, "a stage command's callback, by type"),
          (0x802DF6C8, 6, "a light task's callback, by type"),
          (0x80300898, 10, "the faces left out of a reversed strip: five layers of each material mode"),
          (0x803008C0, 10, "the faces left out of a strip, in the same order"))


UNREADABLE = (OSError, ValueError, LookupError, struct.error, ninja.Malformed, effects.FormatError)


class Disc:
    """The files of an extracted disc, whatever the case of their names."""

    def __init__(self, files, dol=None):
        self.files = Path(os.path.abspath(files))       # which "." has a folder beside, too
        self.dol = Path(dol) if dol else self.files.parent / "sys" / "main.dol"
        self.folders = {}

    def names(self, folder):
        """{name in lower case: path} of what is in a folder of the disc."""
        if folder not in self.folders:
            at = [p for p in self.files.iterdir() if p.name.lower() == folder]
            self.folders[folder] = {p.name.lower(): p for p in at[0].iterdir()} if at else {}
        return self.folders[folder]

    def read(self, folder, name):
        path = self.names(folder).get(name)
        if path is None:
            raise FileNotFoundError(f"{folder}/{name}: the disc has no such file")
        return ninja.aklz(path.read_bytes())


def ranges(numbers):
    """1, 2, 3, 5 as "1-3, 5"."""
    out = []
    for n in sorted(numbers):
        if out and out[-1][1] == n - 1:
            out[-1][1] = n
        else:
            out.append([n, n])
    return ", ".join(str(a) if a == b else f"{a}-{b}" for a, b in out) or "none"


def models_of(files):
    """Every drawn model of parsed model files, one that several records share once."""
    for file in files:
        seen = set()
        for reference in (m for r in file.records for m in r.models if m is not None and m.model is not None):
            if reference.offset not in seen:
                seen.add(reference.offset)
                yield reference.model


def drawn(files):
    """(vertices, strips, triangles) of parsed model files."""
    parts = [m for model in models_of(files) for m in model.models.values()]
    strips = [s for m in parts for op in m.polygons or () if op.kind == "strip" for s in op.strips or ()]
    return (sum(c.count for m in parts for c in m.vertex_chunks), len(strips),
            sum(max(0, len(s.corners) - 2) for s in strips))


def points(model):
    """The vertices of a model at rest."""
    places, out = [], []
    for node in model.nodes:
        place = gltf_export.trs_matrix(*gltf_export.node_rest(node))
        places.append(place if node.parent is None else places[node.parent] @ place)
        for chunk in node.model.vertex_chunks if node.model else ():
            out += [places[-1][:3] @ (*p, 1.0) for p, _, _ in chunk.records]
    return out


def stages(disc, say):
    found = {}
    for name, path in disc.names("battle").items():
        part = re.fullmatch(r"s(\d+)\.(sml|sst)", name)
        if part:
            found.setdefault(int(part[1]), {})[part[2]] = path.stat().st_size
    if not found:
        raise FileNotFoundError("battle: the disc's folder has no stages")
    say(f"{len(found)} stages: {ranges(found)}")
    say(f"stage {STAGE}: " + ("THE DISC HAS ONE" if STAGE in found else "free"))
    for n, files in sorted(found.items()):
        if len(files) != 2:
            say(f"stage {n}: only {', '.join(files)}")
    sizes = {n: len(disc.read("battle", f"s{n:03d}.sml")) for n, files in found.items() if "sml" in files}
    largest = sorted(sizes, key=lambda n: -sizes[n])[:5]
    say("stage: .sml bytes, pieces, vertices, strips, triangles, pictures, their bytes")
    for n in [*largest, *(n for n in LOOKED_AT if n in sizes and n not in largest)]:
        files = [ninja.ModelFile(m) for _, m in ninja.archive_members(disc.read("battle", f"s{n:03d}.sml"))]
        pictures = [t for f in files for t in f.textures]
        say(f"  {n}: " + ", ".join(str(v) for v in (sizes[n], len(files), *drawn(files), len(pictures),
                                                    sum(len(t.image) for t in pictures))))


def stage(number):
    def show(disc, say):
        archive = effects.parse_archive(disc.read("battle", f"s{number:03d}.sst"))
        effects.dump_stage(archive, effects.load_schema()[1], type("Lines", (), {"write": staticmethod(
            lambda text: [say(line) for line in text.splitlines() if line])}))
    return show


def rooms(disc, say):
    for room in ROOMS:
        file = ninja.ModelFile(disc.read("field", room + ".mld"))
        say(f"{room}: {len(file.records)} records; vertices, strips, triangles: "
            f"{', '.join(str(v) for v in drawn([file]))}")
        for r in file.records:
            say(f"  {r.local_id} {r.name} key {r.key}{', a floor' if r.collision else ''}, {len(r.models)} models, "
                f"{len(r.motions)} motions, params " + " ".join(f"{p:x}" for p in r.parameters or ()))


def scenes_of(disc, name):
    return effects.scenes(effects.parse_resource(disc.read("bchara", name), effects.load_schema()[0]))


def records_of(disc, name):
    records = effects.parse_records(disc.read("bchara", name))["records"]
    return [{f["name"]: v for f, v in record} for record in records]


def aika(disc, say):
    records = records_of(disc, "ma001.std")
    model = ninja.ModelFile(disc.read("bchara", "ma001.mld")).records[0]
    say(f"her model has {len(model.motions)} motions")

    def length(n):
        frames = getattr(model.motions[n] if 0 <= n < len(model.motions) else None, "frames", None)
        return f"motion {n} ({f'{frames} frames' if frames is not None else 'none of hers'})"

    pearl = (MOD / "effects" / "bchara" / "ma001_std.lua").read_text(encoding="utf-8")
    for n in re.findall(r"\bmotion = (\d+)", pearl):
        say(f"the Dragon Pearl asks for {length(int(n))}")
    for r in records:
        if r["action"] == CAST or (r["action"] in (MOVE, APPROACH) and r["value"] >= FIRST_MOVE):
            plays = "a motion from a file of the move's own" if r["flags"] & OWN_FILE else length(r["motion"])
            say(f"  action {r['action']:#x} value {r['value']}: {plays}, flags {r['flags']:#x}, "
                f"height {r['height']}, speed {effects.f32_text(r['speed'])}, blend {effects.f32_text(r['blend'])}")
    for kind, sub, commands in scenes_of(disc, "ma0010.std"):
        say(f"scene {effects.kind_text(kind, sub)}: {len(commands)} commands")
        for c in commands:
            if c["row"] and c["row"]["lua"] == "stage_fade" and c["values"]:
                say("  stage_fade " + ", ".join(f"{f['name']} {effects.value_text(f, v)}" for f, v in c["values"]
                                                if not effects.is_zero(v)))
    for name in ("common.std", "damage.std"):
        moves = [sub for kind, sub, _ in scenes_of(disc, name) if kind == MOVE]
        say(f"{name}: scenes for moves {ranges(m for m in moves if m >= FIRST_MOVE)}; {PEARL}: "
            f"{'yes' if PEARL in moves else 'no'}, {PEARL + CASTING}: {'yes' if PEARL + CASTING in moves else 'no'}")


def program(disc, say):
    """A reader of the program's data by address. The addresses here are the USA release's."""
    if not disc.dol.exists():
        raise FileNotFoundError(f"{disc.dol}: no such file; give the program with --dol")
    data = fieldscript.read_dol(disc.dol)
    made = hashlib.sha1(data).hexdigest()
    config = ROOT / "config"
    if made == json.loads((config / "regions" / "GEAP8P.json").read_text(encoding="utf-8"))["dol_sha1"]:
        raise ValueError("this is the European release's program, which has its tables elsewhere")
    if made != json.loads((config / "retail_data.json").read_text(encoding="utf-8"))["dol_sha1"]:
        say(f"CAREFUL: {disc.dol.name} is not the USA release's program (its SHA-1 is {made}), "
            "so what follows may be something else")
    return fieldscript.dol_reader(data)


def s_moves(disc, say):
    read = program(disc, say)
    layouts = json.loads((ROOT / "config" / "game_tables.json").read_text(encoding="utf-8"))
    table = next(t for t in layouts["tables"] if t["name"] == "super_moves")
    fields = {f["name"]: f for f in layouts["layouts"][table["layout"]]}
    shown = ("user", "kind", "target", "sp", "power", "status", "status_chance", "value_12")
    say("record (magic id) name: " + ", ".join(shown))
    for n in range(table["count"]):
        row = read(int(table["address"], 16) + n * table["record_size"], table["record_size"])
        values = [struct.unpack_from({"u8": ">B", "s8": ">b", "s16": ">h"}[fields[f]["type"]], row,
                                     fields[f]["offset"])[0] for f in shown]
        name = row[:16].split(b"\0")[0].decode("ascii", "backslashreplace")     # any console can print it
        say(f"  {n} ({n + FIRST_MOVE}) {name}: {', '.join(str(v) for v in values)}"
            + ("  <- Aika" if values[0] == AIKA else ""))


def model_name(enemy):
    """The model file of an enemy (battle_action_id_range_group in action_ids.c, the names in
    status_window.c): ids from 0x9E on share one by fives, then by twos."""
    if enemy < 0x80:
        return f"mb{enemy:03d}.mld"
    for first, last, step in ((0x9E, 0xF2, 5), (0xF3, 0xF6, 4), (0xF7, 0xFE, 2)):
        if first <= enemy <= last:
            enemy -= (enemy - first) % step
    return f"mg{enemy - 0x80:03d}.mld"


def drawn_at(disc, name):
    """How many times as large as its model the game draws a creature (battle_character_set_scale_from_record)."""
    for record in records_of(disc, name):
        if record["type"] == LAST:
            break
        if record["action"] == STAND:
            return 1.0 + 0.1 * record["height"]
    return 1.0


def creatures(disc, say):
    say("as the game draws them, at rest")
    text = (MOD / "enemies.lua").read_text(encoding="utf-8")
    for enemy in sorted({int(n) for n in re.findall(r"copy_of = (\d+)", text)}):
        name = model_name(enemy)
        try:
            at = np.array(points(next(models_of([ninja.ModelFile(disc.read("bchara", name))]))))
            low, high = at.min(0), at.max(0)
        except StopIteration:
            say(f"enemy {enemy}: no model in {name}")
            continue
        except UNREADABLE as e:
            say(f"enemy {enemy}: {name}: {type(e).__name__}: {e}")
            continue
        try:
            times = drawn_at(disc, name.replace(".mld", ".std"))
            size = f", {times:g} times its model" if times != 1.0 else ""
        except UNREADABLE as e:
            times, size = 1.0, f", its model's own size, for its records are not read: {e}"
        low, high, out = low * times, high * times, np.linalg.norm(at[:, [0, 2]], axis=1).max() * times
        say(f"enemy {enemy} ({name}): x {low[0]:.1f} to {high[0]:.1f}, y {low[1]:.1f} to {high[1]:.1f}, "
            f"z {low[2]:.1f} to {high[2]:.1f}, {out:.1f} out from its middle{size}")


def around_y(degrees):
    turn = math.radians(degrees)
    return np.array([[math.cos(turn), 0, math.sin(turn)], [0, 1, 0], [-math.sin(turn), 0, math.cos(turn)]])


def box_of(record):
    """The corners of what a map record draws, at rest where it stands: (least x, y, z), (most x, y, z)."""
    at = [p for m in record.models if m is not None and m.model is not None for p in points(m.model)]
    if not at:
        return None
    at = np.array(at) * record.scale @ around_y(record.rotation[1]).T + record.position
    return at.min(0), at.max(0)


def the_isle():
    """(the key of the landing the pagoda's rock hangs from, its place from there, the box of its models there)."""
    text = (MOD / "islands.lua").read_text(encoding="utf-8")
    near, x, z, height = re.search(
        r"^  near = (\d+),\n  at = \{ (\S+), (\S+) \},\n  height = (\S+),$", text, re.M).groups()
    file = ninja.ModelFile((MOD / "files" / "field" / "isle362.mld").read_bytes())
    boxes = [b for b in map(box_of, file.records) if b is not None]
    return int(near), np.array([float(x), float(height), float(z)]), (np.min([b[0] for b in boxes], axis=0),
                                                                      np.max([b[1] for b in boxes], axis=0))


def the_short_way(x, z):
    """A way on the world map, which wraps round."""
    return (x + 8400.0) % 16800.0 - 8400.0, (z + 7200.0) % 14400.0 - 7200.0


def cell_of(x, z):
    """The two digits in the name of the file of a place's cell (map_cell_grid_format: row, then column)."""
    x, z = the_short_way(x, z)
    return f"{5 - min(5, int((7200.0 - z) / 2400.0))}{min(6, int((8400.0 - x) / 2400.0))}"


def light_at(record, x, z):
    """What fld_lightch_task mixes at a place: the tint, the light's colour, and the way it goes."""
    numbers = np.array(struct.unpack(">77f", struct.pack(">77I", *record.parameters[:77]))).reshape(7, 11)
    ways = np.array([the_short_way(x - row[0], z - row[1]) for row in numbers])
    weights = 1000000.0 / (1.0 + np.hypot(*ways.T)) ** 2
    return np.split(weights @ numbers[:, 2:] / weights.sum(), 3)


def upper_sky(disc, say):
    near, way, (low, high) = the_isle()
    files = {name: disc.read("field", name) for name in sorted(disc.names("field"))
             if re.fullmatch(r"fiel\d\d[a-z]\.mld", name)}
    landings = {}
    for name, data in files.items():
        if struct.pack(">I", near) in data:
            for r in ninja.ModelFile(data).records:
                if r.key == near and r.name == "fldName":
                    landings.setdefault(tuple(r.position), []).append(name)
    if not landings:
        raise LookupError(f"no map file has landing {near}")
    say(f"{len(files)} map files; the rock reaches {-low[0]:.0f} and {high[0]:.0f} in x, {-low[2]:.0f} and "
        f"{high[2]:.0f} in z")
    for landing, names in landings.items():
        say(f"landing {near} at {', '.join(f'{v:.0f}' for v in landing)}: {', '.join(names)}")
    landing = np.array(next(iter(landings)))
    middle = landing * (1, 0, 1) + way
    say(f"so the rock's middle is at {middle[0]:.0f}, {middle[2]:.0f}, and it is {middle[1] + low[1]:.0f} to "
        f"{middle[1] + high[1]:.0f} high")
    cells = {cell_of(middle[0] + x, middle[2] + z) for x in (-NEARBY, 0, NEARBY) for z in (-NEARBY, 0, NEARBY)}
    met = {}
    for name, data in files.items():
        if name[4:6] not in cells:
            continue
        for r in ninja.ModelFile(data).records:
            box = box_of(r)
            if box is None:
                continue
            x, z = the_short_way(*((box[0] + box[1]) / 2 - middle)[[0, 2]])
            half = (box[1] - box[0]) / 2
            gap = math.hypot(max(0.0, abs(x) - half[0]), max(0.0, abs(z) - half[2]))
            if gap <= NEARBY:
                line = (f"{r.name} key {r.key}: {gap:.0f} from the rock's middle, x {x - half[0]:.0f} to "
                        f"{x + half[0]:.0f}, z {z - half[2]:.0f} to {z + half[2]:.0f}, {box[0][1]:.0f} to "
                        f"{box[1][1]:.0f} high")
                met.setdefault((-box[1][1], line), []).append(name[4:7])
    say(f"of the disc's within {NEARBY} of its middle, the highest first (x and z from the middle):")
    for (_, line), where in sorted(met.items())[:20]:
        say(f"  {line} ({', '.join(where)})")
    said = {}
    for name in sorted(disc.names("field")):
        if re.fullmatch(r"a099[a-z]\.mld", name):
            for r in ninja.ModelFile(disc.read("field", name)).records:
                if r.name == "fldLightch" and r.parameters and len(r.parameters) >= 77:
                    tint, colour, goes = light_at(r, middle[0], middle[2])
                    face = -goes[2] / (np.linalg.norm(goes) or 1.0)
                    tint, colour, goes = (", ".join(f"{v:.2f}" for v in three) for three in (tint, colour, goes))
                    line = (f"tint {tint}; light {colour} going {goes}: on the pagoda's front {max(0, face):.2f}, on "
                            f"its back {max(0, -face):.2f}")
                    said.setdefault(line, []).append(name[4])
    for line, letters in said.items():
        say(f"map {', '.join(letters)}: {line}")


def program_tables(disc, say):
    read = program(disc, say)
    for address, count, what in TABLES:
        say(f"{address:#010x}, {what}:")
        say("  " + " ".join(f"{v:x}" for v in struct.unpack(f">{count}I", read(address, 4 * count))))


PARTS = [("The battle stages", stages), *((f"Battle stage {n}", stage(n)) for n in LOOKED_AT),
         ("The rooms the pagoda borrows", rooms), ("The S-moves", s_moves), ("Aika's records and scenes", aika),
         ("The creatures the fights borrow", creatures), ("The sky above Yafutoma", upper_sky),
         ("Four tables of the program", program_tables)]


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("files", help="the extracted disc's files folder")
    parser.add_argument("--dol", help="the disc's program (default: sys/main.dol beside the files folder)")
    args = parser.parse_args(argv)
    if not os.path.isdir(args.files):
        parser.error(f"{args.files}: no such folder")
    disc = Disc(args.files, args.dol)
    unread = 0
    for title, show in PARTS:
        print(f"\n== {title}")
        try:
            show(disc, print)
        except (*UNREADABLE, StopIteration, SystemExit) as e:
            unread += 1
            print(f"not read: {type(e).__name__}: {e}")
    print(f"\n{len(PARTS) - unread} of {len(PARTS)} parts read")
    return 1 if unread else 0


if __name__ == "__main__":
    sys.exit(main())
