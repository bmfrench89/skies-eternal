#!/usr/bin/env python3
"""The CPU benchmark: CPU seconds per thread per 1,000 fields over the replay suite's opening.

    bench.py run [--build PRESET|BINARY] [--label LABEL] [--runs 3] [--frames 35000]
                 [--extra-args="ARGS"] [--env NAME=VALUE ...]
        Replays the opening session (tools/regress/sessions.json) under --fast --mute
        through tools/run/run.py, --runs times one after another, polling every thread's
        CPU time (tools/perf/thr.c, macOS) every half second. Writes build/perf/<label>/
        result.json: for each run and as the median of the runs, the game thread's, aurora's
        FIFO processor's (the decoder) and render worker's CPU seconds per 1,000 fields, the
        rest of the process, and the wall time. The label defaults to the checkout's short
        commit (with -dirty when it has changes).
    bench.py compare LABEL_A LABEL_B
        The medians side by side, with the change in per cent.

docs/perf.md has how it is used: each optimisation lands only when this shows its gain.
Run it on a quiet machine; other runs (a replay suite, a build) inflate the wall time
and, less, the CPU times.
"""

from __future__ import annotations

import argparse
import json
import os
import shlex
import statistics
import subprocess
import sys
import time
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
OUT = REPO / "build/perf"
THREADS = {"Main thread": "game", "Aurora FIFO processor": "decoder", "Aurora render worker": "render"}
COLUMNS = ("game", "decoder", "render", "other", "total")

sys.path.insert(0, str(REPO / "tools/regress"))
import regress  # noqa: E402  (sessions, disc and font paths, the checkout's label)


def thr_binary() -> Path:
    source = REPO / "tools/perf/thr.c"
    binary = OUT / "thr"
    if not binary.exists() or binary.stat().st_mtime < source.stat().st_mtime:
        OUT.mkdir(parents=True, exist_ok=True)
        subprocess.run(["cc", "-O2", "-o", str(binary), str(source)], check=True)
    return binary


def last_field(rng: Path) -> int:
    try:
        with open(rng, "rb") as f:
            f.seek(max(0, rng.stat().st_size - 64))
            return int(f.read().decode().strip().splitlines()[-1].split()[0])
    except (OSError, ValueError, IndexError):
        return -1


def poll(thr: Path, pid: int) -> dict:
    """tid -> (user + system seconds, name)."""
    out = subprocess.run([str(thr), str(pid)], capture_output=True, text=True).stdout
    threads = {}
    for line in out.splitlines():
        parts = line.split(maxsplit=3)
        if len(parts) >= 3:
            threads[parts[0]] = (float(parts[1]) + float(parts[2]), parts[3] if len(parts) > 3 else "-")
    return threads


def one_run(binary: Path, out: Path, frames: int, extra: list, env: dict, thr: Path) -> dict:
    session = next(s for s in regress.load_sessions() if s["name"] == "opening")
    out.mkdir(parents=True, exist_ok=True)
    card = out / "card"
    if card.exists():
        for f in card.rglob("*"):
            if f.is_file():
                f.unlink()
    card.mkdir(exist_ok=True)
    cheat = out / "cheat.txt"
    cheat.write_text("".join(regress.expand(c).read_text() + "\n" for c in session.get("cheat", [])))
    rng = out / "rng.txt"
    rng.unlink(missing_ok=True)
    args = ["--disc", str(regress.DISC), "--font", str(regress.FONT), "--fast", "--mute",
            "--card-dir", str(card), "--cheat", str(cheat), "--trace-rng", str(rng), "--frames", str(frames),
            "--press", regress.expand(session["press"]).read_text().strip()] + extra
    command = [sys.executable, str(REPO / "tools/run/run.py"), "--build", str(binary), "--name", f"bench_{out.parent.name}",
               "--log", str(out / "run.log"), "--timeout", str(600 + frames // 20), "--"] + args
    began = time.monotonic()
    wrapper = subprocess.Popen(command, stdout=open(out / "run.out", "w"), stderr=subprocess.STDOUT,
                               env={**os.environ, **env})
    pid = None
    last = {}
    while wrapper.poll() is None:
        if pid is None:
            children = subprocess.run(["pgrep", "-P", str(wrapper.pid)], capture_output=True, text=True).stdout.split()
            if children:
                pid = int(children[0])
            time.sleep(0.05)
            continue
        threads = poll(thr, pid)
        if threads:
            last.update(threads)  # a thread that exits keeps its last value
        time.sleep(0.5)
    wall = time.monotonic() - began
    field = last_field(rng)
    seconds = {c: 0.0 for c in COLUMNS}
    for cpu, name in last.values():
        seconds[THREADS.get(name, "other")] += cpu
    seconds["total"] = sum(seconds[c] for c in COLUMNS if c != "total")
    per = {c: round(v * 1000 / field, 4) if field > 0 else None for c, v in seconds.items()}
    ok = wrapper.returncode == 0 and field >= frames
    result = {"ok": ok, "exit": wrapper.returncode, "fields": field, "wall_s": round(wall, 1),
              "cpu_s": {c: round(v, 2) for c, v in seconds.items()}, "per_1000_fields": per}
    print(f"  run: {'ok' if ok else 'FAILED'} {field} fields, wall {wall:.0f} s, per 1,000 fields: "
          + ", ".join(f"{c} {per[c]:.3f}" for c in COLUMNS if per[c] is not None), flush=True)
    return result


def cmd_run(args) -> int:
    if sys.platform != "darwin":
        sys.exit("bench.py: macOS only (tools/perf/thr.c reads per-thread CPU through libproc)")
    binary = Path(args.build)
    if not binary.is_file():
        binary = REPO / "build" / args.build / "skies-eternal"
    if not binary.is_file():
        sys.exit(f"bench.py: no build at {binary}")
    label = args.label or regress.label_of_checkout()
    root = OUT / label
    root.mkdir(parents=True, exist_ok=True)
    extra = shlex.split(args.extra_args or "")
    env = dict(e.split("=", 1) for e in args.env or [])
    thr = thr_binary()
    print(f"benchmarking {binary} as {root}: {args.runs} run(s) of {args.frames} fields", flush=True)
    runs = [one_run(binary, root / f"run{i + 1}", args.frames, extra, env, thr) for i in range(args.runs)]
    good = [r for r in runs if r["ok"]]
    median = {c: round(statistics.median(r["per_1000_fields"][c] for r in good), 4) for c in COLUMNS} if good else {}
    head = subprocess.run(["git", "-C", str(REPO), "rev-parse", "HEAD"], capture_output=True, text=True).stdout.strip()
    summary = {"label": label, "build": str(binary), "commit": head, "recorded": time.strftime("%Y-%m-%d %H:%M:%S"),
               "frames": args.frames, "extra_args": extra, "env": env, "runs": runs,
               "median_per_1000_fields": median,
               "median_wall_s": round(statistics.median(r["wall_s"] for r in good), 1) if good else None,
               "load_average": os.getloadavg()}
    (root / "result.json").write_text(json.dumps(summary, indent=2) + "\n")
    if median:
        print(f"median per 1,000 fields: " + ", ".join(f"{c} {median[c]:.3f} s" for c in COLUMNS)
              + f"; wall {summary['median_wall_s']} s")
    return 0 if len(good) == len(runs) else 1


def cmd_compare(args) -> int:
    records = []
    for label in (args.label_a, args.label_b):
        path = Path(label) / "result.json" if Path(label).is_dir() else OUT / label / "result.json"
        if not path.exists():
            sys.exit(f"bench.py: no result at {path}")
        records.append(json.loads(path.read_text()))
    a, b = records
    print(f"{'per 1,000 fields':18} {a['label']:>14} {b['label']:>14} {'change':>8}")
    for c in COLUMNS + ("wall",):
        va = a["median_wall_s"] if c == "wall" else a["median_per_1000_fields"].get(c)
        vb = b["median_wall_s"] if c == "wall" else b["median_per_1000_fields"].get(c)
        if va is None or vb is None:
            continue
        unit = " s run" if c == "wall" else " s"
        change = f"{(vb - va) / va * 100:+.1f}%" if va else ""
        print(f"{c + unit:18} {va:14.3f} {vb:14.3f} {change:>8}")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = parser.add_subparsers(dest="command", required=True)
    run = sub.add_parser("run")
    run.add_argument("--build", default="macos-release", help="build preset directory under build/, or a binary")
    run.add_argument("--label", help="result name under build/perf (default: the checkout's short commit)")
    run.add_argument("--runs", type=int, default=3)
    run.add_argument("--frames", type=int, default=35000)
    run.add_argument("--extra-args", help="arguments added to the port's (one string, split as a shell does)")
    run.add_argument("--env", action="append", metavar="NAME=VALUE", help="an environment variable for the port")
    run.set_defaults(run=cmd_run)
    compare = sub.add_parser("compare")
    compare.add_argument("label_a")
    compare.add_argument("label_b")
    compare.set_defaults(run=cmd_compare)
    args = parser.parse_args()
    return args.run(args)


if __name__ == "__main__":
    sys.exit(main())
