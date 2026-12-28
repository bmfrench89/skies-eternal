#!/usr/bin/env python3
"""Lay the ship traffic's lanes (src/traffic/lanes.txt) where an ordinary ship can sail.

    tools/traffic/plan_lanes.py grid WALLS.npz ISLANDS.npz [--out build/traffic/grid.npz]
    tools/traffic/plan_lanes.py plan [--grid build/traffic/grid.npz] [--out src/traffic/lanes.txt] [--map lanes.npz]

The grid says where a ship with no pass bits can't be, every 10 units of the world, at each height
it was made for (10 to 130, every 10). It is made from a disc, so it stays under build/:

- WALLS: per height y, arrays t<y> (the sky surface's type) and h<y> (its height), rows by z from
  -7200 and columns by x from -8400, from the autopilot's `skymap FILE 10700 10 Y` on the world map
  (docs/autopilot.md). Types 1, 3, 5, 7 and 30 are walls (docs/game/world-map.md, "What stops the
  ship"); a surface at another height than the ship's is land, or the sky's edge.
- ISLANDS: arrays lo and hi, the lowest and highest point of what the map's cells draw there. Land
  counts at a height when it comes within HULL of it.

A lane is laid by the heights its ships use: its own, STRAY to either side, and CLIMB above for one
that gets out of the player's way. One that needs a height the grid was not made for is an error.

Each lane below goes from port to port, or round a loop, by A* on every fourth point of the grid, CLEAR units or more
(or as many as its widest group needs) from all that, then through as few waypoints as keep the crate's own curve (src/traffic/src/path.rs)
that far off. Its ends stop END units from the port's island: ships keep up to 31 units to the
right of their lane. A lane with no way through is an error: ships sail only where a ship can.
"""

import argparse
import heapq
import math
import sys
from pathlib import Path

import numpy as np

REPO = Path(__file__).resolve().parents[2]
STEP = 10  # the grid's
WIDE, HIGH = 1680, 1440
WALLS = (1, 3, 5, 7, 30)
CLEAR = 60.0
STRAY = 8  # up and down from the lane: STRAY in src/traffic/src/lib.rs
CLIMB = 14  # CLEARANCE in src/features/worldmap/ship_traffic.c
ASIDE = 9  # to the side: STRAY there, too, and KEEP_RIGHT between ports
KEEP_RIGHT = 22
GAP = 22  # between a group's ships when the lane doesn't say (src/traffic/src/lanes.rs)
HULL = 18  # from the middle of the largest ship to its end (REACH in src/traffic/src/tests.rs)
ROOMY = 150.0  # nearer than this to something costs more
END = 45.0
COAST = 450.0  # a lane may end this far from its port's label: Valua's is well inland
STRIDE = 4  # the planner's points are this many of the grid's apart

PORTS = {  # where the map's own name labels are
    "sailors": (670, 2800),
    "valua": (463, 4716),
    "gordo": (4000, 4200),
    "maramba": (-1777, 1953),
    "nasrad": (-3264, 3652),
    "dangral": (1600, 1885),
    "horteka": (5285, 670),
    "kings": (5546, 2118),
    "yafutoma": (-7160, 4215),
    "ryukan": (-7000, -3600),
}

# Port pairs asked for that no ordinary ship can sail: a wall, or a gap less than CLEAR to each side,
# lies between them (2026-12-24). `plan --blocked` tries them again.
BLOCKED = [("sailors", "gordo"), ("sailors", "maramba"), ("maramba", "nasrad"), ("valua", "dangral"), ("yafutoma", "ryukan")]

# name, what follows it in the lane file, heights along it, ports or a loop's (centre, radii, points)
# hidden-by: the world map script (murahune, the same in all sixteen a099 files) sets a flag to take one
# of the game's ships off the map, and clears it to bring it back, by the story's phase. 1496 to 1498
# are set until flag 0xCD (1498 until 0xDE), 1481 and 1483 (always together) from 0x13C on.
LANES = [
    ("sailors-valua", "valuan ships=4 wing=2 speed=1.0", (57,), ("sailors", "valua")),
    ("sailors-valua-traders", "trader ships=3 wing=2 speed=1.2", (18,), ("sailors", "valua")),
    ("horteka-kings", "ixataka ships=3 speed=0.9 hidden-by=1496", (45, 50), ("horteka", "kings")),
    ("nasrad-guard", "nasr-guard loop ships=3 wing=3 gap=38 speed=1.3 hidden-by=1481", (40,), ((-3247, 4139), (751, 602), 12)),
    ("yafutoma-loop", "yafutoma loop ships=2 wing=2 speed=1.0", (50,), ((-6580, 4080), (365, 620), 10)),
    ("pirate-isle-sky", "trader loop ships=3 speed=1.1", (45,), ((1700, -1600), (750, 250), 8)),  # a wall runs just north of the island
    # In place of the blocked ones: rounds inside one stretch of sky.
    ("sailors-round", "trader loop ships=4 wing=2 speed=1.1", (95,), ((968, 3345), (1017, 330), 12)),
    ("maramba-round", "nasr loop ships=4 wing=2 speed=1.0", (45,), ((-1691, 1586), (830, 556), 12)),
    ("gordo-round", "trader loop ships=2 speed=1.1", (45,), ((4276, 3889), (564, 615), 12)),
    # Short rounds by the ports, where the player comes and goes.
    ("sailors-port", "trader loop ships=3 speed=0.9", (95,), ((668, 2793), (226, 169), 8)),
    ("nasrad-port", "nasr loop ships=2 speed=0.9", (95,), ((-3649, 3654), (177, 142), 8)),
    ("maramba-port", "nasr loop ships=3 speed=0.9", (95,), ((-2077, 1803), (156, 302), 8)),
    ("gordo-port", "trader loop ships=2 speed=0.9", (95,), ((3997, 4186), (144, 200), 8)),
    ("dangral-port", "valuan loop ships=2 speed=0.9", (95,), ((1620, 1810), (154, 163), 8)),
    ("horteka-port", "ixataka loop ships=3 speed=0.9 hidden-by=1496", (95,), ((5239, 727), (351, 365), 8)),
    ("kings-port", "ixataka loop ships=2 speed=0.9 hidden-by=1498", (95,), ((5710, 1838), (158, 162), 8)),
    ("yafutoma-port", "yafutoma loop ships=3 speed=0.9", (95,), ((-6870, 4234), (142, 205), 8)),
    ("ryukan-port", "yafutoma loop ships=2 speed=0.9", (95,), ((-7016, -3580), (182, 180), 8)),
]


def make_grid(walls, islands):
    """Where a ship can't be at each height that WALLS has."""
    w, i = np.load(walls), np.load(islands)
    grid = {}
    for y in sorted(int(name[1:]) for name in w.files if name[0] == "t"):
        solid = np.isin(w[f"t{y}"], WALLS) | (np.abs(w[f"h{y}"] - y) > 1.5)
        grid[f"solid{y}"] = solid | (i["hi"] > y - HULL) & (i["lo"] < y + HULL)
    return grid


def at_heights(grid, low, high, made={}):
    """The grid for a ship anywhere from `low` to `high`: what it can't enter there, and how far every
    point is from the nearest of it, up to ROOMY, the world's wrap included."""
    levels = sorted(int(name[5:]) for name in grid)
    if low < levels[0] or high > levels[-1]:
        raise SystemExit(f"ships from {low:g} to {high:g} up, but the grid only goes from {levels[0]} to {levels[-1]}")
    used = tuple(levels[max(k for k, y in enumerate(levels) if y <= low) : min(k for k, y in enumerate(levels) if y >= high) + 1])
    if used not in made:
        solid = np.logical_or.reduce([grid[f"solid{y}"] for y in used])
        distance = np.where(solid, 0, ROOMY).astype(np.float32)
        reach = int(ROOMY / STEP)
        for dz in range(-reach, reach + 1):
            for dx in range(-reach, reach + 1):
                far = math.hypot(dx, dz) * STEP
                if 0 < far < ROOMY:
                    distance[np.roll(solid, (dz, dx), (0, 1)) & (distance > far)] = far
        made[used] = {"solid": solid, "off": distance}
    return made[used]


def room_for(rest):
    """How far from its lane a ship of it reaches to the side, with its hull."""
    said = dict(word.split("=") for word in rest.split() if "=" in word)
    if "loop" in rest.split():
        return ASIDE + int(said.get("wing", 1)) // 2 * float(said.get("gap", GAP)) + HULL
    return KEEP_RIGHT + ASIDE + HULL


def cell(x, z):
    return round((z + 7200) / STEP) % HIGH, round((x + 8400) / STEP) % WIDE


def off(grid, x, z):
    return float(grid["off"][cell(x, z)])


def walk(grid, start, goal, clear):
    """A* from `start` to within a step of `goal`, both x and z; the points on the way, not wrapped.
    With no way there, the way to the reachable point nearest it."""
    step = STEP * STRIDE

    def left(p):
        dx, dz = abs(p[0] - goal[0]) % 16800, abs(p[1] - goal[1]) % 14400
        return math.hypot(min(dx, 16800 - dx), min(dz, 14400 - dz))

    best = (left(start), start)
    cost, came, done = {start: 0.0}, {start: None}, set()
    heap = [(left(start), start)]
    while heap:
        _, at = heapq.heappop(heap)
        wrapped = cell(*at)
        if wrapped in done:
            continue
        done.add(wrapped)
        best = min(best, (left(at), at))
        if left(at) < step:
            break
        for dx, dz in ((1, 0), (-1, 0), (0, 1), (0, -1), (1, 1), (1, -1), (-1, 1), (-1, -1)):
            to = (at[0] + dx * step, at[1] + dz * step)
            room = off(grid, *to)
            if room < clear or off(grid, (at[0] + to[0]) / 2, (at[1] + to[1]) / 2) < clear:
                continue
            price = cost[at] + math.hypot(dx, dz) * step * (1 + max(0.0, 1 - room / ROOMY))
            if price < cost.get(to, math.inf):
                cost[to], came[to] = price, at
                heapq.heappush(heap, (price + left(to), to))
    way, at = [], best[1]
    while at is not None:
        way.append(at)
        at = came[at]
    return way[::-1]


def curve(points, closed):
    """The crate's centripetal Catmull-Rom curve through x and z, a point every 10 units or so."""
    p = [np.array(q, float) for q in points]
    n, out = len(p), []
    for leg in range(n if closed else n - 1):
        b, c = p[leg], p[(leg + 1) % n]
        a = p[leg - 1] if closed or leg > 0 else 2 * b - c
        d = p[(leg + 2) % n] if closed or leg + 2 < n else 2 * c - b
        t1 = max(math.sqrt(np.linalg.norm(b - a)), 1e-3)
        t2 = t1 + max(math.sqrt(np.linalg.norm(c - b)), 1e-3)
        t3 = t2 + max(math.sqrt(np.linalg.norm(d - c)), 1e-3)
        for t in np.linspace(t1, t2, max(2, int(np.linalg.norm(c - b) / 10))):
            e, f, g = a + (b - a) * t / t1, b + (c - b) * (t - t1) / (t2 - t1), c + (d - c) * (t - t2) / (t3 - t2)
            h, k = e + (f - e) * t / t2, f + (g - f) * (t - t1) / (t3 - t1)
            out.append(h + (k - h) * (t - t1) / (t2 - t1))
    return np.array(out)


def thin(grid, way, clear, closed):
    """As few of the way's points as leave the curve through them `clear` of everything; a loop
    keeps its shape."""

    def fits(points, closed=False):
        ends = [points[0], points[-1]]
        return all(
            off(grid, *q) >= clear or (not closed and min(math.dist(q, e) for e in ends) < 2 * CLEAR)
            for q in curve(points, closed)
        )

    keep, needed = list(way), set()
    while len(keep) > (4 if closed else 2):  # drop the points that bend the way least, while the curve fits
        bends = []
        for i in range(0 if closed else 1, len(keep) if closed else len(keep) - 1):
            a, b, c = keep[i - 1], keep[i], keep[(i + 1) % len(keep)]
            across = (c[0] - a[0]) * (b[1] - a[1]) - (c[1] - a[1]) * (b[0] - a[0])
            bend = abs(across) / max(math.dist(a, c), 1.0)
            if keep[i] not in needed and (not closed or bend < 60):
                bends.append((bend, i))
        if not bends:
            break
        _, i = min(bends)
        trial = keep[:i] + keep[i + 1 :]
        if fits(trial, closed):
            keep, needed = trial, set()
        else:
            needed.add(keep[i])
    return keep


def leave(grid, port, clear):
    """The points nearest a port with `clear` units round it, on the planner's lattice."""
    step = STEP * STRIDE
    around = [
        (port[0] + i * step, port[1] + j * step) for i in range(-25, 26) for j in range(-25, 26)
        if off(grid, port[0] + i * step, port[1] + j * step) >= clear
    ]
    return sorted(around, key=lambda p: math.dist(p, port))


def approach(grid, point, port):
    """From `point` straight at the port, as far as END allows."""
    a, b = np.array(point, float), np.array(port, float)
    way = (b - a) / max(np.linalg.norm(b - a), 1)
    while off(grid, *(a + way * 5)) >= END and np.linalg.norm(b - a) > END:
        a = a + way * 5
    return tuple(a)


def plan(grid, spec, clear=CLEAR):
    if isinstance(spec[0], str):
        a, b = PORTS[spec[0]], PORTS[spec[1]]
        for start in leave(grid, a, clear)[:400]:
            way = walk(grid, start, b, clear)
            if off_world(way[-1], b) < COAST:
                break
        else:
            raise SystemExit(f"no way from {spec[0]} to {spec[1]}")
        end = near(b, way[-1])
        way = [approach(grid, way[0], a), *way[1:-1], approach(grid, way[-1], end)]
        return thin(grid, way, clear, False)
    centre, radii, count = spec
    corners = []
    for i in range(count):
        angle = 2 * math.pi * i / count
        want = (centre[0] + radii[0] * math.cos(angle), centre[1] + radii[1] * math.sin(angle))
        corners.append(leave(grid, want, clear)[0])
    way = []
    for i, corner in enumerate(corners):
        to = corners[(i + 1) % count]
        if all(off(grid, *(np.array(corner) + (np.array(to) - corner) * t)) >= clear for t in np.linspace(0, 1, 50)):
            way.append(corner)  # nothing in the way
            continue
        leg = walk(grid, corner, to, clear)
        if math.dist(leg[-1], to) > 60:
            raise SystemExit(f"no way round {centre} past {corner}")
        way += leg[:-1]
    return thin(grid, way, clear, True)


def near(p, q):
    """The copy of p nearest q: the world wraps."""
    return p[0] + 16800 * round((q[0] - p[0]) / 16800), p[1] + 14400 * round((q[1] - p[1]) / 14400)


def off_world(p, q):
    return math.dist(p, near(q, p))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="what", required=True)
    make = sub.add_parser("grid")
    make.add_argument("walls")
    make.add_argument("islands")
    make.add_argument("--out", default=REPO / "build/traffic/grid.npz", type=Path)
    lay = sub.add_parser("plan")
    lay.add_argument("--grid", default=REPO / "build/traffic/grid.npz")
    lay.add_argument("--out", type=Path)
    lay.add_argument("--map", type=Path, help="write the lanes' curves here, for drawing (.npz)")
    lay.add_argument("--blocked", action="store_true", help="only say which BLOCKED pairs have a way now")
    args = parser.parse_args()
    if args.what == "grid":
        args.out.parent.mkdir(parents=True, exist_ok=True)
        np.savez_compressed(args.out, **make_grid(args.walls, args.islands))
        return
    grid = dict(np.load(args.grid))
    if args.blocked:
        for pair in BLOCKED:
            try:
                print(*pair, len(plan(at_heights(grid, 45 - STRAY, 45 + STRAY + CLIMB), pair)), "waypoints")
            except SystemExit as why:
                print(why)
        return
    text, laid = [], []
    for name, rest, heights, spec in LANES:
        try:
            here = at_heights(grid, min(heights) - STRAY, max(heights) + STRAY + CLIMB)
            points = plan(here, spec, max(CLEAR, room_for(rest)))
        except SystemExit as why:
            raise SystemExit(f"{name}: {why}")
        closed = not isinstance(spec[0], str)
        line = curve(points, closed)
        room = min(off(here, *q) for q in line)
        long = float(np.linalg.norm(np.diff(line, axis=0), axis=1).sum())
        print(f"{name}: {len(points)} waypoints, {long:.0f} units, never nearer than {room:.0f}", file=sys.stderr)
        text.append(f"\nlane {name} {rest}")
        for i, (x, z) in enumerate(points):
            y = heights[0] + (heights[-1] - heights[0]) * i / (len(points) - 1)
            text.append(f"  {x:.0f} {y:.0f} {z:.0f}")
        laid.append((name, rest.split()[0], line))
    if args.out:
        kept = [line for line in args.out.read_text().splitlines() if line.startswith("#")] if args.out.exists() else []
        args.out.write_text("\n".join(kept + text) + "\n")
    else:
        print("\n".join(text))
    if args.map:
        np.savez_compressed(args.map.with_suffix(".npz"), **{f"{n}|{k}": line for n, k, line in laid})


if __name__ == "__main__":
    main()
