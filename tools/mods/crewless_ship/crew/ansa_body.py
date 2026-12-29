"""High Ansa: her skin and clothes painted, her long scarf, crow's feather, patched coat, bell, lantern and
spyglass, on her bones. What she needs only for a while (the rope she comes down, the bell in her hand, the three
feathers, the bird that passes over) is part of her too, and ansa_moves.py sizes it away when it is not there.
"""

import math

import numpy as np

import ansa_shape as shape
from ansa_shape import ELBOW, EYE, FRAME, HANDLE, SHOULDER, WRIST
from people import HALF, small      # noqa: I001  (it finds the folder of the next)
from bones import Rig, hand_at_rest, unit
from feathers import feather
from gear import Patches, Things, curve, lay, step_of, wear
from paint import Sheet, mix, noise, opaque, smooth, tone
from pearl_file import Paint, Part
from pearl_textures import light_at, lights
from trims import across, gold, plain, wood

SKIN, GEAR = 512, 512
AIM = (0.0, 27.0, 2.0)
HAND = 1.05                     # her hands, against their clay
LANTERN = np.array([3.9, 22.4, -2.0])
BELL = np.array([3.55, 22.7, 1.35])
ROPE = np.array([4.0, 30.0, 4.0])      # where the rope is built; ansa_moves.py puts it where her hand is
ROPE_TOP = 130.0
BIRD = np.array([0.0, 52.0, -3.0])

# the long end of the scarf, from the back of her neck out behind her to her left: the joints' places, then the tip
SCARF = [np.array(p, float) for p in ((0.9, 32.7, -1.9), (2.7, 31.6, -4.4), (4.8, 29.5, -6.5), (7.2, 28.0, -8.6),
                                      (9.7, 27.2, -10.9), (11.8, 25.4, -13.3), (13.8, 23.9, -15.3))]
SHORT = [np.array(p, float) for p in ((-0.9, 32.6, -1.9), (-1.7, 29.6, -3.3), (-2.3, 26.3, -3.9))]
FEATHER = [np.array(p, float) for p in ((1.9, 39.7, -0.4), (2.7, 43.3, -1.4), (3.2, 46.8, -3.9))]
TAILS = {"tailL": ((2.7, 22.0, 0.3), (3.3, 19.0, 0.4)), "tailR": ((-2.7, 22.0, 0.3), (-3.3, 19.0, 0.4)),
         "tailB": ((0.0, 22.0, -2.2), (0.0, 19.0, -2.8))}


def held(p, side):
    """A point of one of her hands' own space, where it is at rest."""
    return FRAME.held(p, side, HAND)


# the middle of what each fist holds; her spyglass goes through the right one along `TUBE`, to the thumb's side
GRIP = held(HANDLE, -1)
TUBE = -hand_at_rest(ELBOW, WRIST, -1)[:, 0]
GRIP_L = held(HANDLE, 1)
LENS, EYEPIECE = 4.9, -9.4      # along the tube from her fist, drawn out
DRAWN = (4.0, 7.6)              # how far the two inner tubes go in


def along_tube(s):
    return GRIP + TUBE * s


def joints():
    out = FRAME.joints()
    above = "chest"
    for k, at in enumerate(SCARF[:-1]):
        out[f"scarf{k + 1}"] = (above, tuple(at), HALF)
        above = f"scarf{k + 1}"
    out["short1"] = ("chest", tuple(SHORT[0]), HALF)
    out["short2"] = ("short1", tuple(SHORT[1]), HALF)
    out["feather1"] = ("head", tuple(FEATHER[0]), ())
    out["feather2"] = ("feather1", tuple(FEATHER[1]), HALF)
    for name, (root, half) in TAILS.items():
        out[name + "1"] = ("pelvis", root, HALF)
        out[name + "2"] = (name + "1", half, HALF)
    out["glass"] = ("handR", tuple(GRIP), ())
    out["glass2"] = ("glass", tuple(along_tube(-1.6)), ())
    out["glass3"] = ("glass", tuple(along_tube(-5.6)), ())
    for name in ("openL", "gripL", "whistL"):
        out[name] = ("handL", tuple(WRIST), ())
    for k in range(3):
        out[f"dart{k + 1}"] = ("handL", tuple(held((0.3 * (k - 1), 2.0, -0.7), 1)), ())
    out["hbell"] = ("handL", tuple(GRIP_L), ())
    out["hclap"] = ("hbell", tuple(GRIP_L + (0.0, -1.7, 0.0)), ())
    out["bell"] = ("pelvis", tuple(BELL), ())
    out["clapper"] = ("bell", tuple(BELL + (0.0, -1.1, 0.0)), ())
    out["lantern"] = ("pelvis", tuple(LANTERN), ())
    out["rope"] = ("base", tuple(ROPE), ())
    out["bird"] = ("base", tuple(BIRD), ())
    for s, side in (("L", 1), ("R", -1)):
        out["wing" + s] = ("bird", tuple(BIRD + (0.7 * side, 0.0, 0.0)), ())
    return out


# --- her skin and her clothes ---------------------------------------------------------------------

HANDS = {"fist": "handR", "lfist": "gripL", "hand": "openL", "whistle": "whistL"}
SIDES = {"fist": (-1,), "lfist": (1,), "hand": (1,), "whistle": (1,)}
STUFFS = ("coat", "arm", "pants", "band", "stocking", "boot", "skin")


def hangs(name, side, p):
    """The parts the corners of a piece hang on."""
    s = "L" if side > 0 else "R"
    if name in HANDS:
        return [HANDS[name] if q[1] > -0.3 else f"hand{s}~0.5" if q[1] > -1.3 else "fore" + s for q in p]
    if name != "body":
        return ["head"] * len(p)
    out = []
    for q, what in zip(p, nearest(p)):
        if what in ("coat", "arm") and q[0] > 2.9 and q[1] < 31.8:
            out.append(FRAME.arm_part(s, q))
        elif what in ("pants", "band", "stocking", "boot") and q[1] < 21.8:
            out.append(FRAME.leg_part(s, q))
        else:
            out.append(FRAME.back_part(q[1]))
    return out


def nearest(p):
    return [STUFFS[k] for k in CLAY.nearest(p, STUFFS)]


def placed(name, side, p, n):
    if name not in HANDS:
        return p, n
    r = hand_at_rest(ELBOW, WRIST, side)
    return p * HAND @ r.T + WRIST * (side, 1, 1), n @ r.T


TAN = tone(0.40, 0.19, 0.13), tone(0.82, 0.54, 0.37), tone(0.99, 0.77, 0.56)
SEA = tone(0.035, 0.085, 0.17), tone(0.085, 0.27, 0.44), tone(0.36, 0.62, 0.72)
CREAM = tone(0.40, 0.33, 0.27), tone(0.80, 0.72, 0.55), tone(0.98, 0.93, 0.77)
DEEP = tone(0.03, 0.05, 0.10), tone(0.09, 0.17, 0.30), tone(0.24, 0.38, 0.50)
CANVAS = tone(0.08, 0.055, 0.05), tone(0.27, 0.19, 0.13), tone(0.52, 0.41, 0.28)
SOFT = tone(0.09, 0.045, 0.035), tone(0.40, 0.22, 0.11), tone(0.70, 0.47, 0.26)
CAP = tone(0.07, 0.035, 0.035), tone(0.27, 0.14, 0.09), tone(0.50, 0.31, 0.18)
BRASS = tone(0.34, 0.18, 0.06), tone(0.80, 0.55, 0.20), tone(1.0, 0.90, 0.58)
INK, GREY = tone(0.075, 0.045, 0.06), tone(0.68, 0.66, 0.64)


def stuff(spots, table, colours, grain=0.2, size=9.0, up=0.22):
    dark, middle, light = colours
    lit = np.clip(0.08 + 0.80 * spots.open ** 1.25 + up * spots.way[:, 1] + grain * (spots.cloth(table, size) - 0.5),
                  0, 1)
    out = mix(mix(dark, middle, smooth(0.05, 0.6, lit)), light, 0.85 * smooth(0.58, 1.0, lit))
    return out * (0.62 + 0.38 * smooth(0.1, 0.8, spots.near))[:, None]


def patch(out, spots, table, colours, where, at, half, lean=0.0):
    """A square of another cloth sewn on, with its stitches round it. where: which spots may have it."""
    p = spots.at
    c, s = math.cos(lean), math.sin(lean)
    x, y = p[:, 0] - at[0], p[:, 1] - at[1]
    q = np.maximum(np.abs(c * x + s * y) / half[0], np.abs(c * y - s * x) / half[1])
    on = where & (np.abs(p[:, 2] - at[2]) < 1.3)
    out = np.where((on & (q < 1))[:, None], stuff(spots, table, colours, 0.3), out)
    stitch = on * smooth(0.10, 0.04, np.abs(q - 0.82)) * (np.sin((x + y) * 11) > -0.2)
    out = mix(out, INK if colours is CREAM else CREAM[2], 0.8 * stitch)
    return mix(out, out * 0.45, on * smooth(0.10, 0.03, np.abs(q - 1.04)))


def coat_cloth(spots, table):
    """Sea blue, faded where the weather has had it."""
    out = stuff(spots, table, SEA, 0.3, 8.0)
    faded = smooth(0.52, 0.72, spots.cloth(table, 11.0, 2)) * smooth(-0.2, 0.7, spots.way[:, 1] + 0.3)
    return mix(out, out * 0.55 + tone(0.34, 0.48, 0.52) * 0.45, 0.55 * faded)


def paint_body(spots, table):
    p = spots.at
    near = np.array(nearest(p))
    x, y, z = np.abs(p[:, 0]), p[:, 1], p[:, 2]
    coat = coat_cloth(spots, table)
    coat = mix(coat, coat * 0.4, smooth(0.09, 0.03, np.abs(x - 1.55)) * (z > 0) * (y < 31))     # its seams
    coat = mix(coat, coat * 0.4, smooth(0.09, 0.03, x) * (z < 0))
    coat = patch(coat, spots, table, CREAM, near == "coat", (1.6, 26.3, 1.3), (0.75, 0.85), 0.2)
    coat = patch(coat, spots, table, DEEP, near == "coat", (6.2, 25.9, -2.0), (1.0, 1.05), 0.8)
    coat = patch(coat, spots, table, CANVAS, near == "coat", (1.3, 29.4, -2.4), (0.85, 0.7), -0.3)
    coats = {"coat": coat, "skin": stuff(spots, table, TAN, 0.14), "arm": stuff(spots, table, TAN, 0.18),
             "pants": stuff(spots, table, CANVAS, 0.3), "band": stuff(spots, table, CAP, 0.2),
             "boot": boots(spots, table)}
    stripe = smooth(0.44, 0.50, np.abs((y / 1.5) % 1 - 0.5) * 2)
    coats["stocking"] = mix(stuff(spots, table, CREAM, 0.2), stuff(spots, table, DEEP, 0.2), stripe)
    out = np.zeros((len(p), 3))
    for name, c in coats.items():
        out = np.where((near == name)[:, None], c, out)
    out = patch(out, spots, table, CREAM, near == "pants", (2.0, 18.6, 1.7), (0.7, 0.75), -0.25)
    shirt = (near == "coat") & (z > 0.6) & (x < 0.62 * np.clip((y - 28.0) / 2.6, 0, 1.3))     # her shirt, under it
    return np.where(shirt[:, None], stuff(spots, table, CREAM, 0.15), out)


def boots(spots, table):
    """Soft leather that lies in folds, with a turned top, a lace and a dark sole."""
    p = spots.at
    x, y, z = np.abs(p[:, 0]), p[:, 1], p[:, 2]
    out = stuff(spots, table, SOFT, 0.35)
    a = np.arctan2(x - 2.35, z - 0.1)
    for fold in (7.8, 6.5, 3.7):
        out = mix(out, out * 0.5, smooth(0.22, 0.05, np.abs(y - fold - 0.3 * np.sin(2 * a + fold))) * (y > 3.0))
    out = mix(out, stuff(spots, table, CAP, 0.3), smooth(9.2, 9.35, y))
    out = mix(out, CREAM[1] * 0.9, smooth(0.14, 0.07, np.abs(y - 9.35)) * (np.sin(a * 17) > 0))
    lace = (y > 2.8) * (y < 8.9) * (z > 0.4) * smooth(0.13, 0.06,
                                                      np.abs(((y / 0.9 + (x - 2.35) * 1.3) % 1) - 0.5) * 0.9)
    out = mix(out, INK, 0.85 * lace * (np.abs(x - 2.35) < 0.45))
    out = mix(out, out * 0.55, smooth(1.55, 1.2, np.abs(y - 1.0) + np.maximum(2.4 - z, 0)) * 0.6)
    return mix(out, tone(0.055, 0.035, 0.03), smooth(0.66, 0.54, y))


def paint_head(spots, table):
    """Weathered and brown: one eye wide and sharp, the other squeezed to a slit, and a thin crooked smile."""
    out, p = stuff(spots, table, TAN, 0.14, 8.0), spots.at
    x, y, z = p[:, 0], p[:, 1], p[:, 2]
    front = smooth(1.0, 1.7, z)
    out = mix(out, out * (1.04, 0.74, 0.66), 0.55 * smooth(1.0, 0.1, np.hypot((np.abs(x) - 1.3) / 0.8,
                                                                              (y - 36.3) / 0.6)) * front)
    out = mix(out, out * (1.06, 0.72, 0.64), 0.6 * smooth(1.1, 0.2, np.hypot(x / 0.6, (y - 35.85) / 0.6)) * (z > 3.3))
    rng = np.random.default_rng(41)
    for _ in range(26):
        fx, fy = rng.uniform(-1.8, 1.8), rng.uniform(35.9, 36.8)
        out = mix(out, out * (0.74, 0.56, 0.45), 0.7 * smooth(0.075, 0.03, np.hypot(x - fx, y - fy)) * front)

    def line(curve_y, x0, x1, thick):
        ends = smooth(x0 - 0.06, x0 + 0.1, x) * smooth(x1 + 0.06, x1 - 0.1, x)
        return smooth(thick, thick * 0.35, np.abs(y - curve_y)) * ends * front
    # the wide eye, on her right
    ex, ey = x + EYE[0], y - EYE[1]
    round_it = np.hypot(ex / 0.66, ey / 0.47)
    out = mix(out, out * (0.66, 0.50, 0.48), 0.7 * smooth(1.6, 1.0, round_it) * front)
    white = smooth(1.04, 0.94, round_it) * front
    out = mix(out, mix(tone(0.80, 0.80, 0.78), tone(1.0, 0.99, 0.94), smooth(0.25, -0.2, ey)), white)
    iris = np.hypot(ex - 0.04, ey + 0.02)
    out = mix(out, tone(0.12, 0.42, 0.52), white * smooth(0.34, 0.30, iris))
    out = mix(out, INK, white * smooth(0.19, 0.15, iris))
    out = mix(out, tone(1.0, 1.0, 1.0), white * smooth(0.10, 0.06, np.hypot(ex + 0.10, ey - 0.12)))
    out = mix(out, INK, 0.95 * smooth(0.13, 0.05, np.abs(round_it - 1.02) * 0.55) * (ey > -0.05) * front)
    out = mix(out, INK, 0.45 * smooth(0.10, 0.04, np.abs(round_it - 1.03) * 0.55) * (ey <= -0.05) * front)
    # the squeezed one, on her left: a slit with a glint in it, its lids bunched and crow's feet beside it
    lx = x - EYE[0]
    lid = EYE[1] - 0.02 + 0.22 * (1 - (lx / 0.68) ** 2)
    low = EYE[1] - 0.10 + 0.05 * (1 - (lx / 0.68) ** 2)
    out = mix(out, out * (0.74, 0.58, 0.54), 0.7 * smooth(1.5, 0.9, np.hypot(lx / 0.72, (y - EYE[1]) / 0.5)) * front)
    slit = (y < lid) * (y > low) * (np.abs(lx) < 0.6) * front
    out = mix(out, tone(0.10, 0.20, 0.24), slit)
    out = mix(out, tone(1.0, 0.98, 0.9), slit * smooth(0.10, 0.05, np.abs(lx - 0.12)))
    out = mix(out, INK, 0.95 * line(lid, 0.28, 1.68, 0.14))
    out = mix(out, INK, 0.8 * line(low, 0.36, 1.6, 0.09))
    for k, slope in enumerate((0.55, 0.0, -0.55)):
        out = mix(out, out * 0.5, line(EYE[1] - 0.02 + slope * (x - 1.72), 1.74, 2.2, 0.065))
    out = mix(out, out * 0.55, line(EYE[1] - 0.52 - 0.16 * (1 - (lx / 0.7) ** 2) + 0.14, 0.45, 1.55, 0.06))
    # brows: the wide eye's up, the other's down; grey, like her hair
    up = EYE[1] + 0.98 - 0.42 * (ex + 0.1) ** 2
    out = mix(out, GREY * 0.62, line(up, -1.75, -0.28, 0.17))
    down = EYE[1] + 0.47 + 0.26 * (x - 0.3)
    out = mix(out, GREY * 0.62, line(down, 0.28, 1.8, 0.18))
    # the folds of an old sailor's face
    out = mix(out, out * 0.62, 0.8 * smooth(0.11, 0.04, np.abs(np.abs(x) - 0.55 - 0.75 * (36.0 - y)))
              * (y < 35.95) * (y > 35.05) * front)
    for height in (38.62, 38.92):
        out = mix(out, out * 0.74, line(height + 0.05 * np.sin(x * 3), -1.3, 0.9, 0.05))
    # the smile: thin, and up on her left
    mouth = 34.98 + 0.13 * x + 0.17 * np.clip(x, 0, 2) ** 2
    out = mix(out, tone(0.62, 0.24, 0.20),
              0.55 * smooth(0.22, 0.08, np.abs(y - mouth)) * (x > -0.95) * (x < 1.1) * front)
    out = mix(out, INK, line(mouth, -1.02, 1.28, 0.10))
    teeth = (x > 0.2) * (x < 0.9) * smooth(0.0, 0.04, mouth - y) * smooth(0.0, 0.04, y - mouth + 0.19) * front
    out = mix(out, tone(0.97, 0.93, 0.80), teeth * (np.abs(x - 0.55) > 0.04))
    return mix(out, out * 0.5, line(mouth + 0.10 + (x - 1.34), 1.24, 1.5, 0.07))


def paint_cap(spots, table):
    """Of brown leather in four pieces, its edge and its flaps lined with fleece."""
    p = spots.at
    x, y, z = np.abs(p[:, 0]), p[:, 1], p[:, 2]
    out = stuff(spots, table, CAP, 0.35)
    seam = np.minimum(x, np.abs(z + 0.6 + 0.1 * x))
    out = mix(out, out * 0.45, smooth(0.10, 0.04, seam) * (y > 38.6))
    out = mix(out, CREAM[1], 0.6 * smooth(0.06, 0.03,
                                          np.abs(seam - 0.22)) * (np.sin((y + x + z) * 9) > 0) * (y > 38.6))
    fleece = stuff(spots, table, CREAM, 0.6, 1.6)
    brow = (y > 38.35) & (y < 39.05) & (z > 0.3)
    edge = brow | (y < 35.1) | ((x > 1.6) & (z > 0.5) & (y < 38.6))
    out = np.where(edge[:, None], fleece, out)
    button = (y > 40.85) & (np.hypot(x, z + 0.7) < 0.6)
    return np.where(button[:, None], stuff(spots, table, BRASS, 0.1), out)


def paint_hand(spots, table):
    """Brown hands, in mittens without fingers."""
    p = spots.at
    skin = stuff(spots, table, TAN, 0.2)
    mitten = np.array([spots.clay.far(p, only=("glove",)) < spots.clay.far(p, only=("finger",))])[0]
    out = np.where((mitten & (p[:, 1] < 1.75))[:, None], stuff(spots, table, CAP, 0.3), skin)
    out = mix(out, CREAM[1], smooth(0.14, 0.07, np.abs(p[:, 1] - 1.66)) * mitten)
    return mix(out, out * 0.55, smooth(0.10, 0.04, np.abs(p[:, 1] - 0.2)) * mitten)


COATS = {"body": paint_body, "head": paint_head, "cap": paint_cap, "fist": paint_hand, "lfist": paint_hand,
         "hand": paint_hand, "whistle": paint_hand}
CLAY = shape.body()

# --- cloth, brass and feathers --------------------------------------------------------------------


def blue_cloth(h, w):
    """Her coat's skirts and collar: x goes round her, y down."""
    y, x = across(h, w)
    grain = noise(h, w, 12, 24, 61)
    out = mix(SEA[0] * 1.5, SEA[1], np.clip(0.55 + 1.1 * (grain - 0.4), 0, 1))
    out = out * (1 + 0.24 * np.sin(x * 30 + 2.4 * noise(h, w, 3, 5, 62)) * smooth(0.25, 0.7, y))[..., None]
    out = mix(out, tone(0.36, 0.52, 0.56), 0.6 * smooth(0.55, 0.78, noise(h, w, 8, 14, 63)))
    seam = np.minimum(np.abs(x - 0.5), np.minimum(np.abs(x - 0.24), np.abs(x - 0.76)))
    out = mix(out, out * 0.4, smooth(0.008, 0.002, seam))
    for px, py, colours in ((0.14, 0.62, CREAM), (0.66, 0.40, DEEP), (0.88, 0.74, CANVAS)):
        q = np.maximum(np.abs(x - px) / 0.085, np.abs(y - py) / 0.12)
        cloth = colours[1] * (0.86 + 0.28 * grain)[..., None]
        out = mix(out, cloth, smooth(1.02, 0.96, q))
        out = mix(out, CREAM[2] if colours is not CREAM else INK,
                  smooth(0.09, 0.04, np.abs(q - 0.82)) * (np.sin((x + y) * 150) > -0.2))
        out = mix(out, out * 0.45, smooth(0.09, 0.02, np.abs(q - 1.06)))
    frayed = y + 0.05 * (noise(h, w, 3, 40, 64) - 0.5)
    out = mix(out, out * 0.55, smooth(0.93, 0.96, frayed))
    out = mix(out, BRASS[1], smooth(0.012, 0.004, np.abs(y - 0.88)) * (np.sin(x * 190) > -0.6))
    return mix(out, BRASS[1], smooth(0.022, 0.014, np.minimum(x, 1 - x)))


def lining(h, w):
    y, _ = across(h, w)
    return mix(CREAM[1], CREAM[0], y) * (0.82 + 0.28 * noise(h, w, 4, 14, 65))[..., None]


def scarf(h, w):
    """Faded cream, ribbed, with two bands of blue near its end; y along it."""
    y, x = across(h, w)
    out = mix(tone(0.74, 0.65, 0.50), tone(0.99, 0.94, 0.79), np.clip(0.5 + 1.0 * (noise(h, w, 30, 8, 66) - 0.4), 0,
                                                                      1))
    out = out * (0.90 + 0.12 * np.sin(x * math.pi * 14) ** 2)[..., None]
    out = out * (1 - 0.22 * smooth(0.4, 0.0, np.minimum(x, 1 - x) * 5))[..., None]
    for at, wide in ((0.74, 0.022), (0.80, 0.009), (0.90, 0.022)):
        out = mix(out, SEA[1], smooth(wide, wide * 0.6, np.abs(y - at)))
    return mix(out, out * 0.8, smooth(0.6, 0.75, noise(h, w, 12, 6, 67)))


def plume_black(h, w):
    """A crow's feather: y from its root to its tip, the quill down the middle, a blue sheen on one side."""
    y, x = across(h, w)
    side = np.abs(x - 0.5) * 2
    barb = 0.5 + 0.5 * np.sin((y * 26 - side * 5) * math.pi)
    out = mix(tone(0.025, 0.025, 0.045), tone(0.13, 0.14, 0.24), 0.7 * barb + 0.3 * noise(h, w, 8, 8, 68))
    out = mix(out, tone(0.20, 0.34, 0.62), 0.65 * smooth(0.55, 0.1, np.abs(x - 0.28) * 2.2) * smooth(0.1, 0.4, y))
    return mix(out, tone(0.50, 0.52, 0.62), smooth(0.07, 0.02, side) * smooth(1.0, 0.7, y))


def brass(h, w):
    """Her spyglass and bell: y along, x round, with a long gleam and a little tarnish."""
    y, x = across(h, w)
    round_it = 0.5 + 0.5 * np.cos((x - 0.35) * 2 * math.pi)
    out = mix(tone(0.42, 0.22, 0.06), tone(0.86, 0.60, 0.20), round_it)
    out = mix(out, tone(1.0, 0.93, 0.64), smooth(0.80, 1.0, round_it))
    out = mix(out, tone(0.30, 0.38, 0.26), 0.45 * smooth(0.62, 0.76, noise(h, w, 8, 8, 69)))
    return mix(out, out * 0.55, smooth(0.05, 0.0, np.minimum(y, 1 - y)))


def leather(h, w):
    y, x = across(h, w)
    out = mix(CAP[0], CAP[1], 0.45 + 0.8 * noise(h, w, 8, 24, 70) * np.sin(np.clip(y, 0.04, 0.96) * math.pi) ** 0.5)
    stitch = smooth(0.05, 0.03, np.abs(np.minimum(y, 1 - y) - 0.14)) * (np.sin(x * 150) > 0)
    return mix(out, CREAM[1], 0.8 * stitch)


def cuff(h, w):
    y, x = across(h, w)
    out = mix(CREAM[1], CREAM[2], noise(h, w, 8, 12, 71)) * (0.80 + 0.22 * np.sin(np.clip(y, 0, 1) * math.pi))[...,
                                                                                                               None]
    out = mix(out, SEA[1], smooth(0.09, 0.05, np.abs(y - 0.22)))
    return mix(out, INK, 0.6 * smooth(0.035, 0.015, np.abs(y - 0.86)) * (np.sin(x * 70) > 0))


def lens(h, w):
    """Sea-green glass: dark at its rim, with two gleams."""
    y, x = across(h, w)
    q = np.hypot(x - 0.5, y - 0.5) * 2
    out = mix(tone(0.55, 0.92, 0.96), tone(0.05, 0.20, 0.34), smooth(0.1, 0.95, q))
    slash = np.abs((x - 0.5) + (y - 0.5) * 0.8 + 0.18)
    out = mix(out, tone(1.0, 1.0, 0.96), 0.9 * smooth(0.10, 0.05, slash) * smooth(0.86, 0.7, q))
    out = mix(out, tone(1.0, 1.0, 0.96), smooth(0.14, 0.08, np.hypot(x - 0.66, y - 0.66)))
    return mix(out, INK, smooth(0.93, 1.0, q))


def rope(h, w):
    y, x = across(h, w)
    turn = (x * 1.0 + y * 7) % 1
    return mix(tone(0.34, 0.25, 0.16), tone(0.86, 0.73, 0.50), np.sin(turn * math.pi) ** 0.7)


def iron(h, w):
    y, x = across(h, w)
    out = mix(tone(0.045, 0.05, 0.065), tone(0.24, 0.25, 0.29), np.sin(np.clip(y, 0, 1) * math.pi) ** 2)
    return mix(out, tone(0.66, 0.68, 0.74), 0.6 * smooth(0.10, 0.0, np.abs(y - 0.34)))


def glass(h, w):
    """The blue pane of her lantern, with a flame in the middle."""
    y, x = across(h, w)
    out = mix(tone(0.03, 0.10, 0.62), tone(0.14, 0.52, 1.0), np.sin(np.clip(y, 0, 1) * math.pi))
    q = np.hypot((((x * 4) % 1) - 0.5) / 0.30, (y - 0.55) / 0.34)
    out = mix(out, tone(0.86, 0.98, 1.0), smooth(1.0, 0.3, q))
    return mix(out, tone(0.05, 0.05, 0.10), smooth(0.08, 0.05, (x * 4) % 1) + smooth(0.92, 0.95, (x * 4) % 1))


def hair(h, w):
    y, x = across(h, w)
    strand = noise(h, w, 2, 26, 72)
    return mix(tone(0.30, 0.28, 0.30), tone(0.80, 0.78, 0.74), strand) * (0.8 + 0.2 * (1 - y))[..., None]


def crow_black(h, w):
    y, x = across(h, w)
    out = mix(tone(0.02, 0.02, 0.04), tone(0.09, 0.10, 0.18), noise(h, w, 6, 10, 73))
    return mix(out, tone(0.01, 0.01, 0.02), 0.7 * smooth(0.6, 0.9, np.abs(np.sin(x * math.pi * 7))) * y)


PATCHES = Patches(GEAR, {
    "coat": (0, 0, 256, 192), "scarf": (256, 0, 64, 256), "feather": (320, 0, 64, 128), "brass": (384, 0, 64, 128),
    "lens": (448, 0, 64, 64), "lining": (448, 64, 64, 64), "leather": (0, 192, 128, 32), "cuff": (128, 192, 128, 32),
    "glass": (320, 128, 64, 32), "wood": (320, 160, 64, 32), "iron": (384, 128, 64, 64), "gold": (448, 128, 64, 64),
    "rope": (0, 256, 32, 64), "ink": (32, 256, 32, 32), "hair": (64, 256, 64, 64), "crow": (128, 256, 128, 64)})
PAINTS = {"coat": blue_cloth, "scarf": scarf, "feather": plume_black, "brass": brass, "lens": lens, "lining": lining,
          "leather": leather, "cuff": cuff, "glass": glass, "wood": wood, "iron": iron, "gold": gold, "rope": rope,
          "ink": plain(0.05, 0.04, 0.06), "hair": hair, "crow": crow_black}

# --- what she wears and carries -------------------------------------------------------------------


def bound(a, y, lift=0.0):
    """The point of her clothes at a height, `a` degrees round from the front to her left."""
    a = math.radians(a)
    way = np.array([math.sin(a), 0.0, math.cos(a)])
    r = np.linspace(0.2, 6.0, 260)
    d = CLAY.far(np.array([0.0, y, -0.4]) + way * r[:, None], only=("coat", "pants", "skin"))
    out = np.nonzero(d > 0)[0]
    return np.array([0.0, y, -0.4]) + way * (r[out[0]] + lift)


def dress(t):
    skirts(t)
    front(t)
    cuffs(t)
    belts(t)
    neck_cloth(t)
    scarf_ends(t)
    crow_feather(t)
    wisps(t)
    hip_bell(t)
    hand_bell(t)
    lantern(t)
    spyglass(t)
    darts(t)
    the_rope(t)
    bird(t)


# how far round from the front the coat's edge is, and how wide and deep it is there
SKIRT = [(24.6, 24, None), (23.0, 30, (2.85, 2.35)), (21.2, 33, (3.45, 2.9)), (19.4, 36, (3.95, 3.35)),
         (17.6, 40, (4.35, 3.75)), (15.9, 43, (4.65, 4.05))]


def skirt_part(y, a):
    if y > 22.4:
        return FRAME.back_part(y)
    tail = "tailB" if 112 < a < 248 else "tailL" if a <= 112 else "tailR"
    return step_of(y, [(tail + "1~0.5", 22.0), (tail + "1", 20.4), (tail + "2~0.5", 19.0), (tail + "2", 16.6)])


def skirts(t):
    """The short coat flares from its belt, open before and split behind, its hem ragged."""
    n = 27
    for half in ((0, 13), (13, 26)):            # two halves, so that it parts behind
        rows, ways, angles = [], [], []
        for i, (y, edge, wide) in enumerate(SKIRT):
            row, round_it = [], []
            for k in range(half[0], half[1] + 1):
                a = edge + (360 - 2 * edge) * k / (n - 1)
                if k == 13 and i > 2:
                    a += (-1 if half[0] == 0 else 1) * 3.5 * (i - 2)
                if wide is None:
                    p = bound(a, y, 0.18)
                else:
                    b = math.radians(a)
                    fold = 1 + 0.05 * math.sin(k * 2.3) * (i - 1) / 4
                    p = np.array([math.sin(b) * wide[0] * fold, y, -0.45 + math.cos(b) * wide[1] * fold])
                if i == len(SKIRT) - 1:
                    p[1] += (0.0, 0.7, 0.15, 0.95, 0.1, 0.45)[k % 6]
                row.append(p)
                round_it.append(a)
            rows.append(row)
            angles.append(round_it)
            ways.append((24.6 - y) / 8.7)
        t.sheet(rows, "coat", lambda i, k: skirt_part(SKIRT[i][0], angles[i][k]), "lining", ways=ways, thick=0.1,
                s=(half[0] / 26, half[1] / 26), out=[(0, y, -0.45) for y in range(15, 26)])


def stud(t, at, way, r, joint):
    t.group += 1
    t.turned(at, way, [(-0.1, r), (0.12, r * 0.95), (0.26, r * 0.55), (0.3, 0.02)], 7, "gold", joint)


def front(t):
    """Its collar, lapels and two rows of brass buttons."""
    for side in (1, -1):
        rows = []
        for y, a0, a1, lift in ((31.9, 34, 70, 0.45), (30.6, 17, 52, 0.42), (29.2, 10, 34, 0.30),
                                (27.8, 6, 16, 0.18)):
            rows.append([bound(side * a0, y, 0.12), bound(side * (a0 + a1) / 2, y, lift),
                         bound(side * a1, y, lift * 0.7)])
        t.sheet(rows, "coat", "chest", thick=0.1, s=(0.30, 0.40), t=(0.05, 0.35),
                out=[(0, y, -0.5) for y in (27, 30, 33)])
        for y in (27.0, 25.7, 24.5):
            at = bound(side * 23, y, 0.02)
            stud(t, at, unit((at[0] * 0.4, 0, 1)), 0.34, FRAME.back_part(y))
    rows = []
    for y, wide, deep, edge in ((31.3, 1.75, 1.75, 62), (32.6, 1.75, 1.75, 66), (33.6, 2.3, 2.25, 80)):
        rows.append([np.array([math.sin(b) * wide, y - 0.5 * max(0.0, math.cos(b)), -0.8 + math.cos(b) * deep])
                     for b in (math.radians(edge + (360 - 2 * edge) * k / 12) for k in range(13))])
    t.sheet(rows, "coat", "chest", "lining", thick=0.12, s=(0.42, 0.58), t=(0.02, 0.2), out=[(0, 32.5, -0.6)])


def cuffs(t):
    """Wide turned cuffs, with three buttons each."""
    for s, side in (("L", 1), ("R", -1)):
        elbow, wrist = ELBOW * (side, 1, 1), WRIST * (side, 1, 1)
        way = unit(wrist - elbow)
        t.group += 1
        t.turned(wrist - way * 2.55, way, [(-0.25, 0.9), (-0.2, 1.12), (0.9, 1.34), (1.85, 1.62), (1.95, 1.45),
                                           (1.3, 0.95)], 12, "cuff", "fore" + s, around=3.0)
        out = unit(np.cross(way, (0.0, 0.0, 1.0))) * -side
        out = out if out[0] * side > 0 else -out
        for k in (-1, 0, 1):
            turn = unit(out + np.array([0.0, 0.0, 0.62 * k]))
            turn = unit(turn - way * (turn @ way))
            stud(t, wrist - way * 1.35 + turn * 1.34, turn, 0.27, "fore" + s)


def belts(t):
    n = 18
    for y, tall, lift, tilt, joint in ((24.2, 0.55, 0.42, 0.0, "belly"), (22.9, 0.34, 0.72, 10.0, "pelvis")):
        rings = []
        for up, out in ((-1, -0.1), (-0.9, 0.1), (0.9, 0.1), (1, -0.1)):
            ring = []
            for k in range(n):
                a = 360 * k / n
                at = y + math.tan(math.radians(tilt)) * 2.6 * math.sin(math.radians(a - 15))
                ring.append(bound(a, at + up * tall, lift + out))
            rings.append(ring)
        t.group += 1
        t.rings(rings, "leather", joint, around=3.999)
    at = bound(0, 24.2, 0.6)
    t.group += 1
    t.cord([at + p for p in np.array([(-0.75, -0.62, 0), (0.75, -0.62, 0), (0.75, 0.62, 0), (-0.75, 0.62, 0),
                                      (-0.75, -0.62, 0)], float)], [0.2] * 5, 5, "gold", "belly")


def neck_cloth(t):
    """The scarf goes twice round her neck."""
    for y, wide, tilt, start in ((32.55, 1.46, 0.5, 3.1416), (33.4, 1.22, -0.3, 4.0)):
        points = [(math.sin(a) * wide, y - tilt * math.cos(a) * 0.9 + 0.12 * math.sin(3 * a),
                   -0.6 + math.cos(a) * wide)
                  for a in (start + 2 * math.pi * k / 10 for k in range(11))]
        t.group += 1
        t.cord(points, [0.62] * 11, 6, "scarf", "chest", flat=0.8, smooth=17, t=(0.05, 0.6), around=2.0)
    t.group += 1
    t.turned((0.55, 32.9, -1.9), unit((0.3, -0.15, -1)), [(-0.8, 0.4), (-0.3, 0.9), (0.4, 0.95), (0.9, 0.5),
                                                          (1.0, 0.02)],
             8, "scarf", "chest", t=(0.2, 0.4))


def band(t, line, wides, leans, parts, t_of=(0.0, 1.0), count=22):
    """A length of the scarf along a line: it has a fold down it, and turns from lying flat to standing as it goes."""
    points = np.array(curve(line, [1.0] * len(line), count)[0])
    way, rows = np.gradient(points, axis=0), []
    for i, (p, w) in enumerate(zip(points, way)):
        u = i / (count - 1)
        lean = math.radians(np.interp(u, (0, 0.5, 1), leans))
        side = np.array([math.cos(lean), math.sin(lean), 0.0])
        side = unit(side - unit(w) * (unit(w) @ side))
        fold = unit(np.cross(w, side))
        wide = np.interp(u, (0, 0.5, 1), wides)
        ripple = math.sin(u * 13.0)
        rows.append([p + side * wide * f + fold * wide * g for f, g in
                     ((-0.5, 0.0), (-0.22, 0.17 + 0.07 * ripple), (0.16, -0.08), (0.5, 0.06 - 0.07 * ripple))])
    t.sheet(rows, "scarf", lambda i, k: parts(i / (count - 1)), t=t_of, thick=0.09, out=None)
    return rows


def chain_part(name, count, root, u):
    """Which part a length of the scarf hangs on, u of the way along its joints."""
    at = u * count
    k = min(int(at), count - 1)
    f = at - k
    if f < 0.14:
        return f"{name}{k + 1}~0.5" if k else root
    if f < 0.34:
        return f"{name}{k + 1}~0.5" if not k else f"{name}{k + 1}"
    return f"{name}{k + 1}"


def scarf_ends(t):
    long = band(t, SCARF, (1.9, 3.3, 3.6), (8, 48, 72), lambda u: chain_part("scarf", 6, "chest", u), count=28)
    short = band(t, SHORT, (1.7, 2.3, 2.5), (0, 10, 20), lambda u: chain_part("short", 2, "chest", u), (0.55, 1.0),
                 10)
    for rows, before, joint in ((long, long[-2], "scarf6"), (short, short[-2], "short2")):
        for k in range(7):
            f = k / 6 * 3
            i = min(int(f), 2)
            at = rows[-1][i] * (1 - (f - i)) + rows[-1][i + 1] * (f - i)
            was = before[i] * (1 - (f - i)) + before[i + 1] * (f - i)
            t.group += 1
            t.cord([at, at + unit(at - was) * (1.3 + 0.3 * (k % 2))], [0.13, 0.06], 4, "scarf", joint, t=(0.0, 0.2))


def feather_part(h):
    return "feather1" if h < 0.45 else "feather2~0.5" if h < 0.66 else "feather2"


def crow_feather(t):
    """One long black feather, stuck in the band of her cap."""
    outline = ((0.0, 0.10), (0.12, 0.30), (0.24, 0.68), (0.38, 0.93), (0.52, 1.0), (0.66, 0.95), (0.79, 0.78),
               (0.91, 0.50), (1.0, 0.05))
    root, tip = FEATHER[0], FEATHER[2]
    way = unit(tip - root + (0.0, 2.6, 0.9))
    face = unit((0.72, -0.05, 0.69))
    long = float(np.linalg.norm(tip - root)) * 1.12
    t.group += 1
    feather(t, root, way, face, long, 2.7, "feather", lambda i, k: feather_part(outline[i][0]), back="feather",
            arc=-34.0, camber=0.08, outline=outline)
    stud(t, root + (0.25, -0.2, 0.15), unit((1.0, 0.1, 0.5)), 0.55, "head")


def wisps(t):
    """Grey hair that the wind has got out from under her cap."""
    for points in ([(1.9, 37.9, 1.55), (2.6, 36.6, 1.7), (2.75, 34.9, 1.35), (3.25, 34.0, 0.8)],
                   [(-1.9, 37.9, 1.55), (-2.55, 36.4, 1.75), (-2.6, 34.6, 1.55), (-2.95, 33.5, 1.7)],
                   [(-2.1, 36.2, -1.0), (-2.7, 34.6, -2.1), (-3.5, 34.1, -3.0), (-3.9, 33.0, -4.0)],
                   [(1.3, 35.9, -2.5), (2.1, 34.5, -3.4), (3.1, 34.2, -4.6), (4.2, 33.4, -5.2)],
                   [(-0.6, 36.0, -2.8), (-1.3, 34.4, -3.6), (-1.6, 33.0, -4.6), (-2.5, 32.0, -5.0)]):
        t.group += 1
        t.cord(points, [0.34, 0.30, 0.2, 0.03], 5, "hair", "head", flat=0.6, smooth=8, tip=True)


def bell_shape(t, top, size, joint, clapper):
    """A ship's bell, its crown at `top`, and its clapper."""
    down = (0.0, -1.0, 0.0)
    t.group += 1
    t.turned(top, down, [(h * size, r * size) for h, r in (
        (0.0, 0.05), (0.06, 0.55), (0.35, 0.82), (1.25, 0.96), (1.75, 1.22), (2.05, 1.50), (2.25, 1.48), (2.2, 1.18),
        (1.5, 0.85), (0.6, 0.55), (0.5, 0.05))], 12, "brass", joint, around=1.0)
    for h in (0.5, 1.7):
        r = 0.90 if h < 1 else 1.22
        t.group += 1
        t.turned(top - np.array([0, h * size, 0]), down, [(-0.08 * size, r * size), (0.0, (r + 0.12) * size),
                                                          (0.08 * size, r * size)], 12, "gold", joint)
    t.group += 1
    t.cord([top - (0, 0.9 * size, 0), top - (0, 2.35 * size, 0)], [0.14 * size, 0.14 * size], 4, "iron", clapper)
    t.group += 1
    t.turned(top - (0, 2.15 * size, 0), down, [(0.0, 0.05), (0.15 * size, 0.38 * size), (0.45 * size, 0.40 * size),
                                               (0.65 * size, 0.05)], 7, "iron", clapper)


def hip_bell(t):
    t.group += 1
    t.cord([BELL + (-0.9, 0.7, -0.4), BELL + (-0.15, 0.75, 0.0), BELL + (0.0, -0.05, 0.0)], [0.16] * 3, 5, "leather",
           "bell")
    bell_shape(t, BELL, 0.92, "bell", "clapper")


def hand_bell(t):
    """The same bell as she holds it: her fist round its handle."""
    t.group += 1
    t.turned(GRIP_L + (0, -1.25, 0), (0, 1, 0), [(0.0, 0.5), (0.3, 0.42), (2.0, 0.46), (2.5, 0.66), (2.9, 0.5),
                                                 (3.0, 0.02)], 8, "wood", "hbell")
    bell_shape(t, GRIP_L + (0, -1.15, 0), 1.3, "hbell", "hclap")


def lantern(t):
    """The ship's blue lantern, which is not hers."""
    x, top, z = LANTERN
    down = (0.0, -1.0, 0.0)
    t.group += 1
    t.cord([(x - 1.2, top + 0.9, z + 0.4), (x - 0.3, top + 0.45, z + 0.1), (x, top - 0.25, z)], [0.14] * 3, 5, "iron",
           "lantern")
    for high, profile, patch, around in (
            (0.25, [(0.0, 0.02), (0.05, 0.36), (0.3, 0.48), (0.7, 1.12), (0.88, 1.18), (0.92, 0.92)], "iron", 2.0),
            (1.12, [(0.0, 0.78), (0.26, 0.93), (1.46, 0.93), (1.72, 0.78)], "glass", 1.0),
            (2.8, [(0.0, 0.9), (0.05, 1.2), (0.4, 1.2), (0.48, 0.98), (0.52, 0.02)], "iron", 2.0)):
        t.group += 1
        t.turned((x, top - high, z), down, profile, 8, patch, "lantern", around=around)
    for k in range(4):
        a = math.pi / 4 + math.pi / 2 * k
        q = np.array([math.sin(a) * 1.01, 0, math.cos(a) * 1.01])
        t.group += 1
        t.cord([np.array((x, top - 1.0, z)) + q, np.array((x, top - 2.9, z)) + q], [0.11, 0.11], 4, "iron", "lantern")


def tube(t, a, b, r, patch, joint, around=1.0):
    t.group += 1
    t.turned(along_tube(a), TUBE, [(0.0, r * 0.55), (0.02, r), (b - a - 0.02, r), (b - a, r * 0.55)], 11, patch,
             joint,
             around=around)


def collar(t, s, r, thick, joint, wide=0.5):
    t.group += 1
    t.turned(along_tube(s), TUBE, [(-wide / 2, r), (-wide / 2 + 0.06, r + thick), (wide / 2 - 0.06, r + thick),
                                   (wide / 2, r)], 11, "gold", joint)


def spyglass(t):
    """Three drawn tubes of brass; the widest has the great lens, the narrowest the cup for her eye."""
    tube(t, -2.0, LENS - 0.2, 0.90, "brass", "glass")
    tube(t, -1.9, 2.4, 0.95, "leather", "glass", 3.0)
    collar(t, -1.85, 0.9, 0.18, "glass")
    collar(t, 2.5, 0.9, 0.2, "glass")
    t.group += 1
    t.turned(along_tube(LENS - 1.0), TUBE, [(0.0, 0.9), (0.15, 1.16), (0.95, 1.30), (1.15, 1.22), (1.15, 1.02),
                                            (0.85, 0.98)], 12, "brass", "glass", around=1.0)
    t.group += 1
    t.disc(along_tube(LENS), TUBE, 1.04, 12, "lens", "glass")
    tube(t, -5.9, -1.4, 0.72, "brass", "glass2")
    collar(t, -5.75, 0.72, 0.16, "glass2")
    tube(t, -9.1, -5.3, 0.56, "brass", "glass3")
    t.group += 1
    t.turned(along_tube(EYEPIECE), TUBE, [(0.0, 0.62), (0.02, 0.84), (0.3, 0.86), (0.55, 0.62)], 10, "leather",
             "glass3")
    t.group += 1
    t.disc(along_tube(EYEPIECE + 0.04), -TUBE, 0.6, 10, "ink", "glass3")


def darts(t):
    """Three black feathers, fanned between the fingers of her left hand."""
    r = hand_at_rest(ELBOW, WRIST, 1)
    for k, lean in enumerate((-32.0, 0.0, 32.0)):
        a = math.radians(lean)
        way = r @ np.array([math.sin(a), math.cos(a), -0.12])
        root = held((0.3 * (k - 1), 2.0, -0.7), 1)
        t.group += 1
        feather(t, root, way, r[:, 2], 6.2, 1.5, "feather", f"dart{k + 1}", back="feather", arc=(k - 1) * 14.0)


def the_rope(t):
    x, y, z = ROPE
    step = ROPE_TOP / 14
    for k in range(14):
        t.group += 1
        t.cord([(x, 1.0 + step * k, z), (x, 1.0 + step * (k + 1), z)], [0.34, 0.34], 5, "rope", "rope")
    t.group += 1
    t.turned((x, 1.2, z), (0, 1, 0), [(-0.3, 0.05), (-0.1, 0.62), (0.5, 0.62), (0.7, 0.36)], 6, "rope", "rope")


def bird(t):
    """A crow that passes over her, wings and all."""
    t.group += 1
    t.cord([BIRD + p for p in np.array([(0, 0.2, 3.6), (0, 0.45, 2.5), (0, 0, 1.0), (0, 0, -1.6), (0, -0.1, -3.0)])],
           [0.08, 0.75, 1.15, 0.8, 0.2], 7, "crow", "bird")
    tail = [[BIRD + (x * w, -0.1, z) for x in (-1, -0.33, 0.33, 1)] for w,
            z in ((0.35, -2.6), (1.0, -4.0), (1.5, -5.6))]
    t.sheet(tail, "crow", "bird", thick=0.1, out=[BIRD + (0, -3, -3)])
    for s, side in (("L", 1), ("R", -1)):
        rows = []
        for u, front_z, back_z, tall in ((0.0, 1.3, -1.6, 0.0), (0.3, 1.9, -1.7, 0.5), (0.6, 1.4, -2.3, 0.45),
                                         (0.82, 0.6, -2.9, 0.2), (1.0, -1.4, -2.8, 0.0)):
            ragged = 0.9 if u in (0.6,) else 0.0
            rows.append([BIRD + (side * (0.7 + 9.0 * u), tall, front_z),
                         BIRD + (side * (0.7 + 9.0 * u), tall + 0.2, (front_z + back_z) / 2),
                         BIRD + (side * (0.7 + 9.0 * u), tall, back_z - ragged)])
        t.sheet(rows, "crow", "wing" + s, thick=0.1, out=[BIRD + (side * 4, -4, 0)])


# --- the lights she carries -----------------------------------------------------------------------

def shine(rig, name, joint, places, light):
    """Soft lights that hang on a joint: places [(where, how large, its colour, which light)]."""
    part = Part(name)
    for at, big, colour, kind in places:
        for u, v in (((1, 0, 0), (0, 1, 0)), ((0, 0, 1), (0, 1, 0)), ((1, 0, 0), (0, 0, 1))):
            u, v = np.array(u, float) * big, np.array(v, float) * big
            q = [((*rig.corner(joint, np.asarray(at) + u * a + v * b, (0, 1, 0)),
                   light_at(kind, 0.5 + 0.5 * a, 0.5 + 0.5 * b)))
                 for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
            for f in ((0, 1, 2), (0, 2, 3)):
                part.face(light[colour], *(q[k] for k in f))
    return part


def pictures(skin_flat):
    sheet = Sheet(skin_flat, {n: shape.PIECES[n][0]() for n in shape.PIECES}, SKIN)
    table = noise(256, 256, 8, 8, 93)
    coats = {n: COATS[n](spots, table) for n, spots in sheet.spots.items()}
    return {"an_skin": sheet.picture(coats), "an_gear": opaque(np.clip(PATCHES.lay(PAINTS), 0, 1), mipmaps=True),
            "an_blue": coloured(0.18, 0.55, 1.0)}


def coloured(*rgb):
    """The lights' picture in a colour: in a body the corners carry none."""
    from pearl_textures import Picture
    grey = lights().rgba[..., :1].astype(float) / 255
    hot = np.clip(grey - 0.72, 0, 1) / 0.28
    out = np.clip(grey * np.array(rgb) + hot * 0.7, 0, 1)
    alpha = np.full((*grey.shape[:2], 1), 255.0)
    return Picture(np.concatenate([out * 255, alpha], axis=2).astype(np.uint8), "rgb565")


def build(skin_flat):
    """The rig with all her corners on it, at rest: its root is rig.root."""
    rig = Rig(joints())
    under = Part("skin")
    wear(rig, skin_flat, shape, hangs, placed, Paint("an_skin", lit=1.0), under, SIDES)
    things = Things(PATCHES)
    dress(things)
    lay(rig, things, under, Paint("an_gear", lit=1.0))
    light = {"blue": Paint("an_blue", blend="light")}
    rig.root.add(under)                 # what she is seen through comes last
    rig.root.add(shine(rig, "lamplight", "lantern", [(LANTERN + (0, -2.0, 0), 2.7, "blue", "glow")], light))
    rig.root.add(Part("aim", np.array(AIM)))
    small(rig.root)
    return rig
