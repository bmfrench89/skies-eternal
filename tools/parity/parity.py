#!/usr/bin/env python3
"""The base game beside Dolphin, one save at a time (the parity survey, 2026-12-23).

    parity.py port START...      the port from each map tour start (tools/bot/maptour.py starts):
                                 one run to find the frame control comes, one that captures at
                                 control +30, +90, +300 and +600
    parity.py picture START...   the port's stills again at the window's own resolution
    parity.py dolphin START...   Dolphin from the same single save: the port's own pad recording
                                 and seeds, captures round the same moments
                                 (--gfx DisableCopyFilter=True leaves out the console's vertical filter,
                                 --run NAME keeps a repeat apart, for the noise floor)
    parity.py compare START...   pairs each port still with the best Dolphin frame by content,
                                 scores a grid of regions and writes a sheet a still
                                 (port | Dolphin | difference x4)
    parity.py scene SCENE...     the second pass's scenes (SCENES) in the port; `dolphin` and
                                 `compare` then take scene-<name>
    parity.py clean START...     deletes the raw frames once the sheets are made

Every extra of the port is off (BASE_ARGS: what is on without the launcher is turned off by
name) and Dolphin runs at 1x with its shortcuts off (GFX). Everything lands in
build/parity/, which git ignores: it all comes from the owner's disc and saves.
"""

from __future__ import annotations

import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO / "tools/bot"))
import maptour  # noqa: E402

HOME = Path.home()
OUT = REPO / "build/parity"
RAW = OUT / "raw"
DISC = Path(os.environ.get("SKIES_DISC", HOME / "projects/skiesrebuilt-direct/Skies of Arcadia Legends (USA).rvz"))
DOLPHIN = HOME / "projects/dolphin-ai/oracle-app/DolphinQt.app/Contents/MacOS/DolphinQt"
SOCKET = f"/tmp/parity-{os.getuid()}.sock"
USER = OUT / "dolphin-user"
WATCHES = (REPO / "tools/oracle/sync_watches.txt")
ORACLE = [sys.executable, str(REPO / "tools/oracle/oracle.py"), "--socket", SOCKET]

# On without the launcher, so off by name: the Eternal logos, the "Giler" fix, the enemies'
# Lua (converted from the disc's own programs), photo mode, the display's own tick rate.
# --retail-card-pacing only times the card's work as the console does, to line the two up.
BASE_ARGS = ["--fast", "--mute", "--legacy-title-logo", "--no-text-fixes", "--no-scripts", "--no-photo-mode",
             "--no-display-sync", "--retail-card-pacing", "--no-encounters", "--resolution", "1",
             "--window-size", "640x480"]
MOMENTS = [30, 90, 300, 600]
FIND_FRAMES = 4600  # a load gives control by about 2200; the longest waits were under 4000

GFX = {
    "Settings": {"InternalResolution": 1, "MSAA": 1, "SSAA": False, "AspectRatio": 2, "wideScreenHack": False,
                 "SafeTextureCacheColorSamples": 0, "FrameDumpsResolutionType": 2, "FastDepthCalc": False,
                 "HiresTextures": False, "EnablePixelLighting": False, "DisableFog": False},
    "Enhancements": {"ForceTextureFiltering": 0, "MaxAnisotropy": -1, "ForceTrueColor": False,
                     "DisableCopyFilter": False, "ArbitraryMipmapDetection": False, "PostProcessingShader": ""},
    "Hacks": {"EFBAccessEnable": True, "EFBToTextureEnable": False, "XFBToTextureEnable": False,
              "DeferEFBCopies": False, "EFBScaledCopy": False, "EFBEmulateFormatChanges": True,
              "ImmediateXFBEnable": False, "BBoxEnable": True, "VertexRounding": False,
              # left at Dolphin's default: presented frames then count as the port's do
              "SkipDuplicateXFBs": True},
    "ColorCorrection": {"CorrectColorSpace": False, "CorrectGamma": False},
}


def start_named(name: str) -> dict:
    found, _ = maptour.starts(False)
    for start in found:
        if start["name"] == name:
            return start
    sys.exit(f"parity.py: no start {name}")


def run_port(name: str, out: Path, args: list[str], frames: int, base: list[str] = BASE_ARGS,
             build: str = "macos-release") -> None:
    card = out / "card"
    if card.exists():
        shutil.rmtree(card)
    card.mkdir(parents=True)
    command = [sys.executable, str(REPO / "tools/run/run.py"), "--name", f"parity-{name}", "--log", str(out / "run.log"),
               "--timeout", "900", "--build", build, "--", "--disc", str(DISC), *base, "--card-dir", str(card),
               "--press", maptour.LOAD_ROUTE.read_text().strip(), "--frames", str(frames), *args]
    with open(out / "run.out", "w") as log:
        code = subprocess.call(command, stdout=log, stderr=subprocess.STDOUT)
    if code:
        sys.exit(f"parity.py: the port's run {name} failed ({code}): {out / 'run.log'}")


def control_frame(events: Path, steady: int = 30):
    """The first frame after the load's last press at which free control starts and lasts, and
    where: the frames just after a load hand control over and take it back."""
    free = None
    last = 0
    for line in events.read_text().splitlines():
        fields = line.split()
        last = int(fields[0])
        if fields[1] != "control" or last < maptour.TOUR_AT - 90:
            continue
        if free is not None and last - free[0] >= steady:
            return free
        free = (last, fields[3:]) if fields[2] == "free" else None
    return free if free is not None else (None, [])


def cmd_port(options) -> None:
    for name in options.start:
        start = start_named(name)
        out = RAW / name / "port"
        shutil.rmtree(out, ignore_errors=True)
        out.mkdir(parents=True)
        common = ["--import-card", str(start["gci"]), "--cheat", str(WATCHES)]
        run_port(name, out, [*common, "--trace-events", str(out / "events.txt")], FIND_FRAMES,
                 build=options.build)
        control, at = control_frame(out / "events.txt")
        if control is None:
            print(f"{name}: no free control by frame {FIND_FRAMES}", flush=True)
            continue
        moments = [control + m for m in MOMENTS]
        run_port(name, out, [*common, "--trace-events", str(out / "events2.txt"), "--trace-seeds", str(out / "seeds.txt"),
                             "--trace-rng", str(out / "rng.txt"), "--trace-pos", str(out / "pos.txt"),
                             "--record-pad", str(out / "pad.txt"), "--capture", ",".join(map(str, moments)),
                             "--capture-dir", str(out)], moments[-1] + 10, build=options.build)
        again, _ = control_frame(out / "events2.txt")
        (out / "port.json").write_text(json.dumps({"start": name, "save": start["comment"], "control": control,
                                                   "control_again": again, "at": at, "moments": moments}, indent=2))
        print(f"{name}: {start['comment']}: control at {control} ({again}) at {' '.join(at)}", flush=True)


# The second pass: scenes played by the replay suite's inputs (tools/regress/sessions.json), with
# every extra off. (its session, moments, options both sides take)
SCENES = {
    "title": (None, [120, 240, 360, 480, 600, 720, 900, 1100, 1300, 1600, 2000, 2400, 2800, 3200, 3600, 4000], []),
    "menus": ("en-menus", [2300, 2420, 2700, 2860, 3100, 3300, 3500, 3700, 3900, 4100, 4260], []),
    "shop": ("shop", [2220, 2600, 3000, 3300, 3500, 3700, 3900, 4100, 4300, 4500], []),
    "opening": ("opening", [1500, 1900, 2300, 2700, 3000, 3400, 3800, 4200, 4600, 5000, 5400, 5800, 6200, 6600, 7000,
                            7400, 7800, 8200, 8600, 8860, 8950, 9080, 9300, 9500, 9800, 10100, 10400, 10700, 10900,
                            11030], []),
    "save": ("de-save-menu", [2560, 2700, 3000, 3100, 3300, 3560, 3700, 3980], []),
    "ship": ("blackbeard-story", [2560, 2700, 3000, 3400, 3800, 4200, 4600, 5000, 5300, 5600, 5860, 6100, 6400, 6800,
                                  7200, 7600, 7900, 8300, 8580], ["--easy-battles"]),
    # The battle start's shatter in the opening's first battle (requested at 8854), with one pattern
    # forced in both games (SCENE_CHEATS): squares, then the same moves with triangles.
    "shatter4": ("opening", list(range(8852, 8901, 4)), []),
    "shatter3": ("opening", list(range(8852, 8901, 4)), []),
    # Standing still from the load on: the screen dims to 30% after 9,000 frames (idle_dimmer_task).
    "idle": ({"card": "{play}/card43", "press": "{repo}/tools/routes/load-save.txt"},
             [2400, 10500, 11300, 11400, 12000], []),
    # Spells of three elements in the opening's first battle, every spell unlocked
    # and the enemies held at full HP so that it lasts. Each game casts when its own command ring opens.
    "spell": ({"card": None, "press": "{repo}/tools/routes/opening-second-battle.txt", "press_until": 8900,
               "autopilot_text": "at 8900\nqueue 0 RIGHT RIGHT A RIGHT A 40 A\nqueue 1 RIGHT RIGHT A RIGHT RIGHT RIGHT A 40 A\n"
                                 "queue 0 RIGHT RIGHT A RIGHT RIGHT A 40 A\ncast 2400\n"},
              list(range(9000, 11301, 20)), ["--sparring-from", "8900"]),
}


def one_pattern(commands: int, length: int) -> str:
    """Cheat lines that make every entry of the two transition tables (effect_transition_patterns,
    random_battle_transition_patterns: ten {command list, strip length} each) the same one, so the
    pattern is the same whatever number is drawn. effect_strips_split cuts the captured frame into
    strips of `length` vertices: 4 gives squares, 3 triangles."""
    return "".join(f"8000 32 0x{table + 8 * k:08X} {commands:X}\n8000 32 0x{table + 8 * k + 4:08X} {length:X}\n"
                   for table in (0x802E0CB4, 0x802E0D04) for k in range(10))


# Entries 0 and 4 of the retail table: one command list, strips of 4 and of 3.
# Vyse's and Aika's MP and maximum MP, and every spell learned beside their first S-move.
UNLOCK = "".join(f"8000 8 0x{0x8030B7F4 + who * 0x5C + at:08X} 0x{value:02X}\n"
                 for who, last in ((0, 0x1F), (1, 0x8F))
                 for at, value in ((0x0D, 0x63), (0x0E, 0x63), *((0x2C + k, 0xFF) for k in range(4)), (0x30, last)))
# The battle's spirit held at 99 while the spells are picked and cast; not longer, since
# the pointer is stale once the battle is over.
UNLOCK += "8950-9600 16 [0x80347390]+0x4 0x63\n8950-9600 16 [0x80347390]+0x8 0x63\n8950-9600 16 [0x80347390]+0xA 0x63\n"
SCENE_CHEATS = {"spell": UNLOCK, "shatter4": one_pattern(0x802E0AF8, 4), "shatter3": one_pattern(0x802E0AF8, 3)}
# Printed when they change, by both games: ADDRESS and bytes (effect_transition_pattern,
# strip_chunk_length, effect_transition_stage, forced_battle_transition, game_rand's state).
SCENE_SOUND = ("shop", "opening")  # scenes that record both games' sound (tools/audio/compare.py)
SCENE_READS = {name: [(0x80346C80, 4), (0x80346CA0, 2), (0x803473F4, 4), (0x803473D8, 4), (0x803469A8, 4)] for name in ("shatter4", "shatter3")}
SCENE_READS["idle"] = [(0x803475CC, 4)]
# The last frame Dolphin is given the port's random state: before a battle, which draws every
# frame, so that a last write part-way through one does not leave Dolphin a draw off.
SCENE_RNG_UNTIL = {"ship": 4100, "opening": 8850, "shatter4": 8850, "shatter3": 8850, "spell": 8850}


def cmd_scene(options) -> None:
    """The port through a scene of SCENES into raw/scene-<name>/port, with what `dolphin` needs to
    play the same input."""
    sys.path.insert(0, str(REPO / "tools/regress"))
    import regress
    sessions = {s["name"]: s for s in regress.load_sessions()}
    for scene in options.start:
        source, moments, both = SCENES[scene]
        if options.at:
            moments = sorted(int(f) for f in options.at.split(","))
        session = source if isinstance(source, dict) else sessions[source] if source else {}
        name = f"scene-{scene}"
        out = RAW / name / options.ours
        if out.exists():
            sys.exit(f"parity.py: {out} exists; give --ours another name")
        (out / "card").mkdir(parents=True)
        gcis = []
        if session.get("card"):
            shutil.copytree(regress.expand(session["card"]), out / "card", dirs_exist_ok=True)
            gcis = [str(p) for p in sorted((out / "card/USA/Card A").glob("*.gci"))]
        kept = out / "gci"  # the port writes to its card: Dolphin starts from these copies
        kept.mkdir()
        for gci in gcis:
            shutil.copy2(gci, kept)
        cheat = out / "cheat.txt"
        cheat.write_text("".join(regress.expand(c).read_text() + "\n" for c in session.get("cheat", []))
                         + SCENE_CHEATS.get(scene, ""))
        watched = out / "cheat-watched.txt"
        reads = [r for r in SCENE_READS.get(scene, []) if f"{r[0]:08X}" not in WATCHES.read_text()]
        watched.write_text(cheat.read_text() + WATCHES.read_text()
                           + "".join(f"0+ {size * 8} 0x{address:08X} ?\n" for address, size in reads))
        args = ["--card-dir", str(out / "card"), "--cheat", str(watched), "--trace-seeds", str(out / "seeds.txt"),
                "--trace-rng", str(out / "rng.txt"), "--trace-pos", str(out / "pos.txt"),
                "--record-pad", str(out / "pad.txt"), "--capture", ",".join(map(str, moments)),
                "--capture-dir", str(out), "--frames", str(moments[-1] + 10), *both]
        if session.get("press"):
            presses = regress.expand(session["press"]).read_text().strip()
            if "press_until" in session:
                presses = ",".join(x for x in presses.split(",") if int(x.split(":")[0]) < session["press_until"])
            args += ["--press", presses]
        if scene in SCENE_SOUND:
            args += ["--dump-audio", str(out / "audio.wav")]
        if session.get("autopilot"):
            args += ["--autopilot", str(regress.expand(session["autopilot"]))]
        if session.get("autopilot_text"):
            (out / "autopilot.ap").write_text(session["autopilot_text"])
            args += ["--autopilot", str(out / "autopilot.ap")]
        command = [sys.executable, str(REPO / "tools/run/run.py"), "--name", f"parity-{name}", "--log",
                   str(out / "run.log"), "--timeout", "900", "--build", options.build, "--", "--disc", str(DISC),
                   *BASE_ARGS, *args]
        with open(out / "run.out", "w") as log:
            code = subprocess.call(command, stdout=log, stderr=subprocess.STDOUT)
        # Every watch in the log is a sync word to `oracle.py replay --sync`: leave the reads out.
        (out / "sync.log").write_text("".join(
            line for line in (out / "run.log").read_text(errors="replace").splitlines(keepends=True)
            if not any(f"0x{address:08X} =" in line for address, _ in reads)))
        rng = ["--follow-rng", str(out / "rng.txt")]
        if scene in SCENE_RNG_UNTIL:
            rng += ["--follow-rng-until", str(SCENE_RNG_UNTIL[scene])]
        (out / "port.json").write_text(json.dumps({
            "start": name, "save": scene, "moments": moments, "labels": moments, "sound": scene in SCENE_SOUND, "gcis": sorted(map(str, kept.glob("*.gci"))),
            "replay": ["--cheat", str(cheat), "--follow", str(out / "pos.txt"), *rng, *both,
                       *(["--cast", str(out / "autopilot.ap")] if "press_until" in session else []),
                       *(x for address, size in reads for x in ("--watch", f"{address:08X}:{size}"))]}, indent=2))
        print(f"{name}/{options.ours}: exit {code}, {len(list(out.glob('frame_*.png')))} of {len(moments)} pictures",
              flush=True)


def to_jpeg(folder: Path) -> int:
    """The window-size stills (14 MB each as PNG) as JPEG, for looking at; scoring takes the
    480-line PNGs."""
    from PIL import Image
    made = 0
    for path in sorted(folder.glob("frame_*.png")):
        jpeg = path.with_suffix(".jpg")
        Image.open(path).convert("RGB").save(jpeg, quality=95, subsampling=0)
        if jpeg.stat().st_size:
            path.unlink()
            made += 1
    return made


def cmd_picture(options) -> None:
    """The port's stills again as it is played: the default window and its own resolution."""
    base = BASE_ARGS[:BASE_ARGS.index("--resolution")]
    for name in options.start:
        info = json.loads((RAW / name / "port/port.json").read_text())
        out = RAW / name / "window"
        shutil.rmtree(out, ignore_errors=True)
        out.mkdir(parents=True)
        run_port(name, out, ["--import-card", str(start_named(name)["gci"]), "--cheat", str(WATCHES), "--capture",
                             ",".join(map(str, info["moments"])), "--capture-dir", str(out)], info["moments"][-1] + 10, base)
        print(f"{name}: {to_jpeg(out)} pictures at the window's resolution", flush=True)


def write_user(start: dict, overrides: list[str]) -> None:
    """A Dolphin user folder with the one save alone on card A, reset before every run."""
    config = USER / "Config"
    config.mkdir(parents=True, exist_ok=True)
    text = []
    for section, values in GFX.items():
        text.append(f"[{section}]")
        for key, value in values.items():
            value = dict(o.split("=", 1) for o in overrides).get(key, value)
            text.append(f"{key} = {value}")
    (config / "GFX.ini").write_text("\n".join(text) + "\n")
    (config / "Dolphin.ini").write_text("[Core]\nSlotA = 8\nSlotB = 255\nEmulationSpeed = 0.0\nCPUThread = False\n"
                                        "[Interface]\nConfirmStop = False\n[Analytics]\nPermissionAsked = True\n"
                                        "Enabled = False\n")
    card = USER / "GC/USA/Card A"
    shutil.rmtree(card, ignore_errors=True)
    card.mkdir(parents=True)
    for gci in start.get("gcis", [start.get("gci")]):
        shutil.copy2(gci, card / Path(gci).name)


def cmd_dolphin(options) -> None:
    for name in options.start:
        port = RAW / name / (options.ours if name.startswith("scene-") else "port")
        info = json.loads((port / "port.json").read_text())
        start = info if "gcis" in info else start_named(name)
        out = RAW / name / options.run
        shutil.rmtree(out, ignore_errors=True)
        out.mkdir(parents=True)
        write_user(start, options.gfx)
        captures = sorted({f + d for f in info["moments"] for d in range(-options.around, options.around + 1, options.step)})
        began = time.time()
        launch = [*ORACLE, "launch", "--disc", str(DISC), "--user", str(USER), "--dolphin", str(DOLPHIN),
                  "-C", "Main.Core.EmulationSpeed=0"]
        if info.get("sound"):
            shutil.rmtree(USER / "Dump/Audio", ignore_errors=True)
            launch += ["-C", "Main.DSP.DumpAudio=True", "-C", "Main.DSP.DumpAudioSilent=True"]
        if subprocess.call(launch):
            sys.exit("parity.py: Dolphin did not start")
        try:
            with open(out / "replay.log", "w") as log:
                code = subprocess.call([*ORACLE, "replay", str(port / "pad.txt"), "--seeds", str(port / "seeds.txt"),
                                        "--sync", str(port / ("sync.log" if (port / "sync.log").exists() else "run.log")), "--no-encounters", "--capture",
                                        ",".join(map(str, captures)), "--out", str(out),
                                        "--until", str(captures[-1] + 1), *info.get("replay", [])],
                                       stdout=log, stderr=subprocess.STDOUT, timeout=options.timeout)
        except subprocess.TimeoutExpired:
            code = "timeout"
        finally:
            subprocess.call([*ORACLE, "stop", "--user", str(USER)])
        for wav in (USER / "Dump/Audio").glob("*_dspdump.wav") if info.get("sound") else ():
            shutil.move(wav, out / "audio.wav")
        print(f"{name}/{options.run}: replay {code}, {len(list(out.glob('frame_*.png')))} of {len(captures)} frames, "
              f"{time.time() - began:.0f} s", flush=True)


def load(path: Path):
    import numpy
    from PIL import Image
    return numpy.asarray(Image.open(path).convert("RGB")).astype("float32")


def fit(image, size):
    import numpy
    from PIL import Image
    if (image.shape[1], image.shape[0]) == size:
        return image
    return numpy.asarray(Image.fromarray(image.clip(0, 255).astype("uint8")).resize(size, Image.BOX)).astype("float32")


def console_output(image):
    """The port's picture through the console's last steps, which the port leaves out: the
    display copy's vertical filter (GXSetCopyFilter, 1/4 1/2 1/4 of three lines) and the
    frame buffer's YUV 4:2:2 (a colour for every two pixels). Dolphin does both, so what is
    left after this is a difference of the scene itself."""
    import numpy
    pad = numpy.pad(image, ((1, 1), (0, 0), (0, 0)), mode="edge")
    soft = numpy.floor((pad[:-2] * 16 + pad[1:-1] * 32 + pad[2:] * 16) / 64)
    r, g, b = soft[..., 0], soft[..., 1], soft[..., 2]
    y = numpy.round(0.257 * r + 0.504 * g + 0.098 * b + 16)
    u = -0.148 * r - 0.291 * g + 0.439 * b
    v = 0.439 * r - 0.368 * g - 0.071 * b
    u, v = (numpy.repeat(numpy.round((c[:, 0::2] + c[:, 1::2]) / 2), 2, axis=1) for c in (u, v))
    y = 1.164 * (y - 16)
    return numpy.stack([y + 1.596 * v, y - 0.813 * v - 0.391 * u, y + 2.018 * u], axis=2).clip(0, 255).astype("float32")


def coarse(image, n=4):
    """n x n averages: the console samples a pixel 1/12 off its centre (Dolphin does too, the
    port doesn't), which shows as speckle on every edge and hides a real difference."""
    height, width = image.shape[:2]
    return image.reshape(height // n, n, width // n, n, 3).mean(axis=(1, 3))


def grid_scores(a, b, columns=8, rows=6):
    """The mean difference of each cell, 0 to 255, on the coarse pictures."""
    a, b = coarse(a), coarse(b)
    height, width = a.shape[:2]
    diff = abs(a - b).mean(axis=2)
    return [[round(float(diff[r * height // rows:(r + 1) * height // rows,
                              c * width // columns:(c + 1) * width // columns].mean()), 1)
             for c in range(columns)] for r in range(rows)]


def cmd_variant(options) -> None:
    """The same moments again from another build or with other options, in a folder of its own
    (raw/<start>/<--ours>), to score against the same Dolphin frames."""
    if options.ours in ("port", options.run):
        sys.exit("parity.py: variant needs --ours NAME, a folder of its own")
    base = [a for a in BASE_ARGS]
    if options.window:
        base = base[:base.index("--resolution")]
    elif any(a.startswith("--resolution") for a in options.extra.split()):
        at = base.index("--resolution")
        del base[at:at + 2]
    for name in options.start:
        info = json.loads((RAW / name / "port/port.json").read_text())
        out = RAW / name / options.ours
        shutil.rmtree(out, ignore_errors=True)
        out.mkdir(parents=True)
        run_port(name, out, ["--import-card", str(start_named(name)["gci"]), "--cheat", str(WATCHES), "--trace-rng",
                             str(out / "rng.txt"), "--capture", ",".join(map(str, info["moments"])), "--capture-dir",
                             str(out), *options.extra.split()], info["moments"][-1] + 10, base, options.build)
        same = (out / "rng.txt").read_bytes() == (RAW / name / "port/rng.txt").read_bytes()
        count = to_jpeg(out) if options.window else len(list(out.glob("frame_*.png")))
        print(f"{name}/{options.ours}: {count} pictures, random numbers "
              f"{'identical' if same else 'DIFFER'}", flush=True)


def cmd_compare(options) -> None:
    import numpy
    from PIL import Image, ImageDraw
    for name in options.start:
        info = json.loads((RAW / name / (options.ours if name.startswith("scene-") else "port") / "port.json").read_text())
        frames = {int(p.stem.split("_")[1]): p for p in (RAW / name / options.run).glob("frame_*.png")}
        out = OUT / "sheets" / name
        out.mkdir(parents=True, exist_ok=True)
        label = options.run if options.ours == "port" else f"{options.ours}-{options.run}"
        results = []
        for moment, frame in zip(info.get("labels", MOMENTS), info["moments"]):
            ours = fit(load(RAW / name / options.ours / f"frame_{frame}.png"), (640, 480))
            if not options.plain:
                ours = console_output(ours)
            reach = max(60, options.reach)
            near = [f for f in frames if abs(f - frame) <= reach]
            scored = []
            for f in near:
                theirs = fit(load(frames[f]), (640, 480))
                scored.append((float(abs(coarse(ours) - coarse(theirs)).mean()), f))
            if not scored:
                print(f"{name} +{moment}: no Dolphin frame")
                continue
            score, _, best = min((s, abs(f - frame), f) for s, f in scored)  # a tie (a black screen): the nearest
            if min(near) < best < max(near) or score == 0:
                edge = ""
            else:
                edge = "  EDGE: the best frame is the range's last; repeat with a wider --around"
            theirs = fit(load(frames[best]), (640, 480))
            cells = grid_scores(ours, theirs)
            shade = [round(float((ours - theirs).mean(axis=(0, 1))[k]), 2) for k in range(3)]
            results.append({"moment": moment, "port": frame, "dolphin": best, "score": round(score, 2),
                            "worst_cell": max(map(max, cells)), "mean_rgb_minus": shade, "grid": cells})
            diff = (abs(ours - theirs) * 4).clip(0, 255)
            sheet = numpy.concatenate([ours, theirs, diff], axis=1).clip(0, 255).astype("uint8")
            image = Image.fromarray(sheet)
            canvas = Image.new("RGB", (image.width, image.height + 18), (0, 0, 0))
            canvas.paste(image, (0, 18))
            ImageDraw.Draw(canvas).text((4, 3), f"{name} {info['save'].split('/')[-1].strip()}  control+{moment}   "
                                        f"port {frame} | Dolphin {best} | difference x4   mean {score:.2f}, "
                                        f"worst cell {max(map(max, cells)):.1f}", fill=(255, 255, 255))
            canvas.save(out / f"{label}_{moment}.jpg", quality=92)
            print(f"{name} +{moment}: port {frame} dolphin {best} ({best - frame:+d} of {len(near)}) mean {score:.2f} "
                  f"worst cell {max(map(max, cells)):.1f} rgb {shade}{edge}", flush=True)
        (out / f"{label}.json").write_text(json.dumps(results, indent=1))


def cmd_clean(options) -> None:
    for name in options.start:
        for path in (RAW / name).glob("*/frame_*.png"):
            path.unlink()


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = parser.add_subparsers(dest="command", required=True)
    for command, run in (("port", cmd_port), ("dolphin", cmd_dolphin), ("picture", cmd_picture), ("variant", cmd_variant),
                         ("scene", cmd_scene), ("compare", cmd_compare), ("clean", cmd_clean)):
        p = sub.add_parser(command)
        p.add_argument("start", nargs="+")
        p.add_argument("--run", default="dolphin")
        p.add_argument("--ours", default="port", help="the port folder to write (variant) or score (compare)")
        p.add_argument("--build", default="macos-release", help="port, variant: preset folder under build/, or a binary")
        p.add_argument("--window", action="store_true", help="variant: the default window and its own resolution")
        p.add_argument("--at", help="scene: its frames, comma-separated, instead of SCENES'")
        p.add_argument("--extra", default="", help="variant: more port options, in one string")
        p.add_argument("--gfx", action="append", default=[], metavar="KEY=VALUE", help="another GFX.ini value")
        p.add_argument("--reach", type=int, default=0, help="compare: search this many frames either side (at least 60)")
        p.add_argument("--plain", action="store_true", help="compare the port's picture as it is")
        p.add_argument("--around", type=int, default=3, help="Dolphin frames kept each side of a moment")
        p.add_argument("--step", type=int, default=1)
        p.add_argument("--timeout", type=int, default=1500)
        p.set_defaults(run_command=run)
    options = parser.parse_args()
    options.run_command(options)


if __name__ == "__main__":
    main()
