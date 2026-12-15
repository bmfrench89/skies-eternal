#!/usr/bin/env python3
"""The CPU benchmark on a Steam Deck: the opening session flat out, builds alternating.

Runs on the Deck itself, in SteamOS's Game Mode (gamescope shows the window), from a folder
holding one source tree per build, copied there and built in an Ubuntu 22.04 distrobox with
the linux-x64-steamdeck preset (docs/perf.md, "On the Steam Deck"):

    ~/skies-overlap/main/    ~/skies-overlap/overlap/    ...

    deck_bench.py run ROOT OUT BUILD[+VARIANT]... [--rounds 3] [--frames 35000]
        Runs each BUILD (a tree under ROOT) once per round, in the order given, so the builds
        alternate. VARIANT is any of: merge (--merge-draws, "Fewer draws"), serial
        (SKIES_DECODE_OVERLAP=0), probe (SKIES_OVERLAP_PROBE=<run folder>/probe.txt); join
        several with '+'. Writes ROOT/runs/OUT/<name>-<round>/result.json.
    deck_bench.py table ROOT OUT
        The medians of every build and variant.

The disc and the font are the installed game's, which is only read; the runs keep their own
settings and card. Nothing here sets the power limit: set it in Steam's quick menu first (10 W
for docs/perf.md's numbers); each result records the limit the GPU driver reports at its
start and end, and whether the Deck was on mains power.

CPU seconds are each thread's time on a CPU (/proc/<pid>/task/*/schedstat) between the first
sample past frame 1000 and the last, per 1,000 frames; wall seconds cover the same frames.
"""

from __future__ import annotations

import argparse
import json
import os
import pathlib
import re
import statistics
import subprocess
import time

HOME = pathlib.Path.home()
GAME = HOME / ".local/share/Skies Eternal"
BINARY = "build/linux-x64-steamdeck/skies-eternal"
FIRST = 1000  # the boot and the pipelines of the first frames are left out
THREADS = {"Main thread": "game", "Aurora FIFO pro": "decoder", "Aurora render w": "render"}  # comm: 15 bytes
COLUMNS = ("game", "decoder", "render", "other", "total")


def read(path) -> str:
    try:
        return pathlib.Path(path).read_text().strip()
    except OSError:
        return ""


def shell(*command: str) -> str:
    return subprocess.run(command, capture_output=True, text=True, env={**os.environ, "DISPLAY": ":0"}).stdout.strip()


def power_limit() -> float | None:
    for hwmon in pathlib.Path("/sys/class/hwmon").glob("hwmon*"):
        if read(hwmon / "name") == "amdgpu" and read(hwmon / "power1_cap"):
            return int(read(hwmon / "power1_cap")) / 1e6
    return None


def last_frame(trace: pathlib.Path) -> int:
    try:
        with open(trace, "rb") as f:
            f.seek(0, 2)
            f.seek(max(0, f.tell() - 80))
            return int(f.read().split(b"\n")[-2].split()[0])
    except (OSError, ValueError, IndexError):
        return 0


def thread_times(pid: int) -> dict:
    times = {}
    for task in pathlib.Path(f"/proc/{pid}/task").glob("*"):
        try:
            times[task.name] = ((task / "comm").read_text().strip(), int((task / "schedstat").read_text().split()[0]) / 1e9)
        except (OSError, IndexError):
            pass
    return times


def one_run(root: pathlib.Path, out: pathlib.Path, spec: str, frames: int) -> dict:
    build, *variants = spec.split("+")
    tree = root / build
    (out / "card").mkdir(parents=True)
    data = root / f"data-{build}"  # settings and shader cache, kept between a build's runs
    data.mkdir(exist_ok=True)
    trace = out / "rng.txt"
    args = [str(tree / BINARY), "--disc", str(GAME / "Skies of Arcadia Legends (USA).rvz"), "--font", str(GAME / "font_western.bin"),
            "--fast", "--mute", "--card-dir", str(out / "card"), "--trace-rng", str(trace), "--frames", str(frames),
            "--cheat", str(tree / "tools/routes/opening-antonio-battle.cheat"),
            "--press", (tree / "tools/routes/opening-pirate-isle.txt").read_text().strip()]
    env = {"DISPLAY": ":0", "XDG_RUNTIME_DIR": f"/run/user/{os.getuid()}", "XDG_DATA_HOME": str(data)}
    for variant in variants:
        if variant == "merge":
            args.append("--merge-draws")
        elif variant == "serial":
            env["SKIES_DECODE_OVERLAP"] = "0"
        elif variant == "probe":
            env["SKIES_OVERLAP_PROBE"] = str(out / "probe.txt")
        else:
            raise SystemExit(f"deck_bench.py: no variant {variant!r}")
    result = {"spec": spec, "frames": frames, "power_limit_w": [power_limit()]}
    unit = f"skies-bench-{out.parent.name}-{out.name}".replace("+", "-")
    began = time.time()
    subprocess.run(["systemd-run", "--user", "--collect", f"--unit={unit}", "-p", f"StandardOutput=file:{out}/run.log",
                    "-p", f"StandardError=file:{out}/run.log"] + [f"--setenv={k}={v}" for k, v in env.items()] + args,
                   check=True, capture_output=True)
    pid = window = None
    for _ in range(40):
        time.sleep(0.5)
        shown = shell("systemctl", "--user", "show", "-p", "MainPID", "--value", unit)
        pid = int(shown) if shown.isdigit() and shown != "0" else pid
        window = (shell("xdotool", "search", "--name", "^Skies Eternal$").split() or [None])[0]
        if window:
            break
    if window:  # gamescope shows only the window of the app Steam has in front
        app = re.sub(r".*= *", "", shell("xprop", "-root", "GAMESCOPECTRL_BASELAYER_APPID")).split(",")[0]
        shell("xprop", "-id", window, "-f", "STEAM_GAME", "32c", "-set", "STEAM_GAME", app)
    samples, gpu = [], []
    while pid and os.path.exists(f"/proc/{pid}"):
        frame, times = last_frame(trace), thread_times(pid)
        # Both of aurora's threads must still be there: a sample taken as the game exits lacks them.
        if frame >= FIRST and {"decoder", "render"} <= {THREADS.get(name) for name, _ in times.values()}:
            samples.append((frame, time.time(), times))
            gpu.append(int(read("/sys/class/drm/card0/device/gpu_busy_percent") or 0))
        time.sleep(1)
    log = read(out / "run.log")
    result.update(whole_run_s=round(time.time() - began, 1), window=bool(window),
                  ok=f"ran {frames} frames; stopping" in log,
                  overlap=(re.search(r"decoder overlap (on|off)", log) or [None, None])[1],
                  warnings=[line for line in log.splitlines() if re.search(r"FATAL|ERROR|skies::barrier", line)][:5])
    result["power_limit_w"].append(power_limit())
    result["power"] = read("/sys/class/power_supply/BAT1/status")
    if len(samples) > 2:
        (f0, t0, a), (f1, t1, b) = samples[0], samples[-1]
        thousands = (f1 - f0) / 1000
        cpu = dict.fromkeys(COLUMNS, 0.0)
        for tid, (name, seconds) in b.items():
            cpu[THREADS.get(name, "other")] += seconds - a.get(tid, (name, 0.0))[1]
        cpu["total"] = sum(cpu[c] for c in COLUMNS if c != "total")
        result.update(span=[f0, f1], wall=round((t1 - t0) / thousands, 3), gpu_busy=round(statistics.mean(gpu), 1),
                      cpu={c: round(v / thousands, 3) for c, v in cpu.items()})
    (out / "result.json").write_text(json.dumps(result, indent=2) + "\n")
    return result


def cmd_run(args) -> int:
    root, failed = args.root.expanduser().resolve(), 0
    for number in range(args.first, args.first + args.rounds):
        for spec in args.builds:
            result = one_run(root, root / "runs" / args.out / f"{spec}-{number}", spec, args.frames)
            failed += not result["ok"]
            print(time.strftime("%T"), f"{spec}-{number}", json.dumps(result), flush=True)
    print("BENCHDONE", flush=True)
    return 1 if failed else 0


def cmd_table(args) -> int:
    runs = {}
    for path in sorted((args.root.expanduser() / "runs" / args.out).glob("*/result.json")):
        result = json.loads(path.read_text())
        if result["ok"] and "cpu" in result:
            runs.setdefault(result["spec"], []).append(result)
    print("| Build | Runs | Wall s | (range) | " + " | ".join(COLUMNS) + " | GPU busy % |")
    print("| --- " + "| ---: " * (4 + len(COLUMNS)) + "|")
    for spec, results in runs.items():
        walls = [r["wall"] for r in results]
        cells = [f"{statistics.median(r['cpu'][c] for r in results):.2f}" for c in COLUMNS]
        print(f"| {spec} | {len(results)} | {statistics.median(walls):.2f} | {min(walls):.2f} to {max(walls):.2f} | "
              + " | ".join(cells) + f" | {statistics.median(r['gpu_busy'] for r in results):.0f} |")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    run = commands.add_parser("run")
    run.add_argument("root", type=pathlib.Path)
    run.add_argument("out")
    run.add_argument("builds", nargs="+")
    run.add_argument("--rounds", type=int, default=3)
    run.add_argument("--first", type=int, default=1, help="number of the first round (to add rounds later)")
    run.add_argument("--frames", type=int, default=35000)
    table = commands.add_parser("table")
    table.add_argument("root", type=pathlib.Path)
    table.add_argument("out")
    args = parser.parse_args()
    return {"run": cmd_run, "table": cmd_table}[args.command](args)


if __name__ == "__main__":
    raise SystemExit(main())
