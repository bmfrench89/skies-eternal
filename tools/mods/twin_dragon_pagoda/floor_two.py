"""Draws the rooms of the pagoda's second floor, the Wind Galleries (rooms 362j to 362q), in
Blender and saves each as an ordinary .blend to go on with by hand (docs/twin-dragon-pagoda.md,
slice 6).

    python tools/mods/twin_dragon_pagoda/build_rooms.py --blender <blender> j k l m n o p q [--write]

runs this inside Blender (`blender -b -P floor_two.py -- ROOM PICTURES OUT.blend`; a Python with
the bpy module does as well) and makes the game's files of them.

The floor is a ring of rooms round an open shaft, high over the sea of clouds. In the gold wing, the
west, the wind blows along the Outer Gallery until the Drum Tower's drum is beaten, and a rope bridge
goes from there to the Bell Garden; in the silver wing, the east, are the Hall of Scrolls, the Snow
Heron's shrine and the Collapsed Hall. The Stair Hall is in the north, behind the seal.
"""

import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import floor_one  # noqa: E402
from floor_one import COOL, FIRE, charms, dim, ring_floor, scale_on_its_stand, sky  # noqa: E402
from gen_rooms import BELL, GUST, LAMPS, LID_OPEN, LID_SHUT, STILL, WINDY  # noqa: E402
from kit import Room, UP, WHITE, add, cuts, mul  # noqa: E402
from parts import (  # noqa: E402
    MOON, WARM, bays, boulder, chest, column, doorway, dragon, dragon_head, drum, hanging, hung_lantern, jar,
    lantern_of_stone, opening, own, picture, pool, post, rail, shine, tree, tuft)

KINDS = {
    **floor_one.KINDS,
    "bronze": ("bronze", None), "feather": ("feather", None, "cut"), "gust": ("gust", 0.55, "additive"),
    "scroll rolls": ("rolls", None), "sky chart": ("chart", None), "tablet": ("tablet", None),
    "snow": ("snow", None), "snowflakes": ("flakes", 0.9, "additive"), "heron": ("heron", None),
    "sea of clouds": ("cloudsea", 1.0), "wisps": ("wisps", 1.0, "additive"), "ice": ("pond", 0.35),
    "blue flame": ("flame", 1.0, "additive"), "light": ("white", 1.0, "additive"), "pale ice": (
        (0.62, 0.78, 0.95), 0.5),
}


# --- what the rooms share -----------------------------------------------------------------------------


def clouds_below(room, y=-70.0, tint=(0.24, 0.30, 0.50)):
    """The sea of clouds under the night sky (sky()), out to where that begins."""
    m = room.mesh("sea of clouds")
    m.shadow, m.says = False, {"detail": 0.0}
    rings = (0.0, 90.0, 180.0, 260.0, 326.0)
    far = (0.040, 0.080, 0.23)
    for r0, r1 in zip(rings, rings[1:]):
        for k in range(20):
            a, b = math.radians(18.0 * k), math.radians(18.0 * (k + 1))
            corners = [(r0, a), (r1, a), (r1, b), (r0, b)]
            points = [(r * math.sin(t), y + (-44.0 - y) * (r / 326.0) ** 2, r * math.cos(t)) for r, t in corners]
            shade = [(r / 326.0) ** 2 for r, _ in corners]
            m.face(points, [(p[0] / 150.0, -p[2] / 150.0) for p in points], "sea of clouds",
                   [tuple(p + (q - p) * s for p, q in zip(tint, far)) for s in shade])


def balustrade(m, looking, at, low, high, y=0.0, step=9.0, material="red lacquer", high_=7.0, knobs=True):
    """A red rail on posts along the edge of a floor, seen from both sides."""
    places = cuts(low, high, step)
    along = looking in "ns"

    def box(a, b, y0, y1, thick, stuff, faces):
        spans = (a, b, y + y0, y + y1, at - thick, at + thick) if along else (at - thick, at + thick, y + y0, y + y1,
                                                                              a, b)
        m.box(*spans, stuff, tile=8.0, faces=faces, step=99.0)

    sides = "ns" if along else "ew"
    for a, b in zip(places, places[1:]):
        box(a, b, high_ - 1.9, high_ - 1.0, 0.55, material, sides + "tb")
        box(a, b, high_ * 0.36, high_ * 0.36 + 0.6, 0.35, material, sides + "t")
    for p in places:
        box(p - 0.65, p + 0.65, 0.0, high_, 0.65, material, "nsew" if knobs else "nsewt")
        with m.placed((p, y + high_, at) if along else (at, y + high_, p)):
            if knobs:
                m.lathe([(0.95, 0.0), (0.55, 0.4), (0.95, 1.3), (0.0, 2.6)], 6, "gilt", tile=4.0)


def streamer(m, x, y, z, long, way, wide=2.6, material="banner"):
    """A long narrow banner from a point: blown along `way`, or hanging where that is None."""
    n = 6
    for back in (False, True):
        for k in range(n):
            spots = []
            for t in (k / n, (k + 1) / n):
                if way is None:
                    p = (x + 0.25 * math.sin(5 * t), y - long * t, z)
                    side = (wide / 2, 0.0, 0.0)
                else:
                    lift = -0.30 * long * t * t + 0.9 * math.sin(7.5 * t + x)
                    p = add((x, y + lift, z), mul((way[0], 0.0, way[1]), long * t * 0.94))
                    side = (0.0, wide / 2, 0.0)
                spots.append((add(p, side), add(p, mul(side, -1.0)), t))
            (a, b, t0), (c, d, t1) = spots
            points, uvs = [a, b, d, c], [(1.0, 1 - t0), (0.0, 1 - t0), (0.0, 1 - t1), (1.0, 1 - t1)]
            m.face(points[::-1] if back else points, uvs[::-1] if back else uvs, material, smooth=True)


def weather(room, spots, way):
    """The room's streamers, as they fly in the wind and as they hang once the drum was beaten."""
    flying, hangs = own(room, "streamers in the wind", WINDY), own(room, "streamers at rest", STILL)
    hangs.shadow = flying.shadow = False
    for x, y, z, long in spots:
        streamer(flying, x, y, z, long, way)
        streamer(hangs, x, y, z, long, None)


def chimes(m, at, yaw=0.0):
    """A stand with a row of wind chimes."""
    with m.placed(at, yaw=yaw):
        for x in (-7.0, 7.0):
            m.box(x - 0.6, x + 0.6, 0.0, 15.0, -0.6, 0.6, "red lacquer", tile=8.0, faces="nsew")
            m.box(x - 1.6, x + 1.6, 0.0, 0.8, -2.0, 2.0, "timber", tile=8.0, faces="nsewt")
        m.box(-8.6, 8.6, 14.0, 15.4, -0.8, 0.8, "red lacquer", tile=8.0, faces="nsewtb", step=99.0)
        for k, x in enumerate((-4.6, -1.6, 1.6, 4.6)):
            low = 9.6 - 0.7 * (k % 2)
            m.box(x - 0.06, x + 0.06, low + 1.5, 14.0, -0.06, 0.06, "iron", faces="nsew", step=99.0)
            with m.placed((x, low, 0.0)):
                m.lathe([(1.0, 0.0), (0.85, 0.9), (0.45, 1.5), (0.0, 1.6)], 7, "gilt", tile=6.0)
                m.sheet((-0.55, -3.4, 0.0), (1, 0, 0), UP, [0.0, 1.1], [0.0, 3.0], "white paper")
                m.sheet((0.55, -3.4, 0.0), (-1, 0, 0), UP, [0.0, 1.1], [0.0, 3.0], "white paper")


def tier(m, looking, at, low, high, y, light=True):
    """One storey of the shaft's walls from far away: lit paper over a red rail."""
    off = {"n": 1, "s": -1, "w": 1, "e": -1}[looking]
    kw = dict(step=99.0)
    m.wall(looking, at, low, high, y, y + 34.0, "plaster", tile=32.0, tint=(0.40, 0.38, 0.42), **kw)
    if light:
        m.wall(looking, at + 0.5 * off, low + 4.0, high - 4.0, y + 4.0, y + 21.0, "shoji",
               whole=(0, 0, round((high - low) / 12.0), 2), **kw)
    for a, b, deep, stuff in ((y - 1.6, y + 1.0, 7.0, "timber"), (y + 6.4, y + 7.6, 6.6, "red lacquer"),
                              (y + 27.0, y + 30.0, 9.0, "roof tiles")):
        near, far = sorted((at, at + deep * off))
        near2, far2 = sorted((at + (deep - 1.0) * off, at + deep * off))
        if looking in "ns":
            m.box(low, high, a, b, *((near, far) if stuff != "red lacquer" else (near2, far2)), stuff, faces="nstb",
                  **kw)
        else:
            m.box(*((near, far) if stuff != "red lacquer" else (near2, far2)), a, b, low, high, stuff, faces="ewtb",
                  **kw)
    for k in range(5):
        p = low + (high - low) * (k + 0.5) / 5
        near, far = sorted((at + 5.6 * off, at + 6.8 * off))
        spans = (p - 0.6, p + 0.6, y, y + 28.0, near, far) if looking in "ns" else (near, far, y, y + 28.0, p - 0.6,
                                                                                    p + 0.6)
        m.box(*spans, "red lacquer", tile=16.0, faces="nsew", step=99.0)


def shaft(room, edge, way, half=62.0, deep=126.0, gap=44.0, top=46.0):
    """The open shaft in the middle of the pagoda, beyond the rail at z = `edge`, toward the north
    (`way` -1) or the south (1): storeys of lit paper, lanterns on their ropes, clouds at its foot.
    `gap` and `top` are half the width and the height of the open side of the room that looks into it."""
    m = room.mesh("shaft")
    m.shadow, m.says = False, {"detail": 40.0}
    far = edge + way * deep
    z0, z1 = sorted((edge, far))
    ahead, back = ("n", "s") if way < 0 else ("s", "n")
    for n in range(-3, 3):
        y = 36.0 * n
        tier(m, ahead, far, -half, half, y, light=n != 1)
        tier(m, "w", -half, z0, z1, y, light=n % 2 == 0)
        tier(m, "e", half, z0, z1, y, light=n % 2 == 1)
        for low, high in ((-half, -gap), (gap, half)):
            m.wall(back, edge, low, high, y, y + 36.0, "plaster", tile=32.0, tint=(0.40, 0.38, 0.42), step=99.0)
    m.wall(back, edge, -gap, gap, -108.0, -1.0, "plaster", tile=32.0, tint=(0.40, 0.38, 0.42), step=60.0)
    m.wall(back, edge, -gap, gap, top, 108.0, "plaster", tile=32.0, tint=(0.40, 0.38, 0.42), step=60.0)
    sea = room.mesh("clouds in the shaft")
    sea.shadow, sea.says = False, {"detail": 0.0}
    sea.floor(-100.0, -half, half, z0, z1, "sea of clouds", tile=120.0, step=40.0, tint=(0.30, 0.38, 0.62))
    sea.floor(108.0, -half, half, z0, z1, "night", step=200.0, under=True, tint=(0.010, 0.022, 0.09))
    lights = room.mesh("lanterns in the shaft")
    lights.shadow, lights.says = False, {"detail": 0.0}
    rng = random.Random(3630)
    for k in range(9):
        x, z = -46.0 + 92.0 * ((k * 0.382) % 1), edge + way * (34.0 + 74.0 * ((k * 0.618) % 1))
        y, size = rng.uniform(-48.0, 62.0), rng.uniform(1.4, 2.2)
        lights.box(x - 0.2, x + 0.2, y + 3.0 * size, 108.0, z - 0.2, z + 0.2, "iron", faces="nsew", step=200.0)
        with lights.placed((x, y, z), scale=size):
            lights.lathe([(1.35, -2.4), (2.65, 0.0), (1.35, 2.4)], 8, "paper lantern", around=2.0, whole=True)
            lights.lathe([(1.35, 2.4), (0.0, 3.2)], 8, "iron", tile=8.0)
    room.lamp("the shaft's lanterns", (0.0, 20.0, edge + way * 60.0), 26000.0, (1.0, 0.72, 0.46), size=20.0,
              shadow=False)


def stands(room, places, watts=1200.0, tint=WARM, scale=0.9):
    """Stone lanterns, and what they stand on that bars the player."""
    for x, z in places:
        with room.mesh("stone lanterns").placed((x, 0.0, z)) as m:
            lantern_of_stone(room, m, scale)
        room.lamp(f"stand {x:g} {z:g}", (x * 0.96, 10.4 * scale, z * 0.96), watts, tint, size=1.2)
    return [(x - 2.7 * scale, x + 2.7 * scale, z - 2.7 * scale, z + 2.7 * scale) for x, z in places]


def strips(reach, sides, rows=16):
    """A round floor of so many flat sides, `reach` from its middle, one of them in the south, as
    strips for Room.walk()."""
    out = []
    corner = math.pi / sides
    for k in range(rows):
        z0, z1 = (-reach + 2 * reach * (k + n) / rows for n in (0, 1))
        z, half = max(abs(z0), abs(z1)), reach
        for n in range(1, sides // 2 + 1):
            a = 2 * corner * n
            if abs(math.sin(a)) > 1e-6:
                half = min(half, (reach - z * math.cos(a)) / abs(math.sin(a)))
                half = min(half, (reach + z * math.cos(a)) / abs(math.sin(a)))
        if half > 4.0:
            out.append((-half, half, z0, z1, 0.0))
    return out


def without(rooms, x0, x1, z0, z1):
    """Level floors with a piece taken out: over no floor the camera does not go, over one that only
    bars the player it does."""
    out = []
    for a, b, c, d, y in rooms:
        if x1 <= a or x0 >= b or z1 <= c or z0 >= d:
            out.append((a, b, c, d, y))
            continue
        low, high = max(c, z0), min(d, z1)
        out += [part for part in ((a, b, c, low, y), (a, b, high, d, y), (a, x0, low, high, y), (x1, b, low, high, y))
                if part[1] - part[0] > 0.01 and part[3] - part[2] > 0.01]
    return out


def seal_door(room, looking, at, middle, y0=0.0, high=24.0, half=11.0):
    """A leaf of the Twin Seal Door, gold and silver, in a stone frame."""
    m = room.mesh("seal door")
    back = opening(m, looking, at, middle - half, middle + half, y0, y0 + high, 3.0, "dressed stone")
    first, second = ("gold seal", "silver seal") if looking in "ne" else ("silver seal", "gold seal")
    picture(m, looking, back, middle - half, middle, y0, y0 + high, first)
    picture(m, looking, back, middle, middle + half, y0, y0 + high, second)
    off = {"n": 1, "s": -1, "w": 1, "e": -1}[looking]

    def beam(a, b, low, top, deep):
        near, far = sorted((at, at + deep * off))
        if looking in "ns":
            m.box(a, b, low, top, near, far, "dressed stone", tile=12.0, step=9.0)
        else:
            m.box(near, far, low, top, a, b, "dressed stone", tile=12.0, step=9.0)

    for side in (-1, 1):
        beam(*sorted((middle + half * side, middle + (half + 3.0) * side)), y0, y0 + high, 1.8)
    beam(middle - half - 4.4, middle + half + 4.4, y0 + high, y0 + high + 3.4, 2.4)


# --- 2A, the Landing ------------------------------------------------------------------------------------
J_X, J_S, J_N, J_TOP = 42.0, 34.0, -26.0, 46.0


def pagoda(m, at, scale=1.0, yaw=0.0):
    """The pagoda itself, small: three roofs, and the dragons on the last."""
    with m.placed(at, yaw=yaw, scale=scale):
        for n, (half, y, high) in enumerate(((3.4, 0.0, 2.6), (2.7, 3.7, 2.3), (2.0, 7.1, 2.0))):
            m.box(-half, half, y, y + high, -half, half, "red lacquer", tile=6.0, faces="nsew", grain=False)
            for looking, z in (("s", -half - 0.03), ("n", half + 0.03)):
                m.wall(looking, z, -half * 0.55, half * 0.55, y + 0.5, y + high - 0.3, "lit paper")
            for looking, x in (("e", -half - 0.03), ("w", half + 0.03)):
                m.wall(looking, x, -half * 0.55, half * 0.55, y + 0.5, y + high - 0.3, "lit paper")
            eave, ridge, base = half + 2.0, half * 0.72, y + high
            for k in range(4):              # a roof of four sides whose corners turn up
                with m.placed(yaw=90.0 * k):
                    m.face([(-eave, base + 0.35, eave), (0.0, base - 0.25, eave), (0.0, base + 1.4, ridge),
                            (-ridge, base + 1.4, ridge)],
                           [(-eave / 6, 0), (0, 0), (0, 0.5), (-ridge / 6, 0.5)], "roof tiles")
                    m.face([(0.0, base - 0.25, eave), (eave, base + 0.35, eave), (ridge, base + 1.4, ridge),
                            (0.0, base + 1.4, ridge)],
                           [(0, 0), (eave / 6, 0), (ridge / 6, 0.5), (0, 0.5)], "roof tiles")
                    m.face([(eave, base + 0.35, eave), (0.0, base - 0.25, eave), (-eave, base + 0.35, eave),
                            (-half, base - 0.1, half), (half, base - 0.1, half)], None, "timber")
            if n == 2:
                m.floor(base + 1.4, -ridge, ridge, -ridge, ridge, "roof tiles", tile=6.0)
                for x, skin in ((-0.9, "gilt"), (0.9, "silver scales")):
                    m.tube([(x * 2.4, base + 1.4, 0.9), (x * 1.5, base + 2.5, 0.0), (x * 0.7, base + 1.9, -0.7),
                            (x * 0.9, base + 3.2, -0.2), (x * 0.4, base + 3.6, 0.8)],
                           [0.0, 0.34, 0.36, 0.30, 0.10], 5, skin, tile=3.0)


def landing(room):
    m = room.mesh("floor")
    m.floor(0.0, -J_X, J_X, J_N, J_S, "boards", tile=24.0, holes=[(-9.0, 9.0, J_N, J_S), (-J_X, J_X, -7.0, 11.0)],
            turn=True)
    m.floor(0.0, -9.0, 9.0, J_N, J_S, "aisle stone", tile=18.0)
    for x0, x1 in ((-J_X, -9.0), (9.0, J_X)):
        m.floor(0.0, x0, x1, -7.0, 11.0, "aisle stone", tile=18.0)
    m.box(-J_X, J_X, -2.6, 0.0, J_N - 1.6, J_N, "timber", tile=16.0, faces="nst", step=16.0)
    walls, trim = room.mesh("walls"), room.mesh("timbers")
    way_down = (-11.0, 11.0, 0.0, 22.0)
    walls.wall("s", J_S, -J_X, J_X, 0.0, J_TOP, "plaster", tile=32.0, holes=[way_down])
    for looking, x, name in (("w", -J_X, "gold leaf"), ("e", J_X, "silver leaf")):
        walls.wall(looking, x, J_N, J_S, 0.0, J_TOP, "plaster", tile=32.0, holes=[(-8.0, 12.0, 0.0, 21.0)])
        doorway(trim, looking, x, 2.0, 10.0, 0.0, 21.0, name)
        bays(trim, looking, x, (J_N + 1.3, -12.0, 16.0, J_S - 1.3), J_TOP - 4.0, doors=[(-10.6, 14.6)])
        hanging(trim, looking, x, 24.0, 4.4, 12.0, 31.0, "banner")
        near, far = sorted((x + (0.4 if looking == "w" else -0.4), x))
        walls.wall(looking, near if looking == "e" else far, -9.0, 13.0, 27.4, 32.0, "shoji", whole=(0, 0, 4, 1))
    bays(trim, "s", J_S, (-J_X + 1.3, -13.6, 13.6, J_X - 1.3), J_TOP - 4.0, doors=[(-14.9, 14.9)])
    for x in (-27.5, 27.5):
        picture(walls, "s", J_S - 0.4, x - 8.6, x + 8.6, 13.0, 30.0, "window")
    m = room.mesh("ceiling")
    m.floor(J_TOP, -J_X, J_X, J_N, J_S, "coffers", tile=11.0, step=14.0, under=True)
    for z in (J_N, -4.0, 16.0):
        m.box(-J_X, J_X, J_TOP - 5.0, J_TOP, z - 1.6, z + 1.6, "timber", faces="nsb", step=14.0)
    # the stair down, warm light at its foot
    m = room.mesh("way down")
    back = opening(m, "s", J_S, *way_down, 20.0, "plaster", tile=32.0, sill=False)
    for k in range(9):
        z, y = J_S + 2.2 * k, -1.7 * k
        m.floor(y, -11.0, 11.0, z, z + 2.2, "boards", tile=12.0)
        if k:
            for side in (-1, 1):
                m.wall("w" if side < 0 else "e", 11.0 * side, z, z + 2.2, y, 0.0, "plaster", tile=32.0)
    m.wall("s", back, -11.0, 11.0, -16.0, 22.0, "plaster", tile=32.0, tint=(0.9, 0.7, 0.5))
    for side in (-1, 1):
        m.box(*sorted((11.0 * side, 13.6 * side)), 0.0, 23.0, J_S - 2.4, J_S, "red lacquer", tile=8.0, faces="ewn",
              step=9.0)
    m.box(-16.0, 16.0, 23.0, 25.4, J_S - 3.2, J_S, "red lacquer", tile=8.0, step=9.0)
    m.box(-17.4, 17.4, 25.4, 26.6, J_S - 3.8, J_S, "gilt", tile=8.0, step=9.0)
    room.lamp("the first floor's light", (0.0, 3.0, J_S + 15.0), 2600.0, WARM, size=2.0)
    # the rail, and the pillars that carry the beam over it
    m = room.mesh("rail")
    for low, high in ((-J_X, -24.6), (-19.4, 19.4), (24.6, J_X)):
        balustrade(m, "n", J_N + 0.6, low, high)
    m = room.mesh("columns")
    for x in (-22.0, 22.0):
        column(m, x, J_N + 1.6)
        m.box(x - 1.4, x + 1.4, 38.6, J_TOP, J_N + 0.2, J_N + 3.0, "timber", tile=8.0, faces="nsew")
    m = room.mesh("model of the pagoda")
    m.box(-34.0, -20.0, 0.0, 4.6, 15.0, 29.0, "timber", tile=8.0, faces="nsew", step=8.0)
    m.floor(4.6, -34.6, -19.4, 14.4, 29.6, "red lacquer", tile=8.0)
    pagoda(m, (-27.0, 4.6, 22.0), 1.0)
    room.lamp("model", (-27.0, 15.0, 12.0), 520.0, WARM, size=1.0)
    chimes(room.mesh("chimes"), (31.0, 0.0, J_N + 6.4))
    weather(room, [(x, 33.0, J_N + 4.4, 15.0) for x in (-22.0, 22.0)] + [(0.0, 40.0, J_N + 1.8, 13.0)], (0.10, 0.99))
    shaft(room, J_N, -1, gap=J_X, top=J_TOP)
    for x, z in ((-22.0, 6.0), (22.0, 6.0), (0.0, 24.0)):
        hung_lantern(room, x, 38.6, z, J_TOP, watts=3600.0, scale=1.1)
    room.panel("moon in the shaft", (0.0, 70.0, J_N - 40.0), (0.0, 0.0, 0.0), 40.0, 40.0, 30000.0, MOON)
    dim(room, "landing", (0.0, 34.0, 6.0), 4600.0, (0.66, 0.70, 1.0))
    room.walk([(-J_X + 1.0, J_X - 1.0, J_N + 1.4, J_S - 0.6, 0.0)],
              [*((x - 4.4, x + 4.4, J_N, J_N + 6.0) for x in (-22.0, 22.0)), (-34.8, -19.2, 14.2, 29.8),
               (21.6, 40.4, J_N + 4.0, J_N + 8.8)])
    room.touch(4000, -11.0, 11.0, 0.0, 22.0, J_S - 2.4, J_S + 5.0)
    room.touch(4600, -J_X - 5.0, -J_X + 2.8, 0.0, 21.0, -7.0, 11.0)
    room.touch(4601, J_X - 2.8, J_X + 5.0, 0.0, 21.0, -7.0, 11.0)
    room.touch(4602, 23.0, 39.0, 0.0, 14.0, J_N + 4.6, J_N + 10.6)
    room.touch(4603, -9.0, 9.0, 0.0, 12.0, J_N - 3.0, J_N + 3.2)
    room.touch(4604, -35.0, -17.6, 0.0, 16.0, 12.6, 30.0)
    room.start(0.0, 0.0, 20.0, 180.0)
    room.camera("view from the stair", (10.0, 24.0, 46.0), (-4.0, 8.0, -30.0))


# --- 2B, the Outer Gallery ------------------------------------------------------------------------------
K_W, K_E, K_IN = -66.0, 30.0, -36.0          # the rail in the west, the landing's door, the building's corner
K_S, K_NEAR, K_N = 38.0, 10.0, -112.0        # the rail in the south, the building, the tower's door
K_TOP = 42.0
SCREENS, SCREEN_X = (-18.0, -50.0, -82.0), -50.0     # the standing screens that break the wind, and how far out
BRIDGE_Z = 24.0


def rope_bridge(m, x0, x1, y0, y1, z, half=4.6, sag=9.0, planks=34):
    """A bridge of planks on ropes, from x0 to x1."""
    def at(t):
        return x0 + (x1 - x0) * t, y0 + (y1 - y0) * t - 4 * sag * t * (1 - t)

    for k in range(planks):
        (xa, ya), (xb, yb) = at((k + 0.08) / planks), at((k + 0.92) / planks)
        points = [(xa, ya, z + half), (xb, yb, z + half), (xb, yb, z - half), (xa, ya, z - half)]
        points = points if xb > xa else points[::-1]
        m.face(points, [(0.0, 0.0), (0.12, 0.0), (0.12, 1.0), (0.0, 1.0)], "boards", (0.95, 0.85, 0.75))
        m.face(points[::-1], None, "timber")
    for side in (-1, 1):
        for up, thick in ((0.1, 0.35), (6.4, 0.42)):
            path = [(at(k / 12)[0], at(k / 12)[1] + up, z + side * half) for k in range(13)]
            m.tube(path, [thick] * 13, 4, "rope", tile=4.0)
        for k in range(1, 12):
            x, y = at(k / 12)
            m.box(x - 0.12, x + 0.12, y, y + 6.4, z + side * half - 0.12, z + side * half + 0.12, "rope",
                  faces="nsew", step=99.0)


def far_garden(room, at):
    """The Bell Garden as it is seen from the gallery: a terrace on a spire of rock, its bells and lamps."""
    m = room.mesh("the garden, far off")
    m.shadow, m.says = False, {"detail": 40.0}
    x, y, z = at
    with m.placed(at):
        ring_floor(m, 0.0, 44.0, 12, "aisle stone", tile=30.0, tint=COOL)
        m.lathe([(0.0, -70.0), (13.0, -52.0), (22.0, -30.0), (40.0, -9.0), (46.0, -3.0), (46.0, 0.0), (44.0, 0.0)],
                12, "stone", around=8.0, tile=40.0, smooth=False, tint=(0.60, 0.66, 0.95))
        for a, size in ((140.0, 1.0), (185.0, 1.7), (230.0, 1.35), (355.0, 1.7), (40.0, 1.0)):
            px, pz = 34.0 * math.sin(math.radians(a)), 34.0 * math.cos(math.radians(a))
            with m.placed((px, 0.0, pz), yaw=a, scale=size):
                for s in (-1, 1):
                    m.box(4.6 * s - 0.5, 4.6 * s + 0.5, 0.0, 12.0, -0.5, 0.5, "red lacquer", tile=8.0, faces="nsew",
                          step=99.0)
                m.box(-6.4, 6.4, 11.4, 13.0, -0.8, 0.8, "red lacquer", tile=8.0, step=99.0)
                with m.placed((0.0, 3.0, 0.0)):
                    m.lathe([(3.0, 0.0), (2.5, 3.0), (2.0, 5.6), (0.0, 7.4)], 8, "bronze", whole=True)
        for a in (80.0, 100.0, 262.0, 278.0):
            px, pz = 40.0 * math.sin(math.radians(a)), 40.0 * math.cos(math.radians(a))
            with m.placed((px, 0.0, pz)):
                m.lathe([(1.4, 0.0), (0.7, 6.0), (1.8, 7.0), (1.8, 10.0), (0.0, 12.0)], 6, "lit paper", tile=8.0)
    room.lamp("the garden's lamps", (x, y + 26.0, z), 15000.0, (0.80, 0.80, 1.0), size=8.0)


def gallery(room):
    m = room.mesh("floor")
    m.floor(0.0, K_W, K_E, K_NEAR, K_S, "boards", tile=24.0)
    m.floor(0.0, K_W, K_IN, K_N, K_NEAR, "boards", tile=24.0, turn=True)
    m.box(K_W, K_E, -3.0, 0.0, K_S, K_S + 1.6, "timber", tile=16.0, faces="nst")
    m.box(K_W - 1.6, K_W, -3.0, 0.0, K_N, K_S + 1.6, "timber", tile=16.0, faces="ewt")
    # the building: plaster and red posts, lit paper above, screens of gold leaf
    walls, trim = room.mesh("walls"), room.mesh("timbers")
    walls.wall("n", K_NEAR, K_IN, K_E, 0.0, K_TOP, "plaster", tile=32.0)
    walls.wall("e", K_IN, K_N, K_NEAR, 0.0, K_TOP, "plaster", tile=32.0)
    walls.wall("e", K_E, K_NEAR, K_S, 0.0, K_TOP, "plaster", tile=32.0, holes=[(15.0, 33.0, 0.0, 20.0)])
    walls.wall("n", K_N, K_W, K_IN, 0.0, K_TOP, "plaster", tile=32.0, holes=[(-60.0, -42.0, 0.0, 20.0)])
    doorway(trim, "e", K_E, 24.0, 9.0, 0.0, 20.0, "gold leaf")
    doorway(trim, "n", K_N, -51.0, 9.0, 0.0, 20.0, "gold leaf")
    bays(trim, "n", K_NEAR, (K_IN + 1.3, -14.0, 8.0, K_E - 1.3), K_TOP)
    bays(trim, "e", K_IN, (K_NEAR - 1.3, -18.0, -34.0, -50.0, -66.0, -82.0, -98.0, K_N + 1.3), K_TOP)
    for a, b in ((-32.0, -16.6), (-11.4, 5.4), (10.6, 26.4)):
        walls.wall("n", K_NEAR + 0.4, a, b, 11.0, 32.0, "shoji", whole=(0, 0, 2, 2))
    for a, b in ((-16.4, 6.4), (-32.4, -19.6), (-48.4, -35.6), (-64.4, -51.6), (-80.4, -67.6), (-96.4, -83.6),
                 (-109.4, -99.6)):
        walls.wall("e", K_IN - 0.4, a, b, 11.0, 32.0, "shoji", whole=(0, 0, 2, 2))
    m = room.mesh("roof")
    m.floor(K_TOP, K_W, K_E, K_NEAR, K_S, "boards", tile=24.0, step=14.0, under=True, tint=(0.62, 0.52, 0.46))
    m.floor(K_TOP, K_W, K_IN, K_N, K_NEAR, "boards", tile=24.0, step=14.0, under=True, tint=(0.62, 0.52, 0.46))
    for x in (K_IN, -14.0, 8.0):
        m.box(x - 1.0, x + 1.0, K_TOP - 2.6, K_TOP, K_NEAR, K_S, "timber", faces="ewb", step=14.0)
    for z in (-2.0, *(z + 16.0 for z in SCREENS), *SCREENS, -98.0):
        m.box(K_W, K_IN, K_TOP - 2.6, K_TOP, z - 1.0, z + 1.0, "timber", faces="nsb", step=14.0)
    for low, high, at, along in ((K_W - 1.0, K_E, K_S - 1.0, True), (K_N, K_S, K_W + 1.0, False)):
        spans = ((low, high, at - 1.2, at + 1.2) if along else (at - 1.2, at + 1.2, low, high))
        m.box(spans[0], spans[1], K_TOP - 4.0, K_TOP, spans[2], spans[3], "red lacquer", tile=16.0,
              faces="nsb" if along else "ewb", step=14.0)
    m.face([(K_W, K_TOP, K_S), (K_E, K_TOP, K_S), (K_E, K_TOP - 5.0, K_S + 12.0), (K_W - 12.0, K_TOP - 5.0, K_S
                                                                                   + 12.0)][::-1],
           [(0, 0), (6, 0), (6, 0.7), (-0.7, 0.7)][::-1], "timber")           # the eaves, from below
    m.face([(K_W, K_TOP, K_N), (K_W, K_TOP, K_S), (K_W - 12.0, K_TOP - 5.0, K_S + 12.0),
            (K_W - 12.0, K_TOP - 5.0, K_N)][::-1], [(0, 0), (9, 0), (9.7, 0.7), (0, 0.7)][::-1], "timber")
    # pillars at the edge, the rail between them, and the bridge's gate
    m, rails = room.mesh("columns"), room.mesh("rail")
    for x, z in ((K_E - 3.0, K_S - 1.0), (-2.0, K_S - 1.0), (-34.0, K_S - 1.0), (K_W + 1.0, K_S - 1.0),
                 (K_W + 1.0, 8.0), (K_W + 1.0, -26.0), (K_W + 1.0, -58.0), (K_W + 1.0, -90.0)):
        with m.placed((x, 0.0, z)):
            m.lathe([(2.6, 0.0), (2.6, 1.4), (1.6, 2.4)], 8, "dressed stone", tile=8.0, smooth=False)
            m.lathe([(1.5, 2.4), (1.5, 14.0), (1.5, 26.0), (1.5, K_TOP - 4.0)], 8, "red lacquer", around=2.0,
                    tile=8.0)
            m.lathe([(1.9, K_TOP - 7.0), (1.9, K_TOP - 5.4)], 8, "gilt", around=2.0, tile=8.0)
    balustrade(rails, "s", K_S - 0.6, K_W + 2.0, K_E)
    balustrade(rails, "w", K_W + 0.6, K_N, BRIDGE_Z - 7.0)
    balustrade(rails, "w", K_W + 0.6, BRIDGE_Z + 7.0, K_S)
    gate = room.mesh("bridge gate")
    for side in (-1, 1):
        gate.box(K_W - 0.9, K_W + 0.9, 0.0, 14.0, BRIDGE_Z + 6.0 * side - 0.9, BRIDGE_Z + 6.0 * side + 0.9,
                 "red lacquer", tile=8.0, faces="nsewt", step=9.0)
        with gate.placed((K_W, 14.0, BRIDGE_Z + 6.0 * side)):
            gate.lathe([(1.3, 0.0), (0.8, 0.6), (1.3, 1.9), (0.0, 3.6)], 6, "gilt", tile=4.0)
        gate.tube([(K_W, 6.8, BRIDGE_Z + 6.0 * side), (K_W - 4.0, 6.4, BRIDGE_Z + 4.6 * side)], [0.45, 0.42], 4,
                  "rope", tile=4.0)
    bridge = room.mesh("rope bridge")
    bridge.says = {"detail": 40.0}
    rope_bridge(bridge, K_W - 1.6, -166.0, -0.4, -30.0, BRIDGE_Z)
    far_garden(room, (-208.0, -30.0, BRIDGE_Z))
    # the screens, gold on both sides, on their feet
    m = room.mesh("standing screens")
    for z in SCREENS:
        m.box(SCREEN_X, K_IN, 1.4, 15.0, z - 0.8, z + 0.8, "gold leaf", faces="ns", whole=(0.0, 0.2, 1.0, 0.75),
              step=7.0, grain=False)
        m.box(SCREEN_X - 0.6, K_IN, 15.0, 16.2, z - 1.2, z + 1.2, "red lacquer", tile=8.0, step=9.0)
        m.box(SCREEN_X - 0.6, K_IN, 0.4, 1.6, z - 1.2, z + 1.2, "red lacquer", tile=8.0, step=9.0)
        m.box(SCREEN_X - 1.0, SCREEN_X + 0.4, 0.0, 16.8, z - 1.4, z + 1.4, "red lacquer", tile=8.0, step=9.0)
        m.box(SCREEN_X - 1.2, SCREEN_X + 0.6, 0.0, 1.0, z - 4.0, z + 4.0, "timber", tile=8.0)
        hung_lantern(room, K_IN - 7.0, 37.0, z + 9.0, K_TOP, watts=2600.0, scale=0.9)
    # the wind to be seen: streaks that fly south along the gallery, while a gust blows
    m = own(room, "gust", GUST, kind="walluv", params="[-1, 0, 0, 0, 0, 1, 0, 0, 0, -46]")
    m.air = True
    for x0, x1, y, shift in ((K_W, -40.0, 3.0, 0.0), (K_W + 6.0, K_IN - 1.0, 8.0, 0.37), (K_W, -44.0, 13.5, 0.71)):
        rows = cuts(K_N + 2.0, 9.0, 40.0)
        for z0, z1 in zip(rows, rows[1:]):
            m.face([(x0, y, z1), (x1, y, z1), (x1, y, z0), (x0, y, z0)],
                   [(0.0, shift - z1 / 72.0), (0.9, shift - z1 / 72.0), (0.9, shift - z0 / 72.0),
                    (0.0, shift - z0 / 72.0)], "gust")
    weather(room, [(K_W + 1.0, 30.0, z, 13.0) for z in (8.0, -26.0, -58.0, -90.0)], (0.12, 0.99))
    chimes(room.mesh("chimes"), (-14.0, 0.0, K_NEAR + 4.0))
    crows = room.mesh("crows")
    for x, turn in ((-22.0, 20.0), (-17.4, -35.0), (-8.0, 60.0)):       # on the south rail
        with crows.placed((x, 6.4, K_S - 0.6), yaw=turn):
            crows.lathe([(0.0, 0.0), (0.8, 0.7), (0.9, 1.5), (0.5, 2.5), (0.62, 3.0), (0.0, 3.6)], 7, "dark")
            crows.tube([(0.0, 3.0, 0.4), (0.0, 2.8, 1.5)], [0.22, 0.0], 4, "iron")
            crows.tube([(0.0, 1.4, -0.4), (0.0, 0.2, -2.6)], [0.7, 0.1], 5, "dark", flat=0.4)
    sky(room, (24.0, -72.0))
    clouds_below(room)
    room.sun("moon", (-200.0, 120.0, -60.0), (0.0, 0.0, 0.0), 1.5, MOON, wide=2.0)
    hung_lantern(room, 20.0, 37.0, 24.0, K_TOP, watts=2600.0, scale=0.9)
    hung_lantern(room, -14.0, 37.0, 30.0, K_TOP, watts=2600.0, scale=0.9)
    hung_lantern(room, -51.0, 37.0, -106.0, K_TOP, watts=2600.0, scale=0.9)
    dim(room, "gallery", (-40.0, 32.0, 24.0), 3600.0, (0.60, 0.68, 1.0))
    dim(room, "gallery, north", (-56.0, 32.0, -60.0), 3600.0, (0.60, 0.68, 1.0))
    room.walk([(K_W + 2.0, K_E - 0.8, K_NEAR + 1.0, K_S - 2.0, 0.0),
               (K_W + 2.0, K_IN - 1.0, K_N + 0.8, K_NEAR + 1.0, 0.0)],
              [*((SCREEN_X - 1.6, K_IN - 1.0, z - 1.8, z + 1.8) for z in SCREENS),
               (-23.4, -4.6, K_NEAR + 1.0, K_NEAR + 6.4)])
    room.touch(4000, K_E - 2.8, K_E + 5.0, 0.0, 20.0, 16.0, 32.0)
    room.touch(4600, -59.0, -43.0, 0.0, 20.0, K_N - 5.0, K_N + 2.8)
    room.touch(4601, K_W - 4.0, K_W + 4.0, 0.0, 14.0, BRIDGE_Z - 7.0, BRIDGE_Z + 7.0)
    room.touch(4602, SCREEN_X - 1.0, K_IN - 1.0, 0.0, 15.0, SCREENS[0] - 1.6, SCREENS[0] + 3.6)
    room.touch(4603, -23.0, -5.0, 0.0, 14.0, K_NEAR + 1.0, K_NEAR + 8.2)
    room.touch(4604, -25.0, -5.0, 0.0, 12.0, K_S - 4.0, K_S + 3.0)
    room.start(20.0, 0.0, 24.0, 270.0)
    room.camera("view from the landing's door", (44.0, 24.0, 22.0), (-60.0, 0.0, 22.0))


# --- 2C, the Bell Garden ----------------------------------------------------------------------------------
L_R, L_SIDES = 50.0, 12
# Each bell: the way to it from the middle (0 south, 90 east), and its size. High, low, low, high, middle.
BELLS = ((140.0, 0.72), (185.0, 1.22), (355.0, 1.22), (40.0, 0.72), (230.0, 0.96))
BELL_R, BELL_BEAM = 37.0, 14.2                # how far out they hang, and from how high: under the camera


def bell(room, n, turn, size):
    """The nth bell in its frame, facing the middle of the garden, and the light about it once it rings."""
    x, z = BELL_R * math.sin(math.radians(turn)), BELL_R * math.cos(math.radians(turn))
    half, high = 3.0 + 4.6 * size, BELL_BEAM
    m = room.mesh("bell frames")
    with m.placed((x, 0.0, z), yaw=turn + 180.0):
        for side in (-1, 1):
            m.box(half * side - 0.9, half * side + 0.9, 0.0, high, -0.9, 0.9, "red lacquer", tile=8.0, faces="nsew",
                  step=9.0)
            m.box(half * side - 1.5, half * side + 1.5, 0.0, 1.4, -2.6, 2.6, "dressed stone", tile=8.0)
        m.box(-half - 2.4, half + 2.4, high, high + 1.4, -1.1, 1.1, "red lacquer", tile=8.0, step=9.0)
        for back in (0.0, 180.0):               # a little roof
            with m.placed((0.0, high + 1.4, 0.0), yaw=back):
                m.face([(-half - 4.0, 0.0, 3.4), (half + 4.0, 0.0, 3.4), (half + 3.0, 1.8, 0.0),
                        (-half - 3.0, 1.8, 0.0)],
                       [(0, 0), (2, 0), (1.9, 0.5), (0.1, 0.5)], "roof tiles")
                m.face([(half + 4.0, 0.0, 3.4), (-half - 4.0, 0.0, 3.4), (-half - 3.0, 0.4, 0.0),
                        (half + 3.0, 0.4, 0.0)], None, "timber")
        foot = high - 10.7 * size
        with m.placed((0.0, foot, 0.0), scale=size):
            m.lathe([(4.0, 0.0), (4.15, 0.5), (3.7, 1.4), (3.45, 4.4), (3.2, 7.2), (2.4, 8.7), (0.9, 9.4),
                     (0.0, 9.5)], 14, "bronze", whole=True)
            m.lathe([(0.0, 0.7), (4.0, 0.0)], 14, "dark")
            m.tube([(-0.9, 9.2, 0.0), (0.0, 10.6, 0.0), (0.9, 9.2, 0.0)], [0.35, 0.40, 0.35], 5, "bronze", tile=6.0)
        with m.placed((half * 0.62, foot + 3.0 * size, 5.2 * size), yaw=205.0):   # the beam that strikes it
            m.tube([(0.0, 0.0, -2.6 * size), (0.0, 0.0, 2.6 * size)], [0.7 * size, 0.7 * size], 6, "timber",
                   tile=8.0)
            m.roundel(0.7 * size, 6, "timber")
    glow = own(room, f"bell {n + 1} rings", BELL + n)
    glow.air = True
    gilt = n == len(BELLS) - 1
    tint = (0.80, 0.56, 0.20) if gilt else (0.34, 0.54, 0.86)
    with glow.placed((x, 0.0, z), yaw=turn + 180.0):
        mid = foot + 4.6 * size
        shine(glow, (0.0, mid, 4.6 * size), 8.0 * size, mul(tint, 0.80))
        for r in (6.4, 9.2):                # rings of light on the ground
            for r0, r1, a, b in ((r - 0.9, r, 0.0, 0.9), (r, r + 0.5, 0.9, 0.0)):
                for k in range(20):
                    t0, t1 = 2 * math.pi * k / 20, 2 * math.pi * (k + 1) / 20
                    points = [(q * size * math.sin(t), 0.25, q * size * math.cos(t))
                              for q, t in ((r1, t0), (r1, t1), (r0, t1), (r0, t0))]
                    glow.face(points, None, "light", [mul(tint, v * 0.62 * 6.4 / r) for v in (b, b, a, a)])
    room.lamp(f"bell {n + 1}", (x * 0.72, 15.0, z * 0.72), 1500.0, WARM if gilt else (0.80, 0.86, 1.0), size=2.0)
    reach = half + 2.4
    c, s = abs(math.cos(math.radians(turn))), abs(math.sin(math.radians(turn)))
    wide, deep = reach * c + 3.4 * s, reach * s + 3.4 * c
    # to press A at: from the bell to well over the floor before it
    fx, fz = x - 5.4 * math.sin(math.radians(turn)), z - 5.4 * math.cos(math.radians(turn))
    room.touch(4602 + n, min(x, fx) - wide * 0.62, max(x, fx) + wide * 0.62, 0.0, 15.0,
               min(z, fz) - deep * 0.62, max(z, fz) + deep * 0.62)
    return x - wide * 0.86, x + wide * 0.86, z - deep * 0.86, z + deep * 0.86


def pagoda_wall(room, x, y):
    """The pagoda from outside, as it stands behind the garden: its storeys, lit, and their roofs."""
    m = room.mesh("the pagoda, near")
    m.shadow, m.says = False, {"detail": 40.0}
    for n, (half, low, high) in enumerate(((78.0, -110.0, -36.0), (70.0, -22.0, 24.0), (60.0, 38.0, 78.0),
                                           (50.0, 92.0, 126.0))):
        at = x + 8.0 * n
        m.wall("e", at, -half, half, y + low, y + high, "plaster", tile=40.0, step=40.0, tint=(0.62, 0.60, 0.74))
        for k in range(int(half / 9)):
            z = -half + 6.0 + (2 * half - 12.0) * k / (int(half / 9) - 1)
            m.box(at - 1.6, at, y + low, y + high, z - 1.1, z + 1.1, "red lacquer", tile=16.0, faces="wns",
                  step=60.0)
        rows = [high - 24.0] if n else [high - 24.0, high - 58.0]
        for r in rows:
            m.wall("e", at - 0.5, -half + 5.0, half - 5.0, y + r, y + r + 13.0, "shoji",
                   whole=(0, 0, int(half / 5), 1), step=60.0)
        m.face([(at + 6.0, y + high + 13.0, -half + 6.0), (at + 6.0, y + high + 13.0, half - 6.0),
                (at - 17.0, y + high - 1.0, half + 14.0), (at - 17.0, y + high - 1.0, -half - 14.0)][::-1],
               [(0.4, 1.4), (half / 8 - 0.4, 1.4), (half / 8, 0.0), (0.0, 0.0)][::-1], "roof tiles")
        m.face([(at - 17.0, y + high - 1.0, -half - 14.0), (at - 17.0, y + high - 1.0, half + 14.0),
                (at, y + high + 1.0, half), (at, y + high + 1.0, -half)][::-1],
               [(0, 0), (9, 0), (9, 1), (0, 1)][::-1], "timber")


def bell_garden(room):
    m = room.mesh("floor")
    with m.placed(pitch=-90.0):
        m.roundel(12.0, 36, "medallion", rings=2)
    ring_floor(m, 12.0, 14.6, 36, "inlay", around=6)
    corner = math.cos(math.pi / L_SIDES)
    for r0, r1 in ((14.6, 26.0), (26.0, 37.0)):
        ring_floor(m, r0, r1, 36, "aisle stone", tile=24.0, tint=(0.86, 0.90, 1.0))
    for k in range(L_SIDES):
        with m.placed(yaw=360.0 * k / L_SIDES):
            half = math.pi / L_SIDES
            arc = [-half + 2 * half * n / 3 for n in range(4)]
            for t0, t1 in zip(arc, arc[1:]):
                points = [(L_R * math.tan(t0), 0.0, L_R), (L_R * math.tan(t1), 0.0, L_R),
                          (37.0 * math.sin(t1), 0.0, 37.0 * math.cos(t1)),
                          (37.0 * math.sin(t0), 0.0, 37.0 * math.cos(t0))]
                m.face(points, [(p[0] / 24.0, p[2] / 24.0) for p in points], "moss", (0.9, 0.95, 1.05))
    # its edge: a low wall of stone, open at the bridge in the east, and the rock under it
    m = room.mesh("edge")
    wide = L_R * math.tan(math.pi / L_SIDES)
    for k in range(L_SIDES):
        yaw = 360.0 * k / L_SIDES
        with m.placed(yaw=yaw):
            spans = [(-wide, -7.0), (7.0, wide)] if yaw == 90.0 else [(-wide, wide)]
            for a, b in spans:
                m.box(a, b, 0.0, 4.4, L_R - 0.4, L_R + 1.8, "dressed stone", tile=12.0, faces="nst", step=9.0,
                      tint=(0.86, 0.90, 1.0))
        with m.placed(yaw=yaw + 180.0 / L_SIDES):
            r = L_R / corner + 0.6
            m.box(-1.8, 1.8, 0.0, 6.6, r - 1.8, r + 1.8, "dressed stone", tile=8.0, tint=(0.86, 0.90, 1.0))
            with m.placed((0.0, 6.6, r)):
                m.lathe([(1.9, 0.0), (1.1, 0.8), (1.8, 2.2), (0.0, 4.4)], 6, "gilt", tile=6.0)
    m = room.mesh("rock")
    m.says = {"detail": 40.0}
    m.lathe([(8.0, -90.0), (22.0, -50.0), (44.0, -12.0), (57.0, -4.0), (56.0, 0.0), (51.0, 0.0)], 16, "stone",
            around=9.0, tile=40.0, smooth=False, tint=(0.60, 0.66, 0.95))
    solid = [bell(room, n, turn, size) for n, (turn, size) in enumerate(BELLS)]
    # the Tengu Lord's seat in the west: a red gate over it, a fan of his feathers
    m = room.mesh("seat")
    with m.placed(yaw=270.0):
        for n, (half, y, near) in enumerate(((15.0, 1.4, 30.0), (12.0, 2.8, 33.0))):
            m.box(-half, half, y - 1.4, y, near, L_R - 1.0, "dressed stone", tile=12.0, faces="newt")
        for side in (-1, 1):
            with m.placed((11.0 * side, 0.0, L_R - 3.0)):
                m.lathe([(2.0, 0.0), (2.0, 2.4), (1.5, 3.0), (1.35, 30.0)], 9, "red lacquer", around=2.0, tile=8.0)
        for y, half, thick, stuff in ((22.6, 14.0, 1.6, "red lacquer"), (29.0, 17.0, 2.0, "red lacquer"),
                                      (31.0, 18.4, 1.5, "roof tiles")):
            m.box(-half, half, y, y + thick, L_R - 4.4, L_R - 1.6, stuff, tile=8.0, step=9.0)
        m.tube([(-10.0, 21.6, L_R - 4.6), (-5.0, 18.6, L_R - 5.0), (0.0, 17.6, L_R - 5.2), (5.0, 18.6, L_R - 5.0),
                (10.0, 21.6, L_R - 4.6)], [0.4, 0.9, 1.1, 0.9, 0.4], 7, "rope", tile=4.0)
        m.box(-6.4, 6.4, 8.4, 9.4, 35.0, 40.0, "red lacquer", tile=8.0, step=9.0)
        for x in (-5.6, 5.6):
            m.box(x - 0.6, x + 0.6, 2.8, 8.4, 35.6, 39.4, "timber", tile=8.0, faces="nsew")
        fan = room.mesh("fan of feathers")
        with fan.placed(yaw=270.0):
            for n in range(7):
                a = -66.0 + 22.0 * n
                with fan.placed((0.0, 6.0, L_R - 6.0 + 0.10 * n), yaw=180.0, roll=a):
                    fan.sheet((-2.6, 1.0, 0.0), (1, 0, 0), UP, [0.0, 2.6, 5.2], [0.0, 5.5, 11.0], "feather",
                              whole=(0, 0, 1, 1))
    fires = own(room, "the seat's fires", LAMPS)
    fires.air = True
    with fires.placed(yaw=270.0):
        for x in (-9.0, 9.0):
            with room.mesh("braziers").placed(yaw=270.0) as b, b.placed((x, 2.8, 35.0)):
                b.lathe([(1.2, 0.0), (0.6, 1.0), (0.6, 3.4), (2.0, 4.6), (2.2, 5.8), (0.0, 5.0)], 8, "iron", tile=8.0)
            for turn in (0.0, 90.0, 180.0, 270.0):
                with fires.placed((x, 8.0, 35.0), yaw=turn):
                    fires.sheet((-2.0, 0.0, 0.0), (1, 0, 0), UP, [0.0, 4.0], [0.0, 7.0], "flame", whole=(0, 0, 1, 1))
            shine(fires, (x, 11.0, 33.6), 7.0, mul(FIRE, 0.7), yaw=180.0)
            pool(fires, x, 2.8, 32.0, 8.0, mul(FIRE, 0.5))
    scale_on_its_stand(room, (-37.5, 9.4, 0.0), 90.0, True)
    chest(room, LID_SHUT, LID_OPEN, (-24.0, 0.0, 29.0), yaw=140.0, scale=1.05)
    charms(room, (-24.0, 0.0, 29.0), yaw=140.0)
    # pines on the rock behind the wall, and the bridge back up
    rng = random.Random(3621)
    trees = room.mesh("trees")
    trees.says = {"detail": 24.0}
    pine, cherry = (0.20, 0.34, 0.20), (0.72, 0.42, 0.52)
    for turn, high, tint in ((250.0, 34.0, pine), (292.0, 30.0, cherry), (206.0, 30.0, pine), (15.0, 26.0, pine),
                             (160.0, 26.0, cherry)):
        a = math.radians(turn)
        tree(trees, (60.0 * math.sin(a), -6.0, 60.0 * math.cos(a)), high, rng, "leaves", tint, clumps=8)
    bridge = room.mesh("rope bridge")
    bridge.says = {"detail": 40.0}
    rope_bridge(bridge, L_R - 0.4, 158.0, -0.2, 30.0, 0.0)
    gate = room.mesh("bridge gate")
    for side in (-1, 1):
        gate.box(L_R - 0.6, L_R + 1.4, 0.0, 13.0, 6.0 * side - 0.9, 6.0 * side + 0.9, "red lacquer", tile=8.0,
                 faces="nsewt", step=9.0)
        with gate.placed((L_R + 0.4, 13.0, 6.0 * side)):
            gate.lathe([(1.3, 0.0), (0.8, 0.6), (1.3, 1.9), (0.0, 3.6)], 6, "gilt", tile=4.0)
    pagoda_wall(room, 162.0, 30.0)
    sky(room, (22.0, -90.0))
    clouds_below(room)
    room.sun("moon", (-200.0, 150.0, 40.0), (0.0, 0.0, 0.0), 2.0, MOON, wide=2.0)
    solid += stands(room, [(41.0, -13.0), (41.0, 13.0)], watts=1300.0)
    room.lamp("the seat", (-28.0, 14.0, 0.0), 1500.0, (1.0, 0.62, 0.40), size=3.0)
    dim(room, "garden", (0.0, 40.0, 0.0), 7000.0, (0.52, 0.62, 1.0))
    room.lamp("the pagoda's lamps", (120.0, 60.0, 0.0), 60000.0, (0.90, 0.74, 0.72), size=20.0, shadow=False)
    room.walk(strips(L_R - 1.6, L_SIDES), [*solid, (-L_R, -29.6, -15.4, 15.4), (-30.0, -18.0, 23.4, 34.6)])
    room.touch(4000, L_R - 4.4, L_R + 4.0, 0.0, 14.0, -8.0, 8.0)
    room.touch(4600, -39.0, -27.6, 0.0, 14.0, -8.0, 8.0)
    room.touch(4601, -30.0, -17.0, 0.0, 10.0, 22.6, 34.0)
    room.start(36.0, 0.0, 0.0, 270.0)
    room.camera("view from the bridge", (62.0, 24.0, 8.0), (-20.0, 6.0, 0.0))


# --- 2H, the Drum Tower -------------------------------------------------------------------------------------
M_R, M_SIDES, M_TOP = 42.0, 8, 46.0


def drum_tower(room):
    m = room.mesh("floor")
    with m.placed(pitch=-90.0):
        m.roundel(12.0, 32, "medallion", rings=2)
    ring_floor(m, 12.0, 14.0, 32, "gilt", tile=8.0)
    half = math.pi / M_SIDES
    for r0, r1 in ((14.0, 28.0), (28.0, M_R)):
        for k in range(M_SIDES):
            with m.placed(yaw=360.0 * k / M_SIDES):
                arc = [-half + 2 * half * n / 4 for n in range(5)]
                for t0, t1 in zip(arc, arc[1:]):
                    def out(r, t):
                        return (r * math.tan(t), 0.0, r) if r > 14.0 else (r * math.sin(t), 0.0, r * math.cos(t))
                    points = [out(r1, t0), out(r1, t1), out(r0, t1), out(r0, t0)]
                    m.face(points, [(p[0] / 24.0, p[2] / 24.0) for p in points], "boards")
    wide = M_R * math.tan(half)
    walls, trim, rails = room.mesh("walls"), room.mesh("timbers"), room.mesh("rail")
    for k in range(M_SIDES):                # side 0 in the south, 2 east, 4 north, 6 west
        with walls.placed(yaw=45.0 * k), trim.placed(yaw=45.0 * k), rails.placed(yaw=45.0 * k):
            door = k in (0, 2)
            hole = (-9.0, 9.0, 0.0, 20.0) if k == 0 else (-11.0, 11.0, 0.0, 24.0) if k == 2 else (
                -13.0, 13.0, 0.0, 30.0) if k != 4 else None
            walls.wall("s", M_R, -wide, wide, 0.0, M_TOP, "plaster", tile=32.0, holes=[hole] if hole else [])
            rail(trim, "s", M_R, -wide, wide, 33.0, 35.0, 1.2, "red lacquer")
            if k == 0:
                doorway(trim, "s", M_R, 0.0, 9.0, 0.0, 20.0, "gold leaf")
            elif not door and k != 4:       # an open window down to the floor, a rail in it
                for x in (-13.0, 13.0):
                    trim.box(x - 1.2, x + 1.2, 0.0, 31.0, M_R - 1.8, M_R + 1.0, "red lacquer", tile=8.0,
                             faces="ewns", step=10.0)
                trim.box(-15.0, 15.0, 30.0, 32.2, M_R - 1.8, M_R + 1.0, "red lacquer", tile=8.0, step=10.0)
                balustrade(rails, "s", M_R - 0.2, -11.6, 11.6, step=7.8)
                trim.box(-13.0, 13.0, -2.0, 0.0, M_R, M_R + 5.0, "timber", tile=8.0, faces="nst", step=10.0)
            if door or k == 4:
                rail(trim, "s", M_R, -wide, wide, 38.0, 39.4, 0.8)
        with room.mesh("columns").placed(yaw=45.0 * k + 22.5) as c, c.placed((0.0, 0.0, M_R / math.cos(half) - 2.6)):
            c.lathe([(3.0, 0.0), (3.0, 1.2), (1.9, 2.4)], 8, "dressed stone", tile=8.0, smooth=False)
            c.lathe([(1.8, 2.4), (1.8, 14.0), (1.8, 26.0), (1.8, 42.0)], 8, "red lacquer", around=2.0, tile=8.0)
            c.lathe([(2.3, 42.0), (2.3, 44.0)], 8, "gilt", around=2.0, tile=8.0)
    seal_door(room, "e", M_R, 0.0)
    # the roof: eight ribs up to a boss
    m, top, eye = room.mesh("roof"), 70.0, 3.0
    for k in range(M_SIDES):
        with m.placed(yaw=45.0 * k):
            for n in range(3):
                r0, r1 = M_R + (eye - M_R) * n / 3, M_R + (eye - M_R) * (n + 1) / 3
                y0, y1 = M_TOP + (top - M_TOP) * n / 3, M_TOP + (top - M_TOP) * (n + 1) / 3
                h0, h1 = r0 * math.tan(half), r1 * math.tan(half)
                m.face([(h0, y0, r0), (-h0, y0, r0), (-h1, y1, r1), (h1, y1, r1)],
                       [(h0 / 16, r0 / 16), (-h0 / 16, r0 / 16), (-h1 / 16, r1 / 16), (h1 / 16, r1 / 16)], "boards",
                       (0.80, 0.62, 0.50))
        with m.placed(yaw=45.0 * k + 22.5):
            path = [(0.0, M_TOP - 1.0 + (top - M_TOP) * f, (M_R + (eye - M_R) * f) / math.cos(half))
                    for f in (0.0, 1 / 3, 2 / 3, 1.0)]
            m.tube(path, [1.3, 1.2, 1.1, 1.0], 4, "red lacquer", around=1.0, tile=8.0)
    with m.placed((0.0, top - 5.0, 0.0)):
        m.lathe([(0.0, 0.0), (3.0, 1.0), (4.0, 3.0), (3.4, 6.0)], 10, "gilt", around=4.0, tile=8.0)
    # the great drum in the north, on its frame, the gold dragons to either side of it
    m = room.mesh("great drum")
    m.box(-19.0, 19.0, 0.0, 2.4, -39.0, -21.0, "dressed stone", tile=12.0, faces="nsewt")
    drum(m, (0.0, 17.4, -30.0), 0.0, 13.0, 12.0)
    for z in (-35.0, -25.0):
        for side in (-1, 1):
            m.box(*sorted((13.4 * side, 15.8 * side)), 2.4, 27.0, z - 1.2, z + 1.2, "red lacquer", tile=8.0, step=9.0)
        m.box(-17.4, 17.4, 26.4, 28.6, z - 1.4, z + 1.4, "red lacquer", tile=8.0, step=9.0)
        m.box(-13.4, 13.4, 2.4, 3.7, z - 1.0, z + 1.0, "red lacquer", tile=8.0, step=9.0)
    for side in (-1, 1):
        m.box(*sorted((13.6 * side, 15.6 * side)), 15.6, 18.4, -34.0, -26.0, "gilt", tile=8.0)
        with m.placed((16.4 * side, 28.6, -30.0)):
            m.lathe([(1.4, 0.0), (0.9, 0.8), (1.6, 2.4), (0.0, 5.0)], 7, "gilt", tile=6.0)
    # the sticks on their rack in the south-west
    m = room.mesh("drumsticks")
    with m.placed((-27.0, 0.0, 27.0), yaw=135.0):
        for x in (-8.0, 8.0):
            m.box(x - 0.8, x + 0.8, 0.0, 13.0, -1.0, 1.0, "timber", tile=8.0, faces="nsewt")
        for y in (5.0, 10.0):
            m.box(-8.8, 8.8, y - 0.5, y + 0.5, 0.4, 1.0, "timber", tile=8.0, step=99.0)
            for k in range(2):
                with m.placed((0.0, y + 1.3 + 1.7 * k, 1.4)):
                    m.tube([(-9.0, 0.0, 0.0), (6.0, 0.0, 0.0), (6.4, 0.0, 0.0), (10.0, 0.0, 0.0)],
                           [0.55, 0.62, 1.05, 0.95], 7, "boards", tile=8.0)
    chest(room, LID_SHUT, LID_OPEN, (27.0, 0.0, -21.5), yaw=-40.0, scale=1.05)
    weather(room, [(15.4, 26.0, -23.0, 14.0), (-15.4, 26.0, -23.0, 14.0)], (0.25, 0.97))
    sky(room, (20.0, -100.0))
    clouds_below(room)
    solid = stands(room, [(-17.0, -14.0), (17.0, -14.0)], watts=1700.0)
    for a in (25.0, 155.0, 205.0, 335.0):
        hung_lantern(room, 25.0 * math.sin(math.radians(a)), 39.0, 25.0 * math.cos(math.radians(a)), 56.0,
                     watts=2600.0)
    room.sun("moon", (-200.0, 90.0, 30.0), (0.0, 0.0, 0.0), 1.4, MOON, wide=2.0)
    dim(room, "tower", (0.0, 34.0, 6.0), 5600.0, (0.70, 0.68, 0.94))
    room.walk(without(strips(M_R - 1.4, M_SIDES), -19.6, 19.6, -M_R, -21.0),
              [*solid, (-20.0, 20.0, -21.0, -20.4), (21.4, 32.4, -27.0, -16.4), (-36.0, -20.6, 20.6, 36.0),
               *((r * math.sin(a) - 2.4, r * math.sin(a) + 2.4, r * math.cos(a) - 2.4, r * math.cos(a) + 2.4)
                 for r, a in ((M_R / math.cos(half) - 2.6, math.radians(45.0 * k + 22.5)) for k in range(M_SIDES)))])
    room.touch(4000, -9.0, 9.0, 0.0, 20.0, M_R - 3.0, M_R + 5.0)
    room.touch(4600, M_R - 3.0, M_R + 5.0, 0.0, 24.0, -10.0, 10.0)
    room.touch(4601, -13.0, 13.0, 0.0, 20.0, -24.0, -18.4)
    room.touch(4602, 20.0, 31.0, 0.0, 10.0, -26.0, -14.4)
    room.touch(4603, -33.0, -18.6, 0.0, 14.0, 18.6, 33.0)
    room.touch(4604, -M_R - 3.0, -M_R + 3.4, 0.0, 14.0, -9.0, 9.0)
    room.start(0.0, 0.0, 28.0, 180.0)
    room.camera("view from the gallery's door", (10.0, 24.0, 50.0), (0.0, 14.0, -30.0))


# --- 2D, the Hall of Scrolls ----------------------------------------------------------------------------------
N_X, N_N, N_S, N_TOP = 44.0, -38.0, 36.0, 46.0
N_DOOR, P_DOOR = 0.0, 22.0                  # where the doors west and east are; and the one north


def scroll_shelves(m, looking, at, low, high, top=30.0):
    """A wall of pigeonholes with a ledge at its foot and a gilt board over it."""
    off = {"n": 1, "s": -1, "w": 1, "e": -1}[looking]

    def box(a, b, y0, y1, deep, material, **kw):
        near, far = sorted((at, at + deep * off))
        spans = (a, b, y0, y1, near, far) if looking in "ns" else (near, far, y0, y1, a, b)
        m.box(*spans, material, tile=8.0, step=12.0, **kw)

    n = max(1, round((high - low) / 11.0))
    m.wall(looking, at + 3.0 * off, low, high, 5.0, top, "scroll rolls", whole=(0, 0, n * 0.75, (top - 5.0) / 14.5))
    box(low, high, 0.0, 5.0, 4.2, "timber")
    box(low - 0.6, high + 0.6, top, top + 1.8, 4.2, "red lacquer")
    for k in range(n + 1):
        p = low + (high - low) * k / n
        box(p - 0.7, p + 0.7, 5.0, top, 4.0, "timber")


def tortoise(m, at, yaw=0.0):
    """A tortoise of stone, who carries the tablet on its back."""
    with m.placed(at, yaw=yaw):
        m.lathe([(7.6, 0.6), (7.9, 1.6), (6.4, 3.6), (3.6, 4.9), (0.0, 5.3)], 14, "dressed stone", around=4.0,
                tile=12.0)
        m.lathe([(6.6, 0.0), (7.6, 0.6)], 14, "dressed stone", tile=12.0)
        for x, z in ((-6.0, 5.4), (6.0, 5.4), (-6.0, -5.4), (6.0, -5.4)):
            m.box(x - 1.7, x + 1.7, 0.0, 1.8, z - 1.7, z + 1.7, "dressed stone", tile=8.0)
        m.tube([(0.0, 2.0, 6.4), (0.0, 3.4, 9.4), (0.0, 4.6, 11.2), (0.0, 4.4, 13.4)], [1.7, 1.6, 1.9, 0.7], 7,
               "dressed stone", tile=8.0)


def hall_of_scrolls(room):
    m = room.mesh("floor")
    m.floor(0.0, -N_X, N_X, N_N, N_S, "boards", tile=24.0, holes=[(-N_X, N_X, -9.0, 9.0)])
    m.floor(0.0, -N_X, N_X, -9.0, 9.0, "aisle stone", tile=18.0, tint=COOL)
    walls, trim = room.mesh("walls"), room.mesh("timbers")
    for looking, x, name in (("w", -N_X, "silver leaf"), ("e", N_X, "silver leaf")):
        walls.wall(looking, x, N_N, N_S, 0.0, N_TOP, "plaster", tile=32.0, holes=[(-9.0, 9.0, 0.0, 20.0)],
                   tint=(0.90, 0.92, 1.0))
        doorway(trim, looking, x, N_DOOR, 9.0, 0.0, 20.0, name, frame="timber")
        for a, b in ((N_N + 3.0, -14.0), (14.0, N_S - 3.0)):
            scroll_shelves(trim, looking, x, a, b)
        post(trim, looking, x, N_N + 1.3, 0.0, N_TOP - 4.0)
        post(trim, looking, x, N_S - 1.3, 0.0, N_TOP - 4.0)
        walls.wall(looking, x + (0.4 if looking == "w" else -0.4), -14.0, 14.0, 28.0, 38.0, "window",
                   whole=(0, 0.2, 3, 0.8))
    walls.wall("n", N_N, -N_X, N_X, 0.0, N_TOP, "plaster", tile=32.0, holes=[(P_DOOR - 9.0, P_DOOR + 9.0, 0.0,
                                                                             20.0)], tint=(0.90, 0.92, 1.0))
    walls.wall("s", N_S, -N_X, N_X, 0.0, N_TOP, "plaster", tile=32.0, tint=(0.90, 0.92, 1.0))
    doorway(trim, "n", N_N, P_DOOR, 9.0, 0.0, 20.0, "silver leaf", frame="timber")
    scroll_shelves(trim, "n", N_N, -N_X + 3.0, -26.0)
    scroll_shelves(trim, "s", N_S, -N_X + 3.0, -26.0)
    scroll_shelves(trim, "s", N_S, 2.0, N_X - 3.0)
    for x in (-24.0, 6.0, 38.0):
        post(trim, "n", N_N, x, 0.0, N_TOP - 4.0)
    m = room.mesh("ceiling")
    m.floor(N_TOP, -N_X, N_X, N_N, N_S, "coffers", tile=11.0, step=14.0, under=True)
    for x in (-24.0, 0.0, 24.0):
        m.box(x - 1.6, x + 1.6, N_TOP - 5.0, N_TOP, N_N, N_S, "timber", faces="ewb", step=14.0)
    # the tablet on its tortoise, in the north
    m = room.mesh("tablet")
    tortoise(m, (-9.0, 0.0, -28.0))
    m.box(-18.0, 0.0, 4.6, 23.0, -30.2, -27.8, "dressed stone", tile=12.0, tint=(0.8, 0.86, 1.0))
    picture(m, "n", -27.7, -17.4, -0.6, 5.4, 22.2, "tablet")
    m.box(-19.4, 1.4, 23.0, 25.4, -31.0, -27.0, "dressed stone", tile=12.0)
    # the great scroll in the south: the pearl between two dragons, in a storm
    m = room.mesh("great scroll")
    picture(m, "s", N_S - 0.8, -22.0, -4.0, 8.0, 34.0, "scroll", step=6.0)
    for y in (7.4, 34.0):
        m.box(-23.4, -2.6, y, y + 1.4, N_S - 2.0, N_S - 0.6, "gilt", tile=8.0, step=12.0)
    # a table with the charts of the sky, in the south-east
    m = room.mesh("table of charts")
    m.box(14.0, 34.0, 6.0, 7.0, 17.0, 27.0, "red lacquer", tile=8.0, step=9.0)
    for x in (15.0, 33.0):
        for z in (18.0, 26.0):
            m.box(x - 0.7, x + 0.7, 0.0, 6.0, z - 0.7, z + 0.7, "timber", tile=8.0, faces="nsew")
    m.floor(7.1, 16.0, 26.0, 17.6, 26.4, "sky chart", step=9.0, whole=(0, 0, 1, 1))
    for x, z, turn in ((29.0, 19.6, 12.0), (30.4, 23.4, -20.0)):
        with m.placed((x, 7.9, z), yaw=turn):
            m.tube([(-3.0, 0.0, 0.0), (3.0, 0.0, 0.0)], [0.8, 0.8], 8, "white paper", tile=8.0)
    # the sphere of the sky: gilt rings that turn about each other, on a stand
    m = room.mesh("sphere's stand")
    m.lathe([(5.0, 0.0), (5.0, 1.4), (2.0, 2.4), (1.0, 5.0)], 8, "dressed stone", tile=8.0, smooth=False)
    m.tube([(0.0, 4.6, 0.0), (0.0, 6.0, 0.0)], [0.8, 0.5], 6, "gilt", tile=8.0)
    for n, (r, spin, tilt) in enumerate(((6.4, None, 0.0), (5.6, "2, 1", 0.0), (4.7, "3, 2", 34.0))):
        ring, at = room.mesh("sphere's still rings"), (0.0, 12.4, 0.0)
        if spin:
            ring = own(room, f"sphere, ring {n}", 5030 + n, kind="roll1", params=f"[-1, 0, 0, 0, 0, 1, 0, 0, {spin}]")
            ring.at, at = at, (0.0, 0.0, 0.0)
        for turns in ((0.0, 90.0) if n != 2 else (0.0,)):
            with ring.placed(at, yaw=turns, pitch=tilt):
                sides = 22
                for k in range(sides):
                    a, b = 2 * math.pi * k / sides, 2 * math.pi * (k + 1) / sides
                    for r0, r1, z0, z1 in ((r, r, 0.28, -0.28), (r - 0.4, r, 0.28, 0.28), (r, r - 0.4, -0.28, -0.28)):
                        ring.face([(r0 * math.cos(a), r0 * math.sin(a), z0), (r1 * math.cos(a), r1 * math.sin(a), z1),
                                   (r1 * math.cos(b), r1 * math.sin(b), z1), (r0 * math.cos(b), r0 * math.sin(b),
                                                                             z0)][::-1 if r0 == r1 else 1],
                                  [(k / 3, 0), (k / 3, 0.2), ((k + 1) / 3, 0.2), ((k + 1) / 3, 0)], "gilt")
    with m.placed((0.0, 10.8, 0.0)):
        m.lathe([(0.0, 0.0), (1.2, 0.5), (1.6, 1.6), (1.2, 2.7), (0.0, 3.2)], 8, "moonlit boards", tile=8.0,
                tint=(1.4, 1.5, 1.9))
    for x, z in ((-22.0, -16.0), (24.0, -16.0), (-22.0, 18.0), (24.0, 14.0)):
        hung_lantern(room, x, 38.0, z, N_TOP, watts=3100.0)
    room.panel("moon in the west windows", (-N_X + 2.0, 33.0, 0.0), (0.0, 0.0, 0.0), 8.0, 24.0, 2600.0, MOON)
    room.panel("moon in the east windows", (N_X - 2.0, 33.0, 0.0), (0.0, 0.0, 0.0), 8.0, 24.0, 2600.0, MOON)
    room.lamp("before the tablet", (-9.0, 22.0, -14.0), 900.0, (0.86, 0.90, 1.0), size=2.0)
    dim(room, "hall of scrolls", (0.0, 32.0, 0.0), 6200.0, (0.66, 0.72, 1.0))
    room.walk([(-N_X + 0.8, N_X - 0.8, N_N + 0.8, N_S - 1.4, 0.0)],
              [(-N_X, -N_X + 4.6, N_N, -13.4), (-N_X, -N_X + 4.6, 13.4, N_S), (N_X - 4.6, N_X, N_N, -13.4),
               (N_X - 4.6, N_X, 13.4, N_S), (-N_X, -25.4, N_N, N_N + 4.6), (-N_X, -25.4, N_S - 4.6, N_S),
               (1.4, N_X, N_S - 4.6, N_S), (-19.0, 1.0, -36.0, -13.8), (13.2, 34.8, 16.2, 27.8),
               (-6.8, 6.8, -6.8, 6.8)])
    room.touch(4000, -N_X - 5.0, -N_X + 2.8, 0.0, 20.0, -9.0, 9.0)
    room.touch(4600, N_X - 2.8, N_X + 5.0, 0.0, 20.0, -9.0, 9.0)
    room.touch(4601, P_DOOR - 9.0, P_DOOR + 9.0, 0.0, 20.0, N_N - 5.0, N_N + 2.8)
    room.touch(4602, -18.0, 0.0, 0.0, 22.0, -30.0, -12.0)
    room.touch(4603, 13.0, 35.0, 0.0, 10.0, 14.6, 28.0)
    room.touch(4604, -22.0, -4.0, 0.0, 30.0, N_S - 3.6, N_S + 3.0)
    room.start(-30.0, 0.0, 0.0, 90.0)
    room.camera("view from the landing's door", (-58.0, 25.0, 8.0), (8.0, 10.0, -4.0))


# --- 2E, the Silver Shrine -------------------------------------------------------------------------------------
O_W, O_E, O_HALF, O_TOP = -44.0, 46.0, 38.0, 44.0
O_EYE = (-22.0, 14.0, -20.0, 20.0)           # the opening in the roof: x and z


def drift(m, at, size, rng, tint=(1.0, 1.0, 1.0)):
    """A heap of snow."""
    with m.placed(at, yaw=rng.uniform(0.0, 90.0), scale=size):
        rings = [(1.0, 0.0), (0.86, 0.20), (0.56, 0.42), (0.24, 0.53), (0.0, 0.56)]
        m.lathe([(r * 1.5, y) for r, y in rings], 9, "snow", around=1.0, tile=4.0, tint=tint)


def snow_shrine(room):
    rng = random.Random(3635)
    m = room.mesh("floor")
    x0, x1, z0, z1 = O_EYE
    m.floor(0.0, O_W, O_E, -O_HALF, O_HALF, "boards", tile=24.0, holes=[O_EYE, (O_W, x0, -8.0, 8.0),
                                                                        (x1, O_E, -8.0, 8.0)],
            turn=True, tint=(0.72, 0.80, 1.0))
    for a, b in ((O_W, x0), (x1, O_E)):
        m.floor(0.0, a, b, -8.0, 8.0, "aisle stone", tile=18.0, tint=COOL)
    m.floor(0.05, *O_EYE, "snow", tile=36.0, step=6.0, holes=[(x0, x1, -5.0, 5.0)])
    m.floor(0.05, x0, x1, -5.0, 5.0, "aisle stone", tile=18.0, tint=(0.86, 0.95, 1.2))
    for a, b, c, d in ((x0 - 1.4, x1 + 1.4, z0 - 1.4, z0), (x0 - 1.4, x1 + 1.4, z1, z1 + 1.4)):
        m.box(a, b, 0.0, 0.7, c, d, "dressed stone", tile=12.0, faces="nst", tint=COOL)
    walls, trim = room.mesh("walls"), room.mesh("timbers")
    cold = (0.80, 0.88, 1.0)
    walls.wall("w", O_W, -O_HALF, O_HALF, 0.0, O_TOP, "plaster", tile=32.0, holes=[(-9.0, 9.0, 0.0, 20.0)], tint=cold)
    walls.wall("e", O_E, -O_HALF, O_HALF, 0.0, O_TOP, "plaster", tile=32.0, tint=cold)
    doorway(trim, "w", O_W, 0.0, 9.0, 0.0, 20.0, "silver leaf", frame="timber")
    bays(trim, "w", O_W, (-O_HALF + 1.3, -20.0, 20.0, O_HALF - 1.3), O_TOP - 3.0, doors=[(-11.4, 11.4)])
    for looking, at in (("n", -O_HALF), ("s", O_HALF)):
        walls.wall(looking, at, O_W, O_E, 0.0, O_TOP, "plaster", tile=32.0, tint=cold)
        bays(trim, looking, at, (O_W + 1.3, -22.0, 0.0, 22.0, O_E - 1.3), O_TOP - 3.0)
        for a, b in ((-40.0, -24.6), (-19.4, -2.6), (2.6, 19.4), (24.6, 42.0)):
            walls.wall(looking, at + (0.4 if looking == "n" else -0.4), a, b, 11.0, 32.0, "window",
                       whole=(0, 0, 1, 1), tint=(0.8, 0.9, 1.2))
    m = room.mesh("ceiling")
    m.floor(O_TOP, O_W, O_E, -O_HALF, O_HALF, "boards", tile=24.0, step=14.0, under=True, holes=[O_EYE],
            tint=(0.50, 0.56, 0.74))
    for looking, at, a, b in (("n", z1, x0, x1), ("s", z0, x0, x1)):
        m.wall(looking, at, a, b, O_TOP - 3.4, O_TOP + 4.0, "timber", step=14.0)
    for looking, at, a, b in (("w", x1, z0, z1), ("e", x0, z0, z1)):
        m.wall(looking, at, a, b, O_TOP - 3.4, O_TOP + 4.0, "timber", step=14.0)
    ice = room.mesh("icicles")
    for k in range(34):                     # along the edge of the opening
        t = (k + 0.5) / 34 * 2 * (x1 - x0 + z1 - z0)
        x, z = ((x0 + t, z0) if t < x1 - x0 else (x1, z0 + t - (x1 - x0)) if t < x1 - x0 + z1 - z0 else
                (x1 - (t - (x1 - x0) - (z1 - z0)), z1) if t < 2 * (x1 - x0) + z1 - z0 else
                (x0, z1 - (t - 2 * (x1 - x0) - (z1 - z0))))
        long = rng.uniform(1.2, 4.6)
        with ice.placed((x, O_TOP - 3.4 - long, z)):
            ice.lathe([(0.0, 0.0), (0.42, long)], 4, "pale ice", smooth=False)
    # pillars at the opening's corners toward the seat; at the others the camera would be in them
    m = room.mesh("columns")
    for x in (x1 + 3.0,):
        for z in (z0 - 3.0, z1 + 3.0):
            with m.placed((x, 0.0, z)):
                m.lathe([(3.4, 0.0), (3.4, 1.2), (2.1, 2.6)], 8, "dressed stone", tile=8.0, smooth=False, tint=COOL)
                m.lathe([(2.0, 2.6), (2.0, 14.0), (2.0, 26.0), (2.0, O_TOP - 3.0)], 8, "dressed stone", around=1.0,
                        tile=14.0, tint=(1.0, 1.15, 1.45))
                m.lathe([(2.6, O_TOP - 3.0), (2.6, O_TOP)], 8, "gilt", around=2.0, tile=8.0, tint=(0.6, 0.7, 1.0))
    # snow, where it came in: heaps at the walls, and on it a small bare tree
    m = room.mesh("drifts")
    for x, z, size in ((-16.0, -17.0, 3.4), (-6.0, -18.4, 2.6), (8.0, -16.8, 3.8), (-19.0, 16.6, 3.0),
                       (4.0, 18.2, 2.8), (10.6, 15.6, 3.6), (O_E - 6.0, -30.0, 4.4), (O_E - 5.0, 31.0, 5.0),
                       (O_W + 5.0, -31.0, 4.4), (O_W + 6.0, 31.0, 3.8)):
        drift(m, (x, -0.1, z), size, rng)
    trees = room.mesh("bare trees")
    for x, z, high in ((10.0, -17.0, 16.0), (-18.0, 17.0, 14.0)):
        with trees.placed((x, 0.0, z)):
            trunk = [(0.0, 0.0, 0.0), (0.7, high * 0.3, 0.4), (-0.5, high * 0.6, -0.3), (0.4, high, 0.3)]
            trees.tube(trunk, [1.2, 0.95, 0.65, 0.0], 6, "bark", around=2.0, tile=8.0, tint=(0.9, 0.95, 1.1))
            for k in range(9):
                a, up = 2.4 * k, high * (0.34 + 0.065 * k)
                long = high * (0.36 - 0.026 * k)
                foot = (0.0, up, 0.0)
                mid = (long * 0.55 * math.sin(a), up + long * 0.34, long * 0.55 * math.cos(a))
                tip = (long * math.sin(a + 0.25), up + long * 0.86, long * math.cos(a + 0.25))
                trees.tube([foot, mid, tip], [0.50, 0.30, 0.0], 4, "bark", tile=8.0, tint=(0.9, 0.95, 1.1))
                trees.tube([add(foot, (0.0, 0.42, 0.0)), add(mid, (0.0, 0.34, 0.0))], [0.34, 0.22], 4, "snow",
                           tile=8.0)
    # the Snow Heron's seat in the east: her three screens, ice before them, the altar
    m = room.mesh("seat")
    for k, (half, y, near) in enumerate(((20.0, 1.4, 24.0), (16.0, 2.8, 27.0))):
        m.box(near, O_E, y - 1.4, y, -half, half, "dressed stone", tile=12.0, faces="wnst", tint=COOL)
    m.floor(2.85, 28.0, O_E, -15.0, 15.0, "snow", tile=30.0, step=8.0)
    for n, (z, yaw) in enumerate(((-12.6, -18.0), (0.0, 0.0), (12.6, 18.0))):
        with m.placed((O_E - 3.0 - abs(n - 1) * 1.9, 2.8, z), yaw=-90.0 + yaw):
            part = ((0.0, 0.0, 0.33, 1.0), (0.0, 0.0, 1.0, 1.0), (0.67, 0.0, 1.0, 1.0))[n]
            stuff = "heron" if n == 1 else "silver leaf"
            m.sheet((-6.2, 0.6, 0.0), (1, 0, 0), UP, [0.0, 6.2, 12.4], [0.0, 8.0, 16.0, 25.0], stuff, whole=part)
            for x in (-6.6, 6.2):
                m.box(x, x + 0.5, 0.0, 26.2, -0.5, 0.5, "timber", tile=8.0, faces="nsew", step=9.0)
            m.box(-6.6, 6.7, 25.4, 26.4, -0.5, 0.5, "timber", tile=8.0, step=9.0)
    m.box(30.4, 35.2, 8.4, 9.4, -6.4, 6.4, "silver leaf", faces="nsewtb", whole=(0.1, 0.6, 0.9, 0.9), grain=False)
    for z in (-5.6, 5.6):
        m.box(31.0, 34.6, 2.8, 8.4, z - 0.6, z + 0.6, "timber", tile=8.0, faces="nsew")
    scale_on_its_stand(room, (32.6, 9.4, 0.0), -90.0, False)
    chest(room, LID_SHUT, LID_OPEN, (34.0, 0.0, 28.4), yaw=215.0, scale=1.05)
    charms(room, (34.0, 0.0, 28.4), yaw=215.0)
    # the snow that falls through the roof, and the moon with it
    for n, (key, speed, turn) in enumerate(((5020, -5, 0.0), (5021, -7, 60.0), (5022, -4, 120.0))):
        m = own(room, f"falling snow {n + 1}", key, kind="walluv", params=f"[-1, 0, 0, 0, 0, 1, 0, 0, 1, {speed}]")
        m.air = True
        for back in (0.0, 180.0):
            with m.placed((-4.0, 0.0, 0.0), yaw=turn + back):
                m.sheet((-17.0, 0.5, 2.0 * n), (1, 0, 0), UP, [0.0, 34.0], [0.0, O_TOP + 2.0], "snowflakes",
                        whole=(0, 0, 1.5, 2.0), tint=(0.8, 0.8, 0.8))
    beams = room.mesh("moonbeam")
    beams.air = True
    for k in range(4):
        with beams.placed((-4.0, 0.0, 0.0), yaw=90.0 * k + 45.0):
            beams.face([(-15.0, 0.4, 12.0), (15.0, 0.4, 12.0), (13.0, O_TOP, 9.0), (-13.0, O_TOP, 9.0)],
                       [(0, 0), (1, 0), (1, 1), (0, 1)], "moonbeam", (0.5, 0.5, 0.5))
    m = room.mesh("night over the roof")
    m.shadow, m.says = False, {"detail": 0.0}
    m.floor(O_TOP + 40.0, -70.0, 60.0, -60.0, 60.0, "night", step=200.0, under=True, tint=(0.016, 0.035, 0.13))
    room.panel("the moon through the roof", (-4.0, O_TOP + 3.0, 0.0), (-4.0, 0.0, 0.0), 30.0, 34.0, 30000.0, MOON)
    solid = stands(room, [(20.0, -24.0), (20.0, 24.0), (-34.0, -20.0), (-34.0, 20.0)], watts=900.0,
                   tint=(0.72, 0.84, 1.0))
    room.lamp("before the screens", (30.0, 20.0, 0.0), 1500.0, (0.66, 0.80, 1.0), size=3.0)
    dim(room, "snow shrine", (0.0, 32.0, 0.0), 6600.0, (0.50, 0.62, 1.0))
    room.walk(without([(O_W + 1.0, O_E - 1.0, -O_HALF + 1.2, O_HALF - 1.2, 0.0)], 24.0, O_E, -20.0, 20.0),
              [*solid, (23.4, O_E, -20.6, 20.6), (28.0, 40.0, 22.6, 34.4),
               *((x - 3.6, x + 3.6, z - 3.6, z + 3.6) for x in (x1 + 3.0,) for z in (z0 - 3.0, z1 + 3.0)),
               (6.0, 14.0, -20.6, -13.4), (-22.0, -14.6, 13.4, 20.0), (O_E - 13.0, O_E, -O_HALF, -23.6),
               (O_W, O_W + 10.4, -O_HALF, -26.0), (O_W, O_W + 10.4, 26.0, O_HALF)])
    room.touch(4000, O_W - 5.0, O_W + 2.8, 0.0, 20.0, -9.0, 9.0)
    room.touch(4600, 21.6, 34.0, 0.0, 14.0, -8.0, 8.0)
    room.touch(4601, 26.4, 38.0, 0.0, 10.0, 21.0, 33.0)
    room.start(-30.0, 0.0, 0.0, 90.0)
    room.camera("view from the door", (-56.0, 24.0, 6.0), (24.0, 12.0, 0.0))


# --- 2F, the Collapsed Hall ----------------------------------------------------------------------------------
P_X, P_N, P_S, P_TOP = 44.0, -40.0, 36.0, 46.0
HOLE, HOLE_R = (15.0, -14.0), 10.0            # the hole in the floor: its middle, how far it reaches
P_SOUTH, P_WEST = 18.0, -6.0                  # the doors to the Hall of Scrolls and to the stair


def torn(k, count, r, rough, seed):
    """A point of a ragged ring, for a hole."""
    rng = random.Random(seed + k % count)
    a = 2 * math.pi * (k % count) / count
    q = r * (1.0 + rng.uniform(-rough, rough))
    return q * math.sin(a), q * math.cos(a)


def holed(m, y, x0, x1, z0, z1, middle, r, seed, material, up=True, tile=24.0, tint=WHITE, turn=False):
    """A level floor from x0 to x1 and z0 to z1 with a ragged hole in it."""
    cx, cz = middle
    count = 16
    square = r * 1.75
    m.floor(y, x0, x1, z0, z1, material, tile=tile, under=not up, tint=tint, turn=turn,
            holes=[(cx - square, cx + square, cz - square, cz + square)])
    for k in range(count):
        points = []
        for q in (k, k + 1):
            x, z = torn(q, count, r, 0.16, seed)
            a = 2 * math.pi * q / count
            s, c = math.sin(a), math.cos(a)
            f = square / max(abs(s), abs(c))
            points.append(((cx + x, y, cz + z), (cx + s * f, y, cz + c * f)))
        (near0, far0), (near1, far1) = points
        face = [far0, far1, near1, near0]
        uvs = [((p[2] if turn else p[0]) / tile, (p[0] if turn else -p[2]) / tile) for p in face]
        m.face(face if up else face[::-1], uvs if up else uvs[::-1], material, tint)
        # the broken edge
        depth = -2.6 if up else 3.0
        low0, low1 = add(near0, (0.0, depth, 0.0)), add(near1, (0.0, depth, 0.0))
        edge = [near0, near1, low1, low0]
        m.face(edge if up else edge[::-1], [(0, 0), (0.4, 0), (0.4, 0.2), (0, 0.2)], "timber", (0.7, 0.62, 0.55))


def beam_between(m, a, b, thick=1.6, material="timber"):
    """A squared timber from one point to another."""
    m.tube([a, b], [thick * 1.2, thick * 1.2], 4, material, around=1.0, tile=16.0, outward=lambda _: (0.7, 0.3, 0.6))
    m.tube([b, add(b, mul(tuple(q - p for p, q in zip(a, b)), 0.004))], [thick * 1.2, 0.0], 4, material, tile=16.0)
    m.tube([add(a, mul(tuple(p - q for p, q in zip(a, b)), 0.004)), a], [0.0, thick * 1.2], 4, material, tile=16.0)


def collapsed_hall(room):
    rng = random.Random(3636)
    worn = (0.72, 0.74, 0.86)
    m = room.mesh("floor")
    holed(m, 0.0, -P_X, P_X, P_N, P_S, HOLE, HOLE_R, 11, "boards", tint=worn, turn=True)
    below = room.mesh("the garden far below")
    below.shadow, below.says = False, {"detail": 0.0}
    below.floor(-70.0, -20.0, 50.0, -48.0, 20.0, "pool", tile=40.0, step=40.0, tint=(0.70, 0.95, 1.40))
    glints = room.mesh("glints far below")
    glints.air, glints.says = True, {"detail": 0.0}
    for x, z, size, much in ((HOLE[0] - 3.0, HOLE[1] - 5.0, 15.0, 0.75), (HOLE[0] + 9.0, HOLE[1] + 7.0, 8.0, 0.45),
                             (HOLE[0] - 12.0, HOLE[1] + 9.0, 7.0, 0.40)):
        pool(glints, x, -69.8, z, size, (0.55 * much, 0.78 * much, 1.0 * much))
    for looking, at, a, b in (("n", -48.0, -20.0, 50.0), ("s", 20.0, -20.0, 50.0), ("w", -20.0, -48.0, 20.0),
                              ("e", 50.0, -48.0, 20.0)):
        below.wall(looking, at, a, b, -70.0, -2.6, "cave rock", tile=50.0, step=50.0, tint=(0.05, 0.07, 0.13))
    walls, trim = room.mesh("walls"), room.mesh("timbers")
    walls.wall("s", P_S, -P_X, P_X, 0.0, P_TOP, "plaster", tile=32.0, tint=worn,
               holes=[(P_SOUTH - 9.0, P_SOUTH + 9.0, 0.0, 20.0)])
    walls.wall("n", P_N, -P_X, P_X, 0.0, P_TOP, "plaster", tile=32.0, tint=worn)
    walls.wall("w", -P_X, P_N, P_S, 0.0, P_TOP, "plaster", tile=32.0, tint=worn,
               holes=[(P_WEST - 11.0, P_WEST + 11.0, 0.0, 24.0)])
    walls.wall("e", P_X, P_N, P_S, 0.0, P_TOP, "plaster", tile=32.0, tint=worn, holes=[(-8.0, 12.0, 6.0, 30.0)])
    doorway(trim, "s", P_S, P_SOUTH, 9.0, 0.0, 20.0, "silver leaf", frame="timber")
    seal_door(room, "w", -P_X, P_WEST)
    bays(trim, "s", P_S, (-P_X + 1.3, -24.0, -2.0, P_X - 1.3), P_TOP - 3.0, doors=[(P_SOUTH - 11.4, P_SOUTH + 11.4)])
    bays(trim, "n", P_N, (-P_X + 1.3, -22.0, 0.0, 22.0, P_X - 1.3), P_TOP - 3.0)
    bays(trim, "w", -P_X, (P_N + 1.3, 12.0, P_S - 1.3), P_TOP - 3.0, doors=[(P_WEST - 15.6, P_WEST + 15.6)])
    bays(trim, "e", P_X, (P_N + 1.3, -10.0, 14.0, P_S - 1.3), P_TOP - 3.0)
    for a, b in ((-41.0, -26.0), (-20.0, -4.0)):            # what is left of the painted panels
        walls.wall("s", P_S - 0.4, a, b, 11.0, 31.0, "silver leaf", whole=(0, 0, 1, 1), tint=(0.6, 0.62, 0.7))
        walls.wall("n", P_N + 0.4, a, b, 11.0, 31.0, "window", whole=(0, 0, 1, 1), tint=(0.5, 0.55, 0.7))
    m = room.mesh("ceiling")
    holed(m, P_TOP, -P_X, P_X, P_N, P_S, (HOLE[0] + 1.0, HOLE[1] + 2.0), 17.0, 23, "boards", up=False, tint=(
        0.42, 0.42, 0.52))
    for x in (-24.0, -8.0, 36.0):
        m.box(x - 1.6, x + 1.6, P_TOP - 4.4, P_TOP, P_N, P_S, "timber", faces="ewb", step=14.0)
    night = room.mesh("night over the roof")
    night.shadow, night.says = False, {"detail": 0.0}
    night.floor(P_TOP + 60.0, -80.0, 110.0, -100.0, 80.0, "night", step=300.0, under=True, tint=(0.018, 0.04, 0.15))
    night.wall("e", P_X + 50.0, -90.0, 90.0, -40.0, 90.0, "night", step=300.0, tint=(0.030, 0.066, 0.20))
    m = room.mesh("window's bars")
    for z in (-3.0, 2.0, 7.0):              # what is left of the lattice
        long = {-3.0: 24.0, 2.0: 15.0, 7.0: 6.0}[z]
        m.box(P_X - 0.2, P_X + 0.7, 6.0, 6.0 + long, z - 0.45, z + 0.45, "timber", tile=8.0, faces="nsewt")
    for y, far in ((12.0, 7.0), (18.0, 2.4), (24.0, -2.6)):
        m.box(P_X, P_X + 0.6, y - 0.4, y + 0.4, -8.0, far, "timber", tile=8.0, faces="nsewtb", step=99.0)
    stars = room.mesh("stars")
    stars.air, stars.says = True, {"detail": 0.0}
    for _ in range(26):
        y, z, size = rng.uniform(4.0, 64.0), rng.uniform(-44.0, 48.0), rng.uniform(0.25, 0.8)
        stars.sheet((P_X + 49.0, y, z - size), (0, 0, 1), UP, [0.0, 2 * size], [0.0, 2 * size], "star",
                    whole=(0, 0, 1, 1))
    m = room.mesh("moon")
    m.air, m.says = True, {"detail": 0.0}
    with m.placed((HOLE[0] + 10.0, P_TOP + 56.0, HOLE[1] - 14.0), pitch=90.0):
        m.roundel(13.0, 24, "moon")
        with m.placed((0.0, 0.0, -0.8)):
            m.roundel(40.0, 18, "glow", (0.20, 0.32, 0.62))
    # the beams that came down, and what came with them
    m = room.mesh("fallen beams")
    beam_between(m, (-40.0, 30.0, 34.0), (-12.0, 1.4, 16.0), 1.9)
    beam_between(m, (-42.0, 20.0, 10.0), (-15.0, 1.2, 31.0), 1.7)
    beam_between(m, (31.0, P_TOP - 1.0, -36.0), (35.0, 1.0, -11.0), 1.8)
    beam_between(m, (-14.0, 1.5, -36.0), (4.0, 1.5, -31.0), 1.5)
    beam_between(m, (-4.0, P_TOP, -24.0), (3.0, 24.0, -20.0), 1.5)
    rubble = room.mesh("rubble")
    for x, z, size in ((-37.0, 29.0, 4.6), (-33.0, 32.0, 3.2), (-14.0, 33.0, 2.6), (-41.0, 14.0, 3.0),
                       (39.0, -8.0, 3.2), (37.0, -34.0, 4.4), (29.0, -36.5, 3.4), (-16.0, -37.0, 3.2),
                       (8.0, -36.4, 2.6), (41.0, 27.0, 2.6)):
        boulder(rubble, (x, 0.0, z), size, rng, (0.52, 0.55, 0.66))
    for _ in range(26):                     # tiles off the roof
        x, z = rng.uniform(-38.0, 40.0), rng.uniform(-37.0, 33.0)
        if math.hypot(x - HOLE[0], z - HOLE[1]) < 14.0 or (abs(x - P_SOUTH) < 9.0 and z > 20.0):
            continue
        with rubble.placed((x, 0.25, z), yaw=rng.uniform(0, 360), roll=rng.uniform(-9, 9)):
            rubble.box(-1.3, 1.3, -0.25, 0.3, -0.9, 0.9, "roof tiles", tile=6.0, faces="nsewt")
    # the silver dragon that stood here: its foot, a broken coil, and its head on the floor
    m = room.mesh("broken dragon")
    with m.placed((32.0, 0.0, 10.0)):
        m.lathe([(5.0, 0.0), (5.0, 1.6), (3.4, 3.0), (2.6, 3.2), (2.6, 8.6)], 9, "dressed stone", tile=8.0,
                smooth=False, tint=COOL)
        m.lathe([(2.6, 8.6), (1.2, 9.6), (0.0, 8.8)], 9, "stone", tile=8.0, smooth=False)
        path = [(3.6 * math.sin(a), 2.6 + 1.5 * a, 3.6 * math.cos(a)) for a in (0.62 * k for k in range(8))]
        m.tube(path, [0.0, 0.7, 1.0, 1.15, 1.2, 1.2, 1.2, 1.1], 7, "silver scales", around=2.0, tile=3.4)
    with m.placed((24.6, 1.7, 15.0), yaw=-62.0, roll=24.0, scale=1.9):
        dragon_head(m, "silver scales", "silver")
    with m.placed((36.0, 0.0, 20.0)):
        m.tube([(-3.0, 0.6, -2.0), (0.0, 1.0, 0.6), (3.0, 0.8, 1.0), (5.0, 0.6, -1.4)], [1.1, 1.2, 1.1, 0.9], 7,
               "silver scales", around=2.0, tile=3.4)
    # where the rain stands, and moss at its edge
    m = room.mesh("puddles")
    m.air = True
    for x, z, r in ((-10.0, 2.0, 6.0), (-24.0, -20.0, 4.6), (6.0, 14.0, 3.6)):
        spots = [torn(k, 12, r, 0.20, int(100 + x)) for k in range(12)]
        for k in range(12):
            (ax, az), (bx, bz) = spots[k], spots[(k + 1) % 12]
            m.face([(x, 0.12, z), (x + ax, 0.12, z + az), (x + bx, 0.12, z + bz)],
                   None, "night", [(0.012, 0.022, 0.050), (0.030, 0.050, 0.100), (0.030, 0.050, 0.100)])
        pool(m, x + 0.2 * r, 0.0, z - 0.3 * r, 0.42 * r, (0.10, 0.14, 0.21))
    green = room.mesh("weeds")
    for x, z in ((-20.0, 8.0), (2.6, -25.0), (27.0, -27.0), (27.6, -2.0), (-39.0, -34.0), (40.0, 33.0), (2.0, -4.0)):
        tuft(green, (x, 1.4, z), 3.6, rng, "blades", (0.24, 0.38, 0.22))
    chest(room, LID_SHUT, LID_OPEN, (-27.0, 0.0, 25.0), yaw=125.0, scale=1.05)
    beams = room.mesh("moonbeam")
    beams.air = True
    for k in range(8):
        a, b = 2 * math.pi * k / 8, 2 * math.pi * (k + 1) / 8
        beams.face([(HOLE[0] - 6.0 + 15.0 * math.sin(a), 0.4, HOLE[1] + 8.0 + 15.0 * math.cos(a)),
                    (HOLE[0] - 6.0 + 15.0 * math.sin(b), 0.4, HOLE[1] + 8.0 + 15.0 * math.cos(b)),
                    (HOLE[0] + 14.0 * math.sin(b), P_TOP, HOLE[1] + 14.0 * math.cos(b)),
                    (HOLE[0] + 14.0 * math.sin(a), P_TOP, HOLE[1] + 14.0 * math.cos(a))],
                   [(0, 0), (1, 0), (1, 1), (0, 1)], "moonbeam", (0.65, 0.65, 0.65))
    room.panel("the moon through the roof", (HOLE[0] + 4.0, P_TOP + 8.0, HOLE[1] - 4.0), (0.0, 0.0, 4.0), 26.0, 26.0,
               38000.0, MOON)
    room.panel("moon in the broken window", (P_X + 8.0, 28.0, 2.0), (0.0, 0.0, 4.0), 18.0, 22.0, 7000.0, MOON)
    room.lamp("from below", (HOLE[0], -8.0, HOLE[1]), 2200.0, (0.42, 0.68, 1.0), size=4.0)
    solid = stands(room, [(-31.0, -24.0), (38.0, 30.0)], watts=1700.0)
    room.lamp("by the chest", (-21.0, 11.0, 18.0), 500.0, (0.80, 0.86, 1.0), size=2.0)
    dim(room, "ruin", (0.0, 32.0, 0.0), 6200.0, (0.52, 0.60, 0.96))
    r = HOLE_R * 0.95
    room.walk(without(without([(-P_X + 1.0, P_X - 1.0, P_N + 1.2, P_S - 0.8, 0.0)], -P_X, -31.6, 10.0, P_S), 26.0,
                      P_X,
                      P_N, -32.2),
              [*solid, (HOLE[0] - r, HOLE[0] + r, HOLE[1] - r * 0.5, HOLE[1] + r * 0.5),
               (HOLE[0] - r * 0.5, HOLE[0] + r * 0.5, HOLE[1] - r, HOLE[1] + r),
               (HOLE[0] - r * 0.78, HOLE[0] + r * 0.78, HOLE[1] - r * 0.78, HOLE[1] + r * 0.78),
               (-P_X, -21.6, 19.4, P_S), (-P_X, -31.0, 9.4, 20.0), (-19.0, -9.0, 14.0, P_S),
               (32.0, 42.0, -13.0, -4.6),
               (25.4, P_X, P_N, -31.6), (-18.0, 10.4, P_N, -29.4), (26.6, 37.4, 4.6, 15.4), (19.8, 29.0, 10.8, 17.4),
               (32.0, 42.0, 16.6, 22.6)])
    room.touch(4000, P_SOUTH - 9.0, P_SOUTH + 9.0, 0.0, 20.0, P_S - 2.8, P_S + 5.0)
    room.touch(4600, -P_X - 5.0, -P_X + 2.8, 0.0, 24.0, P_WEST - 10.0, P_WEST + 10.0)
    room.touch(4601, HOLE[0] - 11.6, HOLE[0] + 11.6, -4.0, 6.0, HOLE[1] - 11.6, HOLE[1] + 11.6)
    room.touch(4602, -31.0, -19.6, 0.0, 10.0, 17.6, 29.0)
    room.touch(4603, -15.0, -5.0, 0.0, 4.0, -3.0, 7.0)
    room.touch(4604, 18.0, 37.0, 0.0, 10.0, 2.8, 17.0)
    room.start(16.0, 0.0, 25.0, 180.0)
    room.camera("view from the door", (24.0, 26.0, 52.0), (-4.0, 6.0, -10.0))


# --- 2G, the Stair Hall ----------------------------------------------------------------------------------------
Q_X, Q_N, Q_S, Q_TOP = 54.0, -34.0, 36.0, 62.0
Q_EDGE, Q_LAND, Q_FOOT, Q_IN = -20.0, 13.5, 42.0, 14.0     # the stairs: their edge, height, foot and landing
Q_DOOR = 16.0


def twin_stair_hall(room):
    m = room.mesh("floor")
    m.floor(0.0, -Q_X, Q_X, Q_EDGE, Q_S, "flagstones", tile=32.0, holes=[(-Q_X, Q_X, Q_DOOR - 9.0, Q_DOOR + 9.0)])
    m.floor(0.0, -Q_X, Q_X, Q_DOOR - 9.0, Q_DOOR + 9.0, "aisle stone", tile=18.0)
    for side in (-1, 1):
        a, b = sorted((Q_X * side, Q_FOOT * side))
        m.floor(0.0, a, b, Q_N, Q_EDGE, "flagstones", tile=32.0)
    # a stair from either side up to one landing
    m = room.mesh("stairs")
    steps = 9
    deep, rise = (Q_FOOT - Q_IN) / steps, Q_LAND / steps
    for side in (-1, 1):
        for k in range(steps):
            near, far = (Q_FOOT - deep * k) * side, (Q_FOOT - deep * (k + 1)) * side
            x0, x1 = sorted((near, far))
            y = rise * (k + 1)
            m.wall("e" if side < 0 else "w", near, Q_N, Q_EDGE, y - rise, y, "dressed stone", tile=12.0)
            m.floor(y, x0, x1, Q_N, Q_EDGE, "dressed stone", tile=12.0)
            m.floor(y + 0.05, x0, x1, Q_N + 3.0, Q_EDGE - 3.0, "red lacquer", tile=12.0)
            m.box(x0, x1, 0.0, y + 1.0, Q_EDGE - 0.2, Q_EDGE + 1.2, "dressed stone", tile=12.0, faces="nst")
        path = [((Q_FOOT + 1.0) * side, 5.8, Q_EDGE + 0.5), (Q_IN * side, Q_LAND + 4.2, Q_EDGE + 0.5)]
        m.tube(path, [0.8, 0.8], 6, "red lacquer", tile=8.0)
        for k in range(5):
            t = (k + 0.5) / 5
            x, y = (Q_FOOT + (Q_IN - Q_FOOT) * t) * side, Q_LAND * t
            m.box(x - 0.5, x + 0.5, y, 5.8 + (Q_LAND - 1.6) * t, Q_EDGE, Q_EDGE + 1.0, "red lacquer", tile=8.0,
                  faces="nsew")
        m.box((Q_FOOT + 1.4) * side - 1.8, (Q_FOOT + 1.4) * side + 1.8, 0.0, 7.6, Q_EDGE - 1.2, Q_EDGE + 2.4,
              "dressed stone", tile=12.0)
        with m.placed(((Q_FOOT + 1.4) * side, 7.6, Q_EDGE + 0.6)):
            lantern_of_stone(room, m, 0.8)
        room.lamp(f"stair foot {side}", ((Q_FOOT - 1.0) * side, 16.0, Q_EDGE + 4.0), 1500.0, WARM, size=1.2)
    m = room.mesh("landing")
    m.floor(Q_LAND, -Q_IN, Q_IN, Q_N, Q_EDGE, "boards", tile=24.0)
    m.wall("n", Q_EDGE + 1.0, -Q_IN, Q_IN, 0.0, Q_LAND + 0.4, "dressed stone", tile=12.0)
    m.floor(Q_LAND + 0.4, -Q_IN, Q_IN, Q_EDGE, Q_EDGE + 1.0, "dressed stone", tile=12.0)
    balustrade(m, "n", Q_EDGE + 0.5, -Q_IN, Q_IN, y=Q_LAND + 0.4, step=7.0, high_=4.4, knobs=False)
    for low, high, name in ((-13.8, -0.2, "gold leaf"), (0.2, 13.8, "silver leaf")):     # the two dragons, carved
        picture(m, "n", Q_EDGE + 1.4, low, high, 1.2, 12.6, name, whole=(0.06, 0.24, 0.94, 0.86))
    for a, b, y0, y1 in ((-14.0, 14.0, 0.0, 1.2), (-14.0, 14.0, 12.6, 13.6)):
        m.box(a, b, y0, y1, Q_EDGE + 1.0, Q_EDGE + 1.9, "gilt", tile=8.0, step=9.0)

    walls, trim = room.mesh("walls"), room.mesh("timbers")
    way_up = (-10.0, 10.0, Q_LAND, Q_LAND + 22.0)
    walls.wall("n", Q_N, -Q_X, Q_X, 0.0, Q_TOP, "plaster", tile=32.0, holes=[way_up])
    for looking, x in (("w", -Q_X), ("e", Q_X)):
        walls.wall(looking, x, Q_N, Q_S, 0.0, Q_TOP, "plaster", tile=32.0,
                   holes=[(Q_DOOR - 11.0, Q_DOOR + 11.0, 0.0, 24.0)])
        seal_door(room, looking, x, Q_DOOR)
        for z in (Q_N + 1.3, -10.0, Q_S - 1.3):
            post(trim, looking, x, z, 0.0, Q_TOP - 4.0, half=1.6, deep=1.8, material="red lacquer")
        walls.wall(looking, x + (0.4 if looking == "w" else -0.4), Q_N + 3.0, Q_S - 3.0, 43.0, 53.0, "shoji",
                   whole=(0, 0, 6, 1))
        rail(trim, looking, x, Q_N, Q_S, 40.4, 42.6, 3.0, "timber")
        rail(trim, looking, x, Q_N, Q_S, 53.2, 54.8, 1.8, "timber")
        hanging(trim, looking, x, -21.0, 6.4, 16.0, 38.0, "banner")
    for x in (-Q_X + 1.3, -32.0, -13.6, 13.6, 32.0, Q_X - 1.3):
        post(trim, "n", Q_N, x, 0.0, Q_TOP - 4.0, half=1.6, deep=1.8, material="red lacquer")
    for a, b in ((-52.0, -33.8), (-30.2, -15.4), (15.4, 30.2), (33.8, 52.0)):
        picture(walls, "n", Q_N + 0.4, a, b, 20.0, 38.0, "window", whole=(0, 0, 1, 1))
        walls.wall("n", Q_N + 0.4, a, b, 43.0, 53.0, "shoji", whole=(0, 0, 2, 1))
    rail(trim, "n", Q_N, -Q_X, Q_X, 40.4, 42.6, 3.0, "timber")
    rail(trim, "n", Q_N, -Q_X, Q_X, 53.2, 54.8, 1.8, "timber")
    m = room.mesh("ceiling")
    m.floor(Q_TOP, -Q_X, Q_X, Q_N, Q_S, "coffers", tile=11.0, step=14.0, under=True)
    for z in (Q_S, 14.0, -10.0):
        m.box(-Q_X, Q_X, Q_TOP - 6.0, Q_TOP - 1.0, z - 1.6, z + 1.6, "timber", faces="nsb", step=14.0)
    # the way up to the Storm Sanctum, a flash caught in it
    m = room.mesh("way up")
    back = opening(m, "n", Q_N, *way_up, 14.0, "plaster", tile=32.0)
    for k in range(7):
        z, y = Q_N - 1.0 - 2.0 * k, Q_LAND + 1.7 * (k + 1)
        m.wall("n", z, -10.0, 10.0, y - 1.7, y, "boards", tile=12.0)
        m.floor(y, -10.0, 10.0, z - 2.0, z, "boards", tile=12.0)
    m.wall("n", back + 0.2, -10.0, 10.0, Q_LAND + 11.0, Q_LAND + 22.0, "night", tint=(0.20, 0.30, 0.68))
    for side in (-1, 1):
        m.box(*sorted((10.0 * side, 12.4 * side)), Q_LAND, Q_LAND + 23.0, Q_N, Q_N + 2.4, "red lacquer", tile=8.0,
              faces="ews", step=9.0)
    m.box(-15.4, 15.4, Q_LAND + 23.0, Q_LAND + 25.2, Q_N, Q_N + 3.2, "red lacquer", tile=8.0, step=9.0)
    m.box(-16.8, 16.8, Q_LAND + 25.2, Q_LAND + 26.4, Q_N, Q_N + 3.8, "gilt", tile=8.0, step=9.0)
    # the open side: the shaft again, from the north
    m = room.mesh("rail")
    for low, high in ((-Q_X, -30.6), (-25.4, 25.4), (30.6, Q_X)):
        balustrade(m, "s", Q_S - 0.6, low, high)
    m = room.mesh("columns")
    for x, name, turn in ((-28.0, "gold", 1), (28.0, "silver", -1)):
        column(m, x, Q_S - 3.0)
        m.box(x - 1.4, x + 1.4, 38.6, Q_TOP - 5.0, Q_S - 4.4, Q_S - 1.6, "timber", tile=8.0, faces="nsew")
        with room.mesh(f"{name} dragon").placed((x, 0.0, Q_S - 3.0), yaw=180.0) as d:
            dragon(d, turn, name)
    room.mesh("floor").box(-Q_X, Q_X, -2.6, 0.0, Q_S, Q_S + 1.6, "timber", tile=16.0, faces="nst")
    shaft(room, Q_S, 1, half=66.0, gap=Q_X, top=Q_TOP)
    # the pale lantern, and chimes that the thunder rings
    m = room.mesh("pale lantern")
    with m.placed((-14.0, 0.0, 30.6)):
        lantern_of_stone(room, m, 1.15, lit=False)
    glow = room.mesh("pale flame")
    glow.air = True
    for turn in (0.0, 90.0, 180.0, 270.0):
        with glow.placed((-14.0, 9.2, 30.6), yaw=turn):
            glow.sheet((-1.5, 0.0, 0.0), (1, 0, 0), UP, [0.0, 3.0], [0.0, 4.6], "blue flame", whole=(0, 0, 1, 1),
                       tint=(0.20, 0.55, 2.4))
            shine(glow, (0.0, 2.0, 2.6), 5.2, (0.10, 0.26, 0.66))
    room.lamp("pale flame", (-14.0, 13.0, 26.0), 1400.0, (0.36, 0.58, 1.0), size=1.2)
    chimes(room.mesh("chimes"), (14.0, 0.0, 30.4), yaw=180.0)
    for x, z in ((-30.0, 8.0), (30.0, 8.0), (0.0, 20.0)):
        hung_lantern(room, x, 48.0, z, Q_TOP, watts=5200.0, scale=1.3)
    hung_lantern(room, -44.0, 39.0, -26.0, Q_TOP, watts=2600.0)
    hung_lantern(room, 44.0, 39.0, -26.0, Q_TOP, watts=2600.0)
    room.panel("light from above", (0.0, Q_LAND + 18.0, Q_N - 8.0), (0.0, Q_LAND, 10.0), 16.0, 9.0, 5200.0,
               (0.50, 0.64, 1.0))
    dim(room, "stair hall", (0.0, 40.0, 14.0), 9000.0, (0.66, 0.68, 0.95))
    dim(room, "the landing up there", (0.0, 44.0, -24.0), 4200.0, (0.62, 0.68, 1.0))
    room.walk([(-Q_IN, Q_IN, Q_N + 1.0, Q_EDGE, Q_LAND),
               (-Q_FOOT, -Q_IN, Q_N + 1.0, Q_EDGE, (0.0, Q_LAND), "x"),
               (Q_IN, Q_FOOT, Q_N + 1.0, Q_EDGE, (Q_LAND, 0.0), "x"),
               (-Q_X + 1.0, -Q_FOOT, Q_N + 1.0, Q_EDGE, 0.0), (Q_FOOT, Q_X - 1.0, Q_N + 1.0, Q_EDGE, 0.0),
               (-Q_X + 1.0, -Q_FOOT, Q_EDGE, Q_EDGE + 1.6, 0.0), (Q_FOOT, Q_X - 1.0, Q_EDGE, Q_EDGE + 1.6, 0.0),
               (-Q_X + 1.0, Q_X - 1.0, Q_EDGE + 1.6, Q_S - 1.4, 0.0)],
              [(-Q_FOOT, Q_FOOT, Q_EDGE - 0.6, Q_EDGE),
               *((x - 1.9, x + 1.9, Q_EDGE - 1.2, Q_EDGE + 2.6) for x in (-Q_FOOT - 1.4, Q_FOOT + 1.4)),
               *((x - 4.6, x + 4.6, Q_S - 8.0, Q_S) for x in (-28.0, 28.0)),
               (-17.6, -10.4, 27.0, 34.2), (4.6, 23.4, 28.0, 32.8)])
    room.touch(4000, -Q_X - 5.0, -Q_X + 2.8, 0.0, 24.0, Q_DOOR - 10.0, Q_DOOR + 10.0)
    room.touch(4600, Q_X - 2.8, Q_X + 5.0, 0.0, 24.0, Q_DOOR - 10.0, Q_DOOR + 10.0)
    room.touch(4601, -10.0, 10.0, Q_LAND, Q_LAND + 20.0, Q_N - 5.0, Q_N + 2.8)
    room.touch(4602, 5.0, 23.0, 0.0, 14.0, 26.0, 33.0)
    room.touch(4603, -13.0, 13.0, 0.0, 12.0, Q_EDGE - 1.0, Q_EDGE + 3.4)
    room.touch(4604, -19.4, -8.6, 0.0, 14.0, 25.2, 34.0)
    room.start(-40.0, 0.0, Q_DOOR, 90.0)
    room.camera("view from the gold wing", (-70.0, 26.0, 26.0), (10.0, 12.0, -14.0))


ROOMS = {"j": landing, "k": gallery, "l": bell_garden, "m": drum_tower, "n": hall_of_scrolls, "o": snow_shrine,
         "p": collapsed_hall, "q": twin_stair_hall}


def main(letter, pictures, out):
    room = Room(pictures, KINDS)
    ROOMS[letter](room)
    room.save(out)
    print(f"wrote {out}: {sum(len(m.points) for m in room.meshes.values())} points, "
          f"{sum(len(m.faces) for m in room.meshes.values())} faces in {len(room.meshes)} objects")


if __name__ == "__main__":
    main(*(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]))
