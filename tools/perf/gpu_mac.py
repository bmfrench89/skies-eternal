#!/usr/bin/env python3
"""GPU time per frame of a port build on this Mac, from macOS's own per-process counter.

    gpu_mac.py --build A --build B --card FILE.gci [--extra="ARGS"] [--runs 3] [--from 3000] [--frames 15000]

Runs the builds in turn (A B, A B, ...) under --fast --mute through tools/run/run.py, from one
save standing still, and reads the process's accumulatedGPUTime (ioreg, AGXDeviceUserClient)
with the frame count of its --trace-rng file. The GPU's clock follows the load, so compare
the pairs, not one run, and expect other runs on the Mac to add noise.

It barely reacts to pixel work: 1x and 3x (nine times the pixels) both read 1.20 ms at Shrine
Island on 2026-12-23. It bounds a frame's cost; it does not rule out a small fill-rate one.
"""
import argparse
import re
import statistics
import subprocess
import sys
import time
from pathlib import Path
REPO = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO / "tools/parity"))
import parity  # noqa: E402


def parse_gpu_ns(text: str, pid: int):
    """The process's GPU nanoseconds over all its clients, or None when it has none in use. An
    exiting process stays listed for a moment with an empty AppUsage: that is no reading, not 0
    (read as 0 it made the first run's figure negative)."""
    total, found, used = 0, False, None
    for line in text.splitlines():
        if "+-o AGXDeviceUserClient" in line:
            used = None
        elif '"AppUsage"' in line:
            used = [int(v) for v in re.findall(r'"accumulatedGPUTime"=(\d+)', line)]
        elif '"IOUserClientCreator"' in line and f'"pid {pid},' in line and used:
            total, found = total + sum(used), True
    return total if found else None


def gpu_ns(pid: int):
    return parse_gpu_ns(subprocess.run(["ioreg", "-r", "-c", "AGXDeviceUserClient", "-l", "-w0"],
                                       capture_output=True, text=True).stdout, pid)


def slope(points):
    """Least squares y per x."""
    mx, my = (statistics.fmean(p[k] for p in points) for k in (0, 1))
    return sum((x - mx) * (y - my) for x, y in points) / sum((x - mx) ** 2 for x, _ in points)


def per_frame(samples):
    """(GPU ms a frame, wall ms a frame, frames) of (frame, ns, seconds) samples, or None. The
    counter only climbs, so the samples end where it first falls (a client closing at exit)."""
    kept = []
    for sample in samples:
        if kept and sample[1] < kept[-1][1]:
            break
        kept.append(sample)
    if len(kept) < 10:
        return None
    return (slope([(f, ns) for f, ns, _ in kept]) / 1e6, slope([(f, t) for f, _, t in kept]) * 1000,
            kept[-1][0] - kept[0][0])


def last_frame(path: Path) -> int:
    try:
        return int(path.read_bytes()[-200:].decode().strip().splitlines()[-2].split()[0])
    except (OSError, ValueError, IndexError):
        return -1


def one(build, options, label):
    out = REPO / "build/perf/gpu" / options.stamp / label
    (out / "card").mkdir(parents=True)
    base = [a for a in parity.BASE_ARGS]
    if "--resolution" in options.extra:
        at = base.index("--resolution")
        del base[at:at + 2]
    command = [sys.executable, str(REPO / "tools/run/run.py"), "--name", f"gpu-{label}", "--log", str(out / "run.log"),
               "--timeout", "900", "--build", build, "--", "--disc", str(parity.DISC), *base, "--card-dir", str(out / "card"),
               "--press", parity.maptour.LOAD_ROUTE.read_text().strip(), "--import-card", str(options.card),
               "--trace-rng", str(out / "rng.txt"), "--frames", str(options.frames), *options.extra.split()]
    process = subprocess.Popen(command, stdout=open(out / "run.out", "w"), stderr=subprocess.STDOUT)
    pid, samples, seen = None, [], -1
    while process.poll() is None:
        time.sleep(0.05)
        if pid is None:
            match = re.search(r"PID (\d+)", (out / "run.out").read_text())
            pid = int(match.group(1)) if match else None
            continue
        # The trace reaches the disk in blocks, so its last frame is current only when it has
        # just changed: sample then, and only then.
        frame = last_frame(out / "rng.txt")
        if frame == seen:
            continue
        seen = frame
        ns = gpu_ns(pid)
        if ns is not None and frame >= options.first:
            samples.append((frame, ns, time.time()))
    (out / "samples.txt").write_text("".join(f"{f} {ns} {t:.3f}\n" for f, ns, t in samples))
    return per_frame(samples)


def main():
    p = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    p.add_argument("--build", action="append", required=True)
    p.add_argument("--card", type=Path, required=True)
    p.add_argument("--extra", default="")
    p.add_argument("--runs", type=int, default=3)
    p.add_argument("--from", dest="first", type=int, default=3000)
    p.add_argument("--frames", type=int, default=15000)
    options = p.parse_args()
    options.stamp = time.strftime("%m%d-%H%M%S")
    results = {b: [] for b in options.build}
    for run in range(options.runs):
        for build in options.build:
            r = one(build, options, f"{Path(build).name}{options.extra.replace(chr(32), chr(95))}-{run}")
            if r is None:
                print(f"{build} run {run}: too short to measure", flush=True)
                continue
            results[build].append(r[0])
            print(f"{build} run {run}: GPU {r[0]:.3f} ms a frame, wall {r[1]:.3f} ms, over {r[2]} frames", flush=True)
    for build, values in results.items():
        if values:
            print(f"{build} {options.extra or '(1x)'}: median GPU {statistics.median(values):.3f} ms a frame", flush=True)


if __name__ == "__main__":
    main()
