"""The deck of the ghost ship the Long Night (docs/crewless-ship.md, "The finale"), as a Blender scene:

    blender -b --python deck.py -- room|stage PICTURES OUT.blend

`room` is room 363a, which the party walks; `stage` is the battle stage s201. Both are drawn by the same
code and differ by the numbers in LAYOUTS and by what a fight's camera needs (docs/modding/stages.md).
PICTURES is where deck_textures.py put its pictures. build_deck.py runs it all.

She lies bow to the south (+z) and stern to the north: the captain's cabin is aft, with six iron hooks over
its door and windows. The party comes aboard over a plank at the bow. Night, fog all round and under her.
All coordinates here are the game's: x east, y up, z south.
"""

import math
import os
import random
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "twin_dragon_pagoda"))
from kit import UP, WHITE, Room, add, cut, cuts, mul, unit, sub, cross  # noqa: E402

# zc: the cabin's face. zs: the rail at the bow. taper: where her sides start to close in, and half her
# width at the bow. hatch: its middle's z. stump: the broken mast's place and height. sky: the dome's radius.
LAYOUTS = {
    "room": dict(zc=-155.0, zs=175.0, taper=60.0, bow=64.0, hatch=18.0, coaming=2.6, stump=(-40.0, 88.0, 19.0),
                 sky=345.0),
    "stage": dict(zc=-105.0, zs=150.0, taper=42.0, bow=64.0, hatch=2.0, coaming=0.5, stump=(-42.0, 97.0, 8.5),
                  sky=520.0),
}
HALF = 88.0                     # half her width, to the rail
EDGE = 85.0                     # half the floor's
# The six hooks from west to east, and the lantern that belongs on each, as it shows on the screen.
HOOKS = (-42.5, -25.5, -8.5, 8.5, 25.5, 42.5)
COLOURS = (("red", (1.00, 0.24, 0.16)), ("green", (0.30, 0.90, 0.30)), ("blue", (0.18, 0.52, 1.00)),
           ("purple", (0.70, 0.32, 1.00)), ("yellow", (1.00, 0.80, 0.16)), ("silver", (0.86, 0.92, 0.98)))
LANTERN_Y, LANTERN_OUT = 28.6, 4.6          # a lantern's middle: its height, and how far before the cabin
LANTERN_KEY, SHINE_KEY, FOG_KEY = 5001, 5011, 5021
DOOR_HALF, DOOR_HIGH = 10.0, 21.0
WINDOW = (20.0, 36.0, 7.5, 20.0)            # |x| from and to, y from and to
POOP = 52.0                                 # the height of the deck over the cabin
MIZZEN_BACK = 26.0                          # how far behind the cabin's face her last mast stands
SEA = -44.0                                 # the fog under her
# How far before the cabin the floor ends, to walk on and for the camera: the camera that trails the player
# stops in front of the lanterns, which reach 7.6 out, and not among them.
NEAR_CABIN, CAMERA_STOP = 13.0, 8.0


def shown(r, g, b):
    """A colour as it is on the screen, as Blender counts it."""
    return tuple(c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4 for c in (r, g, b))


def blend(a, b, t):
    return tuple(x + (y - x) * t for x, y in zip(a, b))


KINDS = {
    "planks": ("planks", None), "boards": ("boards", None), "beam": ("beam", None), "hull": ("hull", None),
    "brass": ("brass", None), "iron": ("iron", None), "rope": ("rope", None), "barrel": ("barrel", None),
    "lid": ("lid", None), "sail": ("sail", None, "cut"), "shrouds": ("shrouds", None, "cut"),
    "door": ("door", None), "window": ("window", 1.0), "name": ("name", None), "tar": ((0.006, 0.008, 0.009), None),
    "hold": ("white", 1.0), "night": ("mottle", 1.0), "fog below": ("fogsea", 1.0), "glass": ("white", 1.0),
    "fog": ("drift", 1.0, "additive"), "halo": ("halo", 1.0, "additive"), "moon": ("moon", 1.0, "additive"),
}


class Deck:
    def __init__(self, room, what):
        self.room = room
        self.stage = what == "stage"
        self.__dict__.update(LAYOUTS[what])
        self.rng = random.Random(363)

    def half(self, z):
        """Half her width at z, to the rail."""
        return HALF - (HALF - self.bow) * max(0.0, z - self.taper) / (self.zs - self.taper)

    def sides(self, inner=HALF):
        """Her outline's two sides as kit.cut takes them, `inner` wide amidships."""
        k = (HALF - self.bow) / (self.zs - self.taper)
        far = inner + k * self.taper
        return [(1.0, 0.0, inner), (-1.0, 0.0, inner), (1.0, k, far), (-1.0, k, far)]

    def outline(self):
        """The rail's line from the cabin's west corner round the bow to its east one, part by part."""
        points = [(-HALF, self.zc), (-HALF, self.taper), (-self.bow, self.zs), (self.bow, self.zs),
                  (HALF, self.taper), (HALF, self.zc)]
        return list(zip(points, points[1:]))

    # --- the meshes, and in the stage the pieces they are of ------------------------------------------

    def mesh(self, name, piece=None, **says):
        m = self.room.mesh(name)
        if self.stage and piece:
            side = piece.split()[0]
            m.says = {"piece": piece, "side": side, "plane": -self.zc if side == "north" else self.zs, **says}
        return m

    def aft(self, name):
        """A part of the cabin or of what stands behind it: in the stage it steps aside for the camera."""
        return self.mesh(name, "north")

    def thing(self, name, key, kind="wall", params=None, at=None):
        """In the room, an object of its own that the script shows and hides by its key, or that moves."""
        m = self.room.mesh(name)
        m.says = {"kind": kind, "key": key, **({"params": params} if params else {})}
        m.shadow, m.at = False, at
        return m


# --- the deck ---------------------------------------------------------------------------------------------


def swell(x, z):
    """A slow unevenness, -1 to 1, for where the wood is wet or worn."""
    return (math.sin(x * 0.061 + 1.7 * math.sin(z * 0.023)) + math.sin(z * 0.047 + 2.1 * math.sin(x * 0.031) + 2.0)
            + math.sin((x + z) * 0.11 + 4.0) * 0.6) / 2.6


def flat(m, corners, uv, material, tint, sides):
    """A level face seen from above, cut to her sides. `corners` are (x, z), `uv` and `tint` follow them."""
    for side in sides:
        corners = cut(corners, side)
        if not corners:
            return
    y = tint[1]
    m.face([(x, y, z) for x, z in corners], [uv(x, z) for x, z in corners], material,
           [tint[0](x, z) for x, z in corners])


def planking(deck):
    """Her deck, plank by plank along her: each takes one of the picture's four, from a place of its own."""
    m = deck.mesh("deck")
    rng = random.Random(11)
    sides = deck.sides()
    width = 4.0
    for k in range(int(2 * HALF / width)):
        x0 = -HALF + width * k
        x1 = x0 + width
        z = deck.zc - rng.uniform(0.0, 20.0)
        while z < deck.zs:
            long = rng.uniform(24.0, 52.0)
            a, b = max(z, deck.zc), min(z + long, deck.zs)
            z += long
            if b - a < 0.3:
                continue
            column, start, tone = rng.randrange(4), rng.random(), rng.uniform(0.86, 1.10)

            def uv(x, q, column=column, start=start, x0=x0):
                return (column + (x - x0) / width) / 4.0, q / 22.0 + start

            def tint(x, q, tone=tone):
                wet = max(0.0, swell(x, q) - 0.05)
                worn = 0.10 * swell(q * 0.7 + 31.0, x * 1.3)
                t = min(1.25, tone * (1.0 + worn) * (1.0 - 0.34 * wet))
                return (t * (1.0 - 0.10 * wet), t, t * (1.0 + 0.10 * wet))

            for p, q in zip(cuts(a, b, 11.0), cuts(a, b, 11.0)[1:]):
                flat(m, [(x0, q), (x1, q), (x1, p), (x0, p)], uv, "planks", (tint, 0.0), sides)
            if a > deck.zc:                                             # the joint where two planks meet
                flat(m, [(x0, a + 0.22), (x1, a + 0.22), (x1, a - 0.18), (x0, a - 0.18)],
                     lambda x, q: (0.0, 0.0), "tar", (lambda x, q: WHITE, 0.06), sides)


def rail_span(m, a, b, broken):
    """The rail from one post to the next."""
    dx, dz = b[0] - a[0], b[1] - a[1]
    long = math.hypot(dx, dz)
    yaw = math.degrees(math.atan2(-dz, dx))
    with m.placed((a[0], 0.0, a[1]), yaw=yaw):          # x runs along the rail, +z is inboard or outboard
        if broken == 2:                                 # only a stump of the upper rail hangs there
            m.tube([(0.0, 7.4, 0.0), (long * 0.30, 6.6, 0.0), (long * 0.48, 2.6, 0.4)], [0.55, 0.5, 0.3], 4, "beam",
                   tile=8.0)
            return
        for y, thick, deep in ((7.0, 1.2, 1.1), (4.3, 0.7, 0.45)):
            if broken and y > 6.0:
                continue
            m.box(0.0, long, y, y + thick, -deep, deep, "beam", tile=12.0, faces="nstbew", step=14.0)
        for f in (0.33, 0.66):
            x = long * f
            m.box(x - 0.45, x + 0.45, 2.8, 4.3 if broken else 7.0, -0.45, 0.45, "beam", tile=8.0, faces="nsew",
                  step=9.0)


def rails(deck):
    """The low bulwark round her with the open rail on it. Some spans are gone."""
    m = deck.mesh("rail")
    rng = deck.rng
    gone = {(0, 9): 1, (0, 10): 2, (4, 3): 2, (4, 4): 1, (0, 3): 1}
    for part, (a, b) in enumerate(deck.outline()):
        ends = [(a, b)]
        if part == 2:                                   # the gap where the plank lies
            ends = [(a, (-7.6, deck.zs)), ((7.6, deck.zs), b)]
        for p, q in ends:
            long = math.dist(p, q)
            n = max(1, round(long / 14.0))
            spots = [(p[0] + (q[0] - p[0]) * k / n, p[1] + (q[1] - p[1]) * k / n) for k in range(n + 1)]
            yaw = math.degrees(math.atan2(-(q[1] - p[1]), q[0] - p[0]))
            with m.placed((p[0], 0.0, p[1]), yaw=yaw):
                m.box(0.0, long, 0.0, 2.8, -1.4, 1.4, "boards", tile=18.0, faces="nsew", step=14.0, grain=False,
                      tint=(0.82, 0.86, 0.88))
                m.box(-0.4, long + 0.4, 2.8, 3.4, -1.9, 1.9, "beam", tile=12.0, faces="nsewt", step=14.0,
                      tint=(1.15, 1.18, 1.15))
            for k, spot in enumerate(spots):
                lean = rng.uniform(-3.0, 3.0)
                high = 9.0 if gone.get((part, k)) != 2 else rng.uniform(5.0, 7.0)
                with m.placed((spot[0], 0.0, spot[1]), yaw=yaw, roll=lean):
                    m.box(-1.0, 1.0, 3.0, high, -1.0, 1.0, "beam", tile=8.0, faces="nsewt", step=9.0)
                    if high > 8.0:
                        m.lathe([(1.45, high), (1.1, high + 0.5), (0.0, high + 0.9)], 4, "brass", tile=4.0,
                                smooth=False, turn=45.0)
            for k, (s, t) in enumerate(zip(spots, spots[1:])):
                rail_span(m, s, t, gone.get((part, k), 0))


def hull(deck):
    """Her side from the rail down into the fog."""
    m = deck.mesh("hull")
    profile = ((0.0, 3.0, 1.00), (1.4, 0.0, 1.00), (4.5, -9.0, 0.92), (3.0, -22.0, 0.80), (-6.0, -36.0, 0.95),
               (-22.0, -50.0, 1.20))
    for a, b in deck.outline():
        long = math.dist(a, b)
        n = max(1, int(long / 24.0))
        for k in range(n):
            ends = [(a[0] + (b[0] - a[0]) * f, a[1] + (b[1] - a[1]) * f) for f in (k / n, (k + 1) / n)]
            for (o0, y0, t0), (o1, y1, t1) in zip(profile, profile[1:]):
                points = []
                for (x, z), y, o in ((ends[0], y1, o1), (ends[1], y1, o1), (ends[1], y0, o0), (ends[0], y0, o0)):
                    # corners push out both ways, so that the sides meet
                    px = x + math.copysign(1.4 + o, x) * (1.0 if abs(x) > 1.0 else 0.0)
                    pz = z + (o + 1.4 if abs(z - deck.zs) < 0.1 else 0.0)
                    points.append((px, y, pz))
                fade = [min(1.0, max(0.0, -p[1] / 46.0)) for p in points]
                m.face(points[::-1], [((p[0] + p[2]) / 40.0, p[1] / 32.0) for p in points][::-1], "hull",
                       [blend((t0, t0, t0), (0.85, 1.05, 1.15), f) for f in fade][::-1])


def hatch(deck):
    """The cargo hatch: a coaming, a grating of crossed bars, and a little ghost light far down."""
    zc, high = deck.hatch, deck.coaming
    wx, wz = 22.0, 26.0
    m = deck.mesh("hatch")
    for x0, x1, z0, z1 in ((-wx, wx, -wz, -wz + 3.0), (-wx, wx, wz - 3.0, wz), (-wx, -wx + 3.0, -wz + 3.0, wz - 3.0),
                           (wx - 3.0, wx, -wz + 3.0, wz - 3.0)):
        m.box(x0, x1, 0.0, high, zc + z0, zc + z1, "beam", tile=12.0, faces="nsewt", step=11.0, tint=(1.1, 1.14, 1.1))
    for x in (-wx + 1.5, wx - 1.5):                     # iron at its corners
        for z in (-wz + 1.5, wz - 1.5):
            m.box(x - 1.8, x + 1.8, high, high + 0.25, zc + z - 1.8, zc + z + 1.8, "iron", tile=6.0, faces="nsewt")
    top = max(0.45, high - 0.3)
    for k in range(1, 8):
        x = -wx + 3.0 + (2 * wx - 6.0) * k / 8
        m.box(x - 0.7, x + 0.7, top - 0.35, top, zc - wz + 3.0, zc + wz - 3.0, "beam", tile=10.0, faces="ewt",
              step=16.0, tint=(0.95, 0.98, 0.95))
    for k in range(1, 9):
        z = zc - wz + 3.0 + (2 * wz - 6.0) * k / 9
        m.box(-wx + 3.0, wx - 3.0, top - 0.55, top - 0.1, z - 0.6, z + 0.6, "beam", tile=10.0, faces="nst",
              step=16.0, tint=(0.80, 0.84, 0.82))
    m = deck.mesh("hold")
    m.says = {**m.says, "detail": 0.0}
    xs, zs = cuts(-wx + 3.0, wx - 3.0, 8.0), cuts(zc - wz + 3.0, zc + wz - 3.0, 8.0)
    for x0, x1 in zip(xs, xs[1:]):
        for z0, z1 in zip(zs, zs[1:]):
            corners = [(x0, z1), (x1, z1), (x1, z0), (x0, z0)]
            tints = []
            for x, z in corners:
                near = max(0.0, 1.0 - math.hypot(x / 16.0, (z - zc - 5.0) / 20.0))
                tints.append(shown(*blend((0.03, 0.07, 0.08), (0.09, 0.37, 0.32), near)))
            m.face([(x, 0.12, z) for x, z in corners], None, "hold", tints)
    return [(-wx - 0.5, wx + 0.5, zc - wz - 0.5, zc + wz + 0.5)]


def barrel(m, at, yaw=0.0, lying=False):
    place = (at[0], 3.9 if lying else 0.0, at[1])
    with m.placed(place, yaw=yaw, roll=90.0 if lying else 0.0):
        base = -4.3 if lying else 0.0
        profile = [(3.0, base), (3.6, base + 2.0), (3.9, base + 4.3), (3.6, base + 6.6), (3.0, base + 8.6)]
        m.lathe(profile, 12, "barrel", around=1.0, whole=True)
        with m.placed((0.0, base + 8.3, 0.0), pitch=-90.0):
            m.roundel(2.95, 12, "lid")
        if lying:
            with m.placed((0.0, base + 0.3, 0.0), pitch=90.0):
                m.roundel(2.95, 12, "lid")


def coil(m, at, r, turns=3):
    """A rope laid down in rings, its end run out."""
    for k in range(turns):
        q = r - 1.05 * k
        path = [(at[0] + q * math.cos(a), 0.5 + 0.16 * k, at[1] + q * math.sin(a))
                for a in (2 * math.pi * i / 14 for i in range(15))]
        m.tube(path, [0.55] * 15, 5, "rope", tile=4.0, outward=lambda i: UP)
    path = [(at[0] + r, 0.5, at[1]), (at[0] + r + 0.6, 0.45, at[1] + r * 0.9),
            (at[0] + r - 2.0, 0.45, at[1] + r * 1.8), (at[0] + r + 0.5, 0.45, at[1] + r * 2.6)]
    m.tube(path, [0.55, 0.55, 0.55, 0.45], 5, "rope", tile=4.0, outward=lambda i: UP)


def cannon(m, at, way):
    """An old gun on its carriage, looking out over the side; way is 1 to the east, -1 to the west."""
    with m.placed((at[0], 0.0, at[1]), yaw=90.0 * way):     # +z runs out
        for x in (-2.6, 2.6):
            m.box(x - 0.6, x + 0.6, 1.0, 3.8, -5.0, 3.0, "beam", tile=8.0, step=9.0)
            for z in (-3.6, 1.6):
                with m.placed((x * 1.35, 1.5, z), roll=90.0):
                    m.lathe([(0.0, -0.5), (1.5, -0.5), (1.5, 0.5), (0.0, 0.5)], 10, "beam", tile=6.0, smooth=False,
                            tint=(0.7, 0.72, 0.7))
        with m.placed((0.0, 4.4, -1.0), pitch=90.0):        # +y runs out
            m.lathe([(0.0, -5.6), (0.8, -5.2), (0.5, -4.6), (1.9, -4.0), (1.7, 0.0), (1.35, 6.4), (1.75, 6.8),
                     (1.75, 7.6), (0.9, 7.7), (0.0, 6.8)], 10, "iron", around=2.0, tile=10.0, tint=(1.25, 1.3, 1.35))


def mast_stump(deck):
    """What is left of her main mast, broken off, and its yard lying where it fell."""
    x, z, high = deck.stump
    m = deck.mesh("mast stump")
    rng = random.Random(7)
    with m.placed((x, 0.0, z)):
        m.lathe([(7.6, 0.0), (7.6, 0.9), (6.0, 1.4)], 14, "beam", around=3.0, tile=12.0, tint=(0.85, 0.9, 0.9))
        tops = [high * rng.uniform(0.62, 0.86) for _ in range(14)]
        for k in range(14):
            a, b = 2 * math.pi * k / 14, 2 * math.pi * (k + 1) / 14
            ya, yb = tops[k], tops[(k + 1) % 14]
            pa, pb = (5.3 * math.sin(a), 5.3 * math.cos(a)), (5.3 * math.sin(b), 5.3 * math.cos(b))
            m.face([(5.8 * math.sin(a), 0.6, 5.8 * math.cos(a)), (5.8 * math.sin(b), 0.6, 5.8 * math.cos(b)),
                    (pb[0], yb, pb[1]), (pa[0], ya, pa[1])],
                   [(k * 3 / 14, 0.0), ((k + 1) * 3 / 14, 0.0), ((k + 1) * 3 / 14, yb / 16), (k * 3 / 14, ya / 16)],
                   "beam", smooth=True)
            mid = (a + b) / 2
            tip = high * (1.0 if k in (3, 4) else rng.uniform(0.74, 0.96))
            point = (4.3 * math.sin(mid), tip, 4.3 * math.cos(mid))
            pale = (1.55, 1.45, 1.15)                       # the splintered wood is paler
            m.face([(pa[0], ya, pa[1]), (pb[0], yb, pb[1]), point], [(0.0, 0.0), (0.3, 0.0), (0.15, 0.5)], "beam",
                   pale)
            m.face([(pb[0], yb, pb[1]), (pa[0], ya, pa[1]), (0.0, high * 0.6, 0.0)],
                   [(0.0, 0.0), (0.3, 0.0), (0.15, 0.3)], "beam", (0.9, 0.85, 0.7))
        for y in (high * 0.18, high * 0.48):
            m.lathe([(5.9, y), (6.15, y + 0.3), (6.15, y + 1.5), (5.8, y + 1.8)], 14, "iron", around=4.0, tile=8.0)
    coil(m, (x + 11.0, z - 4.0), 4.2)
    # the yard, fallen toward the west rail, with what is left of its sail under it
    west = -deck.half(z + 20.0) + 6.0
    a, b = (x - 7.0, 2.6, z + 4.0), (west, 2.6, z + (28.0 if not deck.stage else 16.0))
    m.tube([a, b], [2.3, 1.7], 9, "beam", around=2.0, tile=14.0)
    for f in (0.25, 0.62):
        p = add(a, mul(sub(b, a), f))
        d = unit(sub(b, a))
        m.tube([sub(p, mul(d, 0.8)), add(p, mul(d, 0.8))], [2.45, 2.45], 9, "iron", tile=6.0)
    side = unit(cross(UP, sub(b, a)))
    rows = 4
    for i in range(rows):
        for j in range(5):
            corners = []
            for u, v in ((i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)):
                along = add(a, mul(sub(b, a), 0.08 + 0.84 * v / 5))
                off = 11.0 * u / rows
                p = add(along, mul(side, off))
                lift = 0.45 + 2.4 * math.exp(-off / 2.5) + 0.7 * max(0.0, math.sin(2.3 * u + 1.9 * v))
                corners.append(((p[0], lift, p[2]), (v / 5, 1.0 - u / rows)))
            m.face([p for p, _ in corners], [uv for _, uv in corners], "sail", (0.9, 0.92, 0.9))
    boxes = []
    for k in range(5):
        p = add(a, mul(sub(b, a), (k + 0.5) / 5))
        boxes.append((p[0] - 5.0, p[0] + 5.0, p[2] - 4.0, p[2] + 5.0))
    return [(x - 7.6, x + 7.6, z - 7.6, z + 7.6), *boxes]


def goods(deck):
    """Barrels, coils, guns and small gear: along the rails, out of the way of the middle."""
    m = deck.mesh("goods")
    zc, solid = deck.zc, []
    for x, z, yaw in ((77.0, zc + 16.0, 0.0), (69.5, zc + 12.0, 40.0), (78.0, zc + 24.5, 15.0),
                      (-78.0, zc + 70.0, 0.0), (-78.5, zc + 78.5, 70.0), (58.0, deck.zs - 58.0, 10.0)):
        barrel(m, (x, z), yaw)
        solid.append((x - 4.2, x + 4.2, z - 4.2, z + 4.2))
    barrel(m, (-71.0, zc + 92.0), 24.0, lying=True)
    solid.append((-76.0, -66.0, zc + 87.0, zc + 97.0))
    guns = [(79.0, zc + 62.0, 1), (-79.0, zc + 36.0, -1), (79.0, zc + 118.0 if deck.stage else zc + 150.0, 1),
            (-79.0, zc + 150.0, -1)]
    for x, z, way in guns:
        cannon(m, (x, z), way)
        solid.append((min(x, x - way * 7.0) - 3.0, max(x, x - way * 7.0) + 3.0, z - 5.0, z + 5.0))
    for at, r in (((-66.0, zc + 18.0), 6.0), ((62.0, zc + 80.0), 4.6), ((-58.0, deck.hatch + 24.0), 5.2),
                  ((34.0, deck.zs - 34.0), 5.0), ((-22.0, deck.zs - 16.0), 3.8)):
        coil(m, at, r)
    for k, z in enumerate(cuts(zc + 30.0, deck.taper, 42.0)):       # cleats by the rail
        for side in (-1, 1):
            with m.placed((side * 83.0, 0.0, z + 6.0)):
                m.box(-0.5, 0.5, 0.0, 1.4, -1.4, 1.4, "iron", tile=5.0, faces="nsewt")
                m.tube([(0.0, 1.6, -3.0), (0.0, 1.9, 0.0), (0.0, 1.6, 3.0)], [0.35, 0.6, 0.35], 5, "iron", tile=5.0)
    return solid


def puddles(deck):
    """The wet shines a little where the moon lies on it."""
    m = deck.mesh("wet shine")
    m.air = True
    m.says = {"detail": 0.0}
    rng = random.Random(29)
    for _ in range(26):
        x, z = rng.uniform(-70.0, 70.0), rng.uniform(deck.zc + 14.0, deck.zs - 14.0)
        if abs(x) > deck.half(z) - 14.0 or (abs(x) < 34.0 and abs(z - deck.hatch) < 38.0):
            continue
        w, long = rng.uniform(3.0, 8.0), rng.uniform(7.0, 20.0)
        tint = mul(shown(0.08, 0.14, 0.18), rng.uniform(0.6, 1.2))
        with m.placed((x, 0.2, z), yaw=rng.uniform(-9.0, 9.0)):
            m.face([(-w, 0.0, long), (w, 0.0, long), (w, 0.0, -long), (-w, 0.0, -long)],
                   [(0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0)], "halo", tint)


# --- the cabin --------------------------------------------------------------------------------------------


def cabin(deck):
    """Her captain's cabin: the wall across the stern with its door and two windows, the deck over it."""
    z = deck.zc
    m = deck.aft("cabin")
    x0, x1, y0, y1 = WINDOW
    holes = [(-DOOR_HALF, DOOR_HALF, 0.0, DOOR_HIGH), (-x1, -x0, y0, y1), (x0, x1, y0, y1)]
    m.wall("n", z, -HALF - 2.0, HALF + 2.0, 0.0, POOP - 4.0, "boards", step=12.0, holes=holes, tile=30.0)
    for side in (-1, 1):                                        # her sides go on past the cabin's face
        m.wall("w" if side < 0 else "e", side * (HALF + 2.0), z - 34.0, z, -20.0, POOP, "hull", step=17.0, tile=32.0)
    # the door, set back in its frame
    back = z - 2.6
    m.sheet((-DOOR_HALF, 0.0, back), (1, 0, 0), UP, [0.0, DOOR_HALF, 2 * DOOR_HALF], cuts(0.0, DOOR_HIGH, 8.0),
            "door", whole=(0, 0, 1, 1))
    for side in (-1, 1):
        x = side * DOOR_HALF
        m.face([(x, 0.0, z), (x, 0.0, back), (x, DOOR_HIGH, back), (x, DOOR_HIGH, z)][::side],
               [(0.0, 0.0), (0.2, 0.0), (0.2, 1.6), (0.0, 1.6)], "beam")
        a, b = sorted((x, x + side * 2.8))
        m.box(a, b, 0.0, DOOR_HIGH, z, z + 1.8, "beam", tile=14.0, faces="sewt", step=9.0, tint=(1.15, 1.2, 1.15))
        for up in (1.2, DOOR_HIGH - 2.6):
            m.box(a - 0.2, b + 0.2, up, up + 1.4, z + 1.8, z + 2.2, "brass", tile=8.0, faces="sewtb")
    m.box(-14.4, 14.4, DOOR_HIGH, DOOR_HIGH + 2.2, z, z + 2.8, "beam", tile=14.0, faces="sewtb", step=9.0,
          tint=(1.15, 1.2, 1.15))
    m.box(-15.4, 15.4, DOOR_HIGH + 2.2, DOOR_HIGH + 2.9, z, z + 3.4, "brass", tile=10.0, faces="sewtb", step=9.0)
    # two shallow steps before it
    for wide, deep, high in ((15.0, 5.0, 1.5), (18.0, 8.5, 0.75)):
        m.box(-wide, wide, 0.0, high, z, z + deep, "beam", tile=14.0, faces="sewt", step=9.0, tint=(1.2, 1.2, 1.15))
    # the windows
    for side in (-1, 1):
        a, b = sorted((side * x0, side * x1))
        m.sheet((a, y0, z - 1.6), (1, 0, 0), UP, [0.0, (b - a) / 2, b - a], [0.0, (y1 - y0) / 2, y1 - y0], "window",
                whole=(0, 0, 1, 1))
        for p, q, low, up in ((a - 1.6, a, y0, y1), (b, b + 1.6, y0, y1), (a - 2.4, b + 2.4, y1, y1 + 1.8),
                              (a - 2.4, b + 2.4, y0 - 1.8, y0)):
            m.box(p, q, low, up, z - 1.6, z + 1.5, "beam", tile=14.0, faces="sewtb", step=9.0, tint=(1.1, 1.15, 1.1))
        m.box((a + b) / 2 - 0.5, (a + b) / 2 + 0.5, y0, y1, z - 1.6, z - 0.7, "iron", faces="sew", step=9.0)
        for edge in (a - 6.2, b + 2.8):                         # its shutters, one of them hanging
            hung = -14.0 if (side > 0 and edge > 0 and edge > b) else 0.0
            with m.placed((edge + 1.7, y1, z + 0.9), roll=hung):
                m.box(-1.7, 1.7, y0 - y1, 0.0, -0.4, 0.4, "boards", tile=14.0, faces="sewtb", step=9.0,
                      tint=(0.75, 0.85, 0.82))
                for up in (-2.4, y0 - y1 + 1.6):
                    m.box(-1.8, 1.8, up, up + 0.8, 0.4, 0.6, "iron", tile=6.0, faces="sewtb")
    # posts up the wall
    for x in (-HALF - 0.5, -66.0, -53.0, 53.0, 66.0, HALF + 0.5):
        m.box(x - 1.8, x + 1.8, 0.0, POOP - 4.0, z, z + 2.0, "beam", tile=18.0, faces="sew", step=10.0)
        for up in (0.0, POOP - 7.0):
            m.box(x - 2.2, x + 2.2, up, up + 3.0, z, z + 2.4, "brass", tile=9.0, faces="sewtb", step=9.0)
    for side in (-1, 1):                                        # and a ledge along the wall on each side
        a, b = sorted((side * 53.0, side * (HALF + 0.5)))
        m.box(a, b, 22.0, 23.6, z, z + 1.6, "beam", tile=14.0, faces="sewtb", step=12.0)
    # the pale board the hooks are on
    m.box(-51.0, 51.0, 23.9, 39.4, z, z + 0.8, "boards", tile=30.0, faces="sewt", step=8.0, tint=(1.45, 1.42, 1.30))
    for up, thick in ((23.9, 0.7), (38.7, 1.1)):
        m.box(-51.6, 51.6, up, up + thick, z + 0.8, z + 1.5, "brass", tile=10.0, faces="sewtb", step=12.0)
    for x in (-51.0, 51.0):
        m.box(x - 1.0, x + 1.0, 23.9, 39.8, z + 0.8, z + 1.7, "brass", tile=10.0, faces="sewt", step=9.0)
    # her name
    m.sheet((-30.0, 40.6, z + 1.0), (1, 0, 0), UP, [0.0, 15.0, 30.0, 45.0, 60.0], [0.0, 7.5], "name",
            whole=(0, 0, 1, 1))
    for side in (-1, 1):
        with m.placed((side * 33.0, 44.3, z + 1.2)):
            m.roundel(3.2, 12, "brass")
            m.lathe([(1.2, -0.3), (0.0, 0.9)], 8, "brass", tile=4.0)
    # the cornice, and the rail of the deck above
    m.box(-HALF - 4.0, HALF + 4.0, POOP - 4.0, POOP, z - 2.0, z + 3.4, "beam", tile=18.0, faces="sewtb", step=14.0)
    m.box(-HALF - 4.4, HALF + 4.4, POOP - 1.1, POOP + 0.3, z + 3.0, z + 4.0, "brass", tile=10.0, faces="sewtb",
          step=14.0)
    for k in range(int(HALF / 2)):                              # the carved teeth under it
        x = -HALF + 2.0 + 4.0 * k
        m.box(x - 0.9, x + 0.9, POOP - 5.4, POOP - 4.0, z, z + 2.4, "brass", tile=8.0, faces="sewb", step=9.0)
    missing = {4, 5, 17}
    posts = cuts(-HALF, HALF, 8.0)
    for k, x in enumerate(posts):
        high = POOP + (3.0 if k in missing else 9.0)
        with m.placed((x, 0.0, z + 1.6)):
            m.lathe([(0.9, POOP), (0.6, POOP + 1.5), (1.15, POOP + 3.2), (0.55, high - 1.0), (0.9, high)], 6, "beam",
                    around=1.0, tile=8.0)
    for k, (a, b) in enumerate(zip(posts, posts[1:])):
        if k not in missing and k + 1 not in missing:
            m.box(a, b, POOP + 8.6, POOP + 10.0, z + 0.6, z + 2.6, "beam", tile=14.0, faces="nsewtb", step=14.0)
    for x in (-HALF - 2.0, HALF + 2.0):
        m.box(x - 2.0, x + 2.0, POOP, POOP + 13.0, z - 0.4, z + 3.6, "beam", tile=14.0, faces="nsewt", step=9.0)
        with m.placed((x, POOP + 13.0, z + 1.6)):
            m.lathe([(2.6, 0.0), (1.2, 1.2), (2.0, 2.8), (0.0, 4.6)], 8, "brass", tile=8.0)
    m.floor(POOP, -HALF - 2.0, HALF + 2.0, z - 34.0, z - 2.0, "planks", step=16.0, tile=22.0)


def hooks(deck):
    """Six iron hooks in a row, which show whether a lantern hangs on them or not."""
    m = deck.aft("hooks")
    z = deck.zc
    m.box(-49.0, 49.0, 36.6, 37.8, z + 1.0, z + 2.0, "iron", tile=8.0, faces="sewtb", step=12.0)
    for x in HOOKS:
        with m.placed((x, 37.2, z + 1.4)):
            m.roundel(2.2, 6, "iron", (0.9, 0.95, 1.0))
        with m.placed((x, 37.2, z + 2.1)):
            m.lathe([(0.9, -0.9), (0.6, 0.0), (0.0, 0.3)], 6, "brass", tile=4.0)
        # A J that curls sideways, so that its bend shows to whoever stands before the cabin.
        path = [(x - 1.7, 37.4, z + 1.6), (x - 1.7, 37.9, z + 3.6), (x - 1.7, 36.9, z + 4.8),
                (x - 1.5, 34.8, z + 4.8), (x - 0.7, 33.4, z + 4.7), (x + 0.6, 33.1, z + 4.6),
                (x + 1.8, 33.8, z + 4.6), (x + 2.2, 34.9, z + 4.6)]
        m.tube(path, [0.9, 0.9, 0.85, 0.82, 0.8, 0.78, 0.65, 0.3], 6, "iron", tile=6.0, tint=(0.75, 0.8, 0.9),
               outward=lambda i: (0, 0, 1))


def lantern(m, glass, at):
    """An iron ship's lantern about `at`, its glass burning."""
    hot = blend(glass, (1.0, 0.98, 0.92), 0.55)
    iron = (1.1, 1.15, 1.25)
    with m.placed(at):
        ring = [(1.25 * math.cos(a), 4.3 + 1.25 * math.sin(a), 0.0) for a in (2 * math.pi * k / 10
                                                                              for k in range(11))]
        m.tube(ring, [0.34] * 11, 4, "iron", tile=4.0, tint=iron, outward=lambda i: (0, 0, 1))
        m.lathe([(2.6, 1.6), (3.9, 1.6), (3.6, 2.1), (1.3, 3.1), (0.9, 3.7), (0.0, 3.8)], 8, "iron", around=3.0,
                tile=8.0, tint=iron, smooth=False, turn=22.5)
        for low, high, r0, r1, c0 in ((-4.0, -2.2, 2.4, 2.9, glass), (-2.2, 0.0, 2.9, 3.0, hot),
                                      (0.0, 1.6, 3.0, 2.5, glass)):
            m.lathe([(r0, low), (r1, high)], 8, "glass", tint=shown(*c0), smooth=False, turn=22.5)
        for k in range(4):
            a = math.radians(90.0 * k + 45.0)
            x, z = 3.05 * math.sin(a), 3.05 * math.cos(a)
            m.tube([(x * 0.86, -4.0, z * 0.86), (x, -1.0, z), (x * 0.86, 1.7, z * 0.86)], [0.3] * 3, 4, "iron",
                   tile=4.0, tint=iron)
        m.lathe([(0.0, -6.2), (1.0, -5.9), (2.0, -5.6), (3.4, -4.8), (3.4, -4.1), (2.3, -3.9)], 8, "iron",
                around=3.0, tile=8.0, tint=iron, smooth=False, turn=22.5)
        m.lathe([(0.0, -7.2), (0.6, -6.6), (0.3, -6.1)], 6, "brass", tile=4.0)


def disc(m, at, r, tint, material="halo", yaw=0.0):
    """A round glow that faces south, or turned."""
    with m.placed(at, yaw=yaw):
        m.roundel(r, 16, material, tint)


def lanterns(deck):
    """The six lanterns and their glows. In the room each and its glow are objects of their own, for the
    script to show; in the stage they all burn."""
    for k, (x, (name, colour)) in enumerate(zip(HOOKS, COLOURS)):
        centre = (x, LANTERN_Y, deck.zc + LANTERN_OUT)
        if deck.stage:
            m = deck.mesh("lanterns", "north lanterns", sky=1)
            glow = deck.mesh("lantern shine", "north shine", sky=1)
            at = centre
            glow.air = True
        else:
            m = deck.thing(f"lantern {k + 1} {name}", LANTERN_KEY + k, at=centre)
            glow = deck.thing(f"shine of lantern {k + 1}", SHINE_KEY + k, at=centre)
            glow.air = True
            at = (0.0, 0.0, 0.0)
        lantern(m, colour, at)
        tint = shown(*colour)
        disc(glow, add(at, (0.0, -1.0, -2.3)), 10.0, mul(tint, 0.66))
        disc(glow, add(at, (0.0, -3.0, -3.3)), 17.0, mul(tint, 0.17))
        disc(glow, add(at, (0.0, -1.2, 3.6)), 4.2, mul(tint, 0.20))


def sail(m, corners, billow, tint, rows=4, columns=6, uv=(0.0, 1.0)):
    """A sail between its top corners and its foot's: ((x, y, z) top west, top east, foot east, foot west)."""
    a, b, c, d = corners

    def at(i, j):
        s, t = i / columns, j / rows
        top = blend(a, b, s)
        foot = blend(d, c, s)
        p = blend(foot, top, t)
        return (p[0], p[1], p[2] + billow * math.sin(math.pi * s) * math.sin(math.pi * (0.25 + 0.75 * t) * 0.9))

    for i in range(columns):
        for j in range(rows):
            spots = ((i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1))
            m.face([at(p, q) for p, q in spots],
                   [(uv[0] + (uv[1] - uv[0]) * p / columns, q / rows) for p, q in spots], "sail", tint, smooth=True)


def rope(m, a, b, sag=0.0, r=0.45, parts=8):
    path = [add(add(mul(a, 1 - t), mul(b, t)), (0.0, -sag * 4 * t * (1 - t), 0.0))
            for t in (k / parts for k in range(parts + 1))]
    m.tube(path, [r] * len(path), 4, "rope", tile=4.0)


def mizzen(deck):
    """The mast behind the cabin, still standing, with its torn sails and what is left of its ropes."""
    m = deck.aft("mizzen")
    z = deck.zc - MIZZEN_BACK
    with m.placed((0.0, 0.0, z)):
        m.lathe([(4.6, POOP), (3.6, 120.0), (2.6, 158.0), (0.0, 168.0)], 10, "beam", around=2.0, tile=16.0)
        for y in (62.0, 96.0, 124.0):
            m.lathe([(4.6, y), (4.9, y + 0.4), (4.9, y + 2.0), (4.4, y + 2.4)], 10, "iron", around=3.0, tile=8.0)
    for y, wide, lean, r in ((97.0, 68.0, 3.0, 2.0), (138.0, 40.0, -5.0, 1.4)):
        m.tube([(-wide, y - lean, z + 3.0), (0.0, y, z + 4.0), (wide, y + lean, z + 3.0)], [r * 0.6, r, r * 0.6], 8,
               "beam", tile=14.0)
    pale = (0.95, 1.0, 0.98)
    sail(m, ((-62.0, 98.0, z + 4.0), (-7.0, 95.6, z + 4.0), (-10.0, 57.0, z + 6.0), (-56.0, 66.0, z + 6.0)), 7.0,
         pale)
    sail(m, ((10.0, 96.4, z + 4.0), (58.0, 98.6, z + 4.0), (50.0, 72.0, z + 6.0), (14.0, 60.0, z + 6.0)), 5.0,
         mul(pale, 0.86), uv=(1.0, 0.0))
    sail(m, ((-34.0, 141.0, z + 4.0), (30.0, 134.5, z + 4.0), (24.0, 108.0, z + 7.0), (-28.0, 112.0, z + 7.0)), 5.0,
         mul(pale, 0.80))
    rail = deck.zc + 1.0
    for side in (-1, 1):
        rope(m, (side * 68.0, 97.0 + side * 3.0, z + 3.0), (side * 84.0, POOP + 8.0, rail), sag=5.0)
        rope(m, (side * 68.0, 97.0 + side * 3.0, z + 3.0), (side * 1.0, 160.0, z), r=0.35)
        rope(m, (side * 40.0, 138.0 - side * 5.0, z + 3.0), (side * 62.0, 100.0, z + 3.0), sag=4.0, r=0.3)
        # the shrouds, from the rail of the deck over the cabin up to the mast
        m.face([(side * 82.0, POOP + 2.0, z + 12.0), (side * 46.0, POOP + 2.0, z + 12.0),
                (side * 3.0, 122.0, z + 1.0), (side * 12.0, 122.0, z + 1.0)][::-side],
               [(0.0, 0.0), (1.0, 0.0), (0.6, 1.0), (0.4, 1.0)][::-side], "shrouds")
    rope(m, (0.0, 158.0, z), (-58.0, POOP + 8.0, rail), sag=8.0, r=0.3)


def torn_rigging(deck):
    """Ropes that have come down, over the cabin's face and at the rails; none across the hooks."""
    m = deck.aft("torn ropes")
    z = deck.zc
    for a, b, sag in (((-HALF, POOP + 9.0, z + 3.0), (-58.0, 33.0, z + 3.2), 9.0),
                      ((-58.0, 33.0, z + 3.2), (-55.0, POOP + 2.0, z + 3.6), 1.0),
                      ((57.0, POOP + 2.0, z + 4.4), (HALF - 3.0, 29.0, z + 3.4), 12.0),
                      ((66.0, POOP + 8.0, z + 3.0), (84.0, POOP, z + 4.4), 8.0)):
        rope(m, a, b, sag=sag, r=0.6, parts=10)
    for x, low in ((-58.0, 12.0), (-78.0, 27.0), (61.0, 19.0), (78.0, 11.0)):
        path = [(x + 0.9 * math.sin(k * 1.3), POOP - (POOP - low) * k / 8, z + 4.6 - 0.8 * k / 8) for k in range(9)]
        m.tube(path, [0.55] * 8 + [0.95], 4, "rope", tile=4.0)
    # a tatter of sail caught on the cornice
    m.face([(-84.0, POOP - 2.0, z + 4.6), (-68.0, POOP - 1.0, z + 4.8), (-70.0, 27.0, z + 3.0),
            (-82.0, 24.0, z + 2.8)][::-1], [(0.0, 1.0), (0.5, 1.0), (0.5, 0.1), (0.0, 0.1)][::-1], "sail")


def bowsprit(deck):
    """The spar over her bow with its torn jib, which only the stage's camera sees from outside."""
    m = deck.mesh("bowsprit", "south")
    z = deck.zs
    a, b = (30.0, 1.0, z + 1.0), (30.0, 62.0, z + 100.0)
    m.tube([a, b], [3.0, 1.2], 8, "beam", tile=16.0)
    m.face([(30.0, 15.0, z + 24.0), (30.0, 56.0, z + 90.0), (30.0, 12.0, z + 72.0)],
           [(0.1, 0.2), (0.9, 1.0), (0.9, 0.0)], "sail", (0.85, 0.9, 0.9))
    rope(m, b, (6.0, 8.0, z + 1.0), sag=6.0, r=0.3)


def aboard(deck):
    """The plank at the bow, two taut ropes into the fog, and the Delphinus's lamps somewhere beyond."""
    m = deck.mesh("plank")
    z = deck.zs
    near, far = (z - 6.0, 0.5), (z + 46.0, 3.4)
    for x0, x1 in ((-5.4, -1.85), (-1.75, 1.75), (1.85, 5.4)):
        points = [(x0, far[1] + 0.3, far[0]), (x1, far[1] + 0.3, far[0]), (x1, near[1], near[0]),
                  (x0, near[1], near[0])][::-1]
        k = 0.25 * (x0 > -5.0) + 0.25 * (x0 > 0.0)
        m.face(points, [((p[0] - x0) / 16.0 + k, p[2] / 22.0) for p in points], "planks", (1.2, 1.16, 1.05))
    for x in (-5.2, 5.2):
        m.tube([(x, near[1] - 0.6, near[0]), (x, far[1] - 0.3, far[0])], [0.6, 0.6], 4, "beam", tile=12.0)
    for k in range(5):                                          # the slats that keep a foot from slipping
        q = k / 5 + 0.14
        y, at = near[1] + (far[1] - near[1]) * q + 0.3, near[0] + (far[0] - near[0]) * q
        m.box(-5.4, 5.4, y, y + 0.35, at - 0.4, at + 0.4, "beam", tile=8.0, faces="nsewt", step=12.0)
    for side in (-1, 1):
        with m.placed((side * 8.6, 0.0, z)):
            m.box(-1.3, 1.3, 0.0, 9.6, -1.3, 1.3, "beam", tile=8.0, faces="nsewt", step=12.0)
            m.lathe([(1.9, 9.6), (0.0, 11.2)], 4, "brass", tile=4.0, smooth=False, turn=45.0)
        rope(m, (side * 8.6, 8.4, z + 0.6), (side * 30.0, -2.0, z + 74.0), sag=3.0, r=0.5, parts=10)
    glow = deck.mesh("far lamps")
    glow.air = True
    glow.says = {"detail": 0.0}
    warm = (1.0, 0.70, 0.36)
    disc(glow, (0.0, 14.0, z + 112.0), 46.0, mul(shown(*warm), 0.30), yaw=180.0)
    for x, y, r in ((-17.0, 18.0, 5.5), (17.0, 17.0, 5.0), (4.0, 27.0, 3.0)):
        disc(glow, (x, y, z + 100.0), r, shown(*warm), yaw=180.0)


# --- night and fog ----------------------------------------------------------------------------------------


MOON = (15.0, 34.0)             # degrees over the horizon, and from the north toward the east


def toward(high, round_, far=1.0):
    h, a = math.radians(high), math.radians(round_)
    return far * math.cos(h) * math.sin(a), far * math.sin(h), -far * math.cos(h) * math.cos(a)


def night(high, round_):
    """The fog's colour there, as it shows on the screen."""
    bands = ((-90.0, (0.10, 0.15, 0.19)), (-24.0, (0.18, 0.26, 0.30)), (-6.0, (0.32, 0.43, 0.46)),
             (3.0, (0.43, 0.54, 0.55)), (10.0, (0.36, 0.48, 0.52)), (22.0, (0.22, 0.32, 0.40)),
             (42.0, (0.12, 0.18, 0.28)), (90.0, (0.05, 0.08, 0.16)))
    colour = bands[0][1]
    for (h0, c0), (h1, c1) in zip(bands, bands[1:]):
        if h0 <= high <= h1:
            colour = blend(c0, c1, (high - h0) / (h1 - h0))
    a, b = toward(high, round_), toward(*MOON)
    off = math.degrees(math.acos(max(-1.0, min(1.0, sum(p * q for p, q in zip(a, b))))))
    near = math.exp(-(off / 38.0) ** 2)
    return tuple(min(1.0, c + n * near) for c, n in zip(colour, (0.14, 0.19, 0.17)))


def sky(deck):
    """The night all round, under her too, the moon behind the fog, and the fog that lies below."""
    radius = deck.sky
    unlit = {"piece": "sky", "sky": 1}
    m = deck.room.mesh("night sky")
    m.says, m.air = unlit if deck.stage else {"detail": 0.0}, True
    levels = (-90.0, -60.0, -36.0, -24.0, -14.0, -6.0, -2.0, 3.0, 7.0, 10.0, 16.0, 22.0, 32.0, 42.0, 62.0, 90.0)
    sides = 36
    for h0, h1 in zip(levels, levels[1:]):
        for k in range(sides):
            a, b = 360.0 * k / sides, 360.0 * (k + 1) / sides
            corners = [(h0, a), (h0, b), (h1, b), (h1, a)]
            m.face([toward(h, r, radius) for h, r in corners], [(r / 120.0, h / 60.0) for h, r in corners], "night",
                   [shown(*(min(1.0, c / 0.93) for c in night(h, r))) for h, r in corners])

    m = deck.room.mesh("moon")
    m.says, m.air = {"piece": "sky shine", "sky": 1} if deck.stage else {"detail": 0.0}, True
    with m.placed(toward(*MOON, radius * 0.95), yaw=-MOON[1], pitch=MOON[0]):
        m.roundel(radius * 0.055, 24, "moon", shown(0.28, 0.32, 0.31))
    with m.placed(toward(*MOON, radius * 0.96), yaw=-MOON[1], pitch=MOON[0]):
        m.roundel(radius * 0.26, 24, "halo", shown(0.15, 0.20, 0.20), rings=2)

    m = deck.room.mesh("fog below")
    m.says, m.air = dict(unlit) if deck.stage else {"detail": 0.0}, True
    far = math.sqrt(radius ** 2 - SEA ** 2)
    rings = (0.0, 70.0, 130.0, 200.0, 0.55 * far, 0.74 * far, far)
    edge = math.degrees(math.asin(SEA / radius))
    for r0, r1 in zip(rings, rings[1:]):
        # The last ring is drawn as the sky is, so that no line shows where the two meet.
        stuff, mean = ("night", 0.93) if r1 == far else ("fog below", 0.91)
        for k in range(sides):
            a, b = 360.0 * k / sides, 360.0 * (k + 1) / sides
            corners = [(r1, a), (r1, b), (r0, b), (r0, a)][::-1]
            points, tints = [], []
            for r, t in corners:
                p = toward(0.0, t, r)
                points.append((p[0], SEA, p[2]))
                q = min(1.0, max(0.0, (r - 60.0) / (0.74 * far - 60.0))) ** 0.8
                vary = 1.0 + 0.11 * swell(p[0] * 0.19 + 9.0, p[2] * 0.23) * (1.0 - q)
                tints.append(shown(*(min(1.0, c * vary / mean)
                                     for c in blend((0.27, 0.37, 0.42), night(edge, t), q))))
            m.face(points, [(p[0] / 230.0, p[2] / 230.0) for p in points], stuff, tints)


def mist(m, a, b, low, high, u0, u1, tint, parts):
    """A band of thin fog from a to b ((x, z)), fading out at both its ends."""
    for k in range(parts):
        ends = []
        for f in (k / parts, (k + 1) / parts):
            x, z = a[0] + (b[0] - a[0]) * f, a[1] + (b[1] - a[1]) * f
            ends.append((x, z, u0 + (u1 - u0) * f, mul(tint, min(1.0, 5.0 * min(f, 1.0 - f) + 0.001))))
        (x0, z0, v0, t0), (x1, z1, v1, t1) = ends
        m.face([(x0, low, z0), (x1, low, z1), (x1, high, z1), (x0, high, z0)],
               [(v0, 0.0), (v1, 0.0), (v1, 1.0), (v0, 1.0)], "fog", [t0, t1, t1, t0])


def fog(deck):
    """Banks of fog that drift past her: a ring far out, and thinner ones close to her sides."""
    if deck.stage:
        far = deck.mesh("fog far")
        far.says = {"piece": "fog a", "sky": 1, "scroll": [0.12, 0.0]}
        near = deck.mesh("fog near")
        near.says = {"piece": "fog b", "sky": 1, "scroll": [-0.12, 0.0]}
        rings = ((235.0, 9, 0.0), (285.0, 7, 0.43))
    else:
        far = deck.thing("fog far", FOG_KEY, "walluv", "[-1, 0, 0, 0, 0, 1, 0, 0, 1, 0]")
        near = deck.thing("fog near", FOG_KEY + 1, "walluv", "[-1, 0, 0, 0, 0, 1, 0, 0, -2, 0]")
        rings = ((250.0, 7, 0.0), (300.0, 5, 0.43))
    far.air = near.air = True
    far.says["detail"] = near.says["detail"] = 0.0
    sides = 32
    tint = shown(0.18, 0.25, 0.27)          # two rings of different lengths, so that no heap comes round
    for radius, repeats, start in rings:
        for k in range(sides):
            a, b = 360.0 * k / sides, 360.0 * (k + 1) / sides
            points = [toward(0.0, t, radius) for t in (a, b)]
            u0, u1 = start + repeats * k / sides, start + repeats * (k + 1) / sides
            far.face([(points[0][0], SEA, points[0][2]), (points[1][0], SEA, points[1][2]),
                      (points[1][0], 26.0, points[1][2]), (points[0][0], 26.0, points[0][2])],
                     [(u0, 0.0), (u1, 0.0), (u1, 1.0), (u0, 1.0)], "fog", tint)
    close = shown(0.22, 0.31, 0.33)
    ends = (deck.zc - 30.0, deck.zs + 60.0)
    for x in (-HALF - 24.0, HALF + 24.0):
        mist(near, (x, ends[0]), (x, ends[1]), -34.0, 13.0, 0.0, 3.0, close, 8)
    mist(near, (-150.0, deck.zs + 66.0), (150.0, deck.zs + 66.0), -34.0, 9.0, 0.0, 3.0, mul(close, 0.8), 6)


# --- light ------------------------------------------------------------------------------------------------


def lights(deck):
    room = deck.room
    world = room.scene.world
    world.use_nodes = True
    back = next(n for n in world.node_tree.nodes if n.type == "BACKGROUND")
    back.inputs["Color"].default_value = (0.30, 0.38, 0.46, 1.0)
    back.inputs["Strength"].default_value = 1.0
    # The moon from high in the south-east, and a weaker fill from the south-west, which lights the cabin.
    room.sun("moonlight", (90.0, 140.0, 80.0), (0.0, 0.0, 0.0), 2.3, (0.68, 0.84, 1.0), wide=10.0)
    room.sun("fog light", (-60.0, 55.0, 130.0), (0.0, 0.0, 0.0), 0.75, (0.72, 0.90, 0.92), wide=60.0)
    ghost = shown(0.22, 0.75, 0.70)
    for side in (-1, 1):
        x = side * (WINDOW[0] + WINDOW[1]) / 2
        room.panel(f"window {side}", (x, 14.0, deck.zc + 1.8), (x, 0.0, deck.zc + 24.0), 14.0, 10.0, 2600.0, ghost)
    room.lamp("by the door", (0.0, 27.0, deck.zc + 11.0), 700.0, (0.55, 0.9, 0.85), size=4.0, shadow=False)
    room.lamp("in the hold", (0.0, 5.0, deck.hatch), 500.0, ghost, size=6.0, shadow=False)
    if deck.stage:
        for x, (name, colour) in zip(HOOKS, COLOURS):
            room.lamp(f"lantern light {name}", (x, 26.0, deck.zc + 11.0), 1000.0, shown(*colour), size=3.0,
                      shadow=False)
    room.light((0.0, 60.0, 0.0), (-0.45, -0.78, -0.42), (0.50, 0.53, 0.60))


def walking(deck, solid):
    """The floor to walk on, which ends at the rail, and round it floor that bars, for the camera."""
    z0, z1 = deck.zc + NEAR_CABIN, deck.zs - 3.0
    parts = [([*deck.sides(EDGE), (0.0, -1.0, -z0), (0.0, 1.0, z1)], False), ([(1.0, 0.0, 500.0)], True)]
    deck.room.shape(parts, (-152.0, 152.0, deck.zc + CAMERA_STOP, deck.zs + 75.0), solid)


def build(deck):
    planking(deck)
    puddles(deck)
    rails(deck)
    hull(deck)
    solid = hatch(deck) + mast_stump(deck) + goods(deck)
    cabin(deck)
    hooks(deck)
    lanterns(deck)
    mizzen(deck)
    torn_rigging(deck)
    aboard(deck)
    if deck.stage:
        bowsprit(deck)
    sky(deck)
    fog(deck)
    lights(deck)
    if not deck.stage:
        walking(deck, solid)
        deck.room.touch(4000, -DOOR_HALF, DOOR_HALF, 0.0, 20.0, deck.zc - 2.0, deck.zc + 19.0)
        deck.room.touch(4001, -7.0, 7.0, 0.0, 14.0, deck.zs - 11.0, deck.zs + 2.0)
        deck.room.start(0.0, 0.0, deck.zs - 22.0, 180.0)


def main(what, pictures, out):
    room = Room(pictures, KINDS)
    build(Deck(room, what))
    room.save(out)
    print(f"wrote {out}: {sum(len(m.points) for m in room.meshes.values())} points, "
          f"{sum(len(m.faces) for m in room.meshes.values())} faces in {len(room.meshes)} objects")


if __name__ == "__main__":
    main(*(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]))
