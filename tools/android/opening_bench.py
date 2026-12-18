#!/usr/bin/env python3
"""One run of the replay suite's opening on an Android handheld, flat out or at the game's pace,
from a debug APK installed as its own package (docs/perf.md, "On Android").

    tools/android/opening_bench.py WHICH OUT [--frames N] [--fast] [--env K=V ...] [--arg=X ...]
                                   [--capture F,F] [--serial S]

WHICH names the package: io.github.itsendymion.skieseternal.perf<WHICH> (tools/android/
perf_apk.sh builds and installs one), whose files folder holds disc.rvz and font_western.bin.
The run plays the opening's --press route and cheat (tools/routes) with --mute, --trace-rng and
--trace-gx, and samples every 2 s the frame reached and, for the game's threads (Main*, Aurora*),
their CPU seconds and gigacycles (/proc/<pid>/task/<tid>/time_in_state: ticks at each clock,
times the clock; simpleperf's counters are not offered there). result.json holds, per 1,000
frames between the first sample past frame 1000 and the last one with every thread, the wall
time, each thread's seconds and gigacycles and their totals, and the GPU's mean busy share. Each
run waits for the GPU to cool below 40 C and for Android's thermal status to be 0 first, and
notes the device's clock floors and fan mode before and after and the floors and thermal status
it saw (device_before, device_after, floors_seen, thermal_seen): a handheld in a balanced mode
moves them on its own. Nothing it writes is committed (rng.txt and gx.txt are pulled for
comparing builds; captures are pictures of the game).
"""
import argparse
import json
import os
import shutil
import pathlib
import re
import subprocess
import time

ADB = os.environ.get("ADB", shutil.which("adb") or "/opt/homebrew/share/android-commandlinetools/platform-tools/adb")
R = pathlib.Path(__file__).resolve().parents[2]
B = "io.github.itsendymion.skieseternal"

a = argparse.ArgumentParser()
a.add_argument("which")
a.add_argument("out")
a.add_argument("--frames", type=int, default=35000)
a.add_argument("--fast", action="store_true")
a.add_argument("--env", action="append", default=[])
a.add_argument("--arg", action="append", default=[])
a.add_argument("--capture")
a.add_argument("--timeout", type=int, default=1800)
a.add_argument("--serial", default=os.environ.get("ANDROID_SERIAL", ""), help="adb device (default: the only one)")
o = a.parse_args()
DEV = ["-s", o.serial] if o.serial else []
Q = f"{B}.perf{o.which}"
F = f"/sdcard/Android/data/{Q}/files"
W = F + "/out"


def sh(c, t=120):
    return subprocess.run([ADB, *DEV, "shell", c], capture_output=True, text=True, timeout=t).stdout


def q(s):
    return "'" + s.replace("'", "'\\''") + "'"


out = pathlib.Path(o.out)
out.mkdir(parents=True, exist_ok=True)
sh(f"am force-stop {Q}; rm -rf {W}; mkdir -p {W}/card {W}/cap; input keyevent KEYCODE_WAKEUP; wm dismiss-keyguard; logcat -c")
cheat = (R / "tools/routes/opening-antonio-battle.cheat").read_text()
(out / "cheat.txt").write_text(cheat)
subprocess.run([ADB, *DEV, "push", str(out / "cheat.txt"), W + "/cheat.txt"], capture_output=True)
press = (R / "tools/routes/opening-pirate-isle.txt").read_text().strip()
args = ["--disc", F + "/disc.rvz", "--font", F + "/font_western.bin", "--mute", "--card-dir", W + "/card",
        "--cheat", W + "/cheat.txt", "--trace-rng", W + "/rng.txt", "--trace-gx", W + "/gx.txt",
        "--frames", str(o.frames), "--press", press] + (["--fast"] if o.fast else []) + o.arg
if o.capture:
    args += ["--capture", o.capture, "--capture-dir", W + "/cap"]
c = ["am", "start", "-n", f"{Q}/{B}.SkiesActivity", "--esa", "args", ",".join(x.replace(",", "\\,") for x in args)]
if o.env:
    c += ["--esa", "env", ",".join(e.replace(",", "\\,") for e in o.env)]
def thermal():
    """Android's thermal status (0 none, 1 light, 2 moderate and up: the clocks are capped)."""
    m = re.search(r"Thermal Status: (\d+)", sh("dumpsys thermalservice | grep -m1 'Thermal Status'"))
    return int(m.group(1)) if m else -1


for _ in range(120):  # start each run cool, as the 12-15 series did, and with no thermal cap
    temp = sh("cat /sys/class/kgsl/kgsl-3d0/temp").strip()
    if (not temp.isdigit() or int(temp) < 40000) and thermal() <= 0:
        break
    time.sleep(5)
print(sh(" ".join(map(q, c))).strip()[:200], flush=True)


def device():
    """The clocks the device allows and its fan mode: the Odin 3 in Standard mode with the fan on
    Smart moves its clock floors on its own (docs/perf.md), so each run notes them."""
    r = {}
    for line in sh("for p in /sys/devices/system/cpu/cpufreq/policy*; do echo $(basename $p) "
                   "$(cat $p/scaling_min_freq $p/scaling_max_freq $p/scaling_governor); done; "
                   "echo gpu $(cat /sys/class/kgsl/kgsl-3d0/devfreq/min_freq /sys/class/kgsl/kgsl-3d0/devfreq/max_freq); "
                   "echo fan_mode $(settings get system fan_mode)").splitlines():
        f = line.split()
        if f:
            r[f[0]] = f[1:]
    return r


device_before = device()


def threads(p):
    """tid -> (name, cpu seconds, gigacycles)."""
    r = {}
    t = None
    cmd = (f"cd /proc/{p}/task; for t in *; do n=$(cat $t/comm 2>/dev/null); case \"$n\" in Main*|Aurora*) "
           f"echo \"T $t $n\"; cat $t/time_in_state 2>/dev/null;; esac; done")
    for line in sh(cmd).splitlines():
        f = line.split()
        if not f:
            continue
        if f[0] == "T":
            t = f[1]
            r[t] = [" ".join(f[2:]), 0.0, 0.0]
        elif len(f) == 2 and t and f[0].isdigit():
            n = int(f[1]) / 100
            r[t][1] += n
            r[t][2] += n * int(f[0]) / 1e6
    return {k: tuple(v) for k, v in r.items()}


t0 = time.time()
smp = []
marks = []
time.sleep(2)
while time.time() - t0 < o.timeout:
    p = sh(f"pidof {Q}").strip()
    if not p:
        break
    fld = sh(f"tail -c 60 {W}/rng.txt | tail -n 2 | head -n 1").split()
    th = threads(p)
    marks.append((int(fld[0]) if fld and fld[0].isdigit() else 0, time.time() - t0, th))
    k = sh("cat /sys/class/kgsl/kgsl-3d0/gpu_busy_percentage /sys/class/kgsl/kgsl-3d0/gpuclk "
           "/sys/class/kgsl/kgsl-3d0/temp /sys/devices/system/cpu/cpufreq/policy0/scaling_min_freq "
           "/sys/devices/system/cpu/cpufreq/policy6/scaling_min_freq").replace("%", "").split()
    smp.append([round(time.time() - t0, 1), fld[0] if fld else None] + k + [thermal()])
    time.sleep(2)
else:
    sh(f"am force-stop {Q}")
wall = time.time() - t0
(out / "logcat.txt").write_text(subprocess.run([ADB, *DEV, "logcat", "-d"], capture_output=True,
                                               text=True, errors="replace").stdout)
for f in ("rng.txt", "gx.txt"):
    subprocess.run([ADB, *DEV, "pull", f"{W}/{f}", str(out / f)], capture_output=True)
if o.capture:
    subprocess.run([ADB, *DEV, "pull", W + "/cap", str(out)], capture_output=True)
n = len((out / "gx.txt").read_text().splitlines()) if (out / "gx.txt").exists() else 0
good = [m for m in marks if m[0] >= 1000 and m[2]]
win = {}
if len(good) > 3:
    full = max(len(m[2]) for m in good)  # the last mark can come as the threads end
    good = [m for m in good if len(m[2]) == full]
    ma, mb = good[0], good[-1]
    n0 = (mb[0] - ma[0]) / 1000
    per = {}
    for tid, (nm, cs, g) in mb[2].items():
        c0, g0 = ma[2].get(tid, (0, 0, 0))[1:]
        per[f"{nm} {tid}"] = (round((cs - c0) / n0, 3), round((g - g0) / n0, 3))
    per = dict(sorted(per.items(), key=lambda x: -x[1][1])[:6])
    busy = [float(x[2]) for x in smp if len(x) > 2 and x[2].replace(".", "").isdigit()]
    win = {"frames": [ma[0], mb[0]], "wall_per_1000": round((mb[1] - ma[1]) / n0, 3),
           "threads_s_gcyc_per_1000": per, "total_s": round(sum(v[0] for v in per.values()), 3),
           "total_gcyc": round(sum(v[1] for v in per.values()), 3),
           "gpu_busy": round(sum(busy) / max(1, len(busy)), 1)}
res = {"which": o.which, "frames": n, "wall_s": round(wall, 1), "window": win, "arg": o.arg, "env": o.env,
       "first": smp[:1], "last": smp[-1:], "device_before": device_before, "device_after": device(),
       "floors_seen": sorted({tuple(x[5:7]) for x in smp if len(x) > 6}),
       "thermal_seen": sorted({x[7] for x in smp if len(x) > 7})}
(out / "result.json").write_text(json.dumps(res, indent=1))
(out / "samples.json").write_text(json.dumps(smp))
(out / "marks.json").write_text(json.dumps(marks))
print(json.dumps(res))
