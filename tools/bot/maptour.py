#!/usr/bin/env python3
"""The map tour: one short run from each card in the play folder (docs/bot.md, phase 1).

    maptour.py starts [--each-save]
        The starts the play folder's cards give, and the folders that give none, with why.
    maptour.py generate [--each-save] [--frames N] [--encounters] [--out FILE]
        Writes the tour as a list of replay-suite sessions (default
        build/bot/maptour/sessions.json): each start is an empty card with one save
        imported into it (--import-card), Continue, then the autopilot's `tour` step:
        wait for free control, then roam on foot or sail the ship for 3,000 frames.
        Captures every 300 frames.
    maptour.py record [the options above] [--build PRESET|BINARY] [--label LABEL]
                      [--only NAME,...] [--jobs N] [--extra-args="ARGS"]
        generate, then tools/regress/regress.py record on that list, as
        build/regress/maptour-<label>/ (label: the checkout's short commit), keeping a
        small JPEG of each capture; then report.
    maptour.py report LABEL
        What each start did: whether the save loaded and gave control, when, where, on
        foot or as the ship, the maps it entered, how far it moved, and the watchdogs
        that fired. Writes tour.md and tour.json into the record. Exits 1 when a start
        failed (the run, or no free control), so the gate can be scripted.
    maptour.py sheet LABEL [--out FILE]
        A contact sheet of the small captures: a row a start.
    tools/regress/regress.py compare maptour-<A> maptour-<B>
        Two builds' tours, as the replay suite compares its sessions.

A start is one save. By default each card folder gives one, its newest save (by the
time the card stamps on the file, GCI +0x28) that no folder before it in name order
already gave; --each-save gives every save, a save held by more than one folder once. The cards are Endymion's and stay out of git, as do
the tour's list (it names them) and its records.
"""

from __future__ import annotations

import argparse
import datetime
import hashlib
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
PLAY = Path(os.environ.get("SKIES_PLAY", Path.home() / "projects/skies-play"))
OUT = REPO / "build/bot/maptour"
REGRESS = REPO / "build/regress"

LOAD_ROUTE = REPO / "tools/routes/load-save.txt"  # Continue, slot A, the only file, Yes
TOUR_AT = 2100      # the load route's last press is at 2010
TOUR_WAIT = 2400    # frames the tour waits for free control before calling it a failure
TOUR_ROAM = 3000    # frames it roams from control
FRAMES = 5400       # control comes about 2200 after a load
CAPTURE_EVERY = 300
GCI_EPOCH = datetime.datetime(2000, 1, 1, tzinfo=datetime.timezone.utc)


def gci_info(gci: Path) -> dict:
    """The card's view of a save: its file name, when it was written and its comment
    (the two lines the GameCube's memory card screen shows)."""
    data = gci.read_bytes()
    name = data[0x08:0x28].split(b"\0")[0].decode("ascii", "replace")
    written = int.from_bytes(data[0x28:0x2C], "big")
    comment_at = int.from_bytes(data[0x3C:0x40], "big")
    comment = data[0x40 + comment_at:0x40 + comment_at + 64] if 0x40 + comment_at + 64 <= len(data) else b""
    lines = [part.split(b"\0")[0].decode("latin-1").strip() for part in (comment[:32], comment[32:])]
    body = bytearray(data)
    body[0x28:0x2C] = bytes(4)  # the host clock, as regress.py's card hash leaves it out
    return {"file": name, "written": written,
            "when": (GCI_EPOCH + datetime.timedelta(seconds=written)).strftime("%Y-%m-%d %H:%M"),
            "comment": " / ".join(line for line in lines if line),
            "hash": hashlib.sha256(body[0x40:]).hexdigest()}


def card_saves(folder: Path) -> list[Path]:
    card = folder / "USA" / "Card A"
    return sorted(card.glob("*SA_LEGENDS*.gci")) if card.is_dir() else []


def starts(each_save: bool) -> tuple[list[dict], list[dict]]:
    """(the starts, the folders that give none with why)."""
    found, skipped, seen = [], [], {}
    if not PLAY.is_dir():
        sys.exit(f"maptour.py: no play folder at {PLAY} (SKIES_PLAY)")
    for folder in sorted(p for p in PLAY.iterdir() if p.is_dir()):
        saves = card_saves(folder)
        if not saves:
            why = "no USA/Card A folder" if not (folder / "USA" / "Card A").is_dir() else "no Skies save on the card"
            skipped.append({"folder": folder.name, "why": why})
            continue
        infos = sorted(((gci, gci_info(gci)) for gci in saves), key=lambda item: (-item[1]["written"], item[0].name))
        if not each_save:
            # The newest save no other folder's start already is: a session's folder of
            # saves often ends where the next session's card begins.
            fresh = [item for item in infos if item[1]["hash"] not in seen]
            if not fresh:
                skipped.append({"folder": folder.name, "why": "every save on it is another folder's start: "
                                + ", ".join(sorted({seen[info["hash"]] for _, info in infos}))})
                continue
            infos = fresh[:1]
        for gci, info in infos:
            if info["hash"] in seen:
                skipped.append({"folder": folder.name, "file": gci.name,
                                "why": f"the same save as {seen[info['hash']]}"})
                continue
            number = re.search(r"\.(\d{3})\.gci$", gci.name)
            name = folder.name if not each_save else f"{folder.name}-{number[1] if number else gci.stem}"
            seen[info["hash"]] = name
            found.append({"name": name, "folder": folder.name, "gci": gci, "saves_in_folder": len(saves), **info})
    return found, skipped


def session_of(start: dict, frames: int, encounters: bool) -> dict:
    relative = start["gci"].relative_to(PLAY)
    args = ["--import-card", "{play}/" + relative.as_posix()]
    args += ["--easy-battles"] if encounters else ["--no-encounters"]
    return {
        "name": start["name"],
        "about": f"the map tour from {start['folder']}'s {start['file']} ({start['comment'] or 'no comment'}, "
                 f"written {start['when']})",
        "card": None,
        "press": "{repo}/" + LOAD_ROUTE.relative_to(REPO).as_posix(),
        "autopilot_text": f"# the map tour (tools/bot/maptour.py)\nat {TOUR_AT}\ntour {TOUR_WAIT} {TOUR_ROAM}\n",
        "args": args,
        "frames": frames,
        "captures": list(range(TOUR_AT + CAPTURE_EVERY, frames + 1, CAPTURE_EVERY)),
        "log_has": [r"tour: free control at frame"],
    }


def cmd_starts(options) -> int:
    found, skipped = starts(options.each_save)
    for start in found:
        print(f"{start['name']:22} {start['file']:16} {start['when']}  {start['comment']}"
              + (f"  (one of {start['saves_in_folder']} saves)" if not options.each_save and start["saves_in_folder"] > 1 else ""))
    for skip in skipped:
        print(f"{'(' + skip['folder'] + ')':22} {skip.get('file', ''):16} {skip['why']}")
    print(f"{len(found)} starts, {len(skipped)} left out")
    return 0


def generate(options) -> Path:
    found, skipped = starts(options.each_save)
    out = Path(options.out) if getattr(options, "out", None) else OUT / "sessions.json"
    out.parent.mkdir(parents=True, exist_ok=True)
    document = {
        "about": "The map tour (tools/bot/maptour.py, docs/bot.md), generated from the play folder "
                 f"{PLAY} on {datetime.date.today()}: one session a start. Names Endymion's cards: stays out of git.",
        "tour": {"each_save": options.each_save, "frames": options.frames, "encounters": options.encounters,
                 "left_out": skipped},
        "sessions": [session_of(start, options.frames, options.encounters) for start in found],
    }
    out.write_text(json.dumps(document, indent=2) + "\n")
    print(f"maptour.py: {len(found)} starts ({len(skipped)} left out) in {out}")
    return out


def cmd_generate(options) -> int:
    generate(options)
    return 0


def label_of_checkout() -> str:
    if not (REPO / ".git").exists():  # a pack (story.py pack)
        return "unknown"
    head = subprocess.run(["git", "-C", str(REPO), "rev-parse", "--short", "HEAD"],
                          capture_output=True, text=True).stdout.strip() or "unknown"
    dirty = subprocess.run(["git", "-C", str(REPO), "status", "--porcelain", "--untracked-files=no"],
                           capture_output=True, text=True).stdout.strip()
    return head + ("-dirty" if dirty else "")


def cmd_record(options) -> int:
    sessions = generate(options)
    label = "maptour-" + (options.label or label_of_checkout())
    command = [sys.executable, str(REPO / "tools/regress/regress.py"), "--sessions", str(sessions), "record",
               "--build", options.build, "--label", label, "--jobs", str(options.jobs),
               "--small-captures", str(options.small)]
    if options.only:
        command += ["--only", options.only]
    if options.extra_args:
        command += [f"--extra-args={options.extra_args}"]
    print("maptour.py: " + " ".join(shlex.quote(c) for c in command), flush=True)
    code = subprocess.call(command)
    if (REGRESS / label).is_dir():
        shutil.copyfile(sessions, REGRESS / label / "sessions.json")  # what the report lists as left out
    report_code = report(label)
    return code or report_code


# --- the report ---

MAP = re.compile(r"tour: frame (\d+): map (-?\d+) (-?\d+) (\S)")
NO_CONTROL = re.compile(r"tour: watchdog: no free control in (\d+) frames \((.*)\)")
STILL = re.compile(r"tour: watchdog: no progress: (\d+) free frames to frame (\d+) within ([\d.]+) units of (\S+) (\S+)")
HELD = re.compile(r"tour: watchdog: no free control for (\d+) frames from frame (\d+) \((.*)\)")
DONE = re.compile(r"tour: done at frame (\d+): (\d+) free frames of (\d+), moved (\d+) units")
LOADED = re.compile(r"--import-card: (\S+) is now file (\d+)")


def tour_of(run: Path) -> dict:
    """What one start's run did, from its result.json and the tour's log lines."""
    result = json.loads((run / "result.json").read_text())
    entry = {"name": run.name, "status": result["status"], "problems": result.get("problems", []),
             "battles": result.get("battles", []), "ship_battles": result.get("ship_battles", [])}
    if result["status"] == "skipped":
        entry["verdict"] = "skipped: missing " + ", ".join(result.get("missing", []))
        return entry
    text = (run / "run.log").read_text(errors="replace") if (run / "run.log").exists() else ""
    entry["imported"] = bool(LOADED.search(text))
    control = re.search(r"tour: free control at frame (\d+) \((\d+) frames after the step began\), "
                        r"map (-?\d+) (-?\d+) (\S), (the ship|on foot) at (\S+) (\S+) (\S+)", text)
    if control:
        entry["control"] = {"frame": int(control[1]), "map": int(control[3]), "route": int(control[4]),
                            "letter": control[5], "ship": control[6] == "the ship",
                            "at": [float(control[7]), float(control[8]), float(control[9])]}
    entry["maps"] = [{"frame": int(m[1]), "map": int(m[2]), "route": int(m[3]), "letter": m[4]}
                     for m in MAP.finditer(text)]
    no_control = NO_CONTROL.search(text)
    if no_control:
        entry["no_control"] = no_control[2]
    entry["stills"] = [{"to": int(m[2]), "within": float(m[3]), "at": [float(m[4]), float(m[5])]}
                       for m in STILL.finditer(text)]
    entry["helds"] = [{"from": int(m[2]), "state": m[3]} for m in HELD.finditer(text)]
    done = DONE.search(text)
    if done:
        entry["free_frames"], entry["moved"] = int(done[2]), int(done[4])
    fatal = re.search(r"\[FATAL: [^\n]*", text)
    if fatal:
        entry["fatal"] = fatal[0][:200]

    # The verdict: a start fails when the run failed or never had control; the watchdogs
    # after control are listed, not failed on (phase 1's gate is load and control).
    if fatal or any(p.startswith(("run.py exited", "ran ")) for p in entry["problems"]):
        entry["verdict"] = "FAIL: " + (entry.get("fatal") or "; ".join(entry["problems"]))
    elif not control:
        entry["verdict"] = "FAIL: no free control" + (f" ({entry['no_control']})" if no_control else "")
    else:
        notes = []
        if entry["stills"]:
            notes.append(f"{len(entry['stills'])} no-progress window(s)")
        if entry["helds"]:
            notes.append(f"{len(entry['helds'])} stretch(es) without control")
        entry["verdict"] = "ok" + (f" ({', '.join(notes)})" if notes else "")
    return entry


def where(entry: dict) -> str:
    control = entry.get("control")
    if not control:
        return ""
    return f"{control['map']} {control['route']} {control['letter']}" + (" (ship)" if control["ship"] else "")


def report(label: str) -> int:
    root = Path(label) if Path(label).is_dir() else REGRESS / label
    if not root.is_dir():
        sys.exit(f"maptour.py: no record at {root}")
    entries = [tour_of(run) for run in sorted(p.parent for p in root.glob("*/result.json"))]
    sessions_file = root / "sessions.json"
    left_out = json.loads(sessions_file.read_text()).get("tour", {}).get("left_out", []) if sessions_file.exists() else []
    failed = [e for e in entries if e["verdict"].startswith("FAIL")]
    lines = [f"# Map tour {root.name}", "",
             f"{len(entries)} starts: {len(entries) - len(failed)} loaded and gave control, {len(failed)} failed.", "",
             "| Start | Control at | Map at control | Maps after | Moved | Verdict |",
             "| --- | ---: | --- | ---: | ---: | --- |"]
    for e in entries:
        lines.append(f"| {e['name']} | {e.get('control', {}).get('frame', '')} | {where(e)} | {len(e.get('maps', []))} "
                     f"| {e.get('moved', '')} | {e['verdict']} |")
    if left_out:
        lines += ["", "Left out of the tour:", ""] + [
            f"- {s['folder']}{' ' + s['file'] if s.get('file') else ''}: {s['why']}" for s in left_out]
    text = "\n".join(lines) + "\n"
    (root / "tour.md").write_text(text)
    (root / "tour.json").write_text(json.dumps({"label": root.name, "starts": entries, "left_out": left_out},
                                               indent=2) + "\n")
    print(text, end="")
    return 1 if failed else 0


def cmd_report(options) -> int:
    return report(options.label)


def cmd_sheet(options) -> int:
    from PIL import Image, ImageDraw
    root = Path(options.label) if Path(options.label).is_dir() else REGRESS / options.label
    runs = sorted(p.parent.parent for p in root.glob("*/small/*.jpg"))
    runs = sorted(set(runs))
    if not runs:
        sys.exit(f"maptour.py: no small captures under {root} (record with --small-captures)")
    def frame_of(path: Path) -> int:
        return int(path.stem.split("_")[0])
    rows = [(run.name, sorted(run.glob("small/*.jpg"), key=frame_of)) for run in runs]
    columns = max(len(images) for _, images in rows)
    with Image.open(rows[0][1][0]) as first:
        width, height = first.size
    label_width, gap = 150, 2
    sheet = Image.new("RGB", (label_width + columns * (width + gap), len(rows) * (height + gap)), (24, 24, 24))
    draw = ImageDraw.Draw(sheet)
    for row, (name, images) in enumerate(rows):
        y = row * (height + gap)
        draw.text((6, y + height // 2 - 6), name, fill=(230, 230, 230))
        for column, path in enumerate(images):
            with Image.open(path) as image:
                sheet.paste(image.resize((width, height)), (label_width + column * (width + gap), y))
    out = Path(options.out) if options.out else root / "sheet.jpg"
    sheet.save(out, quality=80)
    print(f"maptour.py: {len(rows)} starts x {columns} captures in {out}")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = parser.add_subparsers(dest="command", required=True)

    def tour_options(p):
        p.add_argument("--each-save", action="store_true", help="every save, not each folder's newest")
        p.add_argument("--frames", type=int, default=FRAMES, help=f"frames a run (default {FRAMES})")
        p.add_argument("--encounters", action="store_true",
                       help="random battles on (with --easy-battles); off by default")

    p = sub.add_parser("starts")
    p.add_argument("--each-save", action="store_true")
    p.set_defaults(run=cmd_starts)
    p = sub.add_parser("generate")
    tour_options(p)
    p.add_argument("--out")
    p.set_defaults(run=cmd_generate)
    p = sub.add_parser("record")
    tour_options(p)
    p.add_argument("--build", default="macos-release")
    p.add_argument("--label", help="the record is maptour-<label> (default: the checkout's short commit)")
    p.add_argument("--only")
    p.add_argument("--jobs", type=int, default=2)
    p.add_argument("--small", type=int, default=320, help="the small captures' width (default 320)")
    p.add_argument("--extra-args")
    p.set_defaults(run=cmd_record)
    p = sub.add_parser("report")
    p.add_argument("label")
    p.set_defaults(run=cmd_report)
    p = sub.add_parser("sheet")
    p.add_argument("label")
    p.add_argument("--out")
    p.set_defaults(run=cmd_sheet)
    options = parser.parse_args()
    return options.run(options)


if __name__ == "__main__":
    sys.exit(main())
