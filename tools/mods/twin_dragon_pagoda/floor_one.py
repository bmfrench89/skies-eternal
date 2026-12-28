"""The other rooms of the Twin Dragon Pagoda's first floor (docs/twin-dragon-pagoda.md's 1B to 1H,
rooms 362c to 362i), as Blender scenes:

    blender -b --python floor_one.py -- ROOM PICTURES OUT.blend

ROOM is the room's letter, and PICTURES where floor_one_textures.py put its pictures.
build_rooms.py runs both, and turns the scene into the room's file. To change a room by hand,
open its .blend, and give the saved one to build_rooms.py.

  c  the Lantern Corridor: a gallery that steps up to the Gold Shrine's sealed doors. In four
     niches stand stone lanterns under the scrolls of the year; the script lights them.
  d  the Gold Shrine: the Thunder Oni's drums stand in a ring behind the altar.
  e  the storeroom: crates and jars, and a festival dragon put away among them.
  f  the Koi Garden, open to the night: a pool under a red bridge, a cherry tree, a waterfall
     with a hollow behind it.
  g  the Silver Shrine: a round hall, the moon in through its roof, the Mirror Maiden's mirror.
  h  the Hidden Grotto behind the waterfall.
  i  the stair hall, past the Twin Seal Door.
"""

import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import encounters  # noqa: E402
from gen_rooms import (  # noqa: E402
    ALTAR_SCALE, CHARMS, DOOR_SEAL, LAMPS, LAMPS_GLOW, LANTERN, LANTERN_GLOW, LID_GLOW, LID_OPEN, LID_SHUT,
    SCALE_GLOW)
from kit import Room, UP, WHITE, add, cuts, mul  # noqa: E402
from parts import (  # noqa: E402
    MOON, TEAL, WARM, bale, bamboo, bays, boulder, chest, column, crate, doorway, dragon, dragon_head, drum, hanging,
    hung_lantern,
    jar, lantern_of_stone, opening, own, picture, pool, post, rail, shine, tree, tuft)

# A material: its picture (or colour), how brightly it glows, if it does, and "additive" or "cut".
KINDS = {
    "flagstones": ("flags", None), "aisle stone": ("aisle", None), "dressed stone": ("curb", None),
    "plaster": ("plaster", None), "timber": ("timber", None), "boards": ("boards", None),
    "moonlit boards": ("moonboards", 0.30), "red lacquer": ("lacquer", None), "coffers": ("coffer", None),
    "gilt": ("gilt", None), "iron": ("iron", None), "rope": ("rope", None), "cask": ("cask", None),
    "gold seal": ("sealgold", None), "silver seal": ("sealsilver", None), "gold leaf": ("goldleaf", None),
    "silver leaf": ("silverleaf", None), "medallion": ("medal", None), "banner": ("banner", None),
    "scroll": ("scroll", None), "gold scales": ("goldscales", None), "silver scales": ("silverscales", None),
    "window": ("window", 0.75), "paper lantern": ("lantern", 1.0), "dark lantern": ("lantern", None),
    "lit paper": ("paper", 1.0), "dark paper": ("paper", None), "moonbeam": ("beam", 1.0, "additive"),
    "spring water": ("water", 0.30), "white paper": ((0.72, 0.70, 0.64), None), "cloth": ("white", None),
    "dark": ((0.004, 0.004, 0.006), None),
    "gold eye": ((1.0, 0.42, 0.05), 1.0), "silver eye": ((0.35, 0.75, 1.0), 1.0), "inlay": ("inlay", None),
    "year": ("year", None), "flame": ("flame", 1.0, "additive"), "glow": ("halo", 1.0, "additive"),
    "charm": ("charm", None), "shoji": ("shoji", 0.85), "drum skin": ("drum", None), "mirror": ("mirror", 0.9),
    "glaze": ("glaze", None), "crate": ("crate", None), "straw": ("straw", None), "moss": ("moss", None),
    "gravel": ("gravel", None), "stone": ("stone", None), "cave rock": ("cave", None),
    "falling water": ("fall", 0.8, "additive"),
    "foam": ("foam", 0.9, "additive"), "pool": ("pond", 0.55), "koi": ("koi", None, "cut"),
    "leaves": ("leaves", None, "cut"), "blades": ("blades", None, "cut"), "bark": ("bark", None),
    "bamboo": ("curb", None), "roof tiles": ("rooftile", None), "night": ("white", 1.0), "moon": ("moon", 1.0),
    "star": ("star", 1.0, "additive"), "crystal": ((0.16, 0.72, 0.74), 1.0),
    "pale crystal": ((0.55, 0.95, 0.95), 1.0),
}
FIRE = (0.80, 0.42, 0.14)           # a lit lantern's glow, as it is added
COOL = (0.66, 0.78, 1.0)            # the tint of stone in the silver wing

def dim(room, name, at, watts, colour, size=12.0):
    """What no lamp reaches is dim, not black."""
    room.lamp(f"dim light, {name}", at, watts, colour, size=size, shadow=False)


def scale_on_its_stand(room, at, yaw, gold):
    """A dragon's scale as long as an arm, on a stand of the altar, until it is won."""
    m = own(room, "scale", ALTAR_SCALE)
    skin, tint, shade = (("gilt", (1.0, 0.72, 0.28), (1.5, 1.35, 1.1)) if gold else
                         ("cloth", (0.60, 0.80, 1.0), (0.70, 0.82, 1.0)))
    with m.placed(at, yaw=yaw):
        for side in (0.0, 180.0):
            with m.placed(yaw=side):
                rim = [(0.0, 0.2), (1.5, 1.4), (1.9, 3.0), (1.2, 4.6), (0.0, 5.6), (-1.2, 4.6), (-1.9, 3.0),
                       (-1.5, 1.4)]
                for (ax, ay), (bx, by) in zip(rim, rim[1:] + rim[:1]):    # ridged from its middle, darker at the rim
                    m.face([(0.0, 2.5, 0.6), (ax, ay, 0.0), (bx, by, 0.0)],
                           [(0.0, 0.0), (ax / 8, ay / 8), (bx / 8, by / 8)], skin,
                           [shade, mul(shade, 0.34), mul(shade, 0.46)])
    m = own(room, "glow of the scale", SCALE_GLOW)
    with m.placed(at, yaw=yaw):
        shine(m, (0.0, 2.9, 0.0), 5.2, mul(tint, 0.55))
        shine(m, (0.0, 2.9, 0.0), 5.2, mul(tint, 0.55), yaw=90.0)


def charms(room, at, yaw=0.0):
    """The paper charms that keep a chest shut until the altar's guardian fell."""
    m = own(room, "charms", CHARMS)
    with m.placed(at, yaw=yaw):
        for x, roll in ((-2.2, 14.0), (0.0, -6.0), (2.2, 9.0)):
            with m.placed((x, 3.0, 3.05), roll=roll):
                m.sheet((-0.95, -1.9, 0.0), (1, 0, 0), UP, [0.0, 1.9], [0.0, 3.8], "charm", whole=(0, 0, 1, 1))


# --- 1B, the Lantern Corridor -------------------------------------------------------------------------

C_EAST, C_WEST, C_HALF, C_TOP = 62.0, -102.0, 20.0, 42.0
C_STEP, C_RISE = (-29.0, -20.0), 4.5
# The niches, in the order of the year: (looking, middle, floor).
YEAR = (("n", 6.0, 0.0), ("s", -50.0, C_RISE), ("s", 22.0, 0.0), ("n", -70.0, C_RISE))
STORE = 36.0


def niche(room, n):
    """The niche of season n: its stone lantern, its scroll, and what is lit once the script says so."""
    looking, x, y = YEAR[n]
    way = -1 if looking == "n" else 1
    wall = way * C_HALF
    m = room.mesh("niches")
    back = opening(m, looking, wall, x - 8.0, x + 8.0, y, y + 24.0, 11.0, "plaster", tile=32.0, sill=False)
    m.floor(y, x - 8.0, x + 8.0, *sorted((wall, back)), "dressed stone", tile=12.0)
    picture(m, looking, back, x - 8.0, x + 8.0, y, y + 24.0, "gold leaf")
    trim = room.mesh("timbers")
    for side in (-1, 1):
        post(trim, looking, wall, x + 9.0 * side, y, y + 25.6, half=1.0, deep=1.6, material="red lacquer")
    rail(trim, looking, wall, x - 11.0, x + 11.0, y + 25.6, y + 27.4, 2.0, "red lacquer", tile=8.0)
    # the scroll of the season on the back wall
    off = -way
    m.wall(looking, back + 0.35 * off, x - 4.2, x + 4.2, y + 8.0, y + 22.4, "year",
           whole=(n / 4 + 0.004, 0, (n + 1) / 4 - 0.004, 1), step=8.0)
    for h in (7.6, 22.4):
        z = sorted((back + 0.1 * off, back + 0.8 * off))
        m.box(x - 5.0, x + 5.0, y + h, y + h + 0.6, *z, "gilt", tile=8.0, faces="nsewtb")
    place = (x, y, wall + 5.0 * way)
    with m.placed(place):
        lantern_of_stone(room, m, 1.05, lit=False)
    # its light: the paper, the glow round it, and what falls on the floor and on the scroll
    lit = own(room, f"lantern {n + 1} lit", LANTERN + n)
    lit.air = True                      # it must not light the bake: it is dark until the script says so
    with lit.placed(place):
        lit.box(-1.46, 1.46, 7.95, 11.25, -1.46, 1.46, "lit paper", faces="nsew", whole=(0, 0, 1, 1), grain=False)
    lit = own(room, f"glow of lantern {n + 1}", LANTERN_GLOW + n)
    lit.air = True
    shine(lit, add(place, (0.0, 9.6, 2.2 * off)), 9.0, FIRE, yaw=0.0 if off > 0 else 180.0)
    pool(lit, x, y, wall + 1.5 * off, 13.0, mul(FIRE, 0.75))
    shine(lit, (x, y + 13.0, back + 0.55 * off), 11.0, mul(FIRE, 0.55), yaw=0.0 if off > 0 else 180.0)


def corridor(room):
    m = room.mesh("floor")
    s0, s1 = C_STEP
    m.floor(0.0, s1, C_EAST, -C_HALF, C_HALF, "boards", tile=24.0, holes=[(s1, C_EAST, -6.0, 6.0)])
    m.floor(0.0, s1, C_EAST, -6.0, 6.0, "aisle stone", tile=12.0)
    m.floor(C_RISE, C_WEST, s0, -C_HALF, C_HALF, "boards", tile=24.0, holes=[(C_WEST, s0, -6.0, 6.0)])
    m.floor(C_RISE, C_WEST, s0, -6.0, 6.0, "aisle stone", tile=12.0)
    for k in range(3):
        x, y = s1 - 3.0 * k, 1.5 * (k + 1)
        m.wall("w", x, -C_HALF, C_HALF, y - 1.5, y, "dressed stone", tile=12.0)
        m.floor(y, x - 3.0, x, -C_HALF, C_HALF, "dressed stone", tile=12.0)

    m, trim = room.mesh("walls"), room.mesh("timbers")
    niches = {looking: [(x - 8.0, x + 8.0, y, y + 24.0) for look, x, y in YEAR if look == looking]
              for looking in "ns"}
    north = [*niches["n"], (STORE - 7.0, STORE + 7.0, 0.0, 19.0)]
    m.wall("n", -C_HALF, C_WEST, C_EAST, 0.0, C_TOP, "plaster", tile=32.0, holes=north)
    m.wall("s", C_HALF, C_WEST, C_EAST, 0.0, C_TOP, "plaster", tile=32.0, holes=niches["s"])
    m.wall("w", C_WEST, -C_HALF, C_HALF, C_RISE, C_TOP, "plaster", tile=32.0,
           holes=[(-11.0, 11.0, C_RISE, C_RISE + 24.0)])
    m.wall("e", C_EAST, -C_HALF, C_HALF, 0.0, C_TOP, "plaster", tile=32.0, holes=[(-10.0, 10.0, 0.0, 20.0)])
    for looking, at, low, high in (("n", -C_HALF, (-5.6, 16.5, 26.0, 46.0, C_EAST - 1.3),
                                    (C_WEST + 1.3, -84.0, -57.0, -44.0, -31.0)),
                                   ("s", C_HALF, (-18.4, 0.0, 10.0, 34.0, 48.0, C_EAST - 1.3),
                                    (C_WEST + 1.3, -84.0, -66.0, -36.5, -31.0))):
        holes = [(x - 9.9, x + 9.9) for look, x, _ in YEAR if look == looking]
        holes += [(STORE - 8.0, STORE + 8.0)] if looking == "n" else []
        bays(trim, looking, at, low, 39.0, doors=holes)
        bays(trim, looking, at, high, 39.0, doors=holes, base=C_RISE)
    post(trim, "n", -C_HALF, -18.4, 0.0, 39.0)

    m = room.mesh("ceiling")
    m.floor(C_TOP, C_WEST, C_EAST, -C_HALF, C_HALF, "boards", step=13.0, under=True, tile=24.0)
    places = (48.0, 28.0, 8.0, -12.0, -36.0, -56.0, -76.0, -94.0)
    for x in places:
        trim.box(x - 1.5, x + 1.5, 38.6, C_TOP, -C_HALF, C_HALF, "timber", faces="ewb", step=10.0)
    # paper lanterns under the beams: dark, until the four of the year burn
    lit, glow = own(room, "lamps overhead", LAMPS), own(room, "glow of the lamps overhead", LAMPS_GLOW)
    lit.air = glow.air = True
    dark = room.mesh("dark lamps")
    for x in places:
        for z in (-9.0, 9.0):
            y = 30.0 if x > -24.0 else 32.0
            for n, m in enumerate((dark, lit)):
                skin = "paper lantern" if n else "dark lantern"
                with m.placed((x, y, z), scale=0.92 + 0.02 * n):
                    m.lathe([(1.35, -2.4), (2.25, -1.6), (2.65, 0.0), (2.25, 1.6), (1.35, 2.4)], 8, skin, around=2.0,
                            whole=True)
                    if not n:
                        m.lathe([(0.0, -3.0), (1.35, -3.0), (1.35, -2.4)], 8, "iron", tile=8.0)
                        m.lathe([(1.35, 2.4), (1.35, 3.0), (0.0, 3.2)], 8, "iron", tile=8.0)
            dark.box(x - 0.12, x + 0.12, y + 2.9, 38.6, z - 0.12, z + 0.12, "iron", faces="nsew", step=40.0)
            pool(glow, x, C_RISE if x < -29.0 else 0.0, z, 12.0, mul(FIRE, 0.42))
            for yaw in (0.0, 90.0, 180.0, 270.0):
                shine(glow, (x, y, z), 5.0, mul(FIRE, 0.42), yaw=yaw)

    doorway(room.mesh("gold doors"), "e", C_EAST, 0.0, 10.0, 0.0, 20.0, "gold leaf")
    doorway(room.mesh("store door"), "n", -C_HALF, STORE, 7.0, 0.0, 19.0, "boards", frame="timber", crown=False)
    for x in (STORE - 9.6, STORE + 9.6):
        hung_lantern(room, x, 16.0, -C_HALF + 3.0, 22.0, watts=0, scale=0.6)
        room.mesh("lanterns").box(x - 0.3, x + 0.3, 22.0, 22.6, -C_HALF, -C_HALF + 3.6, "iron", tile=8.0)
    # the Gold Shrine's doors, a rope with charms across them until the year burns
    m = room.mesh("shrine doors")
    doorway(m, "w", C_WEST, 0.0, 11.0, C_RISE, 24.0, "gold leaf")
    with m.placed((C_WEST + 0.6, C_RISE + 31.0, 0.0), yaw=90.0):
        m.roundel(3.9, 20, "medallion")
    seal = own(room, "seal", DOOR_SEAL)
    path = [(C_WEST + 3.0, C_RISE + 15.5 - 3.6 * (1 - s * s), 12.6 * s) for s in [k / 6 - 1 for k in range(13)]]
    seal.tube(path, [0.55 + 0.45 * (1 - abs(k / 6 - 1)) for k in range(13)], 7, "rope", around=1.0, tile=5.0)
    for k, z in enumerate((-8.0, -2.8, 2.8, 8.0)):
        with seal.placed((C_WEST + 3.6, C_RISE + 11.0 - 0.4 * (k in (1, 2)), z), yaw=90.0, roll=(-5, 4, -3, 6)[k]):
            seal.sheet((-1.7, -3.4, 0.0), (1, 0, 0), UP, [0.0, 3.4], [0.0, 6.8], "charm", whole=(0, 0, 1, 1))
    # the poem of the year, by the way in
    hanging(room.mesh("poem"), "s", C_HALF, 55.0, 4.2, 9.0, 25.0, "scroll")
    for n in range(4):
        niche(room, n)

    for z in (-12.6, 12.6):
        hung_lantern(room, C_EAST - 4.0, 17.0, z, 38.6, watts=1500.0, scale=0.8)
    room.lamp("shrine door", (C_WEST + 14.0, 26.0, 0.0), 1500.0, WARM, size=2.0)
    room.lamp("store door", (STORE, 17.0, -13.0), 520.0, WARM, size=1.2)
    dim(room, "east", (30.0, 30.0, 0.0), 5200.0, (0.62, 0.68, 1.0))
    dim(room, "middle", (-24.0, 32.0, 0.0), 4600.0, (0.62, 0.68, 1.0))
    dim(room, "west", (-72.0, 33.0, 0.0), 5200.0, (0.62, 0.68, 1.0))

    room.walk([(C_WEST + 1.0, -29.0, -C_HALF + 1.0, C_HALF - 1.0, C_RISE),
               (-29.0, -20.0, -C_HALF + 1.0, C_HALF - 1.0, (C_RISE, 0.0), "x"),
               (-20.0, C_EAST - 1.0, -C_HALF + 1.0, C_HALF - 1.0, 0.0)])
    room.touch(4000, C_EAST - 1.6, C_EAST + 6.0, 0.0, 20.0, -9.0, 9.0)
    room.touch(4600, C_WEST - 5.0, C_WEST + 1.8, C_RISE, C_RISE + 20.0, -10.0, 10.0)
    room.touch(4601, STORE - 6.0, STORE + 6.0, 0.0, 18.0, -C_HALF - 5.0, -C_HALF + 1.6)
    for n, (looking, x, y) in enumerate(YEAR):
        way = -1 if looking == "n" else 1
        room.touch(4602 + n, x - 5.0, x + 5.0, y, y + 14.0, *sorted((way * (C_HALF - 1.6), way * (C_HALF + 8.0))))
    room.touch(4606, 51.0, 59.0, 0.0, 24.0, C_HALF - 1.8, C_HALF + 4.0)
    room.start(36.0, 0.0, 0.0, 270.0)
    room.camera("view from the door", (56.0, 24.0, 6.0), (0.0, 12.0, 0.0))


# --- 1C, the Gold Shrine -------------------------------------------------------------------------------

D_EAST, D_WEST, D_HALF, D_TOP = 48.0, -66.0, 38.0, 54.0
D_DAIS, D_EDGE = 4.5, -26.0


def gold_shrine(room):
    m = room.mesh("floor")
    m.floor(0.0, D_EDGE, D_EAST, -D_HALF, D_HALF, "boards", tile=24.0, holes=[(D_EDGE, D_EAST, -12.0, 12.0)],
            turn=True)
    m.floor(0.0, D_EDGE, D_EAST, -12.0, 12.0, "aisle stone", tile=24.0)
    for k in range(3):
        x, y = D_EDGE + 9.0 - 3.0 * k, 1.5 * (k + 1)
        m.wall("w", x, -14.0, 14.0, y - 1.5, y, "dressed stone", tile=12.0)
        m.floor(y, x - 3.0, x, -14.0, 14.0, "dressed stone", tile=12.0)
    for low, high in ((-D_HALF, -16.0), (16.0, D_HALF)):
        m.wall("w", D_EDGE, low, high, 0.0, D_DAIS, "dressed stone", tile=12.0)
        m.floor(D_DAIS, D_EDGE - 3.0, D_EDGE, low, high, "dressed stone", tile=12.0)
    for side in (-1, 1):
        m.box(D_EDGE - 2.0, D_EDGE + 10.5, 0.0, 5.6, *sorted((14.0 * side, 16.0 * side)), "dressed stone", tile=12.0,
              faces="nset")
        with m.placed((D_EDGE + 8.6, 5.6, 15.0 * side)):
            lantern_of_stone(room, m, 0.75)
        room.lamp(f"stair lantern {side}", (D_EDGE + 11.6, 13.4, 13.0 * side), 1100.0, WARM, size=1.0)
    m.floor(D_DAIS, D_WEST, D_EDGE - 3.0, -D_HALF, D_HALF, "boards", tile=24.0)
    m.floor(D_DAIS, D_EDGE - 3.0, D_EDGE, -16.0, 16.0, "dressed stone", tile=12.0)

    walls, trim = room.mesh("walls"), room.mesh("timbers")
    screens = [(-20.0, -4.0), (0.0, 16.0), (20.0, 36.0)]
    for looking, at in (("n", -D_HALF), ("s", D_HALF)):
        walls.wall(looking, at, D_WEST, D_EAST, 0.0, D_TOP, "plaster", tile=32.0,
                   holes=[(a, b, 5.0, 29.0) for a, b in screens])
        for a, b in screens:            # screens of gold leaf with a light behind the paper over them
            picture(walls, looking, at, a, b, 5.0, 29.0, "gold leaf")
        for a, b in screens:
            rail(trim, looking, at, a - 0.6, b + 0.6, 3.8, 5.0, 1.2, "red lacquer", tile=8.0)
            rail(trim, looking, at, a - 0.6, b + 0.6, 29.0, 30.4, 1.2, "red lacquer", tile=8.0)
            m = room.mesh("lights in the wall")
            m.wall(looking, at + (0.4 if looking == "n" else -0.4), a, b, 32.0, 42.0, "shoji", whole=(0, 0, 2, 1.25))
            rail(trim, looking, at, a - 0.6, b + 0.6, 42.0, 43.4, 1.2)
        for x in (D_WEST + 1.3, -46.0, -24.0, -2.0, 18.0, D_EAST - 1.3):
            post(trim, looking, at, x, 0.0, 50.0, material="red lacquer")
    walls.wall("w", D_WEST, -D_HALF, D_HALF, D_DAIS, D_TOP, "plaster", tile=32.0)
    walls.wall("e", D_EAST, -D_HALF, D_HALF, 0.0, D_TOP, "plaster", tile=32.0, holes=[(-10.0, 10.0, 0.0, 20.0)])
    for z in (-D_HALF + 1.3, -22.0, 22.0, D_HALF - 1.3):
        post(trim, "w", D_WEST, z, D_DAIS, 50.0, material="red lacquer")
        post(trim, "e", D_EAST, z, 0.0, 50.0, material="red lacquer")
    hanging(trim, "e", D_EAST, 30.0, 4.5, 10.0, 30.0, "banner")
    hanging(trim, "e", D_EAST, -30.0, 4.5, 10.0, 30.0, "banner")
    ceiling = room.mesh("ceiling")
    ceiling.floor(D_TOP, D_WEST, D_EAST, -D_HALF, D_HALF, "coffers", tile=11.0, step=13.0, under=True)
    for x in (-46.0, -24.0, -2.0, 18.0):
        ceiling.box(x - 1.8, x + 1.8, 49.0, D_TOP, -D_HALF, D_HALF, "timber", faces="ewb", step=13.0)
    for z in (-22.0, 22.0):
        ceiling.box(D_WEST, D_EAST, 46.4, 49.4, z - 1.4, z + 1.4, "timber", faces="nsb", step=13.0)

    m = room.mesh("columns")
    for x in (-24.0 + 6.0, 24.0):
        for z in (-22.0, 22.0):
            column(m, x, z, head="nsewb")
            m.box(x - 1.2, x + 1.2, 38.6, 46.4, z - 1.2, z + 1.2, "red lacquer", tile=8.0, faces="nsew")
    for z, turn in ((-22.0, 1), (22.0, -1)):        # the gold dragon and his twin of the wing, looking east
        with m.placed((-18.0, 0.0, z), yaw=90.0):
            dragon(m, turn, "gold")

    # the ring of the Thunder Oni's drums, over his seat
    m = room.mesh("drums")
    middle = (D_WEST + 6.0, 27.0, 0.0)
    count, reach = 8, 17.5
    for k in range(count):
        a = 2 * math.pi * (k + 0.5) / count
        drum(m, add(middle, (0.0, reach * math.cos(a), reach * math.sin(a))), yaw=90.0, r=4.3, deep=4.4)
    with m.placed(add(middle, (-1.2, 0.0, 0.0)), yaw=90.0):
        for r0, r1 in ((reach - 0.7, reach + 0.7),):
            with m.placed(pitch=90.0):
                m.lathe([(r0, 0.0), (r0, 1.2), (r1, 1.2), (r1, 0.0)], 32, "gilt", around=12.0, tile=8.0, smooth=False)
        m.roundel(9.4, 24, "medallion", rings=2)
        with m.placed(pitch=90.0):
            m.lathe([(9.2, 0.0), (9.2, 1.0), (10.6, 1.0), (10.6, 0.0)], 24, "gilt", around=8.0, tile=8.0,
                    smooth=False)
        for k in range(16):             # tongues of flame round the ring
            a = 2 * math.pi * k / 16
            with m.placed((reach * math.cos(a) * 1.0, reach * math.sin(a), 0.2), roll=math.degrees(a) - 90.0):
                low, high = (3.4, 9.6) if k % 2 else (0.4, 7.4)
                m.face([(-1.7, low, 0.0), (1.7, low, 0.0), (0.6, high, 0.0)], [(0, 0), (1, 0), (0.7, 1)], "gilt")
    # his seat, and the altar before it
    m = room.mesh("altar")
    y = D_DAIS
    m.box(D_WEST + 3.0, D_WEST + 15.0, y, y + 3.4, -9.0, 9.0, "red lacquer", tile=8.0, faces="nset")
    m.box(D_WEST + 2.6, D_WEST + 15.4, y + 3.4, y + 4.2, -9.4, 9.4, "gilt", tile=8.0, faces="nsetb")
    m.box(D_WEST + 5.0, D_WEST + 12.0, y + 4.2, y + 5.6, -5.0, 5.0, "banner", faces="nset",
          whole=(0.1, 0.0, 0.9, 0.2), grain=False)
    x0, x1 = -45.0, -38.0
    m.box(x0, x1, y + 6.4, y + 7.6, -9.0, 9.0, "red lacquer", tile=8.0)
    m.box(x0 - 0.3, x1 + 0.3, y + 7.6, y + 8.1, -9.4, 9.4, "gilt", tile=8.0)
    for x in (x0 + 0.8, x1 - 0.8):
        for z in (-8.0, 8.0):
            m.box(x - 0.6, x + 0.6, y, y + 6.4, z - 0.6, z + 0.6, "red lacquer", tile=8.0, faces="nsew")
    m.wall("w", x1 + 0.1, -5.4, 5.4, y + 1.0, y + 7.4, "banner", whole=(0.0, 0.42, 1.0, 0.98))
    for z in (-7.0, 7.0):               # candles
        with m.placed(((x0 + x1) / 2, y + 8.1, z)):
            m.lathe([(0.9, 0.0), (0.25, 0.7), (0.25, 2.8), (0.7, 3.2), (0.0, 3.2)], 6, "gilt", tile=8.0)
            m.lathe([(0.32, 3.2), (0.32, 5.0), (0.0, 5.1)], 6, "white paper", tile=8.0)
        fire = room.mesh("fires")
        fire.air = True
        for yaw in (45.0, 135.0):
            for back in (0.0, 180.0):
                with fire.placed(((x0 + x1) / 2, y + 13.0, z), yaw=yaw + back):
                    fire.sheet((-0.7, 0.0, 0.0), (1, 0, 0), UP, [0.0, 1.4], [0.0, 2.8], "flame", whole=(0, 0, 1, 1))
        room.lamp(f"candle {z:g}", ((x0 + x1) / 2 + 1.0, y + 15.0, z), 520.0, WARM, size=0.6)
    with m.placed(((x0 + x1) / 2, y + 8.1, 0.0)):
        m.lathe([(1.9, 0.0), (1.9, 0.5), (0.7, 0.9), (0.9, 1.5), (0.0, 1.5)], 8, "gilt", tile=8.0)
    scale_on_its_stand(room, ((x0 + x1) / 2, y + 9.6, 0.0), 90.0, True)

    chest(room, LID_SHUT, LID_OPEN, LID_GLOW, (-57.0, D_DAIS, -27.0), yaw=70.0, scale=1.15)
    charms(room, (-57.0, D_DAIS, -27.0), yaw=70.0)
    m = room.mesh("offerings")
    rng = random.Random(3624)
    for x, z in ((-58.0, 29.0), (-52.6, 31.0), (-57.4, 23.6)):
        with m.placed((x, D_DAIS, z), yaw=rng.uniform(-60, 60)):
            m.lathe([(2.25, 0.0), (2.6, 1.4), (2.6, 3.8), (2.25, 5.2)], 9, "cask", around=1.0, whole=True)
            m.lathe([(2.25, 5.2), (0.0, 5.2)], 9, "boards", tile=8.0, smooth=False)
    doorway(room.mesh("door"), "e", D_EAST, 0.0, 10.0, 0.0, 20.0, "gold leaf")

    for x in (-2.0, 40.0):
        for z in (-22.0, 22.0):
            hung_lantern(room, x, 33.0, z, 46.4, watts=2300.0)
    for z in (-28.0, 28.0):
        hung_lantern(room, -46.0, 32.0, z, 49.0, watts=2000.0)
    room.lamp("over the seat", (-38.0, 30.0, 0.0), 3600.0, (1.0, 0.66, 0.34), size=4.0)
    dim(room, "shrine", (4.0, 34.0, 0.0), 6500.0, (0.80, 0.72, 0.80))
    dim(room, "dais", (-40.0, 34.0, 0.0), 2600.0, (0.80, 0.72, 0.80))

    room.walk([(D_WEST + 1.0, D_EDGE, -D_HALF + 1.0, D_HALF - 1.0, D_DAIS),
               (D_EDGE, D_EDGE + 9.0, -14.0, 14.0, (D_DAIS, 0.0), "x"),
               (D_EDGE + 1.0, D_EAST - 1.0, -D_HALF + 1.0, D_HALF - 1.0, 0.0)],
              [(D_EDGE, D_EDGE + 1.0, -D_HALF + 1.0, -14.0), (D_EDGE, D_EDGE + 1.0, 14.0, D_HALF - 1.0),
               (D_EDGE, D_EDGE + 10.5, -16.0, -14.0), (D_EDGE, D_EDGE + 10.5, 14.0, 16.0),
               *((x - 3.0, x + 3.0, z - 3.0, z + 3.0) for x in (24.0,) for z in (-22.0, 22.0)),
               *((-22.4, -13.6, z - 4.4, z + 4.4) for z in (-22.0, 22.0)),
               (D_WEST + 1.0, D_WEST + 16.4, -10.4, 10.4), (x0 - 1.0, x1 + 0.6, -10.0, 10.0),
               (-61.5, -52.5, -32.0, -22.0), (-61.5, -49.4, 20.4, 34.0)])
    room.touch(4000, D_EAST - 1.6, D_EAST + 6.0, 0.0, 20.0, -9.0, 9.0)
    room.touch(4600, x0, x1 + 1.0, y, y + 14.0, -8.0, 8.0)
    room.touch(4601, -61.0, -51.8, y, y + 10.0, -31.0, -21.4)
    room.start(24.0, 0.0, 0.0, 270.0)
    room.camera("view from the door", (46.0, 24.0, 8.0), (-40.0, 16.0, 0.0))


# --- 1D, the storeroom ---------------------------------------------------------------------------------

E_X, E_NORTH, E_SOUTH, E_TOP = 36.0, -34.0, 30.0, 40.0


def shelves(room, m, looking, at, low, high, rng, levels=(6.0, 14.0, 22.0)):
    """Shelves along a wall, with jars and boxes on them."""
    off = {"n": 1, "s": -1, "w": 1, "e": -1}[looking]
    near, far = sorted((at, at + 5.4 * off))
    along = looking in "ns"
    span = lambda a, b: (a, b, near, far) if along else (near, far, a, b)      # noqa: E731

    def box(a, b, y0, y1, material, **kw):
        x0, x1, z0, z1 = span(a, b)
        m.box(x0, x1, y0, y1, z0, z1, material, **kw)

    count = max(1, round((high - low) / 14.0))
    for k in range(count + 1):
        place = low + (high - low) * k / count
        box(place - 0.5, place + 0.5, 0.0, levels[-1] + 6.0, "timber", tile=8.0, faces="nsewt")
    for y in levels:
        box(low, high, y, y + 0.7, "boards", tile=16.0)
        place = low + 2.6
        while place < high - 2.4:
            here = (place, y + 0.7, (near + far) / 2) if along else ((near + far) / 2, y + 0.7, place)
            pick = rng.random()
            if pick < 0.55:
                size = rng.uniform(0.62, 0.86)
                jar(m, here, size, rng.choice(((1.0, 1.0, 1.0), (1.2, 0.8, 0.55), (0.75, 0.85, 1.15))), sides=7)
                place += 2.8 * size * 2 + rng.uniform(0.2, 1.0)
            elif pick < 0.85:
                wide = rng.uniform(3.4, 4.8)
                crate(m, here, wide, rng.uniform(3.0, 4.6), 4.2, yaw=(0.0 if along else 90.0) + rng.uniform(-6, 6))
                place += wide + 1.0
            else:
                place += rng.uniform(1.5, 3.0)


def storeroom(room):
    m = room.mesh("floor")
    m.floor(0.0, -E_X, E_X, E_NORTH, E_SOUTH, "boards", tile=24.0)
    walls, trim = room.mesh("walls"), room.mesh("timbers")
    light = (8.0, 22.0, 24.0, 34.0)
    walls.wall("n", E_NORTH, -E_X, E_X, 0.0, E_TOP, "plaster", tile=32.0, holes=[light])
    back = opening(trim, "n", E_NORTH, *light, 1.4, "timber")
    picture(walls, "n", back, *light, "window", whole=(0, 0, 1.4, 1))
    walls.wall("s", E_SOUTH, -E_X, E_X, 0.0, E_TOP, "plaster", tile=32.0, holes=[(-7.0, 7.0, 0.0, 19.0)])
    walls.wall("w", -E_X, E_NORTH, E_SOUTH, 0.0, E_TOP, "plaster", tile=32.0)
    walls.wall("e", E_X, E_NORTH, E_SOUTH, 0.0, E_TOP, "plaster", tile=32.0)
    for x in (-E_X + 1.3, -12.0, 12.0, E_X - 1.3):
        post(trim, "s", E_SOUTH, x, 0.0, 37.0)
    for x in (-E_X + 1.3, -6.0, 5.0, E_X - 1.3):
        post(trim, "n", E_NORTH, x, 0.0, 37.0)
    for z in (-14.0, 8.0):
        post(trim, "w", -E_X, z, 0.0, 37.0)
        post(trim, "e", E_X, z, 0.0, 37.0)
        trim.box(-E_X, E_X, 36.4, 39.4, z - 1.3, z + 1.3, "timber", faces="nsb", step=12.0)
    room.mesh("ceiling").floor(E_TOP, -E_X, E_X, E_NORTH, E_SOUTH, "boards", tile=24.0, step=12.0, under=True)
    trim.box(-1.4, 1.4, 34.0, 36.4, E_NORTH, E_SOUTH, "timber", faces="ewb", step=12.0)
    doorway(room.mesh("door"), "s", E_SOUTH, 0.0, 7.0, 0.0, 19.0, "boards", frame="timber", crown=False)

    rng = random.Random(3625)
    m = room.mesh("shelves")
    shelves(room, m, "e", E_X, -30.0, 24.0, rng)
    shelves(room, m, "n", E_NORTH, -31.0, 1.0, rng)
    # a wall of crates across the room, the way round it by the east
    m = room.mesh("crates")
    x = -E_X + 4.6
    while x < 4.0:
        wide = rng.uniform(7.2, 9.0)
        high = rng.uniform(7.0, 8.6)
        crate(m, (x, 0.0, -4.0), wide, high, 8.4, yaw=rng.uniform(-4, 4))
        if x < -4.0:
            tall = rng.uniform(5.6, 7.0)
            crate(m, (x + rng.uniform(-1, 1), high, -4.0), wide * 0.84, tall, 7.2, yaw=rng.uniform(-9, 9))
        x += wide + 0.6
    for at, yaw in (((-29.0, 0.0, 9.0), 90.0), ((-24.4, 0.0, 9.0), 90.0), ((-26.7, 3.7, 9.0), 92.0),
                    ((-29.0, 0.0, 18.4), 88.0), ((-24.4, 0.0, 18.4), 93.0)):
        bale(m, at, yaw=yaw, thick=2.2)
    for x, z, size in ((-29.5, 26.0, 1.15), (-23.0, 25.6, 1.0), (24.0, 26.0, 1.2), (17.4, 26.4, 0.95),
                       (-17.6, 26.8, 0.85)):
        jar(m, (x, 0.0, z), size)
    for x, y, z in ((9.0, 0, -30.0), (14.6, 0, -30.4), (11.8, 5.2, -30.2)):
        with m.placed((x, y, z), yaw=rng.uniform(-60, 60)):
            m.lathe([(2.25, 0.0), (2.6, 1.4), (2.6, 3.8), (2.25, 5.2)], 9, "cask", around=1.0, whole=True)
            m.lathe([(2.25, 5.2), (0.0, 5.2)], 9, "boards", tile=8.0, smooth=False)
    # the festival dragon, its head on the crates and its body slung under the beams
    m = room.mesh("festival dragon")
    path = [(30.0 - 4.1 * k, 28.6 + 2.2 * math.sin(k * 1.9), -21.0 + 9.0 * (k / 8) ** 2 + 2.4 * math.sin(k * 1.3))
            for k in range(8)]
    path += [(-2.4, 25.0, -8.0), (-5.4, 20.6, -5.4), (-7.0, 18.6, -1.6)]
    m.tube(path, [0.0, 1.1, 1.5, 1.6, 1.6, 1.6, 1.5, 1.4, 1.3, 1.3, 1.1], 7, "gold scales", around=3.0, tile=4.0)
    for p in path[1:8:2]:
        m.box(p[0] - 0.1, p[0] + 0.1, p[1], 38.0, p[2] - 0.1, p[2] + 0.1, "rope", tile=4.0, faces="nsew", step=20.0)
    with m.placed((-7.4, 18.4, 0.6), yaw=16.0, pitch=12.0, scale=1.9):
        dragon_head(m, "gold scales", "gold")
    # a ladder against the shelves
    m = room.mesh("ladder")
    for z in (2.0, 6.0):
        m.tube([(E_X - 14.5, 0.0, z), (E_X - 5.8, 26.0, z)], [0.4, 0.4], 5, "timber", tile=8.0)
    for k in range(1, 9):
        t = k / 9
        x = E_X - 14.5 + 8.7 * t
        m.box(x - 0.3, x + 0.3, 26.0 * t - 0.3, 26.0 * t + 0.3, 2.0, 6.0, "timber", tile=8.0)
    chest(room, LID_SHUT, LID_OPEN, LID_GLOW, (24.0, 0.0, -21.6), yaw=-35.0,
          scale=1.1)      # not behind the crates: seen
    # the notice by the door
    m = room.mesh("notice")
    m.wall("s", E_SOUTH - 0.5, -21.0, -14.0, 11.0, 19.0, "scroll", whole=(0.1, 0.05, 0.9, 0.95))
    m.box(-21.6, -13.4, 19.0, 19.7, E_SOUTH - 0.9, E_SOUTH, "timber", tile=8.0)

    hung_lantern(room, 12.0, 32.0, 14.0, 36.4, watts=2900.0, scale=0.9)       # above the camera
    hung_lantern(room, 16.0, 32.0, -14.0, 36.4, watts=2000.0, scale=0.8)
    room.panel("moon", (15.0, 29.0, E_NORTH + 1.0), (0.0, 0.0, -10.0), 13.0, 9.0, 4200.0, MOON)
    beam = room.mesh("moonbeam")
    beam.air = True
    for x in (9.0, 12.6, 16.2, 19.8):                   # the moon falls in between the bars
        beam.face([(x - 7.0, 0.3, -8.0), (x - 4.2, 0.3, -8.0), (x + 2.2, 33.5, E_NORTH + 0.5),
                   (x, 33.5, E_NORTH + 0.5)],
                  [(0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0)], "moonbeam", (0.42, 0.42, 0.42))
    room.lamp("on the chest", (20.0, 14.0, -14.6), 700.0, WARM, size=1.0)
    dim(room, "store", (0.0, 28.0, 12.0), 4800.0, (0.62, 0.68, 1.0))
    dim(room, "store north", (-14.0, 28.0, -20.0), 2700.0, (0.55, 0.62, 1.0))

    room.walk([(-E_X + 1.0, E_X - 6.6, E_NORTH + 6.6, E_SOUTH - 1.0, 0.0)],
              [(-E_X + 1.0, 8.2, -8.6, 0.6), (-33.0, -21.4, 3.6, 29.0), (-26.4, -14.4, 23.0, 29.0),
               (14.4, 29.4, 23.0, 29.0),
               (6.0, 29.4, E_NORTH + 6.6, -26.8), (18.6, 29.4, -26.8, -17.0), (20.4, 29.4, 1.0, 7.0)])
    room.touch(4000, -6.0, 6.0, 0.0, 18.0, E_SOUTH - 1.6, E_SOUTH + 5.0)
    room.touch(4600, 18.4, 29.0, 0.0, 10.0, -27.0, -16.8)
    room.touch(4601, -14.6, -8.8, 4.0, 20.0, E_SOUTH - 1.8, E_SOUTH + 4.0)
    room.start(0.0, 0.0, 16.0, 180.0)
    room.camera("view from the door", (2.0, 26.0, 28.0), (4.0, 8.0, -10.0))


# --- 1E, the Koi Garden --------------------------------------------------------------------------------

F_X, F_NORTH, F_SOUTH = 86.0, -48.0, 64.0
POND = (0.0, -12.0, 40.0, 33.0)             # its middle, and half its length and width
BRIDGE, BRIDGE_RISE, BRIDGE_HALF = 40.0, 6.0, 7.0
WATER = -1.6
FALL = 10.0                                 # half the waterfall's width
F_WALL = 20.0


def shore(k, count, out=0.0):
    """A place on the pool's edge, which is a rough oval."""
    a = 2 * math.pi * k / count
    wild = 1.0 + 0.05 * math.sin(3 * a + 0.7) + 0.035 * math.sin(5 * a + 2.0)
    x, z, rx, rz = POND
    under = 4.4 * max(0.0, -math.cos(a)) ** 8               # it reaches under the waterfall
    return x + (rx * wild + out) * math.sin(a), z + (rz * wild + out + under) * math.cos(a)


def arch(x):
    return BRIDGE_RISE * max(0.0, 1.0 - (x / BRIDGE) ** 2)


def sky(room, moon_at, far=330.0):
    """The night over an open court: its own light, and none for the room."""
    m = room.mesh("night sky")
    m.shadow = False
    m.says = {"detail": 0.0}

    def toward(high, round_, r=far):
        h, a = math.radians(high), math.radians(round_)
        return r * math.cos(h) * math.sin(a), r * math.sin(h), -r * math.cos(h) * math.cos(a)

    levels = ((-8.0, (0.040, 0.080, 0.23)), (8.0, (0.034, 0.070, 0.21)), (24.0, (0.014, 0.032, 0.125)),
              (48.0, (0.006, 0.014, 0.066)), (90.0, (0.003, 0.006, 0.034)))
    for (h0, c0), (h1, c1) in zip(levels, levels[1:]):
        for k in range(20):
            a, b = 18.0 * k, 18.0 * (k + 1)
            m.face([toward(h0, a), toward(h0, b), toward(h1, b), toward(h1, a)], None, "night", [c0, c0, c1, c1])
    m = room.mesh("moon")
    m.air, m.says = True, {"detail": 0.0}
    with m.placed(toward(*moon_at, 310.0), yaw=-moon_at[1], pitch=moon_at[0]):
        m.roundel(26.0, 28, "moon")
        with m.placed((0.0, 0.0, -4.0)):
            m.roundel(88.0, 20, "glow", (0.20, 0.32, 0.62))
    rng = random.Random(3626)
    m = room.mesh("stars")
    m.air, m.says = True, {"detail": 0.0}
    for _ in range(190):
        high, round_, size = rng.uniform(9.0, 76.0), rng.uniform(-180.0, 180.0), 1.2 + 2.4 * rng.random() ** 3
        with m.placed(toward(high, round_, 322.0), yaw=-round_, pitch=high):
            m.sheet((-size, -size, 0.0), (1, 0, 0), UP, [0.0, 2 * size], [0.0, 2 * size], "star", whole=(0, 0, 1, 1),
                    tint=mul(WHITE, rng.uniform(0.35, 1.0)))


def garden_wall(room, looking, at, low, high, holes=()):
    """A white garden wall under a coping of tiles, on a stone foot."""
    m = room.mesh("garden walls")
    m.wall(looking, at, low, high, 0.0, F_WALL, "plaster", tile=32.0, holes=holes)
    off = {"n": 1, "s": -1, "w": 1, "e": -1}[looking]
    spans = [(low, high)]
    for a, b, *_ in holes:
        spans = [p for s in spans for p in ((s[0], min(s[1], a)), (max(s[0], b), s[1])) if p[1] - p[0] > 0.2]
    for a, b in spans:
        rail(m, looking, at, a, b, 0.0, 2.6, 1.0, "dressed stone", tile=12.0)
    places = cuts(low, high, 12.0)
    way = {"n": 1, "s": -1, "w": -1, "e": 1}[looking]

    def spot(p, y, out):
        return (p, y, at + out * off) if looking in "ns" else (at + out * off, y, p)

    for a, b in zip(places, places[1:]):
        p, q = (a, b) if way > 0 else (b, a)
        for y0, y1, o0, o1, v0, v1 in ((F_WALL - 0.6, F_WALL + 3.4, 3.0, -0.4, 0.0, 0.32),):
            m.face([spot(p, y0, o0), spot(q, y0, o0), spot(q, y1, o1), spot(p, y1, o1)],
                   [(a / 16.0, v0), (b / 16.0, v0), (b / 16.0, v1), (a / 16.0, v1)], "roof tiles")
        m.face([spot(q, F_WALL - 0.6, 3.0), spot(p, F_WALL - 0.6, 3.0), spot(p, F_WALL - 0.6, 0.0),
                spot(q, F_WALL - 0.6, 0.0)],
               [(b / 16.0, 0.2), (a / 16.0, 0.2), (a / 16.0, 0.0), (b / 16.0, 0.0)], "timber")
    m.box(*(sorted((low, high)) if looking in "ns" else sorted((at - 1.0, at + 0.6))), F_WALL + 3.0, F_WALL + 4.4,
          *(sorted((at - 1.0, at + 0.6)) if looking in "ns" else sorted((low, high))), "roof tiles", tile=8.0,
          step=20.0)


def cliff(room):
    """The rock the waterfall comes down, and the hollow behind it."""
    rng = random.Random(3627)
    m = room.mesh("cliff")
    count = 26                                          # it goes on behind the garden's walls
    columns = [8.6 * (k - count / 2) for k in range(count + 1)]
    heights = [0.0, 7.0, 14.0, 21.0, 28.0, 35.0, 42.0]
    spots = {}
    for i, x in enumerate(columns):
        for j, y in enumerate(heights):
            near = abs(x) / 40.0
            top = 40.0 - 15.0 * min(1.0, near ** 1.6)
            y1 = y / heights[-1] * top + (rng.uniform(-1.4, 1.4) if 0 < j else 0.0)
            z = F_NORTH - 1.0 - 0.13 * y + rng.uniform(-2.0, 2.0) + (2.6 if abs(abs(x) - 17.0) < 6 and j < 5 else 0.0)
            if abs(x) < 9.0 and j < 4:                  # the hollow's own edge is straight
                y1, z = y / 21.0 * 22.0, F_NORTH - 1.0
            spots[i, j] = (x, y1, z)
    for i in range(count):
        middle = (columns[i] + columns[i + 1]) / 2
        for j in range(6):
            if abs(middle) < 9.0 and j < 3:
                continue                                # the hollow
            corners = [spots[i, j], spots[i + 1, j], spots[i + 1, j + 1], spots[i, j + 1]]
            uvs = [((i + a) * 0.36, (j + b) * 0.34) for a, b in ((0, 0), (1, 0), (1, 1), (0, 1))]
            green = max(0.0, (j - 3.5) / 2.5)
            tint = tuple(a + (b - a) * green for a, b in zip((0.40, 0.42, 0.47), (0.24, 0.36, 0.20)))
            m.face(corners[:3], uvs[:3], "stone", tint)
            m.face([corners[0], corners[2], corners[3]], [uvs[0], uvs[2], uvs[3]], "stone", tint)
    # behind the water: a dark way in, a little teal light at its end
    edge0, edge1 = columns[count // 2 - 1], columns[count // 2 + 1]
    low, high = min(edge0, edge1), max(edge0, edge1)
    z = F_NORTH - 1.0
    for x, looking in ((low, "w"), (high, "e")):
        m.wall(looking, x, z - 13.0, z, 0.0, 22.0, "stone", tile=20.0, tint=(0.20, 0.24, 0.30))
    m.wall("n", z - 13.0, low, high, 0.0, 22.0, "stone", tile=20.0, tint=(0.08, 0.16, 0.19))
    m.floor(0.0, low, high, z - 13.0, z + 1.0, "stone", tile=20.0, tint=(0.22, 0.26, 0.30))
    m.floor(22.0, low, high, z - 13.0, z, "stone", tile=20.0, tint=(0.12, 0.14, 0.18), under=True)
    # the fall: two sheets of threads that run at their own speeds
    for n, (name, off, speed, tint) in enumerate((("waterfall", 2.6, -7, (0.62, 0.74, 0.85)),
                                                  ("waterfall, nearer", 3.4, -11, (0.34, 0.42, 0.50)))):
        m = own(room, name, 5020 + n, kind="walluv", params="[-1, 0, 0, 0, 0, 1, 0, 0, 0, %d]" % speed)
        m.air = True
        half = FALL - 1.5 * n
        path = [(F_NORTH - 6.6 + off, 38.4), (F_NORTH - 5.6 + off, 36.4), (F_NORTH - 4.0 + off, 32.0),
                (F_NORTH - 1.8 + off, 22.0),
                (F_NORTH - 0.6 + off, 10.0), (F_NORTH + off, WATER)]
        run = 0.0
        for (z0, y0), (z1, y1) in zip(path, path[1:]):
            step = math.dist((z0, y0), (z1, y1)) / 26.0
            for a, b in zip((-1.0, -0.72, 0.0, 0.72), (-0.72, 0.0, 0.72, 1.0)):
                shade = [mul(tint, (0.25 if abs(f) == 1.0 else 1.0) * max(0.0, min(1.0, (38.4 - y) / 5.0)))
                         for f, y in ((a, y1), (b, y1), (b, y0), (a, y0))]      # it wells up out of the rock
                m.face([(a * half, y1, z1), (b * half, y1, z1), (b * half, y0, z0), (a * half, y0, z0)],
                       [(a, -run - step), (b, -run - step), (b, -run), (a, -run)], "falling water", shade)
            run += step
    m = room.mesh("spray")
    m.air = True
    for x in (-7.5, -2.5, 2.5, 7.5):
        with m.placed((x, 1.6, F_NORTH + 4.4)):
            m.sheet((-5.0, -3.6, 0.0), (1, 0, 0), UP, [0.0, 10.0], [0.0, 7.2], "foam", whole=(0, 0, 1, 1))
        with m.placed((x, WATER + 0.25, F_NORTH + 5.6), pitch=-90.0):
            m.roundel(5.4, 8, "foam", (0.8, 0.9, 1.0))


def pool_and_bridge(room):
    count = 36
    ground = room.mesh("ground")
    # the moss round the pool, out to the edge of the court; gravel in the south
    m = ground
    rim = [shore(k, count) for k in range(count)]
    grid_x, grid_z = cuts(-F_X, F_X, 12.0), cuts(F_NORTH - 1.0, 26.0, 12.0)
    box = (-46.0, 46.0, F_NORTH - 1.0, 26.0)
    m.floor(0.0, -F_X, F_X, F_NORTH - 1.0, 26.0, "moss", tile=20.0, xs=grid_x, zs=grid_z, holes=[box])
    ring = []                                       # from the box about the pool in to its edge
    for k in range(count):
        a = 2 * math.pi * k / count
        s, c = math.sin(a), math.cos(a)
        cx, cz = POND[0], POND[1]
        reach = min(((box[1] - cx) if s > 0 else (box[0] - cx)) / s if abs(s) > 1e-6 else 1e9,
                    ((box[3] - cz) if c > 0 else (box[2] - cz)) / c if abs(c) > 1e-6 else 1e9)
        ring.append((cx + reach * s, cz + reach * c))
    corner = {math.atan2(x - POND[0], z - POND[1]): (x, z) for x in box[:2] for z in box[2:]}
    for k in range(count):
        n = (k + 1) % count
        a0, a1 = 2 * math.pi * k / count, 2 * math.pi * (k + 1) / count
        between = [p for a, p in corner.items() if a0 < a % (2 * math.pi) < a1]
        points = [rim[k], ring[k], *between, ring[n], rim[n]]
        m.face([(x, 0.0, z) for x, z in points], [(x / 20.0, -z / 20.0) for x, z in points], "moss")
        for y0, y1, tint in ((WATER - 1.5, 0.0, (0.34, 0.38, 0.36)),):            # the bank
            m.face([(*rim[n][:1], y0, rim[n][1]), (rim[k][0], y0, rim[k][1]), (rim[k][0], y1, rim[k][1]),
                    (rim[n][0], y1, rim[n][1])],
                   [((k + 1) * 0.3, 0.0), (k * 0.3, 0.0), (k * 0.3, 0.2), ((k + 1) * 0.3, 0.2)], "stone", tint)
    m.floor(0.02, -F_X, F_X, 26.0, F_SOUTH, "gravel", tile=20.0, step=12.0)
    m = room.mesh("water")
    m.floor(WATER, -46.0, 46.0, F_NORTH - 1.0, 24.0, "pool", tile=34.0, step=11.0)
    # the paths: slabs from either gate to the bridge, stones to the waterfall
    m = room.mesh("paths")
    rng = random.Random(3628)
    for side in (-1, 1):
        x = 46.0
        while x < F_X - 3.0:
            wide = rng.uniform(5.0, 7.0)
            a, b = sorted((side * x, side * min(x + wide, F_X - 2.0)))
            m.box(a, b, 0.0, 0.35, -5.2 + rng.uniform(-0.6, 0.6), 5.2 + rng.uniform(-0.6, 0.6), "dressed stone",
                  tile=12.0, faces="nsewt")
            x += wide + 0.5
        x = 62.0
        for x, z in ((60.0, -12.0), (57.0, -20.0), (51.0, -27.6), (44.0, -34.0), (37.0, -38.0), (30.4, -39.4)):
            with m.placed((side * x, 0.0, z), yaw=rng.uniform(0, 90)):
                m.lathe([(3.4 * rng.uniform(0.9, 1.15), 0.0), (3.2, 0.4), (0.0, 0.42)], 7, "dressed stone", tile=10.0,
                        smooth=False)
    stones = [(7.8 * k, -39.0 + 0.5 * (k % 2)) for k in range(-3, 4)]            # in the water before the fall:
    stones += [(3.9 * k, -34.2 - 0.4 * (k % 4 == 1)) for k in range(-7, 8, 2)]   # three rows, to walk on with room to turn
    stones += [(7.8 * k, -29.2 - 0.5 * (k % 2)) for k in range(-3, 4)]
    for k, (x, z) in enumerate(stones):
        with m.placed((x, WATER - 0.1, z), yaw=17.0 * k):
            m.lathe([(4.3, 0.0), (4.1, 1.7), (3.7, 2.1), (0.0, 2.1)], 8, "dressed stone", tile=10.0, smooth=False)
    # the red bridge
    m = room.mesh("bridge")
    xs = cuts(-BRIDGE, BRIDGE, 5.0)
    for x0, x1 in zip(xs, xs[1:]):
        y0, y1 = arch(x0) + 0.35, arch(x1) + 0.35
        for z0, z1 in ((-BRIDGE_HALF, 0.0), (0.0, BRIDGE_HALF)):
            m.face([(x0, y0, z1), (x1, y1, z1), (x1, y1, z0), (x0, y0, z0)],
                   [(z1 / 12, x0 / 12), (z1 / 12, x1 / 12), (z0 / 12, x1 / 12), (z0 / 12, x0 / 12)], "boards")
        m.face([(x0, y0 - 1.0, -BRIDGE_HALF), (x1, y1 - 1.0, -BRIDGE_HALF), (x1, y1 - 1.0, BRIDGE_HALF),
                (x0, y0 - 1.0, BRIDGE_HALF)], None, "dark")
        for side in (-1, 1):
            for low, high, deep in ((-1.6, 0.5, 0.45), (4.0, 4.7, 0.32), (2.0, 2.5, 0.22)):
                z = side * BRIDGE_HALF
                a, b = (x0, y0), (x1, y1)
                for off in (-deep, deep):
                    p, q = (a, b) if off > 0 else (b, a)
                    m.face([(p[0], p[1] + low, z + off), (q[0], q[1] + low, z + off), (q[0], q[1] + high, z + off),
                            (p[0], p[1] + high, z + off)],
                           [(low / 8, p[0] / 8), (low / 8, q[0] / 8), (high / 8, q[0] / 8), (high / 8, p[0] / 8)],
                           "red lacquer")
                m.face([(x0, y0 + high, z + deep), (x1, y1 + high, z + deep), (x1, y1 + high, z - deep),
                        (x0, y0 + high, z - deep)],
                       [(0.0, x0 / 8), (0.0, x1 / 8), (0.1, x1 / 8), (0.1, x0 / 8)], "red lacquer")
    for x in xs[::2]:
        for side in (-1, 1):
            y, z = arch(x) + 0.35, side * BRIDGE_HALF
            foot = WATER - 1.0 if abs(x) < 36 else -0.5
            m.box(x - 0.55, x + 0.55, foot, y + 5.4, z - 0.55, z + 0.55, "red lacquer", tile=8.0, faces="nsew",
                  step=9.0)
            with m.placed((x, y + 5.4, z)):
                m.lathe([(0.8, 0.0), (0.5, 0.3), (0.85, 1.1), (0.0, 2.2)], 6, "gilt", tile=4.0)
    # the koi go round and round, never touching
    for n, (cx, cz, r, spin, inks) in enumerate(((-17.0, 6.0, 7.6, 3, (0, 1)), (16.0, -20.0, 8.4, -2, (1, 0, 1)),
                                                 (19.0, 7.4, 5.4, 2, (0, 0)))):
        m = own(room, f"koi {n + 1}", 5030 + n, kind="roll1", params=f"[-1, 0, 0, 0, 0, 1, 0, 0, 4, {spin}]")
        m.at = (cx, WATER + 0.12, cz)
        for k, ink in enumerate(inks):
            t = 2 * math.pi * k / len(inks)
            way = 1 if spin > 0 else -1
            with m.placed((r * math.sin(t), 0.0, r * math.cos(t)), yaw=math.degrees(t) + (0.0 if way > 0 else 180.0)):
                with m.placed(pitch=-90.0, scale=1.0 + 0.12 * k):
                    m.sheet((-2.9, -2.9, 0.0), (1, 0, 0), UP, [0.0, 2.9, 5.8], [0.0, 5.8], "koi",
                            whole=(0.5 * ink + 0.004, 0.0, 0.5 * ink + 0.496, 1.0))
    m = room.mesh("lilies")
    m.shadow = False
    rng = random.Random(3629)
    for cx, cz in ((-27.0, -18.0), (-30.0, -13.0), (-23.0, -22.0), (29.0, 2.0), (33.0, -4.0), (-6.0, 13.0),
                   (0.0, 15.4), (6.0, 12.6), (30.6, -15.0), (-31.0, 3.6)):
        r, turn = rng.uniform(1.3, 2.3), rng.uniform(0, 360)
        with m.placed((cx, WATER + 0.16, cz), yaw=turn):
            rim_ = [(r * math.sin(math.radians(20 + 320 * k / 8)), 0.0, r * math.cos(math.radians(20 + 320 * k / 8)))
                    for k in range(9)]
            for p, q in zip(rim_, rim_[1:]):
                m.face([(0.0, 0.0, 0.0), p, q], [(0.5, 0.5), (0.2, 0.9), (0.8, 0.9)], "moss", (0.75, 1.5, 0.8))
        if rng.random() < 0.45:
            with m.placed((cx + 0.4, WATER + 0.2, cz), scale=0.9):
                for k in range(6):
                    a = math.radians(60 * k)
                    m.face([(0.0, 0.0, 0.0), (1.0 * math.sin(a - 0.35), 0.5, 1.0 * math.cos(a - 0.35)),
                            (1.5 * math.sin(a), 1.2, 1.5 * math.cos(a)),
                            (1.0 * math.sin(a + 0.35), 0.5, 1.0 * math.cos(a + 0.35))][::-1], None, "cloth",
                            (1.0, 0.62, 0.72))


def koi_garden(room):
    sky(room, (30.0, 24.0))
    pool_and_bridge(room)
    cliff(room)
    garden_wall(room, "w", -F_X, F_NORTH - 1.0, F_SOUTH, holes=[(-13.0, 13.0, 0.0, F_WALL)])
    garden_wall(room, "s", F_SOUTH, -F_X, F_X)
    # west, the round gate back to the Great Gate Hall, warm light in it
    m = room.mesh("moon gate")
    low, high = -13.0, 13.0
    m.box(-F_X, -F_X + 2.4, 0.0, 30.0, low - 2.0, low + 1.0, "red lacquer", tile=8.0, faces="nset", step=10.0)
    m.box(-F_X, -F_X + 2.4, 0.0, 30.0, high - 1.0, high + 2.0, "red lacquer", tile=8.0, faces="nset", step=10.0)
    with m.placed((-F_X + 0.4, 13.2, 0.0), yaw=90.0):
        m.round_hole(-12.0, 12.0, -13.2, 13.6, 11.2, 28, "plaster", tile=32.0)
        with m.placed(pitch=90.0):
            m.lathe([(12.2, 0.0), (12.2, 1.0), (11.2, 1.0), (11.2, -3.6)], 28, "dressed stone", around=8.0, tile=12.0,
                    smooth=False)
        m.sheet((-12.0, -12.0, -3.6), (1, 0, 0), UP, [0.0, 12.0, 24.0], [0.0, 12.0, 24.0], "shoji",
                whole=(0, 0, 2, 2))
    m.box(-F_X - 1.0, -F_X + 4.4, 26.6, 29.0, low - 6.0, high + 6.0, "red lacquer", tile=8.0, step=10.0)
    m.box(-F_X - 1.4, -F_X + 5.0, 31.0, 32.6, low - 8.0, high + 8.0, "timber", tile=8.0, step=10.0)
    m.box(-F_X - 2.4, -F_X + 6.4, 32.6, 34.2, low - 9.6, high + 9.6, "roof tiles", tile=16.0, step=12.0)
    # east, the Silver Shrine's front
    m = room.mesh("shrine front")
    e = F_X - 6.0
    m.wall("e", e, -24.0, 24.0, 0.0, 30.0, "plaster", tile=32.0, holes=[(-10.0, 10.0, 2.0, 22.0)])
    for z, looking in ((-24.0, "s"), (24.0, "n")):
        m.wall(looking, z, e, F_X + 2.0, 0.0, 30.0, "plaster", tile=32.0)
    for z in (-23.0, -13.6, 13.6, 23.0):
        post(m, "e", e, z, 0.0, 30.0, half=1.1, deep=1.4)
    rail(m, "e", e, -24.0, 24.0, 24.4, 26.0, 1.4)
    m.box(e - 6.0, e, 0.0, 1.0, -13.0, 13.0, "dressed stone", tile=12.0, faces="nswt")
    m.box(e - 3.0, e, 1.0, 2.0, -12.0, 12.0, "dressed stone", tile=12.0, faces="nswt")
    doorway(m, "e", e, 0.0, 10.0, 2.0, 20.0, "silver leaf", frame="timber", crown=False)
    for z0, z1 in ((-21.6, -15.0), (15.0, 21.6)):
        m.wall("e", e - 0.3, z0, z1, 8.0, 22.0, "shoji", whole=(0, 0, 1, 2))
    steps = 9                                   # its roof, that turns up at the corners
    for k in range(steps):
        f0, f1 = 2 * k / steps - 1, 2 * (k + 1) / steps - 1
        lift = lambda f: 3.4 * abs(f) ** 3          # noqa: E731
        for (x0, y0), (x1, y1), v0, v1 in (((e - 9.0, 28.0), (e - 1.0, 33.0), 0.0, 0.6),
                                           ((e - 1.0, 33.0), (e + 8.0, 42.0), 0.6, 1.4)):
            keep = 1.0 if x0 < e - 5 else 0.55
            fade = 0.55 if x0 < e - 5 else 0.0
            m.face([(x0, y0 + lift(f0) * keep, f0 * 31), (x0, y0 + lift(f1) * keep, f1 * 31),
                    (x1, y1 + lift(f1) * fade, f1 * 29), (x1, y1 + lift(f0) * fade, f0 * 29)],
                   [(f0 * 31 / 16, v0), (f1 * 31 / 16, v0), (f1 * 31 / 16, v1), (f0 * 31 / 16, v1)], "roof tiles",
                   smooth=True)
        m.face([(e - 9.0, 27.4 + lift(f1), f1 * 31), (e - 9.0, 27.4 + lift(f0), f0 * 31), (e, 28.5, f0 * 29),
                (e, 28.5, f1 * 29)],
               [(f1 * 2, 0), (f0 * 2, 0), (f0 * 2, 0.6), (f1 * 2, 0.6)], "timber")
        m.face([(e - 9.0, 27.4 + lift(f0), f0 * 31), (e - 9.0, 27.4 + lift(f1), f1 * 31),
                (e - 9.0, 28.1 + lift(f1), f1 * 31), (e - 9.0, 28.1 + lift(f0), f0 * 31)],
               None, "gilt")
    garden_wall(room, "e", F_X, F_NORTH - 1.0, F_SOUTH, holes=[(-24.0, 24.0, 0.0, F_WALL)])

    rng = random.Random(3630)
    plants = room.mesh("trees")
    # a cherry in blossom, outside the wall: the camera goes about the garden's west end at a crown's height
    tree(plants, (-46.0, 0.0, 85.0), 46.0, rng, "leaves", (1.0, 0.52, 0.64), spread=1.15)
    tree(plants, (63.0, 0.0, 34.0), 18.0, rng, "leaves", (0.16, 0.34, 0.20), spread=1.4)        # a low pine
    tree(plants, (-66.0, 0.0, -30.0), 19.0, rng, "leaves", (0.80, 0.24, 0.10), spread=1.0, clumps=8)    # a maple
    fallen = room.mesh("fallen blossom")
    for _ in range(46):
        a, q = rng.uniform(0, 2 * math.pi), 17.0 * math.sqrt(rng.random())
        with fallen.placed((-46.0 + q * math.cos(a), 0.12, 45.0 + q * math.sin(a)), yaw=rng.uniform(0, 360)):
            s = rng.uniform(0.28, 0.5)
            fallen.face([(-s, 0, s), (s, 0, s), (s, 0, -s), (-s, 0, -s)], None, "cloth", (1.0, 0.55, 0.66))
    stalks = room.mesh("bamboo")
    for x, z in ((74.0, -34.0), (78.0, -27.4), (69.0, -40.0), (80.0, -40.0), (74.6, -42.0), (-78.0, 71.0),
                 (-69.0, 72.0), (-94.0, 52.0), (80.0, 56.0), (75.0, 59.4), (68.0, 60.0)):
        bamboo(stalks, x, 0.0, z, rng.uniform(26.0, 38.0), rng)
    stones = room.mesh("stones")
    grey = (0.46, 0.48, 0.52)
    for k in range(0, 36, 1):
        x, z = shore(k, 36, 1.2)
        if abs(z) < 9.0 or z < -33.0 and abs(x) < 24.0 or rng.random() < 0.34:
            continue
        boulder(stones, (x, WATER + 0.6, z), rng.uniform(1.6, 3.2), rng, mul(grey, rng.uniform(0.75, 1.15)), sides=6)
    rocks = ((-24.0, 44.0, 5.6), (-15.6, 48.4, 3.4), (-30.0, 50.0, 3.0), (30.0, 34.0, 3.6), (72.0, 44.0, 4.4),
             (-56.0, -42.0, 5.4), (56.0, -42.0, 5.0), (-26.0, -44.0, 4.6), (25.0, -44.4, 5.2))
    for x, z, size in rocks:
        boulder(stones, (x, 0.0, z), size, rng, mul(grey, rng.uniform(0.8, 1.15)))
    for x, z in ((-70.0, 10.0), (-52.0, -12.0), (62.0, -9.0), (36.0, 30.0)):
        with stones.placed((x, 0.0, z)):
            lantern_of_stone(room, stones, 1.05)
        room.lamp(f"stone lantern {x:g}", (x, 10.0, z), 2300.0, WARM, size=1.6)
        glow = room.mesh("lantern light")
        glow.air = True
        pool(glow, x, 0.12, z, 15.0, mul(FIRE, 0.34))
    # the bench, and the soft heap one lands in from the floor above
    m = room.mesh("bench")
    m.box(40.0, 54.0, 3.0, 4.2, 48.0, 53.0, "dressed stone", tile=12.0)
    for x in (42.0, 50.0):
        m.box(x, x + 2.0, 0.0, 3.0, 48.8, 52.2, "dressed stone", tile=12.0, faces="nsew")
    for _ in range(9):
        tuft(fallen, (4.0 + rng.uniform(-6, 6), 0.4, 50.0 + rng.uniform(-5, 5)), rng.uniform(2.2, 3.4), rng, "leaves",
             mul((0.62, 0.40, 0.16), rng.uniform(0.7, 1.2)), cards=2)

    room.sun("moonlight", (70.0, 130.0, -120.0), (0.0, 0.0, 0.0), 2.1, (0.50, 0.68, 1.0), wide=5.0)
    room.lamp("shrine front", (F_X - 16.0, 18.0, 0.0), 1500.0, (0.72, 0.84, 1.0), size=2.0)
    room.lamp("round gate", (-F_X + 10.0, 14.0, 0.0), 2600.0, WARM, size=3.0)
    room.lamp("behind the fall", (0.0, 9.0, F_NORTH - 9.0), 600.0, TEAL, size=2.0)
    room.lamp("the fall", (0.0, 16.0, F_NORTH + 14.0), 2200.0, (0.55, 0.80, 1.0), size=4.0)
    dim(room, "garden", (0.0, 60.0, 8.0), 26000.0, (0.42, 0.56, 1.0), size=24.0)

    solid = []
    for k in range(16):                         # the pool, in strips
        z0 = POND[1] - POND[3] - 1.0 + (2 * POND[3] + 2.0) * k / 16
        z1 = z0 + (2 * POND[3] + 2.0) / 16
        z = min(abs(z0 - POND[1]), abs(z1 - POND[1]))
        half = (POND[2] + 2.0) * math.sqrt(max(0.0, 1.0 - (z / (POND[3] + 1.4)) ** 2))
        if half > 1.0:
            solid.append((-half, half, z0, z1))
    solid += [(x - size, x + size, z - size, z + size) for x, z, size in rocks]
    solid += [(x - 2.6, x + 2.6, z - 2.6, z + 2.6) for x, z in (
        (-70.0, 10.0), (-52.0, -12.0), (62.0, -9.0), (36.0, 30.0))]
    solid += [(x - 6.0, x + 6.0, z - 6.0, z + 6.0) for x, z in ((63.0, 34.0), (-66.0, -30.0))]
    solid += [(39.0, 55.0, 47.0, 54.0), (66.0, F_X - 1.0, F_NORTH + 4.0, -26.0),
              (66.0, F_X - 1.0, 54.0, F_SOUTH - 1.0)]
    planks = cuts(-BRIDGE, BRIDGE, 8.0)
    deck = [(x0, x1, -BRIDGE_HALF - 0.2, BRIDGE_HALF + 0.2, (arch(x0) + 0.35, arch(x1) + 0.35), "x")
            for x0, x1 in zip(planks, planks[1:])]
    way = [(-31.0, 31.0, -43.4, -25.6, 0.5)]    # the stones before the fall
    room.walk([*deck, *way, (-F_X + 1.0, F_X - 12.0, F_NORTH + 4.0, F_SOUTH - 1.0, 0.0),
               (F_X - 12.0, F_X - 6.8, -12.0, 12.0, (0.0, 2.0), "x")],
              solid, keep=[*deck, *way])
    room.touch(4000, -F_X - 5.0, -F_X + 1.6, 0.0, 22.0, -9.0, 9.0)
    room.touch(4600, F_X - 7.2, F_X, 2.0, 22.0, -9.0, 9.0)
    room.touch(4601, -8.0, 8.0, 0.0, 16.0, F_NORTH - 1.0, F_NORTH + 5.6)
    room.touch(4602, -3.0, 3.0, 5.0, 12.0, BRIDGE_HALF - 1.4, BRIDGE_HALF + 4.0)
    room.touch(4603, 20.0, 30.0, 0.0, 14.0, F_NORTH - 1.0, F_NORTH + 9.4)
    room.touch(4604, 40.0, 54.0, 0.0, 9.0, 46.8, 53.0)
    room.start(-62.0, 0.0, 0.0, 90.0)
    room.camera("view from the round gate", (-80.0, 26.0, 12.0), (0.0, 8.0, -8.0))


# --- 1F, the Silver Shrine -----------------------------------------------------------------------------

G_R, G_SIDES, G_TOP = 46.0, 12, 46.0


def ring_floor(m, r0, r1, sides, material, tile=None, around=None, y=0.0, tint=WHITE, turn=0.0):
    """A level ring: its picture `around` times round it, or lying flat, a tile every `tile`."""
    for k in range(sides):
        a, b = (2 * math.pi * (k + n) / sides + math.radians(turn) for n in (0, 1))
        corners = ((r1, a, 0.0), (r1, b, 0.0), (r0, b, 1.0), (r0, a, 1.0))
        points = [(r * math.sin(t), y, r * math.cos(t)) for r, t, _ in corners]
        uvs = [(p[0] / tile, -p[2] / tile)
               for p in points] if tile else [(around * t / (2 * math.pi), v) for _, t, v in corners]
        m.face(points, uvs, material, tint)


def silver_shrine(room):
    m = room.mesh("floor")
    corner = 1.0 / math.cos(math.pi / G_SIDES)
    with m.placed(pitch=-90.0):
        m.roundel(13.0, 36, "medallion", rings=2)
    ring_floor(m, 13.0, 17.0, 36, "inlay", around=6)
    for r0, r1 in ((17.0, 25.0), (25.0, 33.0)):
        ring_floor(m, r0, r1, 36, "aisle stone", tile=24.0, tint=COOL)
    ring_floor(m, 33.0, 36.5, 36, "inlay", around=12)
    for k in range(G_SIDES):                    # out to the twelve sides
        a = 2 * math.pi * (k + 0.5) / G_SIDES
        with m.placed(yaw=360.0 * k / G_SIDES):
            half = math.pi / G_SIDES
            arc = [-half + 2 * half * n / 3 for n in range(4)]
            for t0, t1 in zip(arc, arc[1:]):
                points = [(G_R * math.tan(t0), 0.0, G_R), (G_R * math.tan(t1), 0.0, G_R),
                          (36.5 * math.sin(t1), 0.0, 36.5 * math.cos(t1)),
                          (36.5 * math.sin(t0), 0.0, 36.5 * math.cos(t0))]
                m.face(points, [(p[0] / 24.0, p[2] / 24.0) for p in points], "aisle stone", mul(COOL, 0.8))
    # twelve sides: the way in at the west, the mirror at the east; paper windows between
    half = G_R * math.tan(math.pi / G_SIDES)
    for k in range(G_SIDES):
        yaw = 360.0 * k / G_SIDES               # side 0 stands in the south and is seen looking south
        with room.mesh("walls").placed(yaw=yaw) as w, room.mesh("timbers").placed(yaw=yaw) as t:
            holes = [(-10.0, 10.0, 0.0, 20.0)] if yaw == 270.0 else []
            w.wall("s", G_R, -half, half, 0.0, G_TOP, "plaster", tile=32.0, holes=holes, tint=(0.84, 0.90, 1.0))
            rail(t, "s", G_R, -half, half, 32.4, 34.2, 1.0)
            if yaw == 270.0:
                doorway(t, "s", G_R, 0.0, 10.0, 0.0, 20.0, "silver leaf", frame="timber", crown=True)
            else:
                rail(t, "s", G_R, -half, half, 0.0, 3.0, 0.8, "dressed stone", tile=12.0)
            if yaw not in (90.0, 270.0):
                if k % 2:
                    w.wall("s", G_R - 0.3, -8.6, 8.6, 6.0, 30.0, "silver leaf", whole=(0, 0, 1, 1))
                else:
                    w.wall("s", G_R - 0.3, -7.6, 7.6, 8.0, 30.0, "window", whole=(0, 0, 1, 1))
                for x in (-9.0, 9.0):
                    t.box(x - 0.5, x + 0.5, 4.0, 32.4, G_R - 1.0, G_R, "timber", tile=8.0, faces="ewn")
        with room.mesh("columns").placed(yaw=yaw + 180.0 / G_SIDES) as c:
            r = G_R * corner - 2.4
            with c.placed((0.0, 0.0, r)):
                c.lathe([(3.0, 0.0), (3.0, 1.0), (1.8, 2.4)], 8, "dressed stone", tile=8.0, smooth=False, tint=COOL)
                c.lathe([(1.7, 2.4), (1.7, 14.0), (1.7, 26.0), (1.7, 38.0)], 8, "dressed stone", around=1.0,
                        tile=14.0, tint=(1.0, 1.15, 1.45))
                c.lathe([(2.3, 38.0), (2.3, 40.0)], 8, "gilt", around=2.0, tile=8.0, tint=(0.6, 0.7, 1.0))
    # the roof: twelve ribs up to a round opening, and the moon in through it
    m = room.mesh("roof")
    eye, top = 9.0, 64.0
    for k in range(G_SIDES):
        with m.placed(yaw=360.0 * k / G_SIDES):
            for n in range(3):
                f0, f1 = n / 3, (n + 1) / 3
                r0, r1 = G_R + (eye - G_R) * f0, G_R + (eye - G_R) * f1
                y0, y1 = G_TOP + (top - G_TOP) * f0 ** 0.8, G_TOP + (top - G_TOP) * f1 ** 0.8
                h0, h1 = r0 * math.tan(math.pi / G_SIDES), r1 * math.tan(math.pi / G_SIDES)
                m.face([(h0, y0, r0), (-h0, y0, r0), (-h1, y1, r1), (h1, y1, r1)],
                       [(h0 / 16, r0 / 16), (-h0 / 16, r0 / 16), (-h1 / 16, r1 / 16), (h1 / 16, r1 / 16)], "boards",
                       (0.62, 0.72, 0.95))
        with m.placed(yaw=360.0 * (k + 0.5) / G_SIDES):
            path = [(0.0, G_TOP - 1.0 + (top - G_TOP) * f ** 0.8, G_R * corner + (eye * corner - G_R * corner) * f)
                    for f in (0.0, 1 / 3, 2 / 3, 1.0)]
            m.tube(path, [1.1, 1.1, 1.0, 0.9], 4, "timber", around=1.0, tile=8.0)
    with m.placed((0.0, top - 0.6, 0.0)):
        m.lathe([(eye * corner, 0.0), (eye * corner - 1.2, -1.0), (eye * corner - 1.2, 3.0)], G_SIDES, "gilt",
                around=6.0, tile=8.0, turn=15.0, tint=(0.6, 0.7, 1.0))
        with m.placed((0.0, 6.0, 0.0), pitch=90.0):
            m.roundel(eye * 1.25, 18, "moon")
    beams = room.mesh("moonbeam")
    beams.air = True
    for k in range(8):
        a, b = 2 * math.pi * k / 8, 2 * math.pi * (k + 1) / 8
        beams.face([(13.0 * math.sin(a), 0.4, 13.0 * math.cos(a)), (13.0 * math.sin(b), 0.4, 13.0 * math.cos(b)),
                    (8.5 * math.sin(b), top, 8.5 * math.cos(b)), (8.5 * math.sin(a), top, 8.5 * math.cos(a))],
                   [(0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0)], "moonbeam", (0.8, 0.8, 0.8))
    pool(beams, 0.0, 0.0, 0.0, 15.0, (0.16, 0.24, 0.40))

    # the seat of the Mirror Maiden: a dais against the east, the tall mirror on it, the altar before it
    m = room.mesh("mirror")
    with m.placed(yaw=90.0):
        for k, (r, y) in enumerate(((22.0, 1.5), (19.0, 3.0))):
            m.box(-16.0 + 3 * k, 16.0 - 3 * k, y - 1.5, y, G_R - r + 2.0, G_R, "dressed stone", tile=12.0,
                  faces="newt", tint=COOL)
        m.wall("s", G_R - 1.4, -7.4, 7.4, 6.0, 33.0, "mirror", whole=(0, 0, 1, 1), step=9.0)
        for x in (-8.0, 8.0):
            with m.placed((x, 3.0, G_R - 2.0)):
                m.lathe([(1.5, 0.0), (1.5, 1.0), (0.9, 1.6), (0.9, 30.6), (1.4, 31.4), (0.0, 33.6)], 8,
                        "silver scales", around=2.0, tile=4.0)
        m.box(-9.4, 9.4, 4.4, 6.0, G_R - 3.0, G_R - 0.6, "timber", tile=8.0)
        m.box(-9.4, 9.4, 33.0, 34.6, G_R - 3.0, G_R - 0.6, "timber", tile=8.0)
        with m.placed((0.0, 37.4, G_R - 2.0), yaw=180.0):
            m.roundel(3.6, 18, "medallion")
        z = G_R - 13.0
        m.box(-7.0, 7.0, 9.0, 10.0, z - 2.6, z + 2.6, "silver leaf", faces="nsewtb", whole=(0.1, 0.6, 0.9, 0.9),
              grain=False)
        for x in (-6.0, 6.0):
            m.box(x - 0.5, x + 0.5, 3.0, 9.0, z - 2.0, z - 1.0, "timber", tile=8.0, faces="nsew")
            m.box(x - 0.5, x + 0.5, 3.0, 9.0, z + 1.0, z + 2.0, "timber", tile=8.0, faces="nsew")
        with m.placed((0.0, 10.0, z)):
            m.lathe([(1.7, 0.0), (1.7, 0.5), (0.6, 0.9), (0.8, 1.4), (0.0, 1.4)], 8, "gilt", tile=8.0,
                    tint=(0.6, 0.7, 1.0))
        drape = room.mesh("drapes")
        with drape.placed(yaw=90.0):
            for side in (-1, 1):                # white cloths to either side of the mirror
                for n in range(5):
                    x0, x1 = side * (10.0 + 1.5 * n), side * (11.5 + 1.5 * n)
                    z0, z1 = (G_R - 4.4 - 0.8 * ((n + q) % 2) for q in (0, 1))
                    pts = [(x0, 7.0, z0), (x1, 7.0, z1), (x1, 35.0, z1), (x0, 35.0, z0)]
                    if side > 0:
                        pts = [pts[1], pts[0], pts[3], pts[2]]
                    drape.face(pts, None, "cloth", (0.72, 0.82, 1.0))
    with room.mesh("dragons").placed((G_R - 9.0, 0.0, -17.0), yaw=-90.0, scale=0.92) as d:
        d.lathe([(2.4, 2.0), (2.4, 32.0)], 8, "timber", tile=8.0)
        dragon(d, 1, "silver")
    with room.mesh("dragons").placed((G_R - 9.0, 0.0, 17.0), yaw=-90.0, scale=0.92) as d:
        d.lathe([(2.4, 2.0), (2.4, 32.0)], 8, "timber", tile=8.0)
        dragon(d, -1, "silver")
    x = G_R - 13.0
    scale_on_its_stand(room, (x, 11.4, 0.0), -90.0, False)
    chest(room, LID_SHUT, LID_OPEN, LID_GLOW, (22.0, 0.0, 32.0), yaw=205.0, scale=1.1)
    charms(room, (22.0, 0.0, 32.0), yaw=205.0)

    room.panel("the moon through the roof", (0.0, top - 3.0, 0.0), (0.0, 0.0, 0.0), 12.0, 12.0, 21000.0, MOON)
    for a in (35.0, 145.0, 215.0, 325.0):
        x, z = 30.0 * math.sin(math.radians(a)), 30.0 * math.cos(math.radians(a))
        with room.mesh("stands").placed((x, 0.0, z)) as s:
            lantern_of_stone(room, s, 0.95)
        room.lamp(f"stand {a:g}", (x * 0.93, 9.4, z * 0.93), 900.0, (0.78, 0.86, 1.0), size=1.2)
    room.lamp("before the mirror", (24.0, 22.0, 0.0), 1700.0, (0.62, 0.78, 1.0), size=3.0)
    dim(room, "shrine", (0.0, 34.0, 0.0), 7200.0, (0.52, 0.64, 1.0))

    # its floor to walk on: strips across the round
    rows, strips = 16, []
    reach = G_R - 1.4
    for k in range(rows):
        z0, z1 = (-reach + 2 * reach * (k + n) / rows for n in (0, 1))
        far = max(abs(z0), abs(z1))
        half = math.sqrt(max(0.0, (reach * 1.012) ** 2 - far ** 2))
        if half > 4.0:
            strips.append((-min(half, reach), min(half, reach), z0, z1, 0.0))
    room.walk([*strips],
              [(24.0, G_R, -16.6, 16.6), (33.4, 41.4, -21.6, -12.6), (33.4, 41.4, 12.6, 21.6),
               (16.6, 27.4, 27.0, 37.0),
               *((30.0 * math.sin(math.radians(a)) - 2.6, 30.0 * math.sin(math.radians(a)) + 2.6,
                  30.0 * math.cos(math.radians(a)) - 2.6, 30.0 * math.cos(math.radians(a)) + 2.6)
                  for a in (35.0, 145.0, 215.0, 325.0))])
    room.touch(4000, -G_R - 5.0, -G_R + 2.0, 0.0, 20.0, -9.0, 9.0)
    room.touch(4600, 23.6, 36.0, 0.0, 14.0, -8.0, 8.0)
    room.touch(4601, 17.0, 27.0, 0.0, 10.0, 26.6, 37.0)
    room.start(-24.0, 0.0, 0.0, 90.0)
    room.camera("view from the door", (-42.0, 24.0, 6.0), (20.0, 14.0, 0.0))


# --- 1G, the Hidden Grotto ------------------------------------------------------------------------------

def cave_reach(a):
    """How far the cave goes from its middle, by the way from the south toward the east."""
    return 40.0 + 7.0 * math.sin(2 * a + 0.5) + 5.0 * math.sin(3 * a + 2.1) + 4.0 * math.cos(a)


def in_cave(x, z, spare=0.0):
    return math.hypot(x, z) < cave_reach(math.atan2(x, z)) - spare


H_POOL = (15.0, -13.0, 17.0, 13.0)


def grotto(room):
    rng = random.Random(3632)
    m = room.mesh("cave")
    sides, levels = 34, [(0.0, 1.0), (6.0, 1.05), (13.0, 1.07), (21.0, 1.02), (29.0, 0.90), (37.0, 0.70),
                         (43.0, 0.42), (46.0, 0.0)]
    spots = {}
    for k in range(sides):
        a = 2 * math.pi * k / sides
        for j, (y, wide) in enumerate(levels):
            r = cave_reach(a) * wide + (rng.uniform(-3.0, 3.4) if 0 < j < 7 else 0.0)
            spots[k, j] = (r * math.sin(a), y + (rng.uniform(-2.4, 2.4) if 0 < j < 7 else 0.0), r * math.cos(a))
    mouth = {0, sides - 1}                              # the way out, in the south
    for k in range(sides):
        for j in range(len(levels) - 1):
            if k in mouth and j < 3:
                continue
            n = (k + 1) % sides
            corners = [spots[n, j], spots[k, j], spots[k, j + 1], spots[n, j + 1]]
            uvs = [((k + 1) * 0.35, j * 0.36), (k * 0.35, j * 0.36), (k * 0.35, (j + 1) * 0.36),
                   ((k + 1) * 0.35, (j + 1) * 0.36)]
            tint = mul((0.46, 0.50, 0.58), rng.uniform(0.82, 1.08))
            m.face(corners[:3], uvs[:3], "cave rock", tint, smooth=True)
            m.face([corners[0], corners[2], corners[3]], [uvs[0], uvs[2], uvs[3]], "cave rock", tint, smooth=True)
    south = cave_reach(0.0)
    edge = abs(spots[1, 0][0])
    out = south + 12.0
    for k, way in ((1, 1), (sides - 1,
                            -1)):            # the passage under the waterfall grows out of the cave's own edge
        for j in range(3):
            a, b = spots[k, j], spots[k, j + 1]
            far_a, far_b = (way * edge, a[1], out), (way * edge, b[1], out)
            corners = [a, far_a, far_b, b]
            uvs = [(p[2] / 20, p[1] / 20) for p in corners]
            if way < 0:
                corners, uvs = corners[::-1], uvs[::-1]
            m.face(corners, uvs, "cave rock", (0.34, 0.38, 0.46))
    top = [spots[sides - 1, 3], spots[0, 3], spots[1, 3]]
    for p, q in zip(top, top[1:]):
        corners = [p, q, (q[0], q[1], out), (p[0], p[1], out)]
        m.face(corners, [(c[0] / 20, c[2] / 20) for c in corners], "cave rock", (0.26, 0.30, 0.36))
    # the floor, with the pool let into it
    count = 34
    px, pz, rx, rz = H_POOL
    rim = []
    for k in range(count):
        a = 2 * math.pi * k / count
        wild = 1.0 + 0.08 * math.sin(3 * a) + 0.06 * math.sin(4 * a + 1.0)
        rim.append((px + rx * wild * math.sin(a), pz + rz * wild * math.cos(a)))
    ground = room.mesh("ground")
    for k in range(count):
        n = (k + 1) % count
        # from the pool's edge out to the wall, both seen from the pool's middle
        def wall_from(i):
            a = 2 * math.pi * i / count
            low, high = 0.0, 110.0
            for _ in range(24):
                middle = (low + high) / 2
                if in_cave(px + middle * math.sin(a), pz + middle * math.cos(a), -1.5):
                    low = middle
                else:
                    high = middle
            return px + low * math.sin(a), pz + low * math.cos(a)

        far0, far1 = wall_from(k), wall_from(n)
        for f0, f1 in ((0.0, 0.33), (0.33, 0.66), (0.66, 1.0)):
            def at(p, q, f):
                return p[0] + (q[0] - p[0]) * f, 0.0, p[1] + (q[1] - p[1]) * f

            points = [at(rim[k], far0, f1), at(rim[n], far1, f1), at(rim[n], far1, f0), at(rim[k], far0, f0)]
            ground.face(points, [(p[0] / 26, -p[2] / 26) for p in points], "cave rock", (0.44, 0.46, 0.50))
        ground.face([(rim[n][0], -2.6, rim[n][1]), (rim[k][0], -2.6, rim[k][1]), (rim[k][0], 0.0, rim[k][1]),
                     (rim[n][0], 0.0, rim[n][1])],
                    [((k + 1) * 0.3, 0), (k * 0.3, 0), (k * 0.3, 0.2), ((k + 1) * 0.3, 0.2)], "cave rock",
                    (0.30, 0.42, 0.46))
    ground.floor(0.0, -edge, edge, south - 2.0, south + 12.0, "cave rock", tile=26.0, tint=(0.40, 0.44, 0.50))
    m = room.mesh("water")
    m.floor(-1.2, px - 21.0, px + 21.0, pz - 17.0, pz + 17.0, "spring water", tile=22.0, step=7.0,
            tint=(0.75, 1.0, 1.05))
    # the waterfall from behind
    m = own(room, "waterfall", 5020, kind="walluv", params="[-1, 0, 0, 0, 0, 1, 0, 0, 0, -8]")
    m.air = True
    for f0, f1 in ((-1.0, 0.0), (0.0, 1.0)):
        for y0, y1 in ((-1.0, 13.0), (13.0, 27.0)):
            m.face([(edge * f1, y0, south + 8.0), (edge * f0, y0, south + 8.0), (edge * f0, y1, south + 8.0),
                    (edge * f1, y1, south + 8.0)],
                   [(-f1, y0 / 26), (-f0, y0 / 26), (-f0, y1 / 26), (-f1, y1 / 26)], "falling water",
                   (0.75, 0.90, 1.0))
    room.mesh("night outside").wall("s", south + 11.8, -edge - 1.0, edge + 1.0, -1.0, 27.0, "night",
                                    tint=(0.010, 0.030, 0.085))

    # stones that hang and stones that stand, and crystals that light the place
    m = room.mesh("dripstone")
    for _ in range(26):
        a, q = rng.uniform(0, 2 * math.pi), rng.uniform(0.30, 0.96)
        x, z = q * cave_reach(a) * math.sin(a), q * cave_reach(a) * math.cos(a)
        long_, wide = rng.uniform(4.0, 13.0), rng.uniform(0.9, 2.1)
        roof = 45.0 - 22.0 * q ** 2.6
        with m.placed((x, roof, z)):
            m.lathe([(0.0, -long_), (wide * 0.35, -long_ * 0.55), (wide, 0.0), (wide * 1.5, 3.0)], 6, "cave rock",
                    around=1.0, tile=12.0, tint=(0.42, 0.46, 0.54))
    stands = ((-28.6, 2.6, 9.0, 3.0), (-27.6, -3.0, 5.0, 2.2), (33.0, 15.0, 8.0, 2.8), (-14.0, -36.0, 10.0, 3.2),
              (-20.0, -33.0, 6.0, 2.4))
    for x, z, high, wide in stands:
        with m.placed((x, -0.4, z)):
            m.lathe([(wide, 0.0), (wide * 0.62, high * 0.35), (wide * 0.40, high * 0.75), (0.0, high)], 7,
                    "cave rock", around=1.0, tile=12.0, tint=(0.44, 0.48, 0.56))
    m = room.mesh("crystals")
    m.shadow = False
    glow = room.mesh("crystal light")
    glow.air = True
    for cx, cz, size in ((-35.0, -11.0, 1.0), (30.0, -19.0, 1.25), (-29.0, -31.0, 0.9), (31.0, 24.0, 0.85),
                         (36.0, 0.0, 0.7)):
        way = math.degrees(math.atan2(-cx, -cz))
        for k in range(6):
            lean, turn, long_ = rng.uniform(8, 46), rng.uniform(-80, 80), size * rng.uniform(4.0, 9.0)
            with m.placed((cx + rng.uniform(-2, 2), -0.4, cz + rng.uniform(-2, 2)), yaw=way + turn, pitch=lean):
                w = size * rng.uniform(0.7, 1.1)
                m.lathe([(w * 0.7, 0.0), (w, long_ * 0.72), (0.0, long_)], 5, "crystal" if k % 3 else "pale crystal",
                        smooth=False)
        shine(glow, (cx * 0.96, 5.0, cz * 0.96), 13.0 * size, (0.10, 0.34, 0.36), yaw=way)
        pool(glow, cx * 0.92, 0.0, cz * 0.92, 15.0 * size, (0.06, 0.22, 0.24))
        room.lamp(f"crystals {cx:g}", (cx * 0.88, 7.0, cz * 0.88), 1900.0 * size, (0.30, 0.92, 0.95), size=2.4)
    # the old shrine: a little red gate, and the chest behind it
    m = room.mesh("little gate")
    with m.placed((-11.0, 0.0, -24.0), yaw=20.0):
        for x in (-6.4, 6.4):
            with m.placed((x, 0.0, 0.0)):
                m.lathe([(1.4, 0.0), (1.4, 1.0), (0.75, 1.5), (0.7, 13.0)], 8, "red lacquer", around=1.0, tile=8.0)
        m.box(-8.0, 8.0, 10.0, 11.0, -0.5, 0.5, "red lacquer", tile=8.0)
        m.box(-9.4, 9.4, 13.0, 14.2, -0.8, 0.8, "red lacquer", tile=8.0)
        m.box(-10.2, 10.2, 14.2, 15.0, -1.1, 1.1, "timber", tile=8.0)
        path = [(5.8 * s, 10.0 - 1.7 * (1 - s * s), 0.7) for s in [k / 4 - 1 for k in range(9)]]
        m.tube(path, [0.2 + 0.32 * (1 - abs(k / 4 - 1)) for k in range(9)], 6, "rope", around=1.0, tile=4.0)
    chest(room, LID_SHUT, LID_OPEN, LID_GLOW, (-14.0, 0.0, -31.0), yaw=20.0, scale=1.1)
    for x, z in ((-2.6, -28.0), (-23.0, -20.6)):
        with room.mesh("lanterns of stone").placed((x, 0.0, z)) as s:
            lantern_of_stone(room, s, 0.8)
        room.lamp(f"shrine lantern {x:g}", (x + 1.0, 8.0, z + 3.0), 800.0, WARM, size=1.2)
    # the crack in the west wall, with the pilgrims' coins
    m = room.mesh("coins")
    for _ in range(46):
        x, z = -25.6 + rng.uniform(-2.4, 5.0), 13.4 + rng.uniform(-3.4, 3.4)
        with m.placed((x, 0.1 + rng.uniform(0.0, 0.5) * (x < -25.0), z), yaw=rng.uniform(0, 360),
                      pitch=rng.uniform(-14, 14)):
            m.lathe([(0.62, 0.0), (0.62, 0.14), (0.0, 0.14)], 7, "gilt", tile=3.0, smooth=False)
    for x, z, size in ((-26.0, 20.4, 4.4), (-29.4, 8.0, 3.4), (5.0, 3.6, 2.2), (31.0, 6.0, 3.0), (-3.0, -17.0, 1.9),
                       (12.0, 33.0, 3.6), (-12.0, 36.0, 3.2)):
        boulder(room.mesh("stones"), (x, 0.0, z), size, rng, (0.44, 0.48, 0.56))
    room.lamp("coins", (-20.0, 8.0, 12.6), 520.0, WARM, size=1.0)
    room.lamp("the pool's light", (px, 5.0, pz), 2600.0, (0.30, 0.85, 0.95), size=6.0, shadow=False)
    room.panel("moonlight through the water", (0.0, 12.0, south + 6.0), (0.0, 0.0, 0.0), 12.0, 18.0, 6500.0,
               (0.46, 0.68, 1.0))
    dim(room, "cave", (0.0, 28.0, 0.0), 7800.0, (0.42, 0.60, 1.0))

    rows = []
    cell = 4.0
    for k in range(28):
        z0 = -50.0 + cell * k
        inside = [x for x in [-52.0 + cell * i for i in range(27)]
                  if all(in_cave(p, q, 2.4) or (abs(p) < edge - 1.0 and south - 6.0 < q < south + 4.0)
                         for p in (x, x + cell) for q in (z0, z0 + cell))]
        if inside:
            rows.append((min(inside), max(inside) + cell, z0, z0 + cell, 0.0))
    solid = []
    for k in range(12):
        z0, z1 = pz - rz - 1.0 + (2 * rz + 2.0) * k / 12, pz - rz - 1.0 + (2 * rz + 2.0) * (k + 1) / 12
        z = min(abs(z0 - pz), abs(z1 - pz))
        half = (rx + 2.0) * math.sqrt(max(0.0, 1.0 - (z / (rz + 1.4)) ** 2))
        if half > 1.0:
            solid.append((px - half, px + half, z0, z1))
    solid += [(x - w, x + w, z - w, z + w) for x, z, _, w in stands]
    solid += [(x - s * 0.9, x + s * 0.9, z - s * 0.9, z + s * 0.9) for x, z,
              s in ((-26.0, 20.4, 4.4), (-29.4, 8.0, 3.4), (5.0, 3.6, 2.2), (31.0, 6.0, 3.0), (12.0, 33.0, 3.6),
                    (-12.0, 36.0, 3.2))]
    solid += [(-19.6, -8.6, -36.0, -26.6), (-4.8, -0.6, -30.0, -26.0), (-25.0, -21.0, -22.6, -18.6),
              (-18.4, -15.6, -24.0, -20.4), (-6.4, -3.6, -28.0, -25.0)]
    room.walk(rows, solid)
    room.touch(4000, -7.0, 7.0, 0.0, 20.0, south + 0.6, south + 10.0)
    room.touch(4600, -20.0, -8.0, 0.0, 10.0, -36.0, -26.0)
    room.touch(4601, -31.0, -22.6, 0.0, 9.0, 8.4, 18.4)
    room.start(0.0, 0.0, 30.0, 180.0)
    room.camera("view from the water", (2.0, 22.0, south - 2.0), (-2.0, 8.0, -14.0))


# --- 1H, the stair hall -----------------------------------------------------------------------------------

I_X, I_NORTH, I_SOUTH, I_TOP = 42.0, -44.0, 48.0, 78.0
I_LAND, I_FOOT, I_HEAD, I_HALF = 13.5, 10.0, -17.0, 13.0       # the landing's height; where the stair begins and ends


def stair_hall(room):
    m = room.mesh("floor")
    m.floor(0.0, -I_X, I_X, I_HEAD, I_SOUTH, "flagstones", tile=32.0,
            holes=[(-10.0, 10.0, I_FOOT, I_SOUTH), (-I_HALF, I_HALF, I_HEAD, I_FOOT)])
    m.floor(0.0, -10.0, 10.0, I_FOOT, I_SOUTH, "aisle stone", tile=20.0)
    m = room.mesh("stair")
    steps = 9
    deep = (I_FOOT - I_HEAD) / steps
    for k in range(steps):
        z, y = I_FOOT - deep * k, I_LAND * (k + 1) / steps
        for x0, x1, stuff in ((-I_HALF, -6.0, "dressed stone"), (-6.0, 6.0, "red lacquer"),
                              (6.0, I_HALF, "dressed stone")):
            m.wall("n", z, x0, x1, y - I_LAND / steps, y, stuff, tile=12.0)
            m.floor(y, x0, x1, z - deep, z, stuff, tile=12.0)
    for side in (-1, 1):                    # its sides, stepped, under a rail
        x0, x1 = sorted((I_HALF * side, (I_HALF + 2.0) * side))
        for k in range(steps):
            z, y = I_FOOT - deep * k, I_LAND * (k + 1) / steps + 1.4
            m.box(x0, x1, 0.0, y, z - deep, z, "dressed stone", tile=12.0, faces="ewst")
        m.box(x0 - 0.4, x1 + 0.4, 0.0, 6.4, I_FOOT, I_FOOT + 3.0, "dressed stone", tile=12.0)
        with m.placed(((I_HALF + 1.0) * side, 6.4, I_FOOT + 1.5)):
            lantern_of_stone(room, m, 0.85)
        room.lamp(f"stair foot {side}", ((I_HALF - 1.0) * side, 15.0, I_FOOT + 4.0), 1500.0, WARM, size=1.2)
    # the landing, and the wall under it with the two dragons
    m = room.mesh("landing")
    m.floor(I_LAND, -I_X, I_X, I_NORTH, I_HEAD, "boards", tile=24.0)
    for side, name in ((-1, "gold"), (1, "silver")):
        low, high = sorted(((I_HALF + 2.0) * side, I_X * side))
        m.wall("n", I_HEAD, low, high, 0.0, I_LAND - 1.6, "plaster", tile=32.0)
        m.box(low, high, I_LAND - 1.6, I_LAND + 0.6, I_HEAD - 0.4, I_HEAD + 1.0, "timber", tile=16.0, faces="sbt",
              step=9.0)
        picture(m, "n", I_HEAD + 0.3, low + 3.0, high - 3.0, 1.4, 10.8, f"{name} leaf",
                whole=(0.06, 0.28, 0.94, 0.76))
        m.box(low, high, I_LAND + 5.0, I_LAND + 6.0, I_HEAD - 0.6, I_HEAD + 0.6, "red lacquer", tile=8.0, step=9.0)
        m.box(low, high, I_LAND + 2.4, I_LAND + 3.0, I_HEAD - 0.4, I_HEAD + 0.4, "red lacquer", tile=8.0, step=9.0)
        for k in range(5):
            x = low + (high - low) * k / 4
            m.box(x - 0.7, x + 0.7, I_LAND, I_LAND + 7.0, I_HEAD - 0.7, I_HEAD + 0.7, "red lacquer", tile=8.0,
                  faces="nsew")
            with m.placed((x, I_LAND + 7.0, I_HEAD)):
                m.lathe([(1.0, 0.0), (0.6, 0.4), (1.0, 1.4), (0.0, 2.8)], 6, "gilt", tile=4.0)

    walls, trim = room.mesh("walls"), room.mesh("timbers")
    way_up = (-11.0, 11.0, I_LAND, I_LAND + 24.0)
    walls.wall("n", I_NORTH, -I_X, I_X, I_LAND, I_TOP, "plaster", tile=32.0, holes=[way_up])
    walls.wall("s", I_SOUTH, -I_X, I_X, 0.0, I_TOP, "plaster", tile=32.0, holes=[(-12.0, 12.0, 0.0, 24.0)])
    for looking, x in (("w", -I_X), ("e", I_X)):
        walls.wall(looking, x, I_NORTH, I_SOUTH, 0.0, I_TOP, "plaster", tile=32.0)
        for z in (I_SOUTH - 1.3, 26.0, 4.0, -18.0, I_NORTH + 1.3):
            post(trim, looking, x, z, 0.0, I_TOP - 4.0, half=1.6, deep=1.8, material="red lacquer")
        for y in (44.0, 62.0):                  # galleries of lit paper, one over the other
            for a, b in ((27.6, I_SOUTH - 2.6), (5.6, 24.4), (-16.4, 2.4), (I_NORTH + 2.6, -19.6)):
                walls.wall(looking, x + (0.4 if looking == "w" else -0.4), a, b, y, y + 10.0, "shoji",
                           whole=(0, 0, 2, 1))
            rail(trim, looking, x, I_NORTH, I_SOUTH, y - 2.4, y - 0.4, 3.6, "timber")
            rail(trim, looking, x, I_NORTH, I_SOUTH, y + 10.2, y + 11.6, 1.8, "timber")
        hanging(trim, looking, x, 37.0, 6.4, 12.0, 38.0, "banner")
        hanging(trim, looking, x, -7.0, 6.4, 16.0, 40.0, "banner")
        rail(trim, looking, x, I_HEAD, I_SOUTH, 0.0, 3.0, 1.0, "dressed stone", tile=12.0)
        scroll = room.mesh("lattice")
        scroll.wall(looking, x + (0.3 if looking == "w" else -0.3), 7.0, 23.0, 10.0, 34.0, "window")
    for looking, at, base in (("n", I_NORTH, I_LAND), ("s", I_SOUTH, 0.0)):
        for x in (-I_X + 1.3, -17.0, 17.0, I_X - 1.3):
            post(trim, looking, at, x, base, I_TOP - 4.0, half=1.6, deep=1.8, material="red lacquer")
        for y in (44.0, 62.0):
            for a, b in ((-I_X + 2.8, -18.8), (-15.2, 15.2), (18.8, I_X - 2.8)):
                walls.wall(looking, at + (0.4 if looking == "n" else -0.4), a, b, y, y + 10.0, "shoji",
                           whole=(0, 0, 3 if b - a > 25 else 2, 1))
            rail(trim, looking, at, -I_X, I_X, y - 2.4, y - 0.4, 3.6, "timber")
            rail(trim, looking, at, -I_X, I_X, y + 10.2, y + 11.6, 1.8, "timber")
    ceiling = room.mesh("ceiling")
    ceiling.floor(I_TOP, -I_X, I_X, I_NORTH, I_SOUTH, "coffers", tile=11.0, step=14.0, under=True)
    for z in (26.0, 4.0, -18.0):
        ceiling.box(-I_X, I_X, I_TOP - 6.0, I_TOP - 2.0, z - 1.6, z + 1.6, "timber", faces="nsb", step=14.0)

    # the seal door from within, standing open a little: the hall's light in the gap
    m = room.mesh("seal door")
    back = opening(m, "s", I_SOUTH, -12.0, 12.0, 0.0, 24.0, 3.0, "dressed stone")
    picture(m, "s", back, 0.15, 12.0, 0.0, 24.0, "silver seal")
    picture(m, "s", back, -12.0, -0.15, 0.0, 24.0, "gold seal")
    for side in (-1, 1):
        m.box(*sorted((12.0 * side, 15.0 * side)), 0.0, 24.0, I_SOUTH - 1.8, I_SOUTH, "dressed stone", tile=12.0,
              faces="ewn", step=8.0)
    m.box(-16.4, 16.4, 24.0, 27.4, I_SOUTH - 2.4, I_SOUTH, "dressed stone", tile=12.0, faces="ewntb", step=8.0)
    # the way up to the Wind Galleries: a stair into the wall, a cold light above
    m = room.mesh("way up")
    back = opening(m, "n", I_NORTH, *way_up, 14.0, "plaster", tile=32.0)
    for k in range(7):
        z, y = I_NORTH - 1.0 - 2.0 * k, I_LAND + 1.8 * (k + 1)
        m.wall("n", z, -11.0, 11.0, y - 1.8, y, "boards", tile=12.0)
        m.floor(y, -11.0, 11.0, z - 2.0, z, "boards", tile=12.0)
    picture(m, "n", back + 0.1, -11.0, 11.0, I_LAND + 12.6, I_LAND + 24.0, "window", whole=(0, 0, 2, 1))
    for side in (-1, 1):
        m.box(*sorted((11.0 * side, 13.6 * side)), I_LAND, I_LAND + 25.0, I_NORTH, I_NORTH + 2.4, "red lacquer",
              tile=8.0, faces="ews", step=9.0)
    m.box(-17.0, 17.0, I_LAND + 25.0, I_LAND + 27.4, I_NORTH, I_NORTH + 3.4, "red lacquer", tile=8.0, step=9.0)
    m.box(-18.4, 18.4, I_LAND + 27.4, I_LAND + 28.6, I_NORTH, I_NORTH + 4.0, "gilt", tile=8.0, step=9.0)

    m = room.mesh("columns")
    for x, name, turn in ((-26.0, "gold", 1), (26.0, "silver", -1)):
        column(m, x, 20.0)
        m.box(x - 1.6, x + 1.6, 38.6, 41.6, 18.4, 21.6, "timber", tile=8.0, faces="nsew")
        with m.placed((x, 41.6, 20.0)):
            m.lathe([(0.0, 0.0), (3.4, 0.4), (4.2, 2.2), (2.4, 4.6), (3.2, 6.4), (0.0, 11.0)], 8, "gilt", around=2.0,
                    tile=8.0)
        with room.mesh(f"{name} dragon").placed((x, 0.0, 20.0)) as d:
            dragon(d, turn, name)
    for x, y, z in ((0.0, 50.0, 24.0), (-20.0, 50.0, -4.0), (20.0, 50.0, -4.0), (-30.0, 34.0, -31.0),
                    (30.0, 34.0, -31.0), (0.0, 58.0, 0.0)):       # those the camera may pass, well above it
        hung_lantern(room, x, y, z, I_TOP - 6.0, watts=5200.0, scale=1.35)
    room.panel("light from above", (0.0, I_LAND + 20.0, I_NORTH - 10.0), (0.0, I_LAND, -10.0), 16.0, 9.0, 3600.0,
               MOON)
    dim(room, "hall", (0.0, 40.0, 20.0), 9500.0, (0.66, 0.68, 0.95))
    dim(room, "landing", (0.0, 44.0, -26.0), 4200.0, (0.62, 0.68, 1.0))

    room.walk([(-I_X + 1.0, I_X - 1.0, I_NORTH + 1.0, I_HEAD, I_LAND),
               (-I_HALF, I_HALF, I_HEAD, I_FOOT, (I_LAND, 0.0), "z"),
               (-I_X + 1.0, I_X - 1.0, I_HEAD + 1.0, I_SOUTH - 1.0, 0.0)],
              [(-I_X + 1.0, -I_HALF, I_HEAD - 1.0, I_HEAD), (I_HALF, I_X - 1.0, I_HEAD - 1.0, I_HEAD),
               (-I_HALF - 2.4, -I_HALF, I_HEAD, I_FOOT + 3.2), (I_HALF, I_HALF + 2.4, I_HEAD, I_FOOT + 3.2),
               *((x - 4.4, x + 4.4, 15.6, 24.4) for x in (-26.0, 26.0))])
    room.touch(4000, -11.0, 11.0, 0.0, 24.0, I_SOUTH - 1.6, I_SOUTH + 5.0)
    room.touch(4600, -10.0, 10.0, I_LAND, I_LAND + 20.0, I_NORTH - 6.0, I_NORTH + 1.8)
    room.touch(4601, 18.0, 38.0, 0.0, 11.0, I_HEAD - 2.0, I_HEAD + 1.4)
    room.start(0.0, 0.0, 26.0, 180.0)
    room.camera("view from the seal door", (4.0, 24.0, 46.0), (0.0, 18.0, -20.0))


ROOMS = {"c": corridor, "d": gold_shrine, "e": storeroom, "f": koi_garden, "g": silver_shrine, "h": grotto,
         "i": stair_hall}


def main(letter, pictures, out):
    room = Room(pictures, KINDS)
    room.zone = encounters.ZONE if letter in encounters.ROOMS else None
    ROOMS[letter](room)
    room.save(out)
    print(f"wrote {out}: {sum(len(m.points) for m in room.meshes.values())} points, "
          f"{sum(len(m.faces) for m in room.meshes.values())} faces in {len(room.meshes)} objects")


if __name__ == "__main__":
    main(*(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]))
