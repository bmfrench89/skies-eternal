"""Raikirin's paint, his horns, mane, tail and harness, the Storm Mantle, and the bones all of it hangs on."""

import math

import numpy as np

import raikirin_shape as shape
from bones import Rig, unit
from gear import Patches, Things, along, curve, lay, step_of, wear
from paint import Sheet, mix, noise, opaque, smooth, tone
from pearl_file import Paint, Part
from pearl_textures import Picture
from raikirin_shape import EYE, HEAD, JOINTS, K, LEGS, NECK, head_at
from trims import across, cord, gold, tassel, tuft

SKIN, GEAR = 512, 256
AIM = (0.0, 25.0, 5.0)
HALF = (0.5,)
ASKED = {"MANTLE": "mantle", "CHARGE": "glow"}          # in enemies.lua: what his program shows and hides
TIP = head_at(0.0, 16.4, 0.4)                           # of his horn


def joints():
    out = {"base": (None, (0.0, 0.0, 0.0), ()), "pelvis": ("base", JOINTS["pelvis"], ())}
    out["loin"] = ("pelvis", JOINTS["loin"], HALF)
    out["chest"] = ("loin", JOINTS["chest"], HALF)
    before = "chest"
    for name in ("neck1", "neck2", "neck3", "head"):
        out[name] = (before, JOINTS[name], HALF)
        before = name
    out["jaw"] = ("head", JOINTS["jaw"], ())
    for k in range(3):                                  # what stands along his neck, and falls from his brow
        out[f"mane{k + 1}"] = (f"neck{k + 1}", tuple(NECK[k] + (0.0, 1.2, -2.0)), ())
    out["mane4"] = ("head", tuple(head_at(0.0, 2.6, -1.4)), ())
    out["beard"] = ("jaw", tuple(head_at(0.0, -2.2, 6.6)), ())
    out["tail1"] = ("pelvis", (0.0, 23.8, -13.6), ())
    out["tail2"] = ("tail1", tuple(TAIL[2]), HALF)
    out["tail3"] = ("tail2", tuple(TAIL[4]), HALF)
    out["bell"] = ("chest", tuple(BELL), ())
    for s, side in (("L", 1), ("R", -1)):
        def on(p, side=side):
            return p[0] * side, p[1], p[2]
        out["ear" + s] = ("head", on(head_at(1.75, 2.6, 0.2)), ())
        out["whisk" + s] = ("head", on(WHISKER[0]), ())
        out["whiskb" + s] = ("whisk" + s, on(WHISKER[3]), ())
        out["flap" + s] = ("loin", on((4.0, 21.0, -3.0)), ())
        for limb, parent in (("fore", "chest"), ("hind", "pelvis")):
            out[f"fire{limb}{s}"] = (parent, on(LEGS[limb][0] + (1.2, 1.2, -1.0)), ())
            before = parent
            for k, place in enumerate(LEGS[limb]):
                out[f"{limb}{s}{k + 1}"] = (before, on(place), HALF if k < 3 else ())
                before = f"{limb}{s}{k + 1}"
    # the Storm Mantle: his shoulders carry it, and it trails behind; its lightning stands on it
    out["cloak"] = ("chest", CLOAK[0], ())
    out["cloak2"] = ("cloak", CLOAK[1], ())
    out["cloak3"] = ("cloak2", CLOAK[2], ())
    for s, side in (("L", 1), ("R", -1)):
        out["hem" + s] = ("cloak", (4.6 * side, 24.0, 4.0), ())
        out["hemb" + s] = ("cloak2", (5.0 * side, 23.6, -5.0), ())
    for k in range(ARCS):
        out[f"arc{k + 1}"] = ("cloak", (0.0, 26.0, 2.0), ())
    out["charge"] = ("head", tuple(TIP), ())
    for k in range(SPARKS):
        out[f"spark{k + 1}"] = ("charge", tuple(TIP), ())
    return out


BELL = np.array([0.0, 22.2, 13.6])
TAIL = curve([np.array(p) for p in ((0, 23.8, -13.6), (0, 26.8, -17.0), (0, 27.4, -21.2), (0, 24.6, -25.0),
                                    (0, 24.4, -29.0))], [1.0] * 5, 7)[0]
WHISKER = [head_at(*p) for p in ((1.45, 0.3, 8.7), (2.6, 0.9, 9.4), (3.7, 0.7, 8.6), (4.5, -0.6, 7.2),
                                 (5.0, -2.4, 6.2),
                                 (5.2, -4.4, 5.8), (5.0, -6.0, 6.4))]
CLOAK = ((0.0, 27.0, 5.0), (0.0, 26.4, -4.0), (0.0, 25.8, -13.0))
ARCS, SPARKS = 3, 3
CLAY = shape.body()
SPINE = [("pelvis", -6.6), ("loin~0.5", -3.6), ("loin", -0.6), ("chest~0.5", 2.4), ("chest", 5.4)]
NECKED = [("chest", -0.30), ("neck1~0.5", 0.0), ("neck1", 0.5), ("neck2~0.5", 1.0), ("neck2", 1.5),
          ("neck3~0.5", 2.0), ("neck3", 2.5), ("head~0.5", 3.0)]
LINE = [*NECK, HEAD]


def up_neck(p):
    """How far up his neck a point is: 0 at its first joint, 3 at his head."""
    best = None
    for k in range(3):
        a = along(p, LINE[k], LINE[k + 1])
        t = a if k == 0 and a < 0 else min(max(a, 0.0), 1.0 if k < 2 else 1.2)
        far = np.linalg.norm(p - LINE[k] - (LINE[k + 1] - LINE[k]) * t)
        if best is None or far < best[0]:
            best = far, k + t
    return best[1]


def hangs(name, side, p):
    """The parts the corners of a piece hang on."""
    s = "L" if side > 0 else "R"
    if name in LEGS:
        _, b, c, d = LEGS[name]
        n, out = name + s, []
        for q in p:
            lower = along(q, c, d)
            if q[1] < d[1] + 0.25:
                out.append(n + "4")
            elif lower > -0.05:
                out.append(step_of(lower, [(n + "3~0.5", 0.0), (n + "3", 0.26)]))
            else:
                out.append(step_of(along(q, b, c), [(n + "2~0.5", 0.0), (n + "2", 0.34), (n + "3~0.5", 1.0)]))
        return out
    if name != "body":
        return [name] * len(p)
    d = {k: CLAY.far(p, only=(k,)) for k in ("trunk", "neck", "arm", "thigh")}
    out = []
    for i, q in enumerate(p):
        near = min(d, key=lambda k: d[k][i])
        if near in ("arm", "thigh"):
            limb = "fore" if near == "arm" else "hind"
            a = along(q, LEGS[limb][0], LEGS[limb][1])
            out.append(step_of(a, [(step_of(q[2], SPINE), 0.02), (f"{limb}{s}1~0.5", 0.24), (f"{limb}{s}1", 0.46)]))
        elif near == "neck" and up_neck(q) > -0.15:
            out.append(step_of(up_neck(q), NECKED))
        else:
            out.append(step_of(q[2], SPINE))
    return out


def placed(name, side, p, n):
    return p, n


# --- his scales, his face, his hooves -------------------------------------------------------------

BRONZE, AMBER, BRIGHT = tone(0.36, 0.15, 0.05), tone(0.93, 0.56, 0.10), tone(1.0, 0.86, 0.42)
IVORY, IVORY_DARK = tone(1.0, 0.95, 0.80), tone(0.70, 0.46, 0.26)
STORM, NIGHT = tone(0.20, 0.16, 0.50), tone(0.06, 0.05, 0.16)
SPARK, WHITE = tone(0.56, 0.72, 1.0), tone(1.0, 1.0, 1.0)


def scaled(spots, table, u, v, dark=0.0):
    """Scales of gold: u round him and v from his head on, both in scales; each lies over the next."""
    k = np.floor(v)
    x = (u + 0.5 * (k % 2)) % 1 - 0.5
    edge = (v - k) - 1.3 * x * x
    lit = np.clip(0.06 + 0.66 * spots.open + 0.34 * spots.way[:, 1] + 0.20 * (spots.cloth(table, 5.0) - 0.5)
                  - dark, 0, 1)
    lit = np.clip(lit + 0.24 * (edge % 1 - 0.45), 0, 1)             # its free end stands out
    out = mix(mix(BRONZE, AMBER, smooth(0.05, 0.55, lit)), BRIGHT, smooth(0.58, 1.0, lit))
    out = mix(out, BRONZE * 0.8, smooth(0.15, 0.0, np.abs(edge)) * 0.72)
    return out * (0.76 + 0.24 * smooth(0.1, 0.8, spots.near))[:, None]


def plates(spots, v):
    """The broad pale plates of his throat and belly."""
    f = v % 1
    lit = np.clip(0.2 + 0.7 * spots.open + 0.25 * spots.way[:, 1] + 0.3 * (f - 0.5), 0, 1)
    out = mix(IVORY_DARK, IVORY, smooth(0.1, 0.8, lit))
    return mix(out, IVORY_DARK * 0.7, smooth(0.14, 0.0, np.minimum(f, 1 - f)) * 0.7)


def paint_body(spots, table):
    p, clay = spots.at, spots.clay
    names = ("trunk", "neck", "arm", "thigh")
    near = clay.nearest(p, names)
    x, y, z = p.T
    out = scaled(spots, table, np.arctan2(np.abs(x), y - 20.5) * 2.7, -z / 1.55)
    belly = smooth(-0.50, -0.78, spots.way[:, 1]) * (np.abs(x) < 3.4)
    out = mix(out, plates(spots, -z / 1.7), belly)
    high = np.array([up_neck(q) for q in p])                        # his neck has its own way round
    middle = np.stack([np.interp(high, range(4), np.array(LINE)[:, i]) for i in range(3)], axis=1)
    ahead = p[:, 2] - middle[:, 2] - 0.55 * (p[:, 1] - middle[:, 1])
    round_it = np.arctan2(np.abs(x), -ahead)
    collar = smooth(-0.2, 0.3, high) * (near != 2)
    out = mix(out, scaled(spots, table, round_it * 1.9, -high * 3.4), collar)
    throat = smooth(0.55, 0.80, spots.way[:, 2]) * smooth(2.5, 1.9, np.abs(x)) * smooth(20.0, 23.0, y) * (z > 8)
    out = mix(out, plates(spots, y / 1.45), throat)
    for limb, number in (("fore", 2), ("hind", 3)):
        a, b = LEGS[limb][:2]
        way = unit(b - a)
        q = p - a
        side = np.cross(way, (1.0, 0, 0))
        out = np.where((near == number)[:, None],
                       scaled(spots, table, np.arctan2(q[:, 0], q @ side) * 2.0, q @ way / 1.45), out)
    ridge = smooth(1.3, 0.5, np.abs(x)) * smooth(0.2, 0.6, spots.way[:, 1]) * (near < 2)
    return mix(out, BRONZE * 0.7, 0.6 * ridge)


def paint_leg(limb):
    a, b, c, d = LEGS[limb]

    def paint(spots, table):
        p, clay = spots.at, spots.clay
        q = p - np.stack([np.interp(p[:, 1], (d[1], c[1], b[1]), (d[i], c[i], b[i])) for i in range(3)], axis=1)
        out = scaled(spots, table, np.arctan2(q[:, 0], q[:, 2]) * 1.35, -p[:, 1] / 1.25)
        low = smooth(10.0, 4.6, p[:, 1])                            # they go over into the colour of the storm
        dusk = mix(NIGHT, mix(STORM, SPARK, 0.35), np.clip(0.1 + 0.7 * spots.open + 0.3 * spots.way[:, 1], 0, 1))
        k = np.floor(-p[:, 1] / 1.0)
        dusk = mix(dusk, NIGHT, 0.5 * smooth(0.2, 0.0, np.abs((-p[:, 1] / 1.0 - k) - 0.1)))
        out = mix(out, dusk, low)
        horn = clay.far(p, only=("hoof",)) < clay.far(p, only=("leg",)) + 0.05
        lit = np.clip(0.15 + 0.6 * spots.open + 0.35 * spots.way[:, 1], 0, 1)
        shoe = mix(NIGHT, tone(0.34, 0.28, 0.52), lit)
        shoe = mix(shoe, SPARK, 0.85 * smooth(0.55, 0.15, p[:, 1]))            # and burn where they touch the ground
        return np.where(horn[:, None], shoe, out)
    return paint


def paint_head(spots, table):
    p, clay = spots.at, spots.clay
    d = {k: clay.far(p, only=(k,)) for k in ("skin", "eye")}
    x, y, z = ((p - HEAD) / K).T
    out = scaled(spots, table, np.arctan2(np.abs(x), y - 0.6) * 2.4, -z / 1.02)
    smooth_skin = scaled(spots, table, 0.5 + 0 * x, 0.5 + 0 * x)
    out = mix(out, smooth_skin, smooth(4.6, 6.6, z) * 0.9)          # his snout has none
    lip = smooth(0.12, -0.12, y + 0.10 - 0.02 * z) * smooth(2.8, 3.6, z)
    out = mix(out, mix(IVORY_DARK, IVORY, np.clip(0.2 + spots.open * 0.8, 0, 1)), 0.85 * lip)
    brow = smooth(2.55, 2.85, y) * (np.abs(x) > 0.5) * (z < 6.6) * smooth(-0.6, 0.6, z)
    out = mix(out, mix(AMBER, IVORY, np.clip(0.2 + 0.9 * spots.way[:, 1], 0, 1)), 0.8 * brow)
    out = mix(out, NIGHT, smooth(0.62, 0.40, np.linalg.norm((np.abs(x) - 1.14, y - 1.2, (z - 9.9) * 0.6), axis=0)))
    near_eye = np.linalg.norm(np.stack([p[:, 0] - EYE[0], (p[:, 1] - EYE[1]) * 1.1, (p[:, 2] - EYE[2]) * 0.72]),
                              axis=0)
    out = mix(out, NIGHT, 0.85 * smooth(1.42, 1.0, near_eye))       # the dark round his eyes
    out = np.where(((spots.way[:, 1] < -0.3) & (y < 0.0) & (z > 2.4) & (np.abs(x) < 1.35))[:, None],
                   mix(NIGHT, tone(0.55, 0.08, 0.12), 0.6), out)
    q = np.degrees(np.arccos(np.clip(((p - EYE) / np.linalg.norm(p - EYE, axis=1)[:, None])
                                     @ unit((0.86, -0.04, 0.60)), -1, 1)))
    iris = mix(WHITE, tone(0.46, 0.82, 1.0), smooth(8, 34, q))
    iris = mix(iris, tone(0.16, 0.24, 0.86), smooth(30, 56, q))
    slit = np.abs((p[:, 2] - EYE[2]) * 0.86 - (p[:, 0] - EYE[0]) * 0.60)
    iris = mix(iris, NIGHT, smooth(0.17, 0.09, slit) * smooth(50, 40, q))
    return np.where((d["eye"] < d["skin"] + 0.02)[:, None], iris, out)


def paint_jaw(spots, table):
    p = spots.at
    x, y, z = ((p - HEAD) / K).T
    out = mix(IVORY_DARK, IVORY, np.clip(0.1 + 0.7 * spots.open + 0.3 * spots.way[:, 1], 0, 1))
    out = mix(scaled(spots, table, np.arctan2(np.abs(x), y + 1.0) * 2.2, -z / 1.0), out, smooth(3.0, 5.0, z))
    inside = (spots.way[:, 1] > 0.3) & (np.abs(x) < 1.0) & (y > -1.6)
    return np.where(inside[:, None], mix(NIGHT, tone(0.62, 0.10, 0.14), 0.7), out)


COATS = {"body": paint_body, "head": paint_head, "jaw": paint_jaw, "fore": paint_leg("fore"),
         "hind": paint_leg("hind")}


# --- the stuff of what hangs on him ---------------------------------------------------------------

def flame(h, w):
    """A lock of his mane: gold at its root, then the blue of lightning, violet and white to its tip."""
    y, x = across(h, w)
    thread = 0.5 + 0.5 * np.sin(2 * math.pi * (3.0 * x + 0.35 * np.sin(4 * y)))
    c = mix(tone(1.0, 0.74, 0.22), tone(0.30, 0.52, 1.0), smooth(0.10, 0.36, y))
    c = mix(c, tone(0.44, 0.26, 0.96), smooth(0.38, 0.70, y))
    c = mix(c, tone(0.92, 0.86, 1.0), smooth(0.70, 1.0, y))
    c = c * (0.74 + 0.30 * thread)[..., None]
    return mix(c, WHITE, 0.50 * smooth(0.10, 0.02, np.abs(x - 0.5)) * smooth(0.05, 0.3, y))


def horn(h, w):
    """Amber where it leaves his brow, white and hot at its tip."""
    y, x = across(h, w)
    c = mix(tone(0.50, 0.22, 0.05), tone(1.0, 0.72, 0.20), smooth(0.0, 0.25, y))
    c = mix(c, tone(1.0, 0.97, 0.74), smooth(0.2, 0.85, y))
    ring = smooth(0.24, 0.05, np.abs((y * 13 + 0.6 * x) % 1 - 0.5)) * smooth(0.65, 0.2, y)
    return mix(c, BRONZE, 0.55 * ring) * (0.80 + 0.28 * np.sin(x * math.pi))[..., None]


def ivory(h, w):
    y, _ = across(h, w)
    return mix(IVORY_DARK, tone(1.0, 0.98, 0.90), smooth(0.0, 0.5, y))


def ear(h, w):
    y, x = across(h, w)
    c = mix(BRONZE, AMBER, 0.3 + 0.7 * y)
    return mix(c, tone(0.36, 0.16, 0.34), smooth(0.28, 0.12, np.abs(x - 0.5)) * smooth(1.0, 0.7, y))


def whisker(h, w):
    y, _ = across(h, w)
    return mix(tone(0.98, 0.80, 0.36), WHITE, y)


def saddle(h, w):
    """His cloth: the storm's blue with a broad hem of gold, clouds in it, and Kinryu's three drops on each side."""
    y, x = across(h, w)
    c = mix(tone(0.10, 0.10, 0.34), tone(0.18, 0.20, 0.56), noise(h, w, 8, 8, 73))
    for cx, cy, r in ((0.24, 0.24, 0.085), (0.70, 0.14, 0.06), (0.62, 0.86, 0.085), (0.16, 0.78, 0.06)):
        curl = np.hypot(x - cx, (y - cy))
        c = mix(c, tone(0.44, 0.50, 0.92), 0.8 * smooth(0.018, 0.006, np.abs(curl - r)) * (y < cy + 0.6 * r))
        c = mix(c, tone(0.44, 0.50, 0.92), 0.8 * smooth(0.016, 0.006, np.abs(curl - 0.45 * r)))
    for at in (0.20, 0.80):                     # x goes over his back, from one side to the other
        u, v = (x - at) / 0.145, (y - 0.5) / 0.30
        r, a = np.hypot(u, v), np.arctan2(v, u)
        c = mix(c, tone(1.0, 0.82, 0.34), smooth(0.10, 0.05, np.abs(r - 0.95)))
        for k in range(3):
            turn = (a - 2 * math.pi * k / 3 + 1.9 * r) % (2 * math.pi)
            c = mix(c, tone(1.0, 0.82, 0.34), smooth(1.45, 1.25, turn) * smooth(0.10, 0.20, r)
                    * smooth(0.80, 0.72, r))
    rim = np.minimum(np.minimum(x, 1 - x) * 2.2, np.minimum(y, 1 - y))
    c = mix(c, tone(0.96, 0.72, 0.26), smooth(0.090, 0.075, rim))
    c = mix(c, tone(0.52, 0.10, 0.10), smooth(0.012, 0.006, np.abs(rim - 0.045)))
    return c


PATCHES = Patches(GEAR, {
    "flame": (0, 0, 48, 128), "horn": (48, 0, 32, 128), "saddle": (80, 0, 128, 96), "ivory": (208, 0, 24, 48),
    "ear": (232, 0, 24, 48), "whisker": (208, 48, 16, 48), "gold": (224, 48, 32, 48), "cord": (0, 128, 32, 32),
    "tuft": (32, 128, 32, 32)})
PAINTS = {"flame": flame, "horn": horn, "saddle": saddle, "ivory": ivory, "ear": ear, "whisker": whisker,
          "gold": gold, "cord": cord, "tuft": tuft}


# --- what hangs on him ----------------------------------------------------------------------------

def tongue(t, root, way, bow, long, wide, joint, tips, steps=5, face=(1.0, 0, 0), flat=0.36, s0=0.0, curl=0.10):
    """A lock like a flame: broad near its root, bowed once this way and once that, with a long thin point; its far
    part hangs on `tips`. face: the way its broad side looks; curl: how much it bows."""
    way, root, bow = unit(way), np.asarray(root, float), np.asarray(bow, float)
    over = np.cross(way, face)
    at = np.linspace(0, 1, steps + 1)
    points = [root + way * long * s + bow * long * s * s + over * long * curl * math.sin(2 * math.pi * s) for s in at]
    radii = [wide * (0.55 + 3.6 * s * (1 - s) ** 1.6) * (1 - s ** 2.2) for s in at]
    t.group += 1
    side = np.cross(way, face)
    t.cord(points, radii, 5, "flame", lambda i, k: joint if i < 2 else tips, flat=flat,
           side=np.cross(side, way) if np.linalg.norm(side) > 1e-3 else (0, 1, 0), tip=True, around=2.0, t=(s0, 1.0))


def dress(t):
    horns(t)
    face(t)
    mane(t)
    tail(t)
    fires(t)
    harness(t)


def horns(t):
    """One horn as lightning is drawn, broken twice, and behind it on each side an antler with a fork."""
    line = [(0.0, 2.6, 2.7), (0.0, 6.6, 3.6), (0.0, 7.4, 1.7), (0.0, 11.0, 2.3), (0.0, 11.7, 0.6), (0.0, 16.4, 0.4)]
    points, radii = [], []
    for (a, ra), (b, rb) in zip(zip(line, (0.95, 0.98, 0.74, 0.74, 0.54, 0.0)),
                                zip(line[1:], (0.98, 0.74, 0.74, 0.54, 0.0))):
        points.append(head_at(*a))
        radii.append(K * ra)
    points.append(head_at(*line[-1]))
    radii.append(0.0)
    t.group += 1
    t.cord(points, radii, 6, "horn", "head", side=(1, 0, 0), tip=True, around=2.0, flat=0.80)
    t.group += 1
    t.turned(head_at(0.0, 2.7, 2.75), (0.0, 1.0, 0.18), [(-0.3, 1.0), (0.2, 1.52), (0.8, 1.44), (1.05, 1.05)], 9,
             "gold", "head")
    for s in (1, -1):
        main = [(1.25, 2.9, 1.4), (2.3, 4.7, 0.2), (2.9, 7.0, -1.2), (2.7, 9.6, -3.2), (3.2, 11.6, -5.6)]
        fork = [(2.75, 6.2, -0.7), (3.7, 8.0, 0.1), (4.0, 10.0, -0.3)]
        twig = [(2.75, 9.0, -2.7), (2.2, 10.9, -2.5), (2.0, 12.6, -3.0)]
        for part, thick in ((main, (0.62, 0.56, 0.48, 0.34, 0.0)), (fork, (0.36, 0.28, 0.0)),
                            (twig, (0.28, 0.2, 0.0))):
            t.group += 1
            t.cord([head_at(x * s, y, z) for x, y, z in part], [K * r for r in thick], 5, "horn", "head",
                   smooth=2 * len(part) - 1, tip=True, around=2.0, side=(0, 0, 1))


def face(t):
    for s, side in (("L", 1), ("R", -1)):
        flip = np.array([side, 1, 1])
        t.group += 1                    # his ear
        t.cord([head_at(1.7 * side, 2.3, 0.4), head_at(2.9 * side, 3.2, -0.9), head_at(3.9 * side, 3.9, -2.8),
                head_at(4.4 * side, 4.0, -4.8)], [0.62, 1.05, 0.85, 0.0], 6, "ear", "ear" + s, flat=0.42, smooth=6,
               side=(0, 1, 0.3), tip=True, around=2.0)
        t.group += 1                    # a whisker, long as his face
        t.cord([p * flip for p in curve(WHISKER, [0.0] * len(WHISKER), 10)[0]],
               [0.26, 0.24, 0.22, 0.2, 0.18, 0.16, 0.13, 0.1, 0.07, 0.0], 4, "whisker",
               lambda i, k, s=s: "whisk" + s if i < 5 else "whiskb" + s, side=(0, 0, 1), tip=True)
        for x, z, long, joint, up in ((1.22, 8.3, 1.7, "head", -1), (1.55, 6.6, 1.0, "head", -1),
                                      (1.72, 5.2, 0.8, "head", -1), (0.98, 7.6, 1.25, "jaw", 1),
                                      (1.24, 5.8, 0.8, "jaw", 1)):
            low = -0.55 if up < 0 else -1.15
            t.group += 1
            t.cord([head_at(x * side, low, z), head_at((x + 0.10) * side, low + up * 0.6 * long, z + 0.05),
                    head_at(x * side, low + up * long, z - 0.10)], [0.30 * K, 0.22 * K, 0.0], 4, "ivory", joint,
                   side=(1, 0, 0), tip=True)
    for k in range(5):                  # his beard
        a = (k - 2) / 2
        tongue(t, head_at(0.62 * a, -2.05, 7.6 - 1.4 * abs(a)), (0.30 * a, -1.0, -0.25), (0, -0.1, 0.35),
               5.2 - 1.2 * abs(a), 0.80, "jaw", "beard", steps=4, face=(1, 0, 0.3 * a))


def back_of_neck(high):
    """A point on the ridge of his neck, and the way out of it."""
    k = min(int(high), 2)
    at = LINE[k] + (LINE[k + 1] - LINE[k]) * (high - k)
    way = unit(LINE[min(k + 1, 3)] - LINE[k])
    out = unit(np.cross((-1.0, 0, 0), way))
    out = out if out[2] < 0 else -out
    return at + out * float(np.interp(high, (0, 1, 2, 3), (2.6, 2.5, 2.2, 2.0))), out, way


def mane(t):
    """Two rows of flames along his neck that stream back, and a tuft between his horns."""
    for k in range(9):
        high = 0.05 + 2.95 * k / 8
        root, out, way = back_of_neck(high)
        n = min(int(high + 0.35), 2) + 1
        for side, lean in ((1, 0.42), (-1, 0.42), (0, 0.0)):
            if side == 0 and k % 2:
                continue
            long = (9.4 if side else 11.0) * (0.80 + 0.30 * math.sin(math.pi * min(high / 3 + 0.12, 1.0))) \
                * (1 + 0.20 * math.sin(4 * k + 2 * side))
            tongue(t, root + (0.65 * side, 0, 0) - out * 0.9, out + (lean * side, 0, 0) - way * 0.25,
                   (0.06 * side, 0.52, -0.22), long, 1.75, step_of(high, NECKED[1:]), f"mane{n}", steps=6,
                   face=(1, 0, 0.35 * side), curl=0.07 if k % 2 else 0.12)
    for k in range(5):
        a = (k - 2) / 2
        tongue(t, head_at(0.9 * a, 2.7, -0.9 - 0.3 * abs(a)), (0.55 * a, 0.75, -1.0), (0.0, 0.15, -0.35),
               7.4 - 1.2 * abs(a), 1.30, "head", "mane4", face=(1, 0.3 * a, 0))


def tail(t):
    """An ox's tail that ends as a bush of flames."""
    t.group += 1
    hung = ["pelvis", "tail1", "tail2~0.5", "tail2", "tail3~0.5", "tail3", "tail3"]
    t.cord(TAIL, [1.12, 0.86, 0.74, 0.70, 0.72, 0.80, 0.30], 6, "gold", hung, side=(1, 0, 0), t=(0.55, 0.95))
    for k in range(7):                  # a crest along it
        i = 0.6 + 0.7 * k
        j = min(int(i), 5)
        at = TAIL[j] * (1 - i + j) + TAIL[j + 1] * (i - j)
        way = unit(TAIL[j + 1] - TAIL[j])
        out = np.cross(way, (1.0, 0, 0))
        out = out if out[1] > 0 else -out
        tongue(t, at + out * 0.2, out * 0.55 + way, out * 0.25, 5.0 + 0.5 * k, 1.15, hung[j + 1], hung[min(j + 2, 6)],
               steps=4)
    end, way = TAIL[5], unit(TAIL[6] - TAIL[4])
    for k in range(9):
        a = 2 * math.pi * k / 8
        out = np.array([math.cos(a), math.sin(a), 0.0]) * (0.0 if k == 8 else 1.0)
        tongue(t, end + out * 0.5, way + out * 0.62, out * -0.22 + (0, 0.42, 0), 12.5 if k == 8 else 9.6 + 1.6
               * math.sin(3 * k), 2.0, "tail3", "tail3", face=np.cross(way, out) if k < 8 else (1, 0, 0), curl=0.06)


def fires(t):
    """Fire that blows back from his shoulders, his haunches and his hooves."""
    for s, side in (("L", 1), ("R", -1)):
        for limb, at, wide in (("fore", (4.35, 23.4, 4.6), 1.0), ("hind", (4.6, 22.6, -10.2), 1.1)):
            for k, (y, long, rise) in enumerate(((0.9, 7.0, 0.50), (-0.7, 8.6, 0.20), (-2.4, 6.6, -0.08))):
                tongue(t, (at[0] * side, at[1] + y, at[2] - 0.4 * k), (0.30 * side, rise, -1.0),
                       (0.04 * side, 0.48, 0),
                       long, 1.45 * wide, step_of(at[2], SPINE), f"fire{limb}{s}", steps=4, face=(1, 0, 0.3 * side))
            low = LEGS[limb][3] * (side, 1, 1)
            for x, y, long in ((0.55, 0.5, 3.6), (-0.55, 0.5, 3.4), (0.0, 1.1, 4.4)):
                tongue(t, low + (x, y, -0.5), (0.35 * x, 0.55, -1.0), (0, 0.25, 0), long, 0.85, f"{limb}{s}3",
                       f"{limb}{s}4", steps=3, face=(1, 0, 0))
            t.group += 1                # a band of gold over each hoof
            way = unit(LEGS[limb][2] - LEGS[limb][3]) * (side, 1, 1)
            t.turned(low + way * 0.95, way, [(-0.1, 0.80), (0.0, 1.14), (0.75, 1.10), (0.85, 0.80)], 9, "gold",
                     f"{limb}{s}3")


def on_him(x, y, z, off=0.3):
    """The place on his skin nearest to a point, and a little out of it."""
    q = CLAY.onto(np.array([[x, y, z]]), 8, 1.2)
    return q[0] + CLAY.way(q, 0.1)[0] * off


def harness(t):
    """A cloth on his back with Kinryu's three drops, held by red cords, and a bell on his breast."""
    many, rows = 11, []
    for i in range(5):
        z = 0.6 - 1.9 * i
        row = []
        for k in range(many):
            a = math.radians(-112 + 224 * k / (many - 1))
            q = on_him(math.sin(a) * 4.4, 21.6 + math.cos(a) * 4.6, z, 0.36)
            if k in (0, many - 1):
                q = q + (0.35 * math.copysign(1, q[0]), 0, 0)
            row.append(q)
        rows.append(row[::-1])

    def hung(i, k):
        if k in (0, many - 1):
            return "flapL" if k == 0 else "flapR"
        return step_of(0.6 - 1.9 * i, SPINE)
    t.sheet(rows, "saddle", hung, thick=0.0, out=[(0.0, 20.0, 0.6 - 1.9 * i) for i in range(5)])
    for z in (1.2, -7.6):               # cords round his body, before and behind it
        ring = []
        for k in range(19):
            a = 2 * math.pi * k / 18
            ring.append(on_him(math.sin(a) * 4.6, 21.2 + math.cos(a) * 5.4, z, 0.22))
        t.group += 1
        t.cord(ring, [0.36] * len(ring), 5, "cord", step_of(z, SPINE), side=(0, 0, 1), t=(0.0, 4.0))
    line = []                           # and one round his breast, to the bell
    for k in range(13):
        a = math.radians(-96 + 192 * k / 12)
        line.append(on_him(math.sin(a) * 5.6, 25.4 - 3.4 * math.cos(a), 5.2 + 8.0 * math.cos(a), 0.24))
    t.group += 1
    t.cord(line, [0.42] * len(line), 5, "cord", "chest", side=(0, 1, 0), t=(0.0, 4.0))
    at = line[6] + (0, -0.1, 0.5)
    for side in (1, -1):
        loop = [at + np.array(p) * (side, 1, 1) for p in ((0.1, 0, 0.1), (1.4, 0.9, 0.0), (2.2, 0.0, -0.3),
                                                         (1.3, -0.6, 0.0), (0.1, 0, 0.2))]
        t.group += 1
        t.cord(loop, [0.30] * 5, 5, "cord", "chest", side=(0, 0, 1), smooth=9)
        tassel(t, [at + (0.3 * side, -0.2, 0.1), at + (1.3 * side, -2.0, 0.5), at + (1.7 * side, -3.6, 0.4)], "bell",
               0.9, 0.18, 3)
    t.group += 1
    t.turned(at + (0, -0.4, 0.4), (0, -1, 0), [(0.0, 0.15), (0.2, 0.80), (0.95, 1.30), (1.75, 1.20), (2.3, 0.62),
                                              (2.4, 0.06)], 10, "gold", "bell")


# --- the Storm Mantle -----------------------------------------------------------------------------

def cloud_picture(n=128):
    """A piece of the storm: dark cloud with lightning in it, torn along its lower end and its sides."""
    y, x = np.mgrid[0:n, 0:n] / n
    puffs = 0.5 * noise(n, n, 5, 5, 81) + 0.3 * noise(n, n, 11, 11, 82) + 0.2 * noise(n, n, 23, 23, 83)
    c = mix(tone(0.07, 0.06, 0.17), tone(0.34, 0.32, 0.62), smooth(0.35, 0.72, puffs))
    c = mix(c, tone(0.62, 0.62, 0.92), 0.6 * smooth(0.66, 0.82, puffs))
    rng = np.random.default_rng(84)
    bright = np.zeros((n, n))
    for start in (0.18, 0.50, 0.82):                    # lightning runs down in it, and forks
        at, line = start, []
        for k in range(13):
            line.append(at)
            at += rng.uniform(-0.085, 0.085) + 0.3 * (start - at)
        middle = np.interp(y, np.linspace(0, 1, 13), line)
        bright = np.maximum(bright, np.exp(-np.abs(x - middle) / 0.010) * smooth(1.0, 0.8, y))
        fork = middle + (y - 0.45) * (0.5 if start < 0.6 else -0.5)
        bright = np.maximum(bright, 0.8 * np.exp(-np.abs(x - fork) / 0.008) * (y > 0.45) * smooth(0.80, 0.6, y))
        bright = np.maximum(bright, 0.34 * np.exp(-np.abs(x - middle) / 0.045))
    c = mix(c, tone(0.62, 0.66, 1.0), np.clip(bright * 1.4, 0, 1))
    c = mix(c, tone(1.0, 0.98, 0.86), smooth(0.55, 0.9, bright))
    rag = 0.20 * (puffs - 0.5) + 0.05 * np.sin(x * 2 * math.pi * 5)
    much = smooth(0.99, 0.78, y + rag) * smooth(0.0, 0.10, x + 0.6 * rag) * smooth(1.0, 0.90, x - 0.6 * rag)
    much = np.clip(much * (0.74 + 0.5 * bright), 0, 1)
    return Picture(np.rint(np.dstack([np.clip(c, 0, 1), np.where(much < 0.04, 0, much)]) * 255).astype(np.uint8),
                   "rgba8")


def light_picture(n=64):
    """Left a star with its glow, right the breadth of a bolt."""
    y, x = (np.mgrid[0:n, 0:2 * n] + 0.5) / n
    u, v = x * 2 - 1, y * 2 - 1
    r = np.hypot(u, v)
    star = np.exp(-(r / 0.30) ** 2) + 0.5 * np.exp(-np.abs(u) / 0.05 - r / 0.35) + 0.5 * np.exp(-np.abs(v) / 0.05
                                                                                              - r / 0.35)
    star = np.clip(star, 0, 1) * smooth(1.0, 0.75, r)
    much = np.where(x < 1, star, np.clip(np.exp(-((y - 0.5) / 0.10) ** 2) + 0.45 * np.exp(-((y - 0.5) / 0.24) ** 2),
                                         0, 1)
                    * smooth(0.5, 0.38, np.abs(y - 0.5)))
    c = mix(tone(0.42, 0.36, 1.0), tone(1.0, 0.98, 0.88), smooth(0.35, 0.9, much))
    return Picture(np.rint(np.dstack([np.clip(c, 0, 1), np.where(much < 0.03, 0, much)]) * 255).astype(np.uint8),
                   "rgba8")


def thin(part, paint, a, b, c, d):
    """Four corners, seen from both sides: a fighter's drawer leaves out the faces that look away."""
    for p, q, r in ((a, b, c), (a, c, d), (c, b, a), (d, c, a)):
        part.face(paint, p, q, r)


def strip(part, rig, joint_of, points, halves, paint):
    """A bolt along points, two strips through one another, seen from every side; drawn by `part`."""
    points = np.asarray(points, float)
    ways = np.gradient(points, axis=0)
    for side in ((0.0, 1.0, 0.0), (0.0, 0.0, 1.0)):
        rows = []
        for i, (p, w, half) in enumerate(zip(points, ways, halves)):
            over = np.asarray(side) - unit(w) * (unit(w) @ np.asarray(side))
            over = unit(over if np.linalg.norm(over) > 1e-3 else (1.0, 0, 0)) * half
            rows.append([(*rig.corner(joint_of, p + over * e, (0, 1, 0)), (0.52 + 0.46 * i / (len(points) - 1),
                                                                         0.5 + 0.5 * e)) for e in (-1, 1)])
        for a, b in zip(rows, rows[1:]):
            thin(part, paint, a[0], a[1], b[1], b[0])


def broken(rng, a, b, steps, wild):
    """A broken line from a to b."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    points = a + (b - a) * np.linspace(0, 1, steps + 1)[:, None]
    points[1:-1] += rng.uniform(-1, 1, (steps - 1, 3)) * wild
    return points


def mantle(rig, cloud, light):
    """A cloak of storm over his shoulders that trails behind him, a collar of it round his neck, and lightning on
    it. All of it hangs on joints of its own, for it goes from him as he falls."""
    part = Part("mantle")
    part.hidden = True

    def sheet(rows, hung, s=(0.0, 1.0)):
        many = len(rows[0])
        ids = [[(*rig.corner(hung(i, k), p, (0, 1, 0)), (s[0] + (s[1] - s[0]) * k / (many - 1), i / (len(rows) - 1)))
                for k, p in enumerate(row)] for i, row in enumerate(rows)]
        for a, b in zip(ids, ids[1:]):
            for k in range(many - 1):
                thin(part, cloud, a[k], b[k], b[k + 1], a[k + 1])
    # over his back: seven points across, from low on one side to low on the other
    rows = []
    for i, z in enumerate((8.6, 5.0, 0.6, -4.4, -9.6, -15.0, -20.6, -26.0)):
        wide, drop = np.interp(i, (0, 2, 4, 5, 7),
                               (5.0, 7.2, 8.4, 8.0, 5.4)), np.interp(i, (0, 2, 5, 7), (4.0, 8.0, 7.0, 3.0))
        top = np.interp(i, (0, 1, 4, 7), (28.4, 28.4, 27.6, 29.4))
        rows.append([(wide * math.sin(a) * (1 + 0.10 * math.sin(3 * i + k)), top - drop * (1 - math.cos(a))
                      + 0.5 * math.sin(2 * i + 1.7 * k), z) for k,
                      a in enumerate(np.radians(np.linspace(100, -100, 9)))])

    def back(i, k):
        if k in (0, 1, 7, 8) and i < 5:
            return ("hem" if i < 3 else "hemb") + ("L" if k < 4 else "R")
        return "cloak" if i < 3 else "cloak2" if i < 5 else "cloak3"
    sheet(rows, back)
    # the collar: two rings of cloud that stand up round the foot of his neck, open before
    for high, out, lean in ((5.4, 2.6, 0.0), (3.4, 4.4, -1.4)):
        ring = []
        for i in range(4):
            u = 1 - i / 3
            r = 4.0 + out * u ** 0.7
            ring.append([(math.sin(a) * r * 1.05, 25.4 + lean + high * u + 2.6 * math.cos(a) * -0.5
                          + 0.4 * math.sin(4 * a), 6.8 - math.cos(a) * r)
                         for a in np.radians(np.linspace(-138, 138, 11))])
        sheet(ring[::-1] if high < 4 else ring, lambda i, k: "cloak", (0.0, 1.0))
    rng = np.random.default_rng(88)
    for k in range(ARCS):               # each arc is there for a moment (raikirin_moves.py)
        for _ in range(3):
            i, j = rng.integers(0, 5), rng.integers(1, 8)
            a = np.array(rows[i][j]) + (0, 0.8, 0)
            b = np.array(rows[min(i + rng.integers(1, 4),
                                  7)][int(np.clip(j + rng.integers(-4, 5), 0, 8))]) + (0, 1.2, 0)
            line = broken(rng, a, b, 6, 1.3)
            line[:, 1] += 2.2 * np.sin(np.linspace(0, math.pi, 7))
            strip(part, rig, f"arc{k + 1}", line, 1.0 * np.array([0.3, 1, 1, 1, 1, 0.8, 0.2]), light)
    return part


def charge(rig, light):
    """What the storm has given his horn: a ball of light on its tip, and lightning between it and his antlers."""
    part = Part("glow")
    part.hidden = True
    for ways in (((1, 0, 0), (0, 1, 0)), ((0, 0, 1), (0, 1, 0)), ((1, 0, 0), (0, 0, 1))):
        u, v = (np.array(w, float) * 4.6 for w in ways)
        q = [(*rig.corner("charge", TIP + u * a + v * b, (0, 1, 0)), (0.25 + 0.24 * a, 0.5 + 0.48 * b))
             for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        thin(part, light, *q)
    rng = np.random.default_rng(89)
    for k in range(SPARKS):
        for goal in ((3.2, 11.6, -5.6), (-3.2, 11.6, -5.6), (0.0, 7.4, 1.7)):
            if rng.uniform() < 0.8:
                strip(part, rig, f"spark{k + 1}", broken(rng, TIP, head_at(*goal), 5, 0.9),
                      0.75 * np.array([1.0, 1, 1, 1, 0.8, 0.3]), light)
    return part


# --- all of him -----------------------------------------------------------------------------------

def pictures(skin_flat):
    sheet = Sheet(skin_flat, {n: shape.PIECES[n][0]() for n in shape.PIECES}, SKIN)
    table = noise(256, 256, 8, 8, 79)
    coats = {n: COATS[n](spots, table) for n, spots in sheet.spots.items()}
    return {"ra_skin": sheet.picture(coats), "ra_cloud": cloud_picture(), "ra_light": light_picture(),
            "ra_gear": opaque(np.clip(PATCHES.lay(PAINTS), 0, 1), mipmaps=True)}


def build(skin_flat):
    """The rig with all his corners on it, at rest: its root is rig.root."""
    rig = Rig(joints())
    under = Part("skin")
    wear(rig, skin_flat, shape, hangs, placed, Paint("ra_skin", lit=1.0), under,
         sides={name: (1, -1) for name in LEGS})
    things = Things(PATCHES)
    dress(things)
    lay(rig, things, under, Paint("ra_gear", lit=1.0))
    light = Paint("ra_light", blend="light")
    for part in (under, mantle(rig, Paint("ra_cloud", blend="veil"), light), charge(rig, light)):
        rig.root.add(part)              # what he is seen through comes last
    rig.root.add(Part("aim", np.array(AIM)))
    return rig
