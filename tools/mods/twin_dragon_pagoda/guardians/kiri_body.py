"""Kiri-orochi's paint and his long body: rings of white scales, a fin all along his back, horns, fangs and frills,
the sacred rope on his neck, the mist he lies in, and the bones all of it hangs on.

He is a row of RINGS parts, each LONG long, that stand on the ground and not on one another: kiri_moves.py lays them
along a line, so that no small error of one goes on to the next. At rest they lie straight behind his head.
"""

import math

import numpy as np

import kiri_shape as shape
from bones import Rig, unit
from gear import Patches, Things, lay, wear
from kiri_shape import EYE, HEAD, JAW, K, ROOT, head_at
from paint import Sheet, mix, noise, opaque, smooth, tone
from pearl_file import Paint, Part
from pearl_textures import Picture
from trims import across, cord, crescent, tassel, tuft

SKIN, GEAR = 512, 256
RINGS, LONG = 56, 4.2
AIM = (0.0, 24.0, 5.0)
ASKED = {"MIST": "breath"}              # in enemies.lua: what his program shows and hides
ROPE = 5                                # the ring his rope lies on
MOUTH = head_at(0.0, -0.9, 8.0)


def ring(k):
    """The name of a ring, the first behind his head."""
    return f"r{min(max(k, 0), RINGS - 1) + 1}"


def middle(k):
    return np.array([0.0, ROOT, -(k + 0.5) * LONG])


def thick(k):
    """How thick he is at a ring."""
    return float(np.interp((k + 0.5) / RINGS, (0.0, 0.05, 0.12, 0.28, 0.52, 0.70, 0.84, 0.94, 1.0),
                           (3.05, 3.05, 3.5, 4.4, 4.8, 4.1, 2.7, 1.35, 0.55)))


# Where the paper streamers and the tassels hang on his rope: how far round it, from his throat.
STREAMERS = (-34.0, 34.0, -104.0, 104.0)


def round_him(k, degrees, off=0.0, back=0.0):
    """A place on ring k, so many degrees round from his belly, `off` out of his skin and `back` toward his tail."""
    a = math.radians(degrees)
    r = thick(k) + off
    return middle(k) + (math.sin(a) * r, -math.cos(a) * r * 0.94, -back)


def joints():
    out = {"base": (None, (0.0, 0.0, 0.0), ()), "head": ("base", tuple(HEAD), ()), "jaw": ("head", tuple(JAW), ()),
           "tongue": ("head", tuple(head_at(0.0, -1.0, 5.6)), ()),
           "tongue2": ("tongue", tuple(head_at(0.0, -1.0, 9.0)), ())}
    for s, side in (("L", 1), ("R", -1)):
        out["frill" + s] = ("head", tuple(head_at(2.8 * side, 0.2, 0.2)), ())
    for k in range(RINGS):
        out[ring(k)] = ("base", tuple(middle(k)), ())
    for k, a in enumerate(STREAMERS):
        out[f"paper{k + 1}"] = (ring(ROPE), tuple(round_him(ROPE, a, 1.3, 0.6)), ())
    out["knot"] = (ring(ROPE), tuple(round_him(ROPE, 0.0, 1.5, 0.4)), ())
    out["fog"] = ("base", (0.0, 0.0, 0.0), ())
    out["fog2"] = ("base", (0.0, 0.0, 0.0), ())
    out["breath1"] = ("head", tuple(MOUTH), ())
    out["breath2"] = ("breath1", tuple(MOUTH + (0.0, -7.0, 0.0)), ())
    return out


# --- his scales and his face ----------------------------------------------------------------------

PEARL, SILVER, DEEP = tone(0.97, 0.98, 1.0), tone(0.72, 0.78, 0.90), tone(0.30, 0.36, 0.52)
SLATE, INK = tone(0.24, 0.34, 0.56), tone(0.09, 0.11, 0.24)
IVORY, SHELL = tone(1.0, 0.97, 0.90), tone(0.70, 0.66, 0.72)
RED, BLOOD = tone(0.90, 0.13, 0.16), tone(0.46, 0.03, 0.09)


def scales(u, v):
    """Scales that lie over one another: how bright each point of them is, and how near to a gap. u runs across
    them and v along him toward his tail, both in scales. And where the middle of its scale is."""
    k = np.floor(v)
    x = (u + 0.5 * (k % 2)) % 1 - 0.5
    edge = (v - k) - 1.25 * x * x
    own = k - (edge < 0)                        # a scale ends in a curve that lies over the next one
    s = u + 0.5 * (own % 2)
    return edge % 1, smooth(0.16, 0.0, np.abs(edge)), np.floor(s) + 0.5 - 0.5 * (own % 2), own + 0.5


def hide_picture(n=128, m=256):
    """A length of his body, from the middle of his belly (left) to the ridge of his back (right); it goes on into
    itself, and the other side of him is the same turned round."""
    y, x = np.meshgrid((np.arange(m) + 0.5) / m, (np.arange(n) + 0.5) / n, indexing="ij")
    free, gap, su, sv = scales((x - 0.22) * 9.0, y * 18.0)
    su, sv = su / 9.0 + 0.22, (sv / 18.0) % 1
    lit = 0.44 + 0.42 * free + 0.18 * (noise(m, n, 8, 4, 91) - 0.5)
    out = mix(DEEP, mix(SILVER, PEARL, smooth(0.45, 0.85, lit)), smooth(0.05, 0.55, lit))
    # Clouds of slate along his back, and a small one between two on his flank; a scale is in one or it is not. They
    # are darkest along their edge, as ink is that ran.

    def cloud(cy, cx, tall, wide):
        d = np.minimum(np.abs(sv - cy), 1 - np.abs(sv - cy)) / tall
        return (d ** 1.6 + (np.abs(su - cx) / wide) ** 1.6) ** (1 / 1.6)
    back, flank = cloud(0.5, 1.0, 0.27, 0.54), cloud(0.0, 0.66, 0.12, 0.18)
    slate = mix(tone(0.46, 0.58, 0.82), SLATE, smooth(0.35, 0.85, np.where(back < 1, back, flank)))
    dark = (back < 1) | (flank < 1)
    out = mix(out, mix(INK, slate, smooth(0.15, 0.8, lit)) * (0.70 + 0.55 * free)[..., None], 0.9 * dark)
    out = mix(out, INK, 0.62 * gap)
    # the plates of his belly, one for two rows of scales
    f = (y * 9.0) % 1
    plate = mix(SHELL, IVORY, smooth(0.0, 0.7, 0.25 + 0.75 * f))
    plate = mix(plate, tone(0.42, 0.40, 0.52), 0.8 * smooth(0.13, 0.0, np.minimum(f, 1 - f)))
    out = mix(out, plate, smooth(0.235, 0.215, x + 0.012 * np.sin(f * math.pi)))
    return opaque(np.clip(out * (0.80 + 0.20 * smooth(0.0, 0.45, x))[..., None], 0, 1), mipmaps=True)


def paint_head(spots, table):
    p, clay = spots.at, spots.clay
    x, y, z = ((p - HEAD) / K).T
    d = {k: clay.far(p, only=(k,)) for k in ("skin", "eye")}
    up = spots.way[:, 1]
    free, gap, _, _ = scales(np.arctan2(np.abs(x), y + 0.8) * 4.2, -z / 0.82)
    fine = smooth(8.8, 5.6, z)                                      # shields on his snout, small scales behind
    lit = np.clip(0.10 + 0.66 * spots.open + 0.30 * up + 0.18 * (free - 0.4) * fine
                  + 0.14 * (spots.cloth(table, 5.0) - 0.5), 0, 1)
    out = mix(DEEP, mix(SILVER, PEARL, smooth(0.40, 0.85, lit)), smooth(0.05, 0.55, lit))
    out = mix(out, INK, 0.45 * gap * fine)
    mask = smooth(0.35, 0.75, up) * smooth(4.4, 3.2, z + 0.9 * np.abs(x)) * smooth(-0.2, 0.3, 2.0 - np.abs(x))
    out = mix(out, mix(INK, SLATE, smooth(0.3, 0.9, lit)), 0.88 * mask)         # slate on the top of his skull
    moon = np.hypot(x, z - 1.7), np.hypot(x, z - 2.35)              # and Ginryu's moon in it
    out = mix(out, PEARL, smooth(1.02, 0.94, moon[0]) * smooth(0.80, 0.88, moon[1]) * (up > 0.2))
    lip = smooth(-0.30, -0.52, y) * smooth(-0.4, 0.4, z)
    out = mix(out, mix(SHELL, IVORY, np.clip(0.15 + spots.open, 0, 1)), 0.9 * lip)
    e = (p - EYE) / K
    near = np.hypot(e[:, 1] * 1.05, e[:, 2] * 0.62)
    side = np.abs(x) > 0.9
    out = mix(out, INK, 0.92 * smooth(1.05, 0.72, near) * side)
    # the red of a dancer's mask: a stroke behind his eye, one under it, and one along his nose

    def stroke(points, wide):
        q = np.stack([y, z], axis=1)
        best = np.full(len(q), 9.0)
        for (a, wa), (b, wb) in zip(zip(points, wide), zip(points[1:], wide[1:])):
            a, b = np.array(a), np.array(b)
            t = np.clip((q - a) @ (b - a) / ((b - a) @ (b - a)), 0, 1)
            best = np.minimum(best, np.linalg.norm(q - a - t[:, None] * (b - a), axis=1) / (wa + (wb - wa) * t))
        return smooth(1.15, 0.85, best) * side * (np.abs(spots.way[:, 0]) > 0.15)
    red = np.maximum.reduce([stroke([(1.0, 3.6), (0.95, 1.6), (1.35, -0.6), (1.75, -2.4)], (0.42, 0.44, 0.30, 0.04)),
                             stroke([(0.45, 5.6), (0.05, 3.4), (0.15, 1.2), (0.65, -1.2)], (0.10, 0.30, 0.26, 0.04))])
    nose = smooth(0.36, 0.22, np.abs(x)) * smooth(3.6, 4.4, z) * smooth(9.6, 7.6, z) * (up > 0.4)
    out = mix(out, mix(BLOOD, RED, smooth(0.15, 0.7, lit)), 0.95 * np.maximum(red, nose))
    out = mix(out, INK, smooth(0.62, 0.40, np.linalg.norm((np.abs(x) - 1.08, y - 0.72, (z - 9.75) * 0.7), axis=0)))
    roof = (up < -0.3) & (y < -0.1) & (z > 2.0) & (np.abs(x) < 1.9)
    out = np.where(roof[:, None], mix(INK, tone(0.72, 0.16, 0.24), 0.35 + 0.5 * spots.open), out)
    q = np.degrees(np.arccos(np.clip(((p - EYE) / np.linalg.norm(p - EYE, axis=1)[:, None])
                                     @ unit((0.88, -0.10, 0.52)), -1, 1)))
    iris = mix(tone(1.0, 0.86, 0.40), tone(1.0, 0.20, 0.10), smooth(6, 34, q))
    iris = mix(iris, tone(0.40, 0.0, 0.06), smooth(34, 62, q))
    slit = np.abs((p[:, 2] - EYE[2]) * 0.88 - (p[:, 0] - EYE[0]) * 0.52)
    iris = mix(iris, INK, smooth(0.20, 0.10, slit) * smooth(54, 44, q))
    return np.where((d["eye"] < d["skin"] + 0.02)[:, None], iris, out)


def paint_jaw(spots, table):
    p = spots.at
    x, y, z = ((p - HEAD) / K).T
    up = spots.way[:, 1]
    lit = np.clip(0.12 + 0.7 * spots.open - 0.10 * up, 0, 1)
    out = mix(SHELL, IVORY, lit)
    f = (z / 0.95) % 1
    out = mix(out, tone(0.42, 0.40, 0.52), 0.6 * smooth(0.14, 0.0, np.minimum(f, 1 - f)) * smooth(-0.1, -0.5, up))
    inside = (up > 0.3) & (np.abs(x) < 1.7) & (y > -1.9) & (z < 9.2)
    return np.where(inside[:, None], mix(INK, tone(0.76, 0.18, 0.26), 0.35 + 0.5 * spots.open), out)


COATS = {"head": paint_head, "jaw": paint_jaw}


# --- the stuff of what hangs on him ---------------------------------------------------------------

def fin(h, w):
    """The fin along his back: the blue of deep water at its root, then mist."""
    y, x = across(h, w)
    ray = 0.5 + 0.5 * np.cos(2 * math.pi * 4 * x)
    c = mix(tone(0.16, 0.24, 0.52), tone(0.44, 0.64, 0.92), smooth(0.05, 0.45, y))
    c = mix(c, tone(0.93, 0.97, 1.0), smooth(0.40, 0.92, y))
    return c * (0.78 + 0.26 * ray ** 2)[..., None]


def frill(h, w):
    y, x = across(h, w)
    ray = smooth(0.10, 0.02, np.abs((x * 3 + 0.5) % 1 - 0.5))
    c = mix(tone(0.34, 0.05, 0.16), tone(0.40, 0.52, 0.88), smooth(0.10, 0.48, y))
    c = mix(c, tone(0.88, 0.95, 1.0), smooth(0.45, 0.95, y))
    return mix(c * 0.92, PEARL, 0.85 * ray)


def horn(h, w):
    y, x = across(h, w)
    c = mix(tone(0.52, 0.54, 0.66), tone(0.96, 0.97, 1.0), smooth(0.0, 0.35, y))
    c = mix(c, tone(0.20, 0.24, 0.46), smooth(0.66, 1.0, y))
    ringed = smooth(0.22, 0.05, np.abs((y * 12 + 0.5 * x) % 1 - 0.5)) * smooth(0.75, 0.3, y)
    return mix(c, tone(0.36, 0.38, 0.52), 0.5 * ringed) * (0.80 + 0.24 * np.sin(x * math.pi))[..., None]


def ivory(h, w):
    y, _ = across(h, w)
    return mix(tone(0.80, 0.72, 0.62), tone(1.0, 0.99, 0.94), smooth(0.0, 0.4, y))


def tongue(h, w):
    y, _ = across(h, w)
    return mix(tone(0.60, 0.05, 0.14), tone(0.16, 0.04, 0.16), smooth(0.5, 0.9, y))


def straw(h, w):
    y, x = across(h, w)
    grain = noise(h, w, 4, 20, 93)
    return mix(tone(0.62, 0.48, 0.24), tone(1.0, 0.90, 0.60), np.clip(0.15 + 0.6 * np.sin(x * math.pi)
                                                                     + 0.5 * (grain - 0.4), 0, 1))


def paper(h, w):
    y, x = across(h, w)
    fold = smooth(0.05, 0.0, np.abs((y * 4) % 1 - 0.02))
    return mix(tone(0.98, 0.98, 1.0), tone(0.66, 0.70, 0.84), 0.6 * fold + 0.25 * (np.floor(y * 4) % 2))


def silver(h, w):
    y, _ = across(h, w)
    out = mix(tone(0.30, 0.34, 0.48), tone(0.90, 0.94, 1.0), np.clip(np.sin(y * math.pi) * 1.15, 0, 1))
    return mix(out, tone(1.0, 1.0, 1.0), smooth(0.16, 0.0, np.abs(y - 0.38)))


PATCHES = Patches(GEAR, {
    "fin": (0, 0, 64, 128), "frill": (64, 0, 96, 96), "horn": (160, 0, 32, 128), "ivory": (192, 0, 24, 48),
    "tongue": (216, 0, 16, 64), "paper": (192, 64, 48, 64), "straw": (64, 96, 32, 32), "silver": (96, 96, 32, 32),
    "cord": (128, 96, 32, 32), "gold": (232, 0, 24, 64), "tuft": (0, 128, 32, 32)})
PAINTS = {"fin": fin, "frill": frill, "horn": horn, "ivory": ivory, "tongue": tongue, "paper": paper,
          "straw": straw, "silver": silver, "gold": silver, "cord": cord, "tuft": tuft}


# --- what hangs on him ----------------------------------------------------------------------------

def dress(t):
    horns(t)
    teeth(t)
    fins(t)
    rope(t)


def horns(t):
    for side in (1, -1):
        for points, radii in (
                ([(1.25, 2.0, 2.0), (1.95, 3.4, -0.4), (2.60, 4.1, -3.4), (2.75, 4.7, -6.6), (2.45, 6.2, -9.8)],
                 (0.66, 0.62, 0.50, 0.34, 0.0)),
                ([(2.75, 0.7, 0.4), (3.75, 1.3, -1.6), (4.45, 1.5, -3.8), (4.75, 2.3, -6.0)],
                 (0.50, 0.44, 0.28, 0.0)),
                ([(0.55, 2.25, 0.6), (0.80, 3.4, -1.4), (1.05, 3.9, -3.4)], (0.36, 0.28, 0.0))):
            t.group += 1
            t.cord([head_at(x * side, y, z) for x, y, z in points], [K * r for r in radii], 6, "horn", "head",
                   smooth=2 * len(points) - 1, tip=True, around=2.0, side=(0, 0, 1))
    crescent(t, head_at(0.0, 2.95, 3.9), (0, 1.0, -0.35), (0, 0.35, 1.0), 1.15 * K, "head", thick=0.26,
             patch="silver")


def teeth(t):
    for side in (1, -1):
        for x, z, long, joint, up, thick_ in ((1.22, 8.5, 3.0, "head", -1, 0.32), (1.62, 6.9, 1.2, "head", -1, 0.24),
                                              (1.95, 5.4, 0.9, "head", -1, 0.22), (0.86, 8.7, 1.5, "jaw", 1, 0.25),
                                              (1.35, 6.9, 0.8, "jaw", 1, 0.20)):
            low = -0.75 if up < 0 else -1.25
            t.group += 1
            t.cord([head_at(x * side, low, z), head_at((x + 0.10) * side, low + up * 0.55 * long, z + 0.25),
                    head_at((x - 0.04) * side, low + up * long, z - 0.22 * long)],
                    [thick_ * K, 0.7 * thick_ * K, 0.0],
                   5, "ivory", joint, smooth=5 if long > 2 else 0, side=(1, 0, 0), tip=True)
        t.group += 1                    # one side of his forked tongue
        t.cord([head_at(0.10 * side, -1.0, 5.6), head_at(0.12 * side, -1.0, 9.0), head_at(0.16 * side, -0.95, 11.6),
                head_at(0.62 * side, -0.75, 13.4), head_at(1.30 * side, -0.25, 15.0)],
               [0.34, 0.32, 0.26, 0.20, 0.0], 5, "tongue", ["tongue", "tongue2", "tongue2", "tongue2", "tongue2"],
               flat=0.45, side=(1, 0, 0), tip=True)


def blades(t, base, tip_of, high, first, last):
    """A fin along his rings: a tooth for each, that leans back over the next. base: the way it stands out."""
    base = np.asarray(base, float)
    for side in (1, -1):
        t.group += 1
        columns = []
        for k in range(first, last):
            r, h = thick(k) * 0.90, high(k)
            root = middle(k) + base * r
            columns.append([(root + (0, 0, 0.32 * LONG), ring(k), 0.0),
                            (root + (0, 0, 0.04 * LONG) + base * (0.10 * r + 0.42 * h), ring(k), 0.42)])
            columns.append([(root - (0, 0, 0.18 * LONG), ring(k), 0.0),
                            (root - (0, 0, tip_of * LONG) + base * (0.10 * r + h), ring(k + 1), 1.0)])
        ids = [[t.corner(p + (0.05 * side, 0, 0), "fin", (i % 4) / 3.0, v, j) for p, j, v in column]
               for i, column in enumerate(columns)]
        start = len(t.faces)
        for a, b in zip(ids, ids[1:]):
            t.face(a[0], b[0], b[1], a[1])
        for f in range(start, len(t.faces)):        # each to its own side
            a, b, c = t.faces[f]
            if np.cross(t.places[b] - t.places[a], t.places[c] - t.places[a])[0] * side < 0:
                t.faces[f] = (a, c, b)


def fins(t):
    def back(k):
        return float(np.interp(k / RINGS, (0.0, 0.03, 0.09, 0.20, 0.45, 0.80, 0.93, 1.0),
                               (2.2, 5.2, 6.6, 3.8, 2.8, 2.6, 5.0, 3.4)))
    blades(t, (0, 1.0, 0), 1.05, back, 0, RINGS - 1)
    blades(t, (0, -1.0, 0), 1.05, lambda k: float(np.interp(k, (RINGS - 9, RINGS - 4, RINGS - 1), (0.4, 4.2, 2.8))),
           RINGS - 9, RINGS - 1)
    for s, side in (("L", 1), ("R", -1)):           # a frill behind each cheek, on four ribs
        roots = [(2.55, 1.55, -0.2), (2.95, 0.95, 0.0), (3.20, 0.30, 0.1), (3.15, -0.35, 0.3), (2.95, -0.90, 0.5),
                 (2.60, -1.35, 0.8), (2.10, -1.65, 1.1)]
        far = [(5.6, 4.6, -4.4), (5.4, 2.7, -3.0), (7.6, 2.2, -4.6), (6.2, 0.2, -2.8), (7.6, -1.4, -3.8),
               (5.4, -2.3, -1.6), (5.2, -4.2, -2.2)]
        rows = []
        for f in (0.0, 0.5, 1.0):
            rows.append([head_at((a[0] + (b[0] - a[0]) * f) * side, a[1] + (b[1] - a[1]) * f + 0.5 * f * (1 - f),
                                 a[2] + (b[2] - a[2]) * f) for a, b in zip(roots, far)])
        t.sheet(rows, "frill", "frill" + s, thick=0.10, out=head_at(4.0 * side, 0.5, -12.0))


def rope(t):
    """A sacred rope of two strands round his neck, with paper streamers, a knot and a moon of silver."""
    many = 22
    for strand in (0.0, math.pi):
        line = []
        for k in range(many + 1):
            a = 360.0 * k / many
            turn = 2 * math.pi * 7 * k / many + strand
            line.append(round_him(ROPE, a, 0.75 + 0.52 * math.cos(turn), 0.52 * math.sin(turn)))
        t.group += 1
        t.cord(line, [0.74] * len(line), 5, "straw", ring(ROPE), side=(0, 0, 1))
    for k, a in enumerate(STREAMERS):
        at, name = round_him(ROPE, a, 1.35, 0.9), f"paper{k + 1}"
        out = unit(round_him(ROPE, a, 1.0) - middle(ROPE))
        wide = unit(np.cross(out, (0, 0, 1.0)))
        t.group += 1
        rows, shift = [], 0.0
        for i in range(4):                          # a strip cut and folded, each fold beside the last
            for f in (0.0, 1.0):
                rows.append([at + wide * (e * 0.95 + shift) + out * (0.35 * f) - (0, 0, 1.75 * (i + f) + 0.02 * i)
                             for e in (-1, 1)])
            shift += 0.75 * (1 if k % 2 else -1)
        t.sheet(rows, "paper", name, thick=0.05, out=middle(ROPE) - (0, 0, 4.0))
    at = round_him(ROPE, 0.0, 1.5, 0.4)
    for side in (1, -1):
        tassel(t, [at + (0.3 * side, 0, 0), at + (1.4 * side, -0.4, -2.0), at + (1.8 * side, -0.2, -4.6)], "knot",
               1.25, 0.24, 4)
    crescent(t, at + (0, -0.55, -1.6), (0, 0, 1.0), (0, -1.0, 0), 1.75, "knot", thick=0.30, patch="silver")


# --- the mist -------------------------------------------------------------------------------------

def fog_picture(n=128):
    """Mist: thick at the top of the picture, torn and gone at its lower edge; it goes on into itself sideways."""
    y, x = np.meshgrid((np.arange(n) + 0.5) / n, (np.arange(n) + 0.5) / n, indexing="ij")
    puffs = 0.55 * noise(n, n, 4, 4, 95) + 0.30 * noise(n, n, 9, 9, 96) + 0.15 * noise(n, n, 20, 20, 97)
    c = mix(tone(0.56, 0.64, 0.84), tone(0.96, 0.98, 1.0), smooth(0.32, 0.70, puffs))
    much = smooth(0.0, 0.14, y + 0.5 * (puffs - 0.5)) * smooth(1.0, 0.45, y + 0.7 * (puffs - 0.5))
    much = much * (0.30 + 0.75 * smooth(0.30, 0.66, puffs))
    much[-2:] = 0
    return Picture(np.rint(np.dstack([np.clip(c, 0, 1), np.where(much < 0.05, 0, np.clip(much, 0, 0.92))]) * 255)
                   .astype(np.uint8), "rgba8")


def thin(part, paint, a, b, c, d):
    """Four corners, seen from both sides: a fighter's drawer leaves out the faces that look away."""
    for p, q, r in ((a, b, c), (a, c, d), (c, b, a), (d, c, a)):
        part.face(paint, p, q, r)


AROUND = 3          # how often the picture goes round him: a third of a turn brings the mist back to where it was


def skirt(part, rig, joint, rows, paint, sides=24, start=0.0):
    """Mist round him: rows of [(how far out, how high)] from its upper edge down."""
    ids = []
    for i, (r, y) in enumerate(rows):
        line = []
        for k in range(sides + 1):
            a = 2 * math.pi * k / sides
            swell = 1 + 0.07 * math.sin(3 * a + 1.3 * i)
            p = (math.sin(a) * r * swell, y * (1 + 0.12 * math.sin(3 * a + 2.0)), math.cos(a) * r * swell)
            line.append((*rig.corner(joint, p, (0, 1, 0)), (AROUND * k / sides + start, i / (len(rows) - 1))))
        ids.append(line)
    for a, b in zip(ids, ids[1:]):
        for k in range(sides):
            thin(part, paint, a[k], b[k], b[k + 1], a[k + 1])


def fog(rig, paint):
    part = Part("mist")                 # the lower one first: what is drawn later behind a veil is not seen
    skirt(part, rig, "fog2", [(16.0, 5.0), (23.0, 3.6), (30.0, 1.6), (38.0, 0.2)], paint, start=0.37)
    skirt(part, rig, "fog", [(1.0, 13.0), (8.0, 12.0), (15.0, 9.5), (21.5, 5.5), (28.0, 2.0), (34.0, 0.3)], paint)
    return part


def breath(rig, paint):
    """The mist that runs out of his jaws while he is about to call: three streams that fall straight down."""
    part = Part("breath")
    part.hidden = True
    for k, (x, z, wide, turn) in enumerate(((0.0, 1.6, 2.6, 0.0), (1.7, -1.5, 2.2, 62.0), (-1.7, -1.5, 2.2, -62.0))):
        c, s = math.cos(math.radians(turn)), math.sin(math.radians(turn))
        ids = []
        for i in range(6):
            u = i / 5
            half = wide * (0.45 + 1.15 * u)
            at = MOUTH + (x * (1 + 0.5 * u), 0.3 - 16.0 * u, z * (1 + 0.6 * u) + 1.2 * math.sin(2.4 * u))
            ids.append([(*rig.corner("breath1" if i < 3 else "breath2", at + (c * half * e, 0, -s * half * e),
                                     (0, 1, 0)), (0.21 + 0.3 * k + 0.26 * (e + 1) / 2, 0.10 + 0.88 * u))
                        for e in (-1, 0, 1)])
        for a, b in zip(ids, ids[1:]):
            for j in (0, 1):
                thin(part, paint, a[j], b[j], b[j + 1], a[j + 1])
    return part


# --- all of him -----------------------------------------------------------------------------------

def pictures(skin_flat):
    sheet = Sheet(skin_flat, {n: shape.PIECES[n][0]() for n in shape.PIECES}, SKIN)
    table = noise(256, 256, 8, 8, 79)
    coats = {n: COATS[n](spots, table) for n, spots in sheet.spots.items()}
    return {"ki_skin": sheet.picture(coats), "ki_hide": hide_picture(), "ki_fog": fog_picture(),
            "ki_gear": opaque(np.clip(PATCHES.lay(PAINTS), 0, 1), mipmaps=True)}


def pipe(rig, under, paint, sides=12):
    """His body: a ring of corners on each of his parts, the first inside his skull and the last a point."""
    def around():
        """Round him from his belly: how far out, which way it looks, and where on the picture."""
        out = []
        for i in range(sides + 1):
            a = 2 * math.pi * i / sides
            low = 0.90 if math.cos(a) > 0 else 0.98
            out.append((math.sin(a) * 1.04, -math.cos(a) * low, (math.sin(a), -math.cos(a), 0.0),
                        min(2 * i / sides, 2 - 2 * i / sides)))
        return out
    rows, v = [], 0.0
    rows.append([(*rig.corner("head", HEAD + (x * 2.6, y * 2.6, 0.4), n), (u, v)) for x, y, n, u in around()])
    for k in range(RINGS):
        r = thick(k)
        v += LONG / (6.4 * max(r, 1.6)) * (0.6 if k == 0 else 1.0)
        rows.append([(*rig.corner(ring(k), middle(k) + (x * r, y * r, 0.0), n), (u, v)) for x, y, n, u in around()])
    for a, b in zip(rows, rows[1:]):
        for i in range(sides):
            under.face(paint, a[i], b[i], b[i + 1])
            under.face(paint, a[i], b[i + 1], a[i + 1])


def build(skin_flat):
    """The rig with all his corners on it, at rest: its root is rig.root."""
    rig = Rig(joints())
    under = Part("skin")
    wear(rig, skin_flat, shape, lambda name, side, p: [name] * len(p), lambda name, side, p, n: (p, n),
         Paint("ki_skin", lit=1.0), under)
    pipe(rig, under, Paint("ki_hide", lit=1.0))
    things = Things(PATCHES)
    dress(things)
    lay(rig, things, under, Paint("ki_gear", lit=1.0))
    mist = Paint("ki_fog", blend="veil")
    for part in (under, fog(rig, mist), breath(rig, mist)):
        rig.root.add(part)              # what he is seen through comes last
    rig.root.add(Part("aim", np.array(AIM)))
    return rig
