#!/usr/bin/env python3
"""The replay suite: recorded sessions replayed on a build, compared between builds.

    regress.py list
        The sessions (tools/regress/sessions.json) and whether their files are here.
    regress.py record [--build PRESET|BINARY] [--label LABEL] [--only NAME,...]
                      [--jobs N] [--keep-captures] [--extra-args="ARGS"]
                      [--coverage] [--trace-fn NAMES] [--knock-out NAMES]
        Replays each session through tools/run/run.py under --fast --mute, each from
        its own copy of its memory card, and stores under build/regress/<label>/<name>/
        the --trace-rng file, the --trace-gx file (per frame, a hash of what the game
        handed the renderer and of what the renderer handed the GPU), the captures'
        pixel hashes, the card's files' hashes afterwards, the battles met and the log. The label defaults to the checkout's
        short commit (with -dirty when it has changes). --extra-args adds flags to
        every session (a looks-only option, for one). On a function trace build
        (-DSKIES_FUNCTION_TRACE=ON, docs/coverage.md), --coverage keeps each session's
        coverage.txt (what ran, when, how often, called by what), --trace-fn its
        trace-fn.txt, and --knock-out skips functions.
    regress.py record --fps RATE | --fps-lead RATE [the options above]
        High frame rate: replays the sessions that have an `fps` block, with the option on
        and every picture made (SKIES_FPS=fixed=1), from the block's `from` tick to its
        `frames`. Besides everything above it keeps the hashes of the in-between pictures
        in the block's capture windows, and fails the record on one build when a tick's
        work for its pictures goes over the time budget, when the last picture of a tick is
        not the tick itself, or when the pictures stop moving between the ticks (they
        repeat one tick) or stray outside them past the block's limits. The label gets
        -fps<RATE> (or -lead<RATE>).
    regress.py --sessions FILE list|record ...
        Another list of sessions in sessions.json's form: the map tour's
        (tools/bot/maptour.py writes one from the play folder's cards).
    regress.py record --small-captures WIDTH [...]
        Also keeps each capture as a JPEG WIDTH pixels wide under small/, for contact
        sheets, when the PNGs are deleted.
    regress.py compare [--exact | --state-only] [--ignore-gx] LABEL_A LABEL_B
        Fails unless every session ran in both, every RNG trace is byte-identical,
        every GX trace identical (when both records have one), every capture
        pixel-identical (or, without --exact, within GPU rounding noise: no 16x16
        cell's mean moved half a level) and every card file the same, naming the first
        frame that differs. --state-only compares the RNG traces and card files only
        and lists the captures that differ; --ignore-gx leaves out the GX traces (for a
        change that is meant to draw differently). Two high frame rate records compare
        their pictures too, and the time their ticks' pictures took is shown; a high
        frame rate record and a plain one compare (with --state-only) the game's state
        over the frames both ran.

A restructuring commit that should change nothing (decision 0021) records the suite on
its build and on main's and compares the two. The development notes have the details.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
SESSIONS = REPO / "tools/regress/sessions.json"
OUT = REPO / "build/regress"
PLAY = Path(os.environ.get("SKIES_PLAY", Path.home() / "projects/skies-play"))
DISC = Path(os.environ.get("SKIES_DISC", Path.home() / "projects/skiesrebuilt-direct/Skies of Arcadia Legends (USA).rvz"))
FONT = Path(os.environ.get("SKIES_FONT", Path.home() / "projects/skies-eternal/font_western.bin"))
# The other discs, for the sessions that play another language or region (the development notes,
# "Other languages and discs"): a session names them as {eu_disc} and {jp_disc}.
EU_DISC = Path(os.environ.get("SKIES_EU_DISC", Path.home() / "projects/skies-eternal/Skies of Arcadia - Legends (Europe) (En,Fr,De,Es).rvz"))
JP_DISC = Path(os.environ.get("SKIES_JP_DISC", Path.home() / "projects/skies-eternal/Eternal Arcadia Legends.iso"))

# Logged by the cheat engine, never written: they name what each session met.
WATCHES = """
0+ 32 0x803475CC ?    # regress: main mode (6 field, 7 battle)
0+ 32 0x80311AC4 ?    # regress: route (0x63 world map, 500 and up a ship battle)
"""
WATCH = re.compile(r"frame (\d+): watch 32-bit 0x(803475CC|80311AC4) = 0x([0-9A-Fa-f]+)")
# frame_<tick>.png, and under --fps frame_<tick>_<k>.png: the tick's k-th picture.
CAPTURE = re.compile(r"frame_(\d+)(?:_(\d+))?\.png$")
# Photo mode's scripted shots (--photo-script, docs/photo-mode.md): photo_<frame>_<k>.png, keyed
# "<frame>_photo<k>".
PHOTO = re.compile(r"photo_(\d+)_(\d+)\.png$")


def capture_order(key: str) -> tuple:
    """Captures are keyed "<tick>", "<tick>_<k>" or "<tick>_photo<k>"; this sorts them by tick,
    then picture, then photo shot."""
    tick, _, picture = key.partition("_")
    if picture.startswith("photo"):
        return int(tick), 1000 + int(picture[5:])
    return int(tick), int(picture) if picture else 0


def expand_text(text: str) -> str:
    return (text.replace("{repo}", str(REPO)).replace("{play}", str(PLAY)).replace("{us_disc}", str(DISC))
            .replace("{eu_disc}", str(EU_DISC)).replace("{jp_disc}", str(JP_DISC)))


def expand(text: str) -> Path:
    return Path(expand_text(text)).expanduser()


def disc_of(session: dict) -> Path:
    """The disc the session runs from: `disc` ({us_disc} by default, {eu_disc} for the
    European disc alone)."""
    return expand(session.get("disc", "{us_disc}"))


def load_sessions() -> list[dict]:
    return json.loads(SESSIONS.read_text())["sessions"]


def use_sessions(path: str | None) -> None:
    """--sessions: read the sessions from another file (the map tour's, docs/bot.md)."""
    global SESSIONS
    if path:
        SESSIONS = Path(path).resolve()
        if not SESSIONS.is_file():
            sys.exit(f"regress.py: no sessions file at {SESSIONS}")


def inputs(session: dict) -> list[Path]:
    """Every file the session needs, so a missing one skips it with a clear message."""
    paths = [disc_of(session), FONT]
    for key in ("card", "press", "replay_pad", "autopilot"):
        if session.get(key):
            paths.append(expand(session[key]))
    paths += [expand(c) for c in session.get("cheat", [])]
    # A second disc an argument names (--eu-disc {eu_disc}), or a file in the play folder
    # (the map tour's --import-card {play}/...).
    paths += [expand(a) for a in session.get("args", []) if "{eu_disc}" in a or "{jp_disc}" in a or "{play}" in a]
    return paths


def log_problems(session: dict, text: str) -> list[str]:
    """What the session's log must and must not say (`log_has`, `log_lacks`: regular
    expressions). Unlike the rest of the suite, which compares two builds, these hold on
    one record, so a session can pin what a fix made true (the language's pictures all
    served, no fatal error) whatever build it is compared with."""
    problems = []
    for pattern in session.get("log_has", []):
        if not re.search(pattern, text, re.MULTILINE):
            problems.append(f"the log lacks /{pattern}/")
    for pattern in session.get("log_lacks", []):
        m = re.search(pattern, text, re.MULTILINE)
        if m:
            problems.append(f"the log has /{pattern}/: {m[0].strip()[:120]}")
    return problems


def missing(session: dict) -> list[Path]:
    return [p for p in inputs(session) if not p.exists()]


BLOCK = 16          # thumbnail cell, in capture pixels
NOISE = 0.5         # largest change of a cell's mean (0-255) that counts as GPU noise


def pixel_hash_and_thumbnail(png: Path):
    """The hash of the decoded pixels (PNG bytes can differ for the same pixels) and the
    mean of each 16x16 cell, which `compare` uses to tell GPU rounding noise (a pixel or
    two off by one level, 2026-11-14) from a real change."""
    import numpy
    from PIL import Image
    with Image.open(png) as image:
        image = image.convert("RGB")
        digest = hashlib.sha256(f"{image.width}x{image.height}".encode())
        digest.update(image.tobytes())
        pixels = numpy.asarray(image, dtype=numpy.float32)
    h, w = pixels.shape[0] // BLOCK * BLOCK, pixels.shape[1] // BLOCK * BLOCK
    cells = pixels[:h, :w].reshape(h // BLOCK, BLOCK, w // BLOCK, BLOCK, 3).mean(axis=(1, 3))
    return digest.hexdigest(), cells.astype(numpy.float32)


def save_small(pngs: dict, folder: Path, width: int) -> None:
    """--small-captures: each capture as a JPEG `width` pixels wide, for contact sheets
    (a full capture is about 7 MB)."""
    from PIL import Image
    folder.mkdir(exist_ok=True)
    for key, png in pngs.items():
        with Image.open(png) as image:
            image = image.convert("RGB")
            height = max(1, round(image.height * width / image.width))
            image.resize((width, height), Image.BILINEAR).save(folder / f"{key}.jpg", quality=85)


def card_hash(gci: Path) -> str:
    # A GCI file starts with its directory entry, whose +0x28 word is the time the file
    # was last written (the host clock); everything else is the save.
    data = bytearray(gci.read_bytes())
    data[0x28:0x2C] = bytes(4)
    return hashlib.sha256(data).hexdigest()


def label_of_checkout() -> str:
    head = subprocess.run(["git", "-C", str(REPO), "rev-parse", "--short", "HEAD"],
                          capture_output=True, text=True).stdout.strip() or "unknown"
    dirty = subprocess.run(["git", "-C", str(REPO), "status", "--porcelain", "--untracked-files=no"],
                           capture_output=True, text=True).stdout.strip()
    return head + ("-dirty" if dirty else "")


def events(log: Path) -> dict:
    battles, ship_battles = [], []
    mode = route = None
    for line in open(log, errors="replace"):
        m = WATCH.search(line)
        if not m:
            continue
        frame, value = int(m[1]), int(m[3], 16)
        if m[2] == "803475CC":
            if value == 7 and mode != 7:
                battles.append(frame)
            mode = value
        else:
            if 500 <= value < 1000 and not (route is not None and 500 <= route < 1000):
                ship_battles.append(frame)
            route = value
    return {"battles": battles, "ship_battles": ship_battles}


def trace_args(options, out: Path) -> list[str]:
    """The function trace build's flags for one session, writing into its folder."""
    args = []
    if options.coverage:
        args += ["--trace-coverage", str(out / "coverage.txt")]
    if options.trace_fn:
        args += ["--trace-fn", options.trace_fn, "--trace-fn-log", str(out / "trace-fn.txt")]
    if options.knock_out:
        args += ["--knock-out", options.knock_out]
    return args


# High frame rate (the development notes, "High frame rate"). A tick's work for its pictures
# (closing its stream, ending its hidden frame, where aurora pairs its draws with the tick
# before's, and making its pictures) is logged by the port when it takes longer than
# tick_ms (SKIES_FPS=slow). Outside the capture windows (saving pictures makes a tick
# late), at most over_share of the ticks with pictures, or over_min, may go over it, and
# none over worst_ms. A tick is 33.4 ms; tick_ms is two, because the work includes ending
# the tick's own frame and the records share the Mac with other runs: the opening's busiest
# stretch (6986 to 7051) took 35 to 50 ms a tick with two other runs live (2026-12-15),
# where the freeze after the Draco battle took seconds.
FPS_BUDGET = {"tick_ms": 67, "over_share": 0.005, "over_min": 10, "worst_ms": 500, "stall_ticks": 10}
SLOW_TICK = re.compile(r"tick (\d+): its pictures' work took ([\d.]+) ms")
FPS_STATS = re.compile(r"(\d+) ticks: (\d+) replayed .*?; (\d+) pictures, (\d+) failed .*?"
                       r"a tick's work for its pictures took ([\d.]+) ms on average, ([\d.]+) at most")
ITEMS = re.compile(r"item draws: (\d+) of (\d+) paired with another item's, (\d+) with their own")
NAMED = re.compile(r"named draws: (\d+) of (\d+) paired with another thing's")
FPS_ON = re.compile(r"(\d+) pictures a game tick")
STRAY_MARGIN = 64   # a picture's channel this far outside the range of the ticks around it is stray
EVEN_LIMITS_AT = 4  # the pictures a tick (120) that sessions.json's evenness limits are written for
MOTION_FLOOR = 0.2  # mean level change between two ticks below which evenness is not judged


def fps_stall(log: Path, fps: dict) -> str | None:
    """While a high frame rate run plays: the stall it has met, once stall_ticks ticks'
    pictures took worst_ms or more each, else None."""
    budget = fps["budget"]
    worst = [(int(m[1]), float(m[2])) for m in SLOW_TICK.finditer(log.read_text(errors="replace"))
             if float(m[2]) >= budget["worst_ms"]]
    if len(worst) < budget["stall_ticks"]:
        return None
    return (f"stalled: {len(worst)} ticks' pictures took {budget['worst_ms']} ms or more each, from tick "
            f"{worst[0][0]} ({worst[0][1]:.0f} ms); stopped at tick {worst[-1][0]}")


def load_rgb(png: Path):
    import numpy
    from PIL import Image
    with Image.open(png) as image:
        return numpy.asarray(image.convert("RGB"), dtype=numpy.int16)


def fps_check(fps: dict, pngs: dict, hashes: dict, thumbnails: dict, text: str, stalled: str | None) -> dict:
    """The checks a high frame rate record makes on its own build: the option was on, the
    budget held, and in each capture window the pictures of each tick end on the tick
    itself (the first picture, under --fps-lead), move evenly between the ticks around
    them and stray outside those ticks' range no more than the session's limits allow."""
    import numpy
    problems = []
    on = FPS_ON.search(text)
    if not on:
        problems.append("the log never says how many pictures a game tick: the option was off")
    n = int(on[1]) if on else 0
    budget, limits = fps["budget"], fps["limits"]

    # The budget.
    in_window = {t for w in fps["windows"] for t in range(w[0] - 1, w[1] + 2)}
    slow = [(int(m[1]), float(m[2])) for m in SLOW_TICK.finditer(text)]
    counted = [(t, ms) for t, ms in slow if t not in in_window]
    stats = [m for m in FPS_STATS.finditer(text)]
    kept = sum(int(m[1]) for m in stats)
    work_mean = (sum(int(m[1]) * float(m[5]) for m in stats) / kept) if kept else None
    allowed = max(budget["over_min"], int(kept * budget["over_share"]))
    worst = max(counted, key=lambda c: c[1], default=None)
    if stalled:
        problems.append(stalled)
    if len(counted) > allowed:
        problems.append(f"{len(counted)} ticks' pictures took over {budget['tick_ms']} ms (at most {allowed} may), "
                        f"from tick {counted[0][0]}")
    if worst and worst[1] > budget["worst_ms"] and not stalled:
        problems.append(f"tick {worst[0]}'s pictures took {worst[1]:.0f} ms (budget {budget['worst_ms']})")
    # The worst tick outside the windows is only known when it went over tick_ms (the port logs
    # no others); the stats lines' worst includes the windows, where saving pictures is slow.
    work = {"ticks": kept, "mean_ms": round(work_mean, 3) if work_mean is not None else None,
            "worst_outside_ms": worst[1] if worst else None, "tick_ms": budget["tick_ms"],
            "max_ms_with_captures": max((float(m[6]) for m in stats), default=None),
            "over": len(counted), "allowed": allowed,
            "slowest": sorted(counted, key=lambda c: -c[1])[:10],
            "replayed": sum(int(m[2]) for m in stats), "pictures": sum(int(m[3]) for m in stats),
            "failed": sum(int(m[4]) for m in stats)}

    # Pieces of the things the game names (sirens, trails, a spell's layers) blended from another thing's last
    # place, over every tick with pictures and not the windows alone: drawn between the two for one picture (a
    # siren's beam in mid-air, the lamp bare). A line a tick, from the first with pictures. None may be, and
    # `limits.named` is how many must have been judged, or a build that names nothing would pass.
    ticks = [(int(m[1]), int(m[2])) for m in NAMED.finditer(text)]
    wrong = {fps["from"] + i: a for i, (a, _) in enumerate(ticks) if a > 0}
    named = {"ticks": len(ticks), "wrong": sum(wrong.values()), "wrong_ticks": len(wrong),
             "first": min(wrong, default=None), "judged": sum(b for _, b in ticks), "least": limits.get("named", 0)}
    if not ticks and not stalled:
        problems.append("the log never counts the named draws")
    if named["wrong"]:
        problems.append(f"{named['wrong']} named draws over {named['wrong_ticks']} ticks, from tick {named['first']}, "
                        "paired with another thing's")
    if named["judged"] < named["least"] and not stalled:
        problems.append(f"only {named['judged']} draws were of things the game names (at least {named['least']} should be)")
    # The same for the draws of the scene's items, which it pairs by the item: `limits.items` is how many must have
    # found their own item's last place. Not judged with 1.x's drawing (SKIES_SCENE=0), which has no items.
    found = [tuple(map(int, m.groups())) for m in ITEMS.finditer(text)]
    items = {"ticks": len(found), "wrong": sum(a for a, _, _ in found), "drawn": sum(b for _, b, _ in found),
             "paired": sum(c for _, _, c in found), "least": limits.get("items", 0)}
    if items["wrong"]:
        problems.append(f"{items['wrong']} draws of the scene's items paired with another item's")
    if os.environ.get("SKIES_SCENE") != "0" and items["paired"] < items["least"] and not stalled:
        problems.append(f"only {items['paired']} draws found their own item's last place (at least {items['least']} "
                        "should)")

    # The windows.
    windows = []
    for window in fps["windows"]:
        first, last = window[0], window[1]
        # A window's own limits (a third element) over the session's.
        window_limits = {**limits, **(window[2] if len(window) > 2 else {})}
        w = {"from": first, "to": last, "ticks": 0, "as_they_are": [], "end_differs": [],
             "strays": [], "even": []}
        for tick in range(first + 1, last + 1):
            pictures = [pngs.get(f"{tick}_{k}") for k in range(1, n + 1)]
            if str(tick) not in pngs or str(tick - 1) not in pngs:
                continue
            w["ticks"] += 1
            if not all(pictures):
                w["as_they_are"].append(tick)
                continue
            # The tick itself: the last picture under --fps (blend 1), the first under --fps-lead.
            end = f"{tick}_{1 if fps['lead'] else n}"
            if hashes[end] != hashes[str(tick)] and \
                    float(numpy.abs(thumbnails[end] - thumbnails[str(tick)]).max()) >= fps["noise"]:
                w["end_differs"].append(tick)
            if fps["lead"]:
                continue  # pictures after the tick are guesses ahead of it: no range to hold them to
            before, after = load_rgb(pngs[str(tick - 1)]), load_rgb(pngs[str(tick)])
            low = numpy.minimum(before, after) - STRAY_MARGIN
            high = numpy.maximum(before, after) + STRAY_MARGIN
            steps, previous = [], before
            for k, png in enumerate(pictures[:-1], start=1):
                picture = load_rgb(png)
                w["strays"].append(int(((picture < low) | (picture > high)).any(axis=2).sum()))
                steps.append(float(numpy.abs(picture - previous).mean()))
                previous = picture
            steps.append(float(numpy.abs(after - previous).mean()))
            if sum(steps) >= MOTION_FLOOR:
                w["even"].append(round(max(steps) / sum(steps), 3))
        summary = {"from": first, "to": last, "ticks": w["ticks"], "as_they_are": w["as_they_are"],
                   "end_differs": w["end_differs"],
                   "strays_mean": round(sum(w["strays"]) / len(w["strays"]), 1) if w["strays"] else None,
                   "strays_max": max(w["strays"], default=None),
                   "even_mean": round(sum(w["even"]) / len(w["even"]), 3) if w["even"] else None,
                   "even_worst": max(w["even"], default=None), "even_ticks": len(w["even"])}
        windows.append(summary)
        where = f"window {first}-{last}"
        if w["ticks"] and len(w["as_they_are"]) == w["ticks"]:
            problems.append(f"{where}: no tick has its pictures")
        if w["end_differs"]:
            problems.append(f"{where}: the tick's own picture differs from the tick at "
                            f"{', '.join(map(str, w['end_differs']))}")
        # Pictures that repeat a tick leave all a tick's motion in one step (evenness 1; 1/n is even).
        even_limit = even_limit_at(window_limits.get("even", 0.9), n)
        if summary["even_mean"] is not None and summary["even_mean"] > even_limit:
            problems.append(f"{where}: the pictures move unevenly ({summary['even_mean']:.2f} of a tick's "
                            f"change in one step on average; limit {even_limit:.2f})")
        if "strays" in window_limits and summary["strays_mean"] is not None \
                and summary["strays_mean"] > window_limits["strays"]:
            problems.append(f"{where}: {summary['strays_mean']:.0f} stray pixels a picture "
                            f"(limit {window_limits['strays']})")
    return {"rate": n * 29.97 if n else None, "pictures_a_tick": n, "lead": fps["lead"], "from": fps["from"],
            "noise": fps["noise"],
            "work": work, "named": named, "items": items, "windows": windows, "problems": problems}


def even_limit_at(limit: float, n: int) -> float:
    """An evenness limit written for 4 pictures a tick, for `n` of them: as far of the way from even
    (1/n) to one step with all the motion (1)."""
    even = 1 / EVEN_LIMITS_AT
    return 1 / n + (limit - even) / (1 - even) * (1 - 1 / n)


def fps_plan(session: dict, options) -> dict | None:
    """What a high frame rate record runs of a session: its `fps` block with the frames, the
    capture windows' ticks, the port's arguments and SKIES_FPS (the development notes, "High frame
    rate"). None when the record is not one."""
    if not options.fps_rate:
        return None
    block = session["fps"]
    windows = [tuple(w) for w in block["windows"]]  # [first, last] or [first, last, {limits}]
    budget = {**FPS_BUDGET, **block.get("budget", {})}
    # Stats every 50 ticks, so a short stretch of pictures (shop's 70) still logs its times.
    tunables = ["fixed=1", "crossed=1", f"slow={budget['tick_ms']}", "stats=50"]
    if block.get("from"):
        tunables.append(f"from={block['from']}")
    if options.fps_tunables:
        tunables.append(options.fps_tunables)
    return {
        "frames": block.get("frames", session["frames"]),
        "from": block.get("from", 1),
        "windows": windows,
        "captures": sorted({t for w in windows for t in range(w[0], w[1] + 1)}),
        "args": [options.fps_option, str(options.fps_rate)] + block.get("args", []),
        "env": {"SKIES_FPS": ",".join(tunables)},
        "budget": budget,
        "limits": block.get("limits", {}),
        # A session's own allowance for GPU noise, for its pictures and captures (the bloom's
        # blur moved a 16x16 cell's mean 0.508 between two replays of one tick, 2026-12-15).
        "noise": block.get("limits", {}).get("noise", NOISE),
        "lead": options.fps_option == "--fps-lead",
    }


def record_one(session: dict, binary: Path, root: Path, label: str, keep: bool, extra: list, options) -> dict:
    name = session["name"]
    fps = fps_plan(session, options)
    frames = fps["frames"] if fps else session["frames"]
    capture_frames = fps["captures"] if fps else session["captures"]
    out = root / name
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    lost = missing(session)
    if lost:
        result = {"name": name, "status": "skipped", "missing": [str(p) for p in lost]}
        print(f"skip {name}: missing {', '.join(map(str, lost))}", flush=True)
        (out / "result.json").write_text(json.dumps(result, indent=2) + "\n")
        return result

    card = out / "card"
    if session.get("card"):
        shutil.copytree(expand(session["card"]), card)
    else:
        card.mkdir()
    cheat = out / "cheat.txt"
    cheat.write_text("".join(expand(c).read_text() + "\n" for c in session.get("cheat", [])) + WATCHES)
    captures = out / "captures"
    captures.mkdir()

    args = ["--disc", str(disc_of(session)), "--font", str(FONT), "--fast", "--mute",
            "--card-dir", str(card), "--cheat", str(cheat),
            "--trace-rng", str(out / "rng.txt"), "--trace-gx", str(out / "gx.txt"),
            "--capture", ",".join(map(str, capture_frames)), "--capture-dir", str(captures),
            "--frames", str(frames)]
    if session.get("press"):
        args += ["--press", expand(session["press"]).read_text().strip()]
    if session.get("replay_pad"):
        args += ["--replay-pad", str(expand(session["replay_pad"]))]
    if session.get("autopilot"):
        args += ["--autopilot", str(expand(session["autopilot"]))]
    if session.get("autopilot_text"):
        script = out / "autopilot.ap"
        script.write_text(session["autopilot_text"])
        args += ["--autopilot", str(script)]
    args += [expand_text(a) for a in session.get("args", [])]
    args += trace_args(options, out)
    if fps:
        args += fps["args"]
    args += extra

    log = out / "run.log"
    timeout = 600 + frames // 20
    if fps:
        # Every picture is made and the windows' are saved: allow 0.2 s a tick with pictures.
        timeout += (frames - fps["from"]) // 5
    if options.coverage or options.trace_fn or options.knock_out:
        timeout *= 3  # every game call goes through a wrapper; logging is slower still
    run_name = f"regress_{label}_{name}"
    command = [sys.executable, str(REPO / "tools/run/run.py"), "--build", str(binary),
               "--name", run_name, "--log", str(log),
               "--timeout", str(timeout), "--"] + args
    print(f"start {name}: {frames} frames" + (f", pictures from {fps['from']}" if fps else ""), flush=True)
    began = time.monotonic()
    env = {**os.environ, **fps["env"]} if fps else None
    stalled = None
    with open(out / "run.out", "w") as wrapper_out:
        process = subprocess.Popen(command, stdout=wrapper_out, stderr=subprocess.STDOUT, env=env)
        while process.poll() is None:
            try:
                process.wait(timeout=10)
            except subprocess.TimeoutExpired:
                pass
            if fps and stalled is None and log.exists():
                stalled = fps_stall(log, fps)
                if stalled:
                    # A stall (the 60 fps freeze after the Draco battle took 12 minutes a
                    # stretch, 2026-12-15) would run to the timeout: stop it now.
                    subprocess.call([sys.executable, str(REPO / "tools/run/run.py"), "--stop", run_name],
                                    stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        code = process.returncode
    seconds = round(time.monotonic() - began, 1)

    text = log.read_text(errors="replace") if log.exists() else ""
    ran = re.search(r"ran (\d+) frames; stopping", text)
    import numpy
    hashes, thumbnails = {}, {}
    pngs = {}
    for png in captures.glob("*.png"):
        m = CAPTURE.search(png.name)
        if m:
            pngs[m[1] + (f"_{m[2]}" if m[2] else "")] = png
        elif (p := PHOTO.search(png.name)):
            pngs[f"{p[1]}_photo{p[2]}"] = png
    for key in sorted(pngs, key=capture_order):
        hashes[key], thumbnails[key] = pixel_hash_and_thumbnail(pngs[key])
    numpy.savez_compressed(out / "thumbnails.npz", **thumbnails)
    fps_result = fps_check(fps, pngs, hashes, thumbnails, text, stalled) if fps else None
    if options.small_captures:
        save_small(pngs, out / "small", options.small_captures)
    if not keep:
        shutil.rmtree(captures)
    cards = {}
    for gci in sorted(card.rglob("*.gci")):
        if "_deleted" not in gci.parts:
            cards[str(gci.relative_to(card))] = card_hash(gci)

    problems = []
    if code != 0:
        problems.append(f"run.py exited {code} (see run.out)")
    if not ran or int(ran[1]) != frames:
        problems.append(f"ran {ran[1] if ran else 'no'} frames of {frames}")
    absent = [f for f in map(str, capture_frames) if f not in hashes]
    if absent:
        problems.append(f"no capture at {', '.join(absent)}")
    problems += log_problems(session, text)
    if fps_result:
        problems += fps_result.pop("problems")
    result = {"name": name, "status": "failed" if problems else "ok", "problems": problems,
              "frames": frames, "seconds": seconds, "captures": hashes,
              "cards": cards, **events(log)}
    if fps_result:
        result["fps"] = fps_result
    (out / "result.json").write_text(json.dumps(result, indent=2) + "\n")
    print(f"done {name}: {result['status']} in {seconds:.0f} s"
          + (f" ({'; '.join(problems)})" if problems else ""), flush=True)
    return result


def cmd_record(args) -> int:
    binary = Path(args.build)
    if not binary.is_file():
        binary = REPO / "build" / args.build / "skies-eternal"
    if not binary.is_file():
        sys.exit(f"regress.py: no build at {binary}")
    try:
        import numpy  # noqa: F401
        import PIL  # noqa: F401
    except ImportError:
        sys.exit("regress.py: needs Pillow and NumPy for the captures (pip install pillow numpy)")
    args.fps_option = "--fps-lead" if args.fps_lead else "--fps" if args.fps else None
    args.fps_rate = args.fps_lead or args.fps
    if args.fps and args.fps_lead:
        sys.exit("regress.py: --fps or --fps-lead, not both")
    label = args.label or label_of_checkout() + (f"-{'lead' if args.fps_lead else 'fps'}{args.fps_rate}"
                                                  if args.fps_rate else "")
    if not re.fullmatch(r"[\w.-]+", label):
        sys.exit(f"regress.py: label {label!r} must be letters, digits, '.', '-' or '_'")
    sessions = load_sessions()
    if args.fps_rate:
        sessions = [s for s in sessions if s.get("fps")] if not args.only else sessions
    if args.only:
        wanted = args.only.split(",")
        unknown = set(wanted) - {s["name"] for s in sessions}
        if unknown:
            sys.exit(f"regress.py: no session {', '.join(sorted(unknown))}")
        sessions = [s for s in sessions if s["name"] in wanted]
        if args.fps_rate and any(not s.get("fps") for s in sessions):
            sys.exit("regress.py: no high frame rate plan (an `fps` block) for "
                     + ", ".join(s["name"] for s in sessions if not s.get("fps")))
    root = OUT / label
    root.mkdir(parents=True, exist_ok=True)
    extra = shlex.split(args.extra_args or "")
    print(f"recording {len(sessions)} session(s) on {binary} as {root}", flush=True)
    began = time.monotonic()
    # Longest first, so the slowest session starts at once. run.py's own cap on live
    # runs (3, shared with every other session on this Mac) still applies.
    sessions.sort(key=lambda s: -(s["fps"].get("frames", s["frames"]) if args.fps_rate else s["frames"]))
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        results = list(pool.map(lambda s: record_one(s, binary, root, label, args.keep_captures, extra, args),
                                sessions))
    head = subprocess.run(["git", "-C", str(REPO), "rev-parse", "HEAD"], capture_output=True, text=True).stdout.strip()
    summary = {"label": label, "build": str(binary), "commit": head,
               "recorded": time.strftime("%Y-%m-%d %H:%M:%S"),
               "seconds": round(time.monotonic() - began, 1),
               "extra_args": extra,
               "fps": {"option": args.fps_option, "rate": args.fps_rate} if args.fps_rate else None,
               "trace": {"coverage": args.coverage, "trace_fn": args.trace_fn, "knock_out": args.knock_out},
               "sessions": {r["name"]: r["status"] for r in results}}
    (root / "record.json").write_text(json.dumps(summary, indent=2) + "\n")
    print(f"recorded {label} in {summary['seconds']:.0f} s: "
          + ", ".join(f"{n} {s}" for n, s in summary["sessions"].items()))
    return 0 if all(r["status"] != "failed" for r in results) else 1


def first_trace_difference(a: Path, b: Path) -> str:
    with open(a, "rb") as fa, open(b, "rb") as fb:
        for line_a, line_b in zip(fa, fb):
            if line_a != line_b:
                return f"frame {line_a.split()[0].decode()}: {line_a.strip().decode()} vs {line_b.strip().decode()}"
    return "one trace is a prefix of the other (lengths differ)"


def first_gx_difference(a: Path, b: Path) -> str:
    """The first frame whose stream or draw hash differs, and which (gx.txt: "frame stream draws")."""
    with open(a) as fa, open(b) as fb:
        for line_a, line_b in zip(fa, fb):
            if line_a != line_b:
                pa, pb = line_a.split(), line_b.split()
                which = [what for what, i in (("stream", 1), ("draws", 2))
                         if len(pa) > i and len(pb) > i and pa[i] != pb[i]]
                return f"frame {pa[0] if pa else '?'} ({' and '.join(which) or 'line'})"
    return "one trace is a prefix of the other (lengths differ)"


def fps_comparison(fa: dict | None, fb: dict | None) -> str:
    """How two high frame rate records' pictures differ in cost and strays: shown, never
    failed on (times vary with the machine's load)."""
    if not fa or not fb:
        return ""
    wa, wb = fa["work"], fb["work"]
    text = ""
    def worst(work):
        ms = work.get("worst_outside_ms")
        return f"{ms:.0f} ms" if ms is not None else f"under {work.get('tick_ms', '?')} ms"
    if wa.get("mean_ms") is not None and wb.get("mean_ms") is not None:
        # The averages move with the Mac's load (s37 took 24 then 6 ms a tick early on, one build).
        text += (f"; a tick's pictures took {wa['mean_ms']:.1f} then {wb['mean_ms']:.1f} ms on average, "
                 f"the worst outside the windows {worst(wa)} then {worst(wb)}")
    strays = [f"{x['from']}: {x['strays_mean']} then {y['strays_mean']}" for x, y in zip(fa["windows"], fb["windows"])
              if x.get("strays_mean") != y.get("strays_mean")]
    if strays:
        text += "; stray pixels a picture, window " + ", ".join(strays)
    return text


def resolve(label: str) -> Path:
    path = Path(label)
    return path if path.is_dir() else OUT / label


def cmd_compare(args) -> int:
    a, b = resolve(args.label_a), resolve(args.label_b)
    for root in (a, b):
        if not root.is_dir():
            sys.exit(f"regress.py: no record at {root}")
    names = sorted({p.parent.name for p in a.glob("*/result.json")} | {p.parent.name for p in b.glob("*/result.json")})
    failures = 0
    for name in names:
        ra, rb = (json.loads((r / name / "result.json").read_text()) if (r / name / "result.json").exists() else None
                  for r in (a, b))
        if ra is None or rb is None:
            print(f"{name}: FAIL, recorded only in {a.name if ra else b.name}")
            failures += 1
            continue
        if ra["status"] == "skipped" and rb["status"] == "skipped":
            print(f"{name}: skipped in both")
            continue
        ran_whole = all(not any(p.startswith(("ran ", "run.py exited")) for p in r.get("problems", []))
                        for r in (ra, rb))
        if args.state_only and ran_whole and "skipped" not in (ra["status"], rb["status"]):
            pass  # the state still compares when a record failed only its own checks (a time budget)
        elif ra["status"] != "ok" or rb["status"] != "ok":
            print(f"{name}: FAIL, {a.name} {ra['status']}, {b.name} {rb['status']}"
                  + "".join(f"; {p}" for p in ra.get("problems", []) + rb.get("problems", [])))
            failures += 1
            continue
        notes = []
        ta, tb = a / name / "rng.txt", b / name / "rng.txt"
        if ra["frames"] != rb["frames"]:
            # A high frame rate record stops where its plan does: its state must be the plain
            # record's over the frames both ran. Nothing else lines up.
            if not ("fps" in ra or "fps" in rb) or not args.state_only:
                print(f"{name}: FAIL, {ra['frames']} frames against {rb['frames']}"
                      + ("" if args.state_only else " (a high frame rate record against a plain one: --state-only)"))
                failures += 1
                continue
            shorter = min(ra["frames"], rb["frames"])
            lines_a, lines_b = ta.read_bytes().splitlines(), tb.read_bytes().splitlines()
            common = min(len(lines_a), len(lines_b))
            if lines_a[:common] != lines_b[:common]:
                notes.append(f"RNG trace differs from {first_trace_difference(ta, tb)}")
            if notes:
                print(f"{name}: FAIL, " + "; ".join(notes))
                failures += 1
            else:
                print(f"{name}: same state over the {shorter} frames both ran ({common} RNG trace lines)")
            continue
        if ta.read_bytes() != tb.read_bytes():
            notes.append(f"RNG trace differs from {first_trace_difference(ta, tb)}")
        ga, gb = a / name / "gx.txt", b / name / "gx.txt"
        if not args.ignore_gx and not args.state_only and ga.exists() and gb.exists() \
                and ga.read_bytes() != gb.read_bytes():
            notes.append(f"GX trace differs from {first_gx_difference(ga, gb)}")
        frames = sorted(set(ra["captures"]) | set(rb["captures"]), key=capture_order)
        differing = [f for f in frames if ra["captures"].get(f) != rb["captures"].get(f)]
        noisy = []
        noise = max(NOISE, (ra.get("fps") or {}).get("noise", 0), (rb.get("fps") or {}).get("noise", 0))
        if differing:
            import numpy
            with numpy.load(a / name / "thumbnails.npz") as na, numpy.load(b / name / "thumbnails.npz") as nb:
                for f in differing:
                    if f in na and f in nb and na[f].shape == nb[f].shape:
                        change = float(numpy.abs(na[f] - nb[f]).max())
                        if args.state_only:
                            noisy.append(f"{f} ({change:.1f})")
                            continue
                        if change < noise and not args.exact:
                            noisy.append(f"{f} ({change:.3f})")
                            continue
                        what = f"picture {f.split('_')[1]} of tick {f.split('_')[0]}" if "_" in f else f"capture at frame {f}"
                        notes.append(f"{what} differs (a 16x16 cell's mean moved {change:.1f} levels)")
                    else:
                        notes.append(f"capture at frame {f} is missing or another size in one record")
        cards = sorted(set(ra["cards"]) | set(rb["cards"]))
        changed = [c for c in cards if ra["cards"].get(c) != rb["cards"].get(c)]
        if changed:
            notes.append(f"card files differ: {', '.join(changed)}")
        fps_note = fps_comparison(ra.get("fps"), rb.get("fps"))
        if notes:
            print(f"{name}: FAIL, " + "; ".join(notes) + fps_note
                  + (f"; captures differ at frame {', '.join(noisy)}" if noisy and args.state_only else ""))
            failures += 1
        else:
            print(f"{name}: same ({ra['frames']} frames, {len(frames)} captures, {len(cards)} card files, "
                  f"battles at {', '.join(map(str, ra['battles'])) or 'none'}"
                  + (f"; ship battles at {', '.join(map(str, ra['ship_battles']))}" if ra.get("ship_battles") else "")
                  + ")" + (f"; {'captures differ' if args.state_only else 'within GPU noise'} at frame "
                           f"{', '.join(noisy)}" if noisy else "") + fps_note)
    print("PASS" if not failures else f"FAIL: {failures} session(s) differ")
    return 1 if failures else 0


def cmd_list(_args) -> int:
    for session in load_sessions():
        lost = missing(session)
        state = "ready" if not lost else "missing " + ", ".join(map(str, lost))
        print(f"{session['name']:10} {session['frames']:>7} frames  {state}\n           {session['about']}")
        if session.get("fps"):
            block = session["fps"]
            print(f"           high frame rate: pictures from {block.get('from', 1)} to "
                  f"{block.get('frames', session['frames'])}, windows "
                  + ", ".join(f"{w[0]}-{w[1]}" for w in block["windows"]) + f": {block['about']}")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--sessions", help="another sessions file in sessions.json's form (the map tour's)")
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("list").set_defaults(run=cmd_list)
    record = sub.add_parser("record")
    record.add_argument("--build", default="macos-release", help="build preset directory under build/, or a binary")
    record.add_argument("--label", help="record name under build/regress (default: the checkout's short commit)")
    record.add_argument("--only", help="comma-separated session names")
    record.add_argument("--jobs", type=int, default=2, help="sessions run at once (run.py caps live runs at 3)")
    record.add_argument("--keep-captures", action="store_true", help="keep the PNGs (they are large)")
    record.add_argument("--extra-args", help="arguments added to every session's (one string, split as a shell does), "
                                             "such as --extra-args=--day-night=4 (with the =, since the value starts with --)")
    record.add_argument("--coverage", action="store_true",
                        help="keep each session's coverage.txt (function trace build; tools/coverage/report.py)")
    record.add_argument("--trace-fn", help="log these functions' calls to each session's trace-fn.txt "
                                           "(function trace build; --trace-fn-frames and the rest via --extra-args)")
    record.add_argument("--knock-out", help="skip these functions (function trace build; NAME[=VALUE],...)")
    record.add_argument("--small-captures", type=int, metavar="WIDTH",
                        help="also keep each capture as a JPEG this wide under small/ (contact sheets)")
    record.add_argument("--fps", type=int, metavar="RATE",
                        help="high frame rate: the sessions with an fps block, with --fps RATE")
    record.add_argument("--fps-tunables", metavar="NAME=VALUE,...",
                        help="with --fps or --fps-lead: more SKIES_FPS settings (byname=0 pairs without the game's names)")
    record.add_argument("--fps-lead", type=int, metavar="RATE", help="the same with --fps-lead RATE")
    record.set_defaults(run=cmd_record)
    compare = sub.add_parser("compare")
    compare.add_argument("label_a")
    compare.add_argument("label_b")
    compare.add_argument("--exact", action="store_true", help="fail on any pixel difference, GPU noise included")
    compare.add_argument("--ignore-gx", action="store_true",
                         help="leave out the GX traces (a change meant to draw differently)")
    compare.add_argument("--state-only", action="store_true",
                         help="compare the game's state only (RNG traces, card files), listing captures that differ: "
                              "for a looks-only option such as --day-night")
    compare.set_defaults(run=cmd_compare)
    args = parser.parse_args()
    use_sessions(args.sessions)
    return args.run(args)


if __name__ == "__main__":
    sys.exit(main())
