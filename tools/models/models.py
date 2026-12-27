#!/usr/bin/env python3
"""Export the game's models, animations and cameras to glTF 2.0, and write edited glTF
back into the game's files (docs/modding/models.md).

  export <disc file or folder> ... -o <out dir> [--root <extracted dir>]
      Write one .glb per model file: a .mld gives <name>.glb, each member of a .mlk or
      .sml archive <name>/<key>.glb. A folder exports every model file under it.
  import <disc file> <.glb, or folder of <key>.glb for an archive> -o <out file> [--rebuild]
         [--exact-textures]
      Write the disc file with the glTF's changes in it (uncompressed). Model references,
      motions and textures the glTF leaves as exported keep their bytes; --rebuild
      writes every one of them anew.
  new <.glb> -o <out .mld> [--name N] [--blend additive|alpha|opaque]
      Write a new unlit effect model file from a glTF made in a 3D tool, with no disc file under
      it (new_model.py); the output holds no disc bytes. A glTF of animated cameras and no
      meshes gives a camera file for the effect command MOTION CAMERA instead.
  room <scene .glb or .blend> -o <out .mld> [--start x y z heading] [--plan <.png>] [--bake N]
      Write a whole room from a scene made in Blender: its look, its walkable floor and its
      things to touch (room.py, docs/modding/rooms.md); the output holds no disc bytes. Then
      walk it with the game's own rule, from the start to each thing to touch.
  walk <.mld> --start x y z heading [--plan <.png>]
      Only that walk, for any room's file (walk.py).
  stage <scene .glb or .blend> -o <sNNN.sml> [--bake N]
      Write a place to fight in from a scene made in Blender, as the two files a battle stage
      has: sNNN.sml and, beside it, sNNN.sst (stage.py, docs/modding/stages.md); the output
      holds no disc bytes.
  island <scene .glb or .blend> -o <out .mld> [--bake N]
      Write an island for the world map from a scene made in Blender: its look, its landings and
      what of it is solid (island.py, docs/modding/islands.md); the output holds no disc bytes.
  ground list <.mld> / ground export <.mld> <record> -o <floor.glb> /
  ground import <.mld> <record> <floor.glb> -o <out .mld>
      The walkable floor of a room's records: list them, take one out as a mesh, put a
      mesh back (ground.py; docs/modding/models.md, "The walkable floor").
  move <.mld> <record> [--position x y z] [--rotation x y z] [--scale x y z] -o <out .mld>
      Put a record (a door, a thing to look at) somewhere else.
  roundtrip <disc file or folder> ... [--root <extracted dir>]
      Check, writing nothing, that every model file exports and imports back unchanged
      to the same bytes, and rebuilt to a file the game draws the same (roundtrip.py).

Everything this reads and writes comes from the user's disc and stays on the user's
machine (build/ is the place for it); nothing it writes may be committed.
"""

import argparse
import multiprocessing
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gltf_export  # noqa: E402
import gltf_import  # noqa: E402
import ground  # noqa: E402
import island  # noqa: E402
import ninja  # noqa: E402
import new_model  # noqa: E402
import ninja_write  # noqa: E402
import room  # noqa: E402
import roundtrip  # noqa: E402
import stage  # noqa: E402

EXTENSIONS = (".mld", ".mlk", ".sml", ".mll")


def export_file(job):
    path, rel, out_dir, without, skip_existing = job
    results = []
    stem = os.path.splitext(rel)[0]
    if skip_existing and (os.path.exists(os.path.join(out_dir, stem + ".glb")) or os.path.isdir(os.path.join(out_dir, stem))):
        return [(rel, "", "existing", None)]
    with open(path, "rb") as f:
        raw = f.read()
    try:
        members = ninja.model_files(path, raw)
    except ninja.Malformed as e:
        return [(rel, "", f"skipped: {e}", None)]
    for label, data in members:
        stem = os.path.splitext(rel)[0]
        target = os.path.join(out_dir, stem, label + ".glb") if label else os.path.join(out_dir, stem + ".glb")
        try:
            mf = ninja.ModelFile(data, f"{rel}:{label}")
            glb, stats = gltf_export.export(mf, f"{rel}:{label}" if label else rel, without=without)
        except Exception as e:  # report and go on with the other files
            results.append((rel, label, f"failed: {type(e).__name__}: {e}", None))
            continue
        if stats["triangles"] == 0 and stats["cameras"] == 0:
            results.append((rel, label, "no geometry", stats))
            continue
        os.makedirs(os.path.dirname(target), exist_ok=True)
        with open(target + ".tmp", "wb") as f:
            f.write(glb)
        os.replace(target + ".tmp", target)
        results.append((rel, label, "ok", stats))
    return results


def disc_files(paths, root):
    out = []
    for item in paths:
        if os.path.isdir(item):
            for dirpath, _, files in os.walk(item):
                for name in sorted(files):
                    if name.lower().endswith(EXTENSIONS):
                        path = os.path.join(dirpath, name)
                        out.append((path, os.path.relpath(path, root or item)))
        else:
            out.append((item, os.path.relpath(item, root) if root else os.path.basename(item)))
    return out


def written(report):
    line = (f"{report['models']} models, {report['motions']} motions, {report['cameras']} cameras,"
            f" {report['shapes']} shape motions,"
            f" {report['textures']} textures written")
    for skipped in report.get("skipped", []):
        line += f"\n  not written: {skipped}"
    return line


def warn_texture_growth(label, report):
    """The game keeps a model file's textures in a heap of 12 MB, shared with scripts and
    more; when it is full, the rest of the file's textures are not cached and the field
    crashes on the first one it draws (docs/modding/models.md)."""
    old, new = report["texture_bytes"]
    if new > old * 1.05 + 4096:
        print(f"warning: {label}: textures grow from {old} to {new} bytes; the game's texture memory is "
              f"12 MB, shared with scripts and more, so a field holding this file may run out of it (keep each "
              f"texture's size; --exact-textures stores RGBA8, which is larger still)", file=sys.stderr)


def command_import(args):
    with open(args.original, "rb") as f:
        raw = ninja.aklz(f.read())
    lower = args.original.lower()
    name = os.path.basename(args.original)
    if lower.endswith(".mll"):
        sys.exit("import: .mll archives are not written yet")
    if lower.endswith((".mlk", ".sml")):
        if not os.path.isdir(args.glb):
            sys.exit(f"import: {name} is an archive; give the folder its members were exported to")
        members = []
        for key, data in ninja.archive_members(raw):
            path = os.path.join(args.glb, f"{key:08X}.glb")
            if os.path.exists(path):
                with open(path, "rb") as f:
                    data, report = gltf_import.import_glb(data, f.read(), f"{name}:{key:08X}", args.rebuild,
                                                          exact_textures=args.exact_textures)
                warn_texture_growth(f"{key:08X}", report)
                print(f"{key:08X}: {written(report)}")
            members.append((key, data))
        out = ninja_write.archive(members, raw[:8])
    else:
        with open(args.glb, "rb") as f:
            out, report = gltf_import.import_glb(raw, f.read(), name, args.rebuild,
                                                 exact_textures=args.exact_textures)
        warn_texture_growth(name, report)
        print(written(report))
    with open(args.output, "wb") as f:
        f.write(out)


def roundtrip_file(job):
    path, rel = job
    with open(path, "rb") as f:
        raw = f.read()
    try:
        members = ninja.model_files(path, raw)
    except ninja.Malformed as e:
        return [(rel, "", "skipped", str(e))]
    results = []
    for label, data in members:
        where = f"{rel}:{label}" if label else rel
        try:
            mf = ninja.ModelFile(data, where)
            glb, stats = gltf_export.export(mf, where)
            same, _ = gltf_import.import_glb(data, glb, where)
            if same != data:
                results.append((rel, label, "changed", "an unchanged glTF did not give back the same bytes"))
                continue
            rebuilt, _ = gltf_import.import_glb(data, glb, where, rebuild=True)
            diffs = roundtrip.compare(data, rebuilt, where)
            results.append((rel, label, "differs", "; ".join(diffs[:3])) if diffs else (rel, label, "ok", ""))
        except Exception as e:  # report and go on
            results.append((rel, label, "failed", f"{type(e).__name__}: {e}"))
    return results


def command_roundtrip(args):
    jobs = disc_files(args.paths, args.root)
    start = time.time()
    counts = {}
    log = None
    if args.log:
        # Resumable: disc files already in the log are counted from it, not run again.
        done = set()
        if os.path.exists(args.log):
            with open(args.log) as f:
                for line in f:
                    rel, label, status = line.rstrip("\n").split("\t")[:3]
                    done.add(rel)
                    counts[status] = counts.get(status, 0) + 1
        jobs = [j for j in jobs if j[1] not in done]
        log = open(args.log, "a")
    with multiprocessing.Pool(args.jobs or None) as pool:
        for results in pool.imap_unordered(roundtrip_file, jobs, chunksize=1):
            for rel, label, status, detail in results:
                counts[status] = counts.get(status, 0) + 1
                if status != "ok":
                    print(f"{rel}{':' + label if label else ''}: {status}: {detail}"[:400], flush=True)
                if log:
                    log.write(f"{rel}\t{label}\t{status}\t{detail}\n")
            if log:
                log.flush()
    print(f"{sum(counts.values())} model files in {time.time() - start:.0f} s: "
          + ", ".join(f"{v} {k}" for k, v in sorted(counts.items())))


def command_export(args):
    jobs = []
    without = tuple(n for n in (args.without or "").split(",") if n)
    for item in args.paths:
        if os.path.isdir(item):
            for dirpath, _, files in os.walk(item):
                for name in sorted(files):
                    if name.lower().endswith(EXTENSIONS):
                        path = os.path.join(dirpath, name)
                        jobs.append((path, os.path.relpath(path, args.root or item), args.output, without, args.skip_existing))
        else:
            jobs.append((item, os.path.relpath(item, args.root) if args.root else os.path.basename(item),
                         args.output, without, args.skip_existing))
    start = time.time()
    counts = {}
    with multiprocessing.Pool(args.jobs or None) as pool:
        for results in pool.imap_unordered(export_file, jobs, chunksize=1):
            for rel, label, status, stats in results:
                key = status.split(":")[0]
                counts[key] = counts.get(key, 0) + 1
                if status != "ok" and status != "no geometry" or args.verbose:
                    detail = ""
                    if stats:
                        detail = (f" {stats['triangles']} triangles, {stats['meshes']} meshes, {stats['skins']} skins,"
                                  f" {stats['animations']} animations, {stats['cameras']} cameras")
                        if stats["missing_textures"]:
                            detail += f", missing textures {sorted(stats['missing_textures'])[:5]}"
                    print(f"{rel}{':' + label if label else ''}: {status}{detail}")
    print(f"{sum(counts.values())} model files in {time.time() - start:.0f} s: "
          + ", ".join(f"{v} {k}" for k, v in sorted(counts.items())))


def model_data(path):
    if not path.lower().endswith(".mld"):
        sys.exit(f"{path}: floors and records are read from .mld files")
    with open(path, "rb") as f:
        return ninja.aklz(f.read())


def ones_of(path):
    if not path:
        return ground.decompiled_ones()
    with open(path, "rb") as f:
        return ground.ones_table(f.read())


def command_ground_list(args):
    data, ones = model_data(args.file), ones_of(args.dol)
    for record in ground.records(data):
        floor = ground.floor_of(data, record)
        if floor is None:
            continue
        used = sorted({t.flags for t in floor.triangles})
        flags = ", ".join(str(v) + (f" (0x{ground.game_code(v, ones):04X})" if ones else "") for v in used)
        bounds = ""
        if floor.triangles:
            points = [p for t in floor.triangles for p in t.corners]
            bounds = "  ".join(f"{axis} {min(p[i] for p in points):g}..{max(p[i] for p in points):g}"
                               for i, axis in enumerate("xyz"))
        print(f"{record.index}: {record.name!r} key {record.key:#x} {floor.kind}, {len(floor.triangles)} triangles,"
              f" {bounds}  flags {flags}")


def command_ground_export(args):
    data = model_data(args.file)
    floor = ground.floor_of(data, ground.find_record(data, args.record))
    if floor is None or not floor.triangles:
        sys.exit(f"record {args.record} has no floor")
    if floor.dropped:
        print(f"note: {floor.dropped} faces without area are left out")
    with open(args.output, "wb") as f:
        f.write(ground.to_glb(floor.triangles))


def command_ground_import(args):
    data = model_data(args.file)
    record = ground.find_record(data, args.record)
    with open(args.glb, "rb") as f:
        triangles = ground.from_glb(f.read(), ones_of(args.dol))
    out = ground.import_floor(data, record, triangles, args.cell)
    if out == data:
        print("the floor is unchanged; the file's contents are written as they were, uncompressed")
    elif ground.downward(triangles):
        print(f"warning: {ground.downward(triangles)} faces point down; the game never finds them", file=sys.stderr)
    with open(args.output, "wb") as f:
        f.write(out)


def command_move(args):
    data = model_data(args.file)
    out = ground.move_record(data, ground.find_record(data, args.record), args.position, args.rotation, args.scale)
    with open(args.output, "wb") as f:
        f.write(out)


def command_room(args):
    if not room.command_room(args, ones_of(args.dol)):
        sys.exit(1)


def command_walk(args):
    if not room.command_walk(args, model_data(args.file), ones_of(args.dol)):
        sys.exit(1)


def scene_options(parser, detail, largest):
    """The options of a command that makes something of a Blender scene (room.scene_bytes)."""
    parser.add_argument("--texture-size", type=int, choices=[n for n in (64, 128, 256, 512) if n <= largest],
                        default=256, help="the largest picture's side")
    parser.add_argument("--blender", help="the Blender program, for a .blend (default: $BLENDER, then the path)")
    parser.add_argument("--bake", type=int, metavar="SAMPLES",
                        help="put the light of a .blend's lamps into its vertex colours")
    parser.add_argument("--detail", type=float, metavar="UNITS",
                        help="with --bake, the longest edge a drawn face keeps, so that light can change along it "
                        f"(default {detail:g})")
    parser.add_argument("--least", type=float, metavar="LIGHT",
                        help="with --bake, the light that even the darkest corner gets, 1 being white (default 0.02)")


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="command", required=True)
    e = sub.add_parser("export")
    e.add_argument("paths", nargs="+")
    e.add_argument("-o", "--output", required=True)
    e.add_argument("--root", help="folder the output paths are relative to (default: each folder given)")
    e.add_argument("-j", "--jobs", type=int)
    e.add_argument("--without", help="comma-separated record names to leave out (e.g. goscript,wall)")
    e.add_argument("--skip-existing", action="store_true", help="leave out disc files already exported")
    e.add_argument("-v", "--verbose", action="store_true")
    e.set_defaults(func=command_export)
    i = sub.add_parser("import")
    i.add_argument("original", help="the disc file the glTF was exported from")
    i.add_argument("glb", help="the edited .glb (for an archive, the folder of <key>.glb)")
    i.add_argument("-o", "--output", required=True)
    i.add_argument("--rebuild", action="store_true", help="write every model and motion anew")
    i.add_argument("--exact-textures", action="store_true",
                   help="store changed textures as RGBA8 (exact, up to 8x larger) instead of in their disc format")
    i.set_defaults(func=command_import)
    n = sub.add_parser("new")
    n.add_argument("glb", help="the .glb to write as a new effect model (or, with cameras and no meshes, a camera file)")
    n.add_argument("-o", "--output", required=True)
    n.add_argument("--name", help="the record's name (default: the .glb's file name)")
    n.add_argument("--blend", choices=sorted(new_model.BLENDS), default="additive",
                   help="how the materials blend unless their extras say effect_blend (default additive)")
    n.set_defaults(func=new_model.command_new)
    o = sub.add_parser("room")
    o.add_argument("scene", help="the room as a .glb with custom properties, or a .blend (Blender exports it)")
    o.add_argument("-o", "--output", required=True, help="the room's model file, such as a362b.mld")
    o.add_argument("--name", help="the start of its textures' names (default: the output's file name)")
    o.add_argument("--start", type=float, nargs=4, metavar=("X", "Y", "Z", "HEADING"),
                   help="where the player comes in, when the scene has no `start` empty")
    o.add_argument("--plan", metavar="PNG", help="draw the floor from above, with what the player can get to")
    scene_options(o, 8, 256)
    o.add_argument("--dol", help="the disc's sys/main.dol, to read what the floor materials named wall and ceiling "
                   "are from it (default: from the decompilation under extern/)")
    o.add_argument("--cell", type=int, help="the floor grid's cell size (default: from the floor's size)")
    o.set_defaults(func=command_room)
    s = sub.add_parser("stage")
    s.add_argument("scene", help="the stage as a .glb with custom properties, or a .blend (Blender exports it)")
    s.add_argument("-o", "--output", required=True, help="the stage's models, such as files/battle/s200.sml; "
                   "s200.sst is written beside it")
    scene_options(s, 16, 512)
    s.set_defaults(func=stage.command_stage)
    v = sub.add_parser("island")
    v.add_argument("scene", help="the island as a .glb, or a .blend (Blender exports it)")
    v.add_argument("-o", "--output", required=True, help="the island's model file, such as files/field/isle.mld")
    scene_options(v, 16, 256)
    v.set_defaults(func=island.command_island)
    w = sub.add_parser("walk")
    w.add_argument("file", help="a model file with floors")
    w.add_argument("--start", type=float, nargs=4, metavar=("X", "Y", "Z", "HEADING"), required=True)
    w.add_argument("--plan", metavar="PNG")
    w.add_argument("--dol", help="as for room")
    w.set_defaults(func=command_walk)
    floors = sub.add_parser("ground").add_subparsers(dest="action", required=True)
    gl = floors.add_parser("list")
    gl.add_argument("file")
    gl.add_argument("--dol", help="the disc's sys/main.dol, to show the bits each flags value means")
    gl.set_defaults(func=command_ground_list)
    ge = floors.add_parser("export")
    ge.add_argument("file")
    ge.add_argument("record", help="its name or index, as ground list shows them")
    ge.add_argument("-o", "--output", required=True)
    ge.set_defaults(func=command_ground_export)
    gi = floors.add_parser("import")
    gi.add_argument("file")
    gi.add_argument("record")
    gi.add_argument("glb")
    gi.add_argument("-o", "--output", required=True)
    gi.add_argument("--dol", help="the disc's sys/main.dol, for materials named wall or ceiling (default: from the "
                    "decompilation under extern/)")
    gi.add_argument("--cell", type=int, help="the grid's cell size (default: from the floor's size)")
    gi.set_defaults(func=command_ground_import)
    m = sub.add_parser("move")
    m.add_argument("file")
    m.add_argument("record")
    for option in ("--position", "--rotation", "--scale"):
        m.add_argument(option, type=float, nargs=3, metavar=("X", "Y", "Z"))
    m.add_argument("-o", "--output", required=True)
    m.set_defaults(func=command_move)
    r = sub.add_parser("roundtrip")
    r.add_argument("paths", nargs="+")
    r.add_argument("--root")
    r.add_argument("-j", "--jobs", type=int)
    r.add_argument("--log", help="record each file's result here, and skip files already in it")
    r.set_defaults(func=command_roundtrip)
    args = p.parse_args()
    try:
        args.func(args)
    except (ground.GroundError, ninja.Malformed, room.RoomError, OSError) as e:
        sys.exit(f"{args.command}: {e}")


if __name__ == "__main__":
    sys.stdout.reconfigure(errors="backslashreplace")       # for names in letters the system's own set lacks
    main()
