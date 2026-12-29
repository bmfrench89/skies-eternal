#!/usr/bin/env python3
"""The story, a recorded session at a time, played by the pilot (docs/bot.md, "New Game+").

    story.py learn SESSION... [--build PRESET] [--parted ok]
        Replays each of Endymion's sessions from its pad with --trace-events and makes its
        route (tools/routes/extract.py) in build/bot/story/routes/<session>.route. The route
        stops where the replay parts from the recording; --parted ok takes it whole.
        `opening` is the replay suite's new game, from the title to the world map
        (tools/routes/opening-pirate-isle.txt): played with its pad recorded.
    story.py run SESSION [--end END.gci] [--start SAVE.gci] [--encounters] [--shift N]
        Plays a session's route from the save it began with, fighting under `battles care`
        with no cheat. --end puts that save's party into the start first and tags it as New
        Game+ (ngplus.py tag). --shift begins N frames later, which draws other random
        numbers: another try at a battle that was lost. `run opening --end END.gci` begins at
        the title instead, where the mode's own line takes END.gci.
    story.py chain SESSION... [--end END.gci] [--start SAVE.gci] [--encounters] [--tries N]
        One after another, each from the save the one before it made; a stretch that ends in
        a lost battle is tried again, --tries times in all.
    story.py report LABEL
        How far each stretch of a label got, its battles, and what stopped it.

A session's start save is build/bot/story/starts.json's ("22": "path"), or else the save with
the most play time on its card. --label names the folder build/bot/story/<label>/ (default:
the checkout's short commit). The saves, the recordings and the runs are Endymion's: out of git.
"""

from __future__ import annotations

import argparse
import json
import re
import shlex
import shutil
import struct
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import explore  # noqa: E402  (the disc, the font and the build)
import maptour  # noqa: E402  (the play folder, the load route and the label)
import ngplus  # noqa: E402

OUT = REPO / "build/bot/story"
PLAY = maptour.PLAY
FROM = explore.EXPLORE_FROM
TITLE = "600:START,700:START,1300:START,1450:DOWN,1520:A,1700:A,1860:A,1990:A"  # New Game+, file #1, Yes
OPENING_FRAMES = 35000
PLAY_TIME = 0x31EC  # the save image's play time in seconds (save_data.c)


def game(options, out: Path, name: str, args: list[str], frames: int) -> int:
    command = [sys.executable, str(REPO / "tools/run/run.py"), "--build", str(explore.binary_of(options.build)),
               "--name", f"story_{name}", "--log", str(out / "run.log"), "--timeout", str(900 + frames // 20), "--",
               "--disc", str(explore.DISC), "--font", str(explore.FONT), "--fast", "--mute",
               "--card-dir", str(out / "card"), "--trace-events", str(out / "events.txt"),
               "--capture-dir", str(out / "captures"), "--frames", str(frames), *args]
    with open(out / "run.out", "w") as log:
        return subprocess.call(command, stdout=log, stderr=subprocess.STDOUT)


def fresh(out: Path) -> Path:
    shutil.rmtree(out, ignore_errors=True)
    (out / "captures").mkdir(parents=True)
    return out


# --- learning a session's route ---

def last_frame(pad: Path) -> int:
    lines = [line.split() for line in pad.read_text(errors="replace").splitlines()]
    return max(int(f[0]) for f in lines if len(f) == 10 and f[0].isdigit())


def learn_opening(options) -> int:
    out = fresh(OUT / "learn" / "opening")
    (out / "card").mkdir()
    routes = REPO / "tools/routes"
    code = game(options, out, "learn_opening", ["--press", (routes / "opening-pirate-isle.txt").read_text().strip(),
                "--cheat", str(routes / "opening-antonio-battle.cheat"), "--record-pad", str(out / "pad.txt"),
                "--trace-pos", str(out / "pos.txt")], OPENING_FRAMES)
    route = OUT / "routes" / "opening.route"
    with open(route, "w") as file:
        made = subprocess.call([sys.executable, str(routes / "extract.py"), "--events", str(out / "events.txt"),
                                "--pad", str(out / "pad.txt"), "--pos", str(out / "pos.txt")], stdout=file)
    print(f"opening: run.py exited {code}, extract.py {made}; {len(goals_of(route))} goals")
    return made


def cmd_learn(options) -> int:
    bad = 0
    (OUT / "routes").mkdir(parents=True, exist_ok=True)
    for session in options.sessions:
        if session == "opening":
            bad |= learn_opening(options)
            continue
        pad = PLAY / f"pad{session}-r1.txt"
        pad = pad if pad.exists() else PLAY / f"pad{session}.txt"
        pos, card = PLAY / f"pos{session}.txt", options.card or PLAY / f"card{session}"
        out = fresh(OUT / "learn" / session)
        shutil.copytree(card, out / "card", ignore=shutil.ignore_patterns("_deleted*"))
        args_file, cheat = PLAY / f"args{session}.txt", PLAY / f"cheat{session}.txt"
        args = shlex.split(args_file.read_text()) if args_file.exists() else ["--easy-battles", "--no-encounters"]
        args += [] if "--save-anywhere" in args else ["--save-anywhere"]
        args += ["--cheat", str(cheat)] if cheat.exists() else []
        frames = last_frame(pad) + 60
        code = game(options, out, f"learn_{session}", ["--replay-pad", str(pad), "--trace-pos", str(out / "pos.txt"), *args], frames)
        command = [sys.executable, str(REPO / "tools/routes/extract.py"), "--events", str(out / "events.txt"), "--pad", str(pad),
                   "--pos", str(out / "pos.txt" if options.parted else pos)]
        # A re-timed pad's frames are not the recording's: the replay is its own reference.
        if options.parted or pad.name.endswith("-r1.txt"):
            command[command.index("--pos") + 1] = str(out / "pos.txt")
        else:
            command += ["--replay-pos", str(out / "pos.txt")]
        route = OUT / "routes" / f"{session}.route"
        with open(route, "w") as file, open(out / "extract.txt", "w") as said:
            made = subprocess.call(command, stdout=file, stderr=said)
        print(f"session {session}: run.py exited {code}, extract.py {made}; {route.name} has "
              f"{len(goals_of(route))} goals of {frames} frames; {(out / 'extract.txt').read_text().strip()}", flush=True)
        bad |= made
    return bad


def goals_of(route: Path) -> list[str]:
    """The route after its load: what extract.py wrote but the title's clip, and the pad
    unless a clip of the route's own (a spot written by hand) plays it."""
    lines, pads, title = [], [], True
    for line in route.read_text().splitlines():
        words = line.split()
        if words and words[0] == "pad":
            pads.append(line)
        if not words or words[0].startswith("#") or words[0] == "pad" or (title and words[0] == "clip"):
            continue
        title = False
        lines.append(line)
    return pads + lines if any(line.split()[0] == "clip" for line in lines) else lines


# --- playing ---

def play_time(gci: Path) -> int:
    image = gci.read_bytes()[ngplus.IMAGE:]
    return struct.unpack_from(">I", image, PLAY_TIME)[0]


def start_of(session: str) -> Path:
    table = OUT / "starts.json"
    known = json.loads(table.read_text()) if table.exists() else {}
    if session in known:
        return Path(known[session]).expanduser()
    saves = sorted((PLAY / f"card{session}").glob("USA/Card A/*.gci"), key=play_time)
    if not saves:
        sys.exit(f"story.py: session {session} has no start save; name one with --start or in {table}")
    return saves[-1]


def play(options, session: str, start: Path, label: Path, shift: int) -> tuple[int, Path]:
    route = OUT / "routes" / f"{session}.route"
    if not route.exists():
        sys.exit(f"story.py: no {route}; `story.py learn {session}` makes it")
    learned = [] if options.no_lessons else lessons(OUT)
    out = fresh(label / f"{session}-{shift}")
    (out / "card").mkdir()
    save = out / "start.gci"
    shutil.copyfile(start, save)
    title = session == "opening"
    first = FROM + shift
    lines = [f"# session {session} from {start} (tools/bot/story.py)", f"from {first}", "battles care", "ships care",
             "healing 75", "equipping 1", "feeding 1", *learned, *goals_of(route)]
    if title and lines[-1].split()[0] == "stop":
        lines.insert(-1, "save 1    # on the world map, for the next stretch")
    (out / "story.route").write_text("\n".join(lines) + "\n")
    frames = options.frames or 3 * (OPENING_FRAMES if title else last_frame(PLAY / f"pad{session}.txt")) + 20000
    args = ["--import-card", str(save), "--press", TITLE if title else maptour.LOAD_ROUTE.read_text().strip(),
            *(["--new-game-plus"] if title else []), "--save-anywhere",
            "--route", str(out / "story.route"), "--route-log", str(out / "route-log.txt"),
            "--capture", ",".join(str(f) for f in range(FROM, frames, options.captures))]
    args += ["--encounters-from", str(first)] if options.encounters else ["--no-encounters"]
    args += shlex.split(options.extra_args or "")
    print(f"session {session} from {start.name}, shift {shift}, into {out}", flush=True)
    code = game(options, out, f"{label.name}_{session}_{shift}", args, frames)
    print("  " + verdict(out, code), flush=True)
    return code, out


def verdict(out: Path, code: int | None = None) -> str:
    goals = len(goals_of(out / "story.route"))
    log = (out / "route-log.txt").read_text().splitlines() if (out / "route-log.txt").exists() else []
    done = [line.split() for line in log if line.split() and line.split()[0].isdigit()]
    events = (out / "events.txt").read_text(errors="replace").splitlines() if (out / "events.txt").exists() else []
    place = next((line.split()[2:] for line in reversed(events) if " map " in line), ["?"])
    ends = {}
    for line in events:
        words = line.split()
        if len(words) == 4 and words[1] in ("fight", "shipfight") and words[2] in ("won", "lost", "ran", "left", "ended"):
            ends[f"{words[1]} {words[2]}"] = ends.get(f"{words[1]} {words[2]}", 0) + 1
    failure = ""
    if (out / "run.log").exists():
        for line in (out / "run.log").read_text(errors="replace").splitlines():
            if re.search(r"FAILED at line|FATAL|ERROR", line):
                failure = line.strip()[-220:]
                break
    reached = done[-1][1] if done else "0"
    whole = any(line[3:5] == ["stop", "done"] for line in done)
    return (f"{out.name}: {'to its end' if whole else f'stopped at goal {reached} of {goals}'}"
            f"{'' if code is None else f' (exit {code})'}, frame {done[-1][0] if done else '?'}, map {' '.join(place[:3])}; "
            + (", ".join(f"{k} {v}" for k, v in sorted(ends.items())) or "no battles") + (f"; {failure}" if failure else ""))


def prepared(options, session: str, label: Path) -> Path:
    if session == "opening":
        if options.end is None:
            sys.exit("story.py: the opening starts at New Game+ and needs --end")
        return Path(options.end)
    start = Path(options.start) if options.start else start_of(session)
    if options.end is None:
        return start
    label.mkdir(parents=True, exist_ok=True)
    tagged = label / f"start-{session}.gci"
    options.middle, options.out, options.count = start, tagged, 1
    ngplus.tag(options)
    return tagged


ONE_BLOW = 90  # frames within which one command's damage to several members is counted


def lessons(folder: Path) -> list[str]:
    """The route's `heavy` lines: the round in which each hard-hitting command of an event battle's
    enemies first came in every earlier try that lost there, and how often it came again when that
    was regular, from the traces of every label: a try under a new one began knowing nothing. And its
    `calls` lines: the event battles in which an enemy came once the fight was on, and `storm` lines:
    the commands that hit two members and more that hard in one round, which may come in any."""
    tries: dict[tuple[int, int, int, int], list[tuple[list[int], int]]] = {}
    fights: dict[int, int] = {}
    calls: set[int] = set()
    storms: dict[tuple[int, int, int, int], int] = {}
    seen_in: dict[tuple[int, int, int, int], list[list[int]]] = {}
    for events in sorted(folder.glob("*/*/events.txt")):
        event, hits, turns, struck = -1, {}, 0, {}
        for line in events.read_text(errors="replace").splitlines():
            words = line.split()
            if words[1:2] == ["fight"] and "start" in words:
                event, hits, turns, struck = int(words[2]), {}, 0, {}
            elif words[1:2] == ["round"]:
                turns = int(words[2])
            elif words[1:2] == ["enemy"] and event != -1 and turns >= 1:
                calls.add(event)
            elif words[1:2] == ["heavy"] and len(words) == 7:
                enemy, turn, percent, kind, number = map(int, words[2:])
                rounds, most = hits.get((enemy, kind, number), ([], 0))
                hits[enemy, kind, number] = (sorted({*rounds, turn}), max(most, percent))
                if percent > 0 and event != -1:  # two enemies of a kind that each hit one member are no storm
                    blows = [(frame, blow) for frame, blow in struck.get((enemy, kind, number, turn), ())
                             if int(words[0]) - frame <= ONE_BLOW] + [(int(words[0]), percent)]
                    struck[enemy, kind, number, turn] = blows
                    if len(blows) > 1:
                        command = (event, enemy, kind, number)
                        storms[command] = max(storms.get(command, 0), *(blow for _, blow in blows))
            elif words[1:3] == ["fight", "lost"] and event != -1:
                fights[event] = fights.get(event, 0) + 1
                for command, seen in hits.items():
                    seen_in.setdefault((event, *command), []).append(seen[0])
                    tries.setdefault((event, *command), []).append(seen)
    lines = [f"calls {event}" for event in sorted(calls)]
    worst: dict[tuple[int, int], int] = {}
    for (event, enemy, _, _), percent in storms.items():
        worst[event, enemy] = max(worst.get((event, enemy), 0), percent)
    for (event, enemy), percent in sorted(worst.items()):
        rounds = [sorted(seen) for command, tried in seen_in.items() if command in storms and command[:2] == (event, enemy)
                  for seen in tried]
        first = min((seen[0] for seen in rounds), default=0)
        again = min((seen[1] if seen[0] == first else seen[0] for seen in rounds if len(seen) > 1 or seen[0] != first), default=0)
        lines.append(f"storm {event} {enemy} {percent}" + (f" {first} {again}" if again > first + 1 else ""))
    for (event, enemy, kind, number), seen in sorted(tries.items()):
        firsts = {rounds[0] for rounds, _ in seen}
        gaps = {b - a for rounds, _ in seen for a, b in zip(rounds, rounds[1:])}
        regular = len(gaps) == 1 and min(gaps) > 1 and max(len(rounds) for rounds, _ in seen) > 3
        if not regular and ((event, enemy, kind, number) not in storms or min(firsts) > 1):
            continue  # in no known round, everyone on guard for it costs more; `storm` leaves one to heal
        if len(seen) == fights[event]:  # tries that differ: the earliest round, a guard too early costs little
            lines.append(f"heavy {event} {enemy} {min(firsts)} {gaps.pop() if regular else 0} {max(percent for _, percent in seen)}")
    return lines


def lost(out: Path) -> bool:
    return bool(re.search(r"^\d+ (fight|shipfight) lost ", (out / "events.txt").read_text(errors="replace"), re.M))


def cmd_run(options) -> int:
    label = OUT / (options.label or maptour.label_of_checkout())
    return play(options, options.session, prepared(options, options.session, label), label, options.shift)[0]


def cmd_chain(options) -> int:
    label = OUT / (options.label or maptour.label_of_checkout())
    save = prepared(options, options.sessions[0], label)
    for session in options.sessions:
        for attempt in range(options.tries):
            code, out = play(options, session, save, label, attempt * 7)
            if code == 0 or not lost(out):
                break
        if code != 0:
            print(f"story.py: the chain ends in session {session}")
            return code
        made = sorted((out / "card").rglob("*.gci"), key=lambda gci: gci.stat().st_mtime)
        if not made or made[-1].read_bytes() == save.read_bytes():
            print(f"story.py: session {session} made no save; the chain ends")
            return 1
        save = made[-1]
        print("  " + ngplus.describe(save), flush=True)
    return 0


def cmd_report(options) -> int:
    for out in sorted(p for p in (OUT / options.label).iterdir() if (p / "story.route").exists()):
        print(verdict(out))
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    p = sub.add_parser("learn")
    p.add_argument("sessions", nargs="+")
    p.add_argument("--build", default="macos-release")
    p.add_argument("--card", type=Path, help="the folder that holds USA/ when it isn't card<session>")
    p.add_argument("--parted", choices=("ok",), help="take the replay's own path, whether or not it is the recording's")
    p.set_defaults(run=cmd_learn)
    for name, function in (("run", cmd_run), ("chain", cmd_chain)):
        p = sub.add_parser(name)
        if name == "run":
            p.add_argument("session")
            p.add_argument("--shift", type=int, default=0)
        else:
            p.add_argument("sessions", nargs="+")
            p.add_argument("--tries", type=int, default=3)
        p.add_argument("--end", help="a save from Soltis: play as New Game+ with its party")
        p.add_argument("--start", help="the save to begin from")
        p.add_argument("--encounters", action="store_true", help="random battles on")
        p.add_argument("--no-lessons", action="store_true", help="a first try: nothing from the traces of lost ones")
        p.add_argument("--frames", type=int, help="the most a stretch may take")
        p.add_argument("--captures", type=int, default=3000, help="a capture every N frames")
        p.add_argument("--label")
        p.add_argument("--build", default="macos-release")
        p.add_argument("--extra-args")
        p.set_defaults(run=function)
    p = sub.add_parser("report")
    p.add_argument("label")
    p.set_defaults(run=cmd_report)
    options = parser.parse_args()
    return options.run(options)


if __name__ == "__main__":
    sys.exit(main())
