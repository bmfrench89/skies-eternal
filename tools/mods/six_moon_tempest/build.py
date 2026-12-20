#!/usr/bin/env python3
"""Builds the Six-Moon Tempest's new battle-effect models (ids 5000100 to 5000501).

Every picture is drawn from scratch (tempest_textures.py), every shape modelled in Blender
(tempest_models.py), each written as a new model file with `models.py new` (docs/modding/
models.md "A new effect model"), and read back with `models.py export` to prove it parses.
No game data goes in. The files are named eNNNNNNN.mld (the id's seven digits).

    python tools/mods/six_moon_tempest/build.py --blender <blender.exe> [-o build/six_moon_tempest] [--write] [--look]

Also the five cameras (tempest_cameras.py, ids 5000600 to 5000604), and all 32 files packed
as one archive, beff/d240620000.mlk (no loose files go to the mod). It is checked (32
members, every model reads, every camera samples) and previewed (camera_sheet.png).

Output folder: tex/ (pictures), glb/ (Blender's models), camglb/ (the cameras' glb), parts/
(the 32 .mld files, only the archive's parts), beff/ (the archive), check/ (the read-back),
cameras.json and cam/ (the preview's frames), camera_sheet.png, tex_sheet.png (every
picture), and with --look look/*.png and look_sheet.png (a Blender preview of each model).
--write copies the archive into the mod, assets/mods/sky_sanctum/files/beff/.
"""

import argparse
import json
import struct
import subprocess
import sys
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
MODELS = REPO / "tools" / "models" / "models.py"
sys.path[:0] = [str(HERE), str(REPO / "tools" / "models")]
import tempest_layout as L          # noqa: E402
import new_model                    # noqa: E402
import ninja                        # noqa: E402
import ninja_write as nw            # noqa: E402
MOD_BEFF = REPO / "assets" / "mods" / "sky_sanctum" / "files" / "beff"

COLOURS = ["green", "red", "purple", "blue", "yellow", "silver"]
# id -> (what, blend)
IDS = {}
for _i, _c in enumerate(COLOURS):
    IDS[5000100 + _i] = (f"moon {_c}", "additive")
    IDS[5000110 + _i] = (f"halo {_c}", "additive")
    IDS[5000300 + _i] = (f"crescent blade {_c}", "additive")
IDS.update({
    5000200: ("sigil", "additive"),
    5000210: ("light column", "additive"),
    5000220: ("sparkle", "additive"),
    5000230: ("dust", "additive"),
    5000240: ("ground flash", "additive"),
    5000400: ("silver full moon", "alpha"),
    5000401: ("full-moon halo", "additive"),
    5000500: ("tempest slash", "additive"),
    5000501: ("slash glow", "additive"),
})


MOVE_ID = 62
ARCHIVE_NAME = "d240620000.mlk"     # the numbered name the battle reads before D2406200.MLK


def stem(model_id):
    return f"e{model_id:07d}"


def all_ids():
    return sorted(list(IDS) + [b[3] for b in L.BEATS])


def pack_archive(parts):
    """d240620000.mlk: header {0x18, move id, count, -1}, a member per model id (ninja_write
    sets the count)."""
    members = [(i, (parts / f"{stem(i)}.mld").read_bytes()) for i in all_ids()]
    return nw.archive(members, struct.pack(">hhhh", 0x18, MOVE_ID, 0, -1))


def check_archive(data, out):
    """The archive reads back: every key present, every model parses, every camera samples
    to an eye apart from its target, with the target in front of the eye (along the view)."""
    members = ninja.archive_members(data)
    keys = [k for k, _ in members]
    assert keys == all_ids(), f"archive keys {keys}"
    assert struct.unpack_from(">hhhh", data, 0) == (0x18, MOVE_ID, len(members), -1)
    print(f"archive: {len(members)} members, keys {keys[0]}..{keys[-1]}, header ok")
    cameras = {}
    cam_ids = {b[3]: b for b in L.BEATS}
    for key, blob in members:
        mf = ninja.ModelFile(blob, stem(key))
        rec = mf.records[0]
        if key in cam_ids:
            beat = cam_ids[key]
            n = beat[2] - beat[1]
            assert len(rec.motions) == 2, key
            eyes, targets = [], []
            for f in range(n + 1):
                eye, tgt = new_model.sample_camera(rec, 0, f)
                assert np.linalg.norm(np.subtract(tgt, eye)) > 1.0, (key, f, "eye at target")
                eyes.append(eye)
                targets.append(tgt)
            eyes, targets = np.array(eyes), np.array(targets)
            # in front: the view is continuous, never flips (no frame turns more than 30 degrees)
            d = targets - eyes
            d /= np.linalg.norm(d, axis=1)[:, None]
            turn = np.degrees(np.arccos(np.clip((d[1:] * d[:-1]).sum(1), -1, 1)))
            assert turn.max() < 30, (key, "view jumps", turn.max())
            cameras[beat[0]] = {"eyes": eyes.tolist(), "targets": targets.tolist()}
            mid = n // 2
            print(f"camera {key} {beat[0]:11s} {n + 1} keys  eye {fmt(eyes[1])} -> {fmt(eyes[mid])} -> {fmt(eyes[n])}"
                  f"  target {fmt(targets[1])} -> {fmt(targets[mid])} -> {fmt(targets[n])}  max turn {turn.max():.1f} deg/frame")
        else:
            assert rec.models, f"{key}: no model"
    print("archive: all", len(members) - len(cam_ids), "models read, all", len(cam_ids), "cameras sample sensibly")
    (out / "cameras.json").write_text(json.dumps(cameras), encoding="utf-8", newline="\n")
    return cameras


def fmt(p):
    return "(" + ", ".join(f"{v:.1f}" for v in p) + ")"


def camera_preview(blender, data, out):
    run(blender, "-b", "--python", HERE / "tempest_preview.py", "--", out / "cameras.json", out / "cam")
    from PIL import Image, ImageDraw
    names = [b[0] for b in L.BEATS]
    cell_w, cell_h, head = 480, 360, 16
    img = Image.new("RGB", (3 * cell_w, len(names) * (cell_h + head)), (0, 0, 0))
    d = ImageDraw.Draw(img)
    for r, name in enumerate(names):
        shots = sorted((out / "cam").glob(f"{name}_*.png"), key=lambda p: int(p.stem.rsplit("_", 1)[1]))
        for c, p in enumerate(shots):
            x, y = c * cell_w, r * (cell_h + head)
            d.text((x + 4, y + 2), f"camera {r + 1} {name}: {p.stem.split('_')[1]} (frame {p.stem.rsplit('_', 1)[1]})",
                   fill=(255, 255, 255))
            img.paste(Image.open(p).convert("RGB"), (x, y + head))
    img.save(out / "camera_sheet.png")
    print("wrote", out / "camera_sheet.png")


def run(*args):
    print("+", " ".join(str(a) for a in args), flush=True)
    subprocess.run([str(a) for a in args], check=True)


def sheet(paths, out, cell=128, cols=8, labels=True):
    """Contact sheet: each picture over a dark blue ground (as an additive effect reads)."""
    from PIL import Image, ImageDraw
    rows = (len(paths) + cols - 1) // cols
    pad = 14 if labels else 0
    img = Image.new("RGB", (cols * cell, rows * (cell + pad)), (10, 10, 24))
    d = ImageDraw.Draw(img)
    for n, p in enumerate(paths):
        pic = Image.open(p).convert("RGBA")
        scale = cell / max(pic.size)
        pic = pic.resize((max(1, round(pic.width * scale)), max(1, round(pic.height * scale))), Image.LANCZOS)
        x, y = n % cols * cell, n // cols * (cell + pad)
        img.paste(pic, (x + (cell - pic.width) // 2, y + (cell - pic.height) // 2), pic)
        if labels:
            d.text((x + 2, y + cell + 1), Path(p).stem[:20], fill=(200, 200, 200))
    img.save(out)
    print("wrote", out)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--blender", required=True, help="the Blender executable (5.x)")
    p.add_argument("-o", "--output", default=str(REPO / "build" / "six_moon_tempest"))
    p.add_argument("--write", action="store_true", help="copy the archive into the mod")
    p.add_argument("--look", action="store_true", help="render a Blender preview of each model")
    a = p.parse_args()
    out = Path(a.output)
    out.mkdir(parents=True, exist_ok=True)
    py = sys.executable

    run(py, HERE / "tempest_textures.py", out / "tex")
    sheet(sorted((out / "tex").glob("*.png")), out / "tex_sheet.png")
    run(a.blender, "-b", "--python", HERE / "tempest_models.py", "--", out / "tex", out / "glb")

    # the loose files are only parts of the archive: parts/ holds them, beff/ the archive
    (out / "parts").mkdir(exist_ok=True)
    (out / "beff").mkdir(exist_ok=True)
    for model_id, (what, blend) in sorted(IDS.items()):
        s = stem(model_id)
        glb = out / "glb" / f"{s}.glb"
        if not glb.is_file():
            raise SystemExit(f"{glb}: Blender did not write it")
        run(py, MODELS, "new", glb, "-o", out / "parts" / f"{s}.mld", "--name", s, "--blend", blend)

    # the five cameras: glb of an animated camera node each (no Blender), then `models.py new`
    run(py, HERE / "tempest_cameras.py", out / "camglb")
    for beat, _start, _end, model_id in L.BEATS:
        s = stem(model_id)
        run(py, MODELS, "new", out / "camglb" / f"{s}.glb", "-o", out / "parts" / f"{s}.mld", "--name", s)

    # read each model back: export parses the file and writes its glTF (the cameras have
    # no geometry; the archive check below reads them)
    (out / "check").mkdir(exist_ok=True)
    models_only = out / "parts_models"
    models_only.mkdir(exist_ok=True)
    for model_id in IDS:
        src = out / "parts" / f"{stem(model_id)}.mld"
        (models_only / src.name).write_bytes(src.read_bytes())
    run(py, MODELS, "export", models_only, "-o", out / "check")
    print()
    for model_id, (what, blend) in sorted(IDS.items()):
        f = out / "parts" / f"{stem(model_id)}.mld"
        back = next((out / "check").rglob(f"{stem(model_id)}*.glb"), None)
        if back is None:
            raise SystemExit(f"{f.name}: read-back wrote no glTF")
        print(f"{f.name}  {f.stat().st_size:7d} bytes  {blend:8s} {what}")

    # the archive: every model the move names, keyed by id
    archive = out / "beff" / ARCHIVE_NAME
    data = pack_archive(out / "parts")
    archive.write_bytes(data)
    print(f"\nwrote {archive}  {len(data)} bytes")
    check_archive(data, out)
    camera_preview(a.blender, data, out)

    if a.look:
        run(a.blender, "-b", "--python", HERE / "tempest_look.py", "--", out / "glb", out / "look")
        sheet(sorted((out / "look").glob("*.png")), out / "look_sheet.png", cell=192, cols=6)

    if a.write:
        MOD_BEFF.mkdir(parents=True, exist_ok=True)
        (MOD_BEFF / ARCHIVE_NAME).write_bytes(data)
        print(f"wrote {ARCHIVE_NAME} to {MOD_BEFF.relative_to(REPO)}")


if __name__ == "__main__":
    main()
