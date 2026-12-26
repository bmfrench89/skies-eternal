#!/usr/bin/env python3
"""Benchmark the port on an Android handheld (the Odin 2 Portal), one scene and one set of
options per run, every step the same.

    tools/android/bench.py setup                       # bench cards from the player's card
    tools/android/bench.py run --scene soltis --config full --out build/bench/x
    tools/android/bench.py run --scene soltis --config full --env SKIES_FPS=govern=0
    tools/android/bench.py table build/bench/*/result.json

A run starts the installed debug APK with a command line from the intent (SkiesActivity takes
`--esa args` and `--esa env` in a debuggable build), so the launcher is skipped. Each scene has
its own card folder on the device (files/bench/<scene>/USA/Card A) holding one save copied from
the player's card, which is never written. The script presses through the rumble question and the
title to the Continue list (keyboard keys: X is A, Enter is Start, in turn, checking the log
before each), loads the save, waits `--warmup` seconds with no
input, then samples for `--seconds`:

- the GPU's busy share and clock each second (/sys/class/kgsl/kgsl-3d0), its temperature;
- the presented frames (SurfaceFlinger --latency on the game's layer, at the end);
- the port's fps stats lines (SKIES_FPS=stats=150 by default: one each 5 s of game time), which
  give the game's speed (seconds per 600 ticks) and the pictures a tick;
- CPU time of each of the game's threads (/proc/<pid>/task/*/stat), the RSS;
- the governor's log lines, and the frame-rate log;
- a screenshot at the end (for comparing what is drawn between configs).

It writes result.json, logcat.txt, samples.json and shot.png in --out. Nothing it writes is
committed (it holds pictures of the game).
"""
import argparse
import json
import os
import re
import statistics
import subprocess
import sys
import time

PKG = "io.github.bmfrench89.skieseternal.dev"       # the fork's debuggable build (build.gradle.kts)
ACTIVITY = PKG + "/io.github.itsendymion.skieseternal.SkiesActivity"
FILES = "/sdcard/Android/data/%s/files" % PKG
CARD = FILES + "/USA/Card A"
LAYER = "SurfaceView[%s](BLAST)" % ACTIVITY
KGSL = "/sys/class/kgsl/kgsl-3d0"

# Scenes: a save on the player's card (by its file number, SA_LEGENDS.NNN) and what it shows.
SCENES = {
    "rift": {"file": 36, "what": "Dark Rift Inside (a cave like the slow one of 2026-11-23)"},
    "soltis": {"file": 27, "what": "Soltis (#28)"},
    "village": {"file": 55, "what": "Crescent Isle village, busy (#56)"},
    "sky": {"file": 42, "what": "Mid Ocean, the world map under sail"},
}

BASE = ["--disc", FILES + "/Skies of Arcadia Legends (USA).rvz", "--font", FILES + "/font_western.bin",
        "--save-files", "--load-where-saved", "--no-encounters"]
CONFIGS = {
    "plain": [],
    "wide": ["--widescreen"],
    "fps120": ["--widescreen", "--fps", "120"],
    "fps60": ["--widescreen", "--fps", "60"],
    "cel": ["--widescreen", "--cel-shade"],
    "bump": ["--widescreen", "--bump-map=subtle"],
    "pack": ["--widescreen", "--textures", FILES + "/textures"],
    "full30": ["--widescreen", "--cel-shade", "--bump-map=subtle", "--textures", FILES + "/textures"],
    "full60": ["--widescreen", "--cel-shade", "--bump-map=subtle", "--textures", FILES + "/textures", "--fps", "60"],
    "full": ["--widescreen", "--cel-shade", "--bump-map=subtle", "--textures", FILES + "/textures", "--fps", "120"],
}
# The cost breakdown: each at --fps 120 (run with SKIES_FPS=govern=0) so the GPU stays busy at its
# top clock and aurora's per-pass times compare; one enhancement at a time on top of "base".
PACK = ["--textures", FILES + "/textures"]
for name, extra in {"base": [], "narrow": None, "+pack": PACK, "+cel": ["--cel-shade"],
                    "+bump": ["--bump-map=subtle"], "+all": ["--cel-shade", "--bump-map=subtle"] + PACK}.items():
    CONFIGS["c" + name] = ["--fps", "120"] if extra is None else ["--widescreen", "--fps", "120"] + extra
# Endymion's handheld profile (2026-11-23): cel shading, no bump maps, the pack optional.
CONFIGS["cel120"] = ["--widescreen", "--cel-shade", "--fps", "120"]
CONFIGS["cel60"] = ["--widescreen", "--cel-shade", "--fps", "60"]
CONFIGS["celpack120"] = ["--widescreen", "--cel-shade", "--fps", "120"] + PACK
CONFIGS["celpack60"] = ["--widescreen", "--cel-shade", "--fps", "60"] + PACK


def adb(*args, check=True, text=True, timeout=120):
    r = subprocess.run(["adb", *args], capture_output=True, text=text, timeout=timeout)
    if check and r.returncode != 0:
        raise SystemExit("adb %s: %s" % (" ".join(args), r.stderr.strip() if text else r.stderr))
    return r.stdout


def sh(cmd, **kw):
    return adb("shell", cmd, **kw)


def run_as(cmd):
    return adb("shell", "run-as %s sh -c %s" % (PKG, quote(cmd)))


def quote(s):
    return "'" + s.replace("'", "'\\''") + "'"


def setup(args):
    for name, scene in SCENES.items():
        folder = "%s/bench/%s/USA/Card A" % (FILES, name)
        src = "%s/8P-GEAE-SA_LEGENDS.%03d.gci" % (CARD, scene["file"])
        # The file keeps its name: aurora ignores a GCI whose name differs from the name inside it.
        run_as("mkdir -p %s && rm -f %s/*.gci && cp %s %s/" % (quote(folder), quote(folder), quote(src), quote(folder)))
        print("%s: %s -> %s" % (name, src.rsplit("/", 1)[1], folder))


def logcat():
    return adb("logcat", "-d", "-v", "epoch")


def wait_log(pattern, seconds, presses=None):
    end = time.time() + seconds
    step = 0
    while time.time() < end:
        if re.search(pattern, logcat()):
            return True
        if presses:
            sh("input keyevent --longpress " + presses[step % len(presses)], check=False)
            time.sleep(3)
            step += 1
        else:
            time.sleep(2)
    return False


def pid():
    out = sh("pidof " + PKG, check=False).strip()
    return out.split()[0] if out else None


def threads(p):
    out = sh("for t in /proc/%s/task/*; do echo $(cat $t/comm 2>/dev/null)'|'$(cat $t/stat 2>/dev/null); done" % p,
             check=False)
    result = {}
    for line in out.splitlines():
        if "|" not in line:
            continue
        comm, stat = line.split("|", 1)
        fields = stat.rsplit(")", 1)[-1].split()
        if len(fields) < 13:
            continue
        tid = stat.split()[0]
        result[tid] = (comm.strip(), int(fields[11]) + int(fields[12]))  # utime + stime, ticks
    return result


def kgsl():
    """The GPU's busy percentage over the driver's last window, its clock (Hz), its temperature (mC)."""
    out = sh("cat %s/gpu_busy_percentage %s/gpuclk %s/temp" % (KGSL, KGSL, KGSL), check=False).replace("%", " ").split()
    busy, clock, temp = (int(x) for x in out[:3])
    return busy, clock, temp


def latency(layer):
    out = sh("dumpsys SurfaceFlinger --latency " + quote(layer), check=False)
    times = []
    for line in out.splitlines()[1:]:
        parts = line.split()
        if len(parts) == 3 and 0 < int(parts[1]) < 9e18:
            times.append(int(parts[1]))
    return times


def find_layer():
    out = sh("dumpsys SurfaceFlinger --list", check=False)
    for line in out.splitlines():
        if line.startswith(LAYER):
            return line.strip()
    return LAYER


STATS = re.compile(r"^\s*(\d+)\.(\d+)\s.*skies::fps\s*:\s*(\d+) ticks: .*?; (\d+) pictures")


def stats_lines(text, since):
    rows = []
    for line in text.splitlines():
        m = STATS.match(line)
        if m:
            t = int(m.group(1)) + int(m.group(2)) / 1000.0
            if t >= since:
                rows.append((t, int(m.group(3)), int(m.group(4))))
    return rows


GPU_TIMES = re.compile(r"^\s*(\d+)\.(\d+)\s.*GPU over (\d+) frames: passes ([\d.]+) ms a frame[^;]*(.*)$")


def gpu_passes(text, since):
    """Averages aurora's per-pass GPU times (AURORA_GPU_TIMES lines) logged inside the window."""
    lines = []
    counts = []
    for line in text.splitlines():
        m = GPU_TIMES.match(line)
        if m and int(m.group(1)) + int(m.group(2)) / 1000.0 >= since:
            passes = {}
            for item in m.group(5).split("; ")[1:]:
                pm = re.match(r"(.*) ([\d.]+) ms x([\d.]+)", item)
                if pm:
                    passes[pm.group(1)] = (float(pm.group(2)), float(pm.group(3)))
                cm = re.match(r"a frame (\d+) gx draws, (\d+) pipeline binds, (\d+) texture binds, (\d+) vertices", item)
                if cm:
                    counts.append(tuple(int(v) for v in cm.groups()))
            lines.append((float(m.group(4)), passes))
    if not lines:
        return None
    names = sorted({n for _, p in lines for n in p}, key=lambda n: -sum(p.get(n, (0, 0))[0] for _, p in lines))
    return {"ms_a_frame": round(statistics.mean(l[0] for l in lines), 3),
            "a_frame": {k: round(statistics.mean(c[i] for c in counts)) for i, k in
                        enumerate(["gx_draws", "pipeline_binds", "texture_binds", "vertices"])} if counts else None,
            "passes": {n: [round(statistics.mean(p.get(n, (0, 0))[0] for _, p in lines), 3),
                           round(statistics.mean(p.get(n, (0, 0))[1] for _, p in lines), 2)] for n in names}}


def run(args):
    scene = SCENES[args.scene]
    extra = list(CONFIGS[args.config]) + (args.arg or [])
    env = ["SKIES_FPS=stats=150"] if not any(e.startswith("SKIES_FPS=") for e in args.env or []) else []
    if not any(e.startswith("AURORA_GPU_TIMES=") for e in args.env or []):
        env.append("AURORA_GPU_TIMES=240")  # aurora logs each pass's GPU time (gpu_prof.cpp)
    for e in args.env or []:
        if e.startswith("SKIES_FPS=") and "stats=" not in e:
            e = e + ",stats=150"
        env.append(e)
    card = "%s/bench/%s" % (FILES, args.scene)
    command = BASE + ["--card-dir", card] + extra
    os.makedirs(args.out, exist_ok=True)

    sh("input keyevent KEYCODE_WAKEUP", check=False)
    sh("am force-stop " + PKG)
    time.sleep(1)
    adb("logcat", "-c")
    start = ["am", "start", "-n", ACTIVITY, "--esa", "args", ",".join(a.replace(",", "\\,") for a in command)]
    if env:
        start += ["--esa", "env", ",".join(e.replace(",", "\\,") for e in env)]
    sh(" ".join(quote(s) for s in start))
    print("started %s / %s: %s" % (args.scene, args.config, " ".join(extra)), flush=True)
    if not wait_log(r"save files: page", 150, presses=["KEYCODE_X", "KEYCODE_ENTER"]):
        raise SystemExit("no Continue list (see logcat)")
    time.sleep(2)
    sh("input keyevent --longpress KEYCODE_X")
    time.sleep(3)
    sh("input keyevent --longpress KEYCODE_X")
    # A field save logs where it was placed; the world map logs only its encounter table.
    if not wait_log(r"load where saved: (route|the scene)|skies::battle: encounter table", 90):
        raise SystemExit("the save did not load")
    time.sleep(args.warmup)

    p = pid()
    t0 = time.time()
    th0 = threads(p)
    samples = []
    seen = set()
    layer = find_layer()
    while time.time() - t0 < args.seconds:
        time.sleep(1)
        k = kgsl()
        samples.append({"t": round(time.time() - t0, 2), "busy": k[0] / 100.0, "clock": k[1], "temp": k[2]})
        seen.update(latency(layer))  # SurfaceFlinger keeps the last 128 presents: read it each second
    th1 = threads(p)
    t1 = time.time()
    presents = sorted(seen)[1:]  # the first read reaches back before the window
    rss = sh("grep VmRSS /proc/%s/status" % p, check=False).split()
    shot = adb("exec-out", "screencap", "-p", text=False)
    with open(os.path.join(args.out, "shot.png"), "wb") as f:
        f.write(shot.stdout if hasattr(shot, "stdout") else shot)
    text = logcat()
    with open(os.path.join(args.out, "logcat.txt"), "w") as f:
        f.write(text)
    if not args.keep:
        sh("am force-stop " + PKG)

    hz = 100.0
    cpu = {}
    for tid, (comm, ticks) in th1.items():
        if tid in th0:
            used = (ticks - th0[tid][1]) / hz / (t1 - t0)
            if used > 0.005:
                cpu[comm] = round(cpu.get(comm, 0.0) + used, 3)
    gaps = [(b - a) / 1e6 for a, b in zip(presents, presents[1:])]
    stats = stats_lines(text, t0)
    speed = None
    per_tick = None
    if len(stats) >= 2:
        seconds = stats[-1][0] - stats[0][0]
        ticks = sum(s[1] for s in stats[1:])
        speed = round(600.0 * seconds / ticks, 2) if ticks else None
        per_tick = round(sum(s[2] for s in stats[1:]) / ticks, 2) if ticks else None
    busy = statistics.mean(s["busy"] for s in samples) if samples else None
    fps = 1000.0 / statistics.mean(gaps) if gaps else None
    result = {
        "scene": args.scene, "config": args.config, "args": extra, "env": env,
        "seconds": round(t1 - t0, 1), "warmup": args.warmup,
        "gpu_busy": round(busy, 3) if busy is not None else None,
        "gpu_clock_mhz": round(statistics.mean(s["clock"] for s in samples) / 1e6) if samples else None,
        "gpu_temp_c": [samples[0]["temp"] / 1000, samples[-1]["temp"] / 1000] if samples else None,
        "presented_fps": round(fps, 1) if fps else None,
        "frame_ms_median": round(statistics.median(gaps), 2) if gaps else None,
        "frame_ms_max": round(max(gaps), 2) if gaps else None,
        "gpu_ms_per_picture": round(busy * 1000.0 / fps, 2) if busy is not None and fps else None,
        "s_per_600_ticks": speed, "pictures_per_tick": per_tick,
        "cpu": dict(sorted(cpu.items(), key=lambda kv: -kv[1])[:8]),
        "rss_mb": round(int(rss[1]) / 1024) if len(rss) > 1 else None,
        "gpu_passes": gpu_passes(text, t0),
        "route": (re.findall(r"load where saved: route (\S+)", text) or [None])[0],
        "governor": [l.split(": ", 1)[-1] for l in text.splitlines()
                     if "skies::fps" in l and ("running at" in l or "trying" in l)],
        "fatal": [l for l in text.splitlines() if " F " in l and PKG in l][:5],
    }
    with open(os.path.join(args.out, "samples.json"), "w") as f:
        json.dump({"gpu": samples, "presents": presents, "stats": stats}, f)
    with open(os.path.join(args.out, "result.json"), "w") as f:
        json.dump(result, f, indent=1)
    print(json.dumps(result, indent=1))


def table(args):
    cols = ["scene", "config", "env", "gpu_busy", "gpu_clock_mhz", "presented_fps", "gpu_ms_per_picture",
            "s_per_600_ticks", "pictures_per_tick", "rss_mb", "gpu_temp_c"]
    print("| " + " | ".join(cols) + " |")
    print("|" + "---|" * len(cols))
    for path in args.results:
        r = json.load(open(path))
        print("| " + " | ".join(str(r.get(c, "")) for c in cols) + " |")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("setup")
    r = sub.add_parser("run")
    r.add_argument("--scene", choices=SCENES, required=True)
    r.add_argument("--config", choices=CONFIGS, required=True)
    r.add_argument("--arg", action="append", help="one more port argument (repeat)")
    r.add_argument("--env", action="append", help="KEY=VALUE for the game (repeat)")
    r.add_argument("--warmup", type=float, default=15)
    r.add_argument("--seconds", type=float, default=30)
    r.add_argument("--out", required=True)
    r.add_argument("--keep", action="store_true", help="leave the game running")
    t = sub.add_parser("table")
    t.add_argument("results", nargs="+")
    args = ap.parse_args()
    {"setup": setup, "run": run, "table": table}[args.cmd](args)


if __name__ == "__main__":
    main()
