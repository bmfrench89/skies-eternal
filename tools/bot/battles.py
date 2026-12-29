#!/usr/bin/env python3
"""Battle runs of the regression bot (docs/bot.md, phase 3).

    battles.py zone START [--zone N] [--policy POLICY]
        Every formation of the map's encounter zones (or of zone N), one after another, from
        a start (a name `maptour.py starts` lists). The party keeps its HP (--invincible).
        A battle takes about 5,000 frames under `win`. A run whose frames end first exits 4.
    battles.py moves START FORMATION STAGE [--lineup 0,1,2,3]
        Every spell and S-move the lineup can have, cast through the driver: a cheat file
        teaches the members all of them and --sparring-from keeps the
        battle going. Members: 0 Vyse, 1 Aika, 2 Fina, 3 Drachma, 4 Enrique, 5 Gilder.
    battles.py endure START NUMBER STAGE [--event]
        One formation, or one event battle of battle/epevent.evp, under `endure`: the party
        guards at 9999 HP (--sturdy-from) while the enemies run through their programs.
    battles.py fight START NUMBER STAGE [--event] [--policy care]
        One formation or event battle as a player has it: no cheat, the save's party as it
        stands. Exits 3 when it is lost.
    battles.py report DIR|EVENTS
        What a run's --trace-events file says: each battle, the moves each enemy kind's
        program lists against those it was given, what the party did, the driver's misses.
        Exits 1 when a press was missed or an order refused.
    battles.py compare A B
        Whether two runs (their folders) wrote the same trace and the same route log.

`zone --no-cheats` leaves the party its own HP too, and ends at the first battle lost. START can
also be a save file's path (.gci), as ngplus.py makes.

Every run command takes --label, --build and --extra-args as explore.py does, and --captures
N for a capture every N frames. A run goes into build/bot/battles/<label>/<what>-<start>/.
The cards are Endymion's and stay out of git, as do the runs.
"""

from __future__ import annotations

import argparse
import collections
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import explore  # noqa: E402  (the starts, the disc and the build)
import maptour  # noqa: E402

OUT = REPO / "build/bot/battles"
FROM = explore.EXPLORE_FROM
PARTY = ["Vyse", "Aika", "Fina", "Drachma", "Enrique", "Gilder"]
KINDS = {0: "Focus", 1: "Magic", 2: "S-Move", 3: "Attack", 4: "Guard", 5: "Item", 6: "Run", 8: "Special", 12: "Action"}
# Whose S-moves the ids are: giving a member another's overflows the menu.
SMOVES = {0: (0x24, 0x25, 0x26, 0x32, 0x33), 1: (0x27, 0x28, 0x29, 0x34, 0x35), 2: (0x2A, 0x2B, 0x36, 0x37, 0x38),
          3: (0x2C, 0x2D, 0x39), 4: (0x2E, 0x2F, 0x3A), 5: (0x30, 0x31, 0x3B)}
SPELLS = range(0x24)
RECORDS, RECORD_SIZE = 0x8030B7F4, 0x5C
LINEUP = RECORDS + 0x328


def unlock_cheat(lineup: list[int]) -> str:
    """Every spell and the member's own S-moves for each of the lineup, and the lineup."""
    lines = ["# written by tools/bot/battles.py: the development notes, \"The unlock cheat\""]
    for member in lineup:
        at = RECORDS + member * RECORD_SIZE
        learned = [0] * 8
        for move in (*SPELLS, *SMOVES[member]):
            learned[move // 8] |= 1 << (move % 8)
        values = {0x0D: 0x63, 0x0E: 0x63, **{0x2C + i: v for i, v in enumerate(learned)}}
        lines += [f"{FROM}+ 8 0x{at + offset:08X} 0x{value:02X}  # {PARTY[member]}" for offset, value in values.items()]
    lines += [f"{FROM}+ 8 0x{LINEUP + i:08X} 0x{member:02X}" for i, member in enumerate(lineup)]
    return "\n".join(lines) + "\n"


def run(options, what: str, goals: list[str], frames: int, args: list[str], cheat: str | None = None) -> int:
    start = explore.find_start(options.start)
    binary = explore.binary_of(options.build)
    label = options.label or maptour.label_of_checkout()
    out = OUT / label / f"{what}-{start['name']}"
    shutil.rmtree(out, ignore_errors=True)
    (out / "card").mkdir(parents=True)
    (out / "captures").mkdir()
    route = out / "battles.route"
    route.write_text(f"# {what} from {start['name']} (tools/bot/battles.py)\n" + "\n".join([f"from {FROM}", *goals, "stop"]) + "\n")
    command = [sys.executable, str(REPO / "tools/run/run.py"), "--build", str(binary),
               "--name", f"battles_{label}_{what}_{start['name']}", "--log", str(out / "run.log"),
               "--timeout", str(600 + frames // 20), "--",
               "--disc", str(explore.DISC), "--font", str(explore.FONT), "--fast", "--mute", "--no-encounters",
               "--card-dir", str(out / "card"), "--import-card", str(start["gci"]),
               "--press", maptour.LOAD_ROUTE.read_text().strip(),
               "--route", str(route), "--route-log", str(out / "route-log.txt"),
               "--trace-events", str(out / "events.txt"), "--capture-dir", str(out / "captures"),
               "--frames", str(frames), *args]
    if cheat is not None:
        (out / "unlock.cheat").write_text(cheat)
        command += ["--cheat", str(out / "unlock.cheat")]
    if options.captures:
        command += ["--capture", ",".join(str(f) for f in range(FROM + 300, frames, options.captures))]
    command += shlex.split(options.extra_args or "")
    print(f"battles.py: {what} from {start['name']} ({start['comment']}), at most {frames} frames, into {out}", flush=True)
    with open(out / "run.out", "w") as log:
        code = subprocess.call(command, stdout=log, stderr=subprocess.STDOUT)
    print(f"battles.py: run.py exited {code} (0: the route ended; 3: the pilot failed, see run.log)")
    bad = report(out / "events.txt", out / "battles.md") if (out / "events.txt").exists() else 1
    log = (out / "route-log.txt").read_text() if (out / "route-log.txt").exists() else ""
    if code == 0 and " stop done " not in log:
        print(f"battles.py: CUT OFF: {frames} frames ran out before the route ended")
        return 4
    return code or bad


def cmd_zone(options) -> int:
    zone = f"encounters {options.zone}" if options.zone else "encounters"
    return run(options, f"zone{options.zone or ''}", [f"battles {options.policy}", zone], options.frames,
               [] if options.no_cheats else ["--invincible"])


def cmd_fight(options) -> int:
    fight = f"fight {options.number} {options.stage}" + (" event" if options.event else "")
    return run(options, f"fight{'-event' if options.event else ''}{options.number}", [f"battles {options.policy}", fight],
               options.frames, [])


def cmd_moves(options) -> int:
    lineup = [int(m) for m in options.lineup.split(",")]
    if len(lineup) != 4 or len(set(lineup)) != 4 or not set(lineup) <= set(range(6)):
        sys.exit("battles.py: --lineup wants four different members, 0 to 5")
    return run(options, "moves" + "".join(map(str, lineup)),
               ["battles cover", f"moves {options.formation} {options.stage}"], options.frames,
               ["--sparring-from", str(FROM)], unlock_cheat(lineup))


def cmd_endure(options) -> int:
    fight = f"fight {options.number} {options.stage}" + (" event" if options.event else "")
    return run(options, f"endure{'-event' if options.event else ''}{options.number}", ["battles endure", fight],
               options.frames, ["--sturdy-from", str(FROM)])


# --- the report ---

def read_battles(path: Path) -> dict:
    """The battle lines of an event trace (docs/routes.md)."""
    fights: list[dict] = []
    zones, misses, refusals, quiets = [], [], [], []
    acted: collections.Counter = collections.Counter()
    fight = None
    for line in path.read_text(errors="replace").splitlines():
        parts = line.split()
        if len(parts) < 2 or not parts[0].isdigit():
            continue
        frame, word, rest = int(parts[0]), parts[1], parts[2:]
        if word == "zone":
            zones.append({"zone": int(rest[0]), "stage": int(rest[2]), "formations": int(rest[4])})
        elif word == "missed":
            misses.append(line)
        elif word == "refused":
            refusals.append(line)
        elif word == "quiet":
            quiets.append(line)
        elif word == "fight" and len(rest) == 5:
            fight = {"frame": frame, "event": int(rest[0]), "formation": int(rest[1]), "stage": int(rest[2]),
                     "start": int(rest[4]), "slots": {}, "names": {}, "listed": {}, "given": {}, "end": "cut off", "rounds": 0,
                     "last": frame}
            fights.append(fight)
        elif fight is None:
            continue
        elif word == "fight":
            fight.update(end=rest[0], rounds=int(rest[1]), last=frame)
            fight = None
        elif word == "round":
            fight["rounds"] = int(rest[0])  # a battle cut off never says how it ended
        elif word in ("enemy", "member"):
            fight["slots"][int(rest[0])] = int(rest[1])
            if word == "enemy":
                fight["names"][int(rest[1])] = rest[3]
        elif word == "moves":
            fight["listed"][fight["slots"][int(rest[0])]] = [int(n) for n in rest[1:]]
        elif word == "command" and int(rest[0]) >= 4:
            kind, value = int(rest[1]), int(rest[2])
            number = {1: 500 + value, 3: 550, 4: 551, 6: 552, 12: value}.get(kind)
            fight["given"].setdefault(fight["slots"].get(int(rest[0])), collections.Counter())[number] += 1
        elif word == "turn" and int(rest[0]) < 4:
            acted[(fight["slots"].get(int(rest[0])), int(rest[1]), int(rest[2]))] += 1
    return {"fights": fights, "zones": zones, "misses": misses, "refusals": refusals, "quiets": quiets, "acted": acted}


def report(events: Path, out: Path | None) -> int:
    seen = read_battles(events)
    fights = seen["fights"]
    ends = collections.Counter(f["end"] for f in fights)
    lines = [f"# Battles in {events}", "",
             f"{len(fights)} battles ({', '.join(f'{n} {end}' for end, n in ends.items()) or 'none'}); "
             f"{len(seen['misses'])} presses missed, {len(seen['refusals'])} orders refused, "
             f"{len(seen['quiets'])} quiet spells.", ""]
    met = {(f["stage"], f["formation"]) for f in fights if f["event"] == -1}  # one number can be on two stages
    if seen["zones"]:
        lines += ["Zones: " + "; ".join(f"{z['zone']} (stage {z['stage']}): {z['formations']} formations"
                                        for z in seen["zones"] if z["formations"]) + f". Different formations met, by stage and number: {len(met)}.", ""]
    lines += ["| Frame | Battle | Stage | Start | Enemies | Rounds | End |", "| ---: | --- | ---: | --- | --- | ---: | --- |"]
    for f in fights:
        kinds = collections.Counter(kind for slot, kind in f["slots"].items() if slot >= 4)
        name = f"formation {f['formation']}" if f["event"] == -1 else f"event {f['event']}"
        lines.append(f"| {f['frame']} | {name} | {f['stage']} | {('ambush', 'normal', 'first strike')[f['start']]} | "
                     f"{', '.join(f'{n} x {k}' for k, n in kinds.items())} | {f['rounds']} | {f['end']} |")
    listed: dict[int, set] = {}
    given: dict[int, collections.Counter] = {}
    for f in fights:
        for kind, moves in f["listed"].items():
            listed.setdefault(kind, set()).update(moves)
        for kind, counts in f["given"].items():
            given.setdefault(kind, collections.Counter()).update(counts)
    lines += ["", "| Enemy kind | Moves its program lists | Given | Not given | Given and not listed |",
              "| ---: | ---: | ---: | --- | --- |"]
    for kind in sorted(listed):
        got = set(given.get(kind, ()))
        lines.append(f"| {kind} | {len(listed[kind])} | {len(listed[kind] & got)} | "
                     f"{' '.join(map(str, sorted(listed[kind] - got))) or '-'} | "
                     f"{' '.join(map(str, sorted(got - listed[kind], key=str))) or '-'} |")
    lines += ["", "What the party did:", ""]
    for member in sorted({m for m, _, _ in seen["acted"] if m is not None}):
        mine = [(k, i, n) for (m, k, i), n in seen["acted"].items() if m == member]
        spells = {i for k, i, _ in mine if k == 1}
        smoves = {i for k, i, _ in mine if k == 2}
        other = collections.Counter()
        for k, _, n in mine:
            if k not in (1, 2):
                other[KINDS.get(k, str(k))] += n
        lines.append(f"- {PARTY[member] if member < 6 else member}: {len(spells)} spells, {len(smoves)} S-moves "
                     f"({' '.join(hex(i) for i in sorted(smoves)) or '-'}), "
                     + (", ".join(f"{name} {n}" for name, n in other.items()) or "nothing else"))
    spells = {i for (_, k, i) in seen["acted"] if k == 1}
    smoves = {i for (_, k, i) in seen["acted"] if k == 2 and 0x24 <= i <= 0x3B}
    lines += ["", f"Spells cast: {len(spells)} of 36{missing(spells, SPELLS)}. S-moves done: {len(smoves)} of 24"
              f"{missing(smoves, range(0x24, 0x3C))}."]
    for title, rows in (("Missed presses", seen["misses"]), ("Refused orders", seen["refusals"]), ("Quiet spells", seen["quiets"])):
        if rows:
            lines += ["", f"{title}:", ""] + [f"- {row}" for row in rows[:50]]
    text = "\n".join(lines) + "\n"
    if out is not None:
        out.write_text(text)
    print(text, end="")
    return 1 if seen["misses"] or seen["refusals"] else 0


def missing(have: set, wanted) -> str:
    left = [i for i in wanted if i not in have]
    return f" (not {' '.join(hex(i) for i in left)})" if left and have else ""


def cmd_report(options) -> int:
    path = Path(options.path)
    return report(path / "events.txt" if path.is_dir() else path, None)


def cmd_compare(options) -> int:
    failures = 0
    for name in ("events.txt", "route-log.txt"):
        la, lb = ((Path(p) / name).read_text().splitlines() for p in (options.a, options.b))
        if name == "route-log.txt":  # its first line names the run's own route file
            la, lb = la[1:], lb[1:]
        first = next((i for i, (x, y) in enumerate(zip(la, lb)) if x != y), min(len(la), len(lb)))
        if la == lb:
            print(f"{name}: same ({len(la)} lines)")
        else:
            failures += 1
            print(f"{name}: FAIL at line {first + 1}: {la[first] if first < len(la) else '(end)'!r} vs "
                  f"{lb[first] if first < len(lb) else '(end)'!r}")
    print("PASS" if not failures else f"FAIL: {failures} difference(s)")
    return 1 if failures else 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = parser.add_subparsers(dest="command", required=True)

    def runner(name: str, function, frames: int):
        p = sub.add_parser(name)
        p.add_argument("start")
        p.add_argument("--frames", type=int, default=frames, help="the most the run may take")
        p.add_argument("--label")
        p.add_argument("--build", default="macos-release")
        p.add_argument("--captures", type=int, help="a capture every N frames")
        p.add_argument("--extra-args")
        p.set_defaults(run=function)
        return p

    p = runner("zone", cmd_zone, 600000)
    p.add_argument("--zone", type=int, choices=range(1, 9))
    p.add_argument("--policy", default="cover", choices=("win", "cover", "endure", "care"))
    p.add_argument("--no-cheats", action="store_true")
    p = runner("fight", cmd_fight, 200000)
    p.add_argument("number", type=int)
    p.add_argument("stage", type=int)
    p.add_argument("--event", action="store_true")
    p.add_argument("--policy", default="care", choices=("win", "care"))
    p = runner("moves", cmd_moves, 300000)
    p.add_argument("formation", type=int)
    p.add_argument("stage", type=int)
    p.add_argument("--lineup", default="0,1,2,3")
    p = runner("endure", cmd_endure, 300000)
    p.add_argument("number", type=int)
    p.add_argument("stage", type=int)
    p.add_argument("--event", action="store_true")
    p = sub.add_parser("report")
    p.add_argument("path")
    p.set_defaults(run=cmd_report)
    p = sub.add_parser("compare")
    p.add_argument("a")
    p.add_argument("b")
    p.set_defaults(run=cmd_compare)
    options = parser.parse_args()
    return options.run(options)


if __name__ == "__main__":
    sys.exit(main())
