"""Draws the rooms of the pagoda's third floor, the Storm Sanctum (rooms 362r to 362y), in Blender and
saves each as an ordinary .blend to go on with by hand (docs/twin-dragon-pagoda.md, slice 6).

    python tools/mods/twin_dragon_pagoda/build_rooms.py --blender <blender> r s t u v w x y [--write]

runs this inside Blender (`blender -b -P floor_three.py -- ROOM PICTURES OUT.blend`; a Python with
the bpy module does as well) and makes the game's files of them.

The floor lies under the storm: black slate, old cedar pillars, and lightning in every crack. A maze of
pillars is in its middle. West of it, in the gold wing, a bridge that bolts strike in a rhythm leads to
the thunder kirin's altar, and behind that altar's wall is a room nobody knows of. East, in the silver
wing, are the Rain Garden with its three pools and the mist serpent's altar. The Moon Font is in the
north, behind the Dragon Gate.
"""

import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import encounters  # noqa: E402
import floor_two  # noqa: E402
from floor_one import COOL, FIRE, charms, dim, ring_floor, scale_on_its_stand  # noqa: E402
from floor_two import (  # noqa: E402
    balustrade, clouds_below, holed, seal_door, stands, streamer, strips, torn, way_down, without)
from gate_hall import lift  # noqa: E402
from gen_rooms import (  # noqa: E402
    BOLT, BOLT_HALF, BOLT_X, CRACK, FLASH, GAP, LID_GLOW, LID_OPEN, LID_SHUT, POOL_BED, POOL_FULL, POOL_GATE,
    POOL_HALF, POOL_LID,
    POOL_RAIN, TAILS, WARN)
from kit import Room, UP, WHITE, add, mul  # noqa: E402
from parts import (  # noqa: E402
    MOON, WARM, bamboo, bays, boulder, chest, doorway, dragon_head, hanging, hung_lantern, lantern_of_stone, opening,
    own,
    picture, pool, post, rail, shine, tuft)

KINDS = {
    **floor_two.KINDS,
    "storm clouds": ("stormclouds", 1.0), "drifting clouds": ("stormclouds", 1.0, "additive"),
    "rain": ("rain", 1.0, "additive"), "ripples": ("ripples", 1.0, "additive"), "bolt": ("bolt", 1.0, "additive"),
    "slate": ("slate", None), "cedar": ("pillar", None), "ashlar": ("ashlar", None), "peeling": ("peeling", None),
    "crack": ("crack", None, "cut"), "hoofprint": ("hoof", 1.0, "additive"), "kirin": ("kirin", None),
    "serpent": ("orochi", None), "lotus": ("lotus", None, "cut"), "echo": ("echo", 1.0, "additive"),
    "bright crystal": ("crystal", 0.9), "far stone": ("ashlar", 0.6), "pale lantern": ("palelantern", 1.0),
    "pale paper": ("palepaper", 1.0),
}
DUSK = (0.62, 0.68, 0.92)           # the tint of walls and wood under the storm
LIGHTNING = (0.46, 0.58, 1.0)
PALE = (0.50, 0.68, 1.0)            # the light of a pale lamp


# --- what the rooms share -----------------------------------------------------------------------------


def storm(room, far=330.0):
    """The night over the third floor: heavy clouds all round, and a thin layer that drifts before them."""
    def toward(high, round_, r):
        h, a = math.radians(high), math.radians(round_)
        return r * math.cos(h) * math.sin(a), r * math.sin(h), -r * math.cos(h) * math.cos(a)

    m = room.mesh("storm sky")
    m.shadow, m.says = False, {"detail": 0.0}
    levels = ((-10.0, (0.16, 0.24, 0.52)), (6.0, (0.34, 0.44, 0.80)), (24.0, (0.26, 0.33, 0.62)),
              (50.0, (0.16, 0.20, 0.40)), (90.0, (0.10, 0.13, 0.28)))
    for (h0, c0), (h1, c1) in zip(levels, levels[1:]):
        for k in range(20):
            a, b = 18.0 * k, 18.0 * (k + 1)
            m.face([toward(h0, a, far), toward(h0, b, far), toward(h1, b, far), toward(h1, a, far)],
                   [(a / 60.0, h0 / 34.0), (b / 60.0, h0 / 34.0), (b / 60.0, h1 / 34.0), (a / 60.0, h1 / 34.0)],
                   "storm clouds", [c0, c0, c1, c1])
    m = own(room, "drifting clouds", 5023, kind="walluv", params="[-1, 0, 0, 0, 0, 1, 0, 0, 1, 0]")
    m.air = True
    m.says["detail"] = 0.0
    dark, light = (0.0, 0.0, 0.0), (0.16, 0.20, 0.34)
    for (h0, c0), (h1, c1) in (((3.0, dark), (16.0, light)), ((16.0, light), (40.0, dark))):
        for k in range(16):
            a, b = 22.5 * k, 22.5 * (k + 1)
            r = far - 12.0
            m.face([toward(h0, a, r), toward(h0, b, r), toward(h1, b, r), toward(h1, a, r)],
                   [(a / 90.0, h0 / 50.0), (b / 90.0, h0 / 50.0), (b / 90.0, h1 / 50.0), (a / 90.0, h1 / 50.0)],
                   "drifting clouds", [c0, c0, c1, c1])


def flash(room, far=()):
    """What lights up when lightning flashes (the room's script shows it): glows behind the clouds at the
    places `far` (how high, which way round), and what the room itself adds."""
    m = own(room, "flash", FLASH)
    m.air = True
    m.says["detail"] = 0.0
    for high, round_ in far:
        h, a = math.radians(high), math.radians(round_)
        at = (300.0 * math.cos(h) * math.sin(a), 300.0 * math.sin(h), -300.0 * math.cos(h) * math.cos(a))
        shine(m, at, 120.0, (0.52, 0.62, 1.0), yaw=-round_, pitch=high)
        with m.placed(at, yaw=-round_, pitch=high):
            m.sheet((-13.0, -52.0, 1.0), (1, 0, 0), UP, [0.0, 26.0], [0.0, 90.0], "bolt", whole=(0, 0, 1, 1),
                    tint=(0.8, 0.85, 1.0))
    return m


def rain(room, x0, x1, z0, z1, high, foot=0.4, tint=(0.62, 0.70, 0.86), planes=2, fade=0.0):
    """Rain over a part of the room: sheets that cross, at two speeds. Where no roof hides their upper edge
    they begin with nothing and have their full strength `fade` lower."""
    for n, (key, speed) in enumerate(((5020, -52), (5021, -43))):
        m = own(room, f"rain {n + 1}", key, kind="walluv", params=f"[-1, 0, 0, 0, 0, 1, 0, 0, 0, {speed}]")
        m.air = True
        m.says["detail"] = 0.0
        for k in range(planes):
            t = (k + 0.33 + 0.34 * n) / planes
            x, z = x0 + (x1 - x0) * t, z0 + (z1 - z0) * t
            wide, deep, up = (x1 - x0) / 30.0, (z1 - z0) / 30.0, high / 46.0
            for low, top in ((foot, high - fade), (high - fade, high))[:2 if fade else 1]:
                faces = [([(x0, low, z), (x1, low, z), (x1, top, z), (x0, top, z)], wide),
                         ([(x, low, z1), (x, low, z0), (x, top, z0), (x, top, z1)], deep)]
                a, b = (up * (y - foot) / (high - foot) for y in (low, top))
                ends = [tint, tint, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0)] if low > foot else [tint] * 4
                for points, much in faces:
                    shift = 0.37 * (k + 3 * n)
                    uvs = [(shift, a), (shift + much, a), (shift + much, b), (shift, b)]
                    m.face(points, uvs, "rain", ends)
                    m.face(points[::-1], uvs[::-1], "rain", ends[::-1])


def cedar(m, x, z, top, r=2.7, sides=9, tint=DUSK, foot=True, rows=2):
    """One of the storm floor's pillars: an old cedar trunk with a bronze band, on a stone."""
    with m.placed((x, 0.0, z)):
        if foot:
            m.lathe([(r * 1.45, 0.0), (r * 1.45, 0.9), (r, 2.0)], 8, "dressed stone", tile=8.0, smooth=False,
                    tint=tint,
                    turn=22.5)
        start = 2.0 if foot else 0.0
        m.lathe([(r * (1.0 - 0.07 * k / rows), start + (top - start) * k / rows) for k in range(rows + 1)], sides,
                "cedar", around=1.0, tile=44.0, tint=tint)


def pale_lantern(room, x, y, z, top, watts=1700.0, scale=1.0):
    """A hung paper lantern that burns with a pale flame."""
    m = room.mesh("pale lanterns")
    m.shadow = False
    with m.placed((x, y, z), scale=scale):
        m.lathe([(1.35, -2.4), (2.25, -1.6), (2.65, 0.0), (2.25, 1.6), (1.35, 2.4)], 10, "pale lantern", around=2.0,
                whole=True)
        m.lathe([(0.0, -3.0), (1.35, -3.0), (1.35, -2.4)], 10, "iron", tile=8.0)
        m.lathe([(1.35, 2.4), (1.35, 3.0), (0.0, 3.2)], 10, "iron", tile=8.0)
    m.box(x - 0.12, x + 0.12, y + 3.0 * scale, top, z - 0.12, z + 0.12, "iron", faces="nsew", step=40.0)
    room.lamp(f"pale lantern {x:g} {z:g}", (x, y, z), watts, PALE, size=2.0)


def twin_doors(m, looking, at, middle, half, high, y0=0.0):
    """Sliding doors, one gold and one silver, in a wall that has a hole for them."""
    doorway(m, looking, at, middle, half, y0, high, "gold leaf")
    off = {"n": 1, "s": -1, "w": 1, "e": -1}[looking]
    low, far, part = ((middle, middle + half, (0.5, 0.0, 1.0, 1.0)) if looking in "ne" else
                      (middle - half, middle, (0.5, 0.0, 1.0, 1.0)))
    picture(m, looking, at - 2.4 * off + 0.9 * off, low, far, y0, y0 + high, "silver leaf", whole=part)


def bust(room, name, at, yaw, size=1.0, high=5.0):
    """A gold or silver dragon's neck and head on a plinth of stone, and where it bars the way."""
    m = room.mesh(f"{name} busts")
    with m.placed(at, yaw=yaw, scale=size):
        m.box(-4.0, 4.0, 0.0, high - 1.0, -4.0, 4.0, "dressed stone", tile=12.0, faces="nsew", tint=DUSK)
        m.box(-4.6, 4.6, high - 1.0, high, -4.6, 4.6, "dressed stone", tile=12.0, tint=DUSK)
        m.tube([(0.0, high - 0.4, -1.8), (0.0, high + 2.6, -2.4), (0.0, high + 5.6, -1.6), (0.0, high + 7.6, 0.6)],
               [2.4, 2.0, 1.6, 1.25], 8, f"{name} scales", around=2.0, tile=4.0)
        for k in range(4):              # the fins on its neck
            y, z = high + 1.4 + 1.7 * k, -4.4 + 0.28 * k * k
            m.face([(0.0, y - 1.0, z + 0.4), (0.0, y + 1.0, z + 0.5), (0.0, y + 0.9, z - 1.4)], None, "gilt")
            m.face([(0.0, y + 0.9, z - 1.4), (0.0, y + 1.0, z + 0.5), (0.0, y - 1.0, z + 0.4)], None, "gilt")
        with m.placed((0.0, high + 8.4, 1.4), pitch=10.0, scale=1.5):
            dragon_head(m, f"{name} scales", name)
    x, _, z = at
    return x - 4.8 * size, x + 4.8 * size, z - 4.8 * size, z + 4.8 * size


def sign(m, at, yaw=0.0):
    """A board on two posts."""
    with m.placed(at, yaw=yaw):
        for x in (-3.4, 3.4):
            m.box(x - 0.4, x + 0.4, 0.0, 8.6, -0.4, 0.4, "timber", tile=8.0, faces="nsew", step=9.0)
        m.box(-4.4, 4.4, 3.4, 7.6, -0.35, 0.55, "boards", tile=8.0, step=9.0, tint=(1.1, 1.0, 0.85))
        m.box(-5.0, 5.0, 8.6, 9.3, -1.4, 1.6, "roof tiles", tile=6.0, step=9.0)
        for k in range(5):              # its writing
            x = -3.0 + 1.5 * k
            m.box(x - 0.14, x + 0.14, 4.0 + 0.3 * (k % 2), 7.0 - 0.4 * (k % 3), 0.55, 0.60, "dark", faces="s",
                  step=9.0)


# --- 3A, the Landing ------------------------------------------------------------------------------------
R_X, R_N, R_S, R_TOP = 40.0, -36.0, 34.0, 48.0
R_HOLE, R_HOLE_R = (-19.0, -6.0), 9.0           # the hole in the roof


def landing(room):
    m = room.mesh("floor")
    m.floor(0.0, -R_X, R_X, R_N, R_S, "slate", tile=40.0, holes=[(-8.0, 8.0, R_N, R_S)])
    m.floor(0.0, -8.0, 8.0, R_N, R_S, "aisle stone", tile=16.0, tint=(0.60, 0.64, 0.82))
    walls, trim = room.mesh("walls"), room.mesh("timbers")
    walls.wall("s", R_S, -R_X, R_X, 0.0, R_TOP, "plaster", tile=32.0, holes=[(-11.0, 11.0, 0.0, 22.0)], tint=DUSK)
    walls.wall("n", R_N, -R_X, R_X, 0.0, R_TOP, "plaster", tile=32.0, holes=[(-12.0, 12.0, 0.0, 26.0)], tint=DUSK)
    twin_doors(trim, "n", R_N, 0.0, 12.0, 26.0)
    for looking, x in (("w", -R_X), ("e", R_X)):
        walls.wall(looking, x, R_N, R_S, 0.0, R_TOP, "plaster", tile=32.0, tint=DUSK)
        bays(trim, looking, x, (R_N + 1.3, -13.0, 11.0, R_S - 1.3), R_TOP - 4.0)
        for low, high in ((-11.0, 9.0),):
            walls.wall(looking, x + (0.4 if looking == "w" else -0.4), low, high, 12.0, 32.0, "window",
                       whole=(0, 0, 1, 1), tint=(0.62, 0.78, 1.5))
        hanging(trim, looking, x, 22.0, 4.4, 12.0, 31.0, "banner")
        hanging(trim, looking, x, -24.0, 4.4, 12.0, 31.0, "banner")
    bays(trim, "s", R_S, (-R_X + 1.3, -13.6, 13.6, R_X - 1.3), R_TOP - 4.0, doors=[(-14.9, 14.9)])
    bays(trim, "n", R_N, (-R_X + 1.3, -18.0, 18.0, R_X - 1.3), R_TOP - 4.0, doors=[(-15.0, 15.0)])
    way_down(room, R_S, "the second floor's light")
    m = room.mesh("ceiling")
    m.says = {"detail": 24.0}
    holed(m, R_TOP, -R_X, R_X, R_N, R_S, R_HOLE, R_HOLE_R, 31, "boards", up=False, tint=(0.36, 0.38, 0.52))
    for z in (R_N + 1.6, 12.0, R_S - 1.6):
        m.box(-R_X, R_X, R_TOP - 5.0, R_TOP, z - 1.6, z + 1.6, "timber", faces="nsb", step=16.0)
    # what fell through the roof, and the basin somebody put under the hole
    hx, hz = R_HOLE
    m = room.mesh("basin")
    with m.placed((hx, 0.0, hz)):
        m.lathe([(3.4, 0.0), (2.6, 0.9), (5.6, 2.2), (6.8, 4.0), (6.4, 4.3), (5.9, 3.5)], 14, "bronze", around=2.0,
                tile=14.0)
        ring_floor(m, 0.0, 6.0, 14, "ice", tile=14.0, y=3.5, tint=(0.10, 0.17, 0.30))
    rng = random.Random(3718)
    m = room.mesh("fallen tiles")
    for k in range(13):
        a, far = rng.uniform(0.0, 2 * math.pi), rng.uniform(8.0, 13.0)
        with m.placed((hx + far * math.sin(a), 0.25, hz + far * math.cos(a)), yaw=rng.uniform(0, 360),
                      pitch=rng.uniform(
                -8, 8)):
            m.box(-1.3, 1.3, -0.2, 0.3, -0.9, 0.9, "roof tiles", tile=5.0, faces="nsewt")
    rings = room.mesh("rings in the water")
    rings.air = True
    with rings.placed((hx, 0.0, hz)):
        ring_floor(rings, 0.0, 5.9, 14, "ripples", tile=12.0, y=3.58, tint=(0.8, 0.8, 0.8))
    rain(room, hx - 7.0, hx + 7.0, hz - 7.0, hz + 7.0, R_TOP + 2.0, foot=3.4, planes=1)
    wet = room.mesh("wet floor")
    wet.air = True
    ring_floor_at(wet, hx, hz, 7.0, 15.0, (0.10, 0.13, 0.20))
    # lightning in the hole, on the floor and in the windows
    m = flash(room)
    shine(m, (hx, R_TOP + 26.0, hz), 60.0, LIGHTNING, pitch=90.0)
    pool(m, hx, 0.1, hz, 20.0, mul(LIGHTNING, 0.72))
    for turn in (45.0, 135.0, 225.0, 315.0):
        with m.placed((hx, 0.0, hz), yaw=turn):
            m.face([(-9.0, 0.4, 0.0), (9.0, 0.4, 0.0), (7.0, R_TOP, 0.0), (-7.0, R_TOP, 0.0)],
                   [(0, 0), (1, 0), (1, 1), (0, 1)], "moonbeam", (0.55, 0.66, 1.0))
    for looking, x, yaw in (("w", -R_X + 0.9, 90.0), ("e", R_X - 0.9, -90.0)):
        picture(m, looking, x, -11.0, 9.0, 12.0, 32.0, "light", tint=(0.20, 0.27, 0.46))
        pool(m, x * 0.62, 0.1, -1.0, 15.0, mul(LIGHTNING, 0.34))
    m = room.mesh("storm over the roof")
    m.shadow, m.says = False, {"detail": 0.0}
    m.floor(R_TOP + 36.0, -80.0, 50.0, -60.0, 60.0, "storm clouds", tile=90.0, step=200.0, under=True,
            tint=(0.34, 0.42, 0.72))
    solid = [bust(room, "gold", (-19.0, 0.0, R_N + 8.0), 14.0, 0.95),
             bust(room, "silver", (19.0, 0.0, R_N + 8.0), -14.0, 0.95)]
    solid += stands(room, [(-24.0, 25.0), (24.0, 25.0), (31.0, -14.0)], watts=1300.0, tint=PALE, paper="pale paper")
    hung_lantern(room, 16.0, 40.0, 4.0, R_TOP, watts=3400.0, scale=1.1)
    hung_lantern(room, -8.0, 40.0, 22.0, R_TOP, watts=2400.0, scale=1.1)
    room.panel("the storm's light", (hx, R_TOP + 3.0, hz), (hx, 0.0, hz), 15.0, 15.0, 9000.0, (0.50, 0.62, 1.0))
    dim(room, "landing", (0.0, 36.0, 0.0), 5200.0, (0.62, 0.70, 1.0))
    room.lamp("the great doors", (0.0, 16.0, R_N + 22.0), 1500.0, (0.9, 0.86, 0.9), size=4.0)
    room.walk([(-R_X + 1.0, R_X - 1.0, R_N + 1.2, R_S - 0.6, 0.0)],
              [*solid, (hx - 7.0, hx + 7.0, hz - 7.0, hz + 7.0)])
    room.touch(4000, -11.0, 11.0, 0.0, 22.0, R_S - 2.4, R_S + 5.0)
    room.touch(4600, -12.0, 12.0, 0.0, 26.0, R_N - 5.0, R_N + 2.8)
    room.touch(4601, hx - 8.4, hx + 8.4, 0.0, 14.0, hz - 8.4, hz + 8.4)
    room.start(0.0, 0.0, 20.0, 180.0)
    room.camera("view from the stair", (22.0, 26.0, 30.0), (-10.0, 8.0, -24.0))


def ring_floor_at(m, x, z, r0, r1, tint):
    """A wet shine on the floor round a place: bright inside, nothing at its rim."""
    for k in range(14):
        a, b = (2 * math.pi * (k + n) / 14 for n in (0, 1))
        corners = ((r1, a), (r1, b), (r0, b), (r0, a))
        m.face([(x + r * math.sin(t), 0.12, z + r * math.cos(t)) for r, t in corners], None, "light",
               [(0.0, 0.0, 0.0), (0.0, 0.0, 0.0), tint, tint])


# --- 3B, the Hall of a Thousand Pillars ---------------------------------------------------------------------
S_CELL, S_HALF, S_TOP = 30.0, 75.0, 50.0
# From above, north up: a + is a pillar, and what stands between two pillars bars the way. The doors are in
# the middle of each side.
MAZE = ("+--+--+--+--+--+",
        "|              |",
        "+  +--+--+--+  +",
        "|     |        |",
        "+  +  +  +  +  +",
        "|  |  |  |     |",
        "+--+  +  +--+--+",
        "|     |        |",
        "+  +--+--+  +  +",
        "|              |",
        "+--+--+--+--+--+")
SCORCHED = (15.0, 15.0)
# which way the lamps go: gold ones to the west gate, pale ones to the east gate, a cell each
GOLD_WAY = ((1, 4), (0, 3), (1, 2), (0, 1))
PALE_WAY = ((3, 3), (2, 2), (3, 1), (4, 1))


def barriers():
    """Where the maze bars the way: pairs of neighbouring pillars."""
    def pillar(col, row):
        return S_CELL * col - S_HALF, S_CELL * row - S_HALF

    for n, line in enumerate(MAZE):
        for k, sign_ in enumerate(line):
            if sign_ == "-" and k % 3 == 1:
                yield pillar(k // 3, n // 2), pillar(k // 3 + 1, n // 2)
            elif sign_ == "|":
                yield pillar(k // 3, n // 2), pillar(k // 3, n // 2 + 1)


def rope_fence(m, half):
    """Two straw ropes with paper on them, from -half to half along x."""
    for y, sag, thick in ((7.6, 1.6, 0.55), (3.4, 0.7, 0.36)):
        m.tube([(-half + 2 * half * k / 8, y - sag * (1 - (k / 4 - 1) ** 2), 0.0) for k in range(9)], [thick] * 9, 5,
               "rope", tile=4.0, tint=(0.9, 0.86, 0.8))
    for k in range(5):
        x = half * (-0.72 + 0.36 * k)
        y = 7.6 - 1.6 * (1 - (x / half) ** 2) - 0.4
        for j in range(3):              # folded in zigzag, seen from both sides
            left = x + (0.5 if j % 2 else -0.5)
            face = [(left - 0.7, y - 1.2 * j - 1.4, 0.0), (left + 0.7, y - 1.2 * j - 1.4, 0.0),
                    (left + 0.7, y - 1.2 * j, 0.0), (left - 0.7, y - 1.2 * j, 0.0)]
            m.face(face, None, "white paper")
            m.face(face[::-1], None, "white paper")


def fallen_pillar(m, half, rng):
    """A pillar that lies between two others, broken in the middle."""
    gap = rng.uniform(-4.0, 4.0)
    for a, b, tilt in ((-half + 0.4, gap - 0.7, rng.uniform(0.0, 1.0)),
                       (gap + 0.9, half - 0.4, rng.uniform(-1.0, 0.0))):
        path = [(a, 2.6 + max(0.0, tilt), 0.3), (a + 0.01, 2.6 + max(0.0, tilt), 0.3),
                (b - 0.01, 2.6 + max(0.0, -tilt), -0.3),
                (b, 2.6 + max(0.0, -tilt), -0.3)]
        m.tube(path, [0.0, 2.6, 2.6, 0.0], 8, "cedar", around=1.0, tile=44.0, tint=DUSK)
    for _ in range(3):
        boulder(m, (gap + rng.uniform(-2.0, 2.0), 0.0, rng.choice((-2.6, 2.6))), rng.uniform(0.7, 1.2), rng,
                (0.5, 0.42, 0.36), sides=6)


def low_screen(m, half, name):
    """A low screen of painted panels, its back plain boards."""
    m.box(-half, half, 0.0, 1.1, -0.7, 0.7, "timber", tile=8.0, faces="nst", step=16.0, tint=DUSK)
    m.box(-half, half, 8.6, 9.5, -0.7, 0.7, "red lacquer", tile=8.0, step=16.0, tint=DUSK)
    for side, looking in ((0.35, "n"), (-0.35, "s")):
        m.wall(looking, side, -half, half, 1.1, 8.6, name, step=9.0, tile=15.0, tint=(0.80, 0.82, 0.95))
    for k in range(4):
        x = -half + 0.5 + (2 * half - 1.0) * k / 3
        m.box(x - 0.5, x + 0.5, 1.1, 8.6, -0.7, 0.7, "timber", tile=8.0, faces="nsew", step=9.0, tint=DUSK)


def pillar_hall(room):
    rng = random.Random(3719)
    m = room.mesh("floor")
    m.floor(0.0, -S_HALF, S_HALF, -S_HALF, S_HALF, "slate", tile=40.0)
    # the hall goes on past the ropes, darker and darker
    m = room.mesh("floor in the dark")
    m.says = {"detail": 0.0}
    for n, (near, tint) in enumerate(((S_HALF, 0.42), (S_HALF + S_CELL, 0.15))):
        far = near + S_CELL
        for a, b, c, d in ((-far, far, -far, -near), (-far, far, near, far), (-far, -near, -near, near),
                           (near, far, -near, near)):
            m.floor(0.0, a, b, c, d, "slate", tile=40.0, step=30.0, tint=mul(DUSK, tint * 0.30))
    edge = S_HALF + 2 * S_CELL
    for looking, at in (("n", -edge), ("s", edge), ("w", -edge), ("e", edge)):
        m.wall(looking, at, -edge, edge, 0.0, S_TOP + 10.0, "dark", step=200.0)
    near, dark = room.mesh("pillars"), room.mesh("pillars in the dark")
    near.says, dark.says = {"detail": 24.0}, {"detail": 0.0}
    gates = {(x, z) for x, z in ((-15, S_HALF), (15, S_HALF), (-15, -S_HALF), (15, -S_HALF), (-S_HALF, -15),
                                 (-S_HALF, 15),
                                 (S_HALF, -15), (S_HALF, 15))}
    for i in range(-2, 8):
        for j in range(-2, 8):
            x, z = S_CELL * i - S_HALF, S_CELL * j - S_HALF
            out = max(-i, i - 5, -j, j - 5, 0)
            if out:
                cedar(dark, x, z, S_TOP + 4.0, sides=6, tint=mul(DUSK, (0.24, 0.08)[out - 1]), foot=False, rows=1)
            elif (x, z) != SCORCHED:
                cedar(near, x, z, S_TOP - 4.0, r=3.0 if (x, z) in gates else 2.7)
    # beams from pillar to pillar, and the dark over them
    m = room.mesh("beams")
    m.says = {"detail": 40.0}
    for k in range(6):
        at = S_CELL * k - S_HALF
        m.box(-S_HALF, S_HALF, S_TOP - 5.0, S_TOP - 2.6, at - 1.2, at + 1.2, "timber", faces="nsb", step=30.0,
              tint=DUSK)
        m.box(at - 1.2, at + 1.2, S_TOP - 7.4, S_TOP - 5.0, -S_HALF, S_HALF, "timber", faces="ewb", step=30.0,
              tint=DUSK)
    m = room.mesh("ceiling")
    m.says = {"detail": 0.0}
    m.floor(S_TOP + 4.0, -edge, edge, -edge, edge, "boards", tile=40.0, step=60.0, under=True,
            tint=(0.05, 0.055, 0.09))
    # what bars the way
    ropes, trunks, screens = room.mesh("ropes"), room.mesh("fallen pillars"), room.mesh("low screens")
    for one in (ropes, trunks, screens):
        one.says = {"detail": 24.0}
    solid = []
    doors = [((-15.0, z), (15.0, z)) for z in (-S_HALF, S_HALF)] + [
        ((x, -15.0), (x, 15.0)) for x in (-S_HALF, S_HALF)]
    kinds = ["trunk", "screen", "trunk", "screen", "rope"]
    for n, (a, b) in enumerate(barriers()):
        if (a, b) in doors:
            continue
        outer = a[0] == b[0] and abs(a[0]) == S_HALF or a[1] == b[1] and abs(a[1]) == S_HALF
        middle, yaw = ((a[0] + b[0]) / 2, 0.0, (a[1] + b[1]) / 2), 0.0 if a[1] == b[1] else 90.0
        kind = "rope" if outer else kinds[n % len(kinds)]
        mesh = {"rope": ropes, "trunk": trunks, "screen": screens}[kind]
        with mesh.placed(middle, yaw=yaw):
            if kind == "rope":
                rope_fence(mesh, S_CELL / 2 - 2.6)
            elif kind == "trunk":
                fallen_pillar(mesh, S_CELL / 2 - 3.2, rng)
            else:
                low_screen(mesh, S_CELL / 2 - 2.6, "peeling")
        thick = 3.2 if kind == "trunk" else 1.4
        solid.append((a[0], b[0], a[1] - thick, a[1] + thick) if yaw == 0.0 else
                     (a[0] - thick, a[0] + thick, a[1], b[1]))
    # a wall with a gate in the middle of each side
    walls, trim = room.mesh("gate walls"), room.mesh("gates")
    for looking, at, half, high in (("s", S_HALF, 11.0, 24.0), ("w", -S_HALF, 10.0, 22.0), ("e", S_HALF, 10.0, 22.0),
                                    ("n", -S_HALF, 11.0, 24.0)):
        walls.wall(looking, at, -15.0, 15.0, 0.0, S_TOP - 7.4, "plaster", tile=32.0, tint=DUSK,
                   holes=[(-half, half, 0.0, high)])
        rail(trim, looking, at, -15.0, 15.0, S_TOP - 14.0, S_TOP - 12.0, 1.4, "timber")
        if looking == "s":
            twin_doors(trim, looking, at, 0.0, half, high)
        elif looking != "n":
            doorway(trim, looking, at, 0.0, half, 0.0, high, "gold leaf" if looking == "w" else "silver leaf",
                    frame="red lacquer" if looking == "w" else "timber")
    seal_door(room, "n", -S_HALF, 0.0)
    with trim.placed((0.0, 33.6, -S_HALF + 0.6)):
        trim.roundel(5.4, 20, "medallion")
    solid += [bust(room, "gold", (-19.5, 0.0, -S_HALF + 8.6), 20.0, 0.9),
              bust(room, "silver", (19.5, 0.0, -S_HALF + 8.6), -20.0, 0.9)]
    # the lamps that lead the way, and those at the gates
    def cell(i, j):
        return S_CELL * (i + 0.5) - S_HALF, S_CELL * (j + 0.5) - S_HALF

    for i, j in GOLD_WAY:
        x, z = cell(i, j)
        hung_lantern(room, x, 37.0, z, S_TOP + 4.0, watts=2500.0, scale=1.1)
    for i, j in PALE_WAY:
        x, z = cell(i, j)
        pale_lantern(room, x, 37.0, z, S_TOP + 4.0, watts=2900.0, scale=1.1)
    for z in (-13.0, 13.0):
        hung_lantern(room, -S_HALF + 5.0, 31.0, z, S_TOP - 7.0, watts=1900.0, scale=1.2)
        pale_lantern(room, S_HALF - 5.0, 31.0, z, S_TOP - 7.0, watts=2300.0, scale=1.2)
    room.lamp("the south doors", (0.0, 26.0, S_HALF - 12.0), 1900.0, WARM, size=3.0)
    room.lamp("the dragon gate", (0.0, 26.0, -S_HALF + 18.0), 2600.0, (0.86, 0.84, 1.0), size=3.0)
    # the scorched pillar, under a hole that lightning made in the roof
    x, z = SCORCHED
    m = room.mesh("scorched pillar")
    cedar(m, x, z, 34.0, tint=(0.085, 0.08, 0.10), rows=3)
    with m.placed((x, 34.0, z)):
        m.lathe([(2.5, 0.0), (1.7, 3.0), (0.9, 4.6), (0.0, 8.4)], 6, "cedar", tile=44.0, tint=(0.07, 0.065, 0.08),
                smooth=False)
    glow = room.mesh("embers in the pillar")
    glow.air = True
    for k, (turn, y, size) in enumerate(((20.0, 9.0, 2.0), (75.0, 15.0, 2.4), (130.0, 7.0, 1.7), (200.0, 12.0, 2.2),
                                         (260.0, 18.0, 2.0), (315.0, 8.0, 2.2))):
        with glow.placed((x, 0.0, z), yaw=turn):
            shine(glow, (0.0, y, 2.9), size, (0.75, 0.24, 0.05))
    hole = room.mesh("hole over the pillar")
    hole.air, hole.says = True, {"detail": 0.0}
    with hole.placed((x, S_TOP + 3.6, z), pitch=90.0):
        hole.roundel(11.0, 12, "storm clouds", (0.5, 0.62, 1.0))
    m = flash(room)
    shine(m, (x, S_TOP + 3.0, z), 24.0, LIGHTNING, pitch=90.0)
    pool(m, x, 0.1, z, 30.0, mul(LIGHTNING, 0.62))
    for turn in (0.0, 90.0, 180.0, 270.0):
        with m.placed((x, 0.0, z), yaw=turn + 20.0):
            m.sheet((-7.0, 36.0, 0.0), (1, 0, 0), UP, [0.0, 14.0], [0.0, S_TOP - 34.0], "bolt", whole=(0, 0.4, 1, 1))
            m.face([(-12.0, 0.4, 0.0), (12.0, 0.4, 0.0), (9.0, S_TOP + 2.0, 0.0), (-9.0, S_TOP + 2.0, 0.0)],
                   [(0, 0), (1, 0), (1, 1), (0, 1)], "moonbeam", (0.40, 0.50, 0.85))
    room.panel("the storm through the hole", (x, S_TOP + 2.0, z), (x, 0.0, z), 16.0, 16.0, 9000.0, (0.50, 0.62, 1.0))
    sign(room.mesh("sign"), (24.0, 0.0, 66.0), yaw=20.0)
    for a in (-1, 1):
        for b in (-1, 1):
            dim(room, f"hall {a} {b}", (36.0 * a, 42.0, 36.0 * b), 20000.0, (0.58, 0.66, 1.0), size=20.0)
    # floor between the pillars only: the camera keeps to the floor, and so out of them
    spare, lines = 5.0, [S_CELL * k - S_HALF for k in range(6)]
    rooms = [(a + spare, b - spare, -S_HALF + 1.2, S_HALF - 1.2, 0.0) for a, b in zip(lines, lines[1:])]
    rooms += [(max(a - spare, -S_HALF + 1.2), min(a + spare, S_HALF - 1.2), c + spare, d - spare, 0.0)
              for a in lines for c, d in zip(lines, lines[1:])]
    room.walk(rooms, [*solid, (18.6, 29.4, 64.0, 68.0)])
    room.touch(4000, -11.0, 11.0, 0.0, 22.0, S_HALF - 2.8, S_HALF + 5.0)
    room.touch(4600, -S_HALF - 5.0, -S_HALF + 2.8, 0.0, 22.0, -10.0, 10.0)
    room.touch(4601, S_HALF - 2.8, S_HALF + 5.0, 0.0, 22.0, -10.0, 10.0)
    room.touch(4602, -11.0, 11.0, 0.0, 24.0, -S_HALF - 5.0, -S_HALF + 2.8)
    room.touch(4603, 18.0, 30.0, 0.0, 12.0, 62.6, 69.4)
    room.touch(4604, x - 5.4, x + 5.4, 0.0, 16.0, z - 5.4, z + 5.4)
    room.start(0.0, 0.0, 60.0, 180.0)
    room.camera("view over the maze", (40.0, 40.0, 74.0), (-6.0, 6.0, 0.0))


# --- 3C, the Lightning Bridge --------------------------------------------------------------------------------
T_END, T_LAND, T_DECK, T_WIDE = 88.0, 60.0, 9.5, 20.0      # the gates, the bridge's ends, half its width, a landing's


def tower_front(room, side, leaf, lamps):
    """The front of a tower the bridge leads to, with its doors: in the east (side 1) or the west (-1)."""
    looking, at = ("e", T_END) if side > 0 else ("w", -T_END)
    walls, trim = room.mesh("tower walls"), room.mesh("tower timbers")
    walls.wall(looking, at, -30.0, 30.0, -4.0, 44.0, "plaster", tile=32.0, holes=[(-10.0, 10.0, 0.0, 22.0)],
               tint=DUSK)
    doorway(trim, looking, at, 0.0, 10.0, 0.0, 22.0, leaf)
    bays(trim, looking, at, (-28.6, -13.4, 13.4, 28.6), 41.0, doors=[(-14.7, 14.7)])
    for low, high in ((-26.0, -16.0), (16.0, 26.0)):
        walls.wall(looking, at - 0.4 * side, low, high, 14.0, 30.0, "window", whole=(0, 0, 0.5, 1), tint=lamps)
    # its roof: a skirt of tiles under a dark storey
    roof = room.mesh("tower roofs")
    roof.says = {"detail": 24.0}
    for y, out, half in ((33.0, 12.0, 36.0), (64.0, 9.0, 30.0)):
        near, far = at - out * side, at + 2.0 * side
        lip = [(near, y, half * side), (near, y, -half * side), (far, y + 9.0, -(half - 6.0) * side),
               (far, y + 9.0, (half - 6.0) * side)]
        roof.face(lip, [(0, 0), (half / 5.0, 0), (half / 5.0, 1.6), (0, 1.6)], "roof tiles", (0.7, 0.78, 1.1))
        roof.face([lip[1], lip[0], (far, y - 1.0, half * side), (far, y - 1.0, -half * side)],
                  [(0, 0), (4, 0), (4, 1), (0, 1)], "timber", mul(DUSK, 0.6))
        roof.box(*sorted((near - 0.4 * side, near + 0.6 * side)), y - 1.0, y + 0.8, -half, half, "gilt", tile=8.0,
                 step=30.0)
    walls.wall(looking, at + 1.0 * side, -26.0, 26.0, 42.0, 64.0, "plaster", tile=32.0, tint=mul(DUSK, 0.7))
    walls.wall(looking, at + 0.6 * side, -20.0, 20.0, 46.0, 58.0, "shoji", whole=(0, 0, 5, 1), tint=lamps)
    rock = room.mesh("tower foot")
    rock.says = {"detail": 0.0}
    rock.wall(looking, at, -34.0, 34.0, -90.0, -4.0, "far stone", tile=40.0, step=40.0, tint=(0.34, 0.44, 0.76))


def lightning_bridge(room):
    rng = random.Random(3720)
    deck = room.mesh("deck")
    deck.floor(0.0, -T_LAND, T_LAND, -T_DECK, T_DECK, "slate", tile=40.0)
    edge = room.mesh("edges")
    for z in (-T_DECK, T_DECK):
        side = 1 if z > 0 else -1
        edge.box(-T_LAND, T_LAND, -3.4, 1.0, *sorted((z - 0.8 * side, z + 1.2 * side)), "dressed stone", tile=12.0,
                 step=20.0,
                 faces="nst", tint=DUSK)
    edge.floor(-3.4, -T_LAND, T_LAND, -T_DECK, T_DECK, "dressed stone", tile=12.0, step=30.0, under=True,
               tint=mul(DUSK, 0.4))
    for side in (-1, 1):
        x0, x1 = sorted((T_LAND * side, T_END * side))
        deck.floor(0.0, x0, x1, -T_WIDE, T_WIDE, "slate", tile=40.0)
        for z in (-T_WIDE, T_WIDE):
            edge.box(x0, x1, -4.0, 0.0, *sorted((z, z + (1.0 if z > 0 else -1.0))), "dressed stone", tile=12.0,
                     faces="nst",
                     tint=DUSK)
            balustrade(edge, "n", z, x0, x1, material="red lacquer", high_=7.0)
        for low, high in ((-T_WIDE, -T_DECK - 1.0), (T_DECK + 1.0, T_WIDE)):
            balustrade(edge, "e", T_LAND * side, low, high, material="red lacquer", high_=7.0)
            edge.box(*sorted((T_LAND * side, (T_LAND - 1.0) * side)), -4.0, 0.0, low, high, "dressed stone",
                     tile=12.0, tint=DUSK)
    piers = room.mesh("piers")
    piers.says = {"detail": 0.0}
    for x in (-54.0, -20.0, 20.0, 54.0):
        piers.box(x - 5.0, x + 5.0, -90.0, -3.4, -7.4, 7.4, "far stone", tile=30.0, step=40.0, faces="nsew",
                  tint=(0.30, 0.38, 0.66))
    # three bronze plates, spears of bronze beside them, and straw mats between
    plates, marks = room.mesh("bronze plates"), room.mesh("scorch marks")
    spears = room.mesh("spears")
    for n, x in enumerate(BOLT_X):
        with plates.placed((x, 0.12, 0.0), pitch=-90.0):
            plates.roundel(6.6, 20, "bronze", (0.9, 0.9, 1.0))
        with plates.placed((x, 0.0, 0.0)):
            ring_floor(plates, 6.6, 8.0, 20, "gilt", around=8, y=0.16, tint=(0.75, 0.74, 0.8))
        for z in (-8.4, 8.4):
            with spears.placed((x, 1.0, z)):
                spears.lathe([(1.2, 0.0), (0.9, 1.6), (0.45, 2.4), (0.34, 24.0)], 6, "bronze", tile=14.0)
                spears.lathe([(0.34, 24.0), (1.0, 25.4), (0.0, 32.0)], 4, "gilt", tile=8.0, smooth=False)
                for turn in (0.0, 180.0):
                    with spears.placed((0.0, 24.6, 0.0), yaw=turn + 90.0):
                        spears.tube([(0.0, 0.0, 0.0), (1.8, 0.4, 0.0), (2.4, 2.4, 0.0)], [0.34, 0.28, 0.0], 4, "gilt",
                                    tile=6.0)
        for _ in range(7):
            a, far = rng.uniform(0.0, 2 * math.pi), rng.uniform(4.0, 11.0)
            px, pz = x + far * math.sin(a), min(8.0, max(-8.0, far * math.cos(a)))
            with marks.placed((px, 0.10, pz), yaw=math.degrees(a)):
                long = rng.uniform(1.2, 3.0)
                marks.face([(-0.45, 0.0, long), (0.45, 0.0, long), (0.12, 0.0, -long), (-0.12, 0.0, -long)], None,
                           "dark")
    mats = room.mesh("straw mats")
    for x in (20.0, -20.0):
        mats.box(x - 5.6, x + 5.6, 0.0, 0.5, -8.2, 8.2, "straw", tile=8.0, faces="nsewt", step=9.0,
                 tint=(0.95, 0.92, 0.82))
        for z in (-8.2, 7.4):
            mats.box(x - 5.7, x + 5.7, 0.0, 0.62, z, z + 0.8, "red lacquer", tile=8.0, faces="nsewt")
    for x in (57.6, -57.6):
        mats.box(x - 2.2, x + 2.2, 0.0, 0.5, -8.2, 8.2, "straw", tile=8.0, faces="nsewt", step=9.0,
                 tint=(0.95, 0.92, 0.82))
    # what hums, and what strikes
    for n, x in enumerate(BOLT_X):
        warn = own(room, f"humming plate {n + 1}", WARN + n)
        warn.air = True
        warn.says["detail"] = 0.0
        pool(warn, x, 0.15, 0.0, 11.0, (0.26, 0.40, 1.0))
        pool(warn, x, 0.25, 0.0, 6.0, (0.30, 0.44, 0.9))
        for z in (-8.4, 8.4):
            shine(warn, (x, 30.0, z), 5.0, (0.40, 0.55, 1.0), yaw=90.0)
            shine(warn, (x, 30.0, z), 5.0, (0.40, 0.55, 1.0), yaw=-90.0)
        for turn in (0.0, 60.0, 120.0, 180.0, 240.0, 300.0):
            with warn.placed((x, 0.0, 0.0), yaw=turn):
                warn.sheet((1.6, 0.0, 2.2), (1, 0, 0), UP, [0.0, 2.6], [0.0, 7.0], "bolt", whole=(0, 0, 1, 0.5),
                           tint=(0.75, 0.8, 1.0))
        bolt = own(room, f"bolt {n + 1}", BOLT + n)
        bolt.air = True
        bolt.says["detail"] = 0.0
        for turn in (0.0, 90.0, 180.0, 270.0):
            with bolt.placed((x, 0.0, 0.0), yaw=turn):
                bolt.sheet((-10.0, 0.0, 0.0), (1, 0, 0), UP, [0.0, 20.0], [0.0, 70.0, 140.0], "bolt",
                           whole=(0, 0, 1, 1), tint=(0.50, 0.54, 0.68))
                shine(bolt, (0.0, 6.0, 0.0), 14.0, (0.16, 0.21, 0.40))
        pool(bolt, x, 0.3, 0.0, 22.0, (0.34, 0.42, 0.72))
        pool(bolt, x, 0.4, 0.0, 10.0, (0.44, 0.50, 0.64))
    tower_front(room, 1, "silver leaf", (0.55, 0.62, 0.95))
    tower_front(room, -1, "gold leaf", (1.0, 0.86, 0.55))
    sign(room.mesh("sign"), (68.0, 0.0, -13.6), yaw=35.0)
    storm(room)
    clouds_below(room, tint=(0.16, 0.20, 0.36))
    rain(room, -86.0, 86.0, -46.0, 46.0, 74.0, foot=-24.0, planes=4, tint=(0.25, 0.30, 0.42))
    solid = stands(room, [(82.0, -16.0), (82.0, 16.0), (-82.0, -16.0), (-82.0, 16.0)], watts=1500.0)
    for x in (-52.0, 0.0, 52.0):
        room.lamp(f"over the bridge {x:g}", (x, 34.0, 0.0), 2600.0, (0.60, 0.70, 1.0), size=8.0, shadow=False)
    room.sun("light behind the clouds", (-60.0, 200.0, 90.0), (0.0, 0.0, 0.0), 1.1, (0.52, 0.64, 1.0), wide=8.0)
    dim(room, "bridge", (0.0, 60.0, 0.0), 14000.0, (0.52, 0.62, 1.0), size=40.0)
    room.walk([(-T_LAND, T_LAND, -T_DECK + 0.8, T_DECK - 0.8, 0.0),
               (T_LAND, T_END - 1.0, -T_WIDE + 1.2, T_WIDE - 1.2, 0.0),
               (-T_END + 1.0, -T_LAND, -T_WIDE + 1.2, T_WIDE - 1.2, 0.0)],
              [*solid, (63.0, 73.0, -18.0, -9.6),
               *((*sorted((T_LAND * s, (T_LAND + 1.2) * s)), *sorted((T_DECK * t, T_WIDE * t)))
                                                   for s in (-1, 1) for t in (-1, 1))])
    room.touch(4000, T_END - 2.8, T_END + 5.0, 0.0, 22.0, -10.0, 10.0)
    room.touch(4600, -T_END - 5.0, -T_END + 2.8, 0.0, 22.0, -10.0, 10.0)
    room.touch(4601, 61.6, 74.4, 0.0, 14.0, -18.0, -8.2)
    room.start(78.0, 0.0, 0.0, 270.0)
    room.camera("view along the bridge", (104.0, 30.0, 26.0), (-10.0, 4.0, 0.0))


# --- 3D, the Gold Altar -----------------------------------------------------------------------------------------
U_W, U_E, U_HALF, U_TOP = -48.0, 44.0, 36.0, 48.0
U_GAP = (8.0, 24.0, 0.0, 20.0)                  # the way through the cracked wall


def gold_altar(room):
    rng = random.Random(3721)
    m = room.mesh("floor")
    m.floor(0.0, U_W, U_E, -U_HALF, U_HALF, "slate", tile=40.0)
    walls, trim = room.mesh("walls"), room.mesh("timbers")
    worn = (0.80, 0.78, 0.84)
    walls.wall("e", U_E, -U_HALF, U_HALF, 0.0, U_TOP, "peeling", tile=40.0, holes=[(-10.0, 10.0, 0.0, 22.0)],
               tint=worn)
    walls.wall("w", U_W, -U_HALF, U_HALF, 0.0, U_TOP, "peeling", tile=40.0, tint=worn)
    walls.wall("s", U_HALF, U_W, U_E, 0.0, U_TOP, "peeling", tile=40.0, tint=worn)
    walls.wall("n", -U_HALF, U_W, U_E, 0.0, U_TOP, "peeling", tile=40.0, holes=[U_GAP], tint=worn)
    doorway(trim, "e", U_E, 0.0, 10.0, 0.0, 22.0, "gold leaf")
    bays(trim, "e", U_E, (-U_HALF + 1.3, -13.4, 13.4, U_HALF - 1.3), U_TOP - 4.0, doors=[(-14.7, 14.7)])
    bays(trim, "n", -U_HALF, (U_W + 1.3, -22.0, 0.0, 32.0, U_E - 1.3), U_TOP - 4.0,
         doors=[(U_GAP[0] - 0.4, U_GAP[1] + 0.4)])
    bays(trim, "s", U_HALF, (U_W + 1.3, -22.0, 0.0, 22.0, U_E - 1.3), U_TOP - 4.0)
    m = room.mesh("ceiling")
    m.says = {"detail": 24.0}
    m.floor(U_TOP, U_W, U_E, -U_HALF, U_HALF, "coffers", tile=11.0, step=16.0, under=True, tint=(0.70, 0.72, 0.9))
    for x in (-20.0, 12.0):
        m.box(x - 1.6, x + 1.6, U_TOP - 5.0, U_TOP, -U_HALF, U_HALF, "timber", faces="ewb", step=16.0)
    # the cracked wall: whole until somebody pushes it
    x0, x1, _, high = U_GAP
    m = own(room, "cracked wall", CRACK)
    m.wall("n", -U_HALF, x0, x1, 0.0, high, "peeling", tile=40.0, tint=worn)
    m.sheet((x0 + 1.4, 0.0, -U_HALF + 0.14), (1, 0, 0), UP, [0.0, 6.6, 13.2], [0.0, 9.0, 19.4], "crack",
            whole=(0, 0, 1, 1))
    m = room.mesh("way through")
    back = opening(m, "n", -U_HALF, x0, x1, 0.0, high, 9.0, "cave rock", tile=24.0)
    m.wall("n", back, x0, x1, 0.0, high, "night", tint=(0.010, 0.018, 0.045))
    m = own(room, "broken wall", GAP)
    edge = [(x0, high * k / 9, 1, 0) for k in range(9)] + [(x0, high, 1, -1)]          # its ragged edge
    edge += [(x0 + (x1 - x0) * k / 8, high, 0, -1) for k in range(1, 8)] + [(x1, high, -1, -1)]
    edge += [(x1, high * k / 9, -1, 0) for k in reversed(range(9))]
    broken = [(x + way * d, y + down * d) for x, y, way, down in edge for d in (rng.choice((0.5, 1.1, 2.2, 3.1)),)]
    for (ax, ay, _, _), (bx, by, _, _), a, b in zip(edge, edge[1:], broken, broken[1:]):
        face = [(*p, -U_HALF - 0.05) for p in ((ax, ay), a, b, (bx, by))]
        m.face(face, [(p[0] / 40.0, p[1] / 40.0) for p in face], "peeling", worn)
        deep = [(*a, -U_HALF - 0.05), (*a, -U_HALF - 1.6), (*b, -U_HALF - 1.6),
                (*b, -U_HALF - 0.05)]     # and how thick it is
        m.face(deep, [(0.0, 0.0), (0.0, 0.1), (0.1, 0.1), (0.1, 0.0)], "cave rock", (0.62, 0.50, 0.40))
    for k, (x, z, size) in enumerate(((9.0, -33.6, 1.7), (11.4, -31.4, 1.0), (23.0, -33.4, 1.9), (21.2, -30.8, 1.1),
                                      (24.6, -30.6, 0.8), (8.0, -29.6, 0.7), (12.8, -36.4, 1.0), (20.6, -37.0, 1.2))):
        boulder(m, (x, 0.0, z), size, rng, (0.62, 0.50, 0.40), sides=6)
    light = room.mesh("light in the way through")
    light.air = True
    shine(light, (16.0, 9.0, back + 0.6), 13.0, (0.12, 0.22, 0.46))
    # the kirin's seat in the west: its picture on a gold screen, spears of bronze that lightning climbs
    m = room.mesh("seat")
    for half, y, near in ((21.0, 1.5, -27.0), (17.0, 3.0, -31.0)):
        m.box(U_W, near, y - 1.5, y, -half, half, "dressed stone", tile=12.0, faces="enst", tint=(0.92, 0.84, 0.72))
    screen = room.mesh("screen")
    with screen.placed((U_W + 2.6, 3.0, 0.0), yaw=90.0):
        screen.sheet((-14.0, 1.6, 0.0), (1, 0, 0), UP, [0.0, 7.0, 14.0, 21.0, 28.0], [0.0, 7.0, 14.0, 21.0, 28.0],
                     "kirin",
                     whole=(0, 0, 1, 1), tint=(0.95, 0.95, 0.95))
        for x in (-15.0, 14.0):
            screen.box(x, x + 1.0, 0.0, 31.0, -0.6, 0.8, "red lacquer", tile=8.0, faces="nsew", step=9.0)
        for y in (0.4, 29.6):
            screen.box(-15.0, 15.0, y, y + 1.2, -0.6, 0.9, "red lacquer", tile=8.0, step=9.0)
        screen.box(-16.0, 16.0, 30.8, 32.0, -0.8, 1.4, "gilt", tile=8.0, step=9.0)
    arcs = room.mesh("lightning on the spears")
    arcs.air = True
    for z in (-18.0, 18.0):
        with m.placed((-41.0, 3.0, z)):
            m.lathe([(2.0, 0.0), (1.5, 1.2), (0.6, 2.2), (0.45, 25.0)], 7, "bronze", tile=14.0)
            m.lathe([(0.45, 25.0), (1.3, 26.6), (0.0, 34.0)], 4, "gilt", tile=8.0, smooth=False)
        for turn in (30.0, 90.0, 150.0):
            with arcs.placed((-41.0, 5.0, z), yaw=turn):
                arcs.sheet((-1.7, 0.0, 0.8), (1, 0, 0), UP, [0.0, 3.4], [0.0, 24.0], "bolt", whole=(0, 0, 1, 1),
                           tint=(0.55, 0.62, 0.85))
        shine(arcs, (-39.4, 29.0, z), 6.0, (0.26, 0.36, 0.80), yaw=90.0)
        room.lamp(f"spear {z:g}", (-37.0, 26.0, z * 0.95), 1500.0, (0.55, 0.66, 1.0), size=2.0)
    m.box(-40.4, -35.6, 8.6, 9.6, -6.6, 6.6, "gold leaf", faces="nsewtb", whole=(0.1, 0.6, 0.9, 0.9), grain=False)
    for z in (-5.6, 5.6):
        m.box(-39.8, -36.2, 3.0, 8.6, z - 0.6, z + 0.6, "red lacquer", tile=8.0, faces="nsew")
    scale_on_its_stand(room, (-38.0, 9.6, 0.0), 90.0, True)
    chest(room, LID_SHUT, LID_OPEN, LID_GLOW, (-37.0, 0.0, 28.6), yaw=135.0, scale=1.05)
    charms(room, (-37.0, 0.0, 28.6), yaw=135.0)
    # its hoofprints, burnt into the floor from the door to the seat, and still hot
    prints = room.mesh("hoofprints")
    prints.air, prints.says = True, {"detail": 0.0}
    for k in range(13):
        x, side = 32.0 - 4.7 * k, 1 if k % 2 else -1
        z = 2.5 * side + 2.0 * math.sin(k * 0.5)
        with prints.placed((x, 0.14, z), yaw=90.0 + 9.0 * math.cos(k * 0.5)):
            with prints.placed(pitch=-90.0):
                prints.sheet((-2.7, -2.7, 0.0), (1, 0, 0), UP, [0.0, 5.4], [0.0, 5.4], "hoofprint",
                             whole=(0, 0, 1, 1),
                             tint=mul(WHITE, 0.42 + 0.045 * k))
    # the incense, long cold
    m = room.mesh("incense")
    with m.placed((-20.0, 0.0, -22.0)):
        m.lathe([(2.6, 0.0), (1.4, 0.8), (1.2, 3.4), (3.6, 5.2), (3.9, 7.4), (3.2, 7.4), (0.0, 6.6)], 10, "bronze",
                around=2.0, tile=14.0)
        for k in range(5):
            a = 1.3 * k
            m.tube([(1.3 * math.sin(a), 6.6, 1.3 * math.cos(a)),
                    (1.7 * math.sin(a), 10.4 - 0.5 * k, 1.7 * math.cos(a))],
                   [0.14, 0.12], 3, "straw", tile=4.0)
    pillars = room.mesh("pillars")
    places = ((-24.0, -33.4), (42.4, -34.4), (42.4, 34.4))         # none before the chest
    for x, z in places:
        cedar(pillars, x, z, U_TOP - 5.0, r=2.4, tint=(0.80, 0.74, 0.78))
    solid = stands(room, [(36.0, -18.0), (36.0, 18.0)], watts=1500.0)
    hung_lantern(room, 12.0, 40.0, -14.0, U_TOP, watts=3400.0, scale=1.1)
    hung_lantern(room, 12.0, 40.0, 14.0, U_TOP, watts=3400.0, scale=1.1)
    room.lamp("before the screen", (-28.0, 26.0, 0.0), 3000.0, (1.0, 0.80, 0.55), size=4.0)
    room.lamp("hot stone", (0.0, 5.0, 0.0), 500.0, (1.0, 0.45, 0.18), size=8.0, shadow=False)
    dim(room, "gold altar", (0.0, 36.0, 0.0), 5600.0, (0.74, 0.72, 0.95))
    room.walk(without([(U_W + 1.0, U_E - 1.0, -U_HALF + 1.2, U_HALF - 1.2, 0.0)], U_W, -27.0, -21.0, 21.0),
              [*solid, (-27.0, -25.0, -21.6, 21.6), (U_W, -31.4, 22.0, U_HALF), (-24.0, -16.0, -26.0, -18.0),
               *((x - 4.0, x + 4.0, z - 4.0, z + 4.0) for x, z in places)])
    room.touch(4000, U_E - 2.8, U_E + 5.0, 0.0, 22.0, -10.0, 10.0)
    room.touch(4600, -36.0, -24.6, 0.0, 14.0, -8.0, 8.0)
    room.touch(4601, -43.0, -28.6, 0.0, 10.0, 21.0, 35.0)
    room.touch(4602, x0, x1, 0.0, 20.0, -U_HALF - 5.0, -U_HALF + 2.8)
    room.touch(4603, 0.0, 20.0, 0.0, 14.0, U_HALF - 2.8, U_HALF + 5.0)
    room.touch(4604, -25.0, -15.0, 0.0, 12.0, -27.0, -17.0)
    room.start(34.0, 0.0, 0.0, 270.0)
    room.camera("view from the door", (66.0, 28.0, 10.0), (-20.0, 12.0, -2.0))


# --- 3H, the Echo Chamber ---------------------------------------------------------------------------------------
V_R, V_SIDES, V_WALL, V_TOP = 38.0, 12, 22.0, 46.0


def inside(m, profile, sides, material, tile=24.0, tint=WHITE, but=()):
    """The inside of a round room of so many flat sides, one of them in the south: `profile` is (how far its
    sides are, y) from the bottom up. `but` are the sides left out of its lowest row."""
    for (r0, y0), (r1, y1) in zip(profile, profile[1:]):
        for k in range(sides):
            if k in but and y0 == profile[0][1]:
                continue
            with m.placed(yaw=360.0 * k / sides):
                w0, w1 = (r * math.tan(math.pi / sides) for r in (r0, r1))
                up = math.hypot(r1 - r0, y1 - y0)
                points = [(w0, y0, r0), (-w0, y0, r0), (-w1, y1, r1), (w1, y1, r1)]
                m.face(points, [(-w0 / tile + k * 0.37, y0 / tile), (w0 / tile + k * 0.37, y0 / tile),
                                (w1 / tile + k * 0.37, (y0 + up) / tile), (-w1 / tile + k * 0.37, (y0 + up) / tile)],
                       material, tint)


def echo_chamber(room):
    rng = random.Random(3722)
    m = room.mesh("floor")
    ring_floor(m, 0.0, 11.0, 24, "dressed stone", tile=14.0, tint=COOL)
    ring_floor(m, 11.0, 13.4, 24, "inlay", around=6)
    for r0, r1 in ((13.4, 24.0), (24.0, 34.0)):
        ring_floor(m, r0, r1, 24, "slate", tile=40.0, tint=(1.1, 1.15, 1.3))
    ring_floor(m, 34.0, V_R / math.cos(math.pi / V_SIDES), 24, "dressed stone", tile=14.0, tint=COOL)
    walls = room.mesh("walls")
    inside(walls, [(V_R, 0.0), (V_R, V_WALL), (30.0, 36.0), (15.0, V_TOP), (0.0, V_TOP + 2.0)], V_SIDES, "cave rock",
           tint=(0.60, 0.68, 0.94), but=(0,))
    wide = V_R * math.tan(math.pi / V_SIDES)
    walls.wall("s", V_R, -wide, wide, 0.0, V_WALL, "cave rock", tile=24.0, holes=[(-7.4, 7.4, 0.0, 18.0)],
               tint=(0.60, 0.68, 0.94))
    m = room.mesh("the crack")
    back = opening(m, "s", V_R, -7.4, 7.4, 0.0, 18.0, 8.0, "cave rock", tile=24.0)
    m.wall("s", back, -7.4, 7.4, 0.0, 18.0, "night", tint=(0.030, 0.017, 0.006))
    for x, size in ((-8.6, 1.8), (8.8, 1.6), (-6.4, 0.9), (6.6, 1.0)):
        boulder(m, (x, 0.0, V_R - 2.0), size, rng, (0.50, 0.52, 0.60), sides=6)
    room.lamp("light from the altar", (0.0, 9.0, V_R + 2.0), 700.0, WARM, size=3.0)
    # a band of carved waves round the wall
    band = room.mesh("carved waves")
    for k in range(1, V_SIDES):
        with band.placed(yaw=360.0 * k / V_SIDES):
            band.wall("s", V_R - 0.3, -wide, wide, 13.0, 17.0, "inlay", whole=(0, 0, 2, 1))
    # the great bowl that sounds by itself, and its waves over the floor
    m = room.mesh("great bowl")
    m.lathe([(6.6, 0.0), (6.6, 1.2), (5.6, 1.8), (0.0, 1.8)], 12, "cloth", around=4.0, tile=8.0,
            tint=(0.36, 0.06, 0.05))
    m.lathe([(3.4, 1.8), (6.0, 2.8), (7.6, 5.4), (8.0, 8.6), (7.4, 8.8), (6.9, 5.6), (4.6, 3.6), (0.0, 3.2)], 18,
            "bronze",
            around=2.0, tile=16.0, tint=(1.25, 1.2, 1.1))
    waves = own(room, "waves of sound", 5022, kind="walluv", params="[-1, 0, 0, 0, 0, 1, 0, 0, 0, -9]")
    waves.air = True
    for n, (r0, r1) in enumerate(((9.0, 17.0), (17.0, 25.0), (25.0, 33.0))):
        for k in range(24):
            a, b = 2 * math.pi * k / 24, 2 * math.pi * (k + 1) / 24
            corners = ((r1, a, 0.0), (r1, b, 0.0), (r0, b, 1.0), (r0, a, 1.0))
            much = [0.62 * (1.0 - (r - 9.0) / 24.0) for r, _, _ in corners]
            waves.face([(r * math.sin(t), 0.12, r * math.cos(t)) for r, t, _ in corners],
                       [(8 * t / (2 * math.pi), v) for _, t, v in corners], "echo", [mul(WHITE, q) for q in much])
    # crystals along the wall, and the singing tubes under the roof
    stones, glow = room.mesh("crystals"), room.mesh("shine of the crystals")
    glow.air = True
    solid = [(-8.4, 8.4, -8.4, 8.4)]
    for turn, size in ((62.0, 1.25), (92.0, 0.8), (118.0, 1.1), (242.0, 1.05), (270.0, 0.85), (300.0, 1.3),
                       (212.0, 0.7),
                       (148.0, 0.75)):
        a = math.radians(turn)
        x, z = 33.0 * math.sin(a), 33.0 * math.cos(a)
        for k in range(5):
            tall, lean = rng.uniform(5.0, 11.0) * size * (1.35 if k == 0
                                                          else 0.8), 0.0 if k == 0 else rng.uniform(16.0, 34.0)
            thick = rng.uniform(0.9, 1.5) * size
            with stones.placed((x, -0.4, z), yaw=turn + 180.0 + 72.0 * k):
                with stones.placed((0.0, 0.0, 0.9 * size if k else 0.0), pitch=lean):
                    stones.lathe([(thick * 0.8, 0.0), (thick, tall * 0.72), (0.0, tall)], 5, "bright crystal",
                                 tile=9.0,
                                 smooth=False, tint=(0.62, 0.78, 1.0))
        with glow.placed((x * 0.94, 5.0 * size, z * 0.94), yaw=turn + 180.0):
            glow.roundel(11.0 * size, 12, "glow", (0.10, 0.20, 0.42))
        room.lamp(f"crystals {turn:g}", (x * 0.88, 8.0, z * 0.88), 1100.0 * size, (0.46, 0.68, 1.0), size=3.0)
        solid.append((x - 4.4 * size, x + 4.4 * size, z - 4.4 * size, z + 4.4 * size))
    tubes = room.mesh("singing tubes")
    for k in range(16):
        a = 2 * math.pi * k / 16
        low = 33.5 + 2.6 * math.sin(3 * a)
        with tubes.placed((13.0 * math.sin(a), 0.0, 13.0 * math.cos(a))):
            tubes.lathe([(0.0, low), (0.75, low), (0.75, 42.0)], 6, "bronze", tile=14.0)
            tubes.box(-0.1, 0.1, 42.0, V_TOP + 1.0, -0.1, 0.1, "rope", tile=4.0, faces="nsew", step=20.0)
    # the chest that hums
    m = room.mesh("step")
    m.box(-9.0, 9.0, 0.0, 1.4, -36.0, -22.0, "dressed stone", tile=12.0, faces="nsewt", tint=COOL)
    chest(room, LID_SHUT, LID_OPEN, LID_GLOW, (0.0, 1.4, -29.0), scale=1.15)
    hum = room.mesh("the chest's hum")
    hum.air = True
    pool(hum, 0.0, 1.5, -28.0, 11.0, (0.20, 0.34, 0.66))
    solid.append((-9.4, 9.4, -37.0, -21.6))
    room.lamp("over the chest", (0.0, 20.0, -24.0), 1500.0, (0.72, 0.80, 1.0), size=2.0)
    dim(room, "echo chamber", (0.0, 30.0, 0.0), 4200.0, (0.56, 0.68, 1.0))
    room.walk(strips(V_R - 1.4, V_SIDES), solid)
    room.touch(4000, -7.4, 7.4, 0.0, 18.0, V_R - 3.0, V_R + 6.0)
    room.touch(4600, -6.4, 6.4, 0.0, 12.0, -33.0, -20.4)
    room.touch(4601, -9.8, 9.8, 0.0, 12.0, -9.8, 9.8)
    room.start(0.0, 0.0, 26.0, 180.0)
    room.camera("view from the crack", (16.0, 26.0, 52.0), (0.0, 8.0, -10.0))


# --- 3E, the Rain Garden ------------------------------------------------------------------------------------------
W_X, W_N, W_S, W_TOP = 84.0, -46.0, 42.0, 40.0
W_BED = -7.0                                    # the pools' beds
W_POOLS = ((21.0, 58.0, -3.7), (-17.0, 17.0, -2.2), (-58.0, -21.0, -0.7))     # from, to, water: the lowest first
W_Z = (-24.0, 31.0)
W_GATE = (-5.0, 9.0)                            # the gaps in the dams, and the ramps at both ends
W_RAMP = 14.0
W_EAVE = W_Z[0] + 1.5                            # the roof over the walk ends over the pools' edge


def wheel(m, at):
    """A bronze wheel on a stand, which faces south."""
    with m.placed(at):
        m.box(-3.4, 3.4, 0.0, 1.4, -1.8, 1.8, "dressed stone", tile=8.0, faces="nsewt", tint=DUSK)
        m.box(-1.0, 1.0, 1.4, 7.6, -1.6, 0.2, "timber", tile=8.0, faces="nsewt")
        with m.placed((0.0, 7.0, 1.4)):
            ring = [(3.3 * math.sin(math.pi * k / 7), 3.3 * math.cos(math.pi * k / 7), 0.0) for k in range(15)]
            m.tube(ring, [0.42] * 15, 5, "bronze", tile=8.0, outward=lambda _: (0.0, 0.0, 1.0), tint=(1.3, 1.25, 1.1))
            for k in range(6):
                a = math.pi * k / 3
                m.tube([(0.0, 0.0, 0.0), (4.4 * math.sin(a), 4.4 * math.cos(a), 0.0)], [0.26, 0.2], 4, "bronze",
                       tile=8.0,
                       outward=lambda _: (0.0, 0.0, 1.0), tint=(1.2, 1.15, 1.0))
        m.box(-0.8, 0.8, 6.2, 7.8, 0.2, 2.2, "gilt", tile=6.0, faces="nsewt")


def rain_garden(room):
    rng = random.Random(3723)
    z0, z1 = W_Z
    g0, g1 = W_GATE
    m = room.mesh("floor")
    m.floor(0.0, -W_X, -58.0, W_N, W_S, "slate", tile=40.0)
    m.floor(0.0, 58.0, W_X, W_N, W_S, "slate", tile=40.0)
    m.floor(0.0, -58.0, 58.0, W_N, z0, "boards", tile=24.0, turn=True, tint=(0.80, 0.82, 0.96))
    # the pools: their walls, the dams between them, the ramps at both ends
    stone, wet = own(room, "pool walls", POOL_LID, kind="ground"), (0.92, 0.98, 1.15)
    stone.shadow = True
    stone.wall("s", z0, -58.0, 58.0, W_BED, 0.0, "ashlar", tile=16.0, tint=wet)
    stone.box(-59.0, 59.0, 0.0, 0.8, z0 - 1.4, z0 + 0.6, "dressed stone", tile=12.0, tint=DUSK, faces="nsewt")
    stone.wall("n", z1, -58.0, 58.0, W_BED, 1.6, "ashlar", tile=16.0, tint=wet, holes=[(34.0, 46.0, W_BED, -2.6)])
    for side in (-1, 1):
        looking = "w" if side < 0 else "e"
        for a, b in ((z0, g0), (g1, z1)):
            stone.wall(looking, 58.0 * side, a, b, W_BED, 0.0, "ashlar", tile=16.0, tint=wet)
            stone.box(*sorted((57.4 * side, 59.2 * side)), 0.0, 0.8, a, b, "dressed stone", tile=12.0, tint=DUSK)
        steps = 8
        for k in range(steps):
            xa, xb = (58.0 - W_RAMP * (k + n) / steps for n in (0, 1))
            y = W_BED * (k + 0.5) / steps
            stone.floor(y, *sorted((xa * side, xb * side)), g0, g1, "dressed stone", tile=12.0, tint=DUSK)
            stone.wall("e" if side > 0 else "w", xb * side, g0, g1, y + W_BED / steps, y, "dressed stone", tile=12.0,
                       tint=DUSK)
        for z in (g0 - 0.9, g1):
            stone.box(*sorted((58.0 * side, 44.0 * side)), W_BED, -0.4, z, z + 0.9, "ashlar", tile=16.0, tint=wet,
                      faces="nsewt")
        x0, x1 = sorted((17.0 * side, 21.0 * side))
        for a, b in ((z0, g0), (g1, z1)):
            stone.box(x0, x1, W_BED, 0.4, a, b, "ashlar", tile=16.0, tint=wet, faces="nsewt")
        for z in (g0 - 1.0, g1 + 1.0):              # posts that the gate slides between
            stone.box(x0 - 0.6, x1 + 0.6, W_BED, 4.4, z - 1.6, z + 1.6, "dressed stone", tile=12.0, tint=DUSK,
                      faces="nsewt")
    # the beds, which are floor once the water is gone
    bed = own(room, "beds of the pools", POOL_BED, kind="ground")
    bed.shadow = True
    for x0, x1, _ in W_POOLS:
        bed.floor(W_BED, x0, x1, z0, z1, "gravel", tile=20.0, tint=(0.52, 0.62, 0.78))
    for x0 in (-21.0, 17.0):
        bed.floor(W_BED, x0, x0 + 4.0, g0, g1, "dressed stone", tile=12.0, tint=DUSK)
    shine_ = room.mesh("puddles")
    shine_.says = {"detail": 0.0}
    for x, z, r in ((-36.0, 16.0, 5.0), (-29.0, -13.0, 4.0), (3.0, 20.0, 5.4), (-8.0, -14.0, 4.4), (33.0, -12.0, 5.0),
                    (30.0, 17.0, 3.6)):
        with shine_.placed((x, 0.0, z)):
            ring_floor(shine_, 0.0, r, 10, "ice", tile=24.0, y=W_BED + 0.1, tint=(0.05, 0.09, 0.17))
    # water and gates: the script takes them away
    for n, (x0, x1, level) in enumerate(W_POOLS):
        full = own(room, f"water {n + 1}", POOL_FULL + n, kind="walluv", params="[-1, 0, 0, 0, 0, 1, 0, 0, 2, 0]")
        full.floor(level, x0, x1, z0, z1, "pool", tile=40.0, step=14.0, tint=(0.34, 0.48, 0.72))
        rings = own(room, f"rain on water {n + 1}", POOL_RAIN + n)
        rings.air = True
        rings.says["detail"] = 0.0
        rings.floor(level + 0.08, x0, x1, z0, z1, "ripples", tile=26.0, step=60.0, tint=(0.50, 0.55, 0.64))
        half = own(room, f"last water {n + 1}", POOL_HALF + n)
        half.floor(level * 0.3 + W_BED * 0.7, x0, x1, z0, z1, "pool", tile=40.0, step=14.0, tint=(0.24, 0.34, 0.54))
        for _ in range(11):                          # lotus leaves on it
            r, x, z = rng.uniform(1.5, 2.9), rng.uniform(x0 + 5.0, x1 - 5.0), rng.uniform(z0 + 4.0, z1 - 4.0)
            if g0 - 3.0 < z < g1 + 3.0 and abs(x) > 40.0:
                continue
            with half.placed((x, level * 0.3 + W_BED * 0.7 + 0.1, z), yaw=rng.uniform(0.0, 360.0), pitch=-90.0):
                half.sheet((-r, -r, 0.0), (1, 0, 0), UP, [0.0, 2 * r], [0.0, 2 * r], "lotus", whole=(0, 0, 1, 1))
        gate = own(room, f"gate {n + 1}", POOL_GATE + n)
        top = level + 0.2
        if n:
            x = x1
            gate.box(x + 1.0, x + 3.0, W_BED, top, g0, g1, "boards", tile=10.0, faces="ewt", tint=(0.7, 0.72, 0.85))
            for y in (W_BED + 1.4, top - 0.8):
                gate.box(x + 0.7, x + 3.3, y, y + 0.7, g0, g1, "iron", tile=8.0, faces="ewtb", step=16.0)
            # the water that runs over it
            low = W_POOLS[n - 1][2]
            for k in range(2):
                x_ = x + 3.35 + 0.35 * k
                rings.wall("w", x_, g0 + 0.5, g1 - 0.5, low, top + 0.1, "foam", tile=6.0, tint=(0.34, 0.42, 0.55))
            with rings.placed((x + 4.4, low + 0.1, (g0 + g1) / 2), pitch=-90.0):
                rings.sheet((-1.6, -(g1 - g0) / 2, 0.0), (1, 0, 0), UP, [0.0, 3.2], [0.0, g1 - g0], "foam", tile=6.0,
                           tint=(0.40, 0.48, 0.60))
        else:                                       # the lowest one's, in the south wall
            gate.box(34.0, 46.0, W_BED, -2.6, z1 - 0.2, z1 + 1.2, "boards", tile=10.0, faces="n",
                     tint=(0.7, 0.72, 0.85))
            for y in (W_BED + 1.0, -4.0):
                gate.box(34.0, 46.0, y, y + 0.7, z1 - 0.6, z1, "iron", tile=8.0, faces="ntb", step=16.0)
    m = room.mesh("outlet")
    back = opening(m, "s", z1, 34.0, 46.0, W_BED, -2.6, 9.0, "ashlar", tile=16.0)
    m.wall("s", back, 34.0, 46.0, W_BED, -2.6, "dark")
    leaves = room.mesh("lotus in the corners")
    for x, z, r in ((-53.0, -20.6, 2.6), (-48.8, -21.4, 1.8), (-54.0, 26.0, 2.8), (-12.0, 27.0, 2.4),
                    (13.0, -20.6, 2.6), (52.0, 26.0, 2.8), (48.0, 28.0, 1.9)):
        with leaves.placed((x, W_BED + 0.2, z), pitch=-90.0):
            leaves.sheet((-r, -r, 0.0), (1, 0, 0), UP, [0.0, 2 * r], [0.0, 2 * r], "lotus", whole=(0, 0, 1, 1),
                         tint=(0.8, 0.8, 0.9))
    # the roof over the terraces and the walk, on its pillars; the pools lie open under the storm
    m = room.mesh("ceiling")
    m.says = {"detail": 24.0}
    dark = (0.42, 0.46, 0.64)
    for a, b, c, d in ((-W_X, -57.0, W_N, W_S), (57.0, W_X, W_N, W_S), (-57.0, 57.0, W_N, W_EAVE)):
        m.floor(W_TOP, a, b, c, d, "boards", tile=24.0, step=16.0, under=True, tint=dark)
    eaves = room.mesh("eaves")
    eaves.says = {"detail": 24.0}
    for looking, at, a, b in (("w", 57.0, W_EAVE, W_S), ("e", -57.0, W_EAVE, W_S), ("s", W_EAVE, -57.0, 57.0)):
        # seen from the pools: a beam, and the tiles that slope up from it
        eaves.wall({"w": "e", "e": "w", "s": "n"}[looking], at, a, b, W_TOP - 3.0, W_TOP + 1.0, "timber", step=16.0,
                   tint=DUSK)
        eaves.wall(looking, at + {"w": 0.8, "e": -0.8, "s": -0.8}[looking], a, b, W_TOP - 3.0, W_TOP, "timber",
                   step=16.0, tint=DUSK)
        out = {"w": (1.0, 0.0), "e": (-1.0, 0.0), "s": (0.0, -1.0)}[looking]
        if looking == "s":
            quad = [(b, W_TOP + 1.0, at), (a, W_TOP + 1.0, at), (a, W_TOP + 11.0, at - 17.0),
                    (b, W_TOP + 11.0, at - 17.0)][::-1]
        else:
            quad = [(at, W_TOP + 1.0, a), (at, W_TOP + 1.0, b), (at + 17.0 * out[0], W_TOP + 11.0, b),
                    (at + 17.0 * out[0], W_TOP + 11.0, a)]
            quad = quad if looking == "e" else quad[::-1]
        eaves.face(quad, [(0, 0), ((b - a) / 5.0, 0), ((b - a) / 5.0, 3.0), (0, 3.0)]
                   if quad[0][1] < quad[2][1] else
                   [(0, 3.0), ((b - a) / 5.0, 3.0), ((b - a) / 5.0, 0), (0, 0)], "roof tiles", (0.62, 0.70, 1.0))
    pillars = room.mesh("pillars")
    # on the dams and in the pools' corners: on the walk they would hide the player from the camera
    for x in (-54.4, -19.0, 19.0, 54.4):
        cedar(pillars, x, W_EAVE, W_TOP, r=1.5)
        if abs(x) > 40.0:
            stone.box(x - 3.6, x + 3.6, W_BED, 0.0, z0, W_EAVE + 3.6, "ashlar", tile=16.0, tint=wet, faces="nsewt")
    walls, trim = room.mesh("walls"), room.mesh("timbers")
    walls.wall("n", W_N, -W_X, W_X, 0.0, W_TOP, "plaster", tile=32.0, tint=DUSK)
    bays(trim, "n", W_N, [-W_X + 1.3, *(-58.5 + 19.5 * k for k in range(7)), W_X - 1.3], W_TOP - 3.0)
    for looking, x, leaf in (("w", -W_X, "silver leaf"), ("e", W_X, "silver leaf")):
        walls.wall(looking, x, W_N, W_S, 0.0, W_TOP, "plaster", tile=32.0, holes=[(-8.0, 12.0, 0.0, 22.0)], tint=DUSK)
        doorway(trim, looking, x, 2.0, 10.0, 0.0, 22.0, leaf, frame="timber")
        bays(trim, looking, x, (W_N + 1.3, -24.0, 28.0, W_S - 1.3), W_TOP - 3.0, doors=[(-12.7, 16.7)])
    walls.wall("s", W_S, -W_X, W_X, 0.0, 22.0, "plaster", tile=32.0, tint=DUSK)
    for a, b in ((-W_X, -57.0), (57.0, W_X)):
        walls.wall("s", W_S, a, b, 22.0, W_TOP, "plaster", tile=32.0, tint=DUSK)
    coping = room.mesh("coping")
    coping.box(-57.0, 57.0, 21.4, 23.0, W_S - 2.0, W_S + 1.0, "roof tiles", tile=6.0, faces="nt", step=20.0,
               tint=(0.62, 0.70, 1.0))
    # the bank in the south, with bamboo and stones; and what shuts the walk off from the far terrace
    bank = room.mesh("bank")
    bank.floor(1.6, -58.0, 58.0, z1, W_S, "moss", tile=20.0, tint=(0.62, 0.74, 0.95))
    for x in (-58.0, 58.0):
        bank.wall("e" if x < 0 else "w", x, z1, W_S, 0.0, 1.6, "dressed stone", tile=12.0, tint=DUSK)
    plants = room.mesh("bamboo")
    plants.says = {"detail": 24.0}
    for k in range(17):
        x = -54.0 + 6.75 * k + rng.uniform(-1.6, 1.6)
        bamboo(plants, x, 1.6, rng.uniform(35.0, 40.0), rng.uniform(20.0, 32.0), rng, thick=0.6)
    for k in range(9):
        x = -50.0 + 12.5 * k + rng.uniform(-3.0, 3.0)
        boulder(bank, (x, 1.4, rng.uniform(33.4, 36.0)), rng.uniform(1.2, 2.6), rng, (0.40, 0.46, 0.60))
        tuft(plants, (x + 4.0, 1.6, 33.6), rng.uniform(2.2, 3.4), rng, "blades", (0.30, 0.44, 0.34))
    screen = room.mesh("fence")
    screen.box(57.0, 59.0, 0.0, 15.0, W_N, z0 - 0.4, "boards", tile=16.0, faces="ewst", step=9.0,
               tint=(0.62, 0.64, 0.84))
    for y in (3.0, 11.0):
        screen.box(56.6, 59.4, y, y + 1.0, W_N, z0 - 0.2, "timber", tile=8.0, faces="ewstb", step=9.0, tint=DUSK)
    wheels = room.mesh("wheels")
    solid = []
    for x in (-39.0, 0.0, 39.0):
        wheel(wheels, (x, 0.0, W_N + 2.4))
        solid.append((x - 4.4, x + 4.4, W_N, W_N + 4.6))
        room.lamp(f"wheel {x:g}", (x, 19.0, W_N + 12.0), 1000.0, WARM, size=2.0)
        with trim.placed((x, 21.0, W_N + 1.0)):
            for k in range({-39.0: 1, 0.0: 2,
                            39.0: 3}[x]):      # one, two and three drops of gold: the pool it is for
                with trim.placed((3.4 * k - 1.7 * ({-39.0: 1, 0.0: 2, 39.0: 3}[x] - 1), 0.0, 0.0)):
                    trim.roundel(1.4, 10, "gilt")
    storm(room)
    rain(room, -57.0, 57.0, W_EAVE + 0.5, W_S, 62.0, foot=W_BED, planes=3, tint=(0.40, 0.47, 0.62))
    m = flash(room, far=((26.0, 178.0), (20.0, 200.0)))
    pool(m, 0.0, W_BED + 0.2, 2.0, 60.0, mul(LIGHTNING, 0.34))
    solid += stands(room, [(-78.0, -20.0), (78.0, -20.0), (-78.0, 26.0), (78.0, 26.0)], watts=1500.0)
    for x in (-70.0, 70.0):
        hung_lantern(room, x, 34.0, 2.0, W_TOP, watts=2200.0)
    room.sun("light behind the clouds", (-40.0, 200.0, 60.0), (0.0, 0.0, 0.0), 1.0, (0.52, 0.64, 1.0), wide=8.0)
    dim(room, "rain garden", (0.0, 50.0, 0.0), 12000.0, (0.54, 0.64, 1.0), size=40.0)
    for x in (-68.0, 68.0):
        dim(room, f"terrace {x:g}", (x, 32.0, 0.0), 2200.0, (0.62, 0.70, 1.0))
    # the floor: the terraces and the walk; a lid over the full pools for the camera; and the beds
    room.walk([(-W_X + 1.0, -58.0, W_N + 1.2, W_S - 1.2, 0.0), (58.0, W_X - 1.0, W_GATE[0], W_GATE[1], 0.0),
               (60.0, W_X - 1.0, W_N + 1.2, W_S - 1.2, 0.0), (-58.0, 56.0, W_N + 1.2, z0 - 1.6, 0.0)],
              [*solid, (56.0, 60.0, W_N, z0), (-59.4, -58.0, z0, g0), (-59.4, -58.0, g1, W_S), (58.0, 61.0, g1, W_S),
               (58.0, 61.0, z0, g0)])
    room.walk([(-58.0, 58.0, z0 - 1.6, W_S - 1.2, -0.2)], [(-58.0, 58.0, z0 - 1.6, W_S)], under="pool walls")
    ramp = 58.0 - W_RAMP
    room.walk([(-58.0, -ramp, g0, g1, (0.0, W_BED), "x"), (ramp, 58.0, g0, g1, (W_BED, 0.0), "x"),
               *((max(x0, -57.0), min(x1, 57.0), z0 + 1.0, z1 - 1.0, W_BED) for x0, x1, _ in W_POOLS),
               (-21.0, -17.0, g0, g1, W_BED), (17.0, 21.0, g0, g1, W_BED)],
              [(*sorted((58.0 * side, ramp * side)), z, z + 1.2) for side in (-1, 1) for z in (g0 - 1.2, g1)]
              + [(*sorted((58.0 * side, 50.0 * side)), z0, W_EAVE + 4.4) for side in (-1, 1)],
              under="beds of the pools")
    room.touch(4000, -W_X - 5.0, -W_X + 2.8, 0.0, 22.0, -8.0, 12.0)
    room.touch(4600, W_X - 2.8, W_X + 5.0, 0.0, 22.0, -8.0, 12.0)
    room.touch(4601, -61.0, -53.0, 0.0, 10.0, 14.0, 27.0)
    for key, x in ((4602, -39.0), (4603, 0.0), (4604, 39.0)):
        room.touch(key, x - 6.5, x + 6.5, 0.0, 14.0, W_N - 2.0, W_N + 6.3)
    room.start(-74.0, 0.0, 2.0, 90.0)
    room.camera("view over the pools", (-80.0, 34.0, 36.0), (6.0, -4.0, -6.0))


# --- 3F, the Silver Altar -----------------------------------------------------------------------------------------
X_W, X_E, X_HALF, X_TOP = -44.0, 50.0, 38.0, 50.0
X_NICHES = (-12.0, 14.0)                        # the dark niches in both long walls: its shades look out of them


def serpent_neck(m, foot, tall, lean, side, size, yaw):
    """One of the serpent's necks: up from `foot`, bent back and then forward (`lean`, to the west), its head
    turned by `yaw` from the west."""
    x, y, z = foot
    path, radii = [], []
    for k in range(10):
        t = k / 9
        bend = -lean * (t ** 2.2) + 4.6 * math.sin(math.pi * t) * (1.0 - 0.4 * t)
        path.append((x + bend, y + tall * (t + 0.10 * math.sin(math.pi * t)), z + side * math.sin(math.pi * 0.5 * t)
                     + 1.1 * math.sin(2 * math.pi * t + z)))
        radii.append(size * (2.0 - 0.95 * t))
    m.tube(path, radii, 7, "silver scales", around=2.0, tile=5.0, outward=lambda _: (1.0, 0.2, 0.0))
    for k in range(2, 9, 2):                    # the fins on its back
        p, r = path[k], radii[k]
        a, b, tip = (p[0] + r * 0.8, p[1] - 1.1, p[2]), (p[0] + r * 0.8, p[1] + 1.1,
                                                         p[2]), (p[0] + r * 2.0, p[1] + 1.6, p[2])
        m.face([a, b, tip], None, "silver scales")
        m.face([tip, b, a], None, "silver scales")
    with m.placed(add(path[-1], (-0.9 * size, 0.3, 0.0)), yaw=-90.0 + yaw, pitch=12.0, scale=1.75 * size):
        dragon_head(m, "silver scales", "silver")


def silver_altar(room):
    m = room.mesh("floor")
    m.floor(0.0, X_W, X_E, -X_HALF, X_HALF, "slate", tile=40.0, tint=(0.95, 1.05, 1.25))
    walls, trim = room.mesh("walls"), room.mesh("timbers")
    cold = (0.62, 0.72, 0.95)
    walls.wall("w", X_W, -X_HALF, X_HALF, 0.0, X_TOP, "plaster", tile=32.0, holes=[(-9.0, 9.0, 0.0, 22.0)], tint=cold)
    walls.wall("e", X_E, -X_HALF, X_HALF, 0.0, X_TOP, "plaster", tile=32.0, tint=mul(cold, 0.8))
    doorway(trim, "w", X_W, 0.0, 9.0, 0.0, 22.0, "silver leaf", frame="timber")
    bays(trim, "w", X_W, (-X_HALF + 1.3, -13.0, 13.0, X_HALF - 1.3), X_TOP - 4.0, doors=[(-13.7, 13.7)])
    for looking, at in (("n", -X_HALF), ("s", X_HALF)):
        off = 1 if looking == "n" else -1
        walls.wall(looking, at, X_W, X_E, 0.0, X_TOP, "plaster", tile=32.0, tint=cold,
                   holes=[(x - 6.0, x + 6.0, 3.0, 25.0) for x in X_NICHES])
        bays(trim, looking, at, (X_W + 1.3, -26.0, 1.0, 28.0, X_E - 1.3), X_TOP - 4.0)
        niches, eyes = room.mesh("niches"), room.mesh("eyes in the dark")
        eyes.shadow = False
        for x in X_NICHES:
            back = opening(niches, looking, at, x - 6.0, x + 6.0, 3.0, 25.0, 7.0, "dressed stone")
            niches.wall(looking, back, x - 6.0, x + 6.0, 3.0, 25.0, "dark")
            for y, half, size in ((15.0, 1.7, 0.55), (9.4, 1.2, 0.38)):
                for side in (-1, 1):            # slits that glow, their outer corners high
                    ex, ez = x + side * half + (0.9 if y < 10.0 else -0.5), back + 0.3 * off
                    slit = [(ex - 1.2 * side * size, y - 0.55 * size, ez),
                            (ex + 0.3 * side * size, y - 0.45 * size, ez),
                            (ex + 1.2 * side * size, y + 0.55 * size, ez),
                            (ex - 0.2 * side * size, y + 0.35 * size, ez)]
                    eyes.face(slit if off * side > 0 else slit[::-1], None, "silver eye")
            room.lamp(f"eyes {looking} {x:g}", (x, 13.0, at - 4.0 * off), 60.0, (0.35, 0.7, 1.0), size=1.0)
        # the serpent runs along the wall
        for a, b in ((X_W, -18.4), (-5.6, 7.6), (20.4, X_E)):
            walls.wall(looking, at + 0.3 * off, a, b, 13.0, 19.0, "serpent", step=9.0,
                       whole=(a / 32.0, 0, b / 32.0, 1))
    m = room.mesh("ceiling")
    m.says = {"detail": 24.0}
    m.floor(X_TOP, X_W, X_E, -X_HALF, X_HALF, "coffers", tile=11.0, step=16.0, under=True, tint=(0.40, 0.46, 0.66))
    for x in (-24.0, 0.0, 24.0):
        m.box(x - 1.6, x + 1.6, X_TOP - 5.0, X_TOP, -X_HALF, X_HALF, "timber", faces="ewb", step=16.0, tint=DUSK)
    # the seat in the east: seven heads rise behind it, out of the mist
    m = room.mesh("seat")
    for half, y, near in ((24.0, 1.5, 24.0), (19.0, 3.0, 28.0)):
        m.box(near, X_E, y - 1.5, y, -half, half, "dressed stone", tile=12.0, faces="wnst", tint=COOL)
    heads = room.mesh("serpent")
    heads.says = {"detail": 24.0}
    for n, (z, tall, lean, side, size, yaw) in enumerate((
            (0.0, 27.0, 7.0, 0.0, 1.20, 0.0), (-6.5, 21.0, 8.0, -3.0, 0.95, 10.0), (6.5, 21.0, 8.0, 3.0, 0.95, -10.0),
            (-12.0, 24.5, 5.0, -5.0, 0.95, 18.0), (12.0, 24.5, 5.0, 5.0, 0.95, -18.0),
            (-17.0, 13.5, 9.0, -4.0, 0.80, 28.0), (17.0, 13.5, 9.0, 4.0, 0.80, -28.0))):
        serpent_neck(heads, (43.5 + 0.02 * n, 2.0, z), tall, lean, side, size, yaw)
    m.box(29.4, 34.2, 8.6, 9.6, -6.4, 6.4, "silver leaf", faces="nsewtb", whole=(0.1, 0.6, 0.9, 0.9), grain=False)
    for z in (-5.6, 5.6):
        m.box(30.0, 33.6, 3.0, 8.6, z - 0.6, z + 0.6, "timber", tile=8.0, faces="nsew")
    scale_on_its_stand(room, (31.6, 9.6, 0.0), -90.0, False)
    chest(room, LID_SHUT, LID_OPEN, LID_GLOW, (38.0, 0.0, 30.6), yaw=215.0, scale=1.05)
    charms(room, (38.0, 0.0, 30.6), yaw=215.0)
    # mist: low over the floor, thick round the seat
    for n, (key, u, v) in enumerate(((5020, 2, 1), (5021, -1, 2))):
        mist = own(room, f"mist {n + 1}", key, kind="walluv", params=f"[-1, 0, 0, 0, 0, 1, 0, 0, {u}, {v}]")
        mist.air = True
        mist.says["detail"] = 0.0
        y = (1.3, 3.4)[n]
        xs, zs = (X_W + 1.0, -22.0, 0.0, 20.0, X_E - 1.0), (-X_HALF + 0.6, -19.0, 0.0, 19.0, X_HALF - 0.6)

        def much(x, z):
            rim = min(1.0, (X_HALF - abs(z)) / 14.0, (x - X_W) / 16.0)
            return mul((0.30, 0.40, 0.58), max(0.0, rim) * (0.42 + 0.58 * max(0.0, (x + 20.0) / 70.0))
                       * (1.0, 0.7)[n])

        for xa, xb in zip(xs, xs[1:]):
            for za, zb in zip(zs, zs[1:]):
                points = [(xa, y, zb), (xb, y, zb), (xb, y, za), (xa, y, za)]
                mist.face(points, [(p[0] / 46.0 + 0.4 * n, -p[2] / 46.0) for p in points], "wisps",
                          [much(p[0], p[2]) for p in points])
        for k in range(3):                      # and upright, before the heads
            x = 26.0 + 5.0 * k + 1.5 * n
            points = [(x, 0.5, -22.0), (x, 0.5, 22.0), (x, 15.0 - 3.0 * k, 22.0), (x, 15.0 - 3.0 * k, -22.0)]
            tint = mul((0.24, 0.32, 0.46), 0.5)
            mist.face(points, [(0.3 * k, 0.0), (0.3 * k + 0.9, 0.0), (0.3 * k + 0.9, 0.3), (0.3 * k, 0.3)], "wisps",
                      [tint, tint, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0)])
    pillars = room.mesh("pillars")
    places = ((-42.4, -36.4), (-42.4, 36.4),
              (48.4, -36.4))         # out of the camera's way, and none before the chest
    for x, z in places:
        cedar(pillars, x, z, X_TOP - 5.0, r=2.4, tint=(0.62, 0.74, 1.0))
    solid = stands(room, [(18.0, -21.0), (18.0, 21.0), (-37.0, -20.0), (-37.0, 20.0)], watts=1500.0, tint=PALE,
                   paper="pale paper")
    for z in (-17.0, 17.0):
        pale_lantern(room, 4.0, 41.0, z, X_TOP, watts=3000.0, scale=1.1)
    room.lamp("before the seat", (24.0, 26.0, 0.0), 2800.0, (0.70, 0.82, 1.0), size=4.0)
    room.lamp("under the necks", (36.0, 7.0, 0.0), 700.0, (0.42, 0.66, 1.0), size=6.0, shadow=False)
    dim(room, "silver altar", (0.0, 36.0, 0.0), 5200.0, (0.54, 0.66, 1.0))
    room.walk(without([(X_W + 1.0, X_E - 1.0, -X_HALF + 1.2, X_HALF - 1.2, 0.0)], 24.0, X_E, -24.0, 24.0),
              [*solid, (22.0, 24.0, -24.6, 24.6), (31.6, 44.6, 24.0, X_HALF),
               *((x - 4.0, x + 4.0, z - 4.0, z + 4.0) for x, z in places)])
    room.touch(4000, X_W - 5.0, X_W + 2.8, 0.0, 22.0, -9.0, 9.0)
    room.touch(4600, 21.2, 33.0, 0.0, 14.0, -8.0, 8.0)
    room.touch(4601, 30.4, 43.0, 0.0, 10.0, 23.0, 36.0)
    room.start(-32.0, 0.0, 0.0, 90.0)
    room.camera("view from the door", (-64.0, 28.0, 10.0), (24.0, 12.0, -2.0))


# --- 3G, the Moon Font --------------------------------------------------------------------------------------------
Y_X, Y_N, Y_S, Y_TOP = 40.0, -38.0, 38.0, 46.0
Y_HOLE, Y_HOLE_R = (0.0, -5.0), 13.0
Y_FONT = (0.0, -5.0)
Y_LIFT = (-3.0, 15.0)


def tail(m, name, at, way, rng):
    """The end of a dragon's tail, which hangs over the edge of the opening and curls."""
    path, radii = [], []
    for k in range(14):
        t = k / 13
        a = 2.4 * t
        path.append((at[0] + way * (2.0 - 7.0 * t + 3.2 * math.sin(a * 1.9)), at[1] + 3.0 - 13.0 * t + 3.4 * t * t,
                     at[2] + 1.6 * math.sin(3.0 * t)))
        radii.append(1.55 * (1.0 - t) ** 0.8)
    m.tube(path, radii, 7, f"{name} scales", around=2.0, tile=4.0, outward=lambda _: (0.1, 0.2, 1.0))
    for k in range(1, 12, 2):
        p, r = path[k], radii[k]
        for face in ([(p[0], p[1] + 0.7, p[2] + r * 0.8), (p[0], p[1] - 0.7, p[2] + r * 0.8),
                      (p[0], p[1] - 0.9, p[2] + r * 2)],):
            m.face(face, None, "gilt" if name == "gold" else "silver scales")
            m.face(face[::-1], None, "gilt" if name == "gold" else "silver scales")


def moon_font(room):
    rng = random.Random(3724)
    fx, fz = Y_FONT
    m = room.mesh("floor")
    m.floor(0.0, -Y_X, Y_X, Y_N, Y_S, "slate", tile=40.0, holes=[(fx - 20.0, fx + 20.0, fz - 20.0, fz + 20.0)])
    for k in range(24):                         # from the ring round the font out to the slabs
        points = []
        for q in (k, k + 1):
            a = 2 * math.pi * q / 24
            f = 20.0 / max(abs(math.sin(a)), abs(math.cos(a)))
            points.append(((fx + 16.6 * math.sin(a), 0.0, fz + 16.6 * math.cos(a)),
                           (fx + f * math.sin(a), 0.0, fz + f * math.cos(a))))
        (n0, f0), (n1, f1) = points
        face = [f0, f1, n1, n0]
        m.face(face, [(p[0] / 40.0, -p[2] / 40.0) for p in face], "slate")
    with m.placed((fx, 0.0, fz)):
        ring_floor(m, 14.0, 16.6, 24, "inlay", around=6)
        ring_floor(m, 8.0, 14.0, 24, "dressed stone", tile=14.0, tint=COOL)
    walls, trim = room.mesh("walls"), room.mesh("timbers")
    way_up = (-10.0, 10.0, 0.0, 24.0)
    walls.wall("n", Y_N, -Y_X, Y_X, 0.0, Y_TOP, "plaster", tile=32.0, holes=[way_up], tint=DUSK)
    walls.wall("s", Y_S, -Y_X, Y_X, 0.0, Y_TOP, "plaster", tile=32.0, holes=[(-11.0, 11.0, 0.0, 24.0)], tint=DUSK)
    walls.wall("w", -Y_X, Y_N, Y_S, 0.0, Y_TOP, "plaster", tile=32.0, tint=DUSK)
    walls.wall("e", Y_X, Y_N, Y_S, 0.0, Y_TOP, "plaster", tile=32.0, holes=[(*Y_LIFT, 0.0, 26.0)], tint=DUSK)
    seal_door(room, "s", Y_S, 0.0)
    bays(trim, "w", -Y_X, (Y_N + 1.3, -13.0, 13.0, Y_S - 1.3), Y_TOP - 4.0)
    bays(trim, "e", Y_X, (Y_N + 1.3, -13.0, 24.0, Y_S - 1.3), Y_TOP - 4.0, doors=[(Y_LIFT[0] - 3.0, Y_LIFT[1] + 3.0)])
    bays(trim, "s", Y_S, (-Y_X + 1.3, -21.0, 21.0, Y_X - 1.3), Y_TOP - 4.0, doors=[(-15.4, 15.4)])
    bays(trim, "n", Y_N, (-Y_X + 1.3, -21.0, 21.0, Y_X - 1.3), Y_TOP - 4.0, doors=[(-13.0, 13.0)])
    walls.wall("w", -Y_X + 0.4, -11.0, 11.0, 12.0, 32.0, "window", whole=(0, 0, 1, 1), tint=(0.70, 0.86, 1.4))
    hanging(trim, "w", -Y_X, 24.5, 5.0, 12.0, 33.0, "banner")
    hanging(trim, "w", -Y_X, -24.5, 5.0, 12.0, 33.0, "banner")
    hanging(trim, "e", Y_X, -24.0, 5.0, 12.0, 33.0, "banner")
    m = room.mesh("ceiling")
    m.says = {"detail": 24.0}
    holed(m, Y_TOP, -Y_X, Y_X, Y_N, Y_S, Y_HOLE, Y_HOLE_R, 47, "boards", up=False, tint=(0.40, 0.44, 0.62))
    # the last stair, rain on its upper steps
    m = room.mesh("last stair")
    back = opening(m, "n", Y_N, *way_up, 16.0, "plaster", tile=32.0)
    for k in range(9):
        z, y = Y_N - 1.7 * k, 1.8 * (k + 1)
        m.wall("n", z, -10.0, 10.0, y - 1.8, y, "dressed stone", tile=12.0, tint=DUSK)
        m.floor(y, -10.0, 10.0, z - 1.7, z, "dressed stone", tile=12.0, tint=DUSK)
    m.wall("n", back + 0.2, -10.0, 10.0, 16.0, 24.0, "storm clouds", tint=(0.42, 0.52, 0.92), whole=(0, 0, 0.4, 0.16))
    for side in (-1, 1):
        m.box(*sorted((10.0 * side, 12.6 * side)), 0.0, 25.0, Y_N, Y_N + 2.4, "red lacquer", tile=8.0, faces="ews",
              step=9.0)
    m.box(-15.4, 15.4, 25.0, 27.2, Y_N, Y_N + 3.2, "red lacquer", tile=8.0, step=9.0)
    m.box(-16.8, 16.8, 27.2, 28.4, Y_N, Y_N + 3.8, "gilt", tile=8.0, step=9.0)
    # the font: a wide bowl, the moon in its water, and a silver ring behind it
    m = room.mesh("font")
    with m.placed((fx, 0.0, fz)):
        m.lathe([(8.0, 0.0), (8.0, 0.8), (3.4, 1.6), (3.0, 3.0), (6.8, 5.0), (8.4, 7.4), (7.8, 7.9), (7.2, 7.0)], 16,
                "dressed stone", around=4.0, tile=12.0, tint=(1.0, 1.08, 1.3))
        m.lathe([(8.5, 6.7), (8.75, 7.1), (8.5, 7.5)], 16, "silver scales", around=6.0, tile=4.0)
        ring_floor(m, 0.0, 7.3, 16, "pool", tile=16.0, y=7.0, tint=(0.40, 0.60, 0.95))
        with m.placed((0.8, 7.08, 0.6), pitch=-90.0):
            m.roundel(3.0, 16, "moon")
    glow = room.mesh("the font's shine")
    glow.air = True
    pool(glow, fx, 7.1, fz, 8.4, (0.34, 0.50, 0.86))
    pool(glow, fx, 0.1, fz, 21.0, (0.12, 0.18, 0.34))
    ring = room.mesh("silver ring")
    with ring.placed((fx, 11.4, fz - 10.6)):
        path = [(6.8 * math.sin(2 * math.pi * k / 24), 6.8 * math.cos(2 * math.pi * k / 24), 0.0) for k in range(25)]
        ring.tube(path, [0.75] * 25, 6, "silver scales", around=1.0, tile=4.0, outward=lambda _: (0.0, 0.0, 1.0))
        for side in (-1, 1):
            ring.box(*sorted((3.8 * side, 5.4 * side)), -11.4, -4.6, -1.2, 1.2, "dressed stone", tile=8.0,
                     faces="nsew", tint=COOL)
        for turn, name in ((24.0, "gold"), (-24.0, "silver")):          # the two heads that meet at its top
            with ring.placed((0.0, 0.0, 0.0), roll=turn):
                with ring.placed((0.0, 6.8, 0.5), yaw=-math.copysign(62.0, turn), pitch=6.0, scale=0.8):
                    dragon_head(ring, f"{name} scales", name)
    # the opening over it, and the light that falls through
    beams = room.mesh("moonbeam")
    beams.air = True
    for k in range(6):                          # three planes through its middle, each seen from both sides
        with beams.placed((fx, 0.0, fz), yaw=60.0 * k):
            beams.face([(-10.0, 0.4, 0.0), (10.0, 0.4, 0.0), (8.0, Y_TOP, 0.0), (-8.0, Y_TOP, 0.0)],
                       [(0, 0), (1, 0), (1, 1), (0, 1)], "moonbeam", (0.30, 0.33, 0.40))
    m = room.mesh("storm over the roof")
    m.shadow, m.says = False, {"detail": 0.0}
    m.floor(Y_TOP + 44.0, -80.0, 80.0, -80.0, 70.0, "storm clouds", tile=110.0, step=200.0, under=True,
            tint=(0.40, 0.48, 0.78))
    m = room.mesh("moon in the clouds")
    m.air, m.says = True, {"detail": 0.0}
    with m.placed((fx + 2.0, Y_TOP + 40.0, fz - 3.0), pitch=90.0):
        m.roundel(9.0, 20, "moon")
        m.roundel(30.0, 16, "glow", (0.34, 0.44, 0.72))
    tails = own(room, "tails of the twins", TAILS)
    tail(tails, "gold", (-10.4, Y_TOP, fz + 5.0), -1, rng)
    tail(tails, "silver", (10.4, Y_TOP, fz - 5.0), 1, rng)
    m = flash(room)
    shine(m, (fx, Y_TOP + 36.0, fz), 70.0, LIGHTNING, pitch=90.0)
    pool(m, fx, 0.15, fz, 26.0, mul(LIGHTNING, 0.42))
    picture(m, "w", -Y_X + 0.9, -11.0, 11.0, 12.0, 32.0, "light", tint=(0.20, 0.27, 0.46))
    picture(m, "n", back + 0.5, -10.0, 10.0, 16.0, 24.0, "light", tint=(0.34, 0.42, 0.66))
    # the lift's upper end, its lantern lit, and the winch beside it
    lift(room, Y_X, Y_LIFT, lit=True)
    m = room.mesh("winch")
    with m.placed((34.0, 0.0, 24.0)):
        for x in (-3.6, 3.6):
            m.box(x - 0.6, x + 0.6, 0.0, 7.0, -1.6, 1.6, "timber", tile=8.0, faces="nsewt")
        m.tube([(-3.0, 5.0, 0.0), (-2.99, 5.0, 0.0), (2.99, 5.0, 0.0), (3.0, 5.0, 0.0)], [0.0, 1.7, 1.7, 0.0], 9,
               "rope", around=2.0,
               tile=3.0)
        m.tube([(-4.6, 5.0, 0.0), (4.6, 5.0, 0.0)], [0.4, 0.4], 5, "iron", tile=8.0)
        for a in (0.4, 2.0, 3.6, 5.1):
            m.tube([(-4.6, 5.0, 0.0), (-4.6, 5.0 + 3.0 * math.cos(a), 3.0 * math.sin(a))], [0.26, 0.22], 4, "timber",
                   tile=8.0)
    m = room.mesh("puddle under the opening")
    with m.placed((-21.0, 0.0, 14.0)):
        for k in range(12):
            (xa, za), (xb, zb) = torn(k, 12, 5.4, 0.22, 91), torn(k + 1, 12, 5.4, 0.22, 91)
            m.face([(0.0, 0.08, 0.0), (xa, 0.08, za), (xb, 0.08, zb)],
                   [(0.5, 0.5), (0.5 + xa / 24, 0.5), (0.5, 0.5 + zb / 24)], "pool",
                   (0.30, 0.44, 0.72))
    solid = stands(room, [(-30.0, -28.0), (30.0, -28.0), (-30.0, 30.0)], watts=1400.0, tint=PALE, paper="pale paper")
    hung_lantern(room, -22.0, 39.0, 22.0, Y_TOP, watts=2300.0)
    hung_lantern(room, 22.0, 39.0, 24.0, Y_TOP, watts=2300.0)
    room.panel("the moon", (fx, Y_TOP + 2.0, fz), (fx, 0.0, fz), 20.0, 20.0, 16000.0, MOON)
    room.lamp("the last stair", (0.0, 20.0, Y_N - 8.0), 1500.0, (0.5, 0.62, 1.0), size=2.0)
    dim(room, "moon font", (0.0, 34.0, 4.0), 5200.0, (0.58, 0.68, 1.0))
    room.walk([(-Y_X + 1.0, Y_X - 1.0, Y_N + 1.0, Y_S - 1.2, 0.0)],
              [*solid, (fx - 8.4, fx + 8.4, fz - 13.0, fz + 8.4), (28.6, 39.0, 20.4, 27.6)])
    room.touch(4000, -11.0, 11.0, 0.0, 24.0, Y_S - 2.8, Y_S + 5.0)
    room.touch(4600, Y_X - 2.8, Y_X + 5.0, 0.0, 24.0, *Y_LIFT)
    room.touch(4601, -10.0, 10.0, 0.0, 24.0, Y_N - 5.0, Y_N + 2.8)
    room.touch(4602, fx - 10.4, fx + 10.4, 0.0, 16.0, fz - 14.4, fz + 10.4)
    room.touch(4603, 26.6, 40.0, 0.0, 12.0, 18.4, 29.6)
    room.touch(4604, -26.6, -15.4, 0.0, 10.0, 8.4, 19.6)
    room.start(0.0, 0.0, 28.0, 180.0)
    room.camera("view from the Dragon Gate", (16.0, 26.0, 56.0), (-2.0, 12.0, -14.0))


ROOMS = {"r": landing, "s": pillar_hall, "t": lightning_bridge, "u": gold_altar, "v": echo_chamber, "w": rain_garden,
         "x": silver_altar, "y": moon_font}


def main(letter, pictures, out):
    room = Room(pictures, KINDS)
    room.zone = encounters.ZONE if letter in encounters.ROOMS else None
    ROOMS[letter](room)
    room.save(out)
    print(f"wrote {out}: {sum(len(m.points) for m in room.meshes.values())} points, "
          f"{sum(len(m.faces) for m in room.meshes.values())} faces in {len(room.meshes)} objects")


if __name__ == "__main__":
    main(*(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]))
