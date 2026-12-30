#!/usr/bin/env python3
"""Explorer runs from the play folder's cards (docs/bot.md, phase 2).

    explore.py run START [--frames N] [--label LABEL] [--build PRESET|BINARY]
                         [--encounters [--policy win|cover|endure|care] [--no-cheats]] [--extra-args="ARGS"]
        One explorer run from a start (a name `maptour.py starts` lists, with
        --each-save's names too): the save imported into an empty card, Continue, then
        the pilot's `explore N` goal (N default 100,000 frames; it ends sooner when nothing
        is left). Writes into
        build/bot/explore/<label>/<start>/ the run's log, its --trace-events file, the
        explorer's log, the route log, the gave-up captures and content.md (content.py
        report). Label: the checkout's short commit. With --encounters random battles are
        on: the battle driver fights them (cover by default, with --invincible), and
        `battles.py report` reads them from the same events file.
    explore.py compare A B [--start START]
        Whether two runs of one start did the same: their event traces and explorer logs
        line for line (the frame numbers included). Runs under --fast repeat exactly, so
        any difference is a change in the build or a bot that is not deterministic.

The cards are Endymion's and stay out of git, as do the runs.
"""

from __future__ import annotations

import argparse
import os
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import maptour  # noqa: E402  (the starts, the disc and the label)

OUT = REPO / "build/bot/explore"
DISC = Path(os.environ.get("SKIES_DISC", Path.home() / "projects/skiesrebuilt-direct/Skies of Arcadia Legends (USA).rvz"))
FONT = Path(os.environ.get("SKIES_FONT", Path.home() / "projects/skies-eternal/font_western.bin"))
# Without the font file the port draws with its built-in one.
DISC_ARGS = ["--disc", str(DISC), *(["--font", str(FONT)] if FONT.is_file() else [])]
EXPLORE_FROM = 2100


def find_start(name: str) -> dict:
    if name.endswith(".gci") and Path(name).is_file():  # a save of one's own, as ngplus.py makes
        return {"name": Path(name).stem, "comment": "a save file", "gci": Path(name).resolve()}
    for each in (False, True):
        found, _ = maptour.starts(each)
        for start in found:
            if start["name"] == name:
                return start
    sys.exit(f"explore.py: no start {name!r} (maptour.py starts [--each-save] lists them)")


def binary_of(build: str) -> Path:
    binary = Path(build)
    if not binary.is_file():
        binary = REPO / "build" / build / ("skies-eternal.exe" if os.name == "nt" else "skies-eternal")
    if not binary.is_file():
        sys.exit(f"explore.py: no build at {binary}")
    return binary


def cmd_run(options) -> int:
    start = find_start(options.start)
    binary = binary_of(options.build)
    label = options.label or maptour.label_of_checkout()
    out = OUT / label / start["name"]
    shutil.rmtree(out, ignore_errors=True)
    (out / "card").mkdir(parents=True)
    (out / "captures").mkdir()
    route = out / "explore.route"
    route.write_text(f"# the explorer from {start['name']} (tools/bot/explore.py): from the load route's end\n"
                     f"from {EXPLORE_FROM}\n" + (f"battles {options.policy}\n" if options.encounters else "") +
                     f"explore {options.frames} {EXPLORE_FROM}\nstop\n")
    frames = EXPLORE_FROM + options.frames + 600
    args = [*DISC_ARGS, "--fast", "--mute",
            "--card-dir", str(out / "card"), "--import-card", str(start["gci"]),
            "--press", maptour.LOAD_ROUTE.read_text().strip(),
            "--route", str(route), "--route-log", str(out / "route-log.txt"),
            "--explore-log", str(out / "explore-log.txt"), "--trace-events", str(out / "events.txt"),
            "--capture-dir", str(out / "captures"), "--frames", str(frames)]
    # A card saved in a session with random battles off has them off (flag 0x401): turn them on.
    args += ["--encounters-from", str(EXPLORE_FROM)] if options.encounters else ["--no-encounters"]
    args += ["--invincible"] if options.encounters and not options.no_cheats else []
    args += shlex.split(options.extra_args or "")
    command = [sys.executable, str(REPO / "tools/run/run.py"), "--build", str(binary),
               "--name", f"explore_{label}_{start['name']}", "--log", str(out / "run.log"),
               "--timeout", str(600 + frames // 20), "--"] + args
    print(f"explore.py: {start['name']} ({start['comment']}), {options.frames} frames, into {out}", flush=True)
    code = subprocess.call(command, stdout=open(out / "run.out", "w"), stderr=subprocess.STDOUT)
    report = [sys.executable, str(Path(__file__).resolve().parent / "content.py"), "report", str(out / "events.txt"),
              "--explore-log", str(out / "explore-log.txt"), "--from", str(EXPLORE_FROM),
              "--out", str(out / "content.md")]
    if (out / "events.txt").exists():
        subprocess.call(report)
    print(f"explore.py: run.py exited {code} (0: the route ended; 3: the pilot failed, see run.log)")
    return code


def cmd_compare(options) -> int:
    a, b = OUT / options.a, OUT / options.b
    names = [options.start] if options.start else sorted({p.name for p in a.iterdir() if p.is_dir()} &
                                                         {p.name for p in b.iterdir() if p.is_dir()})
    failures = 0
    for name in names:
        for file in ("events.txt", "explore-log.txt"):
            fa, fb = a / name / file, b / name / file
            if not fa.exists() or not fb.exists():
                print(f"{name} {file}: missing in {a.name if not fa.exists() else b.name}")
                failures += 1
                continue
            la, lb = fa.read_text().splitlines(), fb.read_text().splitlines()
            first = next((i for i, (x, y) in enumerate(zip(la, lb)) if x != y), None)
            if first is None and len(la) == len(lb):
                print(f"{name} {file}: same ({len(la)} lines)")
            else:
                failures += 1
                at = first if first is not None else min(len(la), len(lb))
                print(f"{name} {file}: FAIL at line {at + 1}: {la[at] if at < len(la) else '(end)'!r} "
                      f"vs {lb[at] if at < len(lb) else '(end)'!r}")
    print("PASS" if not failures else f"FAIL: {failures} difference(s)")
    return 1 if failures else 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = parser.add_subparsers(dest="command", required=True)
    p = sub.add_parser("run")
    p.add_argument("start")
    p.add_argument("--frames", type=int, default=100000)
    p.add_argument("--label")
    p.add_argument("--build", default="macos-release")
    p.add_argument("--encounters", action="store_true", help="random battles on, fought by the battle driver")
    p.add_argument("--policy", default="cover", choices=("win", "cover", "endure", "care"))
    p.add_argument("--no-cheats", action="store_true", help="with --encounters: the party's HP is its own")
    p.add_argument("--extra-args")
    p.set_defaults(run=cmd_run)
    p = sub.add_parser("compare")
    p.add_argument("a")
    p.add_argument("b")
    p.add_argument("--start")
    p.set_defaults(run=cmd_compare)
    options = parser.parse_args()
    return options.run(options)


if __name__ == "__main__":
    sys.exit(main())
