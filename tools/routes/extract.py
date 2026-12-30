#!/usr/bin/env python3
"""Turn a recorded play session into a route for the pilot (--route, docs/routes.md).

    tools/routes/extract.py --events events35.txt --pad pad35.txt --pos pos35.txt \\
        [--replay-pos replay-pos.txt] [--first F] [--last F] [--saves save|skip|clip] > s35.route

Reads what the game did (--trace-events, which play.sh records with every session, or a
replay of an older session run with it), the controller (--record-pad) and the player's
positions (--trace-pos), and writes the player's decisions as goals: walk points at the
corners the player turned, the objects they used and the exits they took (by the script
entry each started), ladders, answers to choices, flights, landings and saves. Dialogue,
scenes, battles and ship battles are the pilot's reflexes and need no line. What has no goal
yet (the title screen's load) is a clip of the session's own input or is left out.

--replay-pos is the --trace-pos of the replay the events came from, for a session recorded
before --trace-events: the events are only trusted while the replay still follows the
recording, so the route stops at the first frame the two positions part.

Standard library only.
"""
from __future__ import annotations

import argparse
import bisect
import math
import sys
from pathlib import Path

STICK_DEAD = 12
WORLD_MAP = 0x63
A = 0x0100
START = 0x1000
Y = 0x0800            # the map
PRESS_BEFORE = 15     # an A this many frames before control went is the interaction's
ENTRY_WINDOW = 20     # an entry this many frames around control going is the stretch's end
EARLY_ENTRY = 60      # or, started by an A press, this many frames before it
WALK_TOLERANCE = 3.0
SKY_TOLERANCE = 30.0
MAX_SPACING = 40.0
FULL_STICK = 72       # what a D-pad direction counts as
MOONFISH = 4999       # the talk entry of a Moonfish, which swims about: it is not where it was
PARTED = 30           # frames in a row the replay's position differs before it has left the recording
USABLE_FREE = 30      # frames of free control that are the player's, not a flicker in a scene


class Session:
    def __init__(self, args: argparse.Namespace):
        self.pad = []  # frame, buttons, stick x, stick y
        for line in args.pad.read_text(errors="replace").splitlines():
            f = line.split()
            if len(f) == 10 and f[0].isdigit():
                buttons, x, y = int(f[1], 16), int(f[2]), int(f[3])
                if abs(x) <= STICK_DEAD and abs(y) <= STICK_DEAD and buttons & 0xF:  # the D-pad walks and climbs too
                    x = FULL_STICK * (bool(buttons & 2) - bool(buttons & 1))
                    y = FULL_STICK * (bool(buttons & 8) - bool(buttons & 4))
                self.pad.append((int(f[0]), buttons, x, y))
        self.pad_frames = [p[0] for p in self.pad]
        self.pos = {}  # frame -> x, y, z, heading
        for line in args.pos.read_text(errors="replace").splitlines():
            f = line.split()
            if len(f) == 5:
                try:
                    row = (float(f[1]), float(f[2]), float(f[3]), int(f[4]))
                except ValueError:
                    continue
                if abs(row[0]) < 1e6 and abs(row[2]) < 1e6:
                    self.pos[int(f[0])] = row
        self.pos_frames = sorted(self.pos)
        self.events = []  # frame, kind, fields
        for line in args.events.read_text(errors="replace").splitlines():
            f = line.split()
            if len(f) >= 2 and f[0].isdigit():
                self.events.append((int(f[0]), f[1], f[2:]))

    def pad_at(self, frame: int):
        i = bisect.bisect_right(self.pad_frames, frame) - 1
        return self.pad[i] if i >= 0 else (0, 0, 0, 0)

    def where(self, frame: int):
        i = bisect.bisect_right(self.pos_frames, frame) - 1
        return self.pos[self.pos_frames[i]] if i >= 0 else None

    def presses(self, first: int, last: int):
        """(frame, newly pressed bits) in first..last."""
        out = []
        i = max(0, bisect.bisect_left(self.pad_frames, first) - 1)
        before = self.pad[i - 1][1] if i > 0 else 0
        for frame, bits, _, _ in self.pad[i:]:
            if frame > last:
                break
            new = bits & ~before
            before = bits
            if new and frame >= first:
                out.append((frame, new))
        return out

    def stick_pushed(self, frame: int) -> bool:
        _, _, x, y = self.pad_at(frame)
        return abs(x) > STICK_DEAD or abs(y) > STICK_DEAD


def rdp(points, tolerance):
    """RDP line simplification on (frame, x, z, ...) without recursion."""
    if len(points) < 3:
        return points[:]
    keep = [False] * len(points)
    keep[0] = keep[-1] = True
    stack = [(0, len(points) - 1)]
    while stack:
        a, b = stack.pop()
        if b - a < 2:
            continue
        ax, az = points[a][1], points[a][2]
        bx, bz = points[b][1], points[b][2]
        length = math.hypot(bx - ax, bz - az)
        worst, index = -1.0, a
        for i in range(a + 1, b):
            x, z = points[i][1], points[i][2]
            d = math.hypot(x - ax, z - az) if length < 1e-6 else abs((bx - ax) * (az - z) - (ax - x) * (bz - az)) / length
            if d > worst:
                worst, index = d, i
        if worst > tolerance:
            keep[index] = True
            stack.append((a, index))
            stack.append((index, b))
    kept = [p for p, k in zip(points, keep) if k]
    # no straight run longer than MAX_SPACING without a point
    out = [kept[0]]
    for p in kept[1:]:
        q = out[-1]
        gap = math.hypot(p[1] - q[1], p[2] - q[2])
        if gap > MAX_SPACING:
            between = [r for r in points if q[0] < r[0] < p[0]]
            steps = int(gap // MAX_SPACING)
            for s in range(1, steps + 1):
                target = gap * s / (steps + 1)
                best = min(between, key=lambda r: abs(math.hypot(r[1] - q[1], r[2] - q[2]) - target), default=None)
                if best is not None and best[0] > out[-1][0]:
                    out.append(best)
        out.append(p)
    return out


def face_doors(lines):
    """A door opens on A (entry 4001) and is walked through (6001, the same number): its heading
    is the way to where the session walked through."""
    out = list(lines)
    goals = [i for i, line in enumerate(out) if line and not line.startswith("#")]
    for n, i in enumerate(goals):
        door = out[i].split()
        if door[0] != "interact" or not 4000 <= int(door[1]) < 4100:
            continue
        for j in goals[n + 1:n + 4]:
            way = out[j].split()
            if way[0] == "exit" and int(way[1]) == int(door[1]) + 2000:
                dx, dz = float(way[2]) - float(door[2]), float(way[3]) - float(door[3])
                if 4.0 < math.hypot(dx, dz) < 40.0:
                    heading = round(math.atan2(dx, dz) * 32768 / math.pi) % 65536
                    out[i] = f"interact {door[1]} {door[2]} {door[3]} {heading}    " + out[i][out[i].index("#"):]
                break
            if way[0] != "walk":
                break
    return out


def only_spoke(events, first, last):
    """Whether the game changed nothing for good from first to last: no other map, and every flag
    set there cleared again or the other way round."""
    was = {}
    for line in events.read_text(errors="replace").splitlines():
        f = line.split()
        if len(f) < 3 or not f[0].isdigit() or not first <= int(f[0]) <= last:
            continue
        if f[1] in ("map", "jump", "answer"):
            return False
        if f[1] == "flag":
            was.setdefault(f[2][1:], []).append(f[2][0])
    return all(len(signs) % 2 == 0 for signs in was.values())


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--events", type=Path, required=True)
    parser.add_argument("--pad", type=Path, required=True)
    parser.add_argument("--pos", type=Path, required=True)
    parser.add_argument("--replay-pos", type=Path)
    parser.add_argument("--first", type=int, default=0)
    parser.add_argument("--last", type=int)
    parser.add_argument("--saves", choices=("save", "skip", "clip"), default="save",
                        help="a save point's menu: save there (default), leave it out or play the session's keys")
    parser.add_argument("--save-file", type=int, default=0, help="the file `save` lines write, 0 the first (default)")
    parser.add_argument("--stop-at-ship-battle", action="store_true", help="end the route where the first ship battle starts")
    parser.add_argument("--heights", action="store_true",
                        help="give every walk its floor's height, for a map with floors above each other")
    parser.add_argument("--pad-path", help="the pad file's path as the route names it (default --pad)")
    args = parser.parse_args()
    s = Session(args)
    out: list[str] = []
    note = out.append

    last = args.last if args.last is not None else max([e[0] for e in s.events[-1:]] + s.pos_frames[-1:])
    if args.replay_pos:
        replay = {}
        for line in args.replay_pos.read_text(errors="replace").splitlines():
            f = line.split()
            if len(f) == 5:
                try:
                    replay[int(f[0])] = (float(f[1]), float(f[3]))
                except ValueError:
                    pass
        parted = None  # a load that ends a frame later differs for a few frames, then agrees again
        replay_frames = sorted(replay)
        for frame in sorted(set(replay) | set(s.pos)):
            if frame < args.first or frame > last:
                continue
            mine, theirs = s.where(frame), replay.get(frame)
            if theirs is None:
                at = bisect.bisect_right(replay_frames, frame) - 1
                theirs = replay[replay_frames[at]] if at >= 0 else None
            if mine and theirs and abs(mine[0]) < 1e6 and abs(theirs[0]) < 1e6 and \
                    abs(mine[0] - theirs[0]) + abs(mine[2] - theirs[1]) > 1.0:
                parted = frame if parted is None else parted
                if frame - parted >= PARTED:
                    print(f"extract: the replay leaves the recording at frame {parted}; the route stops before it",
                          file=sys.stderr)
                    last = parted - 1
                    break
            else:
                parted = None

    # The game's state frame by frame, from the events.
    n = last + 2
    mode = [0] * n
    number = [0] * n
    word = [0] * n
    letter = ["-"] * n
    control = ["held"] * n
    ship = [None] * n  # the player is the ship ("player ship|foot" lines; older files have none)
    changes = {"mode": [], "map": [], "control": [], "player": []}
    entries, answers, saves, climbs, jumps, battles, acts = [], [], [], [], [], [], []
    for frame, kind, f in s.events:
        if kind == "mode":
            changes["mode"].append((frame, int(f[0])))
        elif kind == "map":
            changes["map"].append((frame, (int(f[0]), int(f[1]), f[2])))
        elif kind == "control":
            changes["control"].append((frame, f[0]))
        elif kind == "player":
            changes["player"].append((frame, f[0] == "ship"))
        elif kind == "entry":
            pos = None if f[1] == "-" else (float(f[1]), float(f[2]), float(f[3]), int(f[4]))
            entries.append((frame, int(f[0]), pos))
        elif kind == "answer":
            answers.append((frame, int(f[0])))
        elif kind == "save" and f[0] == "menu":
            saves.append(frame)
        elif kind == "act":
            acts.append((frame, f[0], None if f[1] == "-" else (float(f[1]), float(f[2]), float(f[3]), int(f[4]))))
        elif kind == "jump":
            jumps.append(frame)
        elif kind == "battle":
            battles.append((frame, " ".join(f)))

    def fill(target, change_list, convert=lambda v: v):
        value, at = target[0], 0
        for frame, new in change_list:
            frame = min(max(frame, 0), n)
            for i in range(at, frame):
                target[i] = value
            value, at = convert(new), frame
        for i in range(at, n):
            target[i] = value

    fill(mode, changes["mode"])
    fill(control, changes["control"])
    fill(ship, changes["player"])
    maps = [(fr, v) for fr, v in changes["map"]]
    fill(number, maps, lambda v: v[0])
    fill(word, maps, lambda v: v[1])
    fill(letter, maps, lambda v: v[2])
    entry_frames = [e[0] for e in entries]
    climb_frames = [a[0] for a in acts]

    def kind(f):
        if mode[f] != 6:
            return "mode"
        if word[f] >= 500:
            return "shipbattle"
        if control[f] != "free":
            return "held"
        # Flying the ship (the world map, or a sky dungeon such as the Dark Rift); a file
        # from before the "player" lines knows only the world map.
        flying = ship[f] if ship[f] is not None else word[f] == WORLD_MAP
        return "sky" if flying else "free"

    segments = []
    for f in range(args.first, last + 1):
        k = kind(f)
        if segments and segments[-1][0] == k:
            segments[-1][2] = f
        else:
            segments.append([k, f, f])

    note(f"# Route from {args.events.name}, {args.pad.name} and {args.pos.name}, frames {args.first} to {last}"
         " (tools/routes/extract.py).")
    note(f"pad {args.pad_path or args.pad}")
    # Before the first frame in the field: the title screen and the load, as the session played them.
    # The title's attract demo is in the field too (map 299, mode 6, a moment of free control
    # at the origin) until Start goes back to the title, so the field starts where the title
    # last gave way to it before the first stretch of free control the player could use.
    first_field = None
    run_start = None
    for f in range(args.first, last + 1):
        if mode[f] == 6 and (f == args.first or mode[f - 1] != 6):
            first_field = f
        if kind(f) in ("free", "sky"):
            run_start = f if run_start is None else run_start
            if f - run_start >= USABLE_FREE:
                break
        else:
            run_start = None
    if first_field is None:
        print("extract: the game never reaches the field in these frames", file=sys.stderr)
        return 1
    if first_field > args.first:
        note(f"clip {args.first} {first_field - 1}    # the title screen and the load")
    current_map = None
    used = set()  # A presses that a goal has already
    counts = {}

    def count(what):
        counts[what] = counts.get(what, 0) + 1

    def map_line(f):
        nonlocal current_map
        here = (number[f], letter[f])
        if here != current_map:
            note(f"map {number[f]} {letter[f]}    # frame {f}")
            current_map = here

    def entry_near(a, b):
        i = bisect.bisect_left(entry_frames, a)
        found = []
        while i < len(entries) and entries[i][0] <= b:
            found.append(entries[i])
            i += 1
        return found

    skip_answers_until = -1
    for index, (k, a, b) in enumerate(segments):
        if a < first_field:
            continue
        if k == "shipbattle":
            if args.stop_at_ship_battle:
                note(f"stop shipbattle    # the ship battle starts at {a}")
                count("stop")
                break
            by_clip = bool(out) and out[-1].startswith("clip ")
            note(f"# ship battle on route {word[a]}, frames {a}-{b}: the pilot's ship battle driver plays it")
            count("ship battle")
            if by_clip:  # a scene leads from the press to it, still on the old map
                note(f"map {word[a]} {letter[a]}    # the ship battle")
            for af, answer in answers:
                if a <= af <= b:
                    note(f"choose {answer}    # answered at {af}")
                    count("choose")
            current_map = None  # wait for the map after it
            continue
        following = segments[index + 1] if index + 1 < len(segments) else None
        # A script battle started by an entry while the player keeps control until the
        # battle loads (a boss on the deck): the entry ends the stretch, not the load,
        # which comes ~50 frames later, and walking after it is the game's, not the player's.
        ending_entry = None
        if k in ("free", "sky") and following is not None and following[0] == "mode" and \
                mode[following[1]] == 7:
            for bf, _ in battles:
                if a <= bf <= b + 1:
                    found = entry_near(bf - 5, bf)
                    if found:
                        ending_entry = found[-1]
        # An A press that started an entry well before the game took control (the Rift's
        # Delphinus landing, 35 frames before the route changed): that entry ends the
        # stretch. Only with a press: an entry walked through on the way is not the end.
        if ending_entry is None and k in ("free", "sky") and following is not None and \
                b < last and not entry_near(b - 5, b + ENTRY_WINDOW):
            for e in reversed(entry_near(b - EARLY_ENTRY, b - 6)):
                if any(bits & A for _, bits in s.presses(e[0] - PRESS_BEFORE, e[0] + 1)):
                    ending_entry = e
                    break
        if k == "mode":
            for bf, text in battles:
                if a - 30 <= bf <= b:
                    note(f"# battle {text}, frames {a}-{b}")
            if mode[a] == 7:
                count("battle")
            continue
        if k == "held":
            for af, answer in answers:
                if a <= af <= b + 1 and af > skip_answers_until:
                    note(f"choose {answer}    # answered at {af}")
                    count("choose")
            continue
        # free control, on foot or in the sky
        map_line(a)
        sky = k == "sky"
        moving = []
        climb_at = [c for c in acts if a <= c[0] <= b]

        def on_climb(f):
            state = next((c[1] for c in reversed(acts) if c[0] <= f), "ground")
            return not sky and state != "ground"

        cuts = sorted(set([c[0] for c in climb_at] + [j for j in jumps if a <= j <= b]))
        for f in range(a, b + 1):
            here, before = s.pos.get(f), s.where(f - 1)
            if here is None or before is None or not s.stick_pushed(f):
                continue
            if ending_entry is not None and f > ending_entry[0]:
                break
            if on_climb(f):
                continue  # the climb goal does it, to the ground
            if abs(here[0] - before[0]) + abs(here[2] - before[2]) > 0.05:
                moving.append((f, here[0], here[2], here[1]))
        # pieces between climbs and jumps
        pieces, start = [], a
        for cut in cuts + [b + 1]:
            pieces.append((start, cut - 1))
            start = cut
        for p_first, p_last in pieces:
            # A warp inside the route (a passage to another part of the same map, the Rift's
            # tunnels): an exit where the player stood the frame before, done by the jump (or
            # the entry the far side starts), or the pilot would stop short of the passage
            # and aim at the far side's first point from where it stands.
            # (A jump in the stretch's first frames is the game placing the player.)
            if p_first in jumps and p_first - a >= 3 and s.where(p_first - 1) is not None:
                before = s.where(p_first - 1)
                warp = entry_near(p_first - 5, p_first + 5)
                note(f"exit {warp[0][1] if warp else 0} {before[0]:.1f} {before[2]:.1f} {before[3]}    "
                     f"# a warp at {p_first}")
                count("exit")
            climb = next((c for c in climb_at if c[0] == p_first), None)
            if climb is not None and climb[1] != "ground":
                stick = {}
                end = next((c[0] for c in acts if c[0] > climb[0] and c[1] == "ground"), b)
                for f in range(climb[0], end):
                    _, _, x, y = s.pad_at(f)
                    if abs(x) > STICK_DEAD or abs(y) > STICK_DEAD:
                        key = (int(round(x / 32.0)) * 32, int(round(y / 32.0)) * 32)
                        stick[key] = stick.get(key, 0) + 1
                sx, sy = max(stick, key=stick.get) if stick else (0, 72)
                sx, sy = max(-127, min(127, sx)), max(-127, min(127, sy))
                heading = climb[2][3] if climb[2] else 0
                took = [e for e in entry_near(climb[0] - 30, climb[0] + 1) if 7000 <= e[1] < 8000]
                p = climb[2] or s.where(climb[0])
                # The climb goal walks in, so it faces where the climb holds the player, or it slides
                # past along the wall (and presses A too far off: a few units decide it).
                hold = s.where(climb[0] + 12)
                shift = math.hypot(hold[0] - p[0], hold[2] - p[2]) if p and hold else math.inf
                if shift < 4.0:  # too small a shift says nothing of the way: the player's facing there does
                    heading = hold[3]
                elif shift < 15.0:
                    heading = round(math.atan2(hold[0] - p[0], hold[2] - p[2]) * 32768 / math.pi) % 65536
                elif hold and sy > 0:  # taken in the middle of a turn, going up: as they face once on it
                    heading = hold[3]
                if took and p:
                    note(f"interact {took[-1][1]} {p[0]:.1f} {p[2]:.1f} {heading}    # the {climb[1]}'s entry at {took[-1][0]}")
                    count("interact")
                    if took[-1][0] < climb[0] - 1:  # the entry only offered it: walk on to where it was taken
                        note(f"walk {p[0]:.1f} {p[2]:.1f}    # the {climb[1]}")
                        count("walk")
                note(f"climb {sx} {sy} {heading}    # {climb[1]} from {climb[0]} to {end}")
                count("climb")
            points = [m for m in moving if p_first <= m[0] <= p_last]
            corners = rdp(points, SKY_TOLERANCE if sky else WALK_TOLERANCE)
            for f, x, z, y in corners[1:] if len(corners) > 1 else corners:
                if sky:
                    note(f"sail {x:.1f} {z:.1f} {y:.1f}    # {f}")
                    count("sail")
                else:
                    height = f" 8 {y:.1f}" if args.heights else ""
                    note(f"walk {x:.1f} {z:.1f}{height}    # {f}")
                    count("walk")
        if following is None or b >= last:
            continue
        if any(c[1] != "ground" and 0 <= b + 1 - c[0] <= 5 for c in climb_at):
            continue  # getting on the ladder took control: the climb goal waits it out
        # how free control ended
        end = ending_entry[0] if ending_entry is not None else b
        presses = [p for p in s.presses(end - PRESS_BEFORE, end + 1)]
        a_press = next((p for p in reversed(presses) if p[1] & A), None)
        if a_press is not None and a_press[0] in used:
            a_press, started_before = None, True  # it started the scene that let go for a moment
        else:
            started_before = False
            used.update([a_press[0]] if a_press is not None else [])
        started = [ending_entry] if ending_entry is not None else entry_near(b - 5, b + ENTRY_WINDOW)
        entry = started[0] if started else None
        if started_before and following[0] in ("held", "mode"):
            note(f"# the game took control at {b + 1}, the A before went on")
            continue
        save_menu = any(b <= sf <= following[2] + 1 for sf in saves)
        where_end = s.where(b) or (0.0, 0.0, 0.0, 0)
        if save_menu:
            if args.saves == "skip":
                note(f"# a save point (entry {entry[1] if entry else '?'}) at {b}: left out")
                count("save left out")
                skip_answers_until = following[2]
                continue
            p = s.where(a_press[0]) if a_press else where_end
            if entry is None and args.saves == "save":  # the world map's own menu has it: no object to use
                note(f"save {args.save_file}    # from the menu at {b}, which the pilot opens with L + R + Z (--save-anywhere)")
                count("save")
                continue
            note(f"interact {entry[1] if entry else 0} {p[0]:.1f} {p[2]:.1f} {p[3]}    # save point, A at "
                 f"{a_press[0] if a_press else b}")
            if args.saves == "clip":
                note(f"clip {b + 1} {following[2]}    # the save menu, the session's own keys")
                count("save clip")
                continue
            note(f"save {args.save_file}    # the save menu opened at "
                 f"{next(sf for sf in saves if b <= sf <= following[2] + 1)}")
            count("save")
            continue
        if following[0] == "mode" and mode[following[1]] == 7 and entry is None:
            continue  # a battle met while walking: a reflex
        if entry is not None and a_press is not None and 6000 <= entry[1] < 7000 and entry[2]:
            pressed_at = s.where(a_press[0]) or where_end
            if math.hypot(pressed_at[0] - entry[2][0], pressed_at[2] - entry[2][2]) > 4.0:
                a_press = None  # a way out that is walked into: the A was for something on the way
        if entry is not None and a_press is not None:
            p = s.where(a_press[0]) or where_end
            after = segments[index + 2] if index + 2 < len(segments) else None
            if sky and following[0] == "held" and following[2] - following[1] < 300 and after is not None and \
                    after[0] == "sky" and only_spoke(args.events, following[1] - 2, following[2] + 5):
                # The ship flies on from there, and nothing came of it.
                note(f"# A at {a_press[0]} over entry {entry[1]} only gave a message: left out")
                count("message left out")
            elif sky:
                note(f"land {entry[1]} {p[0]:.1f} {p[2]:.1f} {p[1]:.1f} {p[3]}    # A at {a_press[0]}")
                count("land")
            elif any(c[1] != "ground" and 0 <= c[0] - a_press[0] <= 5 for c in climb_at):
                pass  # the A that took the ladder: the climb line above presses it
            elif entry[1] == MOONFISH:
                note(f"# a Moonfish (entry {MOONFISH}) at {a_press[0]}: left out")
                count("Moonfish left out")
            else:
                note(f"interact {entry[1]} {p[0]:.1f} {p[2]:.1f} {p[3]}    # A at {a_press[0]}")
                count("interact")
        elif entry is not None:
            p = entry[2] or where_end
            if sky and moving and abs(p[1] - moving[-1][3]) > 20.0:
                # Climbed or sunk into on the spot: land flies to the altitude and ends with the entry.
                note(f"land {entry[1]} {p[0]:.1f} {p[2]:.1f} {p[1]:.1f} {p[3]}    # control taken at {b + 1}")
                count("land")
                continue
            note(f"exit {entry[1]} {p[0]:.1f} {p[2]:.1f} {p[3]}    # control taken at {b + 1}")
            count("exit")
        elif presses and any(bits & START for _, bits in presses):
            note(f"# Start at {b}: a menu, left out")
            count("menu left out")
        elif presses and any(bits & Y for _, bits in presses):
            note(f"# Y at {b}: the map, left out")
            count("map left out")
        elif sky and a_press is not None and control[a_press[0] - 1] == "free":
            # A press the map's own script waits for, with no entry to land on: the session's own.
            p = s.where(a_press[0]) or where_end
            note(f"sail {p[0]:.1f} {p[2]:.1f} {p[1]:.1f}    # A at {a_press[0]}, answered by the map's script")
            note(f"clip {a_press[0] - 14} {a_press[0] + 6}")
            count("clip")
        elif sky and not moving and abs(where_end[1] - (s.where(a) or where_end)[1]) > 20.0:
            p = s.where(max(a, b - 20))  # straight up or down, into where the script takes over
            note(f"sail {p[0]:.1f} {p[2]:.1f} {p[1]:.1f}    # control taken at {b + 1}")
            count("sail")
        elif any(s.stick_pushed(f) for f in range(b - 10, b + 1)):
            note(f"reach {where_end[0]:.1f} {where_end[2]:.1f} {where_end[3]}    # control taken at {b + 1}")
            count("reach")
        else:
            # A map's script can start with the player free but nowhere yet (0, 0) until its scene
            # begins: a walk would fail there, a reach takes 180 free frames or ends with control.
            if (s.where(max(a, b - 20)) or where_end)[:3] == (0.0, 0.0, 0.0):
                for _ in range((b + 1 - a) // 180 + 1 if b - a > 85 else 0):
                    note(f"reach 0.0 0.0 0    # nobody is placed yet, {a} to {b}")
                    count("reach")
            note(f"# the game took control at {b + 1}")
    else:
        note("stop")
    sys.stdout.write("\n".join(face_doors(out)) + "\n")
    print("extract: " + ", ".join(f"{v} {k}" for k, v in sorted(counts.items())), file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
