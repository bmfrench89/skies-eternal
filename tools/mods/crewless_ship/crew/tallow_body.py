"""Tallow: his skin, coat and boots painted; his moustache, spectacles, cap, scarf, can and pole, on his bones."""

import math

import numpy as np

import tallow_shape as shape
from tallow_shape import ELBOW, EYE, FRAME, HANDLE, WRIST
from people import HALF, small      # noqa: I001  (it finds the folder of the next)
from bones import Rig, hand_at_rest, unit
from gear import Patches, Things, lay, step_of, wear
from paint import Sheet, mix, noise, opaque, smooth, tone
from pearl_file import Paint, Part
from trims import across, gold, plain, wood

SKIN, GEAR = 512, 256
HAND = 1.1          # his hands, against their clay

# his pole: upright at rest beside him; how far up it each thing is
POLE = np.array([9.0, 0.0, 2.0])
TOP = 40.5          # the head of the shaft
FLAME = 43.2        # the middle of the flame
HOOK = POLE + (-2.5, TOP - 2.6, 0.0)        # the crook of the hook, where a lamp's ring would lie

TAILS = {"tailL": ((3.0, 12.6, 0.2), (3.6, 9.0, 0.3)), "tailR": ((-3.0, 12.6, 0.2), (-3.6, 9.0, 0.3)),
         "tailB": ((0.0, 12.6, -2.8), (0.0, 9.0, -3.3))}
MOUSTACHE = ((0.55, 24.3, 4.1), (2.7, 22.4, 4.7))       # on the side +x: where it begins, where its end begins
BROW = (1.15, 27.55, 3.25)
TASSEL = ((-4.3, 30.6, 0.2), (-4.7, 28.3, 0.4))
CAN = (-3.6, 13.9, 1.5)
SCARF = (1.2, 21.0, 2.3)
RIGHT_HANDS = {"rfist": "fist", "ropen": "hand", "rpoint": "point"}      # his right hand is one of three


def joints():
    out = FRAME.joints()
    wrist = tuple(WRIST * (-1, 1, 1))
    for name in RIGHT_HANDS:
        out[name] = ("handR", wrist, ())
    for s, side in (("L", 1), ("R", -1)):
        out["brow" + s] = ("head", (BROW[0] * side, *BROW[1:]), ())
        root, half = (np.array(p) * (side, 1, 1) for p in MOUSTACHE)
        out["must" + s + "1"] = ("head", tuple(root), ())
        out["must" + s + "2"] = ("must" + s + "1", tuple(half), ())
    out["tassel1"] = ("head", TASSEL[0], ())
    out["tassel2"] = ("tassel1", TASSEL[1], ())
    for name, (root, half) in TAILS.items():
        out[name + "1"] = ("pelvis", root, HALF)
        out[name + "2"] = (name + "1", half, HALF)
    out["can"] = ("pelvis", CAN, ())
    out["scarf"] = ("chest", SCARF, ())
    out["pole"] = ("base", tuple(POLE), ())
    return out


# --- his skin and clothes -------------------------------------------------------------------------

FLESH = tone(0.54, 0.27, 0.22), tone(0.92, 0.66, 0.52), tone(1.0, 0.85, 0.72)
COAT = tone(0.07, 0.13, 0.20), tone(0.24, 0.43, 0.54), tone(0.52, 0.70, 0.74)
OCHRE = tone(0.30, 0.17, 0.05), tone(0.76, 0.52, 0.17), tone(0.97, 0.80, 0.42)
PANTS = tone(0.09, 0.07, 0.07), tone(0.34, 0.27, 0.24), tone(0.55, 0.46, 0.38)
BOOT = tone(0.07, 0.04, 0.03), tone(0.33, 0.18, 0.09), tone(0.62, 0.40, 0.22)
WHITE = tone(0.50, 0.50, 0.58), tone(0.88, 0.88, 0.88), tone(1.0, 1.0, 0.97)
INK = tone(0.10, 0.06, 0.07)
STUFFS = ("coat", "skin", "sleeve", "cuff", "pants", "boot")


def hangs(name, side, p):
    """The parts the corners of a piece hang on."""
    s = "L" if side > 0 else "R"
    if name in ("fist", "hand", "point"):
        hold = "handL" if side > 0 else {v: k for k, v in RIGHT_HANDS.items()}[name]
        return [hold] * len(p)
    if name == "head":
        return ["head"] * len(p)
    out, near = [], nearest(p)
    for q, what in zip(p, near):
        if what in ("sleeve", "cuff") and q[0] > 2.4:
            out.append(FRAME.arm_part(s, q))
        elif what in ("pants", "boot") and q[1] < 13.6:
            out.append(FRAME.leg_part(s, q))
        else:
            out.append(FRAME.back_part(q[1]))
    return out


def nearest(p):
    return [STUFFS[k] for k in CLAY.nearest(p, STUFFS)]


def placed(name, side, p, n):
    if name not in ("fist", "hand", "point"):
        return p, n
    r = hand_at_rest(ELBOW, WRIST, side)
    return p * HAND @ r.T + WRIST * (side, 1, 1), n @ r.T


def stuff(spots, table, colours, grain=0.2, size=7.0, up=0.22):
    dark, middle, light = colours
    lit = 0.10 + 0.80 * spots.open ** 1.25 + up * spots.way[:, 1] + grain * (spots.cloth(table, size) - 0.5)
    lit = np.clip(lit, 0, 1)
    out = mix(mix(dark, middle, smooth(0.05, 0.6, lit)), light, 0.85 * smooth(0.58, 1.0, lit))
    return out * (0.62 + 0.38 * smooth(0.1, 0.8, spots.near))[:, None]


def patched(out, spots, table, u, v, wide, tall, where, colours=OCHRE):
    """A square patch sewn on, where u and v are how far across and up it each spot is."""
    q = np.maximum(np.abs(u) / wide, np.abs(v) / tall)
    out = np.where((where & (q < 1))[:, None], stuff(spots, table, colours, 0.3), out)
    stitch = where & (np.abs(q - 0.8) < 0.08) & (((u + v) * 3.2) % 1 < 0.55)
    edge = where & (np.abs(q - 1.0) < 0.07)
    out = mix(out, out * 0.35, edge * 1.0)
    return mix(out, tone(0.98, 0.93, 0.78), stitch * 0.9)


def paint_body(spots, table):
    p = spots.at
    x, y, z = p[:, 0], p[:, 1], p[:, 2]
    near = np.array(nearest(p))
    cloth = stuff(spots, table, COAT, 0.3, 6.0)
    coats = {"coat": cloth, "skin": stuff(spots, table, FLESH, 0.1), "sleeve": cloth,
             "cuff": stuff(spots, table, COAT, 0.2, up=0.45) * 1.18,
             "pants": stuff(spots, table, PANTS, 0.3, 4.0), "boot": stuff(spots, table, BOOT, 0.45, 3.0)}
    out = np.zeros((len(p), 3))
    for name, c in coats.items():
        out = np.where((near == name)[:, None], c, out)
    # the coat's front: where it laps over, a lapel each side
    front = (near == "coat") & (z > 0)
    out = mix(out, out * 0.35, front * smooth(0.14, 0.07, np.abs(x + 0.15)))
    out = mix(out, out * 1.3, front * smooth(0.2, 0.1, np.abs(x - 0.55 - 0.45 * np.clip(y - 17, 0, 5))) * (y > 17))
    out = mix(out, out * 0.4, front * smooth(0.14, 0.07, np.abs(x - 0.85 - 0.45 * np.clip(y - 17, 0, 5))) * (y > 17))
    out = patched(out, spots, table, x - 1.7, y - 16.6 - 0.2 * (x - 1.7), 0.75, 0.75, front)
    out = patched(out, spots, table, x + 0.4, y - 19.4, 1.0, 0.95, (near == "coat") & (z < -2.0))
    way = unit(WRIST - ELBOW)
    on = (p - ELBOW) @ way
    out = patched(out, spots, table, on - 0.4, z + 0.9, 1.0, 1.0, (near == "sleeve") & (z < -0.6))
    cuff = near == "cuff"
    out = mix(out, OCHRE[1], cuff * smooth(0.2, 0.12, np.abs((p - WRIST) @ way + 1.1)))
    # a patch on one knee, and his boots' creases and soles
    out = patched(out, spots, table, x - 2.1, y - 7.6, 0.85, 0.85, (near == "pants") & (z > 0.6), COAT)
    boot = near == "boot"
    out = mix(out, out * 0.55, boot * smooth(0.12, 0.05, np.abs(y - 3.0 - 0.25 * np.sin(x * 3))) * (z > -0.2))
    out = mix(out, BOOT[2], 0.6 * boot * smooth(1.9, 2.9, z) * smooth(0.6, 1.4, y))
    out = mix(out, out * 1.35, boot * smooth(4.75, 5.0, y))
    return mix(out, tone(0.05, 0.035, 0.03), smooth(0.58, 0.48, y) * boot)


def paint_head(spots, table):
    """Rosy nose and cheeks, small bright eyes with crinkles round them, and white tufts."""
    p = spots.at
    x, y, z = p[:, 0], p[:, 1], p[:, 2]
    out = stuff(spots, table, FLESH, 0.08, 9.0)
    front = smooth(1.4, 2.4, z)
    near = np.array(["skin", "nose", "hair"])[spots.clay.nearest(p, ("skin", "nose", "hair"))]
    rose = tone(0.90, 0.36, 0.30)
    nose = np.where(near == "nose", 1.0, 0.0)
    out = mix(out, rose, 0.45 * nose * smooth(1.4, 0.2, np.hypot(x, y - 25.0)))
    out = mix(out, rose, 0.55 * smooth(1.0, 0.15, np.hypot((x - 1.85) / 1.0, (y - 25.2) / 0.7)) * front)
    out = mix(out, tone(1.0, 0.93, 0.85), 0.55 * nose * smooth(0.45, 0.05, np.hypot(x + 0.3, y - 25.55)))
    face = front * (near != "nose")
    # eyes: white, a dark round middle with a spark, a heavy lid above and a merry one below
    ex, ey = x - EYE[0], y - EYE[1]
    eye = np.hypot(ex / 0.66, ey / 0.48)
    lid = 0.24 - 0.22 * (ex / 0.66) ** 2
    opened = smooth(1.05, 0.9, eye) * smooth(0.04, -0.02, ey - lid) * face
    out = mix(out, out * (0.80, 0.62, 0.62), 0.6 * smooth(1.7, 1.0, eye) * face)
    out = mix(out, tone(0.97, 0.96, 0.92), opened)
    iris = np.hypot(ex + 0.1, ey + 0.04)
    out = mix(out, tone(0.20, 0.30, 0.42), opened * smooth(0.36, 0.31, iris))
    out = mix(out, INK, opened * smooth(0.25, 0.2, iris))
    out = mix(out, tone(1.0, 1.0, 1.0), opened * smooth(0.13, 0.08, np.hypot(ex + 0.2, ey - 0.09)))
    out = mix(out, INK, 0.9 * smooth(0.1, 0.05, np.abs(ey - lid)) * (np.abs(ex) < 0.68) * face)
    out = mix(out, out * 0.55, smooth(0.09, 0.04, np.abs(ey + 0.52 - 0.3 * ex ** 2)) * (np.abs(ex) < 0.6) * face)
    crease = tone(0.55, 0.28, 0.22)
    for slope in (0.45, -0.05, -0.55):          # crow's feet
        d = np.abs(ey - (ex - 0.8) * slope)
        out = mix(out, crease, 0.7 * smooth(0.07, 0.03, d) * (ex > 0.82) * (ex < 1.45) * face)
    for high in (28.25, 28.75):                 # his brow's furrows
        d = np.abs(y - high - 0.12 * np.sin(x * 2.2))
        out = mix(out, crease, 0.55 * smooth(0.09, 0.04, d) * (np.abs(x) < 1.7) * face)
    fold = np.abs(x - 1.15 - 0.9 * np.sqrt(np.clip((25.0 - y) / 1.6, 0, 1)))
    out = mix(out, crease, 0.6 * smooth(0.1, 0.05, fold) * (y < 25.0) * (y > 23.5) * face)
    mouth = 23.95 + 0.22 * x * x                # a small smile under the moustache
    out = mix(out, tone(0.36, 0.10, 0.11), smooth(0.2, 0.12, np.abs(y - mouth)) * (np.abs(x) < 0.95) * face)
    hair = stuff(spots, table, WHITE, 0.2, 3.0)
    strand = table[np.floor(y * 3 + 2.5 * np.sin(x * 2)).astype(int) % len(table),
                   np.floor(np.arctan2(x, z) * 40).astype(int) % len(table)]
    hair = hair * (0.82 + 0.3 * strand)[:, None]
    return np.where((near == "hair")[:, None], np.clip(hair, 0, 1), out)


def paint_hand(spots, table):
    return stuff(spots, table, FLESH, 0.15, 4.0)


COATS = {"body": paint_body, "head": paint_head, "fist": paint_hand, "hand": paint_hand, "point": paint_hand}
CLAY = shape.body()

# --- wool, brass and wood -------------------------------------------------------------------------


def coat(h, w):
    """Faded sea blue, with patches and a turned hem; x goes round him, y down."""
    y, x = across(h, w)
    grain = noise(h, w, 16, 16, 21)
    out = mix(tone(0.17, 0.32, 0.43), tone(0.31, 0.52, 0.61), np.clip(0.45 + 1.0 * (grain - 0.45), 0, 1))
    folds = np.sin(x * 38 + 2.4 * noise(h, w, 3, 4, 22)) * smooth(0.2, 0.7, y)
    out = out * (1 + 0.20 * folds)[..., None]
    out = mix(out, tone(0.55, 0.70, 0.72), 0.5 * smooth(0.62, 0.85, noise(h, w, 7, 9, 23)))    # faded
    for cx, cy, wide, tall in ((0.12, 0.55, 0.055, 0.11), (0.70, 0.74, 0.05, 0.10), (0.47, 0.36, 0.045, 0.09),
                               (0.90, 0.42, 0.04, 0.08)):
        q = np.maximum(np.abs(x - cx + 0.12 * (y - cy) * 0.3) / wide, np.abs(y - cy) / tall)
        ochre = mix(tone(0.66, 0.43, 0.13), tone(0.86, 0.62, 0.22), noise(h, w, 32, 32, 24))
        out = np.where((q < 1)[..., None], ochre, out)
        out = mix(out, tone(0.10, 0.10, 0.13), ((q >= 1) & (q < 1.14)) * 0.8)
        out = mix(out, tone(0.98, 0.93, 0.76), (np.abs(q - 0.78) < 0.09) * (np.sin((x + y) * 260) > 0))
    out = mix(out, out * 0.55, smooth(0.015, 0.005, np.abs(y - 0.90)))
    edge = np.minimum(x, 1 - x)
    out = mix(out, out * 1.25, smooth(0.035, 0.025, edge))
    return mix(out, out * 0.5, smooth(0.008, 0.002, np.abs(edge - 0.035)))


def lining(h, w):
    y, x = across(h, w)
    return mix(tone(0.50, 0.33, 0.17), tone(0.24, 0.15, 0.10), y) * (0.86 + 0.26 * noise(h, w, 4, 14, 26))[..., None]


def knit(colour, light):
    def paint(h, w):
        y, x = across(h, w)
        rib = np.abs((x * 11) % 1 - 0.5) * 2
        loop = np.abs((y * 9 + rib * 0.6) % 1 - 0.5) * 2
        out = mix(colour, light, 0.75 * (1 - rib) * smooth(0.1, 0.7, loop))
        out = out * (0.72 + 0.34 * smooth(1.0, 0.4, rib))[..., None]
        return out * (0.9 + 0.2 * noise(h, w, 16, 16, 61))[..., None]
    return paint


def hairs(h, w):
    """White hair, in strands along y."""
    y, x = across(h, w)
    out = mix(tone(0.70, 0.70, 0.80), tone(1.0, 1.0, 0.97), smooth(0.3, 0.7, noise(h, w, 2, 14, 71)))
    return out * (1.0 - 0.20 * smooth(0.55, 0.7, noise(h, w, 3, 9, 72)))[..., None]


def leather(h, w):
    y, x = across(h, w)
    out = mix(BOOT[0], BOOT[1], 0.5 + 0.75 * noise(h, w, 8, 24, 31) * np.sin(np.clip(y, 0.04, 0.96) * math.pi) ** 0.5)
    stitch = smooth(0.06, 0.03, np.abs(np.minimum(y, 1 - y) - 0.16)) * (np.sin(x * 110) > 0)
    return mix(out, tone(0.86, 0.72, 0.48), 0.8 * stitch)


def fire(h, w):
    """The flame in its cage: y from its foot to its tip."""
    y, x = across(h, w)
    out = mix(tone(1.0, 0.98, 0.74), tone(1.0, 0.72, 0.12), smooth(0.15, 0.55, y))
    return mix(out, tone(0.95, 0.30, 0.04), smooth(0.6, 0.95, y))


def pale_wood(h, w):
    return np.clip(wood(h, w) * (1.35, 1.45, 1.55), 0, 1)


PATCHES = Patches(GEAR, {
    "coat": (0, 0, 256, 128), "lining": (0, 128, 64, 32), "knit": (64, 128, 64, 64), "scarf": (128, 128, 64, 64),
    "hair": (192, 128, 64, 64), "wood": (0, 192, 128, 32), "leather": (128, 192, 64, 32), "gold": (192, 192, 64, 32),
    "fire": (0, 224, 32, 32), "ink": (32, 224, 16, 16), "wire": (64, 224, 32, 16)})
PAINTS = {"coat": coat, "lining": lining, "knit": knit(tone(0.42, 0.07, 0.07), tone(0.78, 0.22, 0.17)),
          "scarf": knit(tone(0.55, 0.34, 0.07), tone(0.96, 0.72, 0.26)), "hair": hairs, "wood": pale_wood,
          "leather": leather, "gold": gold, "fire": fire, "ink": plain(0.07, 0.05, 0.05),
          "wire": plain(0.95, 0.76, 0.34)}

# --- what he wears and carries --------------------------------------------------------------------


def bound(a, y, lift=0.0):
    """The point of his clothes at a height, `a` degrees round from the front to his left."""
    a = math.radians(a)
    way = np.array([math.sin(a), 0.0, math.cos(a)])
    r = np.linspace(0.3, 6.0, 230)
    d = CLAY.far(np.array([0.0, y, -0.5]) + way * r[:, None], only=("coat", "pants", "skin"))
    out = np.nonzero(d > 0)[0]
    return np.array([0.0, y, -0.5]) + way * (r[out[0]] + lift)


# the skirt: height, how far round from the front its edge is, and how wide and deep it is (None: on the clay)
SKIRT = [(16.2, 7, None), (14.2, 9, (3.2, 2.9)), (11.6, 14, (4.0, 3.5)), (8.6, 18, (4.4, 4.0)),
         (5.4, 21, (4.75, 4.45))]


def skirt_part(y, a):
    if y > 13.0:
        return FRAME.back_part(y)
    tail = "tailB" if 125 < a < 235 else "tailL" if a <= 125 else "tailR"
    return step_of(y, [(tail + "1~0.5", 12.2), (tail + "1", 11.0), (tail + "2~0.5", 9.0), (tail + "2", 7.0)])


def skirt(t):
    n, rows = 17, []
    for i, (y, edge, wide) in enumerate(SKIRT):
        row = []
        for k in range(n):
            a = edge + (360 - 2 * edge) * k / (n - 1)
            if wide is None:
                p = bound(a, y, 0.16)
            else:
                b = math.radians(a)
                fold = 1 + 0.04 * math.sin(k * 2.2) * (i - 1)
                p = np.array([math.sin(b) * wide[0] * fold, y, -0.5 + math.cos(b) * wide[1] * fold])
            row.append(p)
        rows.append(row)
    t.sheet(rows, "coat", lambda i, k: skirt_part(SKIRT[i][0], SKIRT[i][1] + (360 - 2 * SKIRT[i][1]) * k / (n - 1)),
            "lining", ways=[(16.2 - r[0]) / 10.8 for r in SKIRT], thick=0.12,
            out=[(0, y, -0.5) for y in range(5, 17)])


def button(t, at, way, joint, r=0.42):
    t.group += 1
    t.turned(at, way, [(-0.1, r), (0.14, r * 0.95), (0.24, 0.02)], 6, "gold", joint)


def buttons_and_belt(t):
    for y in (19.3, 17.6):
        p = bound(14, y, 0.02)
        button(t, p, unit((p[0], 0.25, p[2] + 0.5)), FRAME.back_part(y))
    for y, a, wide in ((13.4, 16, (3.4, 3.05)), (11.4, 21, (4.05, 3.55))):
        b = math.radians(a)
        p = np.array([math.sin(b) * wide[0], y, -0.5 + math.cos(b) * wide[1]])
        button(t, p, unit((p[0], 0.2, p[2] + 0.5)), skirt_part(y, a), 0.4)
    n, rings = 14, []
    for up, out in ((-0.55, 0.16), (-0.45, 0.42), (0.45, 0.42), (0.55, 0.16)):
        rings.append([bound(360 * k / n, 15.3 + up, out) for k in range(n)])
    t.group += 1
    t.rings(rings, "leather", "belly", around=3.999)
    t.group += 1
    t.turned(bound(0, 15.3, 0.45), (0, 0, 1), [(-0.1, 0.75), (0.2, 0.82), (0.24, 0.45), (0.08, 0.02)], 8, "gold",
             "belly")


def oil_can(t):
    """A brass can with a long spout, on a loop from his belt."""
    at = bound(-48, 15.0, 0.75)
    c = np.array(CAN, float)
    t.group += 1
    t.cord([at + (0, 0.4, 0), c + (0, 0.2, 0), c + (0, -0.5, 0)], [0.14] * 3, 4, "leather", "can")
    t.group += 1
    t.turned(c + (0, -0.4, 0), (0, -1, 0),
             [(0.0, 0.02), (0.15, 0.35), (0.6, 0.45), (1.0, 1.15), (2.6, 1.15), (2.75, 0.02)], 8, "gold", "can")
    t.group += 1
    t.cord([c + (-0.7, -2.0, 0.3), c + (-1.7, -1.1, 0.8), c + (-2.2, -0.1, 1.0)], [0.32, 0.2, 0.12], 4, "gold", "can",
           smooth=4)


def scarf(t):
    """Thick ochre wool, twice round his neck, one end hanging."""
    n = 10
    for y, r, thick, tilt in ((21.7, 1.75, 0.82, 0.75), (22.75, 1.45, 0.62, 0.45)):
        rings = []
        for k in range(n + 1):
            a = 2 * math.pi * k / n
            way = np.array([math.sin(a), 0.0, math.cos(a)])
            mid = np.array([0.0, y - tilt * math.cos(a), -0.1 + 0.25 * (y - 21.7)]) + way * r
            rings.append([mid + thick * (way * math.cos(b) + np.array([0, 0.9, 0]) * math.sin(b))
                          for b in (2 * math.pi * j / 5 for j in range(5))])
        t.group += 1
        t.rings(rings, "scarf", "chest" if y < 22 else "neck", around=4.0)
    x, y, z = SCARF
    t.group += 1
    t.cord([(x - 0.2, y + 0.3, z - 0.3), (x + 0.2, y - 1.0, z + 0.45), (x + 0.45, y - 2.8, z + 0.5),
            (x + 0.55, y - 4.4, z + 0.35)], [0.7, 0.95, 1.05, 1.15], 6, "scarf",
           lambda i, k: "chest" if i < 1 else "scarf", flat=0.36, side=(0, 0, 1), smooth=5)
    for d in (-0.75, 0.0, 0.75):        # its fringe
        t.group += 1
        t.cord([(x + 0.55 + d, y - 4.3, z + 0.35), (x + 0.55 + d * 1.25, y - 5.4, z + 0.35)], [0.22, 0.05], 3,
               "scarf", "scarf")


def cap(t):
    """A knitted cap: a thick turned up band, a soft crown that leans to his right, and a tassel."""
    n = 12

    def ring(y, wide, deep, x=0.0, z=0.55, tip=0.0, lean=0.0):
        return [np.array([x + math.sin(a) * wide, y + tip * math.cos(a) + lean * math.sin(a), z + math.cos(a) * deep])
                for a in (2 * math.pi * k / n for k in range(n))]
    band = [ring(27.95, 2.72, 2.75, tip=0.5), ring(28.15, 3.14, 3.2, tip=0.55), ring(29.05, 3.07, 3.12, tip=0.45),
            ring(29.35, 2.7, 2.72, tip=0.35)]
    t.group += 1
    t.rings(band, "knit", "head", around=4.0, t=(0.0, 0.3))
    crown = [ring(29.2, 2.72, 2.74, tip=0.35), ring(30.65, 2.7, 2.65, -0.15, 0.3, 0.2, 0.15),
             ring(31.8, 1.9, 1.85, -0.9, 0.0, 0.0, 0.45), ring(32.0, 1.15, 1.15, -2.2, -0.1, 0.0, 0.85)]
    t.group += 1
    t.rings(crown, "knit", "head", around=4.0, t=(0.3, 1.0))
    a, b = np.array(TASSEL[0]), np.array(TASSEL[1])
    t.group += 1                # the tip of it, which flops over
    t.cord([(-1.9, 31.9, -0.1), (-3.4, 31.6, 0.1), a, b], [1.25, 0.8, 0.5, 0.3], 6, "knit",
           lambda i, k: "head" if i < 3 else "tassel1" if i < 6 else "tassel2", smooth=8)
    t.group += 1
    t.turned(b + (0.0, 0.3, 0), (0, -1, 0),
             [(0.0, 0.1), (0.25, 0.55), (0.75, 0.62), (1.0, 0.5), (2.5, 0.95), (2.55, 0.02)], 7, "scarf", "tassel2")


def moustache(t):
    """Two locks a side: a long one to his chest, and a short thick one that curls out over it."""
    for s, side in (("L", 1), ("R", -1)):
        flip = np.array((side, 1, 1))
        long = [np.array(p) * flip for p in ((0.1, 24.35, 4.0), (0.95, 24.2, 4.5), (1.9, 23.35, 4.5),
                                             (2.35, 22.0, 4.7), (2.35, 20.5, 4.75), (2.55, 19.1, 4.55),
                                             (3.3, 18.4, 4.35))]
        short = [np.array(p) * flip for p in ((0.4, 24.4, 4.05), (1.7, 24.15, 4.35), (2.95, 23.0, 4.1),
                                              (3.6, 22.0, 3.85), (4.45, 22.0, 3.7))]

        def parts(i, k, s=s):
            return "head" if i < 1 else f"must{s}1" if i < 5 else f"must{s}2"
        t.group += 1
        t.cord(long, [0.55, 1.0, 1.02, 0.86, 0.66, 0.42, 0.0], 6, "hair", parts, flat=0.6, side=(0, 0, 1), smooth=9,
               tip=True, around=2.0)
        t.group += 1
        t.cord(short, [0.5, 0.7, 0.55, 0.34, 0.0], 5, "hair", lambda i, k, s=s: "head" if i < 1 else f"must{s}1",
               flat=0.65, side=(0, 0, 1), smooth=6, tip=True, around=2.0)


def brows(t):
    for s, side in (("L", 1), ("R", -1)):
        flip = np.array((side, 1, 1))
        line = [np.array(p) * flip for p in ((0.3, 27.75, 3.5), (1.1, 27.95, 3.62), (2.0, 27.7, 3.1),
                                             (2.95, 27.0, 2.35))]
        t.group += 1
        t.cord(line, [0.28, 0.62, 0.5, 0.0], 5, "hair", "brow" + s, flat=0.8, side=(0, 1, 0), smooth=6, tip=True)
        t.group += 1                # a tuft of it that sticks up
        t.cord([np.array(p) * flip for p in ((1.5, 27.75, 3.45), (2.3, 28.25, 3.15), (2.9, 28.2, 2.75))],
               [0.42, 0.32, 0.0], 4, "hair", "brow" + s, tip=True)


def spectacles(t):
    """Round wire ones, a little down his nose."""
    z, y, r, n = 4.25, EYE[1] - 0.18, 0.95, 9
    for side in (1, -1):
        rings = []
        for k in range(n + 1):
            a = 2 * math.pi * k / n
            way = np.array([math.cos(a), math.sin(a), 0.0])
            mid = np.array([EYE[0] * 1.1 * side, y, z - 0.18 * math.cos(a) * side]) + way * r
            rings.append([mid + 0.13 * (way * math.cos(b) + np.array([0, 0, 1]) * math.sin(b))
                          for b in (2 * math.pi * j / 4 for j in range(4))])
        t.group += 1
        t.rings(rings, "wire", "head")
        t.group += 1                # the arm back to his ear
        t.cord([(side * 2.1, y + 0.15, z - 0.2), (side * 2.95, y + 0.1, 2.7), (side * 3.12, y - 0.25, 0.7)],
               [0.11] * 3, 3, "wire", "head")
    t.group += 1
    t.cord([(-0.32, y + 0.25, z + 0.18), (0.0, y + 0.52, z + 0.36), (0.32, y + 0.25, z + 0.18)], [0.12] * 3, 4,
           "wire", "head")


def on_pole(up, x=0.0, z=0.0):
    return POLE + (x, up, z)


def pole(t):
    """Pale wood with brass bands, a hook, and a flame in a little brass cage at its top."""
    t.group += 1
    t.cord([on_pole(0.1), on_pole(13.0), on_pole(27.0), on_pole(TOP)], [0.46, 0.46, 0.42, 0.38], 6, "wood", "pole",
           around=1.0)
    for up, r, long in ((0.0, 0.58, 1.3), (12.6, 0.62, 0.7), (21.0, 0.62, 0.7), (31.0, 0.58, 0.7)):
        t.group += 1
        t.turned(on_pole(up), (0, 1, 0), [(0.0, 0.38), (0.05, r), (long, r)], 6, "gold", "pole")
    t.group += 1                # the cup of the cage
    t.turned(on_pole(TOP - 0.3), (0, 1, 0), [(0.0, 0.42), (0.6, 0.55), (1.0, 1.35), (1.45, 1.35), (1.5, 0.02)], 7,
             "gold", "pole")
    for k in range(4):
        a = math.pi / 4 + math.pi / 2 * k
        x, z = math.cos(a), math.sin(a)
        t.group += 1
        t.cord([on_pole(TOP + 1.1, x * 1.15, z * 1.15), on_pole(TOP + 3.0, x * 1.4, z * 1.4),
                on_pole(TOP + 4.6, x * 0.85, z * 0.85)], [0.14] * 3, 3, "gold", "pole")
    t.group += 1                # its little roof
    t.turned(on_pole(TOP + 4.4), (0, 1, 0), [(0.0, 0.02), (0.05, 1.3), (0.35, 1.2), (0.9, 0.3), (1.6, 0.02)], 7,
             "gold", "pole")
    t.group += 1
    t.turned(on_pole(FLAME - 1.35), (0, 1, 0), [(0.0, 0.02), (0.25, 0.55), (0.8, 0.74), (1.5, 0.52), (2.5, 0.02)], 7,
             "fire", "pole")
    t.group += 1                # the hook, out and down from under the cage, its point turned up
    t.cord([on_pole(TOP - 0.4), on_pole(TOP - 0.1, -1.9), on_pole(TOP - 1.0, -3.0), on_pole(TOP - 2.7, -2.8),
            on_pole(TOP - 3.0, -1.7), on_pole(TOP - 2.0, -1.45)], [0.3, 0.28, 0.27, 0.25, 0.22, 0.02], 5, "gold",
           "pole", smooth=8, side=(0, 0, 1), tip=True)


def dress(t):
    skirt(t)
    buttons_and_belt(t)
    oil_can(t)
    scarf(t)
    cap(t)
    moustache(t)
    brows(t)
    spectacles(t)
    pole(t)


def grip():
    """Where in the space of a hand what it holds goes through, as large as the hand is."""
    return HANDLE * HAND


def pictures(skin_flat):
    sheet = Sheet(skin_flat, {n: shape.PIECES[n][0]() for n in shape.PIECES}, SKIN)
    table = noise(256, 256, 8, 8, 91)
    coats = {n: COATS[n](spots, table) for n, spots in sheet.spots.items()}
    return {"ta_skin": sheet.picture(coats), "ta_gear": opaque(np.clip(PATCHES.lay(PAINTS), 0, 1), mipmaps=True)}


def build(skin_flat):
    """The rig with all his corners on it, at rest: its root is rig.root."""
    rig = Rig(joints())
    under = Part("skin")
    wear(rig, skin_flat, shape, hangs, placed, Paint("ta_skin", lit=1.0), under,
         {"fist": (1, -1), "hand": (-1,), "point": (-1,)})
    things = Things(PATCHES)
    dress(things)
    lay(rig, things, under, Paint("ta_gear", lit=1.0))
    rig.root.add(under)                 # what he is seen through comes last
    small(rig.root)
    return rig
