"""Draws the pagoda's dock (room 362a) in Blender and saves it as an ordinary .blend to go on with by hand
(docs/twin-dragon-pagoda.md, slice 6).

    python tools/mods/twin_dragon_pagoda/build_rooms.py --blender <blender> a [--write]

runs this inside Blender (`blender -b -P dock.py -- PICTURES OUT.blend`; a Python with the bpy module does as
well) and makes the game's file of it.

The ship lies in the south, on its lines, with its gangway at the end of a pier. The pier leads under a torii
of white stone onto a rock that floats in the clouds, and from there the long stair goes up to the Great Gate
at the foot of the pagoda. Over the pagoda's roof stands a storm until the twins have fallen; the room's
script shows it, and the light of the round stone that leads to the summit after them.
"""

import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import moon_court as court  # noqa: E402
import summit  # noqa: E402
from floor_one import dim, ring_floor  # noqa: E402
from floor_three import LIGHTNING, PALE, flash  # noqa: E402
from floor_two import balustrade, stands, streamer  # noqa: E402
from gen_rooms import CLEAR_SHINE, STORM_SKY  # noqa: E402
from kit import UP, WHITE, Matrix, Room, add, cuts, mul  # noqa: E402
from parts import boulder, own, pool, rail, tree  # noqa: E402
from summit import Scaled, round_stone  # noqa: E402

KINDS = {**summit.KINDS, "hull": ("hull", None), "porthole": ("porthole", 1.0), "great gate": ("gate", None),
         "white stone": ("plaster", None), "far paper": ("shoji", 0.75)}
WHITE_STONE = (1.05, 1.10, 1.20)
NIGHT_STONE = (0.62, 0.72, 0.92)
MOON_HIGH, MOON_ROUND = 13.0, 33.0          # degrees over the horizon, and from the north toward the east
SCALE = 330.0 / court.SKY_FAR
MIDDLE, LAND = -10.0, 44.0                  # the rock's middle (z), and how far from it one can walk
PIER, PIER_N, PIER_S = 11.0, 35.7, 116.0    # half the pier's width, and its ends
TORII = 27.0
STAIR, STAIR_S, STAIR_N, STAIR_Y = 12.0, -51.0, -121.0, 27.0
FRONT = -134.0                              # the pagoda's south face
SHIP_Z, BEAM, DECK = 166.0, 31.0, 16.5      # the ship's middle line, half its width, its deck's height
STONE, TABLET = (30.0, -8.0), (-30.0, -8.0)
BOLLARD = (8.4, 92.0)


# --- the sky -------------------------------------------------------------------------------------------


def the_night(room):
    """The Moon Court's sky, sea of clouds and islands, turned so that the moon stands beside the pagoda."""
    turned = Matrix.Rotation(math.radians(-MOON_ROUND), 4, "Y")

    class Turned(Scaled):
        def mesh(self, name):
            m = super().mesh(name)
            m.matrix = turned @ m.matrix
            return m

    names = {"moon": "night sky", "drifting lanterns 1": "night sky", "drifting lanterns 2": "night sky",
             "sea of clouds": "night sky", "stars": "night shine", "milky way": "night shine",
             "moonshine": "night shine", "far clouds": "night shine", "wisps": "night shine"}
    small = Turned(room, SCALE, names)
    court.sky(small, moon=MOON_HIGH)
    court.sea(small)
    court.far_things(small)
    for name in ("night sky", "night shine", "islands"):
        m = room.mesh(name)
        m.matrix, m.says, m.shadow = Matrix.Identity(4), {"detail": 0.0}, name == "islands"
    room.mesh("night shine").air = True
    summit.dimmed(room, ("night sky", "night shine"))


def puff(m, at, size, rng):
    """A swell of cloud: dark under it, and paler above and toward the moon."""
    round_, up, turn = 12, 8, rng.uniform(0.0, 6.0)
    moon = (0.62, 0.55, 0.30)
    rings = []
    for j in range(up + 1):
        h = math.pi * (j / up - 0.5)
        rings.append([])
        for k in range(round_):
            a = 2 * math.pi * k / round_
            way = (math.cos(h) * math.sin(a), math.sin(h), math.cos(h) * math.cos(a))
            r = size * (1.0 + 0.05 * math.sin(3 * a + turn) * math.cos(h) + 0.03 * math.sin(4 * a + 4 * h + turn))
            spot = add(at, (r * way[0], 0.74 * r * way[1], r * way[2]))
            light = max(0.0, 0.35 * way[1] + 0.65 * sum(p * q for p, q in zip(way, moon))) ** 1.6
            high = min(1.0, max(0.0, (spot[1] - 112.0) / 60.0))
            rings[j].append((spot, add(mul((0.010, 0.014, 0.040), 1.0 + 2.0 * high),
                                       mul((0.22, 0.30, 0.66), light * (0.10 + 0.90 * high)))))
    for j in range(up):
        for k in range(round_):
            corners = [(j, k), (j, k + 1), (j + 1, k + 1), (j + 1, k)]
            spots = [rings[p][q % round_] for p, q in corners]
            m.face([p for p, _ in spots], [((p[0] + 0.7 * p[2]) / 110.0, p[1] / 80.0) for p, _ in spots],
                   "sea of clouds", [c for _, c in spots], smooth=True)


def the_storm(room):
    """What goes on over the roof: a thunderhead that hides the pagoda's top, and lightning in it."""
    heavy = own(room, "storm over the roof", STORM_SKY)
    heavy.air = True
    heavy.says["detail"] = 0.0
    rng = random.Random(5006)
    middle = (0.0, 0.0, FRONT - 44.0)
    for r, y, count, size in ((30.0, 124.0, 7, 19.0), (62.0, 128.0, 13, 17.0), (84.0, 138.0, 15, 19.0),
                              (58.0, 150.0, 9, 28.0), (20.0, 166.0, 4, 30.0)):
        for k in range(count):
            a = 2 * math.pi * (k + rng.uniform(-0.2, 0.2)) / count
            if math.cos(a) < -0.3:                                      # nobody sees its far side
                continue
            puff(heavy, add(middle, (1.25 * r * math.sin(a), y + rng.uniform(-3.0, 4.0), r * math.cos(a))),
                 size * rng.uniform(0.8, 1.15), rng)
    lit = flash(room)
    with lit.placed((0.0, 126.0, FRONT + 72.0), pitch=-14.0):
        lit.roundel(84.0, 20, "glow", (0.30, 0.38, 0.66))
    for x, z, turn, long in ((-41.0, FRONT + 4.0, 10.0, 66.0), (52.0, FRONT - 20.0, -8.0, 84.0)):
        with lit.placed((x, 122.0, z), roll=turn):
            lit.sheet((-9.0, -long, 0.0), (1, 0, 0), UP, [0.0, 18.0], [0.0, long], "bolt", whole=(0, 0, 1, 1),
                      tint=(0.8, 0.85, 1.0))
    pool(lit, 0.0, 0.0, MIDDLE, 70.0, mul(LIGHTNING, 0.16))


# --- the rock and what stands on it -----------------------------------------------------------------------


def crag(m, middle, profile, sides, rng, tint, turn=0.0, wild=0.12, wide=1.0):
    """A rock from the bottom up: `profile` is (radius, y), its last two exact and the others up to so `wild`,
    and it is so much as `wide` as it is long."""
    rings = []
    for j, (r, y) in enumerate(profile):
        off = 0.0 if j >= len(profile) - 2 else wild
        rings.append([])
        for k in range(sides):
            a = 2 * math.pi * k / sides + math.radians(turn)
            out = r * (1.0 + rng.uniform(-off, off))
            rings[j].append(add(middle, (wide * out * math.sin(a), y + 25.0 * rng.uniform(-off, off),
                                         out * math.cos(a))))
    for j in range(len(rings) - 1):
        for k in range(sides):
            corners = [(j, k), (j, k + 1), (j + 1, k + 1), (j + 1, k)]
            m.face([rings[p][q % sides] for p, q in corners],
                   [(q * 6.0 / sides, rings[p][q % sides][1] / 30.0) for p, q in corners], "rock",
                   mul(tint, rng.uniform(0.85, 1.12)))


def land(room, rng):
    """The floating rock with its paved floor, and the greater one behind it the pagoda stands on."""
    m = room.mesh("floor")
    with m.placed((0.0, 0.0, MIDDLE)):
        for r0, r1 in zip((0.0, 9.0, 18.0, 27.0), (9.0, 18.0, 27.0, 34.0)):
            ring_floor(m, r0, r1, 16, "flagstones", tile=20.0, tint=NIGHT_STONE, turn=11.25)
        ring_floor(m, 34.0, 38.6, 16, "inlay", around=12, tint=(0.80, 0.88, 1.0), turn=11.25)
        ring_floor(m, 38.6, 46.6, 16, "flagstones", tile=20.0, tint=mul(NIGHT_STONE, 0.9), turn=11.25)
        kerb = [(46.6, 0.0), (46.6, 1.3), (49.2, 1.3), (49.2, -2.0)]
        for (r0, y0), (r1, y1) in zip(kerb, kerb[1:]):
            for k in range(16):
                a, b = (math.radians(22.5 * (k + n) + 11.25) for n in (0, 1))
                if k in (15, 7):                                        # open where the pier and the stair meet it
                    continue
                spots = [(r0, y0, b), (r0, y0, a), (r1, y1, a), (r1, y1, b)]
                points = [(r * math.sin(t), y, r * math.cos(t)) for r, y, t in spots]
                m.face(points, [(r0 * t / 12.0, (r + y) / 12.0) for r, y, t in spots], "dressed stone", NIGHT_STONE)
    m = room.mesh("rock")
    m.says = {"detail": 40.0}
    small = [(0.0, -86.0), (17.0, -70.0), (33.0, -44.0), (50.0, -20.0), (62.0, -5.0), (58.0, -0.6), (45.0, -0.4)]
    crag(m, (0.0, 0.0, MIDDLE), small, 16, rng, (0.66, 0.70, 0.84), turn=11.25)
    top = STAIR_Y - 0.3                                                 # in front it stays lower than the stair
    great = [(30.0, -110.0), (58.0, -78.0), (86.0, -40.0), (98.0, -8.0), (90.0, 2.0), (74.0, 12.0), (62.0, 19.5),
             (52.0, top), (0.0, top)]
    crag(m, (0.0, 0.0, FRONT - 40.0), great, 18, rng, (0.60, 0.64, 0.80), turn=10.0, wild=0.07, wide=1.35)
    stones, plants = room.mesh("stones"), room.mesh("plants")
    stones.says = plants.says = {"detail": 30.0}
    for a, r, size in ((38.0, 53.0, 4.6), (62.0, 55.0, 6.4), (97.0, 54.0, 5.0), (118.0, 57.0, 7.0),
                       (143.0, 53.0, 4.4), (-36.0, 54.0, 5.4), (-70.0, 55.0, 4.4), (-95.0, 57.0, 7.2),
                       (-122.0, 54.0, 4.8), (-146.0, 53.0, 5.6)):
        t = math.radians(a)
        boulder(stones, (r * math.sin(t), -0.6, MIDDLE + r * math.cos(t)), size, rng, (0.46, 0.52, 0.66))
    for a, r, high, tint in ((80.0, 56.0, 22.0, (0.15, 0.32, 0.22)), (-52.0, 57.0, 18.0, (0.17, 0.36, 0.22)),
                             (-108.0, 58.0, 25.0, (0.14, 0.30, 0.21)), (130.0, 58.0, 19.0, (0.17, 0.34, 0.22))):
        t = math.radians(a)
        tree(plants, (r * math.sin(t), -0.8, MIDDLE + r * math.cos(t)), high, rng, "leaves", tint, spread=1.35,
             clumps=9)


def torii(room):
    """The gate of white stone where the pier meets the land. What hangs from it hangs over the camera's way."""
    m = room.mesh("torii")
    tint = WHITE_STONE
    for side in (-1, 1):
        with m.placed((14.6 * side, 0.0, TORII), roll=2.2 * side):
            m.lathe([(3.3, 0.0), (3.3, 2.4), (2.5, 3.0), (2.15, 3.2), (1.85, 41.0)], 12, "white stone", around=2.0,
                    tile=16.0, tint=tint)
    m.box(-18.4, 18.4, 33.4, 36.6, TORII - 1.1, TORII + 1.1, "white stone", tile=16.0, step=9.0, tint=tint)
    m.box(-1.5, 1.5, 36.6, 41.0, TORII - 0.9, TORII + 0.9, "white stone", tile=16.0, faces="nsew", tint=tint)
    spots = [-24.0, -16.0, -8.0, 0.0, 8.0, 16.0, 24.0]
    for a, b in zip(spots, spots[1:]):                                  # the two beams on top, their ends bent up
        ya, yb = (41.0 + 2.6 * (abs(x) / 24.0) ** 3 for x in (a, b))
        for low, high, deep, stuff in ((0.0, 2.2, 1.6, "white stone"), (2.2, 5.0, 2.4, "white stone"),
                                       (5.0, 6.0, 3.0, "roof tiles")):
            for z, way in ((TORII + deep, 1), (TORII - deep, -1)):
                points = [(a, ya + low, z), (b, yb + low, z), (b, yb + high, z), (a, ya + high, z)]
                m.face(points[::way], [(p[0] / 16.0, p[1] / 16.0) for p in points][::way], stuff,
                       tint if stuff == "white stone" else WHITE)
            for up, way in ((low, -1), (high, 1)):
                points = [(a, ya + up, TORII + deep), (b, yb + up, TORII + deep), (b, yb + up, TORII - deep),
                          (a, ya + up, TORII - deep)]
                m.face(points[::way], [(p[0] / 16.0, p[2] / 16.0) for p in points][::way], stuff,
                       tint if stuff == "white stone" else WHITE)
            for x, y, looking in ((-24.0, ya, "e"), (24.0, yb, "w")):
                if x in (a, b):
                    m.wall(looking, x, TORII - deep, TORII + deep, y + low, y + high, stuff, tile=16.0)
    rope = room.mesh("torii's rope")
    path = [(-13.0 + 2.6 * k, 33.2 - 1.6 * math.sin(math.pi * k / 10), TORII + 1.7) for k in range(11)]
    rope.tube(path, [0.5 + 0.55 * math.sin(math.pi * k / 10) for k in range(11)], 7, "rope", around=2.0, tile=5.0)
    return [(14.6 * side - 3.4, 14.6 * side + 3.4, TORII - 3.4, TORII + 3.4) for side in (-1, 1)]


def long_stair(room):
    """The stair up to the Great Gate, between walls with a lantern on every other step."""
    m = room.mesh("long stair")
    m.says = {"detail": 40.0}
    count = 18
    deep, high = (STAIR_S - STAIR_N) / count, STAIR_Y / count
    for k in range(count):
        z, y = STAIR_S - deep * k, high * k
        tint = mul(NIGHT_STONE, 1.05)
        m.wall("n", z, -STAIR, STAIR, y, y + high, "dressed stone", tile=12.0, step=24.0, tint=mul(tint, 0.6))
        m.floor(y + high, -STAIR, STAIR, z - deep, z, "dressed stone", tile=12.0, step=24.0, tint=tint)
    for side in (-1, 1):
        x0, x1 = sorted((STAIR * side, (STAIR + 3.0) * side))
        parts = 6
        for k in range(parts):
            z1, z0 = (STAIR_S + 1.0 + (STAIR_N - STAIR_S - 1.0) * (k + n) / parts for n in (0, 1))
            y1, y0 = (2.8 + STAIR_Y * (k + n) / parts for n in (0, 1))
            for x, way in ((x0, -1), (x1, 1)):
                points = [(x, y1 - 19.0, z1), (x, y0 - 19.0, z0), (x, y0, z0), (x, y1, z1)]
                m.face(points[::way], [(p[2] / 16.0, p[1] / 16.0) for p in points][::way], "ashlar", NIGHT_STONE)
            points = [(x0, y1, z1), (x1, y1, z1), (x1, y0, z0), (x0, y0, z0)]
            m.face(points, [(p[0] / 12.0, p[2] / 12.0) for p in points], "dressed stone", mul(NIGHT_STONE, 1.1))
            lamp = room.mesh("stair lanterns")
            with lamp.placed(((x0 + x1) / 2, y1 - 0.4, z1 - 1.8)):
                lamp.box(-1.1, 1.1, 0.0, 1.0, -1.1, 1.1, "dressed stone", tile=6.0, faces="nsewt")
                lamp.box(-0.9, 0.9, 1.0, 3.2, -0.9, 0.9, "lit paper", faces="nsew", whole=(0, 0, 1, 1), grain=False)
                lamp.lathe([(2.3, 3.2), (0.0, 4.9)], 4, "roof tiles", around=4.0, tile=6.0, smooth=False, turn=45.0)
        m.wall("n", STAIR_S + 1.0, x0, x1, 0.0, 2.8, "ashlar", tile=16.0, tint=NIGHT_STONE)
    for k, y in enumerate((8.0, 18.0, 27.0)):
        room.lamp(f"stair {k}", (0.0, y + 9.0, STAIR_S - 8.0 - 26.0 * k), 2600.0, (1.0, 0.70, 0.42), size=4.0,
                  shadow=False)
    return [(-STAIR - 3.2, STAIR + 3.2, STAIR_S - 8.0, STAIR_S + 1.2)]


def the_pagoda(room):
    """The pagoda, three storeys of it and the court on its roof, seen from the foot of the stair."""
    m = room.mesh("the pagoda")
    m.says = {"detail": 60.0}
    middle = FRONT - 44.0
    y = STAIR_Y
    m.box(-52.0, 52.0, y - 1.0, y + 2.2, middle - 52.0, FRONT + 8.0, "dressed stone", tile=16.0, faces="sewt",
          step=60.0, tint=NIGHT_STONE)
    m.box(-50.5, 50.5, y - 22.0, y - 1.0, middle - 50.0, FRONT + 6.5, "ashlar", tile=20.0, faces="sew", step=30.0,
          tint=NIGHT_STONE)
    y += 2.2
    for n, (half, high) in enumerate(((44.0, 20.0), (36.0, 17.0), (28.5, 15.0))):
        for looking, at, sign in (("n", middle + half, 1), ("w", half, 1), ("e", -half, -1)):
            low, far = (-half, half) if looking == "n" else (middle - half, middle + half)
            m.wall(looking, at, low, far, y, y + high, "plaster", tile=30.0, step=60.0, tint=(0.60, 0.58, 0.70))
            bays = 8 - n
            places = [low + (far - low) * k / bays for k in range(bays + 1)]
            near = at + 0.4 * sign
            for a, b in zip(places, places[1:]):
                if n == 0 and looking == "n" and abs(a + b) < 24.0:
                    continue                                            # the Great Gate stands there
                m.wall(looking, near, a + 1.6, b - 1.6, y + high * 0.24, y + high * 0.78, "far paper",
                       whole=(0, 0, 1, 1), step=60.0)
            for p in places:
                post = (p - 1.0, p + 1.0, y, y + high) if looking == "n" else (at - 0.2, at + 1.4 * sign, y, y + high)
                if looking == "n":
                    m.box(*post, at - 0.2, at + 1.4, "red lacquer", tile=16.0, faces="sew", step=60.0)
                else:
                    x0, x1 = sorted(post[:2])
                    m.box(x0, x1, y, y + high, p - 1.0, p + 1.0, "red lacquer", tile=16.0, faces="nsew", step=60.0)
            for up in (0.14, 0.84):
                spans = sorted((at, at + 1.1 * sign))
                box = (low, far, y + high * up, y + high * up + 1.4, *spans) if looking == "n" else (
                    *spans, y + high * up, y + high * up + 1.4, low, far)
                m.box(*box, "red lacquer", tile=16.0, faces="nsewtb", step=60.0)
        top, eave, ridge = y + high, half + 10.0, half - 6.0 if n < 2 else half + 3.0
        rise = 7.0 if n < 2 else 4.5
        for k in range(4):                                              # a roof whose corners turn up
            with m.placed((0.0, 0.0, middle), yaw=90.0 * k):
                for side in (-1, 1):
                    corner, inner = (eave * side, top + 2.6, eave), (0.0, top - 0.6, eave)
                    points = [corner, inner, (0.0, top + rise, ridge), (ridge * side, top + rise, ridge)]
                    m.face(points[::-side], [(p[0] / 12.0, (eave - p[2]) / 12.0) for p in points][::-side],
                           "roof tiles")
                    points = [corner, inner, (0.0, top - 0.8, half), (half * side, top - 0.8, half)]
                    m.face(points[::side], [(p[0] / 16.0, p[2] / 16.0) for p in points][::side], "timber")
                    rim = [corner, inner, add(inner, (0.0, 1.0, 0.0)), add(corner, (0.0, 1.0, 0.0))]
                    m.face(rim[::-side], [(p[0] / 8.0, p[1] / 8.0) for p in rim][::-side], "gilt")
        y = top + rise
    m.floor(y, -31.5, 31.5, middle - 31.5, middle + 31.5, "flagstones", tile=30.0, step=70.0, tint=NIGHT_STONE)
    for looking, at in (("n", middle + 30.0), ("w", 30.0), ("e", -30.0)):
        balustrade(m, "s" if looking == "n" else looking, at, *((-30.0, 30.0) if looking == "n" else (middle - 30.0,
                   middle + 30.0)), y=y, step=10.0, high_=4.6, knobs=False)
    for x, z in ((-24.0, middle + 24.0), (24.0, middle + 24.0)):        # the court's own columns and beam
        m.box(x - 1.3, x + 1.3, y, y + 21.0, z - 1.3, z + 1.3, "red lacquer", tile=16.0, faces="nsew", step=60.0)
    m.box(-28.0, 28.0, y + 21.0, y + 23.4, middle + 22.0, middle + 26.0, "roof tiles", tile=12.0, step=60.0)
    m.box(-24.0, 24.0, y + 16.0, y + 18.0, middle + 23.2, middle + 24.8, "red lacquer", tile=16.0, step=60.0)

    gate = room.mesh("great gate")
    y, at = STAIR_Y + 2.2, FRONT
    gate.sheet((-9.4, y, at + 1.0), (1, 0, 0), UP, [0.0, 9.4, 18.8], [0.0, 16.4], "great gate", whole=(0, 0, 2, 1))
    for x in (-10.4, 10.4):
        gate.box(x - 1.5, x + 1.5, y, y + 17.6, at, at + 3.4, "red lacquer", tile=16.0, faces="nsew", step=60.0)
    gate.box(-15.0, 15.0, y + 17.0, y + 19.4, at, at + 4.0, "red lacquer", tile=16.0, step=60.0)
    for x, stuff in ((-3.4, "gold seal"), (3.4, "silver seal")):
        gate.sheet((x - 2.6, y + 5.0, at + 1.3), (1, 0, 0), UP, [0.0, 5.2], [0.0, 8.0], stuff, whole=(0, 0, 1, 1))
    for x in (-19.0, 19.0):
        with gate.placed((x, y + 12.0, at + 6.4)):
            gate.lathe([(1.5, -3.0), (2.4, 0.0), (1.5, 3.0)], 8, "paper lantern", around=1.0, whole=True)
            gate.lathe([(0.0, 3.3), (1.5, 3.0)][::-1], 8, "iron")
            gate.tube([(0.0, 3.0, 0.0), (0.0, 6.0, 0.0)], [0.12, 0.12], 3, "iron")
    room.lamp("before the great gate", (0.0, y + 14.0, at + 20.0), 9000.0, (1.0, 0.68, 0.40), size=6.0, shadow=False)
    for n, up in enumerate((60.0, 92.0)):
        room.lamp(f"on the pagoda {n}", (0.0, up, at + 34.0), 9000.0, (0.72, 0.70, 0.95), size=14.0, shadow=False)


# --- the pier and the ship ------------------------------------------------------------------------------------


def pier(room, rng):
    """The pier of old planks on its posts, with ropes along it, and what lies about there."""
    m = room.mesh("pier")
    rows = [PIER_N + (PIER_S - PIER_N) * k / 26 for k in range(27)]
    for k, (z0, z1) in enumerate(zip(rows, rows[1:])):
        tint = mul((0.92, 0.94, 1.05), rng.uniform(0.78, 1.10))
        over = rng.uniform(-0.5, 0.5)
        shift = 0.25 * rng.randrange(4)
        xs = cuts(-PIER + over, PIER + over, 7.5)
        for a, b in zip(xs, xs[1:]):
            points = [(a, 0.0, z1 - 0.10), (b, 0.0, z1 - 0.10), (b, 0.0, z0 + 0.10), (a, 0.0, z0 + 0.10)]
            m.face(points, [((p[0] + PIER) / 24.0, shift + (0.0 if p[2] < z1 - 0.2 else 0.25)) for p in points],
                   "boards", tint)
    m.floor(-0.9, -PIER, PIER, PIER_N, PIER_S, "dark", step=99.0)
    for side in (-1, 1):
        x0, x1 = sorted((side * (PIER - 1.4), side * (PIER + 0.2)))
        m.box(x0, x1, -3.0, -0.12, PIER_N, PIER_S, "timber", tile=16.0, faces="nsewb", step=30.0)
        places = [PIER_N + 3.0 + 15.2 * k for k in range(6)]
        tops = [(side * (PIER + 0.6), 6.4, z) for z in places]
        for x, y, z in tops:
            with m.placed((x, 0.0, z), roll=rng.uniform(-2.5, 2.5), pitch=rng.uniform(-2.5, 2.5)):
                m.lathe([(0.9, -26.0), (0.9, 7.2), (0.0, 7.6)], 7, "timber", around=1.0, tile=12.0,
                        tint=(0.9, 0.9, 1.0))
        for a, b in zip(tops, tops[1:]):
            path = [add(mul(a, 1 - t), add(mul(b, t), (0.0, -5.2 * t * (1 - t), 0.0)))
                    for t in (0.0, 0.25, 0.5, 0.75, 1.0)]
            room.mesh("pier's ropes").tube(path, [0.28] * 5, 4, "rope", tile=4.0)
    braces = room.mesh("under the pier")
    for z in (PIER_N + 20.4, PIER_N + 51.2):
        for side in (-1, 1):
            braces.tube([(side * PIER, -22.0, z), (-side * PIER, -3.0, z)], [0.6, 0.6], 4, "timber", tile=12.0)
    goods = room.mesh("goods")
    for x, z, yaw, s in ((-7.8, 88.0, 12.0, 2.3), (-7.4, 93.4, -8.0, 1.9), (-7.7, 88.4, 31.0, 1.5)):
        up = 4.6 if s == 1.5 else 0.0
        with goods.placed((x, up, z), yaw=yaw):
            goods.box(-s, s, 0.0, 2 * s, -s, s, "boards", tile=8.0, faces="nsewt", step=9.0, tint=(0.95, 0.80, 0.60))
            for f in (-0.72, 0.72):
                goods.box(-s - 0.08, s + 0.08, 0.0, 2 * s + 0.08, s * f - 0.3, s * f + 0.3, "iron", tile=6.0,
                          faces="nsewt", step=9.0)
    bollard = room.mesh("bollards")
    for x, z in (BOLLARD, (-8.4, 109.0), (8.4, 109.0)):
        with bollard.placed((x, 0.0, z)):
            bollard.lathe([(1.7, 0.0), (1.25, 0.5), (1.15, 2.6), (1.8, 3.1), (1.6, 3.8), (0.0, 4.1)], 10, "iron",
                          around=2.0, tile=8.0)
            for k in range(3):
                bollard.lathe([(1.2, 0.8 + 0.55 * k), (1.62, 1.05 + 0.55 * k), (1.2, 1.3 + 0.55 * k)], 9, "rope",
                              around=5.0, tile=3.0)
    for x, z in ((-PIER - 0.6, places[3]), (PIER + 0.6, places[1])):
        streamer(room.mesh("streamers"), x, 13.0, z, 9.0, (0.6, -0.8), material="banner")
        room.mesh("streamers").box(x - 0.25, x + 0.25, 6.0, 13.6, z - 0.25, z + 0.25, "timber", tile=8.0,
                                   faces="nsew", step=30.0)
    return [(BOLLARD[0] - 2.2, PIER + 1.0, BOLLARD[1] - 2.2, BOLLARD[1] + 2.2), (-PIER - 1.0, -4.9, 85.0, 96.0),
            (-PIER - 1.0, -6.0, 106.6, 111.4), (6.0, PIER + 1.0, 106.6, 111.4)]


def ship(room):
    """The Delphinus along the pier's end: her north side, the deck and the tower, silver in the moonlight.
    Nobody sees the other side."""
    m = room.mesh("ship")
    m.says = {"detail": 40.0}
    section = ((0.0, -1.0), (0.42, -0.88), (0.78, -0.58), (0.96, -0.18), (1.0, 0.12), (0.95, 0.40), (0.90, 0.52))
    long = 196.0
    ends = [-1.0, -0.96, -0.88, -0.76, -0.62, -0.46, -0.30, -0.14, 0.02, 0.18, 0.34, 0.50, 0.64, 0.76, 0.87, 0.95,
            1.0]

    def at(t, k):
        wide = BEAM * max(0.0, 1.0 - abs(t) ** (3.4 if t < 0 else 2.3)) ** 0.62
        lift = 13.0 * max(0.0, t - 0.2) ** 2 + 4.0 * max(0.0, -t - 0.5) ** 2
        out, y = section[k]
        rise = 40.0 * (1.0 - 0.45 * max(0.0, abs(t) - 0.4) ** 1.5)
        return long * t, y * (rise if y < 0 else 40.0) - 4.5 + lift, SHIP_Z - out * wide

    for a, b in zip(ends, ends[1:]):
        for k in range(len(section) - 1):
            points = [at(b, k), at(a, k), at(a, k + 1), at(b, k + 1)]
            stripe = (0.36, 0.46, 0.74) if k == 4 else (0.92, 0.98, 1.10)
            m.face(points, [(-p[0] / 72.0, (p[1] + 44.0) / 32.0) for p in points], "hull", stripe, smooth=k < 4)
        top = len(section) - 1
        points = [at(a, top), at(b, top), at(b, top), at(a, top)]
        points = [(x, y - 2.6, z + (0.8 if n < 2 else 0.0)) for n, (x, y, z) in enumerate(points)]
        points[2], points[3] = ((p[0], p[1], 2 * SHIP_Z - p[2]) for p in points[2:])
        m.face(points[::-1], [(p[0] / 24.0, p[2] / 24.0) for p in points][::-1], "boards", (0.8, 0.84, 1.0))
        inner = [at(a, top), at(b, top), add(at(b, top), (0.0, -2.6, 0.8)), add(at(a, top), (0.0, -2.6, 0.8))]
        m.face(inner, [(p[0] / 24.0, p[1] / 8.0) for p in inner], "hull", (0.6, 0.66, 0.8))
        rim = [at(a, top), at(b, top), add(at(b, top), (0.0, 0.0, 1.2)), add(at(a, top), (0.0, 0.0, 1.2))]
        m.face(rim[::-1], None, "gilt")

    lights = room.mesh("portholes")
    lights.shadow = False
    for row, (k, f) in enumerate(((3, 0.55), (2, 0.70))):
        for n in range(17):
            t = -0.76 + 0.093 * n
            if row == 0 and abs(long * t) < 14.0:
                continue
            p, q = at(t, k), at(t, k + 1)
            place = add(mul(p, 1 - f), mul(q, f))
            lean = math.degrees(math.atan2(p[2] - q[2], q[1] - p[1]))
            with lights.placed(add(place, (0.0, 0.0, -0.35)), yaw=180.0, pitch=lean):
                lights.roundel(2.0, 12, "porthole")

    tower = room.mesh("ship's tower")
    tower.says = {"detail": 40.0}
    silver, blue = (0.86, 0.92, 1.05), (0.36, 0.46, 0.74)
    boxes = ((-78.0, 6.0, DECK - 1.5, 27.0, 148.0, silver), (-62.0, -8.0, 27.0, 38.0, 152.0, silver),
             (-50.0, -16.0, 38.0, 50.0, 154.0, blue))
    for x0, x1, y0, y1, z, tint in boxes:
        lean = 0.22 * (y1 - y0)
        low = [(x1, y0, z), (x0, y0, z), (x0, y0, 180.0), (x1, y0, 180.0)]
        high = [(x1 - 1.6 * lean, y1, z + lean), (x0 + lean, y1, z + lean), (x0 + lean, y1, 180.0),
                (x1 - 1.6 * lean, y1, 180.0)]
        for p, q in ((0, 1), (1, 2), (3, 0)):
            points = [low[p], low[q], high[q], high[p]]
            tower.face(points, [((a + b) / 72.0, c / 32.0) for a, c, b in points], "hull", tint)
        tower.face([high[1], high[2], high[3], high[0]], None, "iron")
        rows = max(2, int((x1 - x0) / 9.0))
        for k in range(rows):                                           # its windows, lit
            x, up = x0 + 4.0 + (x1 - x0 - 10.0) * k / (rows - 1), (y1 - y0) * 0.55
            with tower.placed((x, y0 + up, z + lean * 0.55 - 0.3), yaw=180.0, pitch=-12.4):
                tower.sheet((-2.6, -1.6, 0.0), (1, 0, 0), UP, [0.0, 5.2], [0.0, 3.2], "lit paper", whole=(0, 0, 1, 1),
                            tint=(1.0, 0.82, 0.55))
    for x0, y0, wide, high, back in ((-52.0, 48.0, 15.0, 30.0, -20.0), (-168.0, 10.0, 26.0, 40.0, -30.0)):
        points = [(x0 + wide, y0, 164.0), (x0, y0, 164.0), (x0 + back, y0 + high, 166.0),
                  (x0 + back + 9.0, y0 + high, 166.0)]
        for face, z in ((points, 0.0), (points[::-1], 1.6)):            # the fins, swept back
            tower.face([add(p, (0.0, 0.0, z)) for p in face], [(p[0] / 72.0, p[1] / 32.0) for p in face], "hull",
                       blue)
    for x in (46.0, 82.0):                                              # two turrets before the tower
        y = at(x / long, len(section) - 1)[1] - 2.8
        with tower.placed((x, y, 160.0)):
            tower.lathe([(9.0, 0.0), (9.0, 3.4), (7.0, 6.4), (0.0, 7.2)], 12, "hull", around=1.6, tile=44.0,
                        smooth=False, tint=silver)
            for z in (-2.6, 2.6):
                tower.tube([(6.0, 4.4, z), (21.0, 6.0, z), (22.0, 6.1, z)], [1.1, 0.8, 1.05], 8, "iron", around=2.0)
    beacon = room.mesh("ship's lights")
    beacon.air = True
    for x, y, z, r, tint in ((-68.0, 79.0, 165.0, 5.0, (0.7, 0.12, 0.06)),
                             (184.0, 27.0, 163.0, 4.0, (0.4, 0.5, 0.7))):
        with beacon.placed((x, y, z), yaw=180.0):
            beacon.roundel(r, 12, "glow", tint)

    hatch = room.mesh("gangway")
    face = SHIP_Z - BEAM - 6.0
    for x0, x1, y0, y1 in ((-7.6, -5.4, -1.0, 15.0), (5.4, 7.6, -1.0, 15.0), (-7.6, 7.6, 12.6, 15.0),
                           (-7.6, 7.6, -1.4, 0.4)):
        hatch.box(x0, x1, y0, y1, face, face + 7.4, "iron", tile=8.0, faces="nsewtb", step=30.0, tint=(1.4, 1.4, 1.5))
    hatch.wall("s", face + 5.4, -5.4, 5.4, 0.4, 12.6, "lit paper", whole=(0, 0, 1, 1), tint=(0.95, 0.60, 0.30))
    hatch.wall("s", face + 5.1, -5.4, -2.0, 0.4, 12.6, "iron", tile=8.0)
    hatch.wall("s", face + 5.1, 2.0, 5.4, 0.4, 12.6, "iron", tile=8.0)
    points = [(-4.4, 0.05, PIER_S - 3.0), (4.4, 0.05, PIER_S - 3.0), (4.4, 0.5, face + 1.0), (-4.4, 0.5, face + 1.0)]
    hatch.face(points[::-1], [(0.0, 0.0), (0.0, 1.0), (0.8, 1.0), (0.8, 0.0)][::-1], "boards")
    hatch.face([add(p, (0.0, -0.6, 0.0)) for p in points], None, "timber")
    for side in (-1, 1):
        rail(hatch, "e" if side > 0 else "w", side * 4.4, PIER_S - 3.0, face, 5.6, 6.2, deep=0.4, material="rope")
        for z in (PIER_S - 2.6, face - 0.6):
            hatch.box(side * 4.4 - 0.35, side * 4.4 + 0.35, 0.0, 6.8, z - 0.35, z + 0.35, "timber", tile=8.0,
                      faces="nsewt", step=9.0)
    room.lamp("in the hatch", (0.0, 8.0, face - 6.0), 1500.0, (1.0, 0.66, 0.36), size=3.0)

    lines = room.mesh("mooring lines")
    for (x, z), end in ((BOLLARD, (74.0, 14.0, 139.0)), ((-8.4, 109.0), (-56.0, 13.6, 138.2)),
                        ((8.4, 109.0), (44.0, 13.6, 138.4))):
        a = (x, 2.0, z)
        path = [add(mul(a, 1 - t / 10), add(mul(end, t / 10), (0.0, -0.16 * t * (10 - t), 0.0))) for t in range(11)]
        lines.tube(path, [0.42] * 11, 5, "rope", around=1.0, tile=4.0)
        with lines.placed(end, pitch=-90.0):                            # the eye in her side it goes through
            lines.lathe([(2.0, -1.2), (1.7, 1.2), (0.9, 1.6), (0.0, 0.3)], 10, "iron", around=2.0, tile=8.0)


# --- the dock ----------------------------------------------------------------------------------------------


def old_tablet(room):
    """A stele with a gold round and a silver one on it: what the pagoda asks of who climbs it."""
    m = room.mesh("old tablet")
    x, z = TABLET
    with m.placed((x, 0.0, z), yaw=62.0):
        m.box(-6.0, 6.0, 0.0, 1.8, -3.0, 3.0, "dressed stone", tile=12.0, faces="nsewt", tint=NIGHT_STONE)
        m.box(-4.6, 4.6, 1.8, 13.4, -1.1, 1.1, "white stone", tile=16.0, faces="nsewt", tint=mul(WHITE_STONE, 0.72))
        m.lathe([(7.4, 13.4), (2.6, 15.6), (0.0, 16.6)], 4, "roof tiles", around=4.0, tile=8.0, smooth=False,
                turn=45.0)
        for side, stuff in ((-1, "gold seal"), (1, "silver seal")):
            m.sheet((2.2 * side - 1.8, 5.6, 1.18), (1, 0, 0), UP, [0.0, 3.6], [0.0, 6.4], stuff, whole=(0, 0, 1, 1))
        for k in range(6):                                              # and its writing
            for side in (-1, 1):
                a = side * (0.7 + 0.62 * k) if k < 5 else side * 0.35
                m.box(a - 0.12, a + 0.12, 2.8 + 0.2 * (k % 2), 5.0 - 0.25 * (k % 3), 1.1, 1.16, "dark", faces="s",
                      step=9.0)
    return [(x - 6.2, x + 6.2, z - 6.2, z + 6.2)]


def walking(room, solid):
    """The floor to walk on: the round of the rock and the pier, and beyond their edges a floor nobody can
    step on, for the camera."""
    def around(r):
        return [(math.sin(a), math.cos(a), r + MIDDLE * math.cos(a))
                for a in (math.radians(22.5 * k) for k in range(16))]

    parts = [([*around(LAND), (0.0, 1.0, 40.0)], False),
             ([(1.0, 0.0, PIER - 1.0), (-1.0, 0.0, PIER - 1.0), (0.0, -1.0, 0.0), (0.0, 1.0, PIER_S)], False),
             ([(1.0, 0.0, 200.0)], True)]
    room.shape(parts, (-66.0, 66.0, -74.0, 128.0), solid)


def dock(room):
    rng = random.Random(362)
    the_night(room)
    the_storm(room)
    land(room, rng)
    solid = [*torii(room), *long_stair(room)]
    the_pagoda(room)
    solid += pier(room, rng)
    ship(room)
    glow = own(room, "the round stone's light", CLEAR_SHINE)
    glow.air = True
    round_stone(room, glow, STONE)
    solid += old_tablet(room)
    solid += stands(room, [(-17.0, 12.0), (17.0, 12.0), (-20.0, -40.0), (20.0, -40.0)], watts=2000.0, tint=PALE,
                    paper="pale paper")
    a = math.radians(MOON_ROUND)
    room.sun("moonlight", (120.0 * math.sin(a), 90.0, -120.0 * math.cos(a)), (0.0, 0.0, 0.0), 1.9, court.MOONLIGHT,
             wide=6.0)
    dim(room, "dock", (0.0, 70.0, 40.0), 26000.0, (0.58, 0.68, 1.0), size=20.0)
    walking(room, solid)
    room.touch(4000, -STAIR, STAIR, 0.0, 22.0, STAIR_S - 4.0, STAIR_S + 6.0)
    room.touch(4600, -7.0, 7.0, 0.0, 16.0, PIER_S - 5.0, PIER_S + 6.0)
    room.touch(4601, BOLLARD[0] - 5.0, BOLLARD[0] + 4.0, 0.0, 10.0, BOLLARD[1] - 5.0, BOLLARD[1] + 5.0)
    room.touch(4602, STONE[0] - 6.0, STONE[0] + 6.0, 0.0, 14.0, STONE[1] - 6.0, STONE[1] + 6.0)
    room.touch(4603, TABLET[0] - 7.6, TABLET[0] + 7.6, 0.0, 16.0, TABLET[1] - 7.6, TABLET[1] + 7.6)
    room.start(0.0, 0.0, 96.0, 180.0)
    room.camera("view from the ship", (0.0, 24.0, 124.0), (0.0, 14.0, 0.0))


def main(pictures, out):
    room = Room(pictures, KINDS)
    dock(room)
    room.save(out)
    print(f"wrote {out}: {sum(len(m.points) for m in room.meshes.values())} points, "
          f"{sum(len(m.faces) for m in room.meshes.values())} faces in {len(room.meshes)} objects")


if __name__ == "__main__":
    main(*(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]))
