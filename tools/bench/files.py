#!/usr/bin/env python3
"""The files the bench plays instead of a disc's (docs/offline-bench.md), every one made here from nothing.

    files.py <folder>

  empty.gcm               a GameCube disc image with nothing on it, for the port to stand its files folder on
  disc/                   what every place needs: the player (boxes), the panels' picture, level tables of zeros
  sky/field/              the world map: a ship, the sky, 42 cells of cloud, and an island to stand in for Yafutoma
  fight/mods/             two party members in a mod of their own, with a few plain motions
"""
import math
import os
import random
import struct
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path[:0] = [os.path.join(ROOT, "tools", "models"), os.path.join(ROOT, "tools", "mods", "dragon_pearl")]
import ground                       # noqa: E402
import mld_write                    # noqa: E402
import new_model                    # noqa: E402
import ninja_write as nw            # noqa: E402
import pearl_textures as textures   # noqa: E402
import room                         # noqa: E402
from pearl_file import FADING, Paint, Part, model_file      # noqa: E402

YAFUTOMA = (-5000.0, 20.0, 900.0)
SIDES = [((0, 2, 3, 1), (0, 0, -1)), ((4, 5, 7, 6), (0, 0, 1)), ((0, 1, 5, 4), (0, -1, 0)),
         ((2, 6, 7, 3), (0, 1, 0)), ((0, 4, 6, 2), (-1, 0, 0)), ((1, 3, 7, 5), (1, 0, 0))]


def save(data, *path):
    path = os.path.join(*path)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(data)


def corner(lo, hi, k):
    return [(hi if k & 1 else lo)[0], (hi if k & 2 else lo)[1], (hi if k & 4 else lo)[2]]


def rgba(r, g, b, a=1.0):
    return int(r * 255) << 24 | int(g * 255) << 16 | int(b * 255) << 8 | int(a * 255)


def box(lo, hi, colour):
    return [([corner(lo, hi, k) for k in f], n, [rgba(*colour)] * 4) for f, n in SIDES]


def node(model=None):
    return nw.WNode(0, (0.0, 0.0, 0.0), (0, 0, 0), (1.0, 1.0, 1.0), model)


def drawn(quads, clear=False):
    """The node of quads: [((4 corners), normal, (4 colours))]."""
    records, strips = [], []
    for corners, n, colours in quads:
        at = len(records)
        for k in (0, 1, 3, 2):
            records.append((list(map(float, corners[k])), list(map(float, n)), colours[k]))
        strips.append((False, [(at + k, None) for k in range(4)]))
    ops = [("material", 0x13 | 4 << 11 | 5 << 8, [0xFFFF] * 4)]
    for i in range(0, len(strips), 400):
        ops.append(("strip", 0x40 | (0x03 | (0x10 if clear else 0)) << 8, len(strips[i:i + 400]), strips[i:i + 400]))
    return node(nw.WModel([(0x2A, 0, 0, records)], ops))


def tree(root):
    nodes = [root]
    for n in nodes:
        nodes += n.children
    new_model.identity_flags(nodes)
    return nw.njcm([root])


def empty_disc():
    """A header, an empty apploader, a program of 32 bytes and a file table that holds the root alone."""
    apploader, program, table = 0x2440, 0x2500, 0x2700
    image = bytearray(0x4000)
    image[0:6] = b"GEAE8P"                                      # the game's number, which the port asks for
    struct.pack_into(">I", image, 0x1C, 0xC2339F3D)             # the GameCube disc's magic word
    image[0x20:0x27] = b"harness"
    root = struct.pack(">III", 0x01000000, 0, 1) + b"\0"        # one entry, no names
    struct.pack_into(">IIII", image, 0x420, program, table, len(root), len(root))
    image[apploader:apploader + 10] = b"2003/01/01"
    struct.pack_into(">III", image, apploader + 0x10, 0x81200000, 0x20, 0)
    struct.pack_into(">I", image, program, 0x100)               # its first text, at 0x100 ...
    struct.pack_into(">I", image, program + 0x48, 0x80003100)   # ... for 0x80003100 ...
    struct.pack_into(">I", image, program + 0x90, 0x20)         # ... 32 bytes
    struct.pack_into(">I", image, program + 0xE0, 0x80003100)   # the entry point
    image[table:table + len(root)] = root
    return bytes(image)


def player():
    """One record objPlayerAct with the key 50100 (Vyse), nine models (the task takes the texture lists of items 1 to
    8, and the shadow from items 1 and 2) and 64 motions that hold the body still."""
    body = drawn(box((-2.5, 0, -1.5), (2.5, 7, 1.5), (0.22, 0.31, 0.49))
                 + box((-3, 7, -2), (3, 14, 2), (0.18, 0.44, 0.69))
                 + box((-2, 14, -2), (2, 18, 2), (0.88, 0.72, 0.60))
                 + box((-1, 14.5, 2), (1, 16, 5), (0.75, 0.25, 0.19)))
    # The body's volume: a child of the root with exactly eight corners, a capsule (material attribute bits 11 to 13
    # = 2). Without one player_act_update writes through a null list (player_change.c).
    corners = [([x, y, z], [0.0, 1.0, 0.0], None) for y in (16.0, 2.0) for x in (-4.0, 4.0) for z in (4.0, -4.0)]
    strips = [(False, [(i, None) for i in row]) for row in ((0, 1, 2, 3), (4, 5, 6, 7))]
    body.children = [node(nw.WModel([(0x29, 0, 0, corners)], [("material", 0x11 | 2 << 11 | 5 << 8, [0xFFFF, 0xFFFF]),
                                                              ("strip", 0x40 | 0x03 << 8, len(strips), strips)]))]
    model = mld_write.Model(tree(body), nw.njtl([]))
    # A motion holds one entry for every node of the tree, the volume's too: the walk reads past a shorter one.
    still = {"pos": [(0, (0.0, 0.0, 0.0)), (29, (0.0, 0.0, 0.0))], "ang": [(0, (0, 0, 0)), (29, (0, 0, 0))]}
    return mld_write.write([mld_write.Record("objPlayerAct", 50100, params=[-1, 0, 0, 0, 0, 0, 0, 0],
                                             models=[model] * 9, motions=[nw.nmdm(30, 3, 2, [still, still])] * 64)])


def panel():
    """In the place of the battle's shared pictures (stsicon.mld): one square with a picture."""
    corners = [([x, y, 0.0], [0.0, 0.0, 1.0], 0xFFFFFFFF) for x, y in ((0, 0), (1, 0), (1, 1), (0, 1), (2, 2))]
    strip = (False, [(0, (0, 0)), (1, (1024, 0)), (3, (0, 1024)), (2, (1024, 1024))])
    leaf = node(nw.WModel([(0x2A, 0, 0, corners)], [("material", 0x11 | 1 << 11, [0xFFFF, 0xFFFF]),
                                                    ("texture", 0x0408, 0x4000, None),
                                                    ("strip", 0x42 | 3 << 8, 1, [strip])]))
    root, child = node(), node()
    root.children, child.children = [child], [leaf]
    picture = nw.gvr_new(np.full((16, 16, 4), 200, np.uint8), new_model.GLOBAL_INDEX, mipmaps=True)
    record = mld_write.Record("icon", 0, params=[-1, 0, 0, 0, 0, 1, 0, 0], textures=["harness_icon"],
                              models=[mld_write.Model(tree(root), nw.njtl([("harness_icon", 0)]))])
    return mld_write.write([record], [("harness_icon", picture)])


# --- the world map ------------------------------------------------------------------------------------


def rings(rows, colours, sides=20, inward=False):
    """A turned body: rows of (radius, height)."""
    out = []
    for (r0, y0), (r1, y1), c0, c1 in zip(rows, rows[1:], colours, colours[1:]):
        for s in range(sides):
            a, b = (2 * math.pi * k / sides for k in (s, s + 1))
            p = [(r0 * math.sin(a), y0, r0 * math.cos(a)), (r0 * math.sin(b), y0, r0 * math.cos(b)),
                 (r1 * math.sin(b), y1, r1 * math.cos(b)), (r1 * math.sin(a), y1, r1 * math.cos(a))]
            middle, slope = (a + b) / 2, math.atan2(r0 - r1, y1 - y0)
            n = (math.sin(middle) * math.cos(slope), math.sin(slope), math.cos(middle) * math.cos(slope))
            col = [rgba(*c0), rgba(*c0), rgba(*c1), rgba(*c1)]
            out.append((p[::-1], tuple(-v for v in n), col[::-1]) if inward else (p, n, col))
    return out


def params(draw, flags=0x10, order=6000):
    """order: word 3, minus which is the task's priority. The world map's cells run before the camera is set."""
    p = list(room.PARAMS)
    p[3], p[4], p[room.DRAW] = order, flags, draw
    return p


def one(root):
    return [mld_write.Model(tree(root), nw.njtl([]))]


def level(y, half=(8600.0, 7400.0), step=8):
    """A floor (or a ceiling) over the whole map."""
    out = []
    for i in range(step):
        for k in range(step):
            x0, x1 = (-half[0] + 2 * half[0] * v / step for v in (i, i + 1))
            z0, z1 = (-half[1] + 2 * half[1] * v / step for v in (k, k + 1))
            a, b, c, d = (x0, y, z0), (x0, y, z1), (x1, y, z1), (x1, y, z0)
            out += [ground.Triangle((a, b, c), 0), ground.Triangle((a, c, d), 0)]
    return ground.write_grnd(out)


def ship():
    """A blue hull, a white deck, engines. Its nose is at +z: heading 0 (ship_forward_speed_step). With it, what it
    may not leave: a floor at -260 and a ceiling at 402."""
    hull, white, gold = (0.16, 0.30, 0.62), (0.86, 0.88, 0.92), (0.85, 0.68, 0.25)
    quads = (box((-0.55, -0.7, -3.2), (0.55, 0.35, 3.6), hull) + box((-0.32, -0.5, 3.6), (0.32, 0.1, 4.8), gold)
             + box((-0.5, 0.35, -2.8), (0.5, 0.5, 2.4), white) + box((-0.35, 0.5, -2.4), (0.35, 1.3, -0.6), white)
             + box((-2.1, -0.15, -1.4), (2.1, 0.0, 0.4), hull) + box((-2.4, -0.45, -1.9), (-1.9, 0.25, 0.8), white)
             + box((1.9, -0.45, -1.9), (2.4, 0.25, 0.8), white) + box((-0.08, 1.3, -1.5), (0.08, 2.5, -1.2), gold)
             + box((-0.9, 0.5, -3.6), (0.9, 0.62, -2.5), hull))
    root = drawn(quads)
    root.children = room.touch_box([-4.0] * 3, [4.0] * 3, "sphere").children
    return mld_write.write([
        mld_write.Record("fldShip", 50, number=0, params=[-1, 0, 0, 0, 0, 0, 0, 0, 1], models=one(root)),
        mld_write.Record("floor", 1, number=1, params=room.PARAMS, ground=[level(-260.0)]),
        mld_write.Record("ceiling", 2, number=2, params=room.PARAMS, ground=[level(402.0)])])


def sky():
    """The dome, from haze below to blue above. Its normals look so to the light (world.c) that with the ambient tint
    it makes white."""
    rows = [(math.cos(t) * 9000, math.sin(t) * 9000) for t in map(math.radians, range(-90, 91, 12))]
    away = (0.259, 0.880, 0.397)

    def shade(y):
        t = max(0.0, min(1.0, (y / 9000 + 0.15) / 0.8))
        return tuple(a + (b - a) * t for a, b in zip((0.86, 0.92, 0.98), (0.20, 0.42, 0.80)))

    quads = [(p, away, col) for p, _, col in rings(rows, [shade(y) for _, y in rows], 24, True)]
    return mld_write.write([mld_write.Record("fldSky", 60, params=params(1, 1), models=one(drawn(quads)))])


def clouds(chance):
    n, half = 24, 1200.0
    height = [[0.0] * (n + 1) for _ in range(n + 1)]
    for _ in range(46):
        cx, cz, r = chance.uniform(-1, 1), chance.uniform(-1, 1), chance.uniform(0.12, 0.34)
        h = chance.uniform(0.3, 0.9)
        for i in range(1, n):
            for k in range(1, n):
                d = math.hypot(2 * i / n - 1 - cx, 2 * k / n - 1 - cz) / r
                if d < 1:
                    height[i][k] = min(1.0, height[i][k] + h * (1 - d * d) ** 2)
    out = []
    for i in range(n):
        for k in range(n):
            corners = [(i, k), (i, k + 1), (i + 1, k + 1), (i + 1, k)]
            thick = [0.8 * height[p][q] for p, q in corners]
            if max(thick) > 0.016:
                at = [(2 * half * p / n - half, 0.0, 2 * half * q / n - half) for p, q in corners]
                out.append((at, (0, 1, 0), [rgba(1, 1, 1, v) for v in thick]))
                out.append((at[::-1], (0, -1, 0), [rgba(0.9, 0.93, 0.98, v) for v in thick[::-1]]))
    return drawn(out, True)


def land():
    rock, grass, sand = (0.42, 0.34, 0.27), (0.35, 0.55, 0.25), (0.75, 0.68, 0.5)
    quads = rings([(4, -90), (38, -52), (92, -16), (120, 0), (112, 5), (70, 14), (28, 34), (0.1, 40)],
                  [rock, rock, rock, sand, sand, grass, grass, grass], 18)
    for x, z in ((70, 40), (50, 66), (84, 10), (-60, 52), (20, 84), (-20, 80)):
        quads += box((x - 6, 8, z - 5), (x + 6, 18, z + 5), (0.5, 0.36, 0.22))
        quads += box((x - 8, 18, z - 7), (x + 8, 21, z + 7), (0.7, 0.2, 0.16))
    return drawn(quads)


def cells(folder):
    """42 cells of the cloud layer at 150, and in one of them the island with its landing 4035."""
    chance = random.Random(8)
    x, y, z = YAFUTOMA
    for row in range(6):
        for column in range(7):
            records = [mld_write.Record("fldIsland", 70, number=0, models=one(clouds(chance)),
                                        position=(8400 - 2400 * column - 1200, 150.0, 7200 - 2400 * row - 1200),
                                        params=params(1 | room.CLEAR, 0, order=1000))]
            if (row, column) == (int((7200 - z) / 2400), int((8400 - x) / 2400)):
                records += [mld_write.Record("fldIsland", 71, number=1, position=(x, y - 20, z), params=params(0),
                                             models=one(land())),
                            mld_write.Record("fldName", 4035, number=2, position=(x, y, z + 100), params=room.PARAMS)]
            save(mld_write.write(records), folder, f"fiel{5 - row}{column}a.mld")


# --- the party ----------------------------------------------------------------------------------------

SKIN, BOOT, BELT = (236, 188, 150), (110, 66, 40), (200, 70, 40)
KEY = np.array([0.4, 0.75, 0.5]) / np.linalg.norm([0.4, 0.75, 0.5])
NOTHING = "return effects { scene(action(99)) { se_request { start = 0 } } }\n"
PROGRAM = """
local function r(a, slot, m, f, s)
  return record { action = a, type = 1, slot = slot, motion = m, flags = f, speed = s, blend = 1.0 }
end
return actions {
  record { action = 0, type = 0, slot = "enemy", speed = 1.6, blend = 12.0, height = 5 },
  r(1, "entrance", 3, 0x08000000, 0.0),
  r(2, "acting", 0, 0x00800000, 4.0), r(7, "acting", 0, 0x00800000, 4.0),
  r(4, "acting", 1, 0x08000000, 3.0), r(5, "acting", 1, 0x08000000, 3.0), r(8, "acting", 1, 0x08000000, 3.0),
  r(6, "acting", 3, 0x01000000, 3.0),
  r(0x0B, "reaction", 2, 0x0C000000, 0.0), r(0x20, "reaction", 2, 0x0C000000, 0.0),
  r(0x0D, "reaction", 2, 0x0C000000, 0.0), r(0x0C, "reaction", 2, 0x0C000000, 0.0),
}
"""


def loft(corners, faces, rows, colours, sides=10):
    """A body through rings [(x, y, z, rx, rz)] from the bottom up, shaded by one light."""
    grid = []
    for (x, y, z, rx, rz), colour in zip(rows, colours):
        grid.append([])
        for a in (2 * math.pi * k / sides for k in range(sides)):
            n = np.array([math.sin(a), 0.15, math.cos(a)]) / math.hypot(1.0, 0.15)
            v = 0.42 + 0.58 * max(0.0, float(n @ KEY))
            grid[-1].append(len(corners))
            corners.append(((x + rx * math.sin(a), y, z + rz * math.cos(a)), tuple(n),
                            tuple(int(min(255, q * v)) // 10 * 10 for q in colour)))
    for a, b in zip(grid, grid[1:]):
        for k in range(sides):
            m = (k + 1) % sides
            faces += [(a[k], a[m], b[m]), (a[k], b[m], b[k])]
    for k in range(1, sides - 1):
        faces += [(grid[-1][0], grid[-1][k], grid[-1][k + 1]), (grid[0][0], grid[0][k + 1], grid[0][k])]


def member(name, dress, hair, folder):
    """A party member's model and program, with four motions: stands, strikes, is hit, runs."""
    corners, faces = [], []

    def limb(a, b, ra, rb, colour):
        rows = [(*(np.array(a) + (np.array(b) - a) * t), *(ra + (rb - ra) * t,) * 2) for t in (0, 0.33, 0.66, 1)]
        loft(corners, faces, rows, [colour] * 4, 7)

    for s in (-1, 1):
        limb((1.3 * s, 0, 0.2), (1.2 * s, 4.2, 0), 0.95, 0.85, BOOT)
        limb((1.2 * s, 4.2, 0), (1.0 * s, 7.6, 0), 0.7, 0.95, SKIN)
        limb((4.2 * s, 9.2, 1.4), (1.7 * s, 12.6, 0), 0.5, 0.75, SKIN)
        limb((5.8 * s, 14.0, -1.2), (1.6 * s, 15.6, -0.6), 0.35, 1.0, hair)
    loft(corners, faces, [(0, 6.6, 0, 2.9, 2.6), (0, 8.8, 0, 1.75, 1.35), (0, 10.4, 0, 1.6, 1.15),
                          (0, 12.6, 0, 1.9, 1.25), (0, 13.4, 0, 0.8, 0.8)], [dress, dress, BELT, dress, dress])
    loft(corners, faces, [(0, 13.2, 0.1, 0.9, 0.9), (0, 14.0, 0.2, 1.7, 1.7), (0, 15.6, 0.1, 2.0, 1.95),
                          (0, 17.0, -0.1, 1.7, 1.7), (0, 18.0, -0.2, 0.7, 0.7)], [SKIN, SKIN, SKIN, hair, hair])
    loft(corners, faces, [(0, 13.6, -0.7, 1.7, 1.4), (0, 15.6, -0.6, 2.25, 1.9), (0, 17.2, -0.4, 1.9, 1.8),
                          (0, 18.2, -0.3, 0.6, 0.6)], [hair] * 4)
    # An actor's corners carry no colour, only what fades: the colours are a picture's.
    colours = sorted({c for _, _, c in corners})
    picture, spot = np.zeros((64, 64, 3)), {}
    for k, c in enumerate(colours):
        u, v = k % 16 * 4, k // 16 * 4
        picture[v:v + 4, u:u + 4] = np.array(c) / 255
        spot[c] = ((u + 2) / 64, (v + 2) / 64)
    body, paint = Part("body"), Paint("bench_" + name)
    made = [body.corner(at, n, (255, 255, 255, 255)) for at, n, _ in corners]
    for face in faces:
        body.face(paint, *((body, made[i], spot[corners[i][2]]) for i in face))
    root = Part(name)
    for k in range(100):                    # the game hides some of a party member's nodes by number (weapons)
        root.add(Part(f"n{k}"))
    root.add(body)
    root.add(Part("aim", (0, 11, 0)))

    def motion(frames, pose):
        keys = [pose(i / (frames - 1)) for i in range(frames)]
        return frames, {body: {"pos": np.array([k[0] for k in keys], float),
                               "ang": np.array([k[1] for k in keys], float) * 65536 / 360}}

    def arch(u):
        return math.sin(math.pi * u)

    motions = [motion(41, lambda u: ((0, 0.25 * math.sin(2 * math.pi * u), 0), (0, 0, 0))),
               motion(25, lambda u: ((0, 1.5 * arch(u), 7 * arch(u)), (18 * arch(u), 0, 0))),
               motion(21, lambda u: ((0, 0, -4 * arch(u)), (-20 * arch(u), 0, 0))),
               motion(17, lambda u: ((0, abs(math.sin(2 * math.pi * u)), 0), (10, 0, 0)))]
    data, _ = model_file(name, [root], {"bench_" + name: textures.opaque(picture, "rgb565")}, kind=FADING,
                         motions=motions)
    save(data, folder, "files", "bchara", name + ".mld")
    save(PROGRAM.encode(), folder, "effects", "bchara", name + "_std.lua")
    save(NOTHING.encode(), folder, "effects", "bchara", name + "0_std.lua")


def write(folder):
    save(empty_disc(), folder, "empty.gcm")
    for place in ("disc", "sky", "fight/loose"):
        save(bytes(0xB74), folder, place, "harness", "growth.bin")
        save(panel(), folder, place, "harness", "stsicon.mld")
    for place in ("disc", "sky"):
        save(player(), folder, place, "player.mld")
    save(ship(), folder, "sky", "field", "a099k.mld")
    save(sky(), folder, "sky", "field", "fielsky.mld")
    cells(os.path.join(folder, "sky", "field"))
    party = os.path.join(folder, "fight", "mods", "aaa_standins")
    save(b"name: Stand-ins\nversion: 1\n", party, "mod.txt")
    member("ma000", (70, 110, 200), (90, 60, 40), party)
    member("ma001", (240, 178, 56), (226, 104, 40), party)
    save(panel(), party, "files", "beff", "e1800000.mld")
    for name in ("damage", "common"):
        save(NOTHING.encode(), party, "effects", "bchara", name + "_std.lua")
    print("made the stand-in files in", folder)


if __name__ == "__main__":
    write(sys.argv[1])
