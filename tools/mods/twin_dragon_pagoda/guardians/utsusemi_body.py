"""Utsusemi, the Mirror Maiden: her skin, her robes, her hair and her mirror, painted and hung on her bones."""

import math

import numpy as np

import utsusemi_shape as shape
from bones import Rig, about, hand_at_rest, unit
from gear import Patches, Things, curve, wear
from paint import Sheet, mix, noise, opaque, smooth, tone
from pearl_file import Paint, Part      # noqa: I001  (paint.py finds its folder)
from utsusemi_shape import ELBOW, EYE, JOINTS, SHOULDER, WRIST

SKIN, GEAR = 512, 512
AIM = (0.0, 24.0, 2.0)
THIRDS, HALF = (0.33, 0.67), (0.5,)
MIRROR = np.array([0.0, 33.0, -9.6])        # where her mirror hangs at rest, facing +z
RIM, GLASS = 11.0, 9.75                     # how wide its frame and its glass are
MOONS = ("yellow", "green", "blue", "red", "silver", "purple")      # the order in which it turns (enemies.lua)


def joints():
    out = {"base": (None, (0.0, 0.0, 0.0), ()), "pelvis": ("base", JOINTS["pelvis"], ())}
    for name, parent in (("waist", "pelvis"), ("chest", "waist"), ("neck", "chest"), ("head", "neck")):
        out[name] = (parent, JOINTS[name], HALF)
    for s, side in (("L", 1), ("R", -1)):
        def on(p, side=side):
            return p[0] * side, p[1], p[2]
        out["arm" + s] = ("chest", on(SHOULDER), THIRDS)
        out["fore" + s] = ("arm" + s, on(ELBOW), THIRDS)
        out["hand" + s] = ("fore" + s, on(WRIST), HALF)
        out["sleeve" + s] = ("fore" + s, on(WRIST * 0.6 + ELBOW * 0.4), HALF)
        out["strand" + s] = ("head", on((2.75, 30.0, 0.9)), HALF)
        before = "chest"
        for k, p in enumerate(SCARF[:-2]):
            out[f"scarf{k + 1}{s}"] = (before, on(p), HALF if k else ())
            before = f"scarf{k + 1}{s}"
    for k, (y, z) in enumerate(((30.0, -3.0), (23.5, -4.2), (17.0, -4.8))):
        out[f"hair{k + 1}"] = (f"hair{k}" if k else "head", (0.0, y, z), HALF)
    for k, y in enumerate((15.6, 11.0, 6.6)):
        out[f"skirt{k + 1}"] = (f"skirt{k}" if k else "pelvis", (0.0, y, 0.0), HALF)
        out[f"train{k + 1}"] = (f"train{k}" if k else "pelvis", (0.0, y + 0.3, -3.0 - 1.4 * k), HALF)
    out["cord"] = ("pelvis", (0.0, 20.2, 3.2), ())
    out["mirror"] = ("base", tuple(MIRROR), ())
    for s, side in (("L", 1), ("R", -1)):
        out["tassel" + s] = ("mirror", tuple(MIRROR + (7.4 * side, -8.4, 0.0)), ())
    for k in range(len(MOONS)):
        out[f"moon{k + 1}"] = ("mirror", tuple(MIRROR), ())
    return out


# --- her skin and the cap of her hair -------------------------------------------------------------

SPINE = [("pelvis", 17.6), ("waist~0.5", 19.2), ("waist", 20.6), ("chest~0.5", 21.9), ("chest", 23.4),
         ("neck~0.5", 27.3), ("neck", 28.2), ("head~0.5", 29.0), ("head", 29.9)]


def hangs(name, side, p):
    """The parts the corners of a piece hang on."""
    s = "L" if side > 0 else "R"
    if name == "hand":
        return ["hand" + s if q[1] > -0.5 else f"hand{s}~0.5" if q[1] > -1.6 else "fore" + s for q in p]
    if name == "body":
        out = []
        for q in p:
            t = smooth(2.2, 5.2, q[0])
            out.append(f"arm{s}~0.67" if t > 0.75 else f"arm{s}~0.33" if t > 0.3 else
                       min(SPINE, key=lambda n: abs(n[1] - q[1]))[0])
        return out
    return ["head"] * len(p)


HAND = 1.12         # her hands, against their clay


def placed(name, side, p, n):
    if name != "hand":
        return p, n
    r = hand_at_rest(ELBOW, WRIST, side)
    return p * HAND @ r.T + WRIST * (side, 1, 1), n @ r.T


SHADE, PALE, BLUSH = tone(0.62, 0.50, 0.68), tone(0.96, 0.87, 0.86), tone(1.0, 0.975, 0.955)
INK, LIP, ROUGE = tone(0.09, 0.07, 0.16), tone(0.80, 0.12, 0.17), tone(0.86, 0.22, 0.26)
CLOTH_DARK, CLOTH, CLOTH_LIT = tone(0.44, 0.50, 0.72), tone(0.84, 0.88, 0.96), tone(1.0, 1.0, 1.0)
HAIR_DARK, HAIR, HAIR_LIT = tone(0.045, 0.05, 0.13), tone(0.13, 0.15, 0.34), tone(0.50, 0.62, 0.92)


def porcelain(spots, table):
    grain = spots.cloth(table, 11.0) - 0.5
    lit = np.clip(0.12 + 0.80 * spots.open ** 1.2 + 0.16 * spots.way[:, 1] + 0.10 * grain, 0, 1)
    out = mix(SHADE, PALE, smooth(0.05, 0.55, lit))
    out = mix(out, BLUSH, smooth(0.5, 0.95, lit))
    return out * (0.72 + 0.28 * smooth(0.1, 0.8, spots.near))[:, None]


def silk(spots, table):
    grain = spots.cloth(table, 9.0) - 0.5
    lit = np.clip(0.10 + 0.80 * spots.open ** 1.2 + 0.22 * spots.way[:, 1] + 0.25 * grain, 0, 1)
    return mix(mix(CLOTH_DARK, CLOTH, smooth(0.05, 0.6, lit)), CLOTH_LIT, smooth(0.55, 1.0, lit))


def paint_body(spots, table):
    skin = porcelain(spots, table) * (0.80 + 0.20 * smooth(26.6, 28.6, spots.at[:, 1]))[:, None]
    p, clay = spots.at, spots.clay
    bare = np.abs(clay.far(p, only=("skin",))) < np.abs(clay.far(p, only=("robe",)))
    return np.where((bare & (p[:, 1] > 25.6))[:, None], skin, silk(spots, table))


def paint_head(spots, table):
    out, p = porcelain(spots, table), spots.at
    x, y, front = p[:, 0], p[:, 1], smooth(0.8, 1.8, p[:, 2])
    cheek = np.hypot((x - 1.55) / 0.8, (y - 30.85) / 0.5)
    out = mix(out, out * (1.0, 0.76, 0.78), 0.55 * smooth(1.0, 0.1, cheek) * front)
    # her eye: an almond that rises outward, half shut under a heavy lid
    u = (x - EYE[0]) / 0.80
    arch = np.clip(1 - u * u, 0, 1)
    rise = 0.13 * u
    upper, lower = EYE[1] + 0.17 * arch ** 0.7 + rise, EYE[1] - 0.27 * arch ** 0.8 + rise
    shut = np.minimum(upper - y, y - lower) * (np.abs(u) < 1) - 9 * (np.abs(u) >= 1)
    red = np.hypot((x - 1.75) / 0.62, (y - 31.98) / 0.40)       # the red at its outer corner
    out = mix(out, ROUGE, 0.85 * smooth(1.05, 0.35, red) * front)
    white = mix(tone(0.70, 0.70, 0.88), tone(1.0, 1.0, 1.0), smooth(0.20, -0.10, y - EYE[1]))
    out = mix(out, white, smooth(0.0, 0.05, shut) * front)
    q = np.hypot(x - 1.08, y - (EYE[1] + 0.03))
    iris = mix(tone(0.80, 0.86, 1.0), tone(0.34, 0.30, 0.72), smooth(-0.25, 0.32, y - EYE[1]))
    iris = mix(iris, tone(0.16, 0.12, 0.36), smooth(0.24, 0.32, q))
    iris = mix(iris, INK, smooth(0.15, 0.10, q))
    glint = np.hypot(x - 1.20, y - (EYE[1] + 0.06))
    iris = mix(iris, tone(1, 1, 1), smooth(0.12, 0.07, glint))
    iris = mix(iris, tone(1, 1, 1), 0.7 * smooth(0.08, 0.04, np.hypot(x - 0.95, y - (EYE[1] - 0.14))))
    out = mix(out, iris, smooth(0.37, 0.32, q) * smooth(0.0, 0.05, shut) * front)
    wide = 0.115 + 0.075 * np.clip(u, -1, 1.2)
    tail = smooth(1.45, 1.25, u) * smooth(-1.08, -0.95, u)
    line = EYE[1] + 0.17 * arch ** 0.7 + 0.13 * np.minimum(u, 1) + 0.42 * np.clip(u - 0.95, 0, 1)
    out = mix(out, INK, smooth(wide, wide * 0.45, np.abs(y - line - 0.02)) * tail * front)
    out = mix(out, INK, 0.55 * smooth(0.07, 0.02, np.abs(y - lower + 0.01)) * (np.abs(u) < 1) * smooth(-0.6, 0.6, u)
              * front)
    fold = np.abs(y - (EYE[1] + 0.40 * arch ** 0.6 + rise + 0.06))
    out = mix(out, out * (0.72, 0.55, 0.62), 0.6 * smooth(0.06, 0.02, fold) * (np.abs(u) < 0.9) * front)
    # her mouth: small, red in the middle
    smile = y - 0.10 * (x / 0.5) ** 2
    d = np.hypot(x / 0.56, (smile - 30.38) / np.where(smile > 30.38, 0.22 - 0.05 * smooth(0.12, 0.0, x), 0.25))
    out = mix(out, LIP, smooth(1.08, 0.80, d) * front)
    out = mix(out, LIP * 0.45, 0.9 * smooth(0.045, 0.015, np.abs(smile - 30.39)) * (x < 0.52) * front)
    out = mix(out, tone(1.0, 0.72, 0.70), 0.6 * smooth(0.10, 0.03, np.hypot(x - 0.08, (y - 30.26) * 1.6)) * front)
    return out


def sheen(at, strand):
    """The ring of light on smooth hair."""
    return smooth(0.55, 0.0, np.abs(at + 0.5 * (strand - 0.5)))


def paint_cap(spots, table):
    p = spots.at
    a = np.arctan2(p[:, 0], p[:, 2] + 0.4)
    n = len(table)
    y = (p[:, 1] * 0.8).astype(float)
    strand = table[(np.floor(y)).astype(int) % n, np.floor(a / math.pi * 90).astype(int) % n]
    broad = table[(np.floor(y * 0.5) + 9).astype(int) % n, np.floor(a / math.pi * 26).astype(int) % n]
    out = mix(HAIR_DARK, HAIR, np.clip(0.15 + 0.55 * strand + 0.35 * spots.open + 0.25 * spots.way[:, 1] - 0.2, 0, 1))
    ring = sheen((p[:, 1] - 34.55 + 0.35 * np.cos(a * 2)) / 0.75, broad) + 0.5 * sheen((p[:, 1] - 31.4) / 0.9, broad)
    out = mix(out, HAIR_LIT, 0.85 * np.clip(ring, 0, 1) * (0.45 + 0.55 * strand))
    return out * (0.45 + 0.55 * smooth(0.05, 0.7, spots.near))[:, None]


COATS = {"body": paint_body, "head": paint_head, "cap": paint_cap, "hand": porcelain}

# --- cloth, hair and metal ------------------------------------------------------------------------


def across(h, w):
    return np.arange(h)[:, None] / h * np.ones(w), np.arange(w)[None] / w * np.ones((h, 1))


FOLDS = 9           # of the outer robe, from one edge round her back to the other


def fold_of(u, v):
    """How far out a fold of the outer robe stands, -1 to 1."""
    return (np.cos(2 * math.pi * FOLDS * u + 0.8 * np.sin(5 * u + 1)) * 0.7
            + 0.3 * np.cos(2 * math.pi * 5 * u + 1.3)) * smooth(0.02, 0.6, v)


def veins(x, y, seed):
    """The net of a cicada's wing: bright lines between cells."""
    rng = np.random.default_rng(seed)
    cells = rng.uniform(0, 1, (46, 2))
    d = np.stack([np.hypot(np.minimum(np.abs(x - a), 1 - np.abs(x - a)), np.minimum(np.abs(y - b), 1 - np.abs(y - b)))
                  for a, b in cells])
    d.partition(1, axis=0)
    return d[1] - d[0]


def robe(h, w):
    y, x = across(h, w)
    grain = noise(h, w, 24, 24, 5)
    out = mix(tone(0.97, 0.98, 1.0), tone(0.62, 0.72, 0.95),
              smooth(0.25, 0.68, y + 0.10 * (noise(h, w, 3, 4, 6) - 0.5)))
    out = mix(out, tone(0.20, 0.20, 0.52), smooth(0.62, 0.97, y + 0.12 * (noise(h, w, 3, 5, 7) - 0.5)))
    net = veins(x * 3 % 1, y * 2 % 1, 3)
    out = mix(out, mix(tone(0.70, 0.78, 0.98), tone(0.72, 0.80, 1.0), y), 0.75 * smooth(0.022, 0.006, net)
              * smooth(0.12, 0.4, y))
    for cx, cy, r in ((0.17, 0.60, 0.085), (0.5, 0.46, 0.12), (0.83, 0.60, 0.085)):       # moons in her robe
        d = np.hypot((x - cx) * 1.6, y - cy)
        out = mix(out, tone(1.0, 0.98, 0.86), 0.9 * smooth(r, r - 0.012, d))
        out = mix(out, out * (0.90, 0.92, 1.0), smooth(r, r - 0.01, d) * noise(h, w, 9, 9, 12))
        out = mix(out, tone(0.90, 0.92, 1.0), 0.45 * smooth(r + 0.05, r, d) * (d > r))
    for k in range(9):                  # and bands of cloud over them, gold at the edge
        cx, cy = (k * 0.31 + 0.06) % 1, 0.56 + 0.30 * ((k * 0.62) % 1)
        d = np.abs(y - cy) / 0.013 + np.clip(np.abs(x - cx) - 0.055, 0, 1) / 0.012
        out = mix(out, tone(0.96, 0.82, 0.48), smooth(1.25, 0.9, d))
        out = mix(out, tone(0.88, 0.92, 1.0), smooth(0.85, 0.6, d))
    fold = fold_of(x, y)
    out *= (0.80 + 0.20 * smooth(-0.9, 0.5, fold) + 0.06 * (grain - 0.5))[..., None]
    out = mix(out, tone(0.98, 0.80, 0.36), smooth(0.962, 0.970, y) * smooth(0.996, 0.988, y))
    edge = np.minimum(x, 1 - x)
    out = mix(out, tone(0.30, 0.24, 0.62), smooth(0.022, 0.016, edge))
    out = mix(out, tone(0.98, 0.80, 0.36), smooth(0.006, 0.003, np.abs(edge - 0.022)))
    return out


def sleeve(h, w):
    """x from the top of the arm (0) to the hem below it (1); y from the shoulder to the hand."""
    y, x = across(h, w)
    out = mix(tone(0.98, 0.98, 1.0), tone(0.62, 0.72, 0.95),
              smooth(0.25, 0.75, x + 0.1 * (noise(h, w, 4, 3, 21) - 0.5)))
    out = mix(out, tone(0.20, 0.20, 0.52), smooth(0.66, 1.0, x + 0.12 * (noise(h, w, 5, 3, 22) - 0.5)))
    net = veins(x, y * 2 % 1, 8)
    out = mix(out, tone(0.72, 0.80, 1.0), 0.75 * smooth(0.024, 0.006, net) * smooth(0.15, 0.4, x))
    d = np.hypot((x - 0.76) * 1.75, y - 0.70)
    out = mix(out, tone(1.0, 0.98, 0.86), 0.9 * smooth(0.17, 0.155, d))
    out = mix(out, tone(0.90, 0.92, 1.0), 0.45 * smooth(0.23, 0.17, d) * (d > 0.17))
    for cx, cy in ((0.80, 0.62), (0.52, 0.86), (0.86, 0.90)):
        e = np.abs(x - cx) / 0.022 + np.clip(np.abs(y - cy) - 0.05, 0, 1) / 0.01
        out = mix(out, tone(0.96, 0.82, 0.48), smooth(1.25, 0.9, e))
        out = mix(out, tone(0.88, 0.92, 1.0), smooth(0.85, 0.6, e))
    out *= (0.86 + 0.14 * np.cos(x * 9 + 3 * y) + 0.06 * (noise(h, w, 24, 12, 23) - 0.5))[..., None]
    out = mix(out, tone(0.30, 0.24, 0.62), smooth(0.955, 0.965, y))
    return mix(out, tone(0.98, 0.80, 0.36), smooth(0.009, 0.004, np.abs(y - 0.955)))


def inner(h, w):
    """The robes under the outer one, one longer than the other: their hems lie in bands."""
    y, x = across(h, w)
    bands = ((0.0, (0.90, 0.92, 1.0)), (0.80, (0.62, 0.80, 0.94)), (0.862, (0.30, 0.52, 0.80)),
             (0.918, (0.42, 0.28, 0.70)), (0.968, (0.80, 0.24, 0.36)))
    out = np.zeros((h, w, 3)) + tone(*bands[0][1])
    out = mix(out, tone(0.70, 0.76, 0.96), smooth(0.2, 0.8, y))
    bend = 0.012 * np.cos(2 * math.pi * x * 9)
    for at, c in bands[1:]:
        out = np.where((y + bend > at)[..., None],
                       tone(*c) * (0.72 + 0.32 * smooth(at, at + 0.05, y + bend))[..., None],
                       out)
    seig = np.hypot((x * 16 + 0.5 * (np.floor(y * 26) % 2)) % 1 - 0.5, (y * 26) % 1 - 1.0)     # waves, woven in
    out = mix(out, out * 0.86 + 0.02, smooth(0.10, 0.03, np.abs(seig - 0.42)) * (y < 0.80))
    return out * (0.80 + 0.20 * smooth(-0.6, 0.6, np.cos(2 * math.pi * x * 9)))[..., None]


def hair(h, w):
    y, x = across(h, w)
    fine, broad = noise(h, w, 2, 48, 11), noise(h, w, 2, 12, 12)
    out = mix(HAIR_DARK, HAIR, np.clip(0.75 * fine + 0.45 * broad - 0.1, 0, 1))
    for at, much in ((0.10, 0.6), (0.36, 0.8), (0.70, 0.55)):
        out = mix(out, HAIR_LIT, much * smooth(0.085, 0.0, np.abs(y - at + 0.10 * (broad - 0.5))) * fine)
    return mix(out, tone(0.20, 0.22, 0.52), 0.6 * smooth(0.8, 1.0, y))


def scarf(h, w):
    y, x = across(h, w)
    out = mix(tone(0.62, 0.92, 0.95), tone(0.60, 0.56, 0.98), y)
    out = mix(out, tone(0.96, 1.0, 1.0), smooth(0.22, 0.02, np.abs(x - 0.5) - 0.1 * np.sin(y * 24)) * 0.55)
    return mix(out, tone(0.98, 0.86, 0.50), smooth(0.055, 0.03, np.minimum(x, 1 - x)))


def wing(h, w):
    """A cicada's wing: y from its root to its tip."""
    y, x = across(h, w)
    out = mix(tone(0.60, 0.86, 0.96), tone(0.88, 0.84, 1.0), 0.5 + 0.5 * np.sin(5 * y + 3 * x))
    net = veins(x * 0.9 % 1, y * 0.95 % 1, 15)
    out = mix(out, tone(0.98, 0.84, 0.44), smooth(0.05, 0.015, net))
    return mix(out, tone(0.98, 0.84, 0.44), smooth(0.10, 0.05, np.minimum(x, 1 - x)))


def obi(h, w):
    y, x = across(h, w)
    out = np.zeros((h, w, 3)) + tone(0.17, 0.15, 0.42)
    q = np.hypot((x * 10 + 0.5 * (np.floor(y * 5) % 2)) % 1 - 0.5, (y * 5) % 1 - 1.0)
    out = mix(out, tone(0.92, 0.76, 0.40), smooth(0.08, 0.03, np.abs(q - 0.44)) + 0.8
              * smooth(0.08, 0.03, np.abs(q - 0.22)))
    return mix(out, tone(0.98, 0.84, 0.44), smooth(0.09, 0.06, np.minimum(y, 1 - y))) * \
        (0.84 + 0.2 * np.sin(y * math.pi))[..., None]


def frame(h, w):
    """The mirror's frame: x along it, y across it, from the glass outward."""
    y, x = across(h, w)
    out = mix(tone(0.42, 0.30, 0.16), tone(0.98, 0.84, 0.46), np.clip(np.sin(y * math.pi * 3) * 0.5 + 0.6, 0, 1))
    curl = np.abs(np.hypot((x * 4) % 1 - 0.5, (y - 0.5) * 1.1) - 0.26)
    out = mix(out, tone(1.0, 0.94, 0.68), smooth(0.07, 0.02, curl))
    out = mix(out, tone(0.34, 0.20, 0.12), 0.7 * smooth(0.05, 0.02, np.abs(curl - 0.09)))
    return out * (0.88 + 0.2 * noise(h, w, 6, 24, 31))[..., None]


def gold(h, w):
    y, _ = across(h, w)
    out = mix(tone(0.62, 0.36, 0.12), tone(1.0, 0.86, 0.46), np.clip(np.sin(y * math.pi) * 1.15, 0, 1))
    return mix(out, tone(1.0, 0.98, 0.84), smooth(0.16, 0.0, np.abs(y - 0.38))) * \
        (0.92 + 0.14 * noise(h, w, 8, 8, 41))[..., None]


def cord(h, w):
    y, x = across(h, w)
    turn = (x + y * 7) % 1
    return mix(tone(0.42, 0.03, 0.09), tone(0.96, 0.26, 0.24), np.sin(turn * math.pi) ** 0.7)


def tuft(h, w):
    y, x = across(h, w)
    out = mix(tone(0.50, 0.04, 0.10), tone(0.98, 0.30, 0.26), noise(h, w, 2, 20, 51))
    return mix(out, tone(0.98, 0.84, 0.44), smooth(0.16, 0.12, y))


def plain(*rgb):
    def paint(h, w):
        y, _ = across(h, w)
        return tone(*rgb) * (0.80 + 0.24 * np.sin(math.pi * np.clip(y * 1.1, 0, 1)))[..., None]
    return paint


def lining(h, w):
    y, x = across(h, w)
    return mix(tone(0.46, 0.34, 0.80), tone(0.22, 0.14, 0.46), y) * (0.88 + 0.2 * noise(h, w, 4, 12, 61))[..., None]


GEMS = {"yellow": (1.0, 0.86, 0.25), "green": (0.30, 0.92, 0.45), "blue": (0.28, 0.55, 1.0), "red": (1.0, 0.28, 0.24),
        "silver": (0.90, 0.94, 1.0), "purple": (0.72, 0.36, 1.0)}


def gem(name):
    def paint(h, w):
        y, x = across(h, w)
        r = np.hypot(x - 0.42, y - 0.36)
        out = mix(tone(*GEMS[name]) * 1.05, tone(*GEMS[name]) * 0.38, smooth(0.1, 0.62, r))
        return mix(np.clip(out, 0, 1), tone(1, 1, 1), smooth(0.13, 0.05, r))
    return paint


PATCHES = Patches(GEAR, {
    "robe": (0, 0, 256, 256), "sleeve": (256, 0, 128, 256), "hair": (384, 0, 128, 256), "inner": (0, 256, 128, 256),
    "scarf": (128, 256, 64, 128), "wing": (192, 256, 64, 128), "obi": (256, 256, 128, 64),
    "frame": (384, 256, 128, 64),
    "lining": (256, 320, 64, 64), "gold": (320, 320, 64, 64), "cord": (384, 320, 64, 64), "tuft": (448, 320, 64, 64),
    **{f"trim{k}": (128 + 32 * k, 384, 32, 32) for k in range(5)},
    **{f"gem {n}": (288 + 32 * k, 384, 32, 32) for k, n in enumerate(MOONS)}})
PAINTS = {"robe": robe, "sleeve": sleeve, "hair": hair, "inner": inner, "scarf": scarf, "wing": wing, "obi": obi,
          "frame": frame, "lining": lining, "gold": gold, "cord": cord, "tuft": tuft,
          "trim0": plain(1.0, 1.0, 1.0), "trim1": plain(0.46, 0.32, 0.78), "trim2": plain(0.36, 0.62, 0.86),
          "trim3": plain(0.86, 0.28, 0.36), "trim4": plain(0.90, 0.93, 1.0),
          **{f"gem {n}": gem(n) for n in MOONS}}


# --- what the mirror shows: the moon of the stone it turns away ------------------------------------

def moon_in_glass(name, n=128):
    """The mirror's glass with a moon in it, over water."""
    y, x = np.mgrid[0:n, 0:n]
    x, y = (x + 0.5) / n * 2 - 1, (y + 0.5) / n * 2 - 1
    r = np.hypot(x, y)
    c = tone(*GEMS[name])
    out = mix(c * 0.42 + tone(0.03, 0.04, 0.12), c * 0.16 + tone(0.02, 0.02, 0.07), smooth(-0.6, 0.9, y))
    clouds = noise(n, n, 3, 2, 71)
    out = mix(out, c * 0.62 + 0.05, 0.55 * smooth(0.5, 0.75, clouds) * (y < 0.42))
    d = np.hypot(x, y + 0.20)
    out = out + c * (0.85 * np.exp(-np.maximum(d - 0.50, 0) / 0.14))[..., None]
    ball = mix(np.minimum(c * 0.55 + 0.45, 1.0), c * 0.92, smooth(0.0, 0.5, np.hypot(x + 0.14, y + 0.36)))
    seas = noise(n, n, 5, 5, 72)
    ball = ball * (1 - 0.26 * smooth(0.50, 0.66, seas) * smooth(0.5, 0.40, d))[..., None]
    out = mix(out, ball, smooth(0.515, 0.49, d))
    lake = y > 0.46
    wave = np.sin(26 * np.maximum(y - 0.46, 0) ** 0.7 + 3 * np.sin(5 * x))
    path = np.exp(-(x / (0.20 + 0.5 * np.clip(y - 0.46, 0, 1))) ** 2) * smooth(-0.1, 0.6, wave)
    out = np.where(lake[..., None], mix(c * 0.13 + tone(0.02, 0.03, 0.10), np.minimum(c * 0.8 + 0.25, 1), path), out)
    streak = smooth(0.10, 0.0, np.abs(x + 0.55 * y + 0.62)) + 0.6 * smooth(0.04, 0.0, np.abs(x + 0.55 * y + 0.42))
    out = out + 0.13 * streak[..., None]
    return out * (0.35 + 0.65 * smooth(1.0, 0.88, r))[..., None]


GLASSES = Patches(512, {n: (128 * (k % 4), 128 * (k // 4), 128, 128) for k, n in enumerate(MOONS)}, inset=1.0)


def glass_picture():
    out = np.zeros((256, 512, 3))
    for k, n in enumerate(MOONS):
        out[128 * (k // 4):128 * (k // 4) + 128, 128 * (k % 4):128 * (k % 4) + 128] = moon_in_glass(n)
    return opaque(np.clip(out, 0, 1), mipmaps=True)


def glass(rig, k, paint, sides=32):
    """The face of the k-th moon, on both sides of the mirror; each hangs on a part of its own."""
    part = rig.parts[f"moon{k + 1}"]
    x0, y0, w, h = GLASSES.places[MOONS[k]]
    part.hidden = k > 0

    def uv(u, v):
        return (x0 + 1 + u * (w - 2)) / 512, (y0 + 1 + v * (h - 2)) / 256
    for way in (1, -1):
        middle = part.corner((0, 0, 0.18 * way), (0, 0, way))
        ring = [part.corner((math.sin(a) * GLASS * way, math.cos(a) * GLASS, 0.18 * way), (0, 0, way))
                for a in (2 * math.pi * i / sides for i in range(sides))]
        at = [uv(0.5 + 0.5 * math.sin(a), 0.5 - 0.5 * math.cos(a)) for a in (2 * math.pi * i / sides
                                                                          for i in range(sides))]
        for i in range(sides):
            j = (i + 1) % sides
            part.face(paint, (part, middle, uv(0.5, 0.5)), (part, ring[j], at[j]), (part, ring[i], at[i]))


# --- what she wears -------------------------------------------------------------------------------

ROBE = shape.body()


def bound(a, y, lift=0.0):
    """The point of her bound robe at a height, `a` degrees round from the front to her left."""
    a = math.radians(a)
    way = np.array([math.sin(a), 0.0, math.cos(a)])
    r = np.linspace(0.3, 6.0, 230)
    d = ROBE.far(np.array([0.0, y, -0.3]) + way * r[:, None], only=("robe",))
    out = np.nonzero(d > 0)[0]
    return np.array([0.0, y, -0.3]) + way * (r[out[0]] + lift)


def spine_part(y):
    return min(SPINE, key=lambda n: abs(n[1] - y))[0]


def dress(t):
    skirt(t)
    outer(t)
    for side in (1, -1):
        arm(t, side)
        scarves(t, side)
    collars(t)
    belt(t)
    long_hair(t)
    crown(t)
    mirror(t)


def skirt(t):
    """The inner robes, closed all round, to a hem that spreads."""
    around, rows = 36, 11
    rings, ys = [], []
    for i in range(rows):
        h = i / (rows - 1)
        y = 19.4 - 16.2 * h
        wide = 3.25 + 0.4 * smooth(0, 0.4, h) + 3.6 * h ** 3.2
        ring = []
        for k in range(around):
            a = 2 * math.pi * k / around
            r = wide * (1 + 0.075 * h * math.cos(9 * a) + 0.05 * h * math.cos(4 * a + 1))
            ring.append((math.sin(a) * r, y + 0.35 * h ** 3 * math.cos(9 * a), math.cos(a) * r * 0.86 - 0.2 - 1.2 * h
                         * h))
        rings.append(ring)
        ys.append(y)
    first = len(t.faces)
    t.group += 1
    ids = t.rings(rings, "inner", lambda i, k: hem_part("skirt", ys[i]), around=1.999, ways=[i / (rows - 1)
                                                                                         for i in range(rows)])
    t.lined(first, ids, "lining", 0.12)


def hem_part(chain, y):
    steps = [("pelvis", 17.8)]
    for k, at in enumerate((15.6, 11.0, 6.6)):
        steps += [(f"{chain}{k + 1}~0.5", at), (f"{chain}{k + 1}", at - 1.9)]
    return min(steps, key=lambda s: abs(s[1] - y))[0]


def outer(t):
    """The outer robe: open before, and behind a train that lies out on the air."""
    columns, rows = 40, 13
    grid, ys = [], []
    for i in range(rows):
        h = i / (rows - 1)
        low = 19.9 - 17.2 * h
        opens = math.radians(16 + 30 * h ** 1.3)
        wide = 3.75 + 0.5 * smooth(0, 0.35, h) + 4.6 * h ** 2.4
        row = []
        for k in range(columns):
            u = k / (columns - 1)
            a = opens + (2 * math.pi - 2 * opens) * u
            back = ((1 - math.cos(a)) / 2) ** 1.7
            r = wide * (1 + 0.075 * float(fold_of(u, h)))
            row.append((math.sin(a) * r, low - 1.2 * back * h ** 2 + 0.28 * h * h * math.cos(2 * math.pi * FOLDS * u),
                        math.cos(a) * r * 0.88 - 0.2 - 7.5 * back * h ** 1.9))
        grid.append(row)
        ys.append(low)

    def hangs_on(i, k):
        u = k / (columns - 1)
        return hem_part("train" if 0.26 < u < 0.74 else "skirt", ys[i])
    axis = [(0.0, y, -0.2 - 3.0 * (1 - y / 20)) for y in ys]
    t.sheet(grid, "robe", hangs_on, "lining", thick=0.12, out=axis)


def sleeve_line(w):
    """The middle of her arm in the sleeve, 0 at the shoulder, 1 at the wrist."""
    if w < 0.5:
        return SHOULDER + (ELBOW - SHOULDER) * w * 2
    return ELBOW + (WRIST - ELBOW) * (w * 2 - 1)


def sleeve_ring(w, side, wide=1.0, deep=1.0, more=0.0):
    """Round the arm above, and a bag that hangs from it below: (the points, how far down each is)."""
    at = sleeve_line(min(w, 1.0)) + unit(WRIST - ELBOW) * (max(w - 1, 0) * 5.0)
    along = unit(WRIST - ELBOW) if w > 0.5 else unit(ELBOW - SHOULDER)
    up = unit(np.array([0, 1.0, 0]) - along * along[1])
    r = (1.75 - 0.35 * w) * wide
    long = (1.9 + 1.2 * smooth(0.1, 0.45, w) + 7.0 * smooth(0.40, 0.70, w) ** 0.8 + 0.8 * smooth(0.7, 1.0, w)) * deep
    points, down = [], []
    for k in range(9):                  # over the arm, from its back to its front
        a = math.pi * k / 8
        points.append(at + up * r * math.sin(a) - np.array([0, 0, 1.0]) * r * math.cos(a))
        down.append(0.0)
    thin = r * (1 - 0.62 * smooth(0.35, 0.7, w))
    for f, z in ((0.33, 0.9), (0.66, 0.8), (0.95, 0.75), (1.0, 0.0), (0.95, -0.75), (0.66, -0.8), (0.33, -0.9)):
        half = (r + (thin - r) * smooth(0, 0.7, f)) * z
        points.append(at + (0, -long * f, half))
        down.append(f)
    return [np.asarray(p) * (side, 1, 1) + (0, 0, more) for p in points], down, long


def arm(t, side):
    s = "L" if side > 0 else "R"
    stations = [0.02, 0.14, 0.28, 0.40, 0.48, 0.56, 0.66, 0.78, 0.90, 1.0]
    steps = [(0.0, f"arm{s}~0.33"), (0.10, f"arm{s}~0.67"), (0.24, f"arm{s}"), (0.43, f"fore{s}~0.33"),
             (0.53, f"fore{s}~0.67"), (0.64, f"fore{s}")]

    def on(w, f):
        if w > 0.42 and f > 0.2:
            return f"sleeve{s}~0.5" if f < 0.5 or w < 0.5 else "sleeve" + s
        return min(steps, key=lambda q: abs(q[0] - w))[1]

    def tube(ws, patch, wide, deep, v=(0.0, 1.0), inside="lining"):
        made = [sleeve_ring(w, side, wide, deep) for w in ws]
        first = len(t.faces)
        t.group += 1
        n = len(made[0][0])
        roll = 4                # the picture begins on top of the arm
        rings = [m[0][roll:] + m[0][:roll] for m in made]
        down = made[0][1][roll:] + made[0][1][:roll]
        ids = t.rings(rings, patch, lambda i, k: on(ws[i], down[k % n]), around=2.0, t=v,
                      ways=[(w - ws[0]) / (ws[-1] - ws[0]) for w in ws])
        t.lined(first, ids, inside, 0.10)
    tube(stations, "sleeve", 1.0, 1.0)
    tube([0.86, 0.97, 1.045], "trim1", 0.90, 0.95, inside="trim1")
    tube([0.86, 0.97, 1.085], "trim2", 0.80, 0.89, inside="trim2")
    tube([0.86, 0.97, 1.125], "trim4", 0.69, 0.82, inside="trim4")


SCARF = [np.array(p) for p in ((3.0, 25.6, -2.6), (8.0, 30.6, -5.6), (14.0, 31.4, -5.4), (18.2, 26.0, -4.6),
                               (18.6, 18.6, -6.2), (15.4, 12.4, -8.0), (18.0, 6.8, -9.6))]


def scarves(t, side):
    """The scarf of a heavenly maiden: it stands in an arc from her shoulder and swims on the air."""
    s = "L" if side > 0 else "R"
    line, _ = curve([p * (side, 1, 1) for p in SCARF], [1.0] * len(SCARF), 25)
    line = np.array(line)
    way = np.gradient(line, axis=0)
    n = len(SCARF) - 1          # its joints are at its points; half of a joint's turn just there, all of it after
    steps = [(0.5 / n, "scarf1")] + [q for k in range(1, n - 1) for q in ((k / n, f"scarf{k + 1}~0.5"),
                                                                         ((k + 0.5) / n, f"scarf{k + 1}"))]
    rows, parts = [], []
    for i, (p, w) in enumerate(zip(line, way)):
        h = i / (len(line) - 1)
        over = np.array([0.35 * side, 0.25, 1.0])
        wide = unit(over - unit(w) * (over @ unit(w)))
        wide = about(w, 40 * math.sin(h * 7) * side) @ wide
        half = 1.25 * (0.55 + 0.45 * smooth(0.0, 0.2, h)) * (1 - 0.35 * smooth(0.85, 1.0, h))
        rows.append([p - wide * half, p, p + wide * half])
        near = min(range(len(steps)), key=lambda j: abs(steps[j][0] - h))
        parts.append(steps[near][1] + s if "~" not in steps[near][1] else steps[near][1].replace("~", s + "~"))
    t.sheet(rows, "scarf", lambda i, k: parts[i], thick=0.05)


def collars(t):
    """Four robes lie one over the other at her neck, the left side over the right."""
    line = [(180, 28.3, 2.0), (112, 28.05, 1.95), (66, 27.3, 1.95), (34, 26.0, None), (10, 24.6, None),
            (-12, 23.2, None),
            (-26, 21.9, None)]
    for side, over in ((-1, 0.0), (1, 0.16)):
        for j, patch in enumerate(("trim4", "trim3", "trim2", "trim1")):
            rows = []
            for a, y, r in line:
                y0 = y + 0.50 * (1.4 - j)
                pair = []
                for e in (-1, 1):
                    yy = y0 + 0.42 * e
                    aa = a + (9 * e if r is None else 0)
                    lift = 0.10 + over + 0.07 * j if r is None else 0
                    p = bound(aa, min(yy, 26.6), lift) if r is None else np.array(
                        [math.sin(math.radians(a)) * (r + 0.10 * j), yy, -0.45 + math.cos(math.radians(a))
                         * (r + 0.10 * j) * 1.08])
                    if r is None:
                        p[1] = yy
                    pair.append(p * (side, 1, 1))
                rows.append(pair)
            a, _ = curve([r[0] for r in rows], [0] * len(rows), 13)
            b, _ = curve([r[1] for r in rows], [0] * len(rows), 13)
            grid = [[p, q] for p, q in zip(a, b)]
            t.sheet(grid, patch, lambda i, k, g=grid: spine_part(min(float(g[i][k][1]), 26.8)), thick=0.05,
                    out=[(0, y, -0.4) for y in range(20, 30)])


def belt(t):
    n = 24
    rings = []
    for y, lift in ((18.5, 0.30), (18.6, 0.48), (19.6, 0.52), (20.6, 0.52), (21.7, 0.5), (22.2, 0.44), (22.3, 0.2)):
        rings.append([bound(360 * k / n, y, lift) for k in range(n)])
    t.group += 1
    t.rings(rings, "obi", lambda i, k: "waist~0.5" if i < 3 else "waist", around=3.999)
    ring = [bound(360 * k / n, 20.3, 0.66) for k in range(n + 1)]
    t.group += 1
    for a, b in zip(ring, ring[1:]):
        t.cord([a, b], [0.24, 0.24], 5, "cord", "waist~0.5", t=(0, 0.3))
    front = bound(0, 20.3, 0.7)
    t.group += 1
    t.turned(front, (0, 0, 1), [(-0.1, 0.75), (0.15, 0.95), (0.4, 0.8), (0.55, 0.35), (0.58, 0.02)], 12, "gold",
             "waist~0.5")
    for x, long in ((-0.55, 8.2), (0.5, 6.6)):
        t.group += 1
        t.cord([front + (x * 0.5, 0, 0.1), (x * 1.6, 17.8, 4.3), (x * 1.9, 19.4 - long, 4.6)], [0.2, 0.2, 0.2], 5,
               "cord", "cord", smooth=6)
        t.group += 1
        t.turned((x * 1.9, 19.5 - long, 4.6), (0, -1, 0),
                 [(0, 0.12), (0.15, 0.36), (0.5, 0.32), (0.7, 0.42), (2.3, 0.6),
                                                           (2.35, 0.02)], 8, "tuft", "cord")


def long_hair(t):
    """Her hair, cut straight a hand over the hem, and a tied strand before each shoulder."""
    line = [(32.6, -2.6, 2.6, 1.35), (30.4, -3.1, 2.75, 1.45), (28.0, -3.7, 3.0, 1.35), (25.2, -4.15, 3.35, 1.15),
            (22.0, -4.4, 3.4, 1.0), (18.6, -4.75, 3.3, 0.9), (15.2, -5.5, 3.3, 0.8), (12.0, -6.6, 3.5, 0.68),
            (9.2, -7.8, 3.75, 0.55), (8.3, -8.2, 3.7, 0.35)]
    n, rings = 18, []
    for y, z, wide, thick in line:
        rings.append([(math.sin(a) * wide * (1 + 0.05 * math.cos(7 * a)), y + (0.35 if y < 9 else 0)
                       * math.cos(9 * a),
                       z + math.cos(a) * thick * (1 + 0.14 * math.cos(7 * a)))
                      for a in (2 * math.pi * k / n for k in range(n))])
    steps = [("head", 31.4), ("hair1~0.5", 29.4), ("hair1", 26.6), ("hair2~0.5", 23.6), ("hair2", 20.4),
             ("hair3~0.5", 17.0), ("hair3", 13.4)]
    t.group += 1
    t.rings(rings, "hair", lambda i, k: min(steps, key=lambda s: abs(s[1] - line[i][0]))[0], around=2.0,
            tip=(0.0, 8.5, -8.1))
    for side in (1, -1):
        s = "L" if side > 0 else "R"
        points = [np.array(p) * (side, 1, 1)
                  for p in ((2.7, 31.6, 0.5), (3.1, 29.4, 1.0), (3.0, 27.0, 1.9), (2.75, 24.2, 3.0),
                                                       (2.5, 21.6, 3.3), (2.35, 19.4, 3.5))]
        t.group += 1
        t.cord(points, [0.42, 0.5, 0.48, 0.42, 0.5, 0.0], 6, "hair",
               lambda i, k, s=s: "head" if i < 2 else f"strand{s}~0.5" if i < 4 else "strand" + s, flat=0.55,
               smooth=9,
               side=(0, 0, 1), tip=True)
        t.group += 1
        t.turned(points[4] + (0, 0.5, 0.05), (0, -1, 0.1), [(-0.4, 0.5), (-0.3, 0.66), (0.3, 0.66), (0.4, 0.5)], 8,
                 "cord",
                 "strand" + s)


def crescent(t, at, up, out, radius, joint, thick=0.32, open_to=0.62):
    """A moon's sickle, its horns to `up`, facing `out`."""
    at, up, out = np.asarray(at, float), unit(up), unit(out)
    side = np.cross(up, out)
    outer_line, inner_line = [], []
    for k in range(15):
        a = math.radians(-140 + 280 * k / 14)           # from one horn round the bottom to the other
        outer_line.append(at + (side * math.sin(a) - up * math.cos(a)) * radius)
        w = open_to * math.cos(a / 280 * 180) ** 0.8
        inner_line.append(at + (side * math.sin(a) - up * math.cos(a)) * radius * (1 - w))
    for e in (1, -1):
        t.group += 1
        first = len(t.faces)
        ids = [[t.corner(p, "gold", k / 14, f, joint)
                for p, f in ((o, 0.0), ((o + i) / 2 + out * e * thick * (0.3 + 1.2 * (0 < k < 14)), 0.45), (i, 1.0))]
               for k, (o, i) in enumerate(zip(outer_line, inner_line))]
        for a, b in zip(ids, ids[1:]):
            for c in (0, 1):
                t.face(a[c], b[c], b[c + 1], a[c + 1])
        t.outward(first, [at - out * e * 3])


CAP = shape.cap()


def on_cap(a, y, lift):
    a = math.radians(a)
    way = np.array([math.sin(a), 0.0, math.cos(a)])
    r = np.linspace(1.0, 6.0, 200)
    d = CAP.far(np.array([0.0, y, -0.4]) + way * r[:, None])
    return np.array([0.0, y, -0.4]) + way * (r[np.nonzero(d < 0)[0][-1]] + lift)


def crown(t):
    n = 28
    band = [[on_cap(360 * k / n, 33.75 + 0.55 * math.cos(2 * math.pi * k / n) + dy, lift) for k in range(n)]
            for dy, lift in ((-0.32, 0.02), (-0.26, 0.22), (0.26, 0.22), (0.32, 0.02))]
    t.group += 1
    t.rings(band, "gold", "head", around=4.0)
    front = on_cap(0, 34.3, 0.2)
    crescent(t, front + (0, 2.0, 0.25), (0, 1, -0.12), (0, 0.12, 1), 1.95, "head")
    t.group += 1
    t.turned(front + (0, 0.05, 0.1), (0, 0.1, 1), [(-0.1, 0.62), (0.2, 0.62), (0.48, 0.36), (0.55, 0.02)], 10,
             "gem red",
             "head")
    for side in (1, -1):                # two pairs of a cicada's wings
        for root, way, long, wide in (((3.25, 34.0, -0.4), (0.72, 0.62, -0.42), 6.2, 1.25),
                                      ((3.35, 33.3, -0.7), (0.86, 0.08, -0.50), 4.6, 1.0)):
            root, way = np.array(root) * (side, 1, 1), unit(np.array(way) * (side, 1, 1))
            over = unit(np.cross(way, (0.0, 0.35, 1.0)))
            rows = []
            for i in range(7):
                h = i / 6
                half = wide * (0.22 + 1.5 * h ** 0.8 * (1 - h) ** 0.45) if i < 6 else 0.10
                p = root + way * long * h + np.array([0, -0.9 * h * h, 0])
                rows.append([p - over * half, p + np.cross(way, over) * 0.12, p + over * half])
            t.sheet(rows, "wing", "head", thick=0.05)
        t.group += 1
        t.turned(np.array((3.2, 33.75, -0.5)) * (side, 1, 1), (side, 0.1, 0),
                 [(-0.1, 0.72), (0.3, 0.75), (0.6, 0.45), (0.7, 0.02)],
                 10, "gold", "head")


def mirror(t):
    around = 44
    section = [(9.55, 0.30), (9.75, 0.75), (10.3, 1.05), (11.3, 1.0), (11.9, 0.45), (11.9, -0.45), (11.3, -1.0),
               (10.3, -1.05),
               (9.75, -0.75), (9.55, -0.30)]
    rings = []
    for r, z in section:
        rings.append([MIRROR + (math.sin(a) * r, math.cos(a) * r, z)
                      for a in (2 * math.pi * k / around for k in range(around))])
    t.group += 1
    first = len(t.faces)
    ways = [0.0, 0.12, 0.35, 0.7, 1.0, 1.0, 0.7, 0.35, 0.12, 0.0]
    t.rings(rings, "frame", "mirror", around=8.0, ways=ways)
    t.outward(first, [MIRROR + (math.sin(a) * 10.7, math.cos(a) * 10.7, 0)
                      for a in (2 * math.pi * k / around for k in range(around))])
    for k, name in enumerate(MOONS):    # the six stones in the order of their turns, from the top to the right
        a = math.radians(30 + 60 * k)
        for e in (1, -1):
            at = MIRROR + (math.sin(a) * 10.75, math.cos(a) * 10.75, 0.85 * e)
            t.group += 1
            t.turned(at, (0, 0, e), [(0, 1.02), (0.28, 0.98), (0.30, 0.78)], 12, "gold", "mirror")
            t.group += 1
            t.disc(at + (0, 0, 0.62 * e), (0, 0, e), 0.8, 12, f"gem {name}", "mirror")
            t.group += 1
            t.turned(at, (0, 0, e), [(0.28, 0.8), (0.60, 0.8)], 12, f"gem {name}", "mirror", t=(0.7, 0.9))
    crescent(t, MIRROR + (0, 14.0, 0), (0, 1, 0), (0, 0, 1), 2.7, "mirror", thick=0.45)
    for side in (1, -1):                # cords with tassels, from the foot of the frame
        s = "L" if side > 0 else "R"
        root = MIRROR + (7.6 * side, -8.0, 0.0)
        t.group += 1
        t.turned(root + (0, -0.2, 0), (0, -1, 0), [(-0.7, 0.3), (-0.4, 0.8), (0.3, 0.8), (0.7, 0.3)], 8, "gold",
                 "mirror")
        for x, long in ((-0.4, 5.6), (0.45, 7.2)):
            t.group += 1
            t.cord([root + (x, -0.6, 0), root + (x * 1.6, -long * 0.5, 0), root + (x * 1.7, -long, 0)], [0.2] * 3, 5,
                   "cord",
                   "tassel" + s, smooth=5)
            t.group += 1
            t.turned(root + (x * 1.7, -long + 0.1, 0), (0, -1, 0), [(0, 0.12), (0.2, 0.46), (0.6, 0.40), (0.85, 0.52),
                                                                   (2.9, 0.74), (2.95, 0.02)], 8, "tuft",
                                                                   "tassel" + s)


# --- all of her -----------------------------------------------------------------------------------

def pictures(skin_flat):
    sheet = Sheet(skin_flat, {n: shape.PIECES[n][0]() for n in shape.PIECES}, SKIN)
    table = noise(256, 256, 8, 8, 77)
    coats = {n: COATS[n](spots, table) for n, spots in sheet.spots.items()}
    return {"ut_skin": sheet.picture(coats), "ut_glass": glass_picture(),
            "ut_gear": opaque(np.clip(PATCHES.lay(PAINTS), 0, 1), mipmaps=True)}


def build(skin_flat):
    """The rig with all her corners on it, at rest: her root is rig.root."""
    rig = Rig(joints())
    under = Part("skin")
    wear(rig, skin_flat, shape, hangs, placed, Paint("ut_skin", lit=1.0), under, {"hand": (1, -1)})
    things, paint = Things(PATCHES), Paint("ut_gear", lit=1.0)
    dress(things)
    ways = things.normals()
    corners = [(*rig.corner(j, p, n), uv) for j, p, n, uv in zip(things.joints, things.places, ways, things.uvs)]
    for f in things.faces:
        under.face(paint, *(corners[c] for c in f))
    for k in range(len(MOONS)):
        glass(rig, k, Paint("ut_glass"))
    rig.root.add(under)
    rig.root.add(Part("aim", np.array(AIM)))
    return rig
