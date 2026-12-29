#!/usr/bin/env python3
"""Ship battle runs of the regression bot (docs/bot.md, phase 4).

    ships.py list --disc <extracted disc>
        The ship battles the disc has a script for (field/me5NNa.sct), and which of them have
        the map the battle is fought on (field/a5NNa.mld): one without it cannot be started.
        Writes build/bot/ships.json. The disc's own data: it stays under build/.
    ships.py run START NUMBER [--policy win|cover|care] [--full | --no-cheats]
        One ship battle, started from a save as a script's own warp starts it (the pilot's
        `ship` goal) and played to the end of its script. --easy-battles (each side's next hit
        is its last) unless --full, which fights it at its real length with the party's ship
        kept at full HP (--invincible), or --no-cheats, which holds nothing.
    ships.py all START [--policy P] [--full] [--only N,N...] [--again]
        Every battle of ships.json that has its map, one run each, one after another. A battle
        that has a finished run in the label's folder is skipped unless --again.
    ships.py report LABEL|DIR
        What the runs did: a row a battle with its cheat, ships, turns and end, and what the
        crew has done across them. Exits 1 when a battle has no end, a press was missed or an
        order refused.
    ships.py compare A B
        Whether two runs (their folders) wrote the same trace and the same route log.

A run command checks the disk first and stops with less than --min-free GB (50) left. The
rest is as battles.py's: --label, --build, --frames, --captures N, --extra-args. A run goes
into build/bot/ships/<label>/<number>-<start>[-full]/. The cards are Endymion's and stay out
of git, as do the runs.
"""

from __future__ import annotations

import argparse
import collections
import json
import re
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import battles  # noqa: E402  (compare)
import explore  # noqa: E402  (the starts, the disc and the build)
import maptour  # noqa: E402

OUT = REPO / "build/bot/ships"
LIST = REPO / "build/bot/ships.json"
FROM = explore.EXPLORE_FROM
KINDS = ["Run", "Ship item", "Item", "Guard", "Cannon", "Magic", "Focus", "Crew"]


def cmd_list(options) -> int:
    disc = Path(options.disc)
    folder = next((f for f in (disc / "field", disc / "files" / "field") if f.is_dir()), None)
    if folder is None:
        sys.exit(f"ships.py: no field folder under {disc}")
    names = {p.name.lower() for p in folder.iterdir()}
    numbers = sorted(int(m[1]) for m in (re.fullmatch(r"me(5\d\d)a\.sct", n) for n in names) if m)
    found = {"ready": [n for n in numbers if f"a{n}a.mld" in names], "no map": [n for n in numbers if f"a{n}a.mld" not in names]}
    LIST.parent.mkdir(parents=True, exist_ok=True)
    LIST.write_text(json.dumps(found, indent=1) + "\n")
    print(f"ships.py: {len(numbers)} ship battle scripts; {len(found['ready'])} with their map: "
          f"{' '.join(map(str, found['ready']))}\n  without: {' '.join(map(str, found['no map'])) or 'none'}")
    return 0


def room(options) -> bool:
    free = shutil.disk_usage(REPO).free / 1e9
    print(f"ships.py: {free:.1f} GB free", flush=True)
    if free < options.min_free:
        print(f"ships.py: STOPPED: under {options.min_free} GB")
    return free >= options.min_free


def folder_of(options, start: dict, number: int) -> Path:
    label = options.label or maptour.label_of_checkout()
    return OUT / label / f"{number}-{start['name']}{'-full' if options.full else '-fair' if options.no_cheats else ''}"


def play(options, start: dict, number: int) -> int:
    binary = explore.binary_of(options.build)
    out = folder_of(options, start, number)
    shutil.rmtree(out, ignore_errors=True)
    (out / "card").mkdir(parents=True)
    (out / "captures").mkdir()
    route = out / "ship.route"
    route.write_text(f"# ship battle {number} from {start['name']} (tools/bot/ships.py)\nfrom {FROM}\n"
                     f"ships {options.policy}\nship {number}\nstop\n")
    cheat = "--invincible" if options.full else "" if options.no_cheats else "--easy-battles"
    command = [sys.executable, str(REPO / "tools/run/run.py"), "--build", str(binary),
               "--name", f"ships_{out.parent.name}_{out.name}", "--log", str(out / "run.log"),
               "--timeout", str(600 + options.frames // 20), "--",
               "--disc", str(explore.DISC), "--font", str(explore.FONT), "--fast", "--mute", "--no-encounters",
               "--card-dir", str(out / "card"), "--import-card", str(start["gci"]),
               "--press", maptour.LOAD_ROUTE.read_text().strip(),
               "--route", str(route), "--route-log", str(out / "route-log.txt"),
               "--trace-events", str(out / "events.txt"), "--capture-dir", str(out / "captures"),
               "--frames", str(options.frames), *([cheat] if cheat else [])]
    if options.captures:
        command += ["--capture", ",".join(str(f) for f in range(FROM + 300, options.frames, options.captures))]
    command += shlex.split(options.extra_args or "")
    print(f"ships.py: battle {number} from {start['name']} ({start['comment']}), {cheat or 'no cheats'}, into {out}", flush=True)
    with open(out / "run.out", "w") as log:
        code = subprocess.call(command, stdout=log, stderr=subprocess.STDOUT)
    log = (out / "route-log.txt").read_text() if (out / "route-log.txt").exists() else ""
    failed = next((line[2:] for line in log.splitlines() if line.startswith("# failed")), None)
    result = "done" if code == 0 and " stop done " in log else failed or ("frames ran out" if code == 0 else f"run.py exited {code}")
    (out / "result.json").write_text(json.dumps({"number": number, "start": start["name"], "cheat": cheat,
                                                 "policy": options.policy, "code": code, "result": result}) + "\n")
    print(f"ships.py: battle {number}: {result}", flush=True)
    return 0 if result == "done" else code or 4


def cmd_run(options) -> int:
    start = explore.find_start(options.start)
    if not room(options):
        return 5
    code = play(options, start, options.number)
    return code or report([folder_of(options, start, options.number)], None)


def cmd_all(options) -> int:
    start = explore.find_start(options.start)
    if options.only:
        numbers = [int(n) for n in options.only.split(",")]
    elif LIST.exists():
        numbers = json.loads(LIST.read_text())["ready"]
    else:
        sys.exit("ships.py: no build/bot/ships.json: run `ships.py list --disc` first")
    for number in numbers:
        done = folder_of(options, start, number) / "result.json"
        if not options.again and done.exists() and json.loads(done.read_text())["result"] == "done":
            continue
        if not room(options):
            return 5
        play(options, start, number)
    root = folder_of(options, start, numbers[0]).parent
    return report(runs_of(root), root / "ships.md")


# --- the report ---

def runs_of(root: Path) -> list[Path]:
    if (root / "events.txt").exists() or (root / "result.json").exists():
        return [root]
    return sorted(p.parent for p in root.glob("*/result.json"))


def read_ships(path: Path) -> dict:
    """The ship battle lines of an event trace (docs/routes.md)."""
    fights: list[dict] = []
    trouble: dict[str, list[str]] = {"missed": [], "refused": [], "quiet": []}
    played: collections.Counter = collections.Counter()
    fight, cards, first = None, {}, 0
    for line in path.read_text(errors="replace").splitlines():
        parts = line.split()
        if len(parts) < 2 or not parts[0].isdigit():
            continue
        frame, word, rest = int(parts[0]), parts[1], parts[2:]
        if word == "ship" and rest and rest[0] in trouble:
            trouble[rest[0]].append(line)
        elif word == "shipfight" and len(rest) == 2 and rest[0].isdigit():
            fight = {"frame": frame, "route": int(rest[0]), "ships": {0: [], 1: []}, "turns": 0, "end": "cut off"}
            cards = {}
            fights.append(fight)
        elif fight is None:
            continue
        elif word == "shipfight":
            fight.update(end=rest[0], turns=int(rest[1]))
            fight = None
        elif word == "ship" and rest[0] in ("0", "1") and len(rest) == 5:
            if rest[4] not in fight["ships"][int(rest[0])]:
                fight["ships"][int(rest[0])].append(rest[4])
        elif word == "shipturn":
            fight["turns"] = int(rest[0])  # a battle cut off never says how it ended
            cards = {}
        elif word == "shipcard" and rest[0] == "0":
            cards[int(rest[1])] = (int(rest[2]), int(rest[5]))
        elif word == "shipround" and int(rest[0]) in cards:
            played[cards[int(rest[0])]] += 1
    return {"fights": fights, "played": played, **trouble}


def report(runs: list[Path], out: Path | None) -> int:
    rows, bad, played = [], 0, collections.Counter()
    trouble: dict[str, list[str]] = {"missed": [], "refused": [], "quiet": []}
    for run in runs:
        about = json.loads((run / "result.json").read_text()) if (run / "result.json").exists() else {}
        name, result = about.get("number", run.name), about.get("result", "?")
        seen = read_ships(run / "events.txt") if (run / "events.txt").exists() else None
        fights = seen["fights"] if seen else []
        ended = result == "done" and fights and all(f["end"] in ("won", "ended") for f in fights)
        bad += not ended
        rows.append(f"| {name} | {about.get('cheat', '?')} | "
                    f"{'; '.join(' + '.join(f['ships'][1]) or '-' for f in fights) or '-'} | "
                    f"{', '.join(str(f['turns']) for f in fights) or '-'} | {', '.join(f['end'] for f in fights) or 'never began'} | "
                    f"{result} |")
        if seen:
            played.update(seen["played"])
            for kind in trouble:
                trouble[kind] += [f"{name}: {line}" for line in seen[kind]]
    lines = ["# Ship battles", "", f"{len(runs)} runs, {len(runs) - bad} played to their end; {len(trouble['missed'])} presses missed, "
             f"{len(trouble['refused'])} orders refused, {len(trouble['quiet'])} quiet spells.", "",
             "| Battle | Cheat | Enemy | Turns | End | Run |", "| ---: | --- | --- | ---: | --- | --- |", *rows, "",
             "What the crew did (commands that played, by id):", ""]
    for kind in sorted({k for k, _ in played if 0 <= k < len(KINDS)}):
        ids = {i: n for (k, i), n in played.items() if k == kind}
        lines.append(f"- {KINDS[kind]}: {sum(ids.values())}" +
                     (f", {len(ids)} different ({' '.join(map(str, sorted(ids)))})" if kind in (1, 2, 4, 5, 7) else ""))
    for title, kind in (("Missed presses", "missed"), ("Refused orders", "refused"), ("Quiet spells", "quiet")):
        if trouble[kind]:
            lines += ["", f"{title}:", ""] + [f"- {line}" for line in trouble[kind][:50]]
    text = "\n".join(lines) + "\n"
    if out is not None:
        out.write_text(text)
    print(text, end="")
    return 1 if bad or trouble["missed"] or trouble["refused"] else 0


def cmd_report(options) -> int:
    root = Path(options.path) if Path(options.path).is_dir() else OUT / options.path
    runs = runs_of(root)
    if not runs:
        sys.exit(f"ships.py: no runs at {root}")
    return report(runs, None)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = parser.add_subparsers(dest="command", required=True)
    p = sub.add_parser("list")
    p.add_argument("--disc", required=True)
    p.set_defaults(run=cmd_list)
    for name, function in (("run", cmd_run), ("all", cmd_all)):
        p = sub.add_parser(name)
        p.add_argument("start")
        if name == "run":
            p.add_argument("number", type=int)
        else:
            p.add_argument("--only", help="these battles, by number, with commas")
            p.add_argument("--again", action="store_true")
        p.add_argument("--policy", default="cover", choices=("win", "cover", "care"))
        length = p.add_mutually_exclusive_group()
        length.add_argument("--full", action="store_true")
        length.add_argument("--no-cheats", action="store_true", help="neither cheat: whether the policy wins")
        p.add_argument("--frames", type=int, default=120000, help="the most a run may take")
        p.add_argument("--label")
        p.add_argument("--build", default="macos-release")
        p.add_argument("--captures", type=int, help="a capture every N frames")
        p.add_argument("--min-free", type=float, default=50.0, help="GB the disk must have before a run")
        p.add_argument("--extra-args")
        p.set_defaults(run=function)
    p = sub.add_parser("report")
    p.add_argument("path")
    p.set_defaults(run=cmd_report)
    p = sub.add_parser("compare")
    p.add_argument("a")
    p.add_argument("b")
    p.set_defaults(run=battles.cmd_compare)
    options = parser.parse_args()
    return options.run(options)


if __name__ == "__main__":
    sys.exit(main())
