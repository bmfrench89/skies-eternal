"""The Great Gate Hall, room 362b of the Twin Dragon Pagoda (docs/twin-dragon-pagoda.md's 1A),
as a Blender scene:

    blender -b --python gate_hall.py -- PICTURES OUT.blend

PICTURES is where gate_hall_textures.py put its pictures. build_hall.py runs both, and turns
the scene into the room's file. To change the hall by hand, open the .blend, and give the
saved one to build_hall.py.

The hall is an L. From the dock's gate in the south a nave runs north between red columns to
a stair, and up on the dais stands the Twin Seal Door; a gold dragon and a silver one coil
up the last two columns. A wing of old boards goes east, moonlit through its windows, to the
round gate of the Koi Garden. The Lantern Corridor's doors are in the nave's west wall, the
lantern lift in the east, the spring beside the stair.
"""

import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import Room, add, cuts, mul, unit  # noqa: E402

# A material: its picture (or colour), and how brightly it glows, if it does.
KINDS = {
    "flagstones": ("flags", None), "aisle stone": ("aisle", None), "dressed stone": ("curb", None),
    "plaster": ("plaster", None), "timber": ("timber", None), "boards": ("boards", None),
    "red lacquer": ("lacquer", None), "coffers": ("coffer", None), "gilt": ("gilt", None), "iron": ("iron", None),
    "rope": ("rope", None), "cask": ("cask", None), "white paper": ((0.72, 0.70, 0.64), None),
    "gold seal": ("sealgold", None), "silver seal": ("sealsilver", None), "gold leaf": ("goldleaf", None),
    "silver leaf": ("silverleaf", None), "great gate": ("gate", None), "medallion": ("medal", None),
    "banner": ("banner", None), "scroll": ("scroll", None), "gold scales": ("goldscales", None),
    "silver scales": ("silverscales", None), "dark": ((0.004, 0.004, 0.006), None),
    "window": ("window", 0.75), "paper lantern": ("lantern", 1.0), "lit paper": ("paper", 1.0),
    "moonlit boards": ("moonboards", 0.30), "moonbeam": ("beam", 1.0, "additive"), "garden": ("garden", 0.95), "spring water": ("water", 0.30),
    "gold eye": ((1.0, 0.42, 0.05), 1.0), "silver eye": ((0.35, 0.75, 1.0), 1.0),
}
WARM, MOON, TEAL = (1.0, 0.60, 0.27), (0.42, 0.60, 1.0), (0.35, 0.85, 0.80)

WEST, EAST, NORTH, SOUTH = -36.0, 36.0, -72.0, 84.0         # the nave
ROW = 22.0                                                  # its columns stand this far from the middle
COLUMNS = (62.0, 36.0, 10.0, -16.0)
DRAGONS = -42.0
AISLE_TOP, TOP = 41.0, 54.0
DAIS, DAIS_EDGE, STEP = 4.5, -57.0, 3.0
ROUNDEL = -36.0
WING_N, WING_S, WING_END, WING_Y, WING_TOP = -62.0, -10.0, 130.0, 1.5, 38.0
BAYS = (39.0, 58.0, 82.0, 106.0, WING_END)                  # the wing's posts
WINDOWS = (48.5, 70.0, 94.0, 118.0)
GOLD_DOORS, LIFT = (-13.0, 7.0), (14.0, 32.0)
EYE = 22.0                                                  # about where the camera is


def floors(room):
    m = room.mesh("nave floor")
    spring = (WEST, -21.0, NORTH, -62.0)
    m.floor(0.0, WEST, -13.5, NORTH, SOUTH, "flagstones", tile=32.0, holes=[spring, (-22.0, -13.5, NORTH, -48.0)])
    m.floor(0.0, 13.5, EAST, NORTH, SOUTH, "flagstones", tile=32.0, holes=[(13.5, 22.0, NORTH, -48.0)])
    for x0, x1 in ((-13.5, -12.0), (12.0, 13.5)):
        m.floor(0.0, x0, x1, -48.0, SOUTH, "dressed stone", tile=12.0, turn=True)
    m.floor(0.0, -12.0, 12.0, -24.0, SOUTH, "aisle stone", tile=24.0)
    m = room.mesh("dragon roundel")
    with m.placed((0.0, 0.0, ROUNDEL), pitch=-90.0):
        m.round_hole(-12.0, 12.0, -12.0, 12.0, 11.4, 32, "aisle stone", tile=24.0, shift=(0.0, 0.5))
        m.roundel(11.4, 32, "medallion", rings=2)

    m = room.mesh("stair")
    for k in range(3):
        z, y = -48.0 - STEP * k, 1.5 * (k + 1)
        m.wall("n", z, -20.0, 20.0, y - 1.5, y, "dressed stone", tile=12.0)
        m.floor(y, -20.0, 20.0, max(z - STEP, DAIS_EDGE), z, "dressed stone", tile=12.0, turn=True)
    m.floor(DAIS, -20.0, 20.0, NORTH, DAIS_EDGE, "flagstones", tile=32.0)
    for side in (-1, 1):            # the low walls that hold the stair, and the dais's sides
        x0, x1 = sorted((20.0 * side, 22.0 * side))
        m.box(x0, x1, 0.0, 5.6, NORTH, -46.5, "dressed stone", tile=12.0, faces="ewst", step=8.0)
        with m.placed((21.0 * side, 5.6, -48.2)):
            lantern_of_stone(room, m, 0.62)


def lantern_of_stone(room, m, s, lit=True):
    """A stone lantern, standing at 0, 0."""
    m.lathe([(2.3 * s, 0), (2.1 * s, 1.1 * s), (0.95 * s, 1.6 * s), (0.95 * s, 6.6 * s), (2.0 * s, 7.6 * s), (0, 7.7 * s)], 6,
            "dressed stone", tile=8.0, smooth=False)
    m.box(-1.35 * s, 1.35 * s, 7.6 * s, 10.7 * s, -1.35 * s, 1.35 * s, "lit paper" if lit else "dark", faces="nsew",
          whole=(0, 0, 1, 1), grain=False)
    m.lathe([(1.8 * s, 10.7 * s), (3.2 * s, 10.7 * s), (3.2 * s, 11.2 * s), (0.6 * s, 13.4 * s), (0, 15.2 * s)], 4,
            "dressed stone", tile=8.0, smooth=False, turn=45.0)


def column(m, x, z, head="nsewb"):
    """A red column. `head` are the sides of the blocks on its top that can be seen."""
    with m.placed((x, 0.0, z)):
        m.lathe([(4.0, 0.0), (4.0, 1.1), (2.5, 2.75)], 8, "dressed stone", tile=8.0, smooth=False, turn=22.5)
        m.lathe([(2.4, 4.6), (2.4, 11.6), (2.4, 18.6), (2.4, 25.6), (2.4, 32.4)], 10, "red lacquer", around=2.0, tile=8.0)
        m.lathe([(2.75, 2.7), (2.75, 4.3), (2.4, 4.6)], 10, "gilt", around=2.0, tile=8.0)
        m.lathe([(2.4, 32.4), (2.75, 32.8), (2.75, 34.6)], 10, "gilt", around=2.0, tile=8.0)
        m.box(-3.0, 3.0, 34.6, 36.6, -3.0, 3.0, "timber", tile=8.0, faces=head)
        m.box(-1.2, 1.2, 36.6, 38.6, -6.5, 6.5, "red lacquer", tile=8.0, faces=head)
        m.box(-6.5, 6.5, 36.6, 38.6, -1.2, 1.2, "red lacquer", tile=8.0, faces=head)


def frame(room):
    m = room.mesh("columns")
    for z in COLUMNS + (DRAGONS,):
        for side in (-1, 1):
            column(m, ROW * side, z)
    m = room.mesh("beams")
    for side in (-1, 1):
        x = ROW * side
        m.box(x - 1.6, x + 1.6, 38.6, 42.0, NORTH, SOUTH, "timber", faces="ewb", step=13.0)
        for z in COLUMNS + (DRAGONS,):
            x0, x1 = sorted((x + 1.6 * side, EAST * side))
            m.box(x0, x1, 37.6, 40.2, z - 1.1, z + 1.1, "timber", faces="nsb")
    for z in COLUMNS + (DRAGONS,):
        m.box(-ROW + 1.6, ROW - 1.6, 40.6, 44.0, z - 1.5, z + 1.5, "timber", faces="nsb", step=11.0)
        m.box(-1.6, 1.6, 44.0, TOP, z - 1.2, z + 1.2, "timber", faces="nsew")
        for side in (-1, 1):            # the struts under the roof
            low, high = sorted((3.0 * side, 13.0 * side))
            m.box(low, high, 47.6, 49.4, z - 0.8, z + 0.8, "timber", faces="nsewb")
            m.box(*sorted((11.0 * side, 13.0 * side)), 49.4, TOP, z - 0.8, z + 0.8, "timber", faces="nsew")

    m = room.mesh("nave ceiling")
    m.floor(TOP, -ROW, ROW, NORTH, SOUTH, "coffers", tile=11.0, step=11.0, under=True)
    for side in (-1, 1):
        x0, x1 = sorted((ROW * side, EAST * side))
        m.floor(AISLE_TOP, x0, x1, NORTH, SOUTH, "boards", step=12.0, under=True)
    m = room.mesh("upper walls")
    lights = [(z - 6.0, z + 6.0, 45.0, 51.5) for z in (73.0, 49.0, 23.0, -3.0, -29.0, -57.0)]
    for looking, x in (("w", -ROW), ("e", ROW)):
        m.wall(looking, x, NORTH, SOUTH, 42.0, TOP, "plaster", tile=32.0, holes=lights, step=13.0)
        for low, high, y0, y1 in lights:
            m.wall(looking, x, low, high, y0, y1, "window", whole=(0, 0, 2, 1), step=12.0)
    m.wall("n", NORTH, -ROW, ROW, AISLE_TOP, TOP, "plaster", tile=32.0, step=11.0)
    m.wall("s", SOUTH, -ROW, ROW, AISLE_TOP, TOP, "plaster", tile=32.0, step=11.0)


def post(m, looking, at, place, y0, y1, half=1.3, deep=1.3, material="timber"):
    """An upright timber against a wall."""
    low, high = place - half, place + half
    if looking == "n":
        m.box(low, high, y0, y1, at, at + deep, material, faces="ews")
    elif looking == "s":
        m.box(low, high, y0, y1, at - deep, at, material, faces="ewn")
    elif looking == "w":
        m.box(at, at + deep, y0, y1, low, high, material, faces="nse")
    else:
        m.box(at - deep, at, y0, y1, low, high, material, faces="nsw")


def rail(m, looking, at, low, high, y0, y1, deep=0.8, material="timber", tile=16.0, step=13.0):
    """A timber (or a stone foot) lying along a wall: its front, and its top, or its underside
    when it lies above the eye."""
    kw = dict(tile=tile, step=step)
    level = "t" if y1 < EYE else "b"
    if looking == "n":
        m.box(low, high, y0, y1, at, at + deep, material, faces="s" + level, **kw)
    elif looking == "s":
        m.box(low, high, y0, y1, at - deep, at, material, faces="n" + level, **kw)
    elif looking == "w":
        m.box(at, at + deep, y0, y1, low, high, material, faces="e" + level, **kw)
    else:
        m.box(at - deep, at, y0, y1, low, high, material, faces="w" + level, **kw)


def opening(m, looking, at, low, high, y0, y1, deep, material, tile=8.0, sill=True):
    """The sides, head and sill of an opening `deep` into a wall. Returns where its back is."""
    away = {"n": -1, "s": 1, "w": -1, "e": 1}[looking] * deep
    near, far = sorted((at, at + away))
    if looking in "ns":
        m.wall("w", low, near, far, y0, y1, material, tile=tile)
        m.wall("e", high, near, far, y0, y1, material, tile=tile)
        spots = (low, high, near, far)
    else:
        m.wall("n", low, near, far, y0, y1, material, tile=tile)
        m.wall("s", high, near, far, y0, y1, material, tile=tile)
        spots = (near, far, low, high)
    m.floor(y1, *spots, material, tile=tile, under=True)
    if sill:
        m.floor(y0, *spots, material, tile=tile)
    return at + away


def picture(m, looking, at, low, high, y0, y1, material, whole=(0, 0, 1, 1), step=8.0, **kw):
    m.wall(looking, at, low, high, y0, y1, material, whole=whole, step=step, **kw)


def hanging(m, looking, at, place, half, y0, y1, material):
    """A cloth hung on a rod, a little off the wall."""
    off = {"n": 1, "s": -1, "w": 1, "e": -1}[looking]
    picture(m, looking, at + 0.9 * off, place - half, place + half, y0, y1, material, step=7.0)
    low, high = sorted((at + 0.6 * off, at + 1.3 * off))
    if looking in "ns":
        m.box(place - half - 1.0, place + half + 1.0, y1, y1 + 0.7, low, high, "gilt", tile=8.0)
    else:
        m.box(low, high, y1, y1 + 0.7, place - half - 1.0, place + half + 1.0, "gilt", tile=8.0)


def bays(m, looking, at, places, top, doors=(), foot=3.0, base=0.0):
    """Posts at the places, and the stone foot and two rails between them, clear of `doors`
    [(low, high)]."""
    for place in places:
        post(m, looking, at, place, base, top)
    for a, b in zip(sorted(places), sorted(places)[1:]):
        a, b = a + 1.3, b - 1.3
        spans = [(a, b)]
        for low, high in doors:
            spans = [part for s in spans for part in ((s[0], min(s[1], low)), (max(s[0], high), s[1])) if part[1] - part[0] > 0.2]
        for low, high in spans:
            rail(m, looking, at, low, high, base, base + foot, 0.8, "dressed stone", tile=12.0)
            rail(m, looking, at, low, high, base + 9.0, base + 10.4, 0.6)
        rail(m, looking, at, a, b, base + 32.6, base + 34.2, 0.8)


def nave_walls(room):
    m = room.mesh("nave walls")
    trim = room.mesh("nave timbers")
    # west: two windows, the gold doors between them
    windows = [(z - 7.0, z + 7.0, 13.0, 31.0) for z in (49.0, -29.0)]
    doors = (*GOLD_DOORS, 0.0, 20.0)
    m.wall("w", WEST, NORTH, SOUTH, 0.0, AISLE_TOP, "plaster", tile=32.0, holes=[doors, *windows], also=(62, 36, 10, -16, -42))
    for low, high, y0, y1 in windows:
        back = opening(trim, "w", WEST, low, high, y0, y1, 1.2, "timber")
        picture(m, "w", back, low, high, y0, y1, "window")
        rail(trim, "w", WEST, low - 1.0, high + 1.0, y0 - 1.2, y0, 1.1)
    bays(trim, "w", WEST, (SOUTH - 1.3, 62, 36, 10, -16, -42, NORTH + 1.3), 37.6, doors=[GOLD_DOORS, (NORTH, -61.0)])
    hanging(trim, "w", WEST, 23.0, 4.5, 12.5, 30.5, "banner")
    hanging(trim, "w", WEST, 73.0, 4.5, 12.5, 30.5, "banner")

    # east: as far as the wing, with the lift's shaft; and the short piece north of the wing
    shaft = (*LIFT, 0.0, 26.0)
    m.wall("e", EAST, WING_S, SOUTH, 0.0, AISLE_TOP, "plaster", tile=32.0, holes=[shaft], also=(62, 36, 10))
    m.wall("e", EAST, NORTH, WING_N, 0.0, AISLE_TOP, "plaster", tile=32.0)
    m.wall("e", EAST, WING_N, WING_S, 34.0, AISLE_TOP, "plaster", tile=32.0)
    bays(trim, "e", EAST, (SOUTH - 1.3, 62, 36, 10), 37.6, doors=[LIFT])
    rail(trim, "e", EAST, WING_S + 1.6, 8.7, 0.0, 3.0, 0.8, "dressed stone", tile=12.0)
    rail(trim, "e", EAST, WING_S + 1.6, 8.7, 9.0, 10.4, 0.6)
    hanging(trim, "e", EAST, 49.0, 4.5, 12.5, 30.5, "banner")
    hanging(trim, "e", EAST, 73.0, 4.5, 12.5, 30.5, "banner")
    hanging(trim, "e", EAST, 0.0, 4.5, 12.5, 30.5, "banner")

    # north, round the Twin Seal Door
    m.wall("n", NORTH, WEST, EAST, 0.0, AISLE_TOP, "plaster", tile=32.0, holes=[(-12.0, 12.0, 0.0, 28.5)], also=(-22, 22))
    for x in (WEST + 1.3, -22.0, 22.0, EAST - 1.3):
        post(trim, "n", NORTH, x, 0.0, 37.6)
    for low, high in ((WEST + 2.6, -23.3), (23.3, EAST - 2.6)):
        rail(trim, "n", NORTH, low, high, 0.0, 3.0, 0.8, "dressed stone", tile=12.0)
        rail(trim, "n", NORTH, low, high, 32.6, 34.2)
    for x in (-18.4, 18.4):
        hanging(trim, "n", NORTH, x, 2.6, 13.0, 27.0, "banner")

    # south, round the gate
    m.wall("s", SOUTH, WEST, EAST, 0.0, AISLE_TOP, "plaster", tile=32.0, holes=[(-13.0, 13.0, 0.0, 27.0)], also=(-22, 22))
    for x in (WEST + 1.3, -22.0, 22.0, EAST - 1.3):
        post(trim, "s", SOUTH, x, 0.0, 37.6)
    for low, high in ((WEST + 2.6, -23.3), (23.3, EAST - 2.6)):
        rail(trim, "s", SOUTH, low, high, 0.0, 3.0, 0.8, "dressed stone", tile=12.0)
        rail(trim, "s", SOUTH, low, high, 9.0, 10.4, 0.6)
        rail(trim, "s", SOUTH, low, high, 32.6, 34.2)


def seal_door(room):
    """The Twin Seal Door, on the dais: a gold dragon's leaf and a silver one's."""
    m = room.mesh("twin seal door")
    y0, y1 = DAIS, DAIS + 24.0
    back = opening(m, "n", NORTH, -12.0, 12.0, y0, y1, 3.0, "dressed stone")
    picture(m, "n", back, -12.0, -0.15, y0, y1, "gold seal")
    picture(m, "n", back, 0.15, 12.0, y0, y1, "silver seal")
    m.box(-0.15, 0.15, y0, y1, back - 0.4, back + 0.35, "iron", tile=8.0, faces="ews", step=8.0)
    for side in (-1, 1):
        m.box(*sorted((12.0 * side, 15.0 * side)), y0, y1, NORTH, NORTH + 1.8, "dressed stone", tile=12.0, faces="ews", step=8.0)
        m.box(*sorted((11.6 * side, 15.4 * side)), y0, y0 + 2.2, NORTH, NORTH + 2.4, "dressed stone", tile=12.0, faces="ewst")
    m.box(-16.4, 16.4, y1, y1 + 3.4, NORTH, NORTH + 2.4, "dressed stone", tile=12.0, faces="ewsbt", step=8.0)
    m.box(-18.0, 18.0, y1 + 3.4, y1 + 4.8, NORTH, NORTH + 3.2, "gilt", tile=8.0, faces="ewsbt", step=9.0)
    m.wall("n", NORTH, -12.0, 12.0, 0.0, DAIS, "plaster")
    # the twin dragons' medallion over it, in a gilt ring
    with m.placed((0.0, 40.6, NORTH + 0.5)):
        m.roundel(6.7, 24, "medallion")
        with m.placed(pitch=90.0):
            m.lathe([(7.8, -0.5), (7.8, 0.7), (6.6, 0.7), (6.6, 0.0)], 24, "gilt", around=6.0, tile=8.0, smooth=False)


def dragon(m, turn, name, stout=1.0):
    """A dragon coiled up a column() that stands at 0, 0, and looking south. `turn` is 1 for
    one that winds up toward the east."""
    skin = f"{name} scales"
    count, path, radii = 48, [], []
    winds, r0 = 2.15, 3.35
    for i in range(count):
        t = i / (count - 1)
        a = math.radians(-20.0) + 2 * math.pi * winds * (t - 1.0)
        rise = 4.4 + 21.0 * t
        reach = r0 + 0.35 * math.sin(t * 9.0)
        path.append((turn * reach * math.sin(a), rise, reach * math.cos(a)))
        radii.append(1.12 * min(1.0, 0.10 + 1.6 * t ** 0.8) * (1.0 - 0.22 * max(0.0, (t - 0.8) / 0.2)))
    # the neck: off the column in a curve, and round to look south and a little down
    a, b = path[-1], unit(tuple(p - q for p, q in zip(path[-1], path[-2])))
    head = (turn * 3.4, 29.6, 8.2)
    p1, p2 = add(a, mul(b, 5.0)), add(head, (0.0, 1.9, -4.6))
    for k in range(1, 9):
        s = k / 8
        w = ((1 - s) ** 3, 3 * s * (1 - s) ** 2, 3 * s * s * (1 - s), s ** 3)
        path.append(tuple(w[0] * a[j] + w[1] * p1[j] + w[2] * p2[j] + w[3] * head[j] for j in range(3)))
        radii.append(0.87 - 0.05 * s)
    radii = [0.0, *(r * stout for r in radii[1:])]

    def outward(i):
        p = path[i]
        away = unit((p[0], 0.0, p[2]))
        lift = max(0.0, (i - count + 4) / 11.0)
        return unit(add(mul(away, 1.0 - min(lift, 1.0)), (0.0, lift, 0.0)))

    frames = m.tube(path, radii, 6, skin, around=2.0, tile=3.4, outward=outward)
    # the fins along its back
    for i in range(5, len(path) - 2, 2):
        p, on, out, _ = frames[i]
        r = radii[i]
        foot0, foot1 = add(p, add(mul(out, r * 0.8), mul(on, -0.75))), add(p, add(mul(out, r * 0.8), mul(on, 0.55)))
        tip = add(p, add(mul(out, r * 1.75 + 0.25), mul(on, -0.95)))
        m.face([foot0, foot1, tip], [(0.0, 0.1), (0.8, 0.1), (0.2, 0.9)], "gilt" if name == "gold" else "silver scales")
    # two forelegs that hold the column
    for i, side in ((count - 7, 1), (count - 12, -1)):
        p, on, out, across = frames[i]
        knee = add(p, add(mul(across, 2.0 * side), add(mul(out, 0.9), mul(on, -0.8))))
        foot = add(p, add(mul(across, 3.1 * side), add(mul(out, -0.5), mul(on, 0.9))))
        m.tube([p, knee, foot], [0.62 * stout, 0.50 * stout, 0.34 * stout], 5, skin, tile=3.4)
        for spread in (-0.8, 0.0, 0.8):
            tip = add(foot, add(mul(across, 0.9 * side), add(mul(on, 0.9 * spread + 0.3), mul(out, -0.6))))
            m.tube([foot, tip], [0.2, 0.0], 3, "gilt", tile=4.0)
    with m.placed(head, yaw=-turn * 16.0, pitch=14.0, scale=1.18 * stout):
        dragon_head(m, skin, name)


def dragon_head(m, skin, name):
    """A dragon's head at 0, 0 that looks along +z."""
    def loft(rings, material, tile=3.4):
        """Eight-sided rings (z, y, half width, half height), joined."""
        n, spots = 8, []
        for z, y, w, h in rings:
            spots.append([(w * math.sin(2 * math.pi * (k + 0.5) / n), y + h * math.cos(2 * math.pi * (k + 0.5) / n), z)
                          for k in range(n)])
        for j in range(len(rings) - 1):
            for k in range(n):
                a, b = spots[j][k], spots[j][(k + 1) % n]
                c, d = spots[j + 1][(k + 1) % n], spots[j + 1][k]
                m.face([a, d, c, b], [(2 * k / n, rings[j][0] / tile), (2 * k / n, rings[j + 1][0] / tile),
                                      (2 * (k + 1) / n, rings[j + 1][0] / tile), (2 * (k + 1) / n, rings[j][0] / tile)],
                       material, smooth=True)

    horn = "gilt" if name == "gold" else "silver scales"
    loft([(-1.1, 0.0, 0.75, 0.75), (-0.4, 0.15, 1.15, 1.05), (0.5, 0.28, 1.12, 0.92), (1.3, 0.22, 0.78, 0.58),
          (2.4, 0.20, 0.66, 0.46), (3.1, 0.30, 0.74, 0.50), (3.5, 0.22, 0.42, 0.28), (3.6, 0.20, 0.0, 0.0)], skin)
    with m.placed((0.0, -0.45, 0.1), pitch=20.0):                   # the jaw, open
        loft([(-0.6, 0.0, 0.70, 0.40), (0.8, -0.1, 0.66, 0.30), (2.2, -0.05, 0.50, 0.24), (2.8, 0.05, 0.22, 0.14),
              (2.9, 0.05, 0.0, 0.0)], skin)
        m.face([(-0.42, 0.28, 0.3), (0.42, 0.28, 0.3), (0.3, 0.22, 2.4), (-0.3, 0.22, 2.4)][::-1], None, "red lacquer")
    for side in (-1, 1):
        m.tube([(0.55 * side, 0.9, -0.3), (0.95 * side, 1.7, -1.3), (1.15 * side, 2.0, -2.6), (1.0 * side, 2.7, -3.8)],
               [0.27, 0.23, 0.16, 0.0], 5, horn, tile=4.0)
        m.tube([(1.0 * side, 1.75, -1.5), (1.6 * side, 2.4, -1.7), (1.8 * side, 3.1, -2.1)], [0.16, 0.12, 0.0], 4, horn, tile=4.0)
        for k in range(4):                                          # the mane
            y = 0.75 - 0.55 * k
            m.face([(0.75 * side, y + 0.35, -0.35), (0.85 * side, y - 0.30, -0.35), (1.75 * side, y + 0.1 - 0.12 * k, -2.5 + 0.25 * k)],
                   [(0.0, 0.0), (0.8, 0.0), (0.4, 0.9)], horn)
        with m.placed((0.80 * side, 0.78, 0.85)):                    # an eye under a brow
            m.lathe([(0.0, -0.30), (0.26, -0.12), (0.26, 0.12), (0.0, 0.30)], 5, f"{name} eye", smooth=False)
        m.face([(0.25 * side, 1.28, 1.35), (1.22 * side, 1.02, 1.25), (1.25 * side, 1.30, 0.05), (0.45 * side, 1.35, 0.1)],
               [(0, 0), (1, 0), (1, 1), (0, 1)], horn)
        m.tube([(0.62 * side, 0.15, 3.1), (1.7 * side, 0.35, 3.3), (2.4 * side, -0.55, 2.6), (3.1 * side, -0.75, 1.7)],
               [0.10, 0.08, 0.06, 0.0], 3, horn, tile=4.0)          # a whisker
        for z in (1.7, 2.9):
            m.tube([(0.42 * side, -0.10, z), (0.40 * side, -0.62, z + 0.05)], [0.13, 0.0], 3, "white paper")


def hung_lantern(room, x, y, z, top, watts=2600.0, scale=1.0, mesh="lanterns"):
    """A paper lantern whose middle is at y, on a cord from `top`, with its lamp, whose light
    goes through the paper."""
    m = room.mesh(mesh)
    m.shadow = False
    with m.placed((x, y, z), scale=scale):
        m.lathe([(1.35, -2.4), (2.25, -1.6), (2.65, 0.0), (2.25, 1.6), (1.35, 2.4)], 10, "paper lantern", around=2.0, whole=True)
        m.lathe([(0.0, -3.0), (1.35, -3.0), (1.35, -2.4)], 10, "iron", tile=8.0)
        m.lathe([(1.35, 2.4), (1.35, 3.0), (0.0, 3.2)], 10, "iron", tile=8.0)
        m.lathe([(0.0, -4.6), (0.35, -4.4), (0.12, -3.0)], 4, "red lacquer", tile=8.0)
    m.box(x - 0.12, x + 0.12, y + 3.0 * scale, top, z - 0.12, z + 0.12, "iron", faces="nsew", step=40.0)
    if watts:
        room.lamp(f"lantern {x:g} {z:g}", (x, y, z), watts, WARM, size=2.0)


def gate(room):
    """The great gate in the south, a straw rope with paper streamers over it."""
    m = room.mesh("great gate")
    back = opening(m, "s", SOUTH, -13.0, 13.0, 0.0, 27.0, 3.0, "timber", tile=16.0)
    picture(m, "s", back, -13.0, -0.1, 0.0, 27.0, "great gate")
    picture(m, "s", back, 0.1, 13.0, 0.0, 27.0, "great gate")
    m.box(-0.1, 0.1, 0.0, 27.0, back - 0.4, back, "iron", tile=8.0, faces="ewn", step=9.0)
    for side in (-1, 1):
        with m.placed((15.0 * side, 0.0, SOUTH - 2.2)):
            m.lathe([(2.9, 0.0), (2.9, 1.8), (1.75, 2.45)], 8, "dressed stone", tile=8.0, smooth=False, turn=22.5)
            m.lathe([(1.9, 2.4), (1.85, 12.0), (1.8, 22.0), (1.75, 31.0)], 10, "red lacquer", around=2.0, tile=8.0)
    m.box(-19.0, 19.0, 27.4, 29.4, SOUTH - 3.0, SOUTH - 1.4, "red lacquer", tile=8.0, step=10.0)
    m.box(-21.0, 21.0, 31.0, 32.6, SOUTH - 3.6, SOUTH - 0.8, "red lacquer", tile=8.0, step=10.0)
    m.box(-22.0, 22.0, 32.6, 34.2, SOUTH - 4.0, SOUTH - 0.4, "timber", tile=8.0, step=10.0)
    path, radii = [], []
    for k in range(13):
        s = k / 6 - 1
        path.append((15.0 * s, 27.6 - 3.4 * (1 - s * s), SOUTH - 4.4))
        radii.append(0.35 + 0.75 * (1 - abs(s) ** 1.5))
    m.tube(path, radii, 7, "rope", around=1.0, tile=5.0)
    for k, x in enumerate((-9.0, -3.0, 3.0, 9.0)):
        y = 27.6 - 3.4 * (1 - (x / 15.0) ** 2) - 0.8
        for j in range(4):          # a paper streamer, folded in zigzag
            left, z = x + (0.55 if j % 2 else -0.55) * (1 if k % 2 else -1), SOUTH - 4.4
            m.face([(left + 0.75, y - 1.35 * j - 1.6, z), (left - 0.75, y - 1.35 * j - 1.6, z),
                    (left - 0.75, y - 1.35 * j, z), (left + 0.75, y - 1.35 * j, z)], None, "white paper")
    # offering casks, stacked in the corner
    m = room.mesh("casks")
    rng = random.Random(362)
    for x, y, z in ((-31.0, 0, 79.4), (-25.6, 0, 79.6), (-31.2, 0, 74.0), (-28.2, 5.2, 79.3), (30.8, 0, 79.4), (30.6, 0, 73.8)):
        with m.placed((x, y, z), yaw=rng.uniform(-60, 60)):
            m.lathe([(2.25, 0.0), (2.6, 1.4), (2.6, 3.8), (2.25, 5.2)], 9, "cask", around=1.0, whole=True)
            m.lathe([(2.25, 5.2), (0.0, 5.2)], 9, "boards", tile=8.0, smooth=False)


def gold_doors(room):
    """The Lantern Corridor's sliding doors, in the west wall: the gold wing begins there."""
    m = room.mesh("gold doors")
    low, high = GOLD_DOORS
    middle = (low + high) / 2
    back = opening(m, "w", WEST, low, high, 0.0, 20.0, 2.4, "timber")
    picture(m, "w", back, middle - 1.2, high, 0.0, 20.0, "gold leaf", whole=(0.0, 0, 0.56, 1))
    picture(m, "w", back + 0.5, low, middle + 0.4, 0.0, 20.0, "gold leaf", whole=(0.48, 0, 1.0, 1))
    for z in (low, high):
        with m.placed((WEST + 1.6, 0.0, z)):
            m.lathe([(1.7, 0.0), (1.7, 1.4), (1.05, 1.95)], 8, "dressed stone", tile=8.0, smooth=False, turn=22.5)
            m.lathe([(1.15, 1.9), (1.1, 11.0), (1.05, 22.6)], 10, "red lacquer", around=1.0, tile=8.0)
    m.box(WEST + 1.0, WEST + 2.2, 20.2, 21.6, low - 3.4, high + 3.4, "red lacquer", tile=8.0, step=9.0)
    m.box(WEST + 0.8, WEST + 2.8, 22.6, 24.6, low - 4.6, high + 4.6, "red lacquer", tile=8.0, step=9.0)
    m.box(WEST + 0.6, WEST + 3.2, 24.6, 25.6, low - 5.2, high + 5.2, "gilt", tile=8.0, step=9.0)
    for z in (low - 3.0, high + 3.0):
        hung_lantern(room, WEST + 4.6, 16.4, z, 22.8, watts=900.0, scale=0.72)
        m.box(WEST + 2.8, WEST + 5.0, 22.8, 23.4, z - 0.3, z + 0.3, "iron", tile=8.0)


def lift(room):
    """The lantern lift: a cage of timber in its shaft, its lantern dark."""
    m = room.mesh("lantern lift")
    low, high = LIFT
    x0, x1 = EAST, EAST + 13.0
    m.wall("n", low, x0, x1, 0.0, 46.0, "plaster", tile=32.0, tint=(0.5, 0.48, 0.46))
    m.wall("s", high, x0, x1, 0.0, 46.0, "plaster", tile=32.0, tint=(0.5, 0.48, 0.46))
    m.wall("e", x1, low, high, 0.0, 46.0, "plaster", tile=32.0, tint=(0.5, 0.48, 0.46))
    m.floor(0.0, x0, x1, low, high, "dressed stone", tile=12.0)
    m.floor(46.0, x0, x1, low, high, "dark", under=True)
    for z in (low - 0.6, high + 0.6):
        m.box(EAST - 1.8, EAST + 0.6, 0.0, 26.0, z - 1.1, z + 1.1, "red lacquer", tile=8.0, faces="nsewt", step=9.0)
    m.box(EAST - 2.4, EAST + 0.8, 26.0, 28.4, low - 3.0, high + 3.0, "timber", faces="nsewtb", step=9.0)
    # the cage
    a, b, c, d = x0 + 1.4, x1 - 1.4, low + 1.6, high - 1.6
    m.box(a, b, 0.0, 0.9, c, d, "boards", tile=8.0, faces="wt")
    m.box(a - 0.4, b + 0.4, 16.9, 18.5, c - 0.4, d + 0.4, "timber", tile=8.0, faces="nswtb")
    for x in (a, b):
        for z in (c, d):
            m.box(x - 0.45, x + 0.45, 0.9, 16.9, z - 0.45, z + 0.45, "timber", tile=8.0, faces="nsw")
    for k in range(1, 7):           # its slats: the back, and the sides
        z = c + (d - c) * k / 7
        m.box(b - 0.15, b + 0.15, 0.9, 16.9, z - 0.2, z + 0.2, "timber", tile=8.0, faces="nsw")
        if k < 5:
            x = a + (b - a) * k / 5
            for z in (c, d):
                m.box(x - 0.2, x + 0.2, 0.9, 16.9, z - 0.15, z + 0.15, "timber", tile=8.0, faces="nsw")
    for z in (c, d):
        m.box(a, b, 7.0, 7.7, z - 0.25, z + 0.25, "timber", tile=8.0, faces="nst")
    m.box(b - 0.25, b + 0.25, 7.0, 7.7, c, d, "timber", tile=8.0, faces="wt")
    middle = (low + high) / 2
    for z in (middle - 2.0, middle + 2.0):
        m.box((a + b) / 2 - 0.2, (a + b) / 2 + 0.2, 18.5, 46.0, z - 0.2, z + 0.2, "rope", tile=4.0, faces="nsw", step=14.0)
    with m.placed(((a + b) / 2, 12.2, middle)):
        m.lathe([(1.35, -2.4), (2.25, -1.6), (2.65, 0.0), (2.25, 1.6), (1.35, 2.4)], 10, "cask", around=2.0, whole=True)
        m.lathe([(1.35, -3.0), (1.35, -2.4)], 10, "iron", tile=8.0)
        m.lathe([(1.35, 2.4), (1.35, 3.0), (0.0, 3.2)], 10, "iron", tile=8.0)
        m.box(-0.12, 0.12, 3.1, 4.7, -0.12, 0.12, "iron", faces="nsew")
    room.lamp("lift, a little light", (EAST + 1.0, 21.0, middle), 420.0, MOON, size=2.0)


def spring(room):
    """The healing spring beside the stair: water out of the wall into a stone basin."""
    m = room.mesh("spring")
    x0, x1, z0, z1 = WEST, -22.0, NORTH, -62.0
    m.box(x0, x1, 0.0, 3.4, z1 - 1.6, z1, "dressed stone", tile=12.0, faces="nst")
    m.box(x1 - 1.4, x1, 0.0, 3.4, z0, z1 - 1.6, "dressed stone", tile=12.0, faces="wt")
    m.floor(2.6, x0, x1 - 1.4, z0, z1 - 1.6, "spring water", tile=9.0, step=5.0)
    # the spout: a slab of stone with a lip, and the fall
    middle = (x0 + x1) / 2
    m.box(middle - 3.6, middle + 3.6, 2.6, 17.0, z0, z0 + 1.6, "dressed stone", tile=12.0, faces="ewst", step=8.0)
    m.box(middle - 2.0, middle + 2.0, 12.6, 14.0, z0 + 1.6, z0 + 3.4, "dressed stone", tile=12.0, faces="ewstb")
    m.wall("n", z0 + 3.0, middle - 1.6, middle + 1.6, 2.6, 13.0, "spring water", tile=9.0, step=5.0)
    with m.placed((middle, 20.4, z0 + 1.2)):
        m.roundel(2.7, 14, "medallion")
        with m.placed(pitch=90.0):
            m.lathe([(3.2, -1.6), (3.2, 0.0), (2.6, 0.1)], 14, "gilt", around=3.0, tile=8.0, smooth=False)
    room.lamp("spring", (middle, 8.0, -65.0), 1100.0, TEAL, size=2.5)
    with m.placed((-24.6, 0.0, -57.6)):
        lantern_of_stone(room, m, 0.8)
    room.lamp("spring lantern", (-24.6, 7.4, -57.6), 700.0, WARM, size=1.2)
    # opposite, on the other side of the stair, incense before a hanging picture
    with m.placed((29.0, 0.0, -67.0)):
        m.box(-5.0, 5.0, 5.4, 6.2, -2.4, 2.4, "red lacquer", tile=8.0)
        for x in (-4.4, 4.4):
            for z in (-1.8, 1.8):
                m.box(x - 0.35, x + 0.35, 0.0, 5.4, z - 0.35, z + 0.35, "red lacquer", tile=8.0, faces="nsew")
        with m.placed((0.0, 6.2, 0.0)):
            m.lathe([(0.7, 0.0), (1.6, 0.8), (1.5, 2.0), (1.1, 1.7), (0.0, 1.6)], 8, "gilt", tile=8.0)
        for x in (-3.4, 3.4):
            with m.placed((x, 6.2, 0.0)):
                m.lathe([(0.6, 0.0), (0.18, 0.6), (0.18, 2.6), (0.5, 3.0), (0.0, 3.0)], 5, "gilt", tile=8.0)
                m.lathe([(0.24, 3.0), (0.24, 4.2), (0.0, 5.2)], 5, "paper lantern", tile=8.0)
            room.lamp(f"candle {29 + x:g}", (29.0 + x, 12.0, -66.6), 330.0, WARM, size=0.6)
    hanging(m, "n", NORTH, 29.0, 4.2, 14.0, 28.0, "scroll")


def wing(room):
    """The east wing: old boards in the moonlight, silver doors, and the garden's round gate."""
    m = room.mesh("wing floor")
    e = WING_END
    patches = [(c - 7.0, c + 7.0, -53.0, -33.0) for c in WINDOWS]
    m.wall("e", EAST, WING_N, WING_S, 0.0, WING_Y, "dressed stone", tile=12.0)
    m.floor(WING_Y, EAST, 39.0, WING_N, WING_S, "dressed stone", tile=12.0)
    m.floor(WING_Y, 39.0, e, WING_N, WING_S, "boards", tile=24.0, holes=patches, turn=True)
    for x0, x1, z0, z1 in patches:
        xs = [(x0 + 4.4 + 4.8 * k, x0 + 4.8 + 4.8 * k) for k in range(2)]
        zs = [(z0 + 6.4 + 6.8 * k, z0 + 6.8 + 6.8 * k) for k in range(2)]
        bars = [(a, b, z0, z1) for a, b in xs] + [(x0, x1, a, b) for a, b in zs]
        across, down = [x0, *(v for x in xs for v in x), x1], [z0, *(v for z in zs for v in z), z1]
        panes = [(a, b, c, d) for a, b in zip(across[::2], across[1::2]) for c, d in zip(down[::2], down[1::2])]
        m.floor(WING_Y, x0, x1, z0, z1, "moonlit boards", tile=24.0, holes=bars, turn=True)
        m.floor(WING_Y, x0, x1, z0, z1, "boards", tile=24.0, holes=panes, turn=True)

    walls, trim, beams = room.mesh("wing walls"), room.mesh("wing timbers"), room.mesh("moonbeams")
    beams.air = True
    top = WING_TOP
    openings = [(c - 7.0, c + 7.0, 9.5, 29.5) for c in WINDOWS]
    walls.wall("n", WING_N, EAST, e, 0.0, top, "plaster", tile=32.0, holes=openings, also=BAYS)
    for low, high, y0, y1 in openings:
        back = opening(trim, "n", WING_N, low, high, y0, y1, 1.4, "timber")
        picture(walls, "n", back, low, high, y0, y1, "window")
        rail(trim, "n", WING_N, low - 1.0, high + 1.0, y0 - 1.2, y0, 1.2)
        middle = (low + high) / 2
        room.panel(f"moon {middle:g}", (middle, 20.0, WING_N + 1.0), (middle, 3.0, -36.0), 13.0, 18.0, 3400.0, MOON)
        for x in cuts(low + 1.0, high - 1.0, 6.0):      # its light in the air, down to the boards
            beams.face([(x, y0, WING_N), (x, WING_Y, -53.0), (x, WING_Y, -33.0), (x, y1, WING_N)],
                       [(0.0, 1.0), (0.0, 0.0), (1.0, 0.0), (1.0, 1.0)], "moonbeam")
    doors = [(60.0, 80.0), (108.0, 128.0)]
    walls.wall("s", WING_S, EAST, e, 0.0, top, "plaster", tile=32.0, holes=[(a, b, WING_Y, 21.5) for a, b in doors], also=BAYS)
    for k, (a, b) in enumerate(doors):
        back = opening(trim, "s", WING_S, a, b, WING_Y, 21.5, 1.6, "timber")
        middle = (a + b) / 2
        flip = (1.0, 0, 0.44, 1), (0.52, 0, 0.0, 1)         # they lap, so that nothing shows between them
        plain = (0.0, 0, 0.56, 1), (0.48, 0, 1.0, 1)
        left, right = flip if k else plain
        picture(walls, "s", back, middle - 1.2, b, WING_Y, 21.5, "silver leaf", whole=left)
        picture(walls, "s", back - 0.4, a, middle + 0.4, WING_Y, 21.5, "silver leaf", whole=right)
        rail(trim, "s", WING_S, a - 1.0, b + 1.0, 21.5, 23.0, 1.3)
    posts = BAYS[1:-1]
    for looking, at in (("n", WING_N), ("s", WING_S)):
        for x in (*posts, e - 1.3):
            post(trim, looking, at, x, WING_Y, top)
        for a, b in zip((39.0, *posts), (*posts, e - 1.3)):
            rail(trim, looking, at, a + 1.3, b - 1.3, 31.0, 32.6)
            if looking == "n" or not any(a < d[0] < b for d in doors):
                rail(trim, looking, at, a + 1.3, b - 1.3, WING_Y, 3.6, 0.6)
    hanging(trim, "s", WING_S, 48.5, 4.6, 9.0, 24.0, "scroll")
    hanging(trim, "s", WING_S, 94.0, 4.6, 8.0, 27.0, "banner")
    walls.wall("w", 39.0, WING_N, WING_S, 34.0, top, "plaster", tile=32.0)

    # the mouth of the wing: two posts and a great beam
    for low, high in ((WING_N, WING_N + 1.6), (WING_S - 1.6, WING_S)):
        trim.box(EAST - 1.0, 39.6, 0.0, 34.0, low, high, "red lacquer", tile=8.0, faces="nsew", step=9.0)
    trim.box(EAST - 1.4, 40.0, 30.4, 34.0, WING_N + 1.6, WING_S - 1.6, "timber", faces="ewb", step=9.0)

    m = room.mesh("wing ceiling")
    m.floor(top, 39.0, e, WING_N, WING_S, "boards", step=13.0, under=True)
    for x in posts:
        m.box(x - 1.3, x + 1.3, top - 3.4, top, WING_N, WING_S, "timber", faces="ewb", step=9.0)
        for z in (WING_N + 5.0, WING_S - 5.0):
            m.box(x - 1.0, x + 1.0, top - 6.0, top - 3.4, *sorted((z, WING_N if z < -36 else WING_S)), "timber", faces="nsewb")
    m.box(39.0, e, top - 1.4, top, -37.0, -35.0, "timber", faces="nsb", step=12.0)

    # the round gate of the Koi Garden
    m = room.mesh("moon gate")
    with m.placed((e, 14.6, -36.0), yaw=-90.0):
        m.round_hole(-26.0, 26.0, WING_Y - 14.6, top - 14.6, 12.0, 28, "plaster", tile=32.0)
        with m.placed(pitch=90.0):
            m.lathe([(14.2, 0.0), (14.2, 0.9), (12.0, 0.9), (12.0, -4.0)], 28, "dressed stone", around=8.0, tile=12.0, smooth=False)
        m.sheet((0.0, 0.0, -4.0), (1, 0, 0), (0, 1, 0), [-13.0, 0.0, 13.0], [-13.0, 0.0, 13.0], "garden", whole=(0, 0, 1, 1))
    m.box(e - 4.0, e, WING_Y, WING_Y + 1.0, -46.0, -26.0, "dressed stone", tile=12.0, faces="nswt")
    room.panel("garden moonlight", (e - 1.0, 14.0, -36.0), (90.0, 4.0, -36.0), 18.0, 18.0, 5200.0, (0.42, 0.72, 1.0))
    for z in (-52.0, -20.0):
        with m.placed((e - 4.6, WING_Y, z)):
            lantern_of_stone(room, m, 0.95)
        room.lamp(f"garden gate {z:g}", (e - 7.0, WING_Y + 8.8, z), 900.0, WARM, size=1.2)


def lights(room):
    for z in (49.0, 23.0, -3.0, -29.0):
        for x in (-ROW, ROW):
            hung_lantern(room, x, 30.4, z, 38.6)
    for z in (-52.0, -36.0, -20.0):
        hung_lantern(room, EAST + 1.4, 26.4, z, 30.4, watts=700.0, scale=0.7)
    for x in (58.0, 106.0):
        hung_lantern(room, x, 29.4, -17.0, WING_TOP - 3.4, watts=1300.0, scale=0.85)
    for side in (-1, 1):
        room.lamp(f"stair lantern {side}", (18.6 * side, 11.6, -49.0), 1200.0, WARM, size=1.0)
        room.lamp(f"seal door {side}", (13.0 * side, 15.0, -61.0), 2100.0, WARM, size=2.0)
    room.lamp("medallion over the door", (0.0, 38.0, -62.0), 1500.0, WARM, size=2.0)
    room.lamp("gate", (0.0, 23.0, 72.0), 2600.0, WARM, size=2.0)
    # what no lamp reaches is dim, not black
    for name, at, watts in (("nave south", (0.0, 30.0, 45.0), 5000.0), ("nave north", (0.0, 30.0, -20.0), 5000.0)):
        room.lamp(f"dim light, {name}", at, watts, (0.62, 0.66, 1.0), size=12.0, shadow=False)
    room.lamp("dim light, wing", (85.0, 26.0, -36.0), 4200.0, (0.45, 0.60, 1.0), size=12.0, shadow=False)


def plan(room):
    """Where the player walks, what there is to touch, and where they come in."""
    solid = [(side * ROW - 3.0, side * ROW + 3.0, z - 3.0, z + 3.0) for z in COLUMNS for side in (-1, 1)]
    solid += [(side * ROW - 4.2, side * ROW + 4.2, DRAGONS - 4.2, DRAGONS + 4.2) for side in (-1, 1)]
    solid += [(-34.6, -22.6, 71.0, 83.0), (27.6, 34.6, 71.0, 83.0)]                 # the casks
    solid += [(-27.0, -22.2, -60.0, -55.2), (23.2, EAST, -70.0, -64.0)]            # the spring's lantern, the table
    solid += [(-22.0, -20.0, NORTH, -46.5), (20.0, 22.0, NORTH, -46.5)]            # the stair's sides
    solid += [(WING_END - 7.4, WING_END, z - 3.0, z + 3.0) for z in (-52.0, -20.0)]
    room.walk([
        (-20.0, 20.0, NORTH + 2.4, DAIS_EDGE, DAIS),
        (-20.0, 20.0, DAIS_EDGE, -48.0, (DAIS, 0.0), "z"),
        (WEST, -20.0, -62.0, -46.5, 0.0),
        (20.0, EAST, NORTH, -46.5, 0.0),
        (WEST + 0.8, 35.0, -48.0, SOUTH - 1.0, 0.0),
        (35.0, 37.0, WING_N + 1.6, WING_S - 1.6, (0.0, WING_Y), "x"),
        (37.0, WING_END - 1.0, WING_N + 1.0, WING_S - 1.0, WING_Y),
    ], solid)
    room.touch(4000, -11.0, 11.0, 0.0, 24.0, SOUTH - 0.6, SOUTH + 6.0)
    room.touch(4600, WEST - 6.0, WEST + 0.4, 0.0, 20.0, GOLD_DOORS[0] + 1.0, GOLD_DOORS[1] - 1.0)
    room.touch(4601, WING_END - 0.6, WING_END + 6.0, WING_Y, 26.0, -46.0, -26.0)
    room.touch(4602, -11.0, 11.0, DAIS, 28.0, NORTH - 5.0, NORTH + 1.8)
    room.touch(4603, EAST - 0.6, EAST + 8.0, 0.0, 20.0, LIFT[0] + 1.0, LIFT[1] - 1.0)
    room.touch(4604, -34.0, -28.0, 0.0, 14.0, -70.0, -62.4)
    room.start(0.0, 0.0, 52.0, 180.0)
    room.camera("view from the gate", (0.0, 24.0, 78.0), (0.0, 13.0, 20.0))


def main(pictures, out):
    room = Room(pictures, KINDS)
    for part in (floors, frame, nave_walls, seal_door, gate, gold_doors, lift, spring, wing, lights, plan):
        part(room)
    for name, side in (("gold", -1), ("silver", 1)):
        m = room.mesh(f"{name} dragon")
        with m.placed((ROW * side, 0.0, DRAGONS)):
            dragon(m, -side, name)
    room.save(out)
    print(f"wrote {out}: {sum(len(m.points) for m in room.meshes.values())} points, "
          f"{sum(len(m.faces) for m in room.meshes.values())} faces in {len(room.meshes)} objects")


if __name__ == "__main__":
    main(*(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]))
