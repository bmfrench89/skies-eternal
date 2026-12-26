"""The Moon Court, the battle stage of the Twin Dragon Pagoda's seven fights
(docs/twin-dragon-pagoda.md), as a Blender scene:

    blender -b --python moon_court.py -- PICTURES OUT.blend

PICTURES is where moon_court_textures.py put its pictures. build_court.py runs both, and turns
the scene into the stage's two files. To change the court by hand, open the .blend, and give
the saved one to build_court.py.

An eight-sided court on the roof of the pagoda, open to the sky. In its floor the twin dragons
chase the pearl. Red columns stand round it, joined by beams under a coping of blue tiles, with
paper lanterns between them and a rail at the edge. In the north the ring is open: there the
gold dragon and the silver one coil up the last two columns, and the Blue Moon hangs between
them. Past the eaves lies a sea of clouds, with islands floating over it and lit paper lanterns
drifting by.

The fighters stand within 75 units of the middle, and the camera that turns round them comes as
far as 150 from it, so what stands round the court stands 155 off and more. The attacks' own
cameras go farther now and then. For those it is four pieces, which step aside when the camera
is behind them: the south side, the north one, and the three sides each to the east and to the
west.

The pagoda's summit (summit.py) is the same court at the size one walks through, so it draws it with
the functions here; what they take besides the room is for that one.
"""

import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import Room, UP, WHITE, add, cuts, mul  # noqa: E402
from parts import column, dragon, hung_lantern  # noqa: E402

# A material: its picture (or colour), and how brightly it glows, if it does.
KINDS = {
    "flagstones": ("flags", None), "dressed stone": ("curb", None), "medallion": ("courtmedal", None),
    "inlay": ("band", None), "red lacquer": ("lacquer", None), "gilt": ("gilt", None), "iron": ("iron", None),
    "timber": ("timber", None), "roof tiles": ("rooftile", None), "dark": ((0.01, 0.011, 0.014), None),
    "banner": ("banner", None), "white paper": ((0.72, 0.70, 0.64), None),
    "gold scales": ("goldscales", None), "silver scales": ("silverscales", None),
    "gold eye": ((1.0, 0.42, 0.05), 1.0), "silver eye": ((0.35, 0.75, 1.0), 1.0),
    "paper lantern": ("lantern", 1.0), "lit paper": ("paper", 1.0), "rock": ("crag", None),
    "night": ("white", 1.0), "sea of clouds": ("cloudsea", 1.0), "moon": ("moon", 1.0),
    "wisps": ("wisps", 1.0, "additive"), "far clouds": ("bank", 1.0, "additive"), "halo": ("halo", 1.0, "additive"),
    "star": ("star", 1.0, "additive"),
}
MOONLIGHT = (0.50, 0.68, 1.0)
STONE = (0.74, 0.88, 1.0)                   # what makes the hall's warm flagstones cool

SIDE = math.tan(math.radians(22.5))         # half a side's length, for a court that reaches 1 to it
CORNER = 1.0 / math.cos(math.radians(22.5))
MEDALLION, INLAY, FILL, PALE, FLAGS, BAND, KERB, EDGE = 36.0, 43.0, 53.0, 56.0, 116.0, 125.0, 153.0, 168.0
STEP = 1.4                                  # the kerb's height
STRIP = 1.5                                 # half the width of the stone lines to the corners
# How far a side stands from the middle, how far the columns do, at the corners, and half how
# wide a side is.
WALL = 160.0
COLUMNS, HALF = WALL * CORNER, WALL * SIDE
SIZE = 2.05                                 # how much bigger than the hall's columns they are
TIE, TOP = 65.0, 38.6 * SIZE + STEP         # the beams that join them
EAVE = 210.0
SEA, SEA_FAR, SKY_FAR = -72.0, 610.0, 600.0
MOON_AT = 17.0                              # degrees over the horizon, in the north
# Which piece each of the eight sides is of, from the south eastward.
PIECES = ("south", "east", "east", "east", "north", "west", "west", "west")


def shown(r, g, b):
    """A colour as it is on the screen, as Blender counts it."""
    return tuple(c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4 for c in (r, g, b))


def blend(a, b, t):
    return tuple(x + (y - x) * t for x, y in zip(a, b))


# --- the floor ---------------------------------------------------------------------------------------


def ring(m, r0, r1, sides, material, around, y=0.0):
    """A level ring with a picture going round it, its v up toward the middle."""
    for k in range(sides):
        a, b = (2 * math.pi * n / sides for n in (k, k + 1))
        corners = ((r1, a, 0.0), (r1, b, 0.0), (r0, b, 1.0), (r0, a, 1.0))
        m.face([(r * math.sin(t), y, r * math.cos(t)) for r, t, _ in corners],
               [(around * t / (2 * math.pi), v) for _, t, v in corners], material)


def paving(m, k, near, far, material, tile, step=10.0, y=0.0, tint=WHITE, across=None):
    """Side k's part of an eight-sided ring of floor, from `near` to `far` of the middle, clear
    of the stone lines to the corners. Its picture lies in rows along the side, or, `across`
    units high, once from one edge to the other."""
    spare = STRIP * CORNER
    rows = cuts(near, far, 1000.0 if across else step)
    count = max(1, round(2 * far * SIDE / step))
    with m.placed(yaw=45.0 * k):
        for z0, z1 in zip(rows, rows[1:]):
            for i in range(count):
                corners = []
                for f, z in ((i, z1), (i + 1, z1), (i + 1, z0), (i, z0)):
                    x = (2 * f / count - 1) * (z * SIDE - spare)
                    corners.append(((x, y, z), (x / tile, (far - z) / across if across else -z / tile)))
                m.face([p for p, _ in corners], [uv for _, uv in corners], material, tint)


def floor(room, leave=()):
    """The court's floor; `leave` are the sides whose outermost stones somebody else lays."""
    m = room.mesh("floor")
    with m.placed(pitch=-90.0):
        m.roundel(MEDALLION, 48, "medallion", rings=4)
    ring(m, MEDALLION, INLAY, 48, "inlay", 8)
    dark = mul(STONE, 0.55)
    for k in range(8):
        with m.placed(yaw=45.0 * k):            # from the round to the eight-sided
            for i in range(6):
                a, b = (math.radians(-22.5 + 7.5 * n) for n in (i, i + 1))
                corners = [(FILL * math.tan(a), FILL), (FILL * math.tan(b), FILL),
                           (INLAY * math.sin(b), INLAY * math.cos(b)),
                           (INLAY * math.sin(a), INLAY * math.cos(a))]
                m.face([(x, 0.0, z) for x, z in corners], [(x / 32.0, -z / 32.0) for x, z in corners], "flagstones",
                       dark)
        paving(m, k, FILL, PALE, "dressed stone", 12.0, across=6.0, tint=STONE)
        paving(m, k, PALE, FLAGS, "flagstones", 32.0, tint=STONE)
        paving(m, k, FLAGS, BAND, "inlay", 36.0, across=BAND - FLAGS)
        if k not in leave:
            paving(m, k, BAND, KERB, "flagstones", 32.0, step=14.0, tint=dark)
        with m.placed(yaw=45.0 * k + 22.5):     # a stone line to the corner
            ends = [r * CORNER for r in (FILL, *cuts(PALE, KERB, 11.0))]
            for r0, r1 in zip(ends, ends[1:]):
                back = STRIP * SIDE
                shape = [(-STRIP, r1 - back), (0.0, r1), (STRIP, r1 - back),
                         (STRIP, r0 - back), (0.0, r0), (-STRIP, r0 - back)]
                m.face([(x, 0.0, z) for x, z in shape], [(z / 12.0, x / 12.0 + 0.5) for x, z in shape],
                       "dressed stone", STONE)

    if not leave:
        m = room.mesh("under the floor")    # so that no light shows between two stones
        m.says = {"detail": 0.0}
        m.face([(KERB * CORNER * math.sin(math.radians(a)), -0.5, KERB * CORNER * math.cos(math.radians(a)))
                for a in (22.5 + 45.0 * k for k in range(8))], None, "dark")

    m = room.mesh("kerb")
    for k in range(8):
        with m.placed(yaw=45.0 * k):
            places = [f / 10 * 2 - 1 for f in range(11)]
            for a, b in zip(places, places[1:]):
                def at(f, z, y):
                    return (f * z * SIDE, y, z), (f * z * SIDE / 16.0, y / 8.0 - z / 12.0)

                for corners in ([at(b, KERB, 0.0), at(a, KERB, 0.0), at(a, KERB, STEP), at(b, KERB, STEP)],
                                [at(a, EDGE, STEP), at(b, EDGE, STEP), at(b, KERB, STEP), at(a, KERB, STEP)],
                                [at(a, EDGE, -3.0), at(b, EDGE, -3.0), at(b, EDGE, STEP), at(a, EDGE, STEP)]):
                    m.face([p for p, _ in corners], [uv for _, uv in corners], "dressed stone")


# --- what stands round it ---------------------------------------------------------------------------


def side_mesh(room, k, what):
    """The object that a part of side k belongs to."""
    m = room.mesh(f"{PIECES[k]} {what}")
    m.says = {"piece": PIECES[k], "side": PIECES[k], "plane": WALL}
    return m


def rail(room, sides=range(8)):
    """The low rail at the edge: posts with gilt caps, and three bars between the columns."""
    half = HALF - 5.0
    for k in sides:
        m = side_mesh(room, k, "rail")
        m.says = {**m.says, "detail": 50.0}
        with m.placed(yaw=45.0 * k):
            for n in range(7):
                with m.placed((half * (n - 3) / 3.55, STEP, WALL)):
                    m.box(-1.05, 1.05, 0.0, 13.6, -1.05, 1.05, "red lacquer", tile=8.0, faces="nsew", step=20.0)
                    m.lathe([(1.35, 13.6), (0.85, 14.4), (1.5, 16.2), (0.0, 18.8)], 6, "gilt", around=1.0, tile=6.0)
            for low, high, deep in ((1.6, 2.8, 0.6), (6.4, 7.4, 0.5), (11.4, 12.7, 0.75)):
                m.box(-half, half, STEP + low, STEP + high, WALL - deep, WALL + deep, "red lacquer", tile=8.0,
                      faces="nstb", step=50.0)


def crown(room, dragons=True):
    """The columns, the beams that join them, and the coping of tiles on the beams. In the north
    there are none, and those next to it end past the dragons' columns."""
    wide, low, high = 7.2, TOP + 4.6, TOP + 8.8
    for k in (0, 1, 2, 3, 5, 6, 7):
        m = side_mesh(room, k, "beams")
        m.shadow = False        # their shadow would lie on the stones like dirt, with only the lanterns' light in it
        ends = [HALF + 9.0 if k == free else None for free in (5, 3)]
        x0, x1 = -(ends[0] or HALF), ends[1] or HALF
        caps = "w" * (k == 5) + "e" * (k == 3)
        with m.placed(yaw=45.0 * k):
            m.box(x0, x1, TIE, TIE + 4.6, WALL - 1.8, WALL + 1.8, "red lacquer", tile=12.0, faces="nstb" + caps,
                  step=15.0)
            m.box(x0, x1, TOP, TOP + 4.6, WALL - 2.6, WALL + 2.6, "timber", tile=16.0, faces="nsb" + caps, step=15.0)
            for x in (-HALF / 3, HALF / 3):
                m.box(x - 1.5, x + 1.5, TIE + 4.6, TOP, WALL - 1.3, WALL + 1.3, "red lacquer", tile=8.0, faces="nsew",
                      step=20.0)

            def across(f, z):           # the coping meets the next one's at the corner, or ends there
                far = ends[f > 0]
                return f * (z * SIDE if far is None else far)

            for i in range(8):
                f0, f1 = i / 4 - 1, (i + 1) / 4 - 1
                for z0, z1 in ((WALL - wide, WALL), (WALL + wide, WALL)):
                    corners = [((across(f0, z0), low, z0), 0.0), ((across(f1, z0), low, z0), 0.0),
                               ((across(f1, z1), high, z1), 0.45), ((across(f0, z1), high, z1), 0.45)]
                    if z0 < z1:
                        corners.reverse()
                    m.face([p for p, _ in corners], [(p[0] / 16.0, v) for p, v in corners], "roof tiles")
            m.box(x0, x1, high - 0.6, high + 1.2, WALL - 1.0, WALL + 1.0, "roof tiles", tile=8.0, faces="nst" + caps,
                  step=30.0)
            for x, way in ((x0, -1), (x1, 1)):
                if way * x > HALF:      # the gable at a free end
                    gable = [(x, low, WALL + wide * way), (x, low, WALL - wide * way), (x, high, WALL)]
                    m.face(gable, [(0.0, 0.0), (1.0, 0.0), (0.5, 0.4)], "gilt")
    for k in (0, 2, 4, 6):
        m = side_mesh(room, k, "columns")
        if k == 4:              # the moon stands behind them: their shadows would reach the middle of the floor
            m.shadow = False
        for turn in (-22.5, 22.5):
            a = math.radians(45.0 * k + turn)
            x, z = COLUMNS * math.sin(a), COLUMNS * math.cos(a)
            with m.placed((x, STEP, z), scale=SIZE):
                with m.placed(yaw=45.0 * k + turn):
                    column(m, 0.0, 0.0, head="nsewbt")
                if k == 4 and dragons:
                    dragon(m, 1 if x < 0 else -1, "gold" if x < 0 else "silver", stout=1.4)
            with m.placed((x, high + 0.5, z), scale=SIZE / 1.75):
                m.lathe([(3.2, -1.0), (3.2, 1.2), (1.9, 2.4), (3.4, 5.2), (2.6, 8.0), (0.0, 12.5)], 8, "gilt",
                        around=2.0, tile=8.0)


def lanterns(room, sides=(0, 1, 2, 3, 5, 6, 7), banners=(2, 6)):
    for k in sides:
        m = side_mesh(room, k, "lanterns")
        a = math.radians(45.0 * k)
        for x in (0.0,) if k % 2 else (-31.0, 31.0):
            place = (WALL * math.sin(a) + x * math.cos(a), TIE - 13.5, WALL * math.cos(a) - x * math.sin(a))
            hung_lantern(room, *place, TIE, watts=64000.0, scale=2.0, mesh=m.name)
    for k in banners:                       # a long banner between them
        m = side_mesh(room, k, "banner")
        with m.placed(yaw=45.0 * k):
            m.sheet((8.75, TIE - 36.2, WALL), (-1, 0, 0), UP, [0.0, 8.75, 17.5], cuts(0.0, 35.0, 12.0), "banner",
                    whole=(0, 0, 1, 1))
            m.box(-10.2, 10.2, TIE - 1.2, TIE, WALL - 0.7, WALL + 0.7, "gilt", tile=8.0, faces="nsewb")


def roof(room):
    """The pagoda's own roof below the court, its eaves turned up at the corners."""
    m = room.mesh("roof")
    slope = [(EDGE, -3.0), (EDGE + 13.0, -9.0), (EDGE + 27.0, -13.5), (EAVE, -16.0)]
    run = [0.0]
    for p, q in zip(slope, slope[1:]):
        run.append(run[-1] + math.dist(p, q))

    def height(f, z, y):
        return y + 10.0 * abs(f) ** 4 * ((z - EDGE) / (EAVE - EDGE)) ** 2

    for k in range(8):
        with m.placed(yaw=45.0 * k):
            count = 10
            for i in range(count):
                f0, f1 = 2 * i / count - 1, 2 * (i + 1) / count - 1
                for (z0, y0), (z1, y1), s0, s1 in zip(slope, slope[1:], run, run[1:]):
                    corners = [(f0, z1, y1, s1), (f1, z1, y1, s1), (f1, z0, y0, s0), (f0, z0, y0, s0)]
                    m.face([(f * z * SIDE, height(f, z, y), z) for f, z, y, _ in corners],
                           [(f * z * SIDE / 16.0, (run[-1] - s) / 16.0) for f, z, _, s in corners],
                           "roof tiles", smooth=True)
        with m.placed(yaw=45.0 * k + 22.5):     # the ridge to the corner, and its gilt horn
            path = [(0.0, height(1.0, z, y) + 1.0, z * CORNER) for z, y in slope]
            m.tube(path, [1.9] * len(path), 6, "roof tiles", around=1.0, tile=8.0)
            tip = path[-1]
            m.tube([add(tip, (0.0, -0.4, -1.5)), add(tip, (0.0, 1.0, 3.0)), add(tip, (0.0, 5.0, 6.0)),
                    add(tip, (0.0, 11.0, 6.4))],
                   [2.3, 2.0, 1.3, 0.0], 6, "gilt", around=1.0, tile=8.0)


# --- the sky -----------------------------------------------------------------------------------------


def toward(high, round_, far=1.0):
    """The place `high` degrees over the horizon and `round_` from the north toward the east."""
    h, a = math.radians(high), math.radians(round_)
    return far * math.cos(h) * math.sin(a), far * math.sin(h), -far * math.cos(h) * math.cos(a)


def night(high, round_, moon=MOON_AT):
    """The sky's colour there, as it shows on the screen."""
    bands = ((-20.0, (0.27, 0.38, 0.66)), (-6.0, (0.29, 0.41, 0.70)), (4.0, (0.22, 0.33, 0.62)),
             (16.0, (0.13, 0.20, 0.45)),
             (38.0, (0.065, 0.10, 0.27)), (90.0, (0.025, 0.035, 0.13)))
    for (h0, c0), (h1, c1) in zip(bands, bands[1:]):
        if high <= h1:
            colour = blend(c0, c1, max(0.0, (high - h0) / (h1 - h0)))
            break
    a, b = toward(high, round_), toward(moon, 0.0)
    off = math.degrees(math.acos(max(-1.0, min(1.0, sum(p * q for p, q in zip(a, b))))))
    near = math.exp(-(off / 42.0) ** 2)
    return add(colour, mul((0.06, 0.12, 0.22), near))


def sky(room, moon=MOON_AT):
    """The night round it all, with the moon so high in the north. What is added to the picture hides
    what is drawn behind it later, so of those things the nearer ones stand well before the farther."""
    unlit = {"piece": "sky", "sky": 1}
    m = room.mesh("night sky")
    m.says, m.shadow = unlit, False
    levels, sides = (-20.0, -10.0, -3.0, 4.0, 11.0, 19.0, 29.0, 42.0, 60.0, 90.0), 28
    for h0, h1 in zip(levels, levels[1:]):
        for k in range(sides):
            a, b = 360.0 * k / sides, 360.0 * (k + 1) / sides
            corners = [(h0, a), (h0, b), (h1, b), (h1, a)]
            m.face([toward(h, r, SKY_FAR) for h, r in corners], None, "night",
                   [shown(*night(h, r, moon)) for h, r in corners])

    m = room.mesh("moon")
    m.says, m.shadow = unlit, False
    with m.placed(toward(moon, 0.0, 520.0), pitch=moon):
        m.roundel(58.0, 36, "moon")
    m = room.mesh("moonshine")
    m.says, m.air = unlit, True
    with m.placed(toward(moon, 0.0, 526.0), pitch=moon):
        m.roundel(180.0, 24, "halo", shown(0.42, 0.56, 0.92), rings=2)

    m = room.mesh("stars")
    m.says, m.air = unlit, True
    rng = random.Random(4600)
    for _ in range(250):
        high, round_ = math.degrees(math.asin(rng.uniform(0.10, 0.99))), rng.uniform(-180.0, 180.0)
        size = 1.8 + 3.2 * rng.random() ** 3
        if math.dist(toward(high, round_), toward(moon, 0.0)) < 0.36:
            continue
        tint = rng.choice(((1.0, 1.0, 1.0), (0.75, 0.85, 1.0), (1.0, 0.92, 0.75)))
        with m.placed(toward(high, round_, 550.0), yaw=-round_, pitch=high, roll=rng.uniform(0.0, 90.0)):
            m.sheet((-size, -size, 0.0), (1, 0, 0), UP, [0.0, 2 * size], [0.0, 2 * size], "star", whole=(0, 0, 1, 1),
                    tint=mul(tint, rng.uniform(0.35, 1.0)))

    m = room.mesh("milky way")
    m.says, m.air = unlit, True
    steps = 18
    with m.placed(yaw=62.0, roll=34.0):
        for i in range(steps):
            for j in range(4):
                corners = [(i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)]
                points, uvs, tints = [], [], []
                for a, b in corners:
                    along, up = math.radians(12.0 + 156.0 * a / steps), math.radians(7.5 * (b - 2))
                    points.append(mul((-math.cos(up) * math.cos(along), math.cos(up) * math.sin(along), math.sin(up)),
                                      545.0))
                    uvs.append((a / 6.0, b / 4.0))
                    tints.append(mul((0.50, 0.52, 0.85),
                                     math.sin(math.pi * a / steps) ** 0.7 * (1 - abs(b - 2) / 2) * 1.0))
                m.face(points, uvs, "wisps", tints)

    m = room.mesh("far clouds")
    m.says, m.air = unlit, True
    sides, low, high = 32, -88.0, 144.0
    for k in range(sides):
        a, b = 360.0 * k / sides, 360.0 * (k + 1) / sides
        corners = [(a, low, 0.0), (b, low, 0.0), (b, high, 1.0), (a, high, 1.0)]
        m.face([add(toward(0.0, r, 570.0), (0.0, y, 0.0)) for r, y, _ in corners],
               [(r / 90.0, v) for r, _, v in corners], "far clouds",
               [mul((0.85, 0.90, 1.0), 0.45 + 0.55 * math.cos(math.radians(r / 2)) ** 4) for r, _, _ in corners])


def sea(room):
    """Two sheets of cloud under the court, which turn at different speeds."""
    m = room.mesh("sea of clouds")
    m.says, m.shadow = {"piece": "sea", "sky": 1, "turn": -600.0}, False
    haze = shown(0.29, 0.41, 0.70)
    rings = (0.0, 140.0, 260.0, 380.0, 480.0, 550.0, SEA_FAR)
    sides = 28
    for r0, r1 in zip(rings, rings[1:]):
        for k in range(sides):
            a, b = 360.0 * k / sides, 360.0 * (k + 1) / sides
            corners = [(r1, a), (r1, b), (r0, b), (r0, a)][::-1]
            points = [add(toward(0.0, t, r), (0.0, SEA, 0.0)) for r, t in corners]
            tints = [blend(shown(0.70, 0.78, 0.92), haze, max(0.0, (r - 300.0) / (SEA_FAR - 300.0)) ** 1.5)
                     for r, _ in corners]
            m.face(points, [(p[0] / 290.0, p[2] / 290.0) for p in points], "sea of clouds", tints)
    m = room.mesh("wisps")
    m.says, m.air = {"piece": "wisps", "sky": 1, "turn": -360.0}, True
    rings = (150.0, 230.0, 330.0, 440.0)
    for (r0, r1), (s0, s1) in zip(zip(rings, rings[1:]), ((0.0, 1.0), (1.0, 0.8), (0.8, 0.0))):
        for k in range(24):
            a, b = 15.0 * k, 15.0 * (k + 1)
            corners = [(r1, a, s1), (r1, b, s1), (r0, b, s0), (r0, a, s0)][::-1]
            points = [add(toward(0.0, t, r), (0.0, SEA + 26.0, 0.0)) for r, t, _ in corners]
            m.face(points, [(p[0] / 260.0, p[2] / 260.0) for p in points], "wisps",
                   [mul((0.8, 0.9, 1.0), s) for _, _, s in corners])


# --- far things --------------------------------------------------------------------------------------


def rock(m, place, size, rng, sides=9):
    """A lump of land that floats: rock below, grass above."""
    profile = ((0.0, -1.15), (0.20, -1.0), (0.42, -0.66), (0.70, -0.36), (0.94, -0.13), (1.0, 0.0), (0.78, 0.08),
               (0.40, 0.15),
               (0.0, 0.18))
    shape = [1.0 + rng.uniform(-0.18, 0.18) for _ in range(sides)]
    points = []
    for j, (r, y) in enumerate(profile):
        points.append([])
        for k in range(sides):
            a, wild = 2 * math.pi * k / sides, shape[k] * (1.0 + (rng.uniform(-0.20, 0.20) if 0 < j < 5 else 0.0))
            points[j].append(add(place,
                                 mul((r * wild * math.sin(a), y * (rng.uniform(0.86, 1.14) if 0 < j < 5 else 1.0),
                                             r * wild * math.cos(a)), size)))
    for j in range(len(profile) - 1):
        for k in range(sides):
            corners = [(j, k), (j, k + 1), (j + 1, k + 1), (j + 1, k)]
            m.face([points[a][b % sides] for a, b in corners], [(b * 3.0 / sides, a * 0.4) for a, b in corners],
                   "rock",
                   (0.16, 0.36, 0.24) if j >= 4 else (0.42, 0.42, 0.52), smooth=j < 4)


def island(m, place, size, seed):
    """An island: a great rock and two smaller ones grown together, with a few pines."""
    rng = random.Random(seed)
    rock(m, place, size, rng)
    for _ in range(2):
        a = rng.uniform(0.0, 2 * math.pi)
        rock(m, add(place, mul((0.95 * math.cos(a), rng.uniform(-0.16, 0.0), 0.95 * math.sin(a)), size)),
             size * rng.uniform(0.38, 0.56), rng, sides=6)
    for _ in range(6):
        a, r = rng.uniform(0.0, 2 * math.pi), rng.uniform(0.45, 0.85)
        with m.placed(add(place, mul((r * math.cos(a), 0.18 * (1 - r), r * math.sin(a)), size)),
                      scale=size * rng.uniform(0.7, 1.15)):
            for y, w in ((0.03, 0.13), (0.14, 0.10)):
                m.lathe([(w, y), (0.0, y + 0.24)], 5, "rock", tile=1.0, tint=(0.05, 0.17, 0.11), smooth=False)


def far_tower(m, place, size):
    """A small pagoda far away, its windows lit."""
    with m.placed(place, yaw=20.0, scale=size):
        y = 0.0
        for n in range(3):
            w = 1.0 - 0.22 * n
            m.box(-0.72 * w, 0.72 * w, y, y + 0.8, -0.72 * w, 0.72 * w, "lit paper", faces="nsew", step=99.0,
                  whole=(0, 0, 1, 1),
                  grain=False, tint=(1.0, 0.72, 0.42))
            m.lathe([(1.55 * w * 1.414, y + 0.72), (0.62 * w * 1.414, y + 1.15), (0.0, y + (1.18 if n < 2 else 2.4))],
                    4, "roof tiles",
                    around=4.0, tile=1.0, smooth=False, turn=45.0)
            y += 1.15


def far_things(room):
    m = room.mesh("islands")
    m.says = {"piece": "islands", "sky": 1}
    for k, (round_, far, y, size) in enumerate((
            (-36.0, 480.0, -6.0, 50.0), (48.0, 430.0, -30.0, 38.0), (128.0, 440.0, -18.0, 46.0),
            (-100.0, 400.0, -30.0, 34.0), (-158.0, 500.0, -4.0, 44.0))):
        place = add(toward(0.0, round_, far), (0.0, y, 0.0))
        island(m, place, size, 11 + k)
        if k in (0, 2):
            far_tower(m, add(place, (0.0, size * 0.13, 0.0)), size * 0.30)

    for n, (turn, bob) in enumerate(((700.0, (5.0, 11.0)), (-1000.0, (4.0, 8.0)))):
        m = room.mesh(f"drifting lanterns {n + 1}")
        m.says, m.shadow = {"piece": f"drifting {n + 1}", "sky": 1, "turn": turn, "bob": bob}, False
        rng = random.Random(70 + n)
        for k in range(9):
            place = add(toward(0.0, 40.0 * k + rng.uniform(-14.0, 14.0), rng.uniform(245.0, 350.0)),
                        (0.0, rng.uniform(4.0, 96.0), 0.0))
            tint = rng.choice(((1.0, 0.62, 0.30), (1.0, 0.72, 0.42), (1.0, 0.55, 0.32)))
            with m.placed(place, yaw=rng.uniform(0.0, 90.0), scale=rng.uniform(1.6, 2.5)):
                m.lathe([(1.5, -2.6), (2.3, 0.2), (2.1, 2.2), (0.0, 3.0)], 6, "lit paper", around=3.0, tile=6.0,
                        tint=tint, smooth=True)
                m.lathe([(0.0, -2.5), (1.5, -2.6)], 6, "lit paper", around=1.0, tile=6.0, tint=(1.0, 0.9, 0.7),
                        smooth=False)


def lights(room):
    room.sun("moonlight", (14.0, 170.0, -150.0), (0.0, 0.0, 0.0), 2.6, MOONLIGHT, wide=6.0)
    room.lamp("dim light", (0.0, 110.0, 20.0), 45000.0, (0.75, 0.80, 1.0), size=30.0, shadow=False)
    room.light((0.0, 60.0, 0.0), (-0.4, -0.8, -0.45), (0.42, 0.44, 0.50))


def main(pictures, out):
    room = Room(pictures, KINDS)
    for part in (floor, rail, crown, lanterns, roof, sky, sea, far_things, lights):
        part(room)
    room.camera("from behind the party", (0.0, 34.0, 112.0), (0.0, 26.0, 0.0))
    room.save(out)
    print(f"wrote {out}: {sum(len(m.points) for m in room.meshes.values())} points, "
          f"{sum(len(m.faces) for m in room.meshes.values())} faces in {len(room.meshes)} objects")


if __name__ == "__main__":
    main(*(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]))
