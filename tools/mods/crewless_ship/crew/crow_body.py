"""The ship's crow: black with a sheen of blue and violet, single feathers on its wings and tail, one that will not
lie down, a striped neckerchief and a little brass bell on its left leg, on its bones."""

import math

import numpy as np

import crow_shape as shape
from crow_shape import EYE
from people import HALF     # noqa: I001  (it finds the folder of the next)
from bones import Rig, unit
from feathers import Wing, feather, quill, scales
from gear import Patches, Things, lay, wear
from paint import Sheet, mix, noise, opaque, smooth, tone
from pearl_file import Paint, Part
from trims import across, gold, plain

SKIN, GEAR = 256, 256
AIM = (0.0, 4.5, 1.0)

WINGS = Wing(
    places=[(1.45, 4.9, -0.3), (3.0, 5.9, -0.6), (4.7, 6.5, -0.8), (5.8, 6.3, -0.8)],
    groups={
        "pri": (3, [(1.0, 10, 4.5, 1.25), (0.8, -8, 5.2, 1.4), (0.5, -26, 5.2, 1.5), (0.15, -46, 4.7, 1.55)], -88),
        "sec": (2, [(0.78, -66, 4.1, 1.65), (0.38, -80, 3.8, 1.65)], -92),
        "ter": (1, [(0.6, -94, 3.2, 1.6)], -97)},
    shut=(58, 84, -92), coverts=[(3, 2, -12, -48, 2.5, 1.3), (2, 3, -60, -92, 2.2, 1.25)],
    thick=(0.72, 0.6, 0.45, 0.18), parent="body")

ODD = (0.35, 8.75, 0.7)                     # where the feather that will not lie down grows
LOOSE = (0.0, 20.0, 0.0)                    # the one it drops when it is tired (crow_moves.py takes it there)
TIES = {"tieL": (0.45, 5.0, 2.45), "tieR": (-0.45, 5.0, 2.45)}
LEGS = {"L": (0.95, 2.3, 0.0), "R": (-0.95, 2.3, 0.0)}
FOOT = 0.95                                 # how high the ankle is over the claws
BELL = (1.2, 1.75, 0.45)


def joints():
    out = {"base": (None, (0.0, 0.0, 0.0), ()), "body": ("base", (0.0, 3.8, -0.2), ()),
           "head": ("body", (0.0, 5.7, 0.7), HALF), "jaw": ("head", (0.0, 6.1, 2.2), ())}
    out["odd"] = ("head", ODD, ())
    out["tail"] = ("body", (0.0, 2.75, -2.3), ())
    for name, at in TIES.items():
        out[name] = ("body", at, ())
    for s, at in LEGS.items():
        out["leg" + s] = ("body", at, ())
        out["foot" + s] = ("leg" + s, (at[0] * 1.1, FOOT, 0.15), ())
    out["bell"] = ("footL", BELL, ())
    out.update(WINGS.joints())
    out["loose"] = ("base", LOOSE, ())
    return out


def hangs(name, side, p):
    """The parts the corners of a piece hang on."""
    if name == "body":
        return ["body" if q[1] < 5.3 else "head~0.5" for q in p]
    return ["jaw" if name == "jaw" else "head"] * len(p)


def placed(name, side, p, n):
    return p, n


# --- its skin -------------------------------------------------------------------------------------

BLACK, DUSK, BLUE = tone(0.028, 0.028, 0.055), tone(0.085, 0.09, 0.185), tone(0.20, 0.36, 0.74)
VIOLET, SKY = tone(0.40, 0.22, 0.62), tone(0.46, 0.68, 1.0)
HORN_DARK, HORN, HORN_LIT = tone(0.09, 0.09, 0.14), tone(0.27, 0.28, 0.37), tone(0.66, 0.68, 0.80)
SHIN_DARK, SHIN = tone(0.16, 0.12, 0.13), tone(0.45, 0.35, 0.31)
INK = tone(0.03, 0.02, 0.05)


def down(spots, table, size=0.42):
    """Small feathers that lie one over the other; blue where the light comes from above, violet from the sides."""
    p = spots.at
    a = np.arctan2(p[:, 0], p[:, 2] - 0.3) * 1.9 / size
    v = p[:, 1] / size
    k = np.floor(v)
    u = (a + 0.5 * (k % 2)) % 1 - 0.5
    edge = (v - k) - 1.3 * u * u
    lit = np.clip(0.06 + 0.55 * spots.open + 0.34 * spots.way[:, 1] + 0.45 * (spots.cloth(table, 2.2) - 0.5), 0, 1)
    out = mix(BLACK, DUSK, smooth(0.15, 0.62, lit))
    sheen = np.where((spots.way[:, 1] > 0.25 + 0.6 * (spots.cloth(table, 3.0, 4) - 0.5))[:, None], BLUE, VIOLET)
    out = mix(out, sheen, 0.8 * smooth(0.55, 0.95, lit))
    out = mix(out, out * 0.35, smooth(0.20, 0.0, np.abs(edge)) * 0.85)
    out = mix(out, mix(out, SKY, 0.45), smooth(0.14, 0.0, np.abs(edge - 0.2)) * smooth(0.5, 0.8, lit))
    return out * (0.62 + 0.38 * smooth(0.1, 0.8, spots.near))[:, None]


def paint_body(spots, table):
    return down(spots, table, 0.55)


def paint_head(spots, table):
    """Bright blue eyes with a catch of light, drooping a little, as one that is up to something."""
    p = spots.at
    out = down(spots, table, 0.4)
    q = p * (1, 1, 1)
    q[:, 0] = np.abs(q[:, 0])
    way = unit((0.52, 0.0, 1.0))
    middle = EYE - way * 0.2
    d = q - middle
    d = d / np.maximum(np.linalg.norm(d, axis=1), 1e-9)[:, None]
    a = np.degrees(np.arccos(np.clip(d @ way, -1, 1)))
    eye = spots.clay.far(p, only=("eye",)) < spots.clay.far(p, only=("down",)) + 0.03
    iris = mix(tone(0.55, 0.93, 1.0), tone(0.05, 0.38, 0.95), smooth(16, 38, a))
    iris = mix(iris, tone(1.0, 1.0, 1.0), smooth(48, 52, a))
    iris = mix(iris, INK, smooth(5.0, 2.0, np.abs(a - 48)))
    iris = mix(iris, INK, smooth(21, 17, a))
    for off, r in (((-0.16, 0.24), 0.16), ((0.17, -0.18), 0.07)):
        spot = middle + unit(way + (off[0], off[1], 0.0)) * 0.82
        shine = np.linalg.norm(p * np.where(p[:, :1] < 0, (-1, 1, 1), (1, 1, 1)) - spot, axis=1)
        iris = mix(iris, tone(1.0, 1.0, 1.0), smooth(r, r * 0.6, shine))
    right = p[:, 0] < 0
    lid = q[:, 1] - (EYE[1] + np.where(right, 0.14, 0.62) + np.where(right, -0.10, 0.04) * (q[:, 0] - EYE[0]))
    iris = mix(iris, DUSK * 1.5, smooth(-0.05, 0.03, lid))
    iris = mix(iris, INK, smooth(0.13, 0.05, np.abs(lid)))
    out = np.where(eye[:, None], iris, out)
    ring = np.hypot(q[:, 0] - EYE[0], q[:, 1] - EYE[1])                             # pale skin round the eyes
    out = mix(out, tone(0.62, 0.72, 0.92), 0.45 * smooth(0.11, 0.04, np.abs(ring - 0.86)) * (q[:, 2] > 1.9) * ~eye)
    brow = q[:, 1] - np.where(right, 7.98, 8.50 - 0.9 * (q[:, 0] - 1.3) ** 2 * 0.35)
    on = (q[:, 2] > 1.5) * (q[:, 0] > 0.45) * (q[:, 0] < 2.15)
    out = mix(out, INK, smooth(0.26, 0.16, np.abs(brow)) * on)
    return mix(out, SKY, 0.6 * smooth(0.10, 0.04, np.abs(brow - 0.27)) * on)


def horn(spots, table):
    lit = np.clip(0.12 + 0.55 * spots.open + 0.45 * spots.way[:, 1] + 0.3 * (spots.cloth(table, 1.6) - 0.5), 0, 1)
    out = mix(mix(HORN_DARK, HORN, smooth(0.08, 0.55, lit)), HORN_LIT, 0.9 * smooth(0.55, 0.98, lit))
    return out * (0.65 + 0.35 * smooth(0.1, 0.8, spots.near))[:, None]


def paint_beak(spots, table):
    p, out = spots.at, horn(spots, table)
    out = mix(out, out * 0.5, smooth(5.0, 6.1, p[:, 2]))
    out = mix(out, INK, 0.85 * smooth(0.17, 0.08, np.hypot(p[:, 1] - 6.98, (p[:, 2] - 3.2) * 0.7)))        # nostril
    # the broken place shows pale, with a dark edge
    chip = smooth(0.66, 0.46, np.hypot(p[:, 2] - 4.35, p[:, 1] - 6.08)) * (p[:, 0] > 0.12)
    out = mix(out, tone(0.97, 0.95, 0.90), chip)
    out = mix(out, INK, 0.8 * chip * (1 - chip) * 2.0)                               # its edge
    ridge = smooth(0.30, 0.08, np.abs(p[:, 0])) * smooth(0.55, 0.9, spots.way[:, 1]) * (p[:, 2] < 5.2)
    out = mix(out, HORN_LIT, 0.6 * ridge)
    grin = 6.17 + 0.42 * smooth(3.3, 2.3, p[:, 2])                                    # it turns up: a grin
    mouth = smooth(0.19, 0.08, np.abs(p[:, 1] - grin)) * (p[:, 2] < 3.9)
    return mix(out, INK, 0.9 * mouth)


def paint_jaw(spots, table):
    return horn(spots, table) * 0.82


COATS = {"body": paint_body, "head": paint_head, "beak": paint_beak, "jaw": paint_jaw}

# --- its feathers and what it wears ---------------------------------------------------------------


def stripes(h, w):
    """Blue and cream, as her stockings."""
    y, x = across(h, w)
    on = smooth(0.40, 0.48, np.abs((y * 4.5) % 1 - 0.5) * 2)
    out = mix(tone(0.95, 0.89, 0.72), tone(0.09, 0.26, 0.52), on)
    return out * (0.84 + 0.2 * np.sin(x * 11) ** 2)[..., None]


def legskin(h, w):
    y, x = across(h, w)
    out = mix(SHIN_DARK, SHIN, 0.35 + 0.5 * np.sin(math.pi * x))
    return mix(out, out * 0.55, smooth(0.12, 0.03, np.abs((y * 8) % 1 - 0.5)))


PATCHES = Patches(GEAR, {
    "quill": (0, 0, 48, 128), "quill back": (48, 0, 48, 128), "down": (96, 0, 32, 64), "down back": (128, 0, 32, 64),
    "scales": (96, 64, 64, 64), "stripes": (160, 0, 64, 96), "gold": (224, 0, 32, 32), "leg": (224, 32, 32, 64),
    "horn": (160, 96, 32, 32), "ink": (192, 96, 32, 32)})
PAINTS = {
    "quill": quill((0.035, 0.035, 0.08), (0.10, 0.13, 0.34), (0.30, 0.34, 0.86), (0.34, 0.56, 0.96), 91),
    "quill back": quill((0.025, 0.02, 0.06), (0.09, 0.07, 0.22), (0.34, 0.18, 0.60), (0.40, 0.36, 0.78), 92),
    "down": quill((0.045, 0.045, 0.10), (0.13, 0.17, 0.42), (0.36, 0.30, 0.82), (0.44, 0.66, 1.0), 93),
    "down back": quill((0.03, 0.025, 0.07), (0.10, 0.08, 0.26), (0.26, 0.16, 0.52), (0.34, 0.42, 0.80), 94),
    "scales": scales((0.03, 0.03, 0.08), (0.10, 0.12, 0.30), (0.34, 0.50, 0.94)), "stripes": stripes, "gold": gold,
    "leg": legskin, "horn": plain(0.34, 0.24, 0.22), "ink": plain(0.04, 0.03, 0.06)}


def claw(t, s, side):
    hip = np.array(LEGS[s])
    ankle = np.array((hip[0] * 1.1, FOOT, 0.15))
    t.group += 1
    t.cord([hip + (0, -0.1, 0), ankle], [0.27, 0.22], 5, "leg", "leg" + s, side=(1, 0, 0))
    for x, z, long in ((-0.5, 1.0, 1.05), (0.12, 1.1, 1.25), (0.72, 0.9, 1.05), (0.0, -1.0, 0.8)):
        way = unit((x * side, 0, z)) * long
        t.group += 1
        t.cord([ankle, ankle + way * 0.6 + (0, -0.48, 0), ankle + way + (0, -FOOT + 0.14, 0)], [0.22, 0.19, 0.13], 4,
               "leg", "foot" + s, side=(1, 0, 0))
        tip = ankle + way + (0, -FOOT + 0.14, 0)
        t.group += 1
        t.cord([tip, tip + unit(way) * 0.42 + (0, -0.16, 0)], [0.13, 0.0], 3, "ink", "foot" + s, side=(1, 0, 0),
               tip=True)


def tail(t):
    for k in (0, 4, 1, 3, 2):
        a = math.radians((k - 2) * 15)
        feather(t, (0.3 * (k - 2), 2.75 - 0.04 * abs(k - 2), -2.3 - 0.05 * (2 - abs(k - 2))),
                (math.sin(a), -0.34, -math.cos(a)), (0, 1.0, -0.34), 4.0 - 0.4 * abs(k - 2), 1.45, "quill", "tail",
                "quill back", arc=(k - 2) * 5.0)


def odd_feather(t):
    """The one that is never where it should be: up from its crown, and bent over."""
    feather(t, ODD, (0.34, 1.0, -0.30), (0.1, 0.25, 1.0), 3.5, 1.05, "down", "odd", "down", arc=-66.0)
    feather(t, (-0.1, 8.75, 0.3), (-0.2, 0.55, -0.8), (0.1, 0.8, 0.5), 1.9, 0.8, "quill", "head", "quill back",
            arc=22.0)


def neckerchief(t):
    n = 10
    ring = [np.array((math.sin(a) * 1.72, 5.28 - 0.30 * math.cos(a) + 0.08 * math.sin(3 * a),
                      0.55 + math.cos(a) * 1.82)) for a in (2 * math.pi * k / n for k in range(n + 1))]
    t.group += 1
    t.cord(ring, [0.36] * (n + 1), 5, "stripes", "body", flat=0.85, side=(0, 1, 0), t=(0.0, 0.45))
    t.group += 1
    t.turned((0, 4.95, 2.22), unit((0, -0.3, 1.0)), [(-0.1, 0.3), (0.12, 0.56), (0.45, 0.46), (0.62, 0.02)], 7,
             "stripes", "body", t=(0.3, 0.55))
    for name, side in (("tieL", 1), ("tieR", -1)):
        at = np.array(TIES[name]) + (0, -0.1, 0.1)
        long = 1.0 if side > 0 else 0.82
        rows = [[at + np.array((side * x * 1.0, y, z)) * long + (e * w, 0, 0) for e in (-1, 0, 1)]
                for x, y, z, w in ((0.0, 0.0, 0.1, 0.22), (0.35, -0.65, 0.32, 0.52), (0.75, -1.3, 0.34, 0.40),
                                   (1.1, -1.95, 0.3, 0.03))]
        t.sheet(rows, "stripes", name, "stripes", thick=0.07, out=(0, 4, -6))
    rows = [[np.array((x * w, y, z - 0.25 * x * x)) for x in (-1, -0.5, 0, 0.5, 1)]
            for y, z, w in ((5.55, -1.3, 1.45), (4.8, -2.05, 0.95), (4.0, -2.55, 0.05))]      # its corner behind
    t.sheet(rows, "stripes", "body", "stripes", thick=0.07, out=(0, 4.5, 3))


def bell(t):
    at = np.array(BELL)
    t.group += 1
    t.cord([at + (0, -0.05, -0.35), at + (0.05, 0.02, 0.0), at + (0.05, -0.2, 0.08)], [0.08] * 3, 4, "ink", "bell")
    t.group += 1
    t.turned(at + (0.05, -0.15, 0.08), (0, -1, 0), [(0.0, 0.05), (0.04, 0.24), (0.38, 0.36), (0.62, 0.55),
                                                    (0.66, 0.02)], 9, "gold", "bell", around=1.0)


def loose(t):
    feather(t, np.array(LOOSE) + (0, -1.2, 0), (0, 1, 0), (0, 0, 1), 2.4, 0.9, "down", "loose", "down", arc=30.0)


def dress(t):
    for s, side in (("L", 1), ("R", -1)):
        claw(t, s, side)
        WINGS.dress(t, side, "quill", "quill back", "scales", "down", "down back")
    tail(t)
    odd_feather(t)
    neckerchief(t)
    bell(t)
    loose(t)


def pictures(skin_flat):
    sheet = Sheet(skin_flat, {n: shape.PIECES[n][0]() for n in shape.PIECES}, SKIN)
    table = noise(256, 256, 8, 8, 95)
    coats = {n: COATS[n](spots, table) for n, spots in sheet.spots.items()}
    return {"sc_skin": sheet.picture(coats), "sc_gear": opaque(np.clip(PATCHES.lay(PAINTS), 0, 1), mipmaps=True)}


def build(skin_flat):
    """The rig with all its corners on it, at rest: its root is rig.root."""
    rig = Rig(joints())
    under = Part("skin")
    wear(rig, skin_flat, shape, hangs, placed, Paint("sc_skin", lit=1.0), under)
    things = Things(PATCHES)
    dress(things)
    lay(rig, things, under, Paint("sc_gear", lit=1.0))
    rig.root.add(under)
    rig.root.add(Part("aim", np.array(AIM)))
    return rig
