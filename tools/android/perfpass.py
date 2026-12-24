#!/usr/bin/env python3
"""The Android test pass: replays recorded sessions on a handheld in real time and measures
how they play (docs/android-perf-pass.md).

    tools/android/perfpass.py devices
    tools/android/perfpass.py install [--device SERIAL]          # this checkout, as its own package
    tools/android/perfpass.py run [--device SERIAL] [--playlist full|quick|smoke] [--config fps60]
                                  [--only NAMES] [--label LABEL] [--fresh]
    tools/android/perfpass.py status [LABEL]
    tools/android/perfpass.py report build/android-perf/<label>[/<device>]
    tools/android/perfpass.py compare <old run dir> <new run dir>
    tools/android/perfpass.py restore [--device SERIAL]

It plays its own install, io.github.itsendymion.skieseternal.perfpass ("Skies PERF pass",
built and installed beside the player's by `install`, through tools/android/perf_apk.sh), so
the player's app, card and settings are never touched; `--package` picks another.

`run` replays each session of the playlist with the debuggable APK's command line
(SkiesActivity's `--esa args`), under `--fast --pace`, which holds the game's clock to real time
and replays exactly. It skips sessions that already have a result, so a pass that was stopped
picks up where it was. While a session plays it keeps:

- every frame's host time against the game's own time (`--trace-frame-time`): stalls;
- the presented pictures (SurfaceFlinger's latency data, read twice a second): rate and judder;
- the game's log (pace, sound gaps, --fps's governor, blend and late pictures, the route and
  main mode as the cheat engine watches them, which name the scene);
- each 2 s the GPU's busy share, clock and cap, temperatures, CPU clocks and caps, the battery,
  the game's memory; each 6 s each thread's CPU time; each 10 s Android's thermal status;
- the player's position (`--trace-pos`), compared with the recording's to say how far the
  replay stayed in step;
- a small screenshot every couple of minutes, to see the scenes a finding names.

Each session's folder holds result.json (the numbers and the findings), report.md, and the
raw files. `report` gathers a run into report.md at its top. `compare` lists what got worse.

The tool changes three device settings while it runs (stay awake while plugged in, the screen
timeout, and the media volume, which it turns down) and puts them back at the end, or with
`restore` if it was stopped. It never uninstalls the app (that deletes its folder, the disc
included) and never writes the player's own card: each session plays a copy.

Nothing it writes is committed: it holds pictures of the game.
"""
import argparse
import bisect
import json
import os
import queue
import re
import shlex
import shutil
import signal
import statistics
import subprocess
import sys
import threading
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CONFIG = Path(__file__).with_name("perfpass.json")
SESSIONS = ROOT / "tools/regress/sessions.json"
OUT = ROOT / "build/android-perf"
PLAY = Path(os.environ.get("SKIES_PLAY", Path.home() / "projects/skies-play"))

BASE_PKG = "io.github.itsendymion.skieseternal"
# adb as the other Android tools find it (perf_apk.sh, opening_bench.py): $ADB, PATH, or Homebrew's.
ADB = os.environ.get("ADB", shutil.which("adb") or "/opt/homebrew/share/android-commandlinetools/platform-tools/adb")
# The pass plays its own install, beside the player's (tools/android/perf_apk.sh TREE pass):
# the player's app, card and settings stay as they are, and a release-signed install there
# is no obstacle. set_package picks another.
PKG = ACTIVITY = FILES = REMOTE = KEEP = None


def set_package(name):
    global PKG, ACTIVITY, FILES, REMOTE, KEEP
    PKG = name if "." in name else "%s.perf%s" % (BASE_PKG, name)
    ACTIVITY = "%s/%s.SkiesActivity" % (PKG, BASE_PKG)
    FILES = "/sdcard/Android/data/%s/files" % PKG
    REMOTE = FILES + "/perfpass"
    KEEP = re.compile(r"skies|Skies|SDL|aurora|AndroidRuntime|DEBUG|libc|perfpass|lowmemorykiller|thermal|"
                      r"ActivityManager.*" + re.escape(PKG), re.I)
KGSL = "/sys/class/kgsl/kgsl-3d0"
TICK_MS = 1000.0 / 29.97

# Logged by the cheat engine, never written: the scene each stretch belongs to.
WATCHES = """
0+ 32 0x803475CC ?    # perfpass: main mode (6 field, 7 battle)
0+ 32 0x80311AC4 ?    # perfpass: route (0x63 world map, 500 and up a ship battle)
"""

# ---------------------------------------------------------------------------------------------
# The log

LINE = re.compile(r"^\s*(\d+)\.(\d+)\s+(\d+)\s+(\d+)\s+([VDIWEFA])\s+(.*?)\s*: (.*)$")

WATCH = re.compile(r"frame (\d+): watch 32-bit 0x(803475CC|80311AC4)[^=]* = 0x([0-9A-Fa-f]+)")
PACE = re.compile(r"pace frame (\d+) (ahead|behind) ([\d.]+) ms")
PIPELINES = re.compile(r"frame (\d+) waited ([\d.]+) s for (\d+) shader pipelines")
AUDIO_DRY = re.compile(r"frame (\d+): the output ran dry")
AUDIO_DROP = re.compile(r"frame (\d+): dropped a frame")
GOVERN_DROP = re.compile(r"of the last \d+ ticks (\d+) came late .*? and (\d+) made their in-between pictures.*?: (\d+) a tick now")
GOVERN_RAISE = re.compile(r"ticks kept time for \d+: trying (\d+) pictures a tick")
STATS_WORK = re.compile(r"a picture took ([\d.]+) ms on average, ([\d.]+) at most .*?a tick's work for its pictures took "
                        r"([\d.]+) ms on average, ([\d.]+) at most")
BLENDS = re.compile(r"(\d+) ticks' in-between pictures: (\d+) blended at ([\d.]+) on average \(([\d.]+) to ([\d.]+)\), "
                    r"(\d+) made too late")
SLOW_TICK = re.compile(r"tick (\d+): its pictures' work took ([\d.]+) ms")
FIRST = re.compile(r"first frame presented")
STOPPED = re.compile(r"ran (\d+) frames; stopping as --frames asked")
ASKED = re.compile(r"asked Android for ([\d.]+) pictures a second")
SLOTS = re.compile(r"in-between pictures blended by the refresh they are shown in")
PICTURES = re.compile(r"(\d+) pictures a game tick")
FRAME_ANY = re.compile(r"\bframe (\d+)\b")
OWN_LEVEL = re.compile(r"\[(DEBUG|INFO|WARNING)\] ")
COMPILED = re.compile(r"shader pipelines compiled: (\d+) in ([\d.]+) s")


def parse_log(text):
    """The events the analysis needs, each with its monotonic time in seconds."""
    events = {k: [] for k in ("watch", "pace", "pipelines", "audio", "govern", "work", "blends", "slow", "anchors",
                              "fatal", "errors", "pictures", "card")}
    events.update(first=None, stopped=None, asked=None, slots=False, compiled=None)
    game_pids = set()
    for line in text.splitlines():
        m = LINE.match(line)
        if not m:
            continue
        t = int(m.group(1)) + int(m.group(2)) / 10 ** len(m.group(2))
        level, tag, msg = m.group(5), m.group(6), m.group(7)
        own = OWN_LEVEL.match(msg)
        if own:  # SKIES_LOG_AS_ERROR: the line's own level, written at error priority
            level, msg = own.group(1)[0], msg[own.end():]
        if tag.startswith("skies"):
            game_pids.add(m.group(3))
        if level == "F" or "Fatal signal" in msg or (tag == "AndroidRuntime" and "FATAL" in msg):
            events["fatal"].append((t, tag, msg[:300], m.group(3)))
        if level == "E" and tag.startswith("skies"):
            events["errors"].append((t, tag, msg[:300]))
        if level == "E" and tag.endswith("::card"):
            events["card"].append((t, tag, msg[:300]))
        if not tag.startswith("skies"):
            continue
        if FIRST.search(msg) and events["first"] is None:
            events["first"] = t
            events["anchors"].append((1, t))
            continue
        w = WATCH.search(msg)
        if w:
            frame = int(w.group(1))
            events["watch"].append((frame, "mode" if w.group(2) == "803475CC" else "route", int(w.group(3), 16)))
            events["anchors"].append((frame, t))
            continue
        p = PACE.search(msg)
        if p:
            events["pace"].append((int(p.group(1)), p.group(2), float(p.group(3))))
            events["anchors"].append((int(p.group(1)), t))
            continue
        p = PIPELINES.search(msg)
        if p:
            events["pipelines"].append((int(p.group(1)), float(p.group(2)) * 1000, int(p.group(3))))
            events["anchors"].append((int(p.group(1)), t))
            continue
        for kind, rx in (("dry", AUDIO_DRY), ("drop", AUDIO_DROP)):
            a = rx.search(msg)
            if a:
                events["audio"].append((int(a.group(1)), kind))
                events["anchors"].append((int(a.group(1)), t))
                break
        g = GOVERN_DROP.search(msg)
        if g:
            events["govern"].append((t, "drop", int(g.group(3)), int(g.group(1)), int(g.group(2))))
        g = GOVERN_RAISE.search(msg)
        if g:
            events["govern"].append((t, "raise", int(g.group(1)), 0, 0))
        s = STATS_WORK.search(msg)
        if s:
            events["work"].append((t, float(s.group(1)), float(s.group(2)), float(s.group(3)), float(s.group(4))))
        b = BLENDS.search(msg)
        if b:
            events["blends"].append((t, int(b.group(1)), int(b.group(2)), float(b.group(3)), float(b.group(4)),
                                     float(b.group(5)), int(b.group(6))))
        s = SLOW_TICK.search(msg)
        if s:
            events["slow"].append((t, int(s.group(1)), float(s.group(2))))
        st = STOPPED.search(msg)
        if st:
            events["stopped"] = t
            events["anchors"].append((int(st.group(1)), t))
        a = ASKED.search(msg)
        if a:
            events["asked"] = float(a.group(1))
        if SLOTS.search(msg):
            events["slots"] = True
        c = COMPILED.search(msg)
        if c and events["compiled"] is None:
            events["compiled"] = (int(c.group(1)), float(c.group(2)))
        p = PICTURES.search(msg)
        if p:
            events["pictures"].append((t, int(p.group(1))))
    events["anchors"].sort()
    # Another app's crash in the same log (the Odin 3's own controller service, 2026-12-18) is
    # not the game's: keep the fatal lines of the processes that logged as the game.
    events["fatal"] = [f[:3] for f in events["fatal"] if not game_pids or f[3] in game_pids]
    return events


# ---------------------------------------------------------------------------------------------
# The game's timeline: which frame was on screen when

def parse_frame_times(text):
    """--trace-frame-time: {frame: (host_ms, virtual_ms)} for the frames that took the host over a field."""
    frames = {}
    for line in text.splitlines():
        parts = line.split()
        if len(parts) == 3:
            try:
                frames[int(parts[0])] = (float(parts[1]), float(parts[2]))
            except ValueError:
                pass
    return frames


class Timeline:
    """Maps game frames to device monotonic seconds and back. A frame's time is the nearest
    logged anchor at or before it (a log line naming its frame), moved on by the host time of
    the frames between, from --trace-frame-time (a frame it leaves out took under a field)."""

    def __init__(self, frame_times, anchors, last_frame=None):
        last = max([last_frame or 0] + list(frame_times) + [a[0] for a in anchors] + [1])
        self.last = last
        cum = [0.0] * (last + 2)
        for f in range(2, last + 1):
            host = frame_times.get(f, (10.0, 0.0))[0]
            cum[f] = cum[f - 1] + host / 1000.0
        self.cum = cum
        anchors = sorted(a for a in anchors if 1 <= a[0] <= last)
        self.anchor_frames = [a[0] for a in anchors]
        self.anchor_times = [a[1] for a in anchors]
        self.times = [self.time_of(f) for f in range(0, last + 1)] if anchors else []

    def time_of(self, frame):
        if not self.anchor_frames:
            return None
        frame = max(1, min(frame, self.last))
        i = bisect.bisect_right(self.anchor_frames, frame) - 1
        if i < 0:
            i = 0
        f0, t0 = self.anchor_frames[i], self.anchor_times[i]
        scale = 1.0
        if i + 1 < len(self.anchor_frames):
            # The trace rounds each frame to 0.1 ms and leaves out the short ones: stretch the
            # stretch between two anchors to meet the second. Shrink it however much that takes,
            # or its frames run past the second anchor and the map steps back there: a run that
            # fast-forwards shows its left-out frames for about 7 ms, not 10 (2026-12-21, the
            # normal-speed end of such runs was read as other frames). Longer than the frames
            # account for is a stop, which stays before the second anchor.
            f1, t1 = self.anchor_frames[i + 1], self.anchor_times[i + 1]
            span = self.cum[f1] - self.cum[f0]
            if span > 0 and 0 <= (t1 - t0) / span <= 1.25:
                scale = (t1 - t0) / span
        return t0 + (self.cum[frame] - self.cum[f0]) * scale

    def frame_at(self, t):
        """The frame on screen at time t: the last whose time is at or before it."""
        if not self.times:
            return None
        i = bisect.bisect_right(self.times, t, lo=1) - 1
        return max(1, min(i, self.last))


# ---------------------------------------------------------------------------------------------
# Scenes

def scene_name(mode, route):
    if route is None:
        return "boot and title" if mode is None else "mode %d" % mode
    if route >= 500:
        what = "ship battle"
    elif route == 0x63:
        what = "world map"
    elif mode == 7:
        what = "battle"
    elif mode == 6:
        what = "field"
    else:
        what = "scene (mode %s)" % mode
    return "%s, route %d" % (what, route)


def segments(watch, last_frame):
    """(first, last, name) runs of frames in one scene, from the route and main mode watches."""
    mode = route = None
    start = 1
    out = []
    for frame, kind, value in sorted(watch):
        name = scene_name(mode, route)
        new_mode, new_route = (value, route) if kind == "mode" else (mode, value)
        if scene_name(new_mode, new_route) != name and frame > start:
            out.append([start, frame - 1, name])
            start = frame
        mode, route = new_mode, new_route
    out.append([start, max(start, last_frame), scene_name(mode, route)])
    merged = []
    for seg in out:
        if merged and merged[-1][2] == seg[2]:
            merged[-1][1] = seg[1]
        else:
            merged.append(seg)
    return merged


def scene_at(segs, frame):
    for first, last, name in segs:
        if first <= frame <= last:
            return name
    return segs[-1][2] if segs else "?"


# ---------------------------------------------------------------------------------------------
# Analysis

def level(value, pair, higher_is_worse=True):
    """'fail', 'warn' or None for a value against a [warn, fail] pair."""
    warn, fail = pair
    if higher_is_worse:
        return "fail" if value >= fail else "warn" if value >= warn else None
    return "fail" if value <= fail else "warn" if value <= warn else None


def nominal_ms(frame_times):
    """A frame's own time when nothing waits: the usual virtual time a frame (a tick under --fast)."""
    own = [v for _, v in frame_times.values() if v > 0]
    return statistics.median(own) if len(own) >= 20 else TICK_MS


def own_ms(virtual, nominal):
    return max(virtual, nominal) if virtual > 0 else nominal


def near_shot(t, shots):
    return t is not None and any(-0.2 <= t - s <= 1.5 for s in shots)


def stalls(frame_times, pipelines, shots, timeline, limits, paced_from=0):
    """Frames whose host time ran past the game's own time for them by limits[0] ms or more.
    Frames before paced_from ran at full speed and are left out; so are stalls a screenshot by
    the pass made (counted apart)."""
    compiled = {f for f, _, _ in pipelines}
    nominal = nominal_ms(frame_times)
    found = []
    for frame, (host, virtual) in sorted(frame_times.items()):
        if frame <= paced_from:
            continue
        over = host - own_ms(virtual, nominal)
        severity = level(over, limits)
        if not severity:
            continue
        cause = None
        if frame in compiled or frame + 1 in compiled:
            cause = "shader pipelines compiling (under --pace a frame waits for them; play skips the draw)"
        t = timeline.time_of(frame) if timeline else None
        if cause is None and near_shot(t, shots):
            cause = "shot"
        found.append({"frame": frame, "ms": round(over, 1), "host_ms": host, "severity": severity, "cause": cause})
    return found


def present_analysis(presents_ns, vsync_ns, fps, timeline, frame_times, segs, limits, paced_from=0, shots=()):
    """Rate, judder and dips from the presented pictures, per scene and in windows."""
    presents = sorted(set(presents_ns))
    if len(presents) < 3 or timeline is None or not timeline.times:
        return {"presents": len(presents)}, [], []
    vsync_ms = vsync_ns / 1e6 if vsync_ns else 1000.0 / 60
    fps = fps * 29.97 / 30  # the game's ticks come at 29.97 a second
    want_ms = 1000.0 / fps
    step = max(1, round(want_ms / vsync_ms)) * vsync_ms
    # The game's own waits (a load, the console's own slowdown) set its pace there: left out.
    nominal = nominal_ms(frame_times)
    waiting = {f for f, (host, virtual) in frame_times.items() if virtual > 1.25 * nominal}
    intervals = []  # (t_end, ms, frame, excluded)
    for a, b in zip(presents, presents[1:]):
        ms = (b - a) / 1e6
        t = b / 1e9
        frame = timeline.frame_at(t)
        excluded = (ms > 1000 or frame is None or frame <= paced_from + 30 or near_shot(t, shots)
                    or any(f in waiting for f in range(max(1, frame - 2), frame + 2)))
        intervals.append((t, ms, frame, excluded))
    used = [iv for iv in intervals if not iv[3]]
    off = [iv for iv in used if abs(iv[1] - step) > vsync_ms / 2]
    overall = {
        "presents": len(presents),
        "vsync_ms": round(vsync_ms, 3),
        "step_ms": round(step, 2),
        "fps": round(1000.0 / statistics.mean(iv[1] for iv in used), 2) if used else None,
        "interval_ms": percentiles([iv[1] for iv in used]),
        "judder_share": round(len(off) / len(used), 4) if used else None,
        "excluded_intervals": len(intervals) - len(used),
    }
    per_scene = {}
    for iv in used:
        name = scene_at(segs, iv[2])
        s = per_scene.setdefault(name, {"n": 0, "ms": 0.0, "off": 0, "max": 0.0})
        s["n"] += 1
        s["ms"] += iv[1]
        s["off"] += abs(iv[1] - step) > vsync_ms / 2
        s["max"] = max(s["max"], iv[1])
    scenes = []
    for name, s in per_scene.items():
        scenes.append({"scene": name, "seconds": round(s["ms"] / 1000, 1), "fps": round(1000.0 * s["n"] / s["ms"], 2),
                       "judder_share": round(s["off"] / s["n"], 4), "max_interval_ms": round(s["max"], 1)})
    scenes.sort(key=lambda s: -s["judder_share"])

    findings = []
    # Judder: windows of window_s where too many pictures were off the step.
    window = limits["window_s"]
    dips = []
    start = 0
    for i, iv in enumerate(used):
        while used[start][0] < iv[0] - window:
            start += 1
        span = used[start:i + 1]
        if span[-1][0] - span[0][0] < window * 0.9:
            continue
        shown_ms = sum(x[1] for x in span)
        rate = 1000.0 * len(span) / shown_ms
        if rate < limits["rate_min"] * fps:
            dips.append((span[0][0], iv[0], rate, span[0][2], iv[2]))
    for d in merge_windows(dips):
        seconds = d[1] - d[0]
        severity = level(seconds, limits["dip_s"]) or "warn"
        findings.append({"kind": "rate dip", "severity": severity, "frame": d[3], "to_frame": d[4],
                         "seconds": round(seconds, 1), "fps": round(d[2], 1),
                         "what": "%.1f s under %d%% of %.2f pictures a second (lowest %.1f)" % (
                             seconds, round(100 * limits["rate_min"]), fps, d[2])})
    for s in scenes:
        if s["seconds"] < 5:
            continue
        severity = level(s["judder_share"], limits["judder_share"])
        if severity:
            first = next((seg[0] for seg in segs if seg[2] == s["scene"]), None)
            findings.append({"kind": "judder", "severity": severity, "frame": first, "scene": s["scene"],
                             "what": "%.1f%% of pictures shown off the %.1f ms step over %.0f s" % (
                                 100 * s["judder_share"], step, s["seconds"])})
    return overall, scenes, findings


def merge_windows(dips):
    """Merges overlapping (start, end, rate, first frame, last frame) windows; keeps the lowest rate."""
    out = []
    for d in sorted(dips):
        if out and d[0] <= out[-1][1]:
            o = out[-1]
            out[-1] = (o[0], max(o[1], d[1]), min(o[2], d[2]), o[3], d[4])
        else:
            out.append(d)
    return out


def percentiles(values):
    if not values:
        return None
    v = sorted(values)

    def at(p):
        return round(v[min(len(v) - 1, int(p * (len(v) - 1) + 0.5))], 2)
    return {"p50": at(0.5), "p95": at(0.95), "p99": at(0.99), "max": round(v[-1], 2)}


def speed(frame_times, timeline, segs, last_frame, paced_from=0):
    """The game's speed per scene: frames' own time over the host time they took."""
    per = {}
    nominal = nominal_ms(frame_times)
    for frame in range(max(2, paced_from + 1), last_frame + 1):
        host, virtual = frame_times.get(frame, (None, None))
        if host is None:
            continue
        name = scene_at(segs, frame)
        s = per.setdefault(name, [0.0, 0.0])
        s[0] += own_ms(virtual, nominal)
        s[1] += host
    return {name: round(own / host, 3) for name, (own, host) in per.items() if host > 10000}


def fps_findings(events, fps, timeline, segs, limits):
    """--fps's own view: the governor, how evenly the in-between pictures were blended, late
    pictures, and how much of a tick the pictures' work took."""
    out = []
    if fps <= 30:
        return out
    if events["asked"] is None:
        out.append({"kind": "rate request", "severity": "warn", "frame": None,
                    "what": "the log never says Android took the request for %d pictures a second" % fps})
    for t, kind, now, late_ticks, late_pictures in events["govern"]:
        if kind != "drop":
            continue
        frame = timeline.frame_at(t) if timeline else None
        severity = level(1, limits["governor_drops"])
        out.append({"kind": "governor", "severity": severity, "frame": frame,
                    "what": "dropped to %d pictures a tick (%d late ticks, %d with late pictures)" % (
                        now, late_ticks, late_pictures)})
    for t, ticks, count, avg, low, high, late in events["blends"]:
        frame = timeline.frame_at(t) if timeline else None
        if events["slots"] and count:
            expected = 0.5  # picture k of n at k/n: they average a half whatever n is
            severity = level(abs(avg - expected), limits["blend_off"])
            if severity:
                out.append({"kind": "uneven blend", "severity": severity, "frame": frame,
                            "what": "in-between pictures blended at %.3f on average (%.3f to %.3f), not %.3f" % (
                                avg, low, high, expected)})
        if count:
            severity = level(late / count, limits["late_pictures_share"])
            if severity:
                out.append({"kind": "late pictures", "severity": severity, "frame": frame,
                            "what": "%d of %d in-between pictures made too late for their refresh" % (late, count)})
    tick = 1000.0 / 29.97
    for t, pic_avg, pic_max, work_avg, work_max in events["work"]:
        severity = level(work_avg / tick, limits["tick_work_share"])
        if severity:
            frame = timeline.frame_at(t) if timeline else None
            out.append({"kind": "tick work", "severity": severity, "frame": frame,
                        "what": "a tick's work for its pictures took %.1f ms on average (%.1f at most) of a %.1f ms tick" % (
                            work_avg, work_max, tick)})
    return collapse(out, segs)


def collapse(findings, segs):
    """One finding a kind a scene, keeping the worst and counting the rest."""
    kept = {}
    order = {"fail": 2, "warn": 1, "info": 0, None: 0}
    for f in findings:
        scene = f.get("scene") or (scene_at(segs, f["frame"]) if f.get("frame") else "?")
        f["scene"] = scene
        key = (f["kind"], scene)
        if key not in kept:
            kept[key] = dict(f, count=1)
        else:
            k = kept[key]
            k["count"] += 1
            if order[f["severity"]] > order[k["severity"]]:
                kept[key] = dict(f, count=k["count"])
    return list(kept.values())


def clock_findings(slow, limits):
    """(figures, findings) on whether the CPU had the caps this device normally has. A device mode
    can move them for hours, and the judder then says nothing about the build."""
    figures, findings = {}, []
    # The fastest core's idle share is context, not a warning: a light scene leaves it idle in
    # normal play too (the Odin 3 Portal, over 75% of a main run's samples).
    fastest = [(s["cpu_mhz"][-1], s["cpu_cap_mhz"][-1]) for s in slow if s.get("cpu_mhz") and s.get("cpu_cap_mhz")]
    if fastest:
        figures["fastest_core_slow_share"] = round(sum(1 for mhz, cap in fastest if mhz < 0.6 * cap) / len(fastest), 3)
    normal = limits.get("cpu_caps_mhz")
    first = next((s["cpu_cap_mhz"] for s in slow if s.get("cpu_cap_mhz")), None)
    if normal and first and first != normal:
        findings.append({"kind": "device clocks", "severity": "warn", "frame": None,
                         "what": "the session began with the CPU capped at %s MHz, where this device normally has %s: "
                                 "compare it only with sessions at the same caps" % (
                                     "/".join(map(str, first)), "/".join(map(str, normal)))})
    return figures, findings


def samples_summary(samples, limits):
    """Heat, clocks, memory and power from the 2 s samples."""
    slow = [s for s in samples if s.get("kind") == "slow"]
    status = [s for s in samples if s.get("kind") == "thermal"]
    out = {}
    findings = []
    if slow:
        out, findings = clock_findings(slow, limits)

        def series(key):
            return [s[key] for s in slow if s.get(key) is not None]
        for key in ("gpu_busy", "gpu_mhz", "gpu_cap_mhz", "gpu_c", "cpu_c", "skin_c", "battery_c", "power_w"):
            v = series(key)
            if v:
                out[key] = {"mean": round(statistics.mean(v), 2), "max": round(max(v), 2), "min": round(min(v), 2)}
        # Caps lowered from where the session began (a device mode may cap from the start).
        caps = [s["cpu_cap_mhz"] for s in slow if s.get("cpu_cap_mhz")]
        if caps:
            first = caps[0]
            out["cpu_caps_mhz_at_start"] = first
            out["cpu_capped_share"] = round(sum(1 for c in caps if any(a < b for a, b in zip(c, first))) / len(caps), 3)
        gcap = [s["gpu_cap_mhz"] for s in slow if s.get("gpu_cap_mhz")]
        if gcap:
            out["gpu_capped_share"] = round(sum(1 for c in gcap if c < gcap[0]) / len(gcap), 3)
        rss = series("rss_mb")
        if rss:
            out["rss_mb"] = {"max": max(rss), "end": rss[-1], "early": statistics.median(rss[len(rss) // 10:len(rss) // 10 + 15] or rss)}
            severity = level(max(rss), limits["rss_mb"])
            if severity:
                findings.append({"kind": "memory", "severity": severity, "frame": None,
                                 "what": "the game held %d MB at its peak" % max(rss)})
            growth = rss[-1] - out["rss_mb"]["early"]
            severity = level(growth, limits["rss_growth_mb"])
            if severity:
                findings.append({"kind": "memory growth", "severity": severity, "frame": None,
                                 "what": "memory grew %d MB from early in the session to its end" % growth})
        gpu_c = series("gpu_c")
        if gpu_c:
            severity = level(max(gpu_c), limits["gpu_temp_c"])
            if severity:
                findings.append({"kind": "heat", "severity": severity, "frame": None,
                                 "what": "the GPU reached %.0f C" % max(gpu_c)})
        battery = series("battery_pct")
        if battery:
            out["battery_pct"] = {"start": battery[0], "end": battery[-1], "min": min(battery)}
    if status:
        worst = max(s["status"] for s in status)
        out["thermal_status_max"] = worst
        severity = level(worst, limits["thermal_status"])
        if severity:
            findings.append({"kind": "thermal status", "severity": severity, "frame": None,
                             "what": "Android's thermal status reached %d (0 none, 1 light, 2 moderate, 3 severe, "
                                     "4 critical)" % worst})
    return out, findings


def threads_summary(samples):
    """Each thread's share of a core over the session, from the first and last thread samples."""
    snaps = [s for s in samples if s.get("kind") == "threads" and s.get("threads")]
    if len(snaps) < 2:
        return {}
    a, b = snaps[0], snaps[-1]
    seconds = b["t"] - a["t"]
    if seconds <= 0:
        return {}
    use = {}
    for tid, (name, ticks) in b["threads"].items():
        if tid in a["threads"]:
            share = (ticks - a["threads"][tid][1]) / 100.0 / seconds
            if share > 0.01:
                use[name] = round(use.get(name, 0.0) + share, 3)
    return dict(sorted(use.items(), key=lambda kv: -kv[1])[:10])


def read_positions(text):
    """--trace-pos lines: frame x y z heading."""
    out = []
    for line in text.splitlines():
        parts = line.split()
        if len(parts) >= 4 and parts[0].isdigit():
            try:
                out.append((int(parts[0]), float(parts[1]), float(parts[2]), float(parts[3])))
            except ValueError:
                pass
    return out


def drift(recorded, replayed, frames_needed=60, distance=20.0):
    """The first frame where the replay's player left the recording's and stayed apart for
    frames_needed frames, or None if it never did (or there is nothing to compare)."""
    if not recorded or not replayed:
        return None
    frames = [p[0] for p in replayed]
    apart_since = None
    for f, x, y, z in recorded:
        i = bisect.bisect_right(frames, f) - 1
        if i < 0:
            continue
        _, rx, ry, rz = replayed[i]
        far = ((rx - x) ** 2 + (rz - z) ** 2) ** 0.5 > distance
        if far:
            if apart_since is None:
                apart_since = f
            elif f - apart_since >= frames_needed:
                return apart_since
        else:
            apart_since = None
    if replayed[-1][0] < recorded[-1][0] - 3 * frames_needed and recorded[-1][0] - replayed[-1][0] > frames_needed:
        return replayed[-1][0]
    return None


def analyse(folder, session, config, limits, fps):
    """Reads a session's raw files and writes result.json and report.md beside them."""
    folder = Path(folder)
    # A log reopened after a USB drop starts again from the top of the device's buffer, and the
    # one read after the link was given up repeats the rest: take each line once, in order.
    lines = []
    for name in ("logcat.txt", "logcat-after-drop.txt"):
        if (folder / name).exists():
            lines += (folder / name).read_text(errors="replace").splitlines()
    text = "".join(line + "\n" for line in dict.fromkeys(lines))
    events = parse_log(text)
    frame_times = parse_frame_times((folder / "frametime.txt").read_text()) if (folder / "frametime.txt").exists() else {}
    samples = []
    if (folder / "samples.jsonl").exists():
        for line in (folder / "samples.jsonl").read_text().splitlines():
            try:
                samples.append(json.loads(line))
            except ValueError:
                pass
    meta = json.loads((folder / "meta.json").read_text()) if (folder / "meta.json").exists() else {}
    shift = int(meta.get("present_clock_minus_log_s", 0.0) * 1e9)
    presents = [p - shift for s in samples if s.get("kind") == "presents" for p in s["ns"]]
    vsync = next((s["vsync_ns"] for s in samples if s.get("kind") == "presents" and s.get("vsync_ns")), None)
    shots = [s["mono"] for s in samples if s.get("kind") == "shot" and s.get("mono")]
    last_frame = max([meta.get("frames_ran") or 0] + list(frame_times) + [1])
    timeline = Timeline(frame_times, events["anchors"], last_frame) if events["anchors"] else None
    segs = segments(events["watch"], last_frame)

    paced_from = meta.get("paced_from") or 0
    found_stalls = stalls(frame_times, events["pipelines"], shots, timeline, limits["stall_ms"], paced_from)
    shot_stalls = [s for s in found_stalls if s["cause"] == "shot"]
    found_stalls = [s for s in found_stalls if s["cause"] != "shot"]
    findings = []
    for s in found_stalls:
        findings.append({"kind": "stall", "severity": s["severity"], "frame": s["frame"],
                         "what": "the screen stopped for %.0f ms beyond the game's own frame%s" % (
                             s["ms"], " (%s)" % s["cause"] if s["cause"] else "")})
    overall, scenes, present_findings = present_analysis(presents, vsync, fps, timeline, frame_times, segs, limits,
                                                         paced_from, shots)
    findings += present_findings
    findings += fps_findings(events, fps, timeline, segs, limits)
    if events["compiled"] and events["compiled"][1] > 20:
        findings.append({"kind": "cold shader cache", "severity": "warn", "frame": None,
                         "what": "the starter pipelines took %.0f s to compile at the start, so the first minute "
                                 "measures compiling too" % events["compiled"][1]})
    gaps = len(events["audio"])
    if gaps:
        severity = level(gaps, limits["audio_gaps"])
        findings.append({"kind": "sound gaps", "severity": severity, "frame": events["audio"][0][0],
                         "what": "the sound output ran dry or dropped audio %d time%s (first at frame %d)" % (
                             gaps, "" if gaps == 1 else "s", events["audio"][0][0])})
    speeds = speed(frame_times, timeline, segs, last_frame, paced_from)
    for name, value in speeds.items():
        if value < limits["speed_min"]:
            first = next((seg[0] for seg in segs if seg[2] == name), None)
            findings.append({"kind": "slow game", "severity": "warn" if value > limits["speed_min"] - 0.05 else "fail",
                             "frame": first, "scene": name, "what": "the game ran at %.1f%% speed" % (100 * value)})
    device, device_findings = samples_summary(samples, limits)
    findings += device_findings
    for t, tag, msg in events["fatal"][:3]:
        at_exit = events["stopped"] is not None and t >= events["stopped"]
        findings.append({"kind": "crash at exit" if at_exit else "crash", "severity": "fail",
                         "frame": None if at_exit else (timeline.frame_at(t) if timeline else None),
                         "what": "%s: %s" % (tag, msg)})
    expected = meta.get("frames")
    ran = meta.get("frames_ran")
    if meta.get("outcome") == "link lost":
        findings.append({"kind": "link lost", "severity": "fail", "frame": ran,
                         "what": "the USB link to the device dropped at about frame %s of %s; the numbers stop there "
                                 "(%s)" % (ran, expected, meta.get("link_error", "?"))})
    elif meta.get("outcome") not in (None, "finished"):
        findings.append({"kind": "run", "severity": "fail", "frame": ran,
                         "what": "the session %s at frame %s of %s" % (meta.get("outcome"), ran, expected)})
    drops = meta.get("link_drops") or []
    if drops and meta.get("outcome") != "link lost" or len(drops) > 1:
        findings.append({"kind": "link drops", "severity": "warn", "frame": drops[0].get("frame") or None,
                         "what": "the USB link dropped %d time%s (at about frame%s %s; down %s s) and came back; the "
                                 "game played on, and what the device did while it was away is read from its log" % (
                                     len(drops), "" if len(drops) == 1 else "s", "" if len(drops) == 1 else "s",
                                     ", ".join(str(d.get("frame")) for d in drops[:8]),
                                     "/".join(str(d.get("down_s", "?")) for d in drops[:8]))})
    if meta.get("presents_counted") == 0 and meta.get("outcome") == "finished":
        findings.append({"kind": "no presents", "severity": "warn", "frame": None,
                         "what": "no presented pictures were read, so judder and rate were not measured (layers "
                                 "the device listed for the game: %s)" % ("; ".join(meta.get("present_layer_listing") or [])
                                                                          or "none")})
    away = [s for s in samples if s.get("kind") == "away"]
    if away:
        findings.append({"kind": "interrupted", "severity": "fail", "frame": away[0].get("frame") or None,
                         "what": "another app had the screen in %d of the 10-second checks, from about frame %s "
                                 "(%s): what was measured then is not the game's" % (
                                     len(away), away[0].get("frame"), away[0].get("top"))})
    if events["card"]:
        t, tag, msg = events["card"][0]
        findings.append({"kind": "memory card", "severity": "fail",
                         "frame": timeline.frame_at(t) if timeline else None,
                         "what": "the game could not use its memory card (%d error%s, first: %s)" % (
                             len(events["card"]), "" if len(events["card"]) == 1 else "s", msg)})
    in_step = None
    if meta.get("recorded_pos"):
        rec = Path(meta["recorded_pos"])
        recorded = read_positions(rec.read_text()) if rec.exists() else []
        replayed = read_positions((folder / "pos.txt").read_text()) if (folder / "pos.txt").exists() else []
        left = drift(recorded, replayed, distance=20.0)
        if len(recorded) >= 100 and len({p[1:] for p in replayed}) < 5:
            # --trace-pos writes a line only when the player moves: a replay that never left the
            # title (or a load) has none or one, which drift() would read as leaving at the
            # recording's first step.
            in_step = recorded[0][0]
            findings.append({"kind": "never played", "severity": "fail", "frame": None,
                             "what": "the replay never reached the field (%d position%s against the recording's "
                                     "%d): it stayed at the title or a load, so the session measured nothing of "
                                     "the story" % (len(replayed), "" if len(replayed) == 1 else "s", len(recorded))})
        elif rec.exists():
            in_step = left
            retimed = any(str(a).endswith("-r1.txt") for a in meta.get("args", []))
            if left is not None and retimed:
                # A re-timed pad (regress.md: pad35-r1.txt) moves later presses, while the recording's
                # positions stay where they were: past the first re-timed battle they part by design.
                findings.append({"kind": "replay drift", "severity": "info", "frame": left,
                                 "what": "the re-timed pad's replay parts from the original recording's positions "
                                         "at frame %d of %s, as it does past a re-timed battle end" % (left, expected)})
            elif left is not None:
                findings.append({"kind": "replay drift", "severity": "warn", "frame": left,
                                 "what": "the replay left the recording at frame %d of %s: what follows is not what "
                                         "Endymion played (perf still counts)" % (left, expected)})
    for f in findings:
        if f.get("frame") and not f.get("scene"):
            f["scene"] = scene_at(segs, f["frame"])
        if f.get("frame") and timeline:
            t = timeline.time_of(f["frame"])
            if t is not None and events["first"] is not None:
                f["at_s"] = round(t - events["first"], 1)
                f["shot"] = nearest_shot(samples, t)
    findings = sorted(collapse(findings, segs), key=lambda f: ({"fail": 0, "warn": 1}.get(f["severity"], 2),
                                                               f.get("frame") or 0))
    verdict = "fail" if any(f["severity"] == "fail" for f in findings) else \
        "warn" if any(f["severity"] == "warn" for f in findings) else "pass"
    result = {
        "session": session, "config": config, "fps": fps, "verdict": verdict, "meta": meta,
        "frames": {"asked": expected, "ran": ran, "left_recording_at": in_step},
        "presented": overall, "scenes": scenes[:40], "speed": speeds, "device": device,
        "threads": threads_summary(samples),
        "pipelines_compiled": events["compiled"],
        "fps_stats": {"asked_rate": events["asked"], "slots": events["slots"],
                      "governor": [g[1:] for g in events["govern"]],
                      "work_ms_avg": round(statistics.mean(w[3] for w in events["work"]), 2) if events["work"] else None,
                      "blend_avg": round(statistics.mean(b[3] for b in events["blends"]), 3) if events["blends"] else None},
        "stalls": sorted(([f["frame"], f["ms"]] for f in found_stalls), key=lambda s: -s[1])[:50],
        "stalls_from_screenshots": len(shot_stalls),
        "pipeline_waits": events["pipelines"][:50],
        "findings": findings,
        "segments": segs,
    }
    (folder / "result.json").write_text(json.dumps(result, indent=1) + "\n")
    (folder / "report.md").write_text(session_report(result))
    return result


def nearest_shot(samples, t):
    best = None
    for s in samples:
        if s.get("kind") == "shot" and s.get("mono") is not None and s.get("file"):
            d = abs(s["mono"] - t)
            if best is None or d < best[0]:
                best = (d, s["file"])
    return best[1] if best and best[0] < 45 else None


def session_report(r):
    m = r["meta"]
    lines = ["# %s, %s: %s" % (r["session"], r["config"], r["verdict"].upper()), ""]
    lines.append("%s (%s, Android %s), build %s, %s." % (
        m.get("device_name", "?"), m.get("model", "?"), m.get("android", "?"), m.get("label", "?"),
        m.get("started", "?")))
    p = r["presented"]
    d = r["device"]
    lines.append("")
    lines.append("| Measure | Value |")
    lines.append("|---|---|")
    lines.append("| Frames | %s of %s%s |" % (r["frames"]["ran"], r["frames"]["asked"],
                                               ", replay left the recording at %s" % r["frames"]["left_recording_at"]
                                               if r["frames"]["left_recording_at"] else ""))
    if p.get("fps"):
        lines.append("| Pictures a second | %s (asked %s), step %s ms, judder %.2f%% |" % (
            p["fps"], r["fps"], p["step_ms"], 100 * (p["judder_share"] or 0)))
        lines.append("| Interval ms p50/p95/p99/max | %s |" % "/".join(str(p["interval_ms"][k]) for k in
                                                                    ("p50", "p95", "p99", "max")))
    for key, name in (("gpu_busy", "GPU busy"), ("gpu_mhz", "GPU MHz"), ("gpu_c", "GPU C"), ("cpu_c", "CPU C"),
                      ("skin_c", "Skin C"), ("power_w", "Battery W")):
        if key in d:
            lines.append("| %s mean/max | %s / %s |" % (name, d[key]["mean"], d[key]["max"]))
    if "rss_mb" in d:
        lines.append("| Memory MB peak/end | %s / %s |" % (d["rss_mb"]["max"], d["rss_mb"]["end"]))
    if "cpu_caps_mhz_at_start" in d:
        lines.append("| CPU caps MHz at the start | %s, the fastest core under 60%% of its cap in %.0f%% of samples |" % (
            "/".join(map(str, d["cpu_caps_mhz_at_start"])), 100 * d.get("fastest_core_slow_share", 0)))
    if "thermal_status_max" in d:
        lines.append("| Thermal status max | %s |" % d["thermal_status_max"])
    if r["threads"]:
        lines.append("| Busiest threads (cores) | %s |" % ", ".join("%s %.2f" % kv for kv in list(r["threads"].items())[:5]))
    lines.append("")
    if r["findings"]:
        lines.append("## Findings")
        lines.append("")
        for f in r["findings"]:
            where = "frame %s" % f["frame"] if f.get("frame") else "session"
            if f.get("at_s") is not None:
                where += " (%d:%02d in)" % divmod(int(f["at_s"]), 60)
            more = " (x%d)" % f["count"] if f.get("count", 1) > 1 else ""
            shot = " [shot](%s)" % f["shot"] if f.get("shot") else ""
            lines.append("- **%s** %s, %s, %s: %s%s%s" % (f["severity"], f["kind"], where, f.get("scene", "?"),
                                                         f["what"], more, shot))
        lines.append("")
    if r["scenes"]:
        lines.append("## Scenes, most judder first")
        lines.append("")
        lines.append("| Scene | Seconds | Pictures/s | Judder | Longest ms |")
        lines.append("|---|---:|---:|---:|---:|")
        for s in r["scenes"][:15]:
            lines.append("| %s | %s | %s | %.2f%% | %s |" % (s["scene"], s["seconds"], s["fps"],
                                                           100 * s["judder_share"], s["max_interval_ms"]))
        lines.append("")
    return "\n".join(lines) + "\n"


# ---------------------------------------------------------------------------------------------
# The device

class Adb:
    def __init__(self, serial=None):
        self.serial = serial

    def cmd(self, *args):
        return [ADB] + (["-s", self.serial] if self.serial else []) + list(args)

    def run(self, *args, check=True, text=True, timeout=120):
        r = subprocess.run(self.cmd(*args), capture_output=True, text=text, timeout=timeout)
        if check and r.returncode != 0:
            raise RuntimeError("adb %s: %s" % (" ".join(args)[:200], (r.stderr or "").strip()[:500]))
        return r.stdout

    def sh(self, command, **kw):
        return self.run("shell", command, **kw)

    def prop(self, name):
        return self.sh("getprop " + name, check=False).strip()

    def present(self):
        try:
            return self.run("get-state", check=False, timeout=15).strip() == "device"
        except subprocess.TimeoutExpired:
            return False

    def wait(self, seconds):
        """Waits for the device to be back on the link (a USB drop takes 10 to 20 s on the Odin 3)."""
        end = time.time() + seconds
        while time.time() < end:
            if self.present():
                time.sleep(3)  # let it settle
                return True
            time.sleep(5)
        return False


class Shell:
    """One long-lived `adb shell`, so a sample costs a few commands, not a process."""

    def __init__(self, adb):
        self.p = subprocess.Popen(adb.cmd("shell"), stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                  stderr=subprocess.STDOUT, text=True, bufsize=1)
        self.n = 0
        self.lock = threading.Lock()
        # A reader thread, so a shell that stops answering times out instead of blocking a read
        # for good (the Odin 3 Portal, 2026-12-18: both shells went silent for half an hour when
        # its own settings app restarted, with no drop and no error).
        self.lines = queue.Queue()
        threading.Thread(target=self._read, daemon=True).start()

    def _read(self):
        for line in self.p.stdout:
            self.lines.put(line)
        self.lines.put(None)

    def __call__(self, command, timeout=20):
        with self.lock:
            self.n += 1
            marker = "__perfpass_%d__" % self.n
            try:
                # The braces send every command's stderr away, not just the last one of a pipeline's:
                # dumpsys piped into grep -m1 complains of a broken pipe each time, and the shell merges
                # stderr into stdout, so under load that line could arrive after the marker and lead the
                # next command's reply (the Odin 2 Portal, 2026-12-21: eleven healthy runs stopped as
                # crashed when it led the liveness check's "up").
                self.p.stdin.write("{ %s\n} 2>/dev/null; echo %s\n" % (command, marker))
                self.p.stdin.flush()
            except OSError as error:
                raise RuntimeError("adb shell closed (%s)" % error)
            out = []
            end = time.time() + timeout
            while True:
                try:
                    line = self.lines.get(timeout=max(0.0, end - time.time()))
                except queue.Empty:
                    # Out of step from here on: end the shell, so the link is reopened.
                    self.p.kill()
                    raise RuntimeError("adb shell: no answer in %d s to %s" % (timeout, command[:80]))
                if line is None:
                    raise RuntimeError("adb shell closed")
                if line.strip() == marker:
                    return "".join(out)
                out.append(line)

    def close(self):
        try:
            self.p.stdin.write("exit\n")
            self.p.stdin.flush()
            self.p.wait(timeout=5)
        except Exception:
            self.p.kill()
        # Close the pipe here, so a dead link's unwritten bytes never print a traceback at exit.
        try:
            self.p.stdin.close()
        except OSError:
            pass


class Logcat(threading.Thread):
    """Streams the device log to a file, keeping the lines the analysis reads."""

    def __init__(self, adb, path, before=None):
        """With `before` (the Logcat of the link that dropped), appends to the file and keeps
        what that one saw. The new stream starts from the top of the device's buffer, so the
        file then holds some lines twice; analyse() reads each once."""
        super().__init__(daemon=True)
        self.p = subprocess.Popen(adb.cmd("logcat", "-v", "monotonic"), stdout=subprocess.PIPE,
                                  stderr=subprocess.DEVNULL, text=True, errors="replace", bufsize=1)
        self.f = open(path, "a" if before else "w", buffering=1)
        self.stopped = before.stopped if before else None
        self.first = before.first if before else None
        self.marks = dict(before.marks) if before else {}
        self.fatal = before.fatal if before else False
        self.last_frame = before.last_frame if before else 0
        self.seen_behind = set()  # the times of pace stalls counted, so a replayed buffer counts each once
        if before:
            self.seen_behind = set(before.seen_behind)

    def run(self):
        for line in self.p.stdout:
            if not KEEP.search(line):
                continue
            self.f.write(line)
            m = LINE.match(line)
            if not m:
                continue
            t = int(m.group(1)) + int(m.group(2)) / 10 ** len(m.group(2))
            msg = m.group(7)
            if m.group(6) == "perfpass" and msg.startswith("mark "):
                self.marks[msg[5:].strip()] = t
            if STOPPED.search(msg):
                self.stopped = t
            if FIRST.search(msg) and self.first is None:
                self.first = t
            if m.group(5) == "F" or "Fatal signal" in msg:
                self.fatal = True
            p = PACE.search(msg)
            if p and p.group(2) == "behind" and float(p.group(3)) >= 100:
                self.seen_behind.add(t)
            f = FRAME_ANY.search(msg)
            if f and m.group(6).startswith("skies"):
                self.last_frame = max(self.last_frame, int(f.group(1)))

    def close(self):
        self.p.terminate()
        try:
            self.p.wait(timeout=5)
        except subprocess.TimeoutExpired:
            self.p.kill()
        self.join(timeout=5)
        self.f.close()

    @property
    def behind(self):
        """Pace stalls seen, for a screenshot of the scene."""
        return len(self.seen_behind)


def cpu_state(adb):
    """The device modes that move its clocks, and the clocks they leave: read at each session's
    start, since someone can change a mode between two sessions."""
    return {
        "fan_mode": adb.sh("settings get system fan_mode", check=False).strip(),
        "performance_mode": adb.sh("settings get system performance_mode", check=False).strip(),
        "clocks": adb.sh("for p in /sys/devices/system/cpu/cpufreq/policy*; do echo $(basename $p) "
                         "$(cat $p/scaling_min_freq $p/scaling_max_freq $p/scaling_governor); done; "
                         "echo gpu $(cat %s/devfreq/min_freq %s/devfreq/max_freq)" % (KGSL, KGSL),
                         check=False).strip().splitlines(),
    }


def device_info(adb):
    model = adb.prop("ro.product.model")
    info = {
        "serial": adb.serial or adb.run("get-serialno").strip(),
        "model": model,
        "manufacturer": adb.prop("ro.product.manufacturer"),
        "android": adb.prop("ro.build.version.release"),
        "soc": adb.prop("ro.soc.model") or adb.prop("ro.board.platform"),
    }
    config = load_config()
    for key, value in config["devices"].items():
        if key != "about" and key.lower() in model.lower():
            info["device_name"] = value.get("name", model)
            info["device_thresholds"] = value.get("thresholds", {})
            info["device_env"] = value.get("env", [])
            info["device_care"] = value.get("care", {})
            break
    else:
        info["device_name"] = model
        info["device_thresholds"] = {}
        info["device_env"] = []
        info["device_care"] = {}
    return info


def device_slug(info):
    return re.sub(r"[^A-Za-z0-9]+", "-", info["device_name"]).strip("-").lower() or info["serial"]


STATE = ("global stay_on_while_plugged_in", "system screen_off_timeout")


def media_volume(adb):
    out = adb.sh("cmd media_session volume --stream 3 --get", check=False)
    m = re.search(r"volume is (\d+)", out)
    return int(m.group(1)) if m else None


def save_state(adb, path):
    """The settings the pass changes, as they were, once per device (a resumed pass keeps the first)."""
    if path.exists():
        return json.loads(path.read_text())
    state = {}
    for item in STATE:
        space, name = item.split()
        state[item] = adb.sh("settings get %s %s" % (space, name), check=False).strip()
    state["media_volume"] = media_volume(adb)
    state["volume_lowered"] = False
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(state, indent=1) + "\n")
    return state


def apply_test_state(adb, path, quiet=True):
    adb.sh("settings put global stay_on_while_plugged_in 7", check=False)  # AC, USB and wireless
    adb.sh("settings put system screen_off_timeout 1800000", check=False)
    state = json.loads(path.read_text())
    # Setting the volume also sets the stream's mute flag at 0, so leave a quiet device alone.
    if quiet and (state.get("media_volume") or 0) > 1 and not state.get("volume_lowered"):
        adb.sh("cmd media_session volume --stream 3 --set 1", check=False)
        state["volume_lowered"] = True
        path.write_text(json.dumps(state, indent=1) + "\n")


def restore_state(adb, path):
    """Puts the settings back; keeps the file (for `restore`) unless the device was there to take them."""
    if not path.exists():
        return False
    if not adb.wait(300):
        print("perfpass: the device is not on the link; its settings are NOT restored (run restore later)", flush=True)
        return False
    state = json.loads(path.read_text())
    for item in STATE:
        space, name = item.split()
        value = state.get(item)
        if value in (None, "", "null"):
            adb.sh("settings delete %s %s" % (space, name), check=False)
        else:
            adb.sh("settings put %s %s %s" % (space, name, value), check=False)
    if state.get("volume_lowered") and state.get("media_volume") is not None:
        adb.sh("cmd media_session volume --stream 3 --set %d" % state["media_volume"], check=False)
    now = {item: adb.sh("settings get %s %s" % tuple(item.split()), check=False).strip() for item in STATE}
    if any(now[item] != (state.get(item) or "null") for item in STATE):
        print("perfpass: settings did not all go back (%s, wanted %s); kept %s" % (now, state, path), flush=True)
        return False
    path.unlink()
    return True


def installed_apk_hash(adb):
    path = adb.sh("pm path " + PKG, check=False).strip().splitlines()
    base = next((p[8:] for p in path if p.startswith("package:") and p.endswith("base.apk")), None)
    if not base:
        return None
    out = adb.sh("sha256sum " + shlex.quote(base), check=False).split()
    return out[0] if out else None


# ---------------------------------------------------------------------------------------------
# Sessions

def load_config():
    return json.loads(CONFIG.read_text())


def expand(text):
    return text.replace("{repo}", str(ROOT)).replace("{play}", str(PLAY))


def pad_last_frame(path):
    last = 0
    for line in Path(path).read_text().splitlines():
        if line and not line.startswith("#"):
            try:
                last = int(line.split()[0])
            except ValueError:
                pass
    return last


def resolve(item, config):
    """A playlist item as sessions: each {name, frames, from, local files to push, args}."""
    out = []
    if "session" in item:
        sessions = {s["name"]: s for s in json.loads(SESSIONS.read_text())["sessions"]}
        s = sessions[item["session"]]
        if s.get("disc", "{us_disc}") != "{us_disc}" or any("{eu_disc}" in a or "{jp_disc}" in a for a in s.get("args", [])):
            raise SystemExit("%s needs another disc; the pass plays the US one" % s["name"])
        spec = {"name": s["name"] + ("-to%d" % item["to"] if "to" in item else ""), "frames": item.get("to", s["frames"]),
                "from": item.get("from"), "card": expand(s["card"]) if s.get("card") else None,
                "cheats": [expand(c) for c in s.get("cheat", [])], "press": None, "pad": None, "autopilot": None,
                "args": list(s.get("args", [])), "recorded_pos": None}
        if s.get("press"):
            spec["press"] = Path(expand(s["press"])).read_text().strip()
        if s.get("replay_pad"):
            spec["pad"] = expand(s["replay_pad"])
        if s.get("autopilot"):
            spec["autopilot"] = expand(s["autopilot"])
        out.append(spec)
        return out
    first, _, last = str(item["play"]).partition("-")
    for n in range(int(first), int(last or first) + 1):
        pad = PLAY / ("pad%d-r1.txt" % n)
        if not pad.exists():
            pad = PLAY / ("pad%d.txt" % n)
        if not pad.exists() or not (PLAY / ("card%d" % n)).is_dir():
            print("skip play %d: no %s or card%d in %s" % (n, pad.name, n, PLAY), flush=True)
            continue
        frames = pad_last_frame(pad)
        if frames == 0:
            continue
        args_file = PLAY / ("args%d.txt" % n)
        args = shlex.split(args_file.read_text()) if args_file.exists() else ["--easy-battles", "--no-encounters"]
        args = [a for a in config.get("play_args", []) if a not in args] + args
        cheat = PLAY / ("cheat%d.txt" % n)
        out.append({"name": "s%d" % n, "frames": item.get("to", frames + 300), "from": item.get("from"),
                    "card": str(PLAY / ("card%d" % n)), "cheats": [str(cheat)] if cheat.exists() else [],
                    "press": None, "pad": str(pad), "autopilot": None, "args": args,
                    "recorded_pos": str(PLAY / ("pos%d.txt" % n)) if (PLAY / ("pos%d.txt" % n)).exists() else None})
    return out


def with_link(adb, what, fn, tries=4):
    """Runs fn(), and when the link drops under it, waits for the device and runs it again:
    the setup between sessions meets the Odin 3 Portal's USB drops too (2026-12-18: its full
    pass found "no disc image" because the `ls` ran while the device was away)."""
    for attempt in range(tries):
        try:
            return fn()
        except (RuntimeError, subprocess.TimeoutExpired, OSError) as error:
            if attempt == tries - 1:
                raise
            print("perfpass: lost the device during %s (%s); waiting for it" % (what, str(error)[:120]), flush=True)
            if not adb.wait(600):
                raise SystemExit("perfpass: the device did not come back in 10 minutes")


def find_disc(adb):
    listing = adb.sh("ls %s" % shlex.quote(FILES)).splitlines()
    disc = next((n for n in listing if re.search(r"\.(rvz|iso|gcm|ciso|gcz|wbfs|nkit\.iso)$", n, re.I)), None)
    font = "font_western.bin" if "font_western.bin" in listing else None
    return (FILES + "/" + disc) if disc else None, (FILES + "/" + font) if font else None


def push_tree(adb, local, remote):
    """Copies a folder to the device. `adb push` of a folder makes its subfolders itself,
    which the Odin 2 Portal refuses under Android/data ("secure_mkdirs failed: Operation not
    permitted", 2026-12-17) while a shell's mkdir there works: so the shell makes every
    folder and adb pushes the files into them, one folder at a time."""
    local = Path(local)
    folders = [local] + sorted(d for d in local.rglob("*") if d.is_dir())
    adb.sh("mkdir -p " + " ".join(shlex.quote(remote + ("/" + d.relative_to(local).as_posix() if d != local else ""))
                                  for d in folders))
    for d in folders:
        files = sorted(str(f) for f in d.iterdir() if f.is_file())
        if files:
            where = remote + ("/" + d.relative_to(local).as_posix() if d != local else "")
            adb.run("push", *files, where, timeout=600)


def push_session(adb, spec, work):
    """Copies the session's card, pad, cheat file and autopilot to the device; returns their paths there."""
    remote = "%s/%s" % (REMOTE, spec["name"])
    adb.sh("rm -rf %s && mkdir -p %s" % (shlex.quote(remote), shlex.quote(remote)))
    paths = {"dir": remote}
    card = remote + "/card"
    if spec["card"]:
        push_tree(adb, spec["card"], card)
    else:
        adb.sh("mkdir -p %s" % shlex.quote(card + "/USA/Card A"))
    paths["card"] = card
    cheat = work / "cheat.txt"
    cheat.write_text("".join(Path(c).read_text() + "\n" for c in spec["cheats"]) + WATCHES)
    adb.run("push", str(cheat), remote + "/cheat.txt")
    paths["cheat"] = remote + "/cheat.txt"
    for key in ("pad", "autopilot"):
        if spec[key]:
            name = Path(spec[key]).name
            adb.run("push", spec[key], remote + "/" + name)
            paths[key] = remote + "/" + name
    # adb push keeps the Mac's 644, owned by shell: the game (in the folder's group) can read
    # a card file but not open it "r+b" as aurora does, so the card reads as missing and a
    # play session sits at the title (s21 and s22 of the first full pass, 2026-12-18).
    adb.sh("chmod -R ug+rwX %s" % shlex.quote(remote))
    return paths


def command_line(spec, paths, disc, font, config_args):
    args = ["--disc", disc] + (["--font", font] if font else []) + ["--fast"]
    args += ["--pace-from", str(spec["from"])] if spec.get("from") else ["--pace"]
    args += ["--card-dir", paths["card"], "--cheat", paths["cheat"],
             "--trace-frame-time", paths["dir"] + "/frametime.txt", "--trace-pos", paths["dir"] + "/pos.txt",
             "--frames", str(spec["frames"])]
    if spec["press"]:
        args += ["--press", spec["press"]]
    if spec.get("pad"):
        args += ["--replay-pad", paths["pad"]]
    if spec.get("autopilot"):
        args += ["--autopilot", paths["autopilot"]]
    return args + [expand(a) for a in spec["args"]] + list(config_args)


# ---------------------------------------------------------------------------------------------
# Sampling

def layer_name(line):
    """The name `--latency` takes. Android 15 lists `RequestedLayerState{<name> parentId=N
    [relativeParentId=N z=N]}`, and `--latency` answers that wrapper with zeros (Odin 3
    Portal, 2026-12-18): keep the name inside, `#id` and all."""
    m = re.match(r"RequestedLayerState\{(.*?)(?: parentId=.*)?\}?$", line.strip())
    return m.group(1).strip() if m else line.strip()


def find_layer(shell, listing=None):
    """The game's own surface in SurfaceFlinger's layer list: Android 13 calls it
    `SurfaceView[<pkg>/<activity>]@0(BLAST)#N`; later versions may drop the brackets' form
    or the BLAST tag, so this takes the best line naming the package and a SurfaceView.
    `listing`, when given, gets the package's lines for the meta (a pass that measured no
    presents says what the device listed)."""
    mine = [line.strip() for line in shell("dumpsys SurfaceFlinger --list").splitlines() if PKG + "/" in line]
    if listing is not None:
        listing[:] = mine[:20]
    mine = [layer_name(line) for line in mine]
    for want in (lambda l: l.startswith("SurfaceView[") and "BLAST" in l,
                 lambda l: "SurfaceView" in l and "BLAST" in l and "Background" not in l,
                 lambda l: "SurfaceView" in l and "Background" not in l and "Bounds" not in l):
        for line in mine:
            if want(line):
                return line
    return None


def thermal_zones(shell):
    """The zones worth reading, grouped gpu / cpu / skin, as {group: [paths]}."""
    groups = {"gpu": [], "cpu": [], "skin": []}
    for line in shell("for z in /sys/class/thermal/thermal_zone*; do echo $z $(cat $z/type); done").splitlines():
        parts = line.split(None, 1)
        if len(parts) != 2:
            continue
        zone, kind = parts[0], parts[1].lower()
        if "gpu" in kind:
            groups["gpu"].append(zone)
        elif "cpu" in kind and "cpuss" not in kind:
            groups["cpu"].append(zone)
        elif "skin" in kind or kind in ("sys-therm-0", "quiet-therm", "xo-therm", "battery"):
            groups["skin"].append(zone)
    return {k: v[:24] for k, v in groups.items()}


def read_numbers(shell, paths):
    if not paths:
        return []
    out = shell("cat " + " ".join(p + "/temp" for p in paths))
    nums = []
    for word in out.split():
        try:
            nums.append(int(word))
        except ValueError:
            pass
    return nums


def slow_sample(shell, pid, zones, policies):
    s = {"kind": "slow"}
    k = shell("cat %s/gpu_busy_percentage %s/gpuclk %s/max_gpuclk %s/temp %s/max_clock_mhz" % ((KGSL,) * 5)).replace("%", " ").split()
    try:
        s["gpu_busy"] = int(k[0]) / 100.0
        s["gpu_mhz"] = int(k[1]) / 1e6
        s["gpu_cap_mhz"] = int(k[2]) / 1e6
        s["gpu_c"] = int(k[3]) / 1000.0
        s["gpu_top_mhz"] = int(k[4]) if len(k) > 4 else None
    except (ValueError, IndexError):
        pass
    for group in ("cpu", "skin"):
        nums = [n for n in read_numbers(shell, zones.get(group)) if -40000 < n < 150000]
        if nums:
            s[group + "_c"] = max(nums) / 1000.0
    gpu_zone = [n for n in read_numbers(shell, zones.get("gpu")) if -40000 < n < 150000]
    if gpu_zone and "gpu_c" not in s:
        s["gpu_c"] = max(gpu_zone) / 1000.0
    freqs = shell("for p in %s; do echo $(cat $p/scaling_cur_freq) $(cat $p/scaling_max_freq) $(cat $p/cpuinfo_max_freq); done"
                  % " ".join(policies)).split("\n")
    cur, caps = [], []
    for line in freqs:
        parts = line.split()
        if len(parts) == 3:
            cur.append(int(parts[0]) // 1000)
            caps.append(int(parts[1]) // 1000)
    s["cpu_mhz"] = cur
    s["cpu_cap_mhz"] = caps
    b = shell("cat /sys/class/power_supply/battery/capacity /sys/class/power_supply/battery/temp "
              "/sys/class/power_supply/battery/current_now /sys/class/power_supply/battery/voltage_now").split()
    try:
        s["battery_pct"] = int(b[0])
        s["battery_c"] = int(b[1]) / 10.0
        s["power_w"] = round(abs(int(b[2]) * int(b[3])) / 1e12, 2)
    except (ValueError, IndexError):
        pass
    if pid:
        st = shell("grep -E 'VmRSS|VmHWM' /proc/%s/status" % pid).split()
        try:
            s["rss_mb"] = int(st[st.index("VmRSS:") + 1]) // 1024
            s["hwm_mb"] = int(st[st.index("VmHWM:") + 1]) // 1024
        except (ValueError, IndexError):
            pass
    return s


def thread_sample(shell, pid):
    out = shell("for t in /proc/%s/task/*; do echo $(cat $t/comm)'|'$(cat $t/stat); done" % pid)
    result = {}
    for line in out.splitlines():
        if "|" not in line:
            continue
        comm, stat = line.split("|", 1)
        fields = stat.rsplit(")", 1)[-1].split()
        if len(fields) < 13 or not stat.split():
            continue
        result[stat.split()[0]] = (comm.strip(), int(fields[11]) + int(fields[12]))
    return result


class Presents(threading.Thread):
    """Reads the game layer's present times every 0.4 s on a shell of its own, so the slower
    samples never make it miss any (SurfaceFlinger keeps 128: a second at 120)."""

    def __init__(self, shell, keep):
        super().__init__(daemon=True)
        self.shell, self.keep = shell, keep
        self.vsync = None
        self.layer = None
        self.listing = []
        self.count = 0
        self.done = threading.Event()

    def run(self):
        seen = set()
        while not self.done.is_set():
            began = time.time()
            try:
                if self.layer is None:
                    self.layer = find_layer(self.shell, self.listing)
                else:
                    v, times, rows = latency(self.shell, self.layer, rows=True)
                    self.vsync = self.vsync or v
                    fresh = [x for x in times if x not in seen]
                    seen.update(fresh)
                    self.count += len(fresh)
                    if fresh:
                        # Each picture's row too: the time it was queued (desired present), shown
                        # and ready (its GPU fence), for the phase of each on the refresh grid.
                        fresh_set = set(fresh)
                        self.keep({"kind": "presents", "t": began, "vsync_ns": v, "ns": fresh,
                                   "rows": [r for r in rows if r[1] in fresh_set]})
                    if len(seen) > 4096:
                        seen = set(sorted(seen)[-1024:])
            except RuntimeError:
                return
            self.done.wait(max(0.0, 0.4 - (time.time() - began)))

    def stop(self):
        self.done.set()
        if self.is_alive():
            self.join(timeout=10)


def latency(shell, layer, rows=False):
    """The layer's refresh period and the present times SurfaceFlinger keeps; with rows, also
    each picture's [desired present (its queue time), actual present, frame ready]."""
    out = shell("dumpsys SurfaceFlinger --latency " + shlex.quote(layer))
    full = []
    vsync, times = _latency_parse(out, full)
    return (vsync, times, full) if rows else (vsync, times)


def _latency_parse(out, full):
    rows = out.splitlines()
    vsync = None
    times = []
    if rows:
        try:
            vsync = int(rows[0].strip())
        except ValueError:
            pass
    for line in rows[1:]:
        parts = line.split()
        if len(parts) == 3:
            try:
                v = int(parts[1])
            except ValueError:
                continue
            if 0 < v < 9e18:
                times.append(v)
                try:
                    full.append([int(parts[0]), v, int(parts[2])])
                except ValueError:
                    pass
    return vsync, times


# ---------------------------------------------------------------------------------------------
# Running a session

def run_session(adb, info, spec, config_name, config, out, label, care, env_extra=()):
    folder = out / spec["name"] / config_name
    if folder.exists():
        shutil.rmtree(folder)
    folder.mkdir(parents=True)
    work = folder / "work"
    work.mkdir()
    disc, font = with_link(adb, "the disc check", lambda: find_disc(adb))
    if not disc:
        raise SystemExit("no disc image in %s on the device" % FILES)
    paths = with_link(adb, "the session's push", lambda: push_session(adb, spec, work))
    cfg = config["configs"][config_name]
    args = command_line(spec, paths, disc, font, cfg["args"])
    env = list(config["env"]) + list(info.get("device_env", [])) + list(env_extra)
    timeout = (spec["frames"] - (spec.get("from") or 0)) / 29.97 * 1.6 + (spec.get("from") or 0) / 60.0 + 300

    meta = dict(info, **with_link(adb, "the clocks check", lambda: cpu_state(adb)),
                label=label, session=spec["name"], config=config_name, frames=spec["frames"],
                paced_from=spec.get("from") or 0,
                started=time.strftime("%Y-%m-%d %H:%M:%S"), args=args, env=env,
                recorded_pos=spec.get("recorded_pos"),
                apk_sha256=with_link(adb, "the install check", lambda: installed_apk_hash(adb)))
    adb.sh("input keyevent KEYCODE_WAKEUP", check=False)
    adb.sh("am force-stop " + PKG, check=False)
    time.sleep(1)
    with_link(adb, "clearing the log", lambda: adb.run("logcat", "-c"))
    samples = open(folder / "samples.jsonl", "w")
    lock = threading.Lock()

    def keep(sample):
        with lock:
            samples.write(json.dumps(sample) + "\n")
            samples.flush()

    # The link to the device: the log stream, two shells and the present reader. A USB drop
    # (the Odin 3 Portal drops for 2 to 20 s a few minutes into a run, 2026-12-17) breaks all
    # of them while the game plays on, so they are reopened together when the device is back.
    link = {}

    def connect():
        link["log"] = Logcat(adb, folder / "logcat.txt", before=link.get("log"))
        link["log"].start()
        link["fast"], link["slow"] = Shell(adb), Shell(adb)
        link["presents"] = Presents(link["fast"], keep)

    def disconnect():
        link["presents"].stop()
        if link["presents"].layer:
            layers.add(link["presents"].layer)
        listing[:] = link["presents"].listing or listing
        counted[0] += link["presents"].count
        vsyncs.append(link["presents"].vsync)
        link["fast"].close()
        link["slow"].close()
        link["log"].close()

    layers, listing, counted, vsyncs = set(), [], [0], []
    with_link(adb, "opening the link", connect)
    start = ["am", "start", "-n", ACTIVITY, "--esa", "args", ",".join(a.replace(",", "\\,") for a in args),
             "--esa", "env", ",".join(e.replace(",", "\\,") for e in env)]
    with_link(adb, "starting the game", lambda: adb.sh(" ".join(shlex.quote(s) for s in start)))
    t_start = time.time()
    status_path = out.parent / ("status-%s.json" % re.sub(r"[^A-Za-z0-9]+", "-", info["serial"]))
    outcome = "timed out"
    pid = None
    def first_reads():
        slow = link["slow"]
        return [clock_uptime(slow, "clock0")], thermal_zones(slow), slow("ls -d /sys/devices/system/cpu/cpufreq/policy*").split()

    def relink():
        disconnect()
        connect()

    try:
        clock, zones, policies = first_reads()
    except (RuntimeError, subprocess.TimeoutExpired, OSError):
        adb.wait(600)
        clock, zones, policies = with_link(adb, "the first samples", lambda: (relink(), first_reads())[1])
    frametime = paths["dir"] + "/frametime.txt"
    frame = 0  # the newest frame the device's frame-time file or log has named
    drops = []
    next_status = 0.0
    next_slow = next_threads = next_thermal = 0.0
    next_shot = time.time() + 30
    shot_behind = 0
    last_shot = 0.0
    mark_n = 0
    misses = 0
    connected = True
    try:
        while time.time() - t_start < timeout:
            now = time.time()
            log, slow, presents = link["log"], link["slow"], link["presents"]
            try:
                if pid is None:
                    found = slow("pidof " + PKG).split()
                    pid = found[0] if found else None
                else:
                    reply = slow("[ -d /proc/%s ] && echo up" % pid)
                    if "up" in reply.split():
                        misses = 0
                    else:
                        # Two misses in a row, half a second apart, before calling it a crash: one stray
                        # reply must not stop a healthy game.
                        misses += 1
                        meta.setdefault("liveness_misses", []).append({"t": round(now - t_start, 1), "reply": reply[-200:]})
                        if misses >= 2:
                            outcome = "finished" if log.stopped else "crashed"
                            break
                if log.stopped:
                    outcome = "finished"
                    break
                if pid and presents.ident is None:
                    presents.start()
                if now >= next_slow:
                    next_slow = now + 2
                    mark_n += 1
                    slow("log -p e -t perfpass 'mark %d'" % mark_n)
                    sample = slow_sample(slow, pid, zones, policies)
                    sample.update(t=now, mark=mark_n)
                    keep(sample)
                if pid and now >= next_threads:
                    next_threads = now + 6
                    keep({"kind": "threads", "t": now, "threads": thread_sample(slow, pid)})
                if now >= next_thermal:
                    next_thermal = now + 10
                    m = re.search(r"Thermal Status:\s*(\d+)", slow("dumpsys thermalservice | grep -m1 'Thermal Status'"))
                    if m:
                        keep({"kind": "thermal", "t": now, "status": int(m.group(1))})
                stalled = log.behind > shot_behind and now - last_shot > 20
                if care.get("shot_every_s") and pid and (now >= next_shot or stalled) and log.first:
                    next_shot = now + care["shot_every_s"]
                    shot_behind = log.behind
                    last_shot = now
                    mark_n += 1
                    slow("log -p e -t perfpass 'mark %d'" % mark_n)
                    name = "shot-%05d.jpg" % int(now - t_start)
                    if screenshot(adb, folder / name):
                        keep({"kind": "shot", "t": now, "mark": mark_n, "file": name})
                if now >= next_status:
                    next_status = now + 10
                    tail = slow("tail -n 1 %s" % shlex.quote(frametime)).split()
                    if tail and tail[0].isdigit():
                        frame = max(frame, int(tail[0]))
                    frame = max(frame, log.last_frame)
                    write_status(status_path, label, info, spec, config_name, frame, t_start)
                    if pid:
                        top = slow("dumpsys activity activities | grep -m1 -E 'topResumedActivity|mResumedActivity'")
                        if top.strip() and PKG + "/" not in top:
                            keep({"kind": "away", "t": now, "frame": frame, "top": top.strip()[:200]})
            except (RuntimeError, subprocess.TimeoutExpired, OSError) as error:
                # The USB link dropped: wait for the device, reopen the link and carry on
                # measuring, since the game plays on through a drop.
                lost = time.time()
                drops.append({"t_s": round(lost - t_start, 1), "frame": frame, "error": str(error)[:200]})
                print("perfpass: lost the device at about frame %d (%s); waiting for it" % (frame, str(error)[:120]),
                      flush=True)
                disconnect()
                connected = False
                # The Odin 3 can drop again seconds after it is back (probe3, 2026-12-18: 2 s down,
                # 7 s up, 3 s down), so reconnecting retries as long as the device keeps returning.
                while len(drops) <= 200 and adb.wait(600):
                    try:
                        connect()
                        connected = True
                        zones = thermal_zones(link["slow"])
                        break
                    except (RuntimeError, subprocess.TimeoutExpired, OSError) as again:
                        drops.append({"t_s": round(time.time() - t_start, 1), "frame": frame,
                                      "error": "while reconnecting: %s" % str(again)[:180]})
                        print("perfpass: lost it again while reconnecting (%s)" % str(again)[:120], flush=True)
                        if connected:
                            disconnect()
                            connected = False
                if not connected:
                    outcome = "link lost"
                    break
                drops[-1]["down_s"] = round(time.time() - lost, 1)
                print("perfpass: the device is back after %.0f s" % (time.time() - lost), flush=True)
                continue
            time.sleep(max(0.0, 0.5 - (time.time() - now)))
        if connected:
            try:
                clock.append(clock_uptime(link["slow"], "clock1"))
            except (RuntimeError, subprocess.TimeoutExpired, OSError):
                pass
    finally:
        if connected:
            disconnect()
        log = link["log"]
        if outcome == "link lost" and adb.present():
            rest = adb.run("logcat", "-d", "-v", "monotonic", check=False, timeout=60)
            with open(folder / "logcat-after-drop.txt", "w") as f:
                f.write("".join(line + "\n" for line in rest.splitlines() if KEEP.search(line)))
            if STOPPED.search(rest):
                outcome = "finished"
                meta["link_lost_after_the_end"] = True
        if outcome == "link lost":
            adb.wait(600)  # stop the game it left playing, once the device is back
        adb.sh("am force-stop " + PKG, check=False)
        time.sleep(1)
        for name in ("frametime.txt", "pos.txt"):
            adb.run("pull", paths["dir"] + "/" + name, str(folder / name), check=False)
        samples.close()
    if (folder / "frametime.txt").exists():
        frame = max([frame] + list(parse_frame_times((folder / "frametime.txt").read_text())))
    frame = max(frame, log.last_frame)
    if drops:
        meta["link_drops"] = drops
    meta["present_layers"] = sorted(layers)
    meta["presents_counted"] = counted[0]
    if not counted[0]:
        meta["present_layer_listing"] = listing
    if log.fatal and outcome not in ("finished", "link lost"):
        outcome = "crashed"
    offsets = [u - log.marks[name] for name, u in clock if u is not None and name in log.marks]
    offset = statistics.median(offsets) if offsets else 0.0
    # Within the measuring noise (dumpsys takes a moment), the log and SurfaceFlinger share a clock.
    meta["present_clock_minus_log_s"] = round(offset, 3) if abs(offset) > 0.5 else 0.0
    meta.update(outcome=outcome, frames_ran=frame if outcome != "finished" else spec["frames"],
                seconds=round(time.time() - t_start, 1), vsync_ns=next((v for v in vsyncs if v), None))
    # Put device-time marks on the samples: each "mark N" log line says when, in the log's clock, sample N was taken.
    fix_sample_times(folder / "samples.jsonl", log.marks)
    (folder / "meta.json").write_text(json.dumps(meta, indent=1) + "\n")
    shutil.rmtree(work, ignore_errors=True)
    adb.sh("rm -rf %s" % shlex.quote(paths["dir"]), check=False)
    return folder


def clock_uptime(shell, name):
    """Marks the log, then reads Android's uptime (CLOCK_MONOTONIC, SurfaceFlinger's clock)
    right after: (name, seconds), for putting the presented pictures on the log's clock."""
    shell("log -p e -t perfpass 'mark %s'" % name)
    m = re.search(r"Uptime: (\d+)", shell("dumpsys gfxinfo | head -5"))
    return name, (int(m.group(1)) / 1000.0 if m else None)


def fix_sample_times(path, marks):
    """Gives each sample a device monotonic time: from its mark where it has one, else from the
    host clock through the offset the marks give."""
    rows = [json.loads(l) for l in path.read_text().splitlines() if l.strip()]
    offsets = [marks[str(r["mark"])] - r["t"] for r in rows if r.get("mark") and str(r["mark"]) in marks]
    offset = statistics.median(offsets) if offsets else None
    for r in rows:
        if r.get("mark") and str(r["mark"]) in marks:
            r["mono"] = marks[str(r["mark"])]
        elif offset is not None:
            r["mono"] = r["t"] + offset
    path.write_text("".join(json.dumps(r) + "\n" for r in rows))


def screenshot(adb, path):
    try:
        data = subprocess.run(adb.cmd("exec-out", "screencap", "-p"), capture_output=True, timeout=30).stdout
    except subprocess.TimeoutExpired:
        return False
    if not data.startswith(b"\x89PNG"):
        return False
    try:
        from PIL import Image
        import io
        image = Image.open(io.BytesIO(data)).convert("RGB")
        image.thumbnail((640, 640))
        image.save(path, quality=80)
    except ImportError:
        path.with_suffix(".png").write_bytes(data)
    return True


def write_status(path, label, info, spec, config_name, frame, t_start):
    path.parent.mkdir(parents=True, exist_ok=True)
    status = json.loads(path.read_text()) if path.exists() else {}
    status[info["serial"]] = {"label": label, "device": info["device_name"], "session": spec["name"],
                              "config": config_name, "frame": frame, "of": spec["frames"],
                              "minutes": round((time.time() - t_start) / 60, 1),
                              "updated": time.strftime("%Y-%m-%d %H:%M:%S")}
    tmp = path.with_suffix(".tmp")
    tmp.write_text(json.dumps(status, indent=1) + "\n")
    tmp.replace(path)


def warm_up(adb, config, info, log_dir):
    """Plays the title once so the starter shader cache is compiled into the device's own
    before anything is measured: after an install it takes about a minute (the footer's
    "Compiling shaders"), and a first session would measure that. Waits for the log's
    "shader pipelines compiled" line, at most four minutes."""
    disc, font = find_disc(adb)
    if not disc:
        raise SystemExit("no disc image in %s on the device" % FILES)
    args = ["--disc", disc] + (["--font", font] if font else []) + ["--fast", "--pace", "--mute", "--frames", "7200"]
    args += config["configs"]["fps60"]["args"]
    adb.sh("input keyevent KEYCODE_WAKEUP", check=False)
    adb.sh("am force-stop " + PKG, check=False)
    adb.run("logcat", "-c", check=False)
    log = Logcat(adb, log_dir / "warm-up-logcat.txt")
    log.start()
    start = ["am", "start", "-n", ACTIVITY, "--esa", "args", ",".join(a.replace(",", "\\,") for a in args)]
    if info.get("device_env"):
        start += ["--esa", "env", ",".join(info["device_env"])]
    adb.sh(" ".join(shlex.quote(x) for x in start))
    end = time.time() + 240
    compiled = None
    while time.time() < end and compiled is None:
        time.sleep(2)
        text = (log_dir / "warm-up-logcat.txt").read_text(errors="replace")
        m = COMPILED.search(text)
        if m:
            compiled = (int(m.group(1)), float(m.group(2)))
    adb.sh("am force-stop " + PKG, check=False)
    log.close()
    print("warm-up: %s" % ("%d pipelines in %.1f s" % compiled if compiled else "no compile line in 4 minutes"),
          flush=True)
    time.sleep(3)


def wait_for_device_care(adb, care):
    """Never start a session on a low battery or a hot GPU."""
    def battery():
        try:
            return int(adb.sh("cat /sys/class/power_supply/battery/capacity", check=False).strip())
        except ValueError:
            return 100
    if battery() < care["min_battery"]:
        print("battery %d%%: waiting for %d%%" % (battery(), care["resume_battery"]), flush=True)
        while battery() < care["resume_battery"]:
            time.sleep(60)
    end = time.time() + care["cooldown_max_s"]
    while time.time() < end:
        try:
            temp = int(adb.sh("cat %s/temp" % KGSL, check=False).strip()) / 1000.0
        except ValueError:
            return
        if temp <= care["cooldown_c"]:
            return
        time.sleep(15)


def git_label():
    try:
        commit = subprocess.run(["git", "-C", str(ROOT), "rev-parse", "--short", "HEAD"], capture_output=True,
                                text=True).stdout.strip()
        return commit or "unknown"
    except OSError:
        return "unknown"


def limits_for(config, info):
    limits = dict(config["thresholds"])
    limits.update(info.get("device_thresholds", {}))
    return limits


def cmd_run(args):
    config = load_config()
    adb = Adb(args.device)
    info = device_info(adb)
    label = args.label or git_label()
    out = OUT / label / device_slug(info)
    out.mkdir(parents=True, exist_ok=True)
    state_path = out / "device-state.json"
    save_state(adb, state_path)
    apply_test_state(adb, state_path, quiet=not args.loud)
    warm_up(adb, config, info, log_dir=out)
    playlist = config["playlists"][args.playlist]["items"]
    specs = [s for item in playlist for s in resolve(item, config)]
    if args.only:
        wanted = set(args.only.split(","))
        specs = [s for s in specs if s["name"] in wanted]
    if args.to:
        for spec in specs:
            spec["frames"] = args.to
            spec["name"] = re.sub(r"-to\d+$", "", spec["name"]) + "-to%d" % args.to
    limits = limits_for(config, info)
    care = dict(config["device_care"], **info.get("device_care", {}))
    if args.shots is not None:
        care["shot_every_s"] = args.shots
    configs = args.config.split(",")
    print("perfpass: %s (%s), %d sessions x %s, into %s" % (info["device_name"], info["serial"], len(specs),
                                                            ",".join(configs), out), flush=True)
    try:
        for spec in specs:
            for config_name in configs:
                folder = out / spec["name"] / config_name
                if (folder / "result.json").exists() and not args.fresh:
                    done = json.loads((folder / "result.json").read_text())
                    why = play_again(done)
                    if not why:
                        continue
                    print("again %s %s: %s" % (spec["name"], config_name, why), flush=True)
                adb.wait(600)
                wait_for_device_care(adb, care)
                print("start %s %s: %d frames" % (spec["name"], config_name, spec["frames"]), flush=True)
                folder = run_session(adb, info, spec, config_name, config, out, label, care, env_extra=args.env or [])
                result = analyse(folder, spec["name"], config_name, limits, config["configs"][config_name]["fps"])
                print("done %s %s: %s, %d findings" % (spec["name"], config_name, result["verdict"],
                                                        len(result["findings"])), flush=True)
    finally:
        if adb.wait(600):
            adb.sh("am force-stop " + PKG, check=False)
        restore_state(adb, state_path)
        print("perfpass: device settings restored", flush=True)
    write_run_report(out)
    print("perfpass: %s" % (out / "report.md"), flush=True)


# ---------------------------------------------------------------------------------------------
# Reports

def play_again(result):
    """Why a session with a result is played again on resume, or None: the link was lost,
    or the pass itself kept the game from playing (its card unreadable, the replay never
    leaving the title)."""
    if result.get("meta", {}).get("outcome") == "link lost":
        return "the link was lost at frame %s" % result.get("frames", {}).get("ran")
    kinds = {f["kind"] for f in result.get("findings", [])}
    for kind in ("memory card", "never played", "interrupted"):
        if kind in kinds:
            return "its result has a %s finding" % kind
    return None


def results_under(folder):
    return sorted(Path(folder).glob("**/result.json"))


def write_run_report(folder):
    folder = Path(folder)
    rows = [json.loads(p.read_text()) for p in results_under(folder)]
    lines = ["# Android test pass: %s" % folder.relative_to(OUT) if folder.is_relative_to(OUT) else folder.name, ""]
    if not rows:
        lines.append("No sessions have finished yet.")
    else:
        counts = {v: sum(1 for r in rows if r["verdict"] == v) for v in ("fail", "warn", "pass")}
        lines.append("%d sessions: %d fail, %d warn, %d pass." % (len(rows), counts["fail"], counts["warn"], counts["pass"]))
        lines.append("")
        lines.append("| Session | Config | Verdict | Pictures/s | Judder | Worst stall ms | GPU C max | Memory MB | Findings |")
        lines.append("|---|---|---|---:|---:|---:|---:|---:|---|")
        for r in rows:
            p = r["presented"]
            worst = r["stalls"][0][1] if r["stalls"] else 0
            kinds = sorted({f["kind"] for f in r["findings"] if f["severity"] == "fail"}) or \
                sorted({f["kind"] for f in r["findings"]})
            lines.append("| %s | %s | %s | %s | %s | %s | %s | %s | %s |" % (
                r["session"], r["config"], r["verdict"], p.get("fps", ""),
                "%.2f%%" % (100 * p["judder_share"]) if p.get("judder_share") is not None else "",
                worst, r["device"].get("gpu_c", {}).get("max", ""), r["device"].get("rss_mb", {}).get("max", ""),
                ", ".join(kinds)))
        lines.append("")
        lines.append("## Every fail")
        lines.append("")
        for r in rows:
            for f in r["findings"]:
                if f["severity"] == "fail":
                    lines.append("- %s %s, frame %s, %s: %s: %s" % (r["session"], r["config"], f.get("frame"),
                                                                f.get("scene", "?"), f["kind"], f["what"]))
    (folder / "report.md").write_text("\n".join(lines) + "\n")
    return folder / "report.md"


def cmd_report(args):
    folder = Path(args.folder)
    config = load_config()
    if args.reanalyse:
        for meta_path in sorted(folder.glob("**/meta.json")):
            meta = json.loads(meta_path.read_text())
            limits = dict(config["thresholds"])
            limits.update(meta.get("device_thresholds", {}))
            analyse(meta_path.parent, meta["session"], meta["config"], limits, config["configs"][meta["config"]]["fps"])
    for device in sorted({p.parent.parent.parent for p in results_under(folder)}):
        print(write_run_report(device))


COMPARED = (("presented.judder_share", 0.01, "judder share"), ("presented.interval_ms.p99", 4.0, "p99 interval ms"),
            ("device.gpu_busy.mean", 0.08, "GPU busy"), ("device.gpu_c.max", 4.0, "GPU C max"),
            ("device.rss_mb.max", 100, "memory MB"), ("fps_stats.work_ms_avg", 2.0, "tick work ms"))


def dig(d, path):
    for key in path.split("."):
        if not isinstance(d, dict) or key not in d:
            return None
        d = d[key]
    return d


def cmd_compare(args):
    old = {(r["session"], r["config"]): r for r in (json.loads(p.read_text()) for p in results_under(args.old))}
    new = {(r["session"], r["config"]): r for r in (json.loads(p.read_text()) for p in results_under(args.new))}
    worse = 0
    for key in sorted(set(old) & set(new)):
        a, b = old[key], new[key]
        notes = []
        for path, margin, name in COMPARED:
            x, y = dig(a, path), dig(b, path)
            if x is not None and y is not None and y - x > margin:
                notes.append("%s %s -> %s" % (name, x, y))
        sa = max([s[1] for s in a["stalls"]] or [0])
        sb = max([s[1] for s in b["stalls"]] or [0])
        if sb - sa > 50:
            notes.append("worst stall %s -> %s ms" % (sa, sb))
        fa = {(f["kind"], f.get("scene")) for f in a["findings"] if f["severity"] == "fail"}
        for f in b["findings"]:
            if f["severity"] == "fail" and (f["kind"], f.get("scene")) not in fa:
                notes.append("new fail: %s at frame %s (%s): %s" % (f["kind"], f.get("frame"), f.get("scene"), f["what"]))
        if notes:
            worse += 1
            print("%s %s: %s -> %s" % (key[0], key[1], a["verdict"], b["verdict"]))
            for n in notes:
                print("  " + n)
    only = set(new) - set(old)
    if only:
        print("only in the new run: " + ", ".join("%s %s" % k for k in sorted(only)))
    print("%d of %d sessions worse" % (worse, len(set(old) & set(new))))
    return 1 if worse else 0


def cmd_status(args):
    paths = sorted((OUT / args.label).glob("status-*.json")) if args.label else sorted(OUT.glob("*/status-*.json"))
    for path in paths:
        if path.exists():
            print(path.parent.name)
            for serial, s in json.loads(path.read_text()).items():
                print("  %s %s: %s %s frame %s of %s, %s min, updated %s" % (
                    s["device"], serial, s["session"], s["config"], s["frame"], s["of"], s["minutes"], s["updated"]))


def cmd_devices(args):
    out = subprocess.run([ADB, "devices"], capture_output=True, text=True).stdout
    for line in out.splitlines()[1:]:
        parts = line.split()
        if len(parts) == 2 and parts[1] == "device":
            info = device_info(Adb(parts[0]))
            print("%s  %s (%s, Android %s, %s)" % (parts[0], info["device_name"], info["model"], info["android"],
                                                    info["soc"]))


def cmd_install(args):
    """Builds this checkout's APK as the pass's own package and installs it beside the
    player's (tools/android/perf_apk.sh, which also copies the disc and font across)."""
    suffix = PKG.rsplit(".perf", 1)[-1] if ".perf" in PKG else None
    if not suffix:
        raise SystemExit("install builds a perf<suffix> package; --package %s is not one" % PKG)
    env = dict(os.environ, **({"ANDROID_SERIAL": args.device} if args.device else {}))
    if subprocess.call(["zsh", str(ROOT / "tools/android/perf_apk.sh"), str(ROOT), suffix], env=env) != 0:
        raise SystemExit("perf_apk.sh failed")
    print("installed %s on %s (apk %s)" % (PKG, device_info(Adb(args.device))["device_name"],
                                           (installed_apk_hash(Adb(args.device)) or "?")[:12]))


def cmd_restore(args):
    adb = Adb(args.device)
    info = device_info(adb)
    done = False
    for path in OUT.glob("*/%s/device-state.json" % device_slug(info)):
        done |= restore_state(adb, path)
    print("restored" if done else "nothing to restore")


def stop_cleanly(signum, frame):
    raise KeyboardInterrupt("signal %d" % signum)


def main():
    # A pass started with `&` from a script has SIGINT ignored, and SIGTERM would skip the
    # settings' restore (2026-12-18): both stop it through its finally blocks.
    signal.signal(signal.SIGINT, stop_cleanly)
    signal.signal(signal.SIGTERM, stop_cleanly)
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--package", default="pass",
                    help="the app to play: a perf_apk.sh suffix (default pass: %s.perfpass) or a whole package name"
                    % BASE_PKG)
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("devices")
    i = sub.add_parser("install")
    i.add_argument("--device")
    r = sub.add_parser("run")
    r.add_argument("--device", help="adb serial (perfpass.py devices lists them)")
    r.add_argument("--playlist", default="quick", choices=sorted(load_config()["playlists"]))
    r.add_argument("--config", default="fps60", help="one or more of perfpass.json's configs, comma-separated")
    r.add_argument("--only", help="session names, comma-separated (opening-to9000, s35, ...)")
    r.add_argument("--label", help="the run's folder under build/android-perf (default: the checkout's commit)")
    r.add_argument("--to", type=int, help="stop every session at this frame")
    r.add_argument("--fresh", action="store_true", help="run sessions that already have a result again")
    r.add_argument("--loud", action="store_true", help="leave the media volume alone")
    r.add_argument("--env", action="append", help="KEY=VALUE for the game (repeat)")
    r.add_argument("--shots", type=int, help="seconds between screenshots, 0 for none (also none after a stall); "
                                              "default perfpass.json's device_care.shot_every_s")
    s = sub.add_parser("status")
    s.add_argument("label", nargs="?")
    p = sub.add_parser("report")
    p.add_argument("folder")
    p.add_argument("--reanalyse", action="store_true", help="read the raw files again (after a threshold change)")
    c = sub.add_parser("compare")
    c.add_argument("old")
    c.add_argument("new")
    x = sub.add_parser("restore")
    x.add_argument("--device")
    args = ap.parse_args()
    set_package(args.package)
    result = {"devices": cmd_devices, "install": cmd_install, "run": cmd_run, "status": cmd_status,
              "report": cmd_report, "compare": cmd_compare, "restore": cmd_restore}[args.cmd](args)
    sys.exit(result or 0)


if __name__ == "__main__":
    main()
