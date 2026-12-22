#!/usr/bin/env python3
"""The bot's content census and report (docs/bot.md, phase 2).

    content.py census --disc <extracted disc>
        Reads every field script (field/me*.sct) of the disc as extracted and lists, per
        script, its talk entries (M03000 to M04999: what the player examines) and its exit
        entries (M06000 to M06999). Writes build/bot/census.json. The disc's own data:
        it stays under build/ and never goes in git.
    content.py report EVENTS [--explore-log FILE] [--census FILE] [--from FRAME] [--out FILE]
        What a run covered, from its --trace-events file (and the explorer's log): the
        maps entered and, for each, the talk and exit entries started against the
        census's, and the explorer's targets done, given up (with why) and left. The
        maps are named by their script, me<route word><letter>, as field_mode_setup
        builds the path.

Coverage in the design's second unit, content: each count has the census's denominator.
"""

from __future__ import annotations

import argparse
import collections
import json
import re
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO / "tools/scripting"))
CENSUS = REPO / "build/bot/census.json"
ENTRY = re.compile(r"M(\d{5})$")


def is_talk(number: int) -> bool:
    return 3000 <= number <= 4999


def is_exit(number: int) -> bool:
    return 6000 <= number <= 6999


def script_entries(data: bytes) -> list[str]:
    """The entry names of an unpacked script: a count at +8, then 0x14-byte entries."""
    count = int.from_bytes(data[8:12], "big")
    names = []
    for i in range(count):
        at = 0xC + i * 0x14
        names.append(data[at + 4:at + 20].split(b"\0")[0].decode("latin-1"))
    return names


def cmd_census(options) -> int:
    from fieldscript import aklz  # tools/scripting/fieldscript.py: the disc's compression
    disc = Path(options.disc)
    folder = next((f for f in (disc / "field", disc / "files" / "field") if f.is_dir()), None)
    if folder is None:
        sys.exit(f"content.py: no field folder under {disc}")
    scripts = {}
    for path in sorted(folder.glob("me*.sct")) + sorted(folder.glob("ME*.SCT")):
        names = script_entries(aklz(path.read_bytes()))
        numbers = [int(m[1]) for m in map(ENTRY.match, names) if m]
        scripts[path.stem.lower()] = {
            "entries": len(names),
            "talk": sorted(n for n in numbers if is_talk(n)),
            "exits": sorted(n for n in numbers if is_exit(n)),
        }
    out = Path(options.out) if options.out else CENSUS
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps({"disc": str(disc), "scripts": scripts}, indent=1) + "\n")
    talk = sum(len(s["talk"]) for s in scripts.values())
    exits = sum(len(s["exits"]) for s in scripts.values())
    print(f"content.py: {len(scripts)} scripts, {talk} talk entries, {exits} exit entries in {out}")
    return 0


def script_of(word: int, letter: str) -> str:
    return f"me{word:03d}{letter.lower() if letter != '-' else ''}"


def read_events(path: Path, start: int = 0) -> dict:
    """Per script: the maps' entries started (talk and exit), in the order first seen, from
    frame `start` on (the boot and the title set maps of their own before a load)."""
    maps: dict[str, dict] = collections.OrderedDict()
    current = None
    for line in path.read_text(errors="replace").splitlines():
        parts = line.split()
        if len(parts) < 2 or not parts[0].isdigit():
            continue
        frame = int(parts[0])
        if parts[1] == "map" and len(parts) >= 5:
            word, letter = int(parts[3]), parts[4]
            current = None if word == 299 else script_of(word, letter)  # 299: the title screen
        if frame < start or current is None:
            continue
        seen = maps.setdefault(current, {"started": set(), "first": frame})
        if parts[1] == "entry" and len(parts) >= 3:
            seen["started"].add(int(parts[2]))
    return maps


def read_explore(path: Path | None) -> dict:
    targets: dict[tuple, dict] = {}
    gave_up = []
    if path is None or not path.exists():
        return {"targets": targets, "gave_up": gave_up}
    for line in path.read_text(errors="replace").splitlines():
        m = re.match(r"\d+ target map (-?\d+) (\S) (talk|exit|climb) (\d+) (\S+) (open|closed)(.*)", line)
        if m:
            # a climb's two ends can share a key: its place on the map tells them apart
            targets[(int(m[1]), m[2], m[3], int(m[4]), m[7] if m[3] == "climb" else "")] = {
                "state": m[5], "open": m[6] == "open", "where": m[7].strip()}
            continue
        m = re.match(r"(\d+) (talk|exit|climb) (\d+): gave up: (.*)", line)
        if m:
            gave_up.append({"frame": int(m[1]), "kind": m[2], "id": int(m[3]), "why": m[4]})
    return {"targets": targets, "gave_up": gave_up}


def cmd_report(options) -> int:
    census_path = Path(options.census) if options.census else CENSUS
    census = json.loads(census_path.read_text())["scripts"] if census_path.exists() else {}
    maps = read_events(Path(options.events), options.start)
    explore = read_explore(Path(options.explore_log) if options.explore_log else None)
    lines = [f"# Content covered by {Path(options.events).name}", ""]
    if not census:
        lines += [f"(no census at {census_path}: run `content.py census --disc ...` for the denominators)", ""]
    lines += ["| Map (script) | Talk started | Talk in the script | Exits started | Exits in the script |",
              "| --- | ---: | ---: | ---: | ---: |"]
    totals = collections.Counter()
    for script, seen in maps.items():
        known = census.get(script, {})
        talk = sorted(n for n in seen["started"] if is_talk(n))
        exits = sorted(n for n in seen["started"] if is_exit(n))
        lines.append(f"| {script} | {len(talk)} | {len(known.get('talk', [])) or '?'} | {len(exits)} "
                     f"| {len(known.get('exits', [])) or '?'} |")
        totals["talk"] += len(talk)
        totals["exits"] += len(exits)
        totals["talk_all"] += len(known.get("talk", []))
        totals["exits_all"] += len(known.get("exits", []))
    lines += ["", f"{len(maps)} maps entered of {len(census) or '?'} scripts; talk entries started "
              f"{totals['talk']} of {totals['talk_all'] or '?'} in those maps' scripts; exits {totals['exits']} of "
              f"{totals['exits_all'] or '?'}."]
    if explore["targets"]:
        # the bot's shortfall is what it could have started and did not
        columns = ["done", "gave-up", "failed", "no-way", "todo", "closed", "absent", "no-object"]
        by_map: dict[tuple, collections.Counter] = collections.OrderedDict()
        for (number, letter, kind, *_), t in explore["targets"].items():
            by_map.setdefault((f"{number} {letter}", kind), collections.Counter())[t["state"]] += 1
        lines += ["", "The explorer's targets (docs/bot.md has the states):", "",
                  "| Map | Kind | " + " | ".join(columns) + " |", "| --- | --- |" + " ---: |" * len(columns)]
        for (name, kind), counts in by_map.items():
            lines.append(f"| {name} | {kind} | " + " | ".join(str(counts[c]) for c in columns) + " |")
        left = [(key, t) for key, t in explore["targets"].items() if t["state"] in ("gave-up", "failed", "no-way", "todo")]
        if left:
            lines += ["", "Open and not started:", ""] + [
                f"- map {number} {letter} {kind} {entry}: {t['state']} {t['where']}"
                for (number, letter, kind, entry, *_), t in left]
    if explore["gave_up"]:
        lines += ["", "Given up:", ""] + [f"- frame {g['frame']}: {g['kind']} {g['id']}: {g['why']}"
                                          for g in explore["gave_up"]]
    text = "\n".join(lines) + "\n"
    if options.out:
        Path(options.out).write_text(text)
    print(text, end="")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = parser.add_subparsers(dest="command", required=True)
    p = sub.add_parser("census")
    p.add_argument("--disc", required=True, help="the folder the disc was extracted to (holding field/)")
    p.add_argument("--out")
    p.set_defaults(run=cmd_census)
    p = sub.add_parser("report")
    p.add_argument("events")
    p.add_argument("--explore-log")
    p.add_argument("--census")
    p.add_argument("--from", dest="start", type=int, default=0, help="leave out maps entered before this frame")
    p.add_argument("--out")
    p.set_defaults(run=cmd_report)
    options = parser.parse_args()
    return options.run(options)


if __name__ == "__main__":
    sys.exit(main())
