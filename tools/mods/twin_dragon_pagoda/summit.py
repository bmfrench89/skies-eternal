"""Draws the summit of the pagoda, Dragon's Crown (room 362z), in Blender and saves it as an ordinary
.blend to go on with by hand (docs/twin-dragon-pagoda.md, slice 6).

    python tools/mods/twin_dragon_pagoda/build_rooms.py --blender <blender> z [--write]

runs this inside Blender (`blender -b -P summit.py -- PICTURES OUT.blend`; a Python with the bpy module
does as well) and makes the game's file of it.

It is the Moon Court, where the pagoda's fights are fought, at the size one walks through: moon_court.py
draws the floor, the rail, the beams and the roof below them. The last stair comes up in the south, and
the Dragon Pearl's altar stands in the north. To the west and the east the rail is broken, and there the
gold dragon and the silver one lie on the eaves. Over it all goes the storm; once the twins fell, the
room's script takes both away and shows the clear night with its moon in the storm's place.
"""

import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import floor_three  # noqa: E402
import moon_court as court  # noqa: E402
from floor_one import dim, ring_floor  # noqa: E402
from floor_three import LIGHTNING, PALE, flash, rain, storm  # noqa: E402
from floor_two import balustrade, clouds_below, stands, torn  # noqa: E402
from gen_rooms import (  # noqa: E402
    CLEAR_SHINE, CLEAR_SKY, PEARL, PEARL_GLOW, STORM_SHINE, STORM_SKY, TWINS)
from kit import Matrix, Room, add, cuts, mul, unit  # noqa: E402
from parts import boulder, dragon_head, own, pool, shine  # noqa: E402

KINDS = {**floor_three.KINDS, **court.KINDS, "pearl": ("pearl", None), "ring picture": ("courtmedal", None)}
SCALE = 1.0 / court.SIZE                # the court's columns are then as thick as the Great Gate Hall's
WALL, KERB, STEP = court.WALL * SCALE, court.KERB * SCALE, court.STEP * SCALE
MOON_HIGH = 9.0                         # degrees over the horizon: it has risen by the time of the fights
STAIR_X, STAIR_N, STAIR_S = 9.0, 62.5, KERB     # the hole the last stair comes up through
LAIR, LAIR_Z = 56.0, 29.0               # how near the middle, and how far north and south, a dragon lies
ALTAR = (0.0, -57.0)
CENSER = (0.0, 0.0)
PUDDLE, STONE = (-33.0, 33.0), (33.0, 33.0)
GOLD, SILVER = (1.0, 0.46, 0.07), (0.20, 0.44, 1.0)     # their light, as it is added to what lies behind it


# --- the Moon Court, as large as a room ---------------------------------------------------------------


class Scaled:
    """The room, for a function that draws at another scale. `into` names the mesh that takes what is meant
    for another."""

    def __init__(self, room, scale, into):
        self.room, self.scale, self.into = room, scale, into

    def mesh(self, name):
        m = self.room.mesh(self.into.get(name, name))
        m.matrix = Matrix.Scale(self.scale, 4)
        return m

    def lamp(self, name, at, watts, colour, size=1.0, **more):
        return self.room.lamp(name, mul(at, self.scale), watts * self.scale ** 2, colour, size * self.scale, **more)


def the_court(room):
    """What of the Moon Court is there in any weather, and its night, which waits behind the storm."""
    sky, shines = "clear sky", "clear shine"
    small = Scaled(room, SCALE, {
        "night sky": sky, "moon": sky, "sea of clouds": sky, "drifting lanterns 1": sky, "drifting lanterns 2": sky,
        "moonshine": shines, "stars": shines, "milky way": shines, "far clouds": shines, "wisps": shines})
    court.floor(small, leave=(0,))
    court.rail(small, sides=(0, 1, 3, 4, 5, 7))
    court.crown(small, dragons=False)
    court.lanterns(small, sides=(0, 1, 3, 5, 7), banners=())
    court.roof(small)
    court.sky(small, moon=MOON_HIGH)
    court.sea(small)
    court.far_things(small)
    for name, m in room.meshes.items():     # what the battle's stage is told of them says nothing to a room
        m.matrix = Matrix.Identity(4)
        m.says = {"detail": 0.0} if name == "islands" else {}
    for name, key in ((sky, CLEAR_SKY), (shines, CLEAR_SHINE)):
        m = room.mesh(name)
        m.says, m.shadow = {"kind": "wall", "key": key, "detail": 0.0}, False
    room.mesh(shines).air = True
    dimmer = {"night": 0.42, "halo": 0.45, "far clouds": 0.42, "sea of clouds": 0.42, "wisps": 0.5}
    for name in (sky, shines):              # the battles are seen from farther off, in a brighter night
        m = room.mesh(name)
        m.faces = [(numbers, uvs, material, [mul(tint, dimmer.get(material, 1.0)) for tint in tints], smooth)
                   for numbers, uvs, material, tints, smooth in m.faces]


def last_stair(room):
    """The south side's outermost stones, with the hole the stair comes up through."""
    m = room.mesh("floor")
    dark = mul(court.STONE, 0.55)
    side, spare = court.SIDE, court.STRIP * court.CORNER * SCALE
    rows = cuts(court.BAND * SCALE, KERB, 7.0, [STAIR_N])
    for z0, z1 in zip(rows, rows[1:]):
        wide = z0 * side - spare, z1 * side - spare
        ends = [-1, 1] if z1 <= STAIR_N else [-1, None, None, 1]
        for a, b in zip(ends[::2], ends[1::2]):
            def x(end, k, inner):
                return inner if end is None else end * wide[k]

            inner = -STAIR_X if a == -1 else STAIR_X
            for n in range(3):
                def at(f, k):
                    left, right = x(a, k, inner), x(b, k, inner)
                    return left + (right - left) * f, 0.0, (z0, z1)[k]

                points = [at(n / 3, 1), at((n + 1) / 3, 1), at((n + 1) / 3, 0), at(n / 3, 0)]
                m.face(points, [(p[0] / 15.6, -p[2] / 15.6) for p in points], "flagstones", dark)
    m = room.mesh("under the floor")
    m.says = {"detail": 0.0}
    corners = [(KERB * court.CORNER * math.sin(a), -0.5, KERB * court.CORNER * math.cos(a))
               for a in (math.radians(22.5 + 45.0 * k) for k in range(-1, 8))]
    middle = (0.0, -0.5, 0.0)
    for a, b in zip(corners[1:], corners[2:]):
        m.face([middle, a, b], None, "dark")
    left, right = ((x, -0.5, STAIR_N) for x in (-STAIR_X, STAIR_X))
    m.face([middle, left, right], None, "dark")
    m.face([middle, corners[0], (-STAIR_X, -0.5, KERB), left], None, "dark")
    m.face([middle, right, (STAIR_X, -0.5, KERB), corners[1]], None, "dark")

    m = room.mesh("last stair")
    deep, tread = 1.8 * 7, (STAIR_S - STAIR_N) / 7
    for k in range(7):
        z, y = STAIR_N + tread * k, -1.8 * (k + 1)
        m.floor(y, -STAIR_X, STAIR_X, z, z + tread, "dressed stone", tile=12.0, tint=court.STONE)
        m.wall("n", z, -STAIR_X, STAIR_X, y, y + 1.8, "dressed stone", tile=12.0, tint=dark)
    for looking, x in (("w", -STAIR_X), ("e", STAIR_X)):
        m.wall(looking, x, STAIR_N, STAIR_S, -deep, 0.0, "ashlar", tile=16.0, tint=court.STONE)
    m.wall("s", STAIR_S, -STAIR_X, STAIR_X, -deep, 0.0, "ashlar", tile=16.0, tint=court.STONE)
    room.lamp("light on the stair", (0.0, -5.0, 70.0), 900.0, (1.0, 0.62, 0.32), size=2.0)
    for x in (-STAIR_X, STAIR_X):
        low, high = sorted((x, x + math.copysign(1.6, x)))
        m.box(low, high, 0.0, 0.8, STAIR_N - 1.0, STAIR_S, "dressed stone", tile=12.0, faces="nsewt")
        balustrade(room.mesh("stair rails"), "e" if x > 0 else "w", (low + high) / 2, STAIR_N, STAIR_S - 1.4, y=0.8,
                   step=5.6)


# --- the twins ---------------------------------------------------------------------------------------


def smooth_path(points, count):
    """A curve through the points (Catmull and Rom's), `count` places between each two."""
    ends = [points[0], *points, points[-1]]
    out = []
    for p, q, r, s in zip(ends, ends[1:], ends[2:], ends[3:]):
        for k in range(count):
            t = k / count
            out.append(tuple(0.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t
                                    + (3 * b - a - 3 * c + d) * t * t * t) for a, b, c, d in zip(p, q, r, s)))
    return [*out, points[-1]]


def twin(m, name, way):
    """One of the twin dragons: it comes over the eaves in the west (`way` is -1) or the east, lies in a coil
    inside the broken rail, and looks down at who stands in the court. Its places are (toward the north, up,
    toward the middle) from the middle of that side."""
    skin, horn = f"{name} scales", "gilt" if name == "gold" else "silver scales"
    body = [(-44.0, -9.0, -17.0), (-34.0, -5.4, -15.0), (-20.0, -4.4, -17.0), (-4.0, -2.6, -15.0),
            (12.0, 0.6, -12.0), (22.0, 5.6, -5.0), (23.0, 6.2, 5.0), (13.0, 4.6, 12.5), (-2.0, 4.4, 13.5),
            (-15.0, 5.2, 9.5), (-20.0, 10.0, 1.5), (-13.0, 14.6, -4.0), (-1.0, 15.2, -3.0), (6.0, 17.6, 1.0),
            (8.0, 22.0, 5.0)]
    head = (6.0, 25.2, 11.0)
    path = smooth_path([*body, head], 5)
    count = len(path)
    radii = []
    for i in range(count):
        t = i / (count - 1)
        radii.append(4.1 * min(1.0, 0.04 + 1.9 * t ** 0.85) * (1.0 - 0.36 * max(0.0, (t - 0.72) / 0.28)))
    radii[0] = 0.0
    with m.placed((WALL * way, 0.0, 0.0), yaw=-90.0 * way):
        def flip(p):
            return -way * p[0], p[1], p[2]

        frames = m.tube([flip(p) for p in path], radii, 9, skin, around=3.0, tile=9.0,
                        outward=lambda _: unit((0.0, 1.0, -0.55)))
        for i in range(6, count - 3, 2):                                # the fins along its back
            p, on, out, _ = frames[i]
            r = radii[i]
            foot, fore = add(p, add(mul(out, r * 0.8), mul(on, -1.7))), add(p, add(mul(out, r * 0.8), mul(on, 1.7)))
            tip = add(p, add(mul(out, r * 1.6 + 1.2), mul(on, -2.4)))
            for face in ([foot, fore, tip], [tip, fore, foot]):
                m.face(face, [(0.0, 0.1), (0.8, 0.1), (0.2, 0.9)], horn)
        for i, side in ((33, 1), (38, -1), (46, 1), (51, -1)):          # its legs, spread on the stones
            p, on, out, across = frames[i]
            flat = unit((across[0], 0.0, across[2]))
            if flat[2] * side < -0.5 and p[2] < 4.0:
                continue                                                # not through the rail
            knee = add(p, add(mul(flat, 5.6 * side), (0.0, 1.6, 0.0)))
            foot = add(p, mul(flat, 7.4 * side))
            foot = (foot[0], 0.7, foot[2])
            m.tube([p, knee, foot], [2.0, 1.6, 1.0], 6, skin, tile=9.0)
            for spread in (-0.9, 0.0, 0.9):
                tip = add(foot, add(mul(flat, 2.6 * side), (2.2 * spread * abs(flat[2]), -0.4, 0.0)))
                m.tube([foot, tip], [0.6, 0.0], 4, "gilt", tile=4.0)
        with m.placed(flip(head), yaw=way * 22.0, pitch=16.0, scale=3.5):
            dragon_head(m, skin, name)


def lair(room, way, rng):
    """Where a dragon lies: the rail is broken, tiles and stones are strewn about, and a rope with paper
    charms is drawn across. Returns what bars the player there."""
    m = room.mesh("lairs")
    m.says = {"detail": 24.0}
    with m.placed((WALL * way, 0.0, 0.0), yaw=-90.0 * way):
        for x, high, lean in ((-27.0, 6.6, 4.0), (-21.0, 4.0, 24.0), (27.0, 6.6, -6.0), (18.6, 3.0, -31.0)):
            with m.placed((x, STEP, 0.0), roll=lean, pitch=lean * 0.7):
                m.box(-0.6, 0.6, 0.0, high, -0.6, 0.6, "red lacquer", tile=8.0, faces="nsewt", step=20.0)
        for x, z, turn, long in ((-23.0, 5.0, 28.0, 9.0), (20.0, 17.0, -52.0, 7.0), (-8.0, 19.0, 80.0, 6.0)):
            with m.placed((x, 0.35, z), yaw=turn):
                m.box(-long / 2, long / 2, 0.0, 0.8, -0.45, 0.45, "red lacquer", tile=8.0, faces="nsewt", step=20.0)
        for _ in range(9):
            place = (rng.uniform(-26.0, 26.0), 0.0, rng.uniform(5.0, 20.0))
            boulder(m, place, rng.uniform(0.5, 1.3), rng, mul(court.STONE, 0.5))
        near = WALL - LAIR - 1.6
        ropes = room.mesh("ropes")
        ropes.shadow = False
        with ropes.placed((WALL * way, 0.0, 0.0), yaw=-90.0 * way):
            posts = [(-LAIR_Z - 3.6, 4.0), (-LAIR_Z + 2.0, near), (-9.0, near), (9.0, near), (LAIR_Z - 2.0, near),
                     (LAIR_Z + 3.6, 4.0)]
            for x, z in posts[1:-1]:
                ropes.box(x - 0.55, x + 0.55, 0.0, 5.6, z - 0.55, z + 0.55, "timber", tile=8.0, faces="nsewt",
                          step=20.0)
                ropes.box(x - 0.85, x + 0.85, 0.0, 0.7, z - 0.85, z + 0.85, "dressed stone", tile=8.0, faces="nsewt")
            for (xa, za), (xb, zb) in zip(posts, posts[1:]):
                points = [(xa + (xb - xa) * t, 4.8 - 5.2 * t * (1 - t), za + (zb - za) * t)
                          for t in (k / 6 for k in range(7))]
                ropes.tube(points, [0.34] * 7, 5, "rope", around=1.0, tile=3.0)
                for p in points[1:-1:2]:                                # the charms on it
                    with ropes.placed(add(p, (0.0, -1.5, 0.0)),
                                      yaw=math.degrees(math.atan2(za - zb, xb - xa)) + rng.uniform(-14.0, 14.0)):
                        for turn in (0.0, 180.0):
                            with ropes.placed(yaw=turn):
                                ropes.sheet((-0.62, -1.4, 0.03), (1, 0, 0), (0, 1, 0), [0.0, 1.24], [0.0, 2.8],
                                            "charm", whole=(0, 0, 1, 1))


# --- what stands in the court -------------------------------------------------------------------------


def altar(room):
    """The Dragon Pearl's altar: a round dais, and a gold claw and a silver one that hold the pearl."""
    x, z = ALTAR
    m = room.mesh("altar")
    with m.placed((x, 0.0, z)):
        m.lathe([(13.0, 0.0), (13.0, 1.1), (10.4, 1.1), (10.4, 2.2)], 16, "dressed stone", around=8.0, tile=12.0,
                smooth=False, tint=court.STONE)
        ring_floor(m, 0.0, 10.4, 16, "dressed stone", tile=14.0, y=2.2, tint=court.STONE)
        ring_floor(m, 6.2, 8.6, 24, "inlay", around=6, y=2.3)
        m.lathe([(4.6, 2.2), (4.6, 3.0), (3.0, 3.8), (2.5, 6.0), (3.2, 7.8), (4.2, 8.6), (4.2, 9.3), (0.0, 9.3)], 12,
                "dressed stone", around=3.0, tile=10.0, tint=court.STONE)
        m.lathe([(4.35, 8.5), (4.6, 8.9), (4.35, 9.4)], 12, "gilt", around=6.0, tile=4.0)
        for k in range(6):                                              # the claws, gold and silver in turn
            with m.placed(yaw=30.0 + 60.0 * k):
                skin = "gilt" if k % 2 else "silver scales"
                m.tube([(0.0, 8.8, 3.4), (0.0, 10.4, 4.6), (0.0, 12.8, 4.7), (0.0, 14.9, 3.5), (0.0, 16.4, 1.9)],
                       [0.85, 0.80, 0.66, 0.42, 0.0], 6, skin, around=1.0, tile=4.0,
                       outward=lambda _: (0.0, 0.3, 1.0))
    ball = [(3.35 * math.sin(math.radians(a)), 12.6 - 3.35 * math.cos(math.radians(a))) for a in range(0, 181, 20)]
    ball[0], ball[-1] = (0.0, ball[0][1]), (0.0, ball[-1][1])
    m = own(room, "the Dragon Pearl", PEARL)
    with m.placed((x, 0.0, z)):
        m.lathe(ball, 16, "pearl", around=2.0, whole=True, tint=(0.52, 0.58, 0.80))
    glow = own(room, "the pearl's light", PEARL_GLOW)
    glow.air = True
    glow.says["detail"] = 0.0
    with glow.placed((x, 0.0, z)):
        glow.lathe([(r * 1.03, 12.6 + (y - 12.6) * 1.03) for r, y in ball], 16, "light", tint=(0.06, 0.08, 0.11))
        shine(glow, (0.0, 12.6, 4.4), 16.0, (0.15, 0.20, 0.36), pitch=-24.0)
        shine(glow, (0.0, 12.6, 5.0), 7.0, (0.20, 0.21, 0.24), pitch=-24.0)
        pool(glow, 0.0, 2.2, 0.0, 10.2, (0.10, 0.13, 0.22))
        pool(glow, 0.0, 0.0, 4.0, 27.0, (0.05, 0.08, 0.17))
        for turn, tint in ((0.0, GOLD), (180.0, SILVER)):               # the light that gathers about it
            path = []
            for k in range(31):
                t = k / 30
                a, r = math.radians(turn) + 2 * math.pi * 1.6 * t, 9.4 - 4.6 * t
                path.append((r * math.sin(a), 3.4 + 15.6 * t, r * math.cos(a)))
            glow.tube(path, [0.05 + 0.44 * math.sin(math.pi * k / 30) for k in range(31)], 5, "light",
                      tint=mul(tint, 0.30))
    return x - 13.4, x + 13.4, z - 13.4, z + 13.4


def censer(room):
    """A great bronze censer on three feet, in the middle of the court, where the twins look."""
    m = room.mesh("censer")
    with m.placed((CENSER[0], 0.0, CENSER[1])):
        m.lathe([(0.0, 3.0), (2.6, 3.2), (4.2, 4.6), (4.6, 6.4), (4.0, 7.8), (4.7, 8.4), (4.7, 9.0), (3.9, 9.0),
                 (3.6, 8.2), (0.0, 8.0)], 14, "bronze", around=4.0, tile=14.0)
        for k in range(3):
            with m.placed(yaw=60.0 + 120.0 * k):
                m.tube([(0.0, 4.4, 3.2), (0.0, 2.4, 4.2), (0.0, 0.8, 3.7), (0.0, 0.0, 4.5)], [1.1, 0.9, 0.7, 0.9], 6,
                       "bronze", around=1.0, tile=8.0)
        for side in (-1, 1):
            m.tube([(4.3 * side, 8.2, 0.0), (5.6 * side, 9.6, 0.0), (5.4 * side, 11.4, 0.0), (4.4 * side, 11.0, 0.0)],
                   [0.5, 0.5, 0.45, 0.3], 5, "bronze", around=1.0, tile=8.0)
        for k in range(7):
            a = 0.9 * k
            m.tube([(1.7 * math.sin(a), 8.0, 1.7 * math.cos(a)),
                    (2.0 * math.sin(a), 11.6 - 0.3 * k, 2.0 * math.cos(a))],
                   [0.15, 0.12], 3, "straw", tile=4.0)
    return CENSER[0] - 5.0, CENSER[0] + 5.0, CENSER[1] - 5.0, CENSER[1] + 5.0


def puddle(room, clear, clouded):
    """Rain that stands on the stones, and the moon in it."""
    m = room.mesh("puddles")
    m.says = {"detail": 0.0}
    for (x, z), r, seed in ((PUDDLE, 8.6, 71), ((21.0, 45.0), 4.4, 72), ((-40.0, -31.0), 5.2, 73),
                            ((38.0, -28.0), 4.6, 74)):
        with m.placed((x, 0.07, z)):
            for k in range(14):
                (xa, za), (xb, zb) = torn(k, 14, r, 0.20, seed), torn(k + 1, 14, r, 0.20, seed)
                m.face([(0.0, 0.0, 0.0), (xa, 0.0, za), (xb, 0.0, zb)],
                       [(0.5, 0.5), (0.5 + xa / 24, 0.5 - za / 24), (0.5 + xb / 24, 0.5 - zb / 24)], "pool",
                       (0.20, 0.32, 0.60))
    with clear.placed((PUDDLE[0], 0.14, PUDDLE[1] - 0.8), pitch=-90.0):
        clear.roundel(3.4, 18, "moon")
    pool(clouded, PUDDLE[0], 0.0, PUDDLE[1] - 0.8, 6.6, (0.26, 0.36, 0.62))


def round_stone(room, clear):
    """A round stone with the two dragons on it, in whose light one gets back to the dock."""
    m = room.mesh("round stone")
    x, z = STONE
    with m.placed((x, 0.0, z)):
        m.lathe([(7.6, 0.0), (7.6, 0.7), (6.4, 0.9)], 20, "dressed stone", around=6.0, tile=8.0, smooth=False,
                tint=court.STONE)
        with m.placed((0.0, 0.9, 0.0), pitch=-90.0):
            m.roundel(6.4, 20, "ring picture", tint=(0.9, 0.95, 1.1))
    with clear.placed((x, 0.0, z)):
        for turn, tint in ((0.0, GOLD), (180.0, SILVER)):               # half of its light gold, half silver
            for k in range(10):
                a, b = (math.radians(turn + 18.0 * (k + n)) for n in (0, 1))
                for high, fade in ((16.0, 0.05), (6.0, 0.06)):
                    points = [(6.9 * math.sin(a), 0.9, 6.9 * math.cos(a)),
                              (6.9 * math.sin(b), 0.9, 6.9 * math.cos(b)),
                              (7.3 * math.sin(b), high, 7.3 * math.cos(b)),
                              (7.3 * math.sin(a), high, 7.3 * math.cos(a))]
                    tints = [mul(tint, fade), mul(tint, fade), (0.0, 0.0, 0.0), (0.0, 0.0, 0.0)]
                    clear.face(points, None, "light", tints)
                    clear.face(points[::-1], None, "light", tints[::-1])
        pool(clear, 0.0, 0.9, 0.0, 13.0, (0.07, 0.065, 0.06))


def weather(room):
    """The storm, and what the moon's light does to the court once it is over."""
    storm(room)
    clouds_below(Scaled(room, 1.0, {"sea of clouds": "storm sky"}), y=-36.0, tint=(0.10, 0.14, 0.28))
    m = room.mesh("storm sky")
    m.matrix, m.says = Matrix.Identity(4), {"kind": "wall", "key": STORM_SKY, "detail": 0.0}
    rain(room, -58.0, 58.0, -66.0, 66.0, 50.0, planes=3, tint=(0.34, 0.40, 0.53), fade=16.0)
    clouded = own(room, "moon behind the clouds", STORM_SHINE)
    clouded.air = True
    clouded.says["detail"] = 0.0
    with clouded.placed(court.toward(MOON_HIGH + 2.0, 0.0, 316.0), pitch=MOON_HIGH):
        clouded.roundel(110.0, 24, "glow", (0.09, 0.13, 0.25))
        with clouded.placed((0.0, 0.0, 2.0)):
            clouded.roundel(34.0, 24, "glow", (0.20, 0.25, 0.36))
    with clouded.placed((0.0, 0.10, 0.0)):                              # the rain where it strikes the stones
        for k in range(8):
            with clouded.placed(yaw=45.0 * k):
                r, half = KERB - 1.0, (KERB - 1.0) * court.SIDE
                clouded.face([(0.0, 0.0, 0.0), (-half, 0.0, r), (half, 0.0, r)],
                             [(0.0, 0.0), (-half / 18.0, -r / 18.0), (half / 18.0, -r / 18.0)], "ripples",
                             (0.13, 0.15, 0.20))
    lit = flash(room, far=((9.0, -38.0), (12.0, 31.0), (7.0, 96.0), (8.0, -104.0)))
    pool(lit, 0.0, 0.0, -10.0, 84.0, mul(LIGHTNING, 0.30))
    clear = room.mesh("clear shine")
    for k in range(8):                                                  # the wet stones in the moonlight
        with clear.placed(yaw=45.0 * k):
            r = KERB * court.SIDE
            clear.face([(0.0, 0.12, 0.0), (-r, 0.12, KERB), (r, 0.12, KERB)], None, "light", (0.008, 0.013, 0.028))
    with clear.placed((0.0, 0.2, -14.0), pitch=-90.0):                  # and the moon's path over them
        for wide, long, tint in ((30.0, 62.0, (0.05, 0.08, 0.16)), (11.0, 44.0, (0.045, 0.06, 0.10))):
            for k in range(16):
                a, b = 2 * math.pi * k / 16, 2 * math.pi * (k + 1) / 16
                clear.face([(0.0, 0.0, 0.0), (wide * math.cos(a), long * math.sin(a), 0.0),
                            (wide * math.cos(b), long * math.sin(b), 0.0)],
                           [(0.5, 0.5), (0.5 + 0.5 * math.cos(a), 0.5 + 0.5 * math.sin(a)),
                            (0.5 + 0.5 * math.cos(b), 0.5 + 0.5 * math.sin(b))], "glow", tint)
    return clear, clouded


def clipped(corners, sides):
    """A convex polygon's part inside all the `sides`, each (a, b, c) for a * x + b * z <= c."""
    for a, b, c in sides:
        out = []
        for p, q in zip(corners, [*corners[1:], corners[0]]):
            off, after = a * p[0] + b * p[1] - c, a * q[0] + b * q[1] - c
            if off <= 1e-6:
                out.append(p)
            if (off < -1e-6 and after > 1e-6) or (off > 1e-6 and after < -1e-6):
                t = off / (off - after)
                out.append((p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t))
        corners = out
        if len(corners) < 3:
            return []
    return corners


def walking(room, solid):
    """The floor to walk on: eight-sided, and none where the dragons lie, so that the camera stays out of
    there. Its edges are straight lines, not steps: the game looks where the line to the camera meets the
    line an edge of the floor lies on, however far that edge is, and would draw the camera up to the player."""
    reach = KERB - 2.0
    around = [(math.sin(math.radians(45.0 * k)), math.cos(math.radians(45.0 * k)), reach) for k in range(8)]
    parts = [[*around, (1.0, 0.0, LAIR), (-1.0, 0.0, LAIR)]]
    for way in (-1.0, 1.0):
        for north in (-1.0, 1.0):               # past the ends of a rope, which runs out to the columns
            a, b, c = 0.30, -north, -LAIR_Z + 0.30 * LAIR
            parts.append([*around, (-way, 0.0, -LAIR), (a * way, b, c)])
    xs = cuts(-KERB - 1.0, KERB + 1.0, 8.0, [-LAIR, LAIR, *(v for s in solid for v in s[:2])])
    zs = cuts(-KERB - 1.0, KERB + 1.0, 8.0, [v for s in solid for v in s[2:]])
    faces, barred = [], []
    for x0, x1 in zip(xs, xs[1:]):
        for z0, z1 in zip(zs, zs[1:]):
            x, z = (x0 + x1) / 2, (z0 + z1) / 2
            for sides in parts:
                spots = clipped([(x0, z1), (x1, z1), (x1, z0), (x0, z0)], sides)
                if spots:
                    faces.append([(a, 0.0, b) for a, b in spots])
                    barred.append(any(s[0] < x < s[1] and s[2] < z < s[3] for s in solid))
    room.ground(faces, barred)


def summit(room):
    rng = random.Random(3726)
    the_court(room)
    last_stair(room)
    clear, clouded = weather(room)
    twins = own(room, "the twins", TWINS)
    solid = [(-STAIR_X - 1.8, STAIR_X + 1.8, STAIR_N, STAIR_S)]
    for name, way in (("gold", -1), ("silver", 1)):
        twin(twins, name, way)
        lair(room, way, rng)
    solid += [altar(room), censer(room)]
    puddle(room, room.mesh("clear sky"), clouded)
    round_stone(room, clear)
    solid += stands(room, [(-17.0, 56.0), (17.0, 56.0), (-21.0, -52.0), (21.0, -52.0)], watts=1500.0, tint=PALE,
                    paper="pale paper")
    room.sun("moonlight", (14.0, 170.0, -150.0), (0.0, 0.0, 0.0), 1.7, court.MOONLIGHT, wide=6.0)
    dim(room, "summit", (0.0, 56.0, 10.0), 11000.0, (0.60, 0.70, 1.0), size=16.0)
    walking(room, solid)
    room.touch(4000, -STAIR_X, STAIR_X, 0.0, 22.0, STAIR_N - 1.8, STAIR_N + 6.0)
    room.touch(4600, -6.8, 6.8, 0.0, 14.0, -6.8, 6.8)
    room.touch(4601, -14.0, 14.0, 0.0, 18.0, ALTAR[1] - 12.0, ALTAR[1] + 15.0)
    room.touch(4602, -48.0, -26.0, 0.0, 14.0, -66.0, -52.0)
    room.touch(4603, 26.0, 48.0, 0.0, 14.0, -66.0, -52.0)
    room.touch(4604, PUDDLE[0] - 7.0, PUDDLE[0] + 7.0, 0.0, 10.0, PUDDLE[1] - 7.0, PUDDLE[1] + 7.0)
    room.touch(4605, STONE[0] - 6.0, STONE[0] + 6.0, 0.0, 14.0, STONE[1] - 6.0, STONE[1] + 6.0)
    room.start(0.0, 0.0, 46.0, 180.0)
    room.camera("view from the stair", (0.0, 24.0, 76.0), (0.0, 12.0, 0.0))


def main(pictures, out):
    room = Room(pictures, KINDS)
    summit(room)
    room.save(out)
    print(f"wrote {out}: {sum(len(m.points) for m in room.meshes.values())} points, "
          f"{sum(len(m.faces) for m in room.meshes.values())} faces in {len(room.meshes)} objects")


if __name__ == "__main__":
    main(*(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]))
