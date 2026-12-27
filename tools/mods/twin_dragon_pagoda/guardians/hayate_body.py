"""Hayate, the Tengu Lord: his skin, his robes, his wings, his fan and his conch, painted and hung on his bones."""

import math

import numpy as np

import hayate_shape as shape
from bones import Rig, hand_at_rest, unit
from feathers import OUTLINE, Wing, barbs, feather, on_circle, quill, scales
from gear import Patches, Things, along, curve, lay, step_of, wear
from hayate_shape import ANKLE, ELBOW, EYE, HANDLE, HIP, JOINTS, KNEE, SHOULDER, SOLE, WRIST
from paint import Sheet, mix, noise, opaque, smooth, tone
from pearl_file import Paint, Part, Picture     # noqa: I001  (paint.py finds its folder)
from trims import across, cord, crescent, fluff, gold, lacquer, plain, slab, tassel, tuft, wood

SKIN, GEAR = 512, 512
AIM = (0.0, 22.0, 2.0)
THIRDS, HALF = (0.33, 0.67), (0.5,)

WINGS = Wing(
    places=[(1.9, 25.4, -3.1), (6.4, 29.8, -4.4), (12.4, 33.6, -5.0), (16.6, 33.4, -5.0)],
    groups={
        "priA": (3, [(1.0, 9, 17.0, 2.7), (0.92, -2, 18.4, 2.8), (0.80, -13, 18.8, 2.9)], -86),
        "priB": (3, [(0.64, -24, 18.2, 3.0), (0.46, -34, 17.2, 3.1), (0.28, -44, 16.0, 3.1)], -89),
        "priC": (3, [(0.10, -53, 14.8, 3.1), (-0.06, -61, 13.9, 3.1)], -91),
        "secA": (2, [(0.84, -68, 13.3, 3.2), (0.67, -74, 12.7, 3.2), (0.50, -79, 12.1, 3.2)], -89),
        "secB": (2, [(0.32, -84, 11.5, 3.2), (0.14, -89, 10.9, 3.2)], -93),
        "ter": (1, [(0.82, -95, 9.8, 3.1), (0.56, -101, 8.8, 3.0), (0.30, -107, 7.6, 2.8)], -97)},
    shut=(66, 82, -92),
    coverts=[(3, 5, -8, -60, 7.0, 2.5), (2, 6, -62, -88, 6.4, 2.4), (1, 4, -90, -108, 5.2, 2.2)])
CONCH_HIP = np.array([3.9, 16.4, 2.3])      # where his conch hangs, its mouth up
ASKED = {"WIND": "wind"}      # in enemies.lua: the part his program shows and hides


def joints():
    out = {"base": (None, (0.0, 0.0, 0.0), ()), "wind": ("base", (0.0, 0.0, 0.0), ()),
           "pelvis": ("base", JOINTS["pelvis"], ())}
    for name, parent in (("belly", "pelvis"), ("waist", "belly"), ("chest", "waist"), ("neck", "chest"),
                         ("head", "neck")):
        out[name] = (parent, JOINTS[name], HALF)
    for s, side in (("L", 1), ("R", -1)):
        def on(p, side=side):
            return p[0] * side, p[1], p[2]
        out["arm" + s] = ("chest", on(SHOULDER), THIRDS)
        out["fore" + s] = ("arm" + s, on(ELBOW), THIRDS)
        out["hand" + s] = ("fore" + s, on(WRIST), HALF)
        out["sleeve" + s] = ("fore" + s, on(ELBOW * 0.6 + WRIST * 0.4), HALF)
        out["thigh" + s] = ("pelvis", on(HIP), THIRDS)
        out["shin" + s] = ("thigh" + s, on(KNEE), THIRDS)
        out["foot" + s] = ("shin" + s, on(ANKLE), HALF)
        out["lock" + s] = ("head", on((2.5, 31.6, 0.4)), HALF)
    for k, (y, z) in enumerate(((30.6, -3.4), (26.0, -4.6), (21.4, -5.2))):
        out[f"mane{k + 1}"] = (f"mane{k}" if k else "head", (0.0, y, z), HALF)
    out["beard"] = ("head", (0.0, 28.6, 2.5), HALF)
    out["sash"] = ("belly", (0.0, 19.6, 2.8), ())
    out.update(WINGS.joints())
    out["fan"] = ("handR", tuple(held(HANDLE)), ())
    out["fantail"] = ("fan", tuple(held(HANDLE + (3.2, 0, 0))), ())
    out["conch"] = ("pelvis", tuple(CONCH_HIP), ())
    out["horn"] = ("handL", tuple(held((0.0, 2.2, -1.5), 1)), ())
    return out


HAND = 1.18         # his hands, against their clay


def held(p, side=-1):
    """A point of a hand's own space, where it is at rest."""
    return hand_at_rest(ELBOW, WRIST, side) @ (np.asarray(p, float) * HAND) + WRIST * (side, 1, 1)


# --- his skin, his jacket, his trousers -----------------------------------------------------------

SPINE = [("pelvis", 17.6), ("belly~0.5", 18.9), ("belly", 19.7), ("waist~0.5", 20.7), ("waist", 21.6),
         ("chest~0.5", 22.7), ("chest", 24.4), ("neck~0.5", 27.6), ("neck", 28.5), ("head~0.5", 29.4), ("head", 30.4)]


def hangs(name, side, p):
    """The parts the corners of a piece hang on."""
    s = "L" if side > 0 else "R"
    if name in ("fist", "hand"):
        return ["hand" + s if q[1] > -0.3 else f"hand{s}~0.5" if q[1] > -1.3 else "fore" + s for q in p]
    if name != "body":
        return ["head"] * len(p)
    clay, out = CLAY, []
    d = {k: clay.far(p, only=(k,)) for k in ("robe", "sleeve", "arm", "pants", "leg", "skin")}
    for i, q in enumerate(p):
        if min(d["sleeve"][i], d["arm"][i]) < min(d["robe"][i], d["skin"][i]) and q[0] > 3.2:
            a, b = along(q, SHOULDER, ELBOW), along(q, ELBOW, WRIST)
            if a < 0.8:
                out.append(step_of(a, [("chest", -0.4), (f"arm{s}~0.33", -0.16), (f"arm{s}~0.67", 0.08),
                                       ("arm" + s, 0.4)]))
            else:
                out.append(step_of(b, [("arm" + s, -0.3), (f"fore{s}~0.33", -0.1), (f"fore{s}~0.67", 0.12),
                                       ("fore" + s, 0.4), (f"hand{s}~0.5", 0.97)]))
        elif min(d["pants"][i], d["leg"][i]) < d["robe"][i] and q[1] < 18.0:
            a, b = along(q, HIP, KNEE), along(q, KNEE, ANKLE)
            if a < 0.7:
                out.append("pelvis" if q[0] < 0.35 and a < 0.12 else
                           step_of(a, [("pelvis", -0.26), (f"thigh{s}~0.33", -0.06), (f"thigh{s}~0.67", 0.14),
                                       ("thigh" + s, 0.4)]))
            else:
                out.append(step_of(b, [("thigh" + s, -0.42), (f"shin{s}~0.33", -0.16), (f"shin{s}~0.67", 0.10),
                                       ("shin" + s, 0.42), (f"foot{s}~0.5", 0.95), ("foot" + s, 1.12)]))
        else:
            out.append(step_of(q[1], SPINE))
    return out


def placed(name, side, p, n):
    if name not in ("fist", "hand"):
        return p, n
    r = hand_at_rest(ELBOW, WRIST, side)
    return p * HAND @ r.T + WRIST * (side, 1, 1), n @ r.T


RED_DARK, RED, RED_LIT = tone(0.27, 0.035, 0.075), tone(0.70, 0.115, 0.105), tone(0.96, 0.36, 0.24)
INK, BONE = tone(0.07, 0.04, 0.09), tone(1.0, 0.97, 0.86)
CLOTH_DARK, CLOTH, CLOTH_LIT = tone(0.36, 0.44, 0.66), tone(0.80, 0.87, 0.96), tone(1.0, 1.0, 1.0)
NAVY_DARK, NAVY, NAVY_LIT = tone(0.035, 0.045, 0.14), tone(0.10, 0.15, 0.40), tone(0.24, 0.36, 0.72)
MANE_DARK, MANE, MANE_LIT = tone(0.34, 0.42, 0.62), tone(0.76, 0.83, 0.94), tone(1.0, 1.0, 1.0)


def hide(spots, table):
    """Red skin, as lacquer on a mask."""
    grain = spots.cloth(table, 8.0) - 0.5
    lit = np.clip(0.06 + 0.78 * spots.open ** 1.2 + 0.24 * spots.way[:, 1] + 0.16 * grain, 0, 1)
    out = mix(RED_DARK, RED, smooth(0.05, 0.55, lit))
    out = mix(out, RED_LIT, 0.85 * smooth(0.55, 1.0, lit))
    return out * (0.62 + 0.38 * smooth(0.1, 0.8, spots.near))[:, None]


def linen(spots, table):
    grain = spots.cloth(table, 9.0) - 0.5
    lit = np.clip(0.10 + 0.80 * spots.open ** 1.2 + 0.22 * spots.way[:, 1] + 0.25 * grain, 0, 1)
    return mix(mix(CLOTH_DARK, CLOTH, smooth(0.05, 0.6, lit)), CLOTH_LIT, smooth(0.55, 1.0, lit))


def gusts(u, v):
    """Curls of wind woven into cloth: bright where a line of one is."""
    out = 0.0
    for cu, cv, r, way in ((0.22, 0.30, 0.21, 1), (0.74, 0.52, 0.24, -1), (0.30, 0.78, 0.20, -1),
                           (0.85, 0.08, 0.17, 1)):
        x, y = (u - cu + 0.5) % 1 - 0.5, (v - cv + 0.5) % 1 - 0.5
        d, a = np.hypot(x, y), np.arctan2(y, x * way)
        arm = np.abs(((d / r * 2.2 - a / (2 * math.pi)) + 0.5) % 1 - 0.5)
        out = np.maximum(out, smooth(0.17, 0.05, arm) * smooth(r, r * 0.86, d))
    return out


def trousers(spots, table):
    p = spots.at
    grain = spots.cloth(table, 10.0) - 0.5
    lit = np.clip(0.05 + 0.80 * spots.open ** 1.3 + 0.22 * spots.way[:, 1] + 0.2 * grain, 0, 1)
    out = mix(NAVY_DARK, NAVY, smooth(0.05, 0.6, lit))
    out = mix(out, NAVY_LIT, 0.8 * smooth(0.6, 1.0, lit))
    a = np.arctan2(p[:, 0] - (HIP[0] + 0.4), p[:, 2] - 0.3) / (2 * math.pi)
    line = gusts(a * 2 % 1, p[:, 1] / 6.6 % 1) * smooth(16.6, 13.4, p[:, 1])
    out = mix(out, mix(tone(0.42, 0.56, 0.90), tone(0.86, 0.92, 1.0), lit), 0.85 * line)
    out = mix(out, tone(0.98, 0.80, 0.36), smooth(8.75, 8.6, p[:, 1]) * smooth(8.15, 8.3, p[:, 1]))
    return out * (0.55 + 0.45 * smooth(0.1, 0.8, spots.near))[:, None]


def shins(spots, table):
    """Black gaiters bound with a white cord, and white socks."""
    p, sock = spots.at, linen(spots, table)
    lit = np.clip(0.2 + 0.7 * spots.open, 0, 1)
    out = mix(tone(0.03, 0.035, 0.09), tone(0.16, 0.20, 0.42), lit)
    a = np.arctan2(p[:, 0] - 3.2, p[:, 2] - 0.1) / math.pi
    lace = np.minimum(np.abs((p[:, 1] / 1.25 + a) % 1 - 0.5), np.abs((p[:, 1] / 1.25 - a) % 1 - 0.5))
    out = mix(out, tone(0.90, 0.94, 1.0), smooth(0.10, 0.05, lace))
    return np.where((p[:, 1] < 5.5 + 0.12 * np.sin(6 * a))[:, None], sock * 0.98, out)


def paint_body(spots, table):
    p, clay = spots.at, spots.clay
    d = {k: clay.far(p, only=(k,)) for k in ("robe", "sleeve", "arm", "pants", "leg", "skin")}
    out = linen(spots, table)
    fade = smooth(24.0, 18.5, p[:, 1])
    out = mix(out, out * (0.62, 0.76, 1.0), 0.8 * fade)
    out = mix(out, out * (0.55, 0.62, 0.85), smooth(0.05, 0.0, np.abs(p[:, 0])) * (p[:, 2] < 0))   # the back's seam
    neck = hide(spots, table) * (0.55 + 0.45 * smooth(26.4, 28.6, p[:, 1]))[:, None]
    out = np.where(((np.abs(d["skin"]) < np.abs(d["robe"])) & (p[:, 1] > 25.2) & (p[:, 0] < 2.4))[:, None], neck, out)
    arm = (d["arm"] < d["sleeve"]) & (p[:, 0] > 6.0)
    out = np.where(arm[:, None], hide(spots, table), out)
    legs = (np.minimum(d["pants"], d["leg"]) < d["robe"]) & (p[:, 1] < 18.6) & (p[:, 0] < 7.5)
    out = np.where(legs[:, None], np.where((d["leg"] < d["pants"])[:, None], shins(spots, table),
                                           trousers(spots, table)), out)
    return out


def paint_head(spots, table):
    out, p = hide(spots, table), spots.at
    x, y, z = p[:, 0], p[:, 1], p[:, 2]
    front = smooth(0.6, 1.5, z) * smooth(4.2, 3.8, z)
    out = mix(out, out * (0.45, 0.30, 0.42), smooth(0.02, 0.10, -spots.bend) * 0.55)
    out = mix(out, RED_LIT * (1.0, 1.1, 1.0), 0.5 * smooth(5.8, 7.8, z) * smooth(0.0, 0.8, spots.way[:, 1] + 0.4))
    # his eye: gold, slit like a hawk's, under a brow drawn down to the nose
    u = (x - EYE[0]) / 0.84
    arch, rise = np.clip(1 - u * u, 0, 1), 0.20 * u
    upper, lower = EYE[1] + 0.20 * arch ** 0.8 + rise - 0.04, EYE[1] - 0.24 * arch ** 0.7 + rise
    shut = np.minimum(upper - y, y - lower) * (np.abs(u) < 1) - 9 * (np.abs(u) >= 1)
    around = np.hypot((x - EYE[0]) / 1.15, (y - EYE[1] - rise) / 0.62)
    out = mix(out, out * (0.30, 0.16, 0.30), 0.85 * smooth(1.0, 0.55, around) * front)
    out = mix(out, mix(tone(0.86, 0.80, 0.66), BONE, smooth(0.15, -0.1, y - EYE[1])), smooth(0.0, 0.05, shut) * front)
    q = np.hypot(x - 1.16, y - (EYE[1] + 0.0))
    iris = mix(tone(1.0, 0.92, 0.40), tone(0.95, 0.52, 0.06), smooth(0.05, 0.28, q))
    iris = mix(iris, tone(0.30, 0.10, 0.04), smooth(0.25, 0.32, q))
    iris = mix(iris, INK, smooth(0.10, 0.05, np.abs(x - 1.16) + 0.12 * np.abs(y - EYE[1])))
    iris = mix(iris, tone(1, 1, 1), smooth(0.09, 0.05, np.hypot(x - 1.27, y - EYE[1] - 0.09)))
    out = mix(out, iris, smooth(0.36, 0.31, q) * smooth(0.0, 0.05, shut) * front)
    wide = 0.11 + 0.05 * np.clip(u, -1, 1.2)
    line = EYE[1] + 0.20 * arch ** 0.8 + 0.20 * u - 0.02
    out = mix(out, INK, smooth(wide, wide * 0.4, np.abs(y - line)) * smooth(1.35, 1.1, u) * smooth(-1.2, -1.0, u)
              * front)
    out = mix(out, INK, 0.7 * smooth(0.08, 0.03, np.abs(y - lower)) * (np.abs(u) < 1) * front)
    # wrinkles over the nose, and his mouth: dark lips, two teeth that stand out of it
    for k in range(3):
        bend = np.abs(y - (32.75 + 0.32 * k + 0.35 * x))
        out = mix(out, RED_DARK, 0.6 * smooth(0.07, 0.02, bend) * (x < 0.75) * smooth(2.4, 2.9, z) * (z < 3.7))
    mouth = 29.70 - 0.30 * x
    out = mix(out, tone(0.34, 0.03, 0.08), 0.75 * smooth(0.55, 0.30, np.abs(y - mouth + 0.02)) * (x < 1.45) * front
              * smooth(1.9, 2.3, z))
    out = mix(out, INK, smooth(0.11, 0.05, np.abs(y - mouth)) * (x < 1.6) * front)
    tooth = np.abs(x - 0.92) / 0.17 + np.clip(y - mouth - 0.02, 0, 9) / 0.42 + 9 * (y < mouth - 0.04)
    out = mix(out, BONE, smooth(1.1, 0.8, tooth) * front)
    return out


def paint_cap(spots, table):
    p = spots.at
    a = np.arctan2(p[:, 0], p[:, 1] - 31.0)
    n = len(table)
    back = (p[:, 2] * 0.7 - p[:, 1] * 0.3 + 40)
    strand = table[np.floor(back).astype(int) % n, np.floor(a / math.pi * 80).astype(int) % n]
    broad = table[(np.floor(back * 0.5) + 9).astype(int) % n, np.floor(a / math.pi * 24).astype(int) % n]
    lit = np.clip(0.05 + 0.45 * strand + 0.2 * broad + 0.45 * spots.open + 0.2 * spots.way[:, 1] - 0.15, 0, 1)
    out = mix(mix(MANE_DARK, MANE, smooth(0.0, 0.5, lit)), MANE_LIT, smooth(0.5, 0.95, lit))
    return out * (0.45 + 0.55 * smooth(0.05, 0.7, spots.near))[:, None]


def paint_hand(spots, table):
    """Red, with dark claws."""
    out, p = hide(spots, table), spots.at
    claw = np.maximum(smooth(3.9, 4.25, p[:, 1]), smooth(2.45, 2.75, p[:, 1]) * (p[:, 0] > 1.5))
    return mix(out, tone(0.10, 0.09, 0.20) + 0.25 * np.clip(spots.way[:, 2:], 0, 1), claw)


COATS = {"body": paint_body, "head": paint_head, "cap": paint_cap, "fist": hide, "hand": paint_hand}
CLAY = shape.body()

# --- cloth, feathers and wood ---------------------------------------------------------------------


def white_quill(h, w):
    """A feather of his fan: white, and moon blue at its tip, with three bars."""
    y, x, out, fine = barbs(h, w, 91)
    c = mix(tone(1.0, 1.0, 1.0), tone(0.70, 0.84, 1.0), smooth(0.2, 0.6, y))
    c = mix(c, tone(0.10, 0.26, 0.78), smooth(0.62, 0.84, y + 0.08 * (1 - out)))
    for at in (0.36, 0.47, 0.58):
        c = mix(c, tone(0.24, 0.42, 0.86), 0.75 * smooth(0.028, 0.012, np.abs(y - at + 0.05 * out)))
    c = c * (0.80 + 0.24 * fine)[..., None]
    return mix(c, tone(0.98, 0.84, 0.44), smooth(0.07, 0.03, np.abs(x - 0.5)))


def sleeve(h, w):
    """x from the top of the arm (0) to the hem below it (1); y from the shoulder to the hand."""
    y, x = across(h, w)
    out = mix(tone(0.98, 0.99, 1.0), tone(0.60, 0.74, 0.98),
              smooth(0.2, 0.9, y + 0.12 * (noise(h, w, 4, 3, 21) - 0.5)))
    out = mix(out, tone(0.13, 0.22, 0.58), smooth(0.70, 0.98, y + 0.10 * (noise(h, w, 5, 3, 22) - 0.5)))
    line = gusts(x * 1.0 % 1, (y * 1.35 + 0.1) % 1) * smooth(0.25, 0.5, y)
    out = mix(out, tone(0.94, 0.97, 1.0), 0.8 * line)
    out = out * (0.84 + 0.16 * np.cos(x * 9 + 3 * y) + 0.06 * (noise(h, w, 24, 12, 23) - 0.5))[..., None]
    out = mix(out, tone(0.08, 0.10, 0.30), smooth(0.945, 0.955, y))
    return mix(out, tone(0.98, 0.80, 0.36), smooth(0.012, 0.005, np.abs(y - 0.945)))


def obi(h, w):
    y, x = across(h, w)
    out = np.zeros((h, w, 3)) + tone(0.10, 0.14, 0.40)
    q = np.abs((x * 12) % 1 - 0.5) + np.abs((y * 3) % 1 - 0.5)
    out = mix(out, tone(0.92, 0.76, 0.40), smooth(0.07, 0.03, np.abs(q - 0.42)) + 0.8 * smooth(0.12, 0.08, q))
    return mix(out, tone(0.98, 0.84, 0.44), smooth(0.09, 0.06, np.minimum(y, 1 - y))) * \
        (0.84 + 0.2 * np.sin(y * math.pi))[..., None]


def band(h, w):
    """The priest's sash: moon blue, edged with gold."""
    y, x = across(h, w)
    out = mix(tone(0.10, 0.24, 0.66), tone(0.20, 0.42, 0.88), noise(h, w, 16, 4, 31))
    q = np.hypot((y * 10) % 1 - 0.5, (x - 0.5) * 1.6)
    out = mix(out, tone(0.80, 0.90, 1.0), smooth(0.07, 0.03, np.abs(q - 0.32)))
    return mix(out, tone(0.98, 0.82, 0.40), smooth(0.13, 0.09, np.minimum(x, 1 - x)))


def mane(h, w):
    y, x = across(h, w)
    fine, broad = noise(h, w, 2, 48, 11), noise(h, w, 2, 12, 12)
    lit = np.clip(0.75 * fine + 0.45 * broad - 0.05, 0, 1)
    out = mix(mix(MANE_DARK, MANE, smooth(0.0, 0.5, lit)), MANE_LIT, smooth(0.45, 0.9, lit))
    return mix(out, tone(0.42, 0.62, 0.98), 0.75 * smooth(0.70, 1.0, y))


def shell(h, w):
    """A conch: y from its horn mouth piece to its lip."""
    y, x = across(h, w)
    out = mix(tone(0.98, 0.93, 0.80), tone(0.82, 0.60, 0.42), noise(h, w, 10, 5, 61))
    out = mix(out, tone(0.50, 0.26, 0.18), 0.75 * smooth(0.20, 0.08, np.abs((y * 7 + x * 1.0) % 1 - 0.5)))
    return mix(out, tone(1.0, 0.70, 0.60), smooth(0.86, 0.93, y))


def guard(h, w):
    """The cloth guard of a forearm, with a plate of gold on its back."""
    y, x = across(h, w)
    out = mix(tone(0.05, 0.07, 0.20), tone(0.16, 0.24, 0.58), 0.4 + 0.6 * np.sin(x * math.pi))
    lace = np.minimum(np.abs((y * 5 + x * 3) % 1 - 0.5), np.abs((y * 5 - x * 3) % 1 - 0.5))
    out = mix(out, tone(0.86, 0.92, 1.0), 0.8 * smooth(0.09, 0.04, lace))
    return mix(out, tone(0.98, 0.82, 0.40), smooth(0.12, 0.08, np.minimum(y, 1 - y)))


def lining(h, w):
    y, x = across(h, w)
    return mix(tone(0.30, 0.44, 0.84), tone(0.12, 0.16, 0.44), y) * (0.88 + 0.2 * noise(h, w, 4, 12, 61))[..., None]


PATCHES = Patches(GEAR, {
    "quill": (0, 0, 64, 256), "quill back": (64, 0, 64, 256), "white": (128, 0, 64, 256), "mane": (192, 0, 128, 128),
    "sleeve": (192, 128, 128, 128), "down": (320, 0, 64, 128), "down back": (384, 0, 64, 128),
    "scales": (448, 0, 64, 128),
    "obi": (320, 128, 128, 64), "band": (448, 128, 64, 128), "guard": (320, 192, 64, 64), "shell": (384, 192, 64, 64),
    "gold": (0, 256, 64, 64), "cord": (64, 256, 64, 64), "tuft": (128, 256, 64, 64), "fluff": (192, 256, 64, 64),
    "lacquer": (256, 256, 64, 64), "wood": (320, 256, 64, 64), "lining": (384, 256, 64, 64),
    "blue": (448, 256, 32, 32),
    "snow": (480, 256, 32, 32), "ink": (448, 288, 32, 32)})
DOWN = ((0.05, 0.07, 0.20), (0.12, 0.20, 0.52), (0.42, 0.60, 0.96))
PAINTS = {"quill": quill((0.07, 0.10, 0.28), (0.16, 0.30, 0.72), (0.46, 0.78, 1.0), (0.72, 0.88, 1.0), 81),
          "quill back": quill((0.03, 0.035, 0.10), (0.06, 0.09, 0.26), (0.20, 0.42, 0.90), (0.30, 0.44, 0.82), 82),
          "white": white_quill, "mane": mane, "sleeve": sleeve,
          "down": quill((0.06, 0.09, 0.26), (0.18, 0.34, 0.78), (0.62, 0.84, 1.0), (0.80, 0.92, 1.0), 83),
          "down back": quill((0.025, 0.03, 0.08), (0.06, 0.09, 0.24), (0.16, 0.28, 0.66), (0.32, 0.46, 0.84), 84),
          "scales": scales(*DOWN), "obi": obi, "band": band, "guard": guard, "shell": shell, "gold": gold,
          "cord": cord,
          "tuft": tuft, "fluff": fluff, "lacquer": lacquer, "wood": wood, "lining": lining,
          "blue": plain(0.11, 0.22, 0.60), "snow": plain(1.0, 1.0, 1.0), "ink": plain(0.10, 0.12, 0.28)}


# --- what he wears --------------------------------------------------------------------------------

def bound(a, y, lift=0.0):
    """The point of his jacket at a height, `a` degrees round from the front to his left."""
    a = math.radians(a)
    way = np.array([math.sin(a), 0.0, math.cos(a)])
    r = np.linspace(0.3, 6.5, 250)
    d = CLAY.far(np.array([0.0, y, -0.4]) + way * r[:, None], only=("robe", "pants", "skin"))
    out = np.nonzero(d > 0)[0]
    return np.array([0.0, y, -0.4]) + way * (r[out[0]] + lift)


def spine_part(y):
    return step_of(y, SPINE)


def dress(t):
    for side in (1, -1):
        arm(t, side)
        clog(t, side)
        sash(t, side)
        WINGS.dress(t, side, "quill", "quill back", "scales", "down", "down back")
    collars(t)
    belt(t)
    ruff(t)
    hair(t)
    cap(t)
    fan(t)
    conch(t, CONCH_HIP, (0.12, 0.85, 0.35), "conch", 1.0)
    conch(t, on_horn(-2.6), on_horn(1.0) - on_horn(0.0), "horn", 1.0, blown=True)


def sleeve_line(w):
    """The middle of his arm in the sleeve, 0 at the shoulder, 1 at the wrist."""
    if w < 0.5:
        return SHOULDER + (ELBOW - SHOULDER) * w * 2
    return ELBOW + (WRIST - ELBOW) * (w * 2 - 1)


def sleeve_ring(w, side, wide=1.0, deep=1.0):
    """Round the arm above, and a short bag below it: (the points, how far down each is)."""
    at = sleeve_line(w)
    along_it = unit(WRIST - ELBOW) if w > 0.5 else unit(ELBOW - SHOULDER)
    up = unit(np.array([0, 1.0, 0]) - along_it * along_it[1])
    r = (2.05 - 0.15 * w + 0.5 * smooth(0.5, 0.8, w)) * wide
    long = (2.1 + 0.5 * smooth(0.1, 0.4, w) + 3.4 * smooth(0.42, 0.80, w) ** 0.8) * deep
    points, down = [], []
    for k in range(7):                  # over the arm, from its back to its front
        a = math.pi * k / 6
        points.append(at + up * r * math.sin(a) - np.array([0, 0, 1.0]) * r * math.cos(a))
        down.append(0.0)
    for f, z in ((0.5, 0.86), (1.0, 0.45), (1.0, -0.45), (0.5, -0.86)):
        points.append(at + np.array([-0.35 * f, -long * f, r * z]))
        down.append(f)
    return [np.asarray(p) * (side, 1, 1) for p in points], down


def arm(t, side):
    s = "L" if side > 0 else "R"
    steps = [(f"arm{s}~0.33", 0.0), (f"arm{s}~0.67", 0.10), (f"arm{s}", 0.24), (f"fore{s}~0.33", 0.43),
             (f"fore{s}~0.67", 0.53), (f"fore{s}", 0.64)]

    def on(w, f):
        if w > 0.45 and f > 0.2:
            return f"sleeve{s}~0.5" if f < 0.7 or w < 0.55 else "sleeve" + s
        return step_of(w, steps)

    def tube(ws, patch, wide, deep, inside):
        made = [sleeve_ring(w, side, wide, deep) for w in ws]
        first, n, roll = len(t.faces), len(made[0][0]), 3
        t.group += 1
        rings = [m[0][roll:] + m[0][:roll] for m in made]
        down = made[0][1][roll:] + made[0][1][:roll]
        ids = t.rings(rings, patch, lambda i, k: on(ws[i], down[k % n]), around=2.0,
                      ways=[(w - ws[0]) / (ws[-1] - ws[0]) for w in ws])
        t.lined(first, ids, inside, 0.10)
    tube([0.0, 0.13, 0.27, 0.40, 0.49, 0.58, 0.69, 0.80], "sleeve", 1.0, 1.0, "lining")
    tube([0.70, 0.83], "blue", 0.90, 0.93, "blue")
    # the guard on his forearm, and gold at its ends
    way = unit(WRIST - ELBOW) * (side, 1, 1)
    at = (ELBOW * 0.42 + WRIST * 0.58) * (side, 1, 1)
    t.group += 1
    t.turned(at, way, [(-0.2, 1.24), (0.5, 1.26), (2.0, 1.08), (2.1, 1.0)], 10, "guard", "fore" + s)
    for h, r in ((-0.2, 1.32), (2.0, 1.12)):
        t.group += 1
        t.turned(at, way, [(h - 0.18, r - 0.1), (h - 0.12, r + 0.1), (h + 0.12, r + 0.1), (h + 0.18, r - 0.1)], 10,
                 "gold",
                 "fore" + s)


def clog(t, side):
    """A board on one tall tooth, and its thong."""
    s, flip = "L" if side > 0 else "R", np.array([side, 1, 1])
    slab(t, np.array((3.3, SOLE - 0.32, 0.55)) * flip, (1.32, 0.32, 2.75), "wood", "foot" + s, taper=0.92)
    slab(t, np.array((3.3, SOLE - 0.64 - 1.36, 0.35)) * flip, (1.25, 1.36, 0.42), "wood", "foot" + s, taper=1.12)
    for x in (2.05, 4.45):
        t.group += 1
        t.cord([np.array((3.2, SOLE + 0.2, 2.9)) * flip, np.array((x * 0.55 + 1.44, 5.05, 1.4)) * flip,
                np.array((x, SOLE + 0.1, -0.2)) * flip], [0.17, 0.2, 0.17], 5, "cord", "foot" + s, smooth=5)


def sash(t, side):
    """A priest's sash over his shoulder, from his belt before to his belt behind, with pompoms on it."""
    flip = np.array([side, 1, 1])
    line = [bound(24, 20.6, 0.32), bound(27, 23.2, 0.34), bound(30, 25.4, 0.36), np.array((2.35, 27.6, 1.5)),
            np.array((2.6, 28.75, -0.6)), np.array((2.5, 27.9, -2.6)), bound(152, 25.4, 0.36), bound(155, 22.8, 0.34),
            bound(158, 20.6, 0.32)]
    line = np.array(curve(line, [1.0] * len(line), 17)[0])
    way, rows = np.gradient(line, axis=0), []
    for p, w in zip(line, way):
        out = unit(p - np.array([p[0] * 0.35, min(p[1], 26.4), -0.5]))
        over = unit(np.cross(w, out))
        rows.append([(p - over * 0.62) * flip, (p + out * 0.10) * flip, (p + over * 0.62) * flip])
    parts = [spine_part(min(float(p[1]), 26.0)) for p in line]
    t.sheet(rows, "band", lambda i, k: parts[i], "lining", t=(0.0, 1.0), thick=0.08,
            out=[(0, y, -0.4) for y in range(20, 28)])
    for y, a in ((22.3, 26), (25.0, 29)):
        p = bound(a, y, 0.95) * flip
        t.group += 1
        t.turned(p, unit(p * (1, 0, 1)), [(-0.95, 0.12), (-0.7, 0.72), (0.0, 1.05), (0.7, 0.72), (0.95, 0.05)], 8,
                 "fluff",
                 spine_part(y))


def collars(t):
    """Two robes lie one over the other at his neck, the left side over the right."""
    line = [(180, 28.9, 2.25), (112, 28.7, 2.2), (66, 28.0, 2.15), (30, 26.4, None), (9, 24.6, None),
            (-10, 23.0, None), (-22, 21.8, None)]
    for side, over in ((-1, 0.0), (1, 0.16)):
        for j, patch in enumerate(("blue", "snow")):
            rows = []
            for a, y, r in line:
                y0, pair = y + 0.62 * (0.5 - j), []
                for e in (-1, 1):
                    yy = y0 + 0.5 * e
                    if r is None:
                        p = bound(a + 9 * e, min(yy, 26.8), 0.10 + over + 0.07 * j)
                        p[1] = yy
                    else:
                        b = math.radians(a)
                        p = np.array([math.sin(b) * (r + 0.10 * j), yy, -0.65 + math.cos(b) * (r + 0.10 * j) * 1.05])
                    pair.append(p * (side, 1, 1))
                rows.append(pair)
            a, _ = curve([r[0] for r in rows], [0] * len(rows), 11)
            b, _ = curve([r[1] for r in rows], [0] * len(rows), 11)
            grid = [[p, q] for p, q in zip(a, b)]
            t.sheet(grid, patch, lambda i, k, g=grid: spine_part(min(float(g[i][k][1]), 26.4)), thick=0.05,
                    out=[(0, y, -0.4) for y in range(20, 30)])


def belt(t):
    n = 20
    rings = [[bound(360 * k / n, y, lift) for k in range(n)]
             for y, lift in ((18.35, 0.15), (18.45, 0.42), (19.4, 0.46), (20.5, 0.42), (20.6, 0.15))]
    t.group += 1
    t.rings(rings, "obi", lambda i, k: "belly~0.5" if i < 2 else "belly", around=3.999)
    front = bound(0, 19.45, 0.6)
    t.group += 1                        # a knot of cord, and its ends
    t.turned(front, (0, 0, 1), [(-0.1, 0.9), (0.2, 1.05), (0.5, 0.75), (0.62, 0.02)], 10, "gold", "belly")
    for x, long in ((-0.8, 7.4), (0.7, 6.0)):
        tassel(t, [front + (x * 0.5, 0, 0.2), (x * 1.5, 17.6, 4.0), (x * 1.8, 19.4 - long, 4.3)], "sash", 0.95, 0.19)


def ruff(t):
    """Dark feathers round his shoulders, in two rows."""
    for row, (count, high, long, wide, tilt) in enumerate(((14, 28.3, 6.0, 3.0, -0.50), (10, 29.0, 4.2, 2.7, -0.16))):
        for k in range(count):
            half = k % (count // 2) / (count // 2 - 1)          # open before his throat, and behind for his mane
            a = math.radians(38 + 108 * half) * (1 if k < count // 2 else -1)
            way = np.array([math.sin(a), 0.0, math.cos(a)])
            at = np.array([0.0, high, -0.9]) + way * (2.1 + 1.0 * abs(way[0]), 0, 2.0)
            go = way * (1.25, 0, 0.9) + (0, tilt + 0.15 * abs(way[0]), 0)
            feather(t, at, go, np.cross(np.cross(go, (0, 1.0, 0)), go), long, wide, "down back", "chest",
                    "down back", camber=0.16, outline=OUTLINE[1:])


def hair(t):
    line = [(33.4, -3.1, 2.7, 1.3), (31.2, -4.0, 3.1, 1.6), (28.6, -4.7, 3.3, 1.5), (25.6, -5.2, 3.2, 1.35),
            (22.4, -5.6, 2.9, 1.2), (19.2, -6.2, 2.3, 1.0), (16.4, -7.0, 1.5, 0.7)]
    n, rings = 14, []
    for i, (y, z, wide, thick) in enumerate(line):
        rings.append([(math.sin(a) * wide * (1 + 0.10 * math.cos(7 * a)), y,
                       z + math.cos(a) * thick * (1 + 0.24 * math.cos(7 * a)))
                      for a in (2 * math.pi * k / n for k in range(n))])
    steps = [("head", 32.4), ("mane1~0.5", 30.6), ("mane1", 28.6), ("mane2~0.5", 26.0), ("mane2", 23.8),
             ("mane3~0.5", 21.4), ("mane3", 18.6)]
    t.group += 1
    t.rings(rings, "mane", lambda i, k: step_of(line[i][0], steps), around=2.0, tip=(0.0, 14.6, -7.6))
    for x, z, end, wide in ((-2.3, 0.4, 17.4, 0.95), (2.5, 0.2, 15.6, 1.0), (-1.1, -0.9, 13.0, 1.05),
                            (0.9, -1.0, 11.4, 1.1),
                            (0.1, 0.9, 12.4, 0.9)):         # and the ends of it, each by itself
        points = [(x * 0.95, 27.0, -4.9 + z), (x * 1.05, 22.6, -5.7 + z), (x * 0.95, 18.8, -6.5 + z * 1.3),
                  (x * 1.25 + 0.3, end, -7.6 + z * 1.6)]
        t.group += 1
        t.cord(points, [wide * 0.6, wide, wide * 0.75, 0.0], 6, "mane",
               lambda i, k: ("mane1", "mane2~0.5", "mane2", "mane3~0.5", "mane3", "mane3", "mane3")[i], flat=0.6,
               smooth=7,
               side=(0, 0, 1), tip=True)
    for side in (1, -1):
        s, flip = "L" if side > 0 else "R", np.array([side, 1, 1])
        for points, radii, parts in (
                (((2.2, 33.6, 0.9), (3.0, 31.2, 1.1), (3.2, 28.4, 1.6), (3.0, 25.8, 2.4), (3.2, 23.6, 2.6)),
                 (0.5, 0.62, 0.55, 0.4, 0.0), ("head", f"lock{s}~0.5", "lock" + s)),
                (((0.55, 33.15, 3.1), (1.7, 33.95, 2.7), (3.0, 35.0, 1.7), (4.2, 35.6, 0.2), (5.1, 35.2, -1.4)),
                 (0.34, 0.5, 0.42, 0.28, 0.0), ("head",)),              # an eyebrow
                (((0.25, 30.45, 3.2), (1.3, 30.2, 3.3), (2.3, 29.2, 3.2), (2.9, 27.6, 3.1), (3.0, 25.9, 3.0)),
                 (0.24, 0.34, 0.28, 0.2, 0.0), ("head", "beard~0.5", "beard"))):      # his whiskers
            t.group += 1
            last = len(points)
            t.cord([np.array(p) * flip for p in points], list(radii), 5, "mane",
                   lambda i, k, q=parts, m=last: q[min(int(i / 7 * len(q)), len(q) - 1)], flat=0.6, smooth=7,
                   side=(0, 0, 1), tip=True)
    t.group += 1
    t.cord([(0, 28.9, 2.7), (0, 27.7, 3.4), (0, 25.6, 3.9), (0, 23.4, 3.9)], [0.95, 0.85, 0.5, 0.0], 7, "mane",
           lambda i, k: "head" if i < 1 else "beard~0.5" if i < 3 else "beard", flat=0.7, smooth=7, side=(0, 0, 1),
           tip=True)


def cap(t):
    """The small black cap of a mountain priest, tied under his chin, with the moon over it."""
    at, up = np.array((0.0, 34.95, 2.0)), unit((0, 1.0, 0.62))
    t.group += 1
    t.turned(at, up, [(-0.5, 1.28), (0.1, 1.42), (1.35, 1.18), (1.42, 1.0), (1.9, 0.42), (1.95, 0.02)], 8, "lacquer",
             "head",
             start=math.pi / 8)
    t.group += 1
    t.turned(at, up, [(-0.05, 1.42), (0.0, 1.56), (0.28, 1.54), (0.33, 1.36)], 8, "gold", "head", start=math.pi / 8)
    crescent(t, at + up * 1.7 + (0, 1.0, 0.75), (0, 1, 0.1), (0, -0.1, 1), 1.5, "head", thick=0.26)
    for side in (1, -1):
        flip = np.array([side, 1, 1])
        t.group += 1
        t.cord([at + np.array((1.15, -0.1, -0.2)) * flip, np.array((2.75, 33.2, 0.9)) * flip,
                np.array((2.35, 30.2, 1.0)) * flip, np.array((0.2, 27.95, 1.9)) * flip], [0.13] * 4, 4, "cord",
                "head",
               smooth=7)


def on_fan(x, y, z=0.0):
    """A point of his fan at rest: across it, up along its handle, out before its face."""
    r = hand_at_rest(ELBOW, WRIST, -1)
    return held(HANDLE) + np.column_stack([r[:, 1], -r[:, 0], r[:, 2]]) @ (x, y, z)


def fan(t):
    """The feather fan of the tengu, which makes the wind: nine feathers on a handle, in his right hand."""
    on, at = on_fan, held(HANDLE)
    turn = np.column_stack([on_fan(*e) - at for e in np.eye(3)])        # across it, up its handle, out of its face
    face = turn[:, 2]
    t.group += 1
    t.cord([on(0, -3.4), on(0, -3.0), on(0, 1.0), on(0, 4.4)], [0.3, 0.36, 0.3, 0.34], 7, "lacquer", "fan")
    t.group += 1
    t.turned(on(0, -3.5), turn[:, 1], [(-0.3, 0.1), (-0.15, 0.5), (0.25, 0.5), (0.4, 0.3)], 8, "gold", "fan")
    tassel(t, [on(0, -3.6), on(0.1, -5.0), on(0.2, -6.4)], "fantail", 0.85, 0.15, 4)
    for k in range(9):
        a = 90 + (k - 4) * 19.0
        way = on_circle(a)
        long = 9.4 - 0.16 * (k - 4) ** 2
        feather(t, on(0, 3.9, 0.10 * (k - 4)) + turn @ way * 0.9, turn @ way, face, long, 3.3, "white", "fan",
                "white",
                arc=(k - 4) * 3.0, camber=0.12)
    for e in (1, -1):                   # its crest, on both sides
        t.group += 1
        t.turned(on(0, 4.6, 0.05 * e), face * e, [(0.3, 1.75), (0.62, 1.6), (0.7, 1.3), (0.72, 0.02)], 14, "lacquer",
                 "fan",
                 t=(0.2, 0.6))
        t.group += 1
        t.turned(on(0, 4.6, 0.05 * e), face * e, [(0.25, 1.65), (0.45, 1.98), (0.72, 1.86), (0.70, 1.55)], 14, "gold",
                 "fan")
        crescent(t, on(0, 4.5, 0.85 * e), turn[:, 1], face * e, 1.05, "fan", thick=0.2)


def on_horn(far):
    """A point of the conch in his left hand at rest: how far it is along it, from his palm to its lip."""
    return held((0.0, 2.2, -1.5), 1) + hand_at_rest(ELBOW, WRIST, 1)[:, 0] * far


def conch(t, at, way, joint, size, blown=False):
    """His conch in its net of red cord. at: its mouth piece when it is blown, else its middle; way: to its lip."""
    way = unit(way)
    at = np.asarray(at, float) - (0 if blown else way * 2.4)
    if not blown:                       # it hangs with its mouth piece up
        at, way = at + way * 4.8, -way
    profile = [(0.0, 0.26), (0.5, 0.30), (0.95, 0.42), (1.5, 0.80), (1.75, 0.74), (2.3, 1.25), (2.6, 1.15),
               (3.3, 1.72),
               (3.7, 1.62), (4.5, 1.95), (5.1, 1.75), (5.3, 1.2), (4.9, 0.6), (4.2, 0.02)]
    t.group += 1
    t.turned(at, way, [(h * size, r * size) for h, r in profile], 10, "shell", joint)
    t.group += 1
    t.turned(at, way, [(-0.35, 0.34), (-0.3, 0.42), (0.1, 0.24), (0.7, 0.36)], 8, "gold", joint)
    for h, r in ((1.62, 0.86), (2.45, 1.30), (3.5, 1.78)):
        t.group += 1
        t.turned(at, way, [(h - 0.13, r - 0.06), (h, r + 0.12), (h + 0.13, r - 0.06)], 10, "cord", joint, t=(0, 0.3))
    if not blown:
        end = at + way * 4.6
        tassel(t, [end + (0.2, 0, 0.8), end + (0.5, -1.6, 1.2), end + (0.6, -2.8, 1.1)], joint, 0.8, 0.15, 4)


# --- the wind that shields him, which his program shows and hides ----------------------------------

def wind_picture(n=64):
    """A streak of wind: light that thins to nothing at its edges and its ends."""
    y, x = across(n, n)
    line = np.exp(-((y - 0.5) / 0.10) ** 2) + 0.45 * np.exp(-((y - 0.30) / 0.05) ** 2) * smooth(0.2, 0.5, x) \
        + 0.35 * np.exp(-((y - 0.72) / 0.04) ** 2) * smooth(0.8, 0.4, x)
    much = np.clip(line, 0, 1) * np.sin(np.clip(x, 0, 1) * math.pi) ** 0.8
    colour = mix(tone(0.30, 0.55, 1.0), tone(0.95, 1.0, 1.0), smooth(0.45, 1.0, much))
    much = np.where(much < 0.04, 0, much)       # nothing at all is not drawn, and so hides nothing behind it
    out = np.dstack([np.clip(colour, 0, 1), np.clip(much, 0, 1)])
    return Picture(np.rint(out * 255).astype(np.uint8), "rgba8")


def wind(rig, paint, feathers):
    """Streaks that run round him, and feathers in them. It is one part, hidden until his program shows it."""
    part = rig.parts["wind"]
    part.hidden = True
    streaks = [(2.0, 14.0, 0, 250, 2.8, 5.0, 1.0), (7.0, 15.4, 130, 230, 2.4, 6.0, 0.8),
               (12.0, 15.8, 250, 250, 3.0, 6.0, 1.0),
               (16.5, 15.0, 20, 220, 2.4, 5.0, 0.8), (21.0, 14.2, 150, 240, 2.6, 4.0, 0.9),
               (25.5, 13.2, 300, 200, 1.8, 2.0, 0.5),
               (5.0, 16.6, 200, 300, 7.0, 4.0, 0.30),
               (16.0, 16.2, 60, 300, 6.0, 4.0, 0.26)]        # the last two are a veil
    for y, r, first, long, high, rises, much in streaks:
        tint = tuple([int(255 * much)] * 3 + [255])
        steps, rows = 14, []
        for i in range(steps + 1):
            u = i / steps
            a = math.radians(first + long * u)
            at = np.array([math.sin(a) * r, y + rises * u, math.cos(a) * r])
            rows.append([(part.corner(at + (0, high * e, 0), (0, 1, 0), tint), (0.02 + 0.96 * u, 0.5 + 0.48 * e))
                         for e in (-1, 1)])
        for a, b in zip(rows, rows[1:]):
            for turn in (1, -1):
                q = [(part, i, uv) for i, uv in (a[0], b[0], b[1], a[1])][::turn]
                part.face(paint, q[0], q[1], q[2])
                part.face(paint, q[0], q[2], q[3])
    t = Things(PATCHES)
    for k in range(7):
        a = math.radians(51.4 * k + 12)
        at = np.array([math.sin(a) * 13.4, 5.0 + 3.6 * ((k * 3) % 7), math.cos(a) * 13.4])
        way = np.array([math.cos(a), 0.25 * (-1) ** k, -math.sin(a)])
        feather(t, at, way, (math.sin(a) + 0.2, 0.5, math.cos(a)), 3.6, 1.3, "quill", "wind", "quill back")
    lay(rig, t, part, feathers)


# --- all of him -----------------------------------------------------------------------------------

def pictures(skin_flat):
    sheet = Sheet(skin_flat, {n: shape.PIECES[n][0]() for n in shape.PIECES}, SKIN)
    table = noise(256, 256, 8, 8, 77)
    coats = {n: COATS[n](spots, table) for n, spots in sheet.spots.items()}
    return {"ha_skin": sheet.picture(coats), "ha_wind": wind_picture(),
            "ha_gear": opaque(np.clip(PATCHES.lay(PAINTS), 0, 1), mipmaps=True)}


def build(skin_flat):
    """The rig with all his corners on it, at rest: his root is rig.root."""
    rig = Rig(joints())
    under = Part("skin")
    wear(rig, skin_flat, shape, hangs, placed, Paint("ha_skin", lit=1.0), under, {"hand": (1,), "fist": (-1,)})
    things = Things(PATCHES)
    dress(things)
    lay(rig, things, under, Paint("ha_gear", lit=1.0))
    wind(rig, Paint("ha_wind", blend="light"), Paint("ha_gear", lit=1.0))
    rig.root.children.remove(rig.parts["wind"])
    rig.root.add(under)
    rig.root.add(rig.parts["wind"])         # after him, for he is seen through it
    rig.root.add(Part("aim", np.array(AIM)))
    return rig
