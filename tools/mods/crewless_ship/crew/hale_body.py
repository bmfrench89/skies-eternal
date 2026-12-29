"""Doc Hale: his mask, gloves and clothes painted; his crushed hat, violet glasses, long coat and cape, syringe, bag,
lantern and scalpels, on his bones. What he needs only for a while (the watch in his hand, the scalpels, the bag's
dark inside) is part of him too, and hale_moves.py sizes it away when it is not there.
"""

import math

import numpy as np

import hale_shape as shape
from hale_shape import BEAK, ELBOW, EYE, FRAME, HANDLE, SHOULDER, WRIST
from people import HALF, small      # noqa: I001  (it finds the folder of the next)
from bones import Rig, hand_at_rest, turned, unit
from gear import Patches, Things, curve, lay, step_of, wear
from paint import Sheet, mix, noise, opaque, smooth, tone
from pearl_file import Paint, Part
from pearl_textures import light_at, lights
from trims import across, gold, plain

SKIN, GEAR = 512, 512
AIM = (0.0, 27.0, 2.0)
HAND = 1.08                     # his gloves, against their clay
HAT = np.array([0.0, 40.55, -0.55])
HAT_LIES = turned(-9.0, 0.0, -7.0)         # how it sits: back a little, and to one side
LANTERN = np.array([-4.3, 22.6, -0.9])
BAG = np.array([4.9, 21.9, -0.2])          # the top of the bag's handle, where it hangs at his hip
BAG_TOP, BAG_DEEP = 1.2, 4.2               # how far under its handle the bag's mouth and its floor are
FOB = (np.array([0.25, 27.0, 1.9]), np.array([1.05, 25.3, 2.35]), np.array([2.0, 26.2, 1.8]))


def held(p, side):
    """A point of one of his hands' own space, where it is at rest."""
    return FRAME.held(p, side, HAND)


# the middle of what each fist holds; the syringe goes through the right one along `TUBE`, to the thumb's side
GRIP = held(HANDLE, -1)
TUBE = -hand_at_rest(ELBOW, WRIST, -1)[:, 0]
GRIP_L = held(HANDLE, 1)
BARREL = (-2.0, 3.4)            # the glass, along the tube from his fist
TIP = 7.4                       # the point of the needle
PINCH = held((0.55, 3.6, -0.45), 1)          # between the two fingers, and where the watch's chain is held
CHAIN = 2.3                     # each of the two halves of the chain
WATCH_AT = PINCH + (0.0, -2 * CHAIN - 1.1, 0.0)      # the middle of the watch, as it hangs


def along_tube(s):
    return GRIP + TUBE * s


# the two tails of his coat at the sides and the one behind: where each begins, and its outer half
TAILS = {"tailL": ((2.6, 23.0, 0.4), (3.5, 16.0, 0.6)), "tailR": ((-2.6, 23.0, 0.4), (-3.5, 16.0, 0.6)),
         "tailB": ((0.0, 23.0, -2.0), (0.0, 16.0, -3.2))}
CAPE = {"capeL": (2.6, 33.0, 0.4), "capeR": (-2.6, 33.0, 0.4), "capeB": (0.0, 33.2, -2.0)}


def joints():
    out = FRAME.joints()
    for name, (root, half) in TAILS.items():
        out[name + "1"] = ("pelvis", root, HALF)
        out[name + "2"] = (name + "1", half, HALF)
    for name, root in CAPE.items():
        out[name] = ("chest", root, HALF)
    out["flap"] = ("chest", (2.6, 28.0, 1.25), HALF)
    out["hat"] = ("head", tuple(HAT), ())
    out["syr"] = ("handR", tuple(GRIP), ())
    out["plunger"] = ("syr", tuple(along_tube(BARREL[0])), ())
    for name in ("openL", "gripL", "twoL"):
        out[name] = ("handL", tuple(WRIST), ())
    for k in range(3):
        out[f"dart{k + 1}"] = ("handL", tuple(held((0.3 * (k - 1), 2.0, -0.7), 1)), ())
    out["watch"] = ("base", tuple(PINCH), ())
    out["chain"] = ("watch", tuple(PINCH + (0.0, -CHAIN, 0.0)), ())
    out["fob"] = ("chain", tuple(PINCH + (0.0, -2 * CHAIN, 0.0)), ())
    out["fobchain"] = ("waist", tuple(FOB[1]), HALF)
    out["bag"] = ("pelvis", tuple(BAG), ())
    for s, side in (("L", 1), ("R", -1)):
        out["lid" + s] = ("bag", tuple(BAG + (0.95 * side, -BAG_TOP, 0.0)), ())
    out["lantern"] = ("pelvis", tuple(LANTERN), ())
    return out


# --- his skin: the mask, the gloves and what is drawn tight ---------------------------------------

HANDS = {"fist": "handR", "lfist": "gripL", "hand": "openL", "two": "twoL"}
SIDES = {"fist": (-1,), "lfist": (1,), "hand": (1,), "two": (1,)}
STUFFS = ("coat", "glove", "pants", "sock", "shoe", "hood")


def hangs(name, side, p):
    """The parts the corners of a piece hang on."""
    s = "L" if side > 0 else "R"
    if name in HANDS:
        return [HANDS[name] if q[1] > -0.3 else f"hand{s}~0.5" if q[1] > -1.3 else "fore" + s for q in p]
    if name != "body":
        return ["head"] * len(p)
    out = []
    for q, what in zip(p, nearest(p)):
        if what in ("coat", "glove") and q[0] > 2.8 and q[1] < 33.0:
            out.append(FRAME.arm_part(s, q))
        elif what in ("pants", "sock", "shoe") and q[1] < 23.0:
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


PLUM = tone(0.075, 0.025, 0.095), tone(0.245, 0.095, 0.285), tone(0.52, 0.29, 0.55)
BONE = tone(0.33, 0.24, 0.20), tone(0.76, 0.67, 0.52), tone(0.98, 0.93, 0.78)
CREAM = tone(0.38, 0.31, 0.26), tone(0.79, 0.72, 0.56), tone(0.96, 0.92, 0.78)
GLOVE = tone(0.42, 0.39, 0.46), tone(0.88, 0.87, 0.84), tone(1.0, 1.0, 0.97)
GREY = tone(0.075, 0.070, 0.090), tone(0.235, 0.230, 0.275), tone(0.46, 0.45, 0.52)
BLACK = tone(0.025, 0.020, 0.030), tone(0.095, 0.080, 0.105), tone(0.36, 0.33, 0.42)
HIDE = tone(0.09, 0.050, 0.045), tone(0.27, 0.16, 0.12), tone(0.54, 0.36, 0.24)
SILVER = tone(0.22, 0.24, 0.32), tone(0.66, 0.70, 0.80), tone(1.0, 1.0, 1.0)
INK = tone(0.070, 0.040, 0.065)


def stuff(spots, table, colours, grain=0.2, size=9.0, up=0.22):
    dark, middle, light = colours
    lit = np.clip(0.08 + 0.80 * spots.open ** 1.25 + up * spots.way[:, 1] + grain * (spots.cloth(table, size) - 0.5),
                  0, 1)
    out = mix(mix(dark, middle, smooth(0.05, 0.6, lit)), light, 0.85 * smooth(0.58, 1.0, lit))
    return out * (0.62 + 0.38 * smooth(0.1, 0.8, spots.near))[:, None]


def waistcoat(out, spots, table, where):
    """Cream, stained by years of the trade, with silver buttons, two pockets and two points at the bottom."""
    p = spots.at
    x, y, z = np.abs(p[:, 0]), p[:, 1], p[:, 2]
    low = 24.3 - 1.0 * np.clip(1 - np.abs(x - 0.75) / 0.75, 0, 1)
    wide = np.interp(y, (23.0, 26.0, 29.0, 32.0), (1.55, 1.45, 1.75, 1.25))
    on = where & (z > 0.3) & (x < wide) & (y > low) & (y < 33.0)
    cloth = stuff(spots, table, CREAM, 0.25)
    cloth = mix(cloth, cloth * (0.93, 0.95, 0.80), 0.55 * smooth(0.55, 0.72, spots.cloth(table, 5.0, 4)))
    for at, big, colour in (((0.9, 26.0), 0.75, (0.66, 0.47, 0.30)), ((-0.55, 24.7), 0.55, (0.72, 0.55, 0.38)),
                            ((-1.0, 28.6), 0.45, (0.66, 0.50, 0.55))):
        d = np.hypot(p[:, 0] - at[0], y - at[1]) + 0.3 * (spots.cloth(table, 1.6, 7) - 0.5)
        cloth = mix(cloth, cloth * colour, 0.7 * smooth(big, big * 0.7, d)
                    + 0.5 * smooth(0.10, 0.04, np.abs(d - big)))
    cloth = mix(cloth, cloth * 0.45, smooth(0.07, 0.025, np.abs(p[:, 0])) * (y < 30.6))
    for h in (25.0, 26.4, 27.8, 29.2):
        d = np.hypot(p[:, 0] - 0.30, y - h)
        cloth = mix(cloth, INK, smooth(0.36, 0.28, d))
        cloth = mix(cloth, SILVER[1], smooth(0.27, 0.20, d))
        cloth = mix(cloth, SILVER[2], smooth(0.12, 0.05, np.hypot(p[:, 0] - 0.37, y - h - 0.07)))
    pocket = smooth(0.09, 0.04, np.abs(y - 25.75 - 0.12 * (x - 0.9))) * (x > 0.6) * (x < 1.45)
    cloth = mix(cloth, cloth * 0.4, pocket)
    out = np.where(on[:, None], cloth, out)
    edge = where & (z > 0.3) & (np.abs(x - wide) < 0.14) & (y > low) & (y < 33.0)
    return np.where(edge[:, None], out * 0.45, out)


def paint_body(spots, table):
    p = spots.at
    near = np.array(nearest(p))
    x, y, z = np.abs(p[:, 0]), p[:, 1], p[:, 2]
    coat = stuff(spots, table, PLUM, 0.3, 8.0)
    coat = mix(coat, coat * 0.45, smooth(0.09, 0.03, x) * (z < 0))
    coat = mix(coat, coat * 0.45, smooth(0.09, 0.03, np.abs(x - 1.9)) * (z < 0) * (y < 31))
    pants = stuff(spots, table, GREY, 0.2)
    a = np.arctan2(x - 2.0, z - 0.2)
    pants = mix(pants, pants * 1.45, 0.55 * smooth(0.07, 0.02, np.abs((a * 3.2) % 1 - 0.5) * 0.3) * (y < 21))
    coats = {"coat": coat, "glove": stuff(spots, table, GLOVE, 0.12), "pants": pants,
             "sock": stuff(spots, table, BLACK, 0.2), "shoe": stuff(spots, table, BLACK, 0.2, up=0.4),
             "hood": stuff(spots, table, HIDE, 0.3)}
    out = np.zeros((len(p), 3))
    for name, c in coats.items():
        out = np.where((near == name)[:, None], c, out)
    out = waistcoat(out, spots, table, near == "coat")
    # the sole and welt of a shoe
    shoe = near == "shoe"
    out = mix(out, HIDE[1], 0.85 * shoe * smooth(0.12, 0.05, np.abs(y - 0.72)))
    return mix(out, tone(0.035, 0.022, 0.025), smooth(0.56, 0.46, y) * shoe)


def stitched(out, spots, d, long, where, thick=0.055):
    """A seam `d` away, `long` along it: a dark line with pale little stitches across it."""
    out = mix(out, out * 0.45, smooth(thick * 1.8, thick * 0.6, np.abs(d)) * where)
    tick = smooth(0.14, 0.08, np.abs((long / 0.62) % 1 - 0.5) * 0.62) * smooth(0.28, 0.20, np.abs(d))
    return mix(out, tone(0.22, 0.13, 0.11), 0.95 * tick * where)


def paint_head(spots, table):
    """Pale leather, cracked and yellowed, sewn from pieces; the seams of the beak make it smile."""
    p = spots.at
    x, y, z = np.abs(p[:, 0]), p[:, 1], p[:, 2]
    out = stuff(spots, table, BONE, 0.16, 7.0)
    out = mix(out, out * (0.93, 0.84, 0.66), 0.6 * smooth(0.5, 0.75, spots.cloth(table, 6.0, 2)))
    out = mix(out, out * 0.78, 0.45 * smooth(0.62, 0.72, spots.cloth(table, 1.8, 6)))
    # the seam over the crown and down the back of the beak
    out = stitched(out, spots, x, y + z, (z > -3.5) & ~((z > 1.2) & (z < 2.4) & (y > 38.0)))
    # the face panel's edge, round behind the glasses and under the jaw
    edge = z - 0.45 + 0.09 * (y - 37.5) ** 2 * 0.5
    out = stitched(out, spots, edge, y * 1.1 + x, (y < 40.3) & (y > 35.0))
    # the two halves of the beak: a seam along each side which runs up into a smile
    bz = np.array([q[2] for q in BEAK])
    by = np.array([q[1] for q in BEAK])
    mouth = np.interp(z, (0.4, 1.3, 2.4, 3.9, 6.2, 8.0, 9.0), (37.35, 36.35, 36.0, 36.05, 35.6, 34.45, 33.0))
    under = (z > 0.9) & (y < 39)
    out = stitched(out, spots, y - mouth, z * 1.15, under, 0.075)
    out = np.where((under & (y < mouth - 0.08))[:, None], out * (0.80, 0.70, 0.62), out)
    out = stitched(out, spots, np.hypot(x - 0.0, z - 3.4) - 1.6, y * 1.6, (z > 3.4) & (y > np.interp(z, bz, by)))
    # two breathing slits near the root of the beak
    q = np.hypot((x - 0.62) / 0.22, (z - 3.3 - 0.6 * (x - 0.6)) / 0.62)
    out = mix(out, out * 0.55, smooth(1.7, 1.1, q) * (y > 37.4))
    out = mix(out, INK, smooth(1.0, 0.75, q) * (y > 37.4))
    # its tip is worn dark, and the sockets of the glasses
    out = mix(out, out * (0.45, 0.34, 0.33), 0.85 * smooth(6.8, 8.9, z))
    ring = np.sqrt((x - EYE[0]) ** 2 + (y - EYE[1]) ** 2 + (z - EYE[2] - 0.2) ** 2)
    out = mix(out, out * (0.50, 0.40, 0.44), 0.8 * smooth(1.6, 1.0, ring))
    brow = y - 39.55 + 0.22 * (x - 0.9) ** 2
    out = mix(out, out * 0.55, smooth(0.14, 0.05, np.abs(brow - 0.22)) * (z > 1.0) * (x < 2.0))
    rng = np.random.default_rng(14)
    for _ in range(22):         # pinpricks of old stains
        at = np.array((rng.uniform(0, 1.9), rng.uniform(35.6, 40.4)))
        out = mix(out, out * (0.70, 0.55, 0.45), 0.7 * smooth(0.11, 0.04, np.hypot(x - at[0], y - at[1])) * (z > 0))
    return out


def paint_hand(spots, table):
    """Long white gloves, with three lines of stitching on their backs."""
    p = spots.at
    out = stuff(spots, table, GLOVE, 0.14)
    back = (p[:, 2] > 0.25) & (p[:, 1] > 0.3) & (p[:, 1] < 1.9)
    for x in (-0.45, 0.02, 0.48):
        out = mix(out, out * 0.55, smooth(0.08, 0.03, np.abs(p[:, 0] - x)) * back)
    return mix(out, out * 0.6, smooth(0.10, 0.04, np.abs(p[:, 1] - 0.05)))


COATS = {"body": paint_body, "head": paint_head, "fist": paint_hand, "lfist": paint_hand, "hand": paint_hand,
         "two": paint_hand}
CLAY = shape.body()

# --- plum cloth, leather, brass, silver and glass -------------------------------------------------


def plum_cloth(h, w):
    """His long coat: x goes round him, y down; faded at its folds and damp at its hem."""
    y, x = across(h, w)
    grain = noise(h, w, 12, 24, 131)
    out = mix(PLUM[0] * 1.6, PLUM[1], np.clip(0.55 + 1.1 * (grain - 0.4), 0, 1))
    out = out * (1 + 0.28 * np.sin(x * 36 + 2.4 * noise(h, w, 3, 5, 132)) * smooth(0.15, 0.65, y))[..., None]
    out = mix(out, PLUM[2] * 0.9, 0.45 * smooth(0.60, 0.82, noise(h, w, 10, 18, 133)))
    seam = np.minimum(np.abs(x - 0.5), np.minimum(np.abs(x - 0.25), np.abs(x - 0.75)))
    out = mix(out, out * 0.4, smooth(0.008, 0.002, seam))
    damp = y + 0.09 * (noise(h, w, 5, 14, 134) - 0.5)
    out = mix(out, out * (0.50, 0.50, 0.58), smooth(0.84, 0.97, damp))
    stitch = smooth(0.006, 0.002, np.abs(y - 0.935)) * (np.sin(x * 260) > -0.3)
    out = mix(out, SILVER[0] * 1.4, 0.7 * stitch)
    return mix(out, SILVER[1], 0.9 * smooth(0.020, 0.012, np.minimum(x, 1 - x)))


def cape_cloth(h, w):
    y, x = across(h, w)
    grain = noise(h, w, 10, 24, 135)
    out = mix(PLUM[0] * 1.8, PLUM[1] * 1.12, np.clip(0.55 + 1.1 * (grain - 0.4), 0, 1))
    out = out * (1 + 0.20 * np.sin(x * 44) * smooth(0.3, 0.9, y))[..., None]
    out = mix(out, PLUM[2], 0.5 * smooth(0.30, 0.0, y))
    out = mix(out, SILVER[1], smooth(0.030, 0.018, np.abs(y - 0.88)))
    out = mix(out, PLUM[0], smooth(0.93, 0.95, y))
    return mix(out, SILVER[1], smooth(0.022, 0.014, np.minimum(x, 1 - x)))


def lining(h, w):
    y, x = across(h, w)
    out = mix(tone(0.55, 0.14, 0.36), tone(0.23, 0.05, 0.20), y) * (0.86 + 0.26 * noise(h, w, 4, 14, 136))[..., None]
    return mix(out, out * 0.6, smooth(0.8, 0.96, y))


def inside(h, w):
    """The inside of his coat: a row of the trade's tools, each in its loop."""
    y, x = across(h, w)
    out = lining(h, w)
    for row, at in enumerate((0.14, 0.55)):
        for k in range(3):
            px = 0.22 + 0.27 * k + 0.05 * row
            u, v = (x - px) * 3.4, (y - at) / 0.36
            handle = (np.abs(u) < 0.17) & (v > 0.35) & (v < 1.0)
            blade = (v > 0.0) & (v <= 0.38) & (u > -0.20 * np.sin(v / 0.38 * 2.2)) & (u < 0.13)
            out = np.where((np.abs(u) < 0.28)[..., None] & ((v > -0.08) & (v < 1.1))[..., None], out * 0.6, out)
            out = np.where(handle[..., None], tone(1.0, 0.82, 0.40), out)
            out = np.where(blade[..., None], SILVER[2], out)
        loop = smooth(0.030, 0.015, np.abs(y - at - 0.25)) * (x > 0.06) * (x < 0.96)
        out = mix(out, HIDE[1], loop)
    return out


def black_leather(h, w):
    y, x = across(h, w)
    out = mix(BLACK[0], BLACK[1] * 1.4, 0.45 + 0.8 * noise(h, w, 8, 24, 137) * np.sin(np.clip(y, 0.04, 0.96) *
                                                                                      math.pi) ** 0.5)
    out = mix(out, BLACK[2], 0.7 * smooth(0.10, 0.0, np.abs(y - 0.30)))
    stitch = smooth(0.05, 0.03, np.abs(np.minimum(y, 1 - y) - 0.14)) * (np.sin(x * 120) > 0)
    return mix(out, tone(0.70, 0.60, 0.44), 0.7 * stitch)


def bag_side(h, w):
    """Cracked black leather, rubbed brown at its edges, with stitching all round."""
    y, x = across(h, w)
    grain = noise(h, w, 12, 12, 138)
    out = mix(BLACK[0] * 1.3, BLACK[1] * 1.5, np.clip(0.5 + 1.2 * (grain - 0.45), 0, 1))
    rim = np.minimum(y, 1 - y)
    out = mix(out, HIDE[1] * 0.9, 0.7 * smooth(0.16, 0.0, rim + 0.12 * (noise(h, w, 8, 16, 139) - 0.5)))
    out = mix(out, BLACK[2], 0.5 * smooth(0.14, 0.0, np.abs(y - 0.24)))
    stitch = smooth(0.030, 0.015, np.abs(rim - 0.13)) * (np.sin(x * 150) > 0)
    return mix(out, tone(0.72, 0.62, 0.46), 0.85 * stitch)


def felt(h, w):
    """His hat: black with a plum cast, worn pale at its folds."""
    y, x = across(h, w)
    out = mix(tone(0.045, 0.025, 0.065), tone(0.19, 0.12, 0.23), np.clip(0.4 + 1.4 * (noise(h, w, 10, 20, 140) - 0.4),
                                                                         0, 1))
    out = mix(out, tone(0.40, 0.30, 0.44), 0.6 * smooth(0.16, 0.0, np.abs((x % 0.5) - 0.18)) *
              smooth(0.2, 0.6, noise(h, w, 8, 6, 141)))
    out = mix(out, tone(0.42, 0.32, 0.46), 0.6 * smooth(0.035, 0.0, np.abs(y - 0.93)))
    return out


def ribbon_band(h, w):
    y, x = across(h, w)
    out = mix(tone(0.30, 0.07, 0.48), tone(0.62, 0.30, 0.88), np.sin(np.clip(y, 0, 1) * math.pi) ** 2)
    out = out * (0.88 + 0.16 * np.sin(x * 190))[..., None]
    return mix(out, out * 0.5, smooth(0.14, 0.04, np.minimum(y, 1 - y)))


def paper(h, w):
    """A folded note, written over in a small hand."""
    y, x = across(h, w)
    out = mix(tone(0.98, 0.94, 0.80), tone(0.80, 0.70, 0.52), smooth(0.4, 1.0, y))
    lines = ((np.abs((y * 7) % 1 - 0.5) < 0.14) & (x > 0.14) & (x < 0.86)
             & (np.sin(x * 61 + y * 40) > -0.5) & (y < 0.8))
    out = np.where(lines[..., None], tone(0.22, 0.14, 0.24), out)
    return mix(out, out * 0.55, smooth(0.04, 0.01, np.minimum(np.minimum(x, 1 - x), y)))


def brass(h, w):
    y, x = across(h, w)
    round_it = 0.5 + 0.5 * np.cos((x - 0.35) * 2 * math.pi)
    out = mix(tone(0.40, 0.22, 0.06), tone(0.84, 0.60, 0.22), round_it)
    out = mix(out, tone(1.0, 0.93, 0.64), smooth(0.80, 1.0, round_it))
    out = mix(out, tone(0.30, 0.36, 0.25), 0.40 * smooth(0.62, 0.76, noise(h, w, 8, 8, 142)))
    return mix(out, out * 0.55, smooth(0.06, 0.0, np.minimum(y, 1 - y)))


def silver(h, w):
    y, x = across(h, w)
    out = mix(SILVER[0], SILVER[1], 0.5 + 0.5 * np.cos((x - 0.3) * 2 * math.pi) * np.ones_like(y))
    out = mix(out, SILVER[2], smooth(0.18, 0.0, np.abs(y - 0.32)))
    return mix(out, out * 0.7, smooth(0.15, 0.0, 1 - y))


def lens(h, w):
    """Violet glass that shows nothing behind it: a bright heart, a dark rim and two gleams."""
    y, x = across(h, w)
    q = np.hypot(x - 0.5, y - 0.5) * 2
    out = mix(tone(0.90, 0.66, 1.0), tone(0.56, 0.20, 0.94), smooth(0.05, 0.6, q))
    out = mix(out, tone(0.18, 0.03, 0.36), smooth(0.62, 0.98, q))
    slash = np.abs((x - 0.5) + (y - 0.5) * 0.8 + 0.20)
    out = mix(out, tone(1.0, 0.98, 1.0), 0.92 * smooth(0.11, 0.06, slash) * smooth(0.84, 0.68, q))
    out = mix(out, tone(1.0, 0.98, 1.0), smooth(0.13, 0.08, np.hypot(x - 0.66, y - 0.66)))
    return mix(out, INK, smooth(0.94, 1.0, q))


def linen(h, w):
    """His white cravat, in soft folds."""
    y, x = across(h, w)
    fold = np.sin(x * 19 + 1.6 * np.sin(y * 5))
    out = mix(tone(0.62, 0.59, 0.68), tone(0.99, 0.98, 0.94), np.clip(0.66 + 0.45 * fold, 0, 1))
    return mix(out, out * 0.72, smooth(0.86, 1.0, y))


def fluid(h, w):
    """The syringe's glass with what is in it: y along it, x round; marks to measure by and a long gleam."""
    y, x = across(h, w)
    round_it = 0.5 + 0.5 * np.cos((x - 0.35) * 2 * math.pi)
    out = mix(tone(0.30, 0.04, 0.55), tone(0.72, 0.26, 0.96), round_it)
    out = np.where((y < 0.22)[..., None], mix(tone(0.50, 0.52, 0.70), tone(0.82, 0.86, 0.98), round_it), out)
    out = mix(out, tone(0.95, 0.72, 1.0), smooth(0.030, 0.012, np.abs(y - 0.235)))
    bubbles = sum(smooth(0.030, 0.018, np.hypot((x - a) * 1.6, y - b))
                  for a, b in ((0.3, 0.44), (0.42, 0.62), (0.22, 0.72), (0.36, 0.84)))
    out = mix(out, tone(0.98, 0.86, 1.0), np.clip(bubbles, 0, 1))
    marks = smooth(0.016, 0.007, np.abs((y * 9) % 1 - 0.5) / 9) * ((x > 0.50) & (x < 0.66))
    out = mix(out, tone(0.98, 0.98, 1.0), marks)
    return mix(out, tone(1.0, 1.0, 1.0), 0.85 * smooth(0.055, 0.025, np.abs(x - 0.22)))


def face(h, w):
    """The face of his watch: white, twelve marks and two hands, in a silver rim."""
    y, x = across(h, w)
    u, v = x - 0.5, y - 0.5
    q, a = np.hypot(u, v) * 2, np.arctan2(u, -v)
    out = mix(tone(0.99, 0.97, 0.88), tone(0.80, 0.76, 0.68), smooth(0.4, 0.82, q))
    marks = (np.abs((a / (math.pi / 6) + 0.5) % 1 - 0.5) < 0.12) & (q > 0.58) & (q < 0.76)
    out = np.where(marks[..., None], INK, out)
    for turn, long, thick in ((-1.05, 0.46, 0.045), (1.9, 0.66, 0.030)):
        d = u * math.cos(turn) + v * math.sin(turn)
        s = u * math.sin(turn) - v * math.cos(turn)
        out = np.where(((np.abs(d) < thick) & (s > -0.04) & (s < long / 2))[..., None], INK, out)
    out = np.where((q < 0.10)[..., None], tone(0.45, 0.20, 0.62), out)
    out = mix(out, SILVER[1], smooth(0.82, 0.86, q))
    return mix(out, INK, smooth(0.95, 1.0, q))


def glass(h, w):
    """The purple pane of his lantern, with a flame in the middle."""
    y, x = across(h, w)
    out = mix(tone(0.22, 0.02, 0.46), tone(0.66, 0.18, 0.98), np.sin(np.clip(y, 0, 1) * math.pi))
    q = np.hypot((((x * 4) % 1) - 0.5) / 0.30, (y - 0.55) / 0.34)
    out = mix(out, tone(0.98, 0.88, 1.0), smooth(1.0, 0.3, q))
    return mix(out, tone(0.06, 0.04, 0.09), smooth(0.08, 0.05, (x * 4) % 1) + smooth(0.92, 0.95, (x * 4) % 1))


def iron(h, w):
    y, x = across(h, w)
    out = mix(tone(0.045, 0.05, 0.065), tone(0.24, 0.25, 0.29), np.sin(np.clip(y, 0, 1) * math.pi) ** 2)
    return mix(out, tone(0.66, 0.68, 0.74), 0.6 * smooth(0.10, 0.0, np.abs(y - 0.34)))


PATCHES = Patches(GEAR, {
    "coat": (0, 0, 256, 192), "cape": (256, 0, 192, 96), "lining": (448, 0, 64, 64), "inside": (256, 96, 128, 128),
    "leather": (0, 192, 128, 32), "bag": (0, 224, 128, 64), "felt": (128, 192, 128, 64), "band": (128, 256, 128, 24),
    "paper": (384, 96, 64, 64), "brass": (448, 64, 64, 64), "silver": (448, 128, 64, 64), "lens": (384, 160, 64, 64),
    "linen": (256, 224, 64, 64), "fluid": (320, 224, 64, 128), "face": (384, 224, 128, 128),
        "glass": (0, 288, 64, 32),
    "iron": (64, 288, 64, 64), "gold": (0, 320, 64, 64), "ink": (448, 192, 32, 32)})
PAINTS = {"coat": plum_cloth, "cape": cape_cloth, "lining": lining, "inside": inside, "leather": black_leather,
          "bag": bag_side, "felt": felt, "band": ribbon_band, "paper": paper, "brass": brass, "silver": silver,
          "lens": lens, "linen": linen, "fluid": fluid, "face": face, "glass": glass, "iron": iron, "gold": gold,
          "ink": plain(0.05, 0.03, 0.07)}

# --- what he wears and carries --------------------------------------------------------------------


def bound(a, y, lift=0.0):
    """The point of his clothes at a height, `a` degrees round from the front to his left."""
    a = math.radians(a)
    way = np.array([math.sin(a), 0.0, math.cos(a)])
    r = np.linspace(0.2, 6.0, 260)
    d = CLAY.far(np.array([0.0, y, -0.45]) + way * r[:, None], only=("coat", "pants"))
    out = np.nonzero(d > 0)[0]
    return np.array([0.0, y, -0.45]) + way * (r[out[0] if len(out) else -1] + lift)


def skull(a, y, lift=0.0, clay=None):
    """The point of his mask at a height, `a` degrees round from the front."""
    a = math.radians(a)
    way = np.array([math.sin(a), 0.0, math.cos(a)])
    r = np.linspace(0.3, 11.0, 430)
    d = (clay or HEAD).far(np.array([0.0, y, -0.55]) + way * r[:, None])
    out = np.nonzero(d > 0)[0]
    return np.array([0.0, y, -0.55]) + way * (r[out[0]] + lift)


HEAD = shape.head()


def dress(t):
    glasses(t)
    straps(t)
    top_hat(t)
    collar(t)
    cravat(t)
    cape(t)
    skirts(t)
    fronts(t)
    cuffs(t)
    belt(t)
    buckles(t)
    syringe(t)
    scalpels(t)
    bag(t)
    lantern(t)
    fob_chain(t)
    watch(t)


GLASS_WAY = {side: unit((0.46 * side, 0.03, 1.0)) for side in (1, -1)}


def lens_at(side, ahead=0.0):
    return EYE * (side, 1, 1) + GLASS_WAY[side] * ahead


def glasses(t):
    """Two round panes of violet glass in heavy rims of brass, and a bridge between them over the beak."""
    for side in (1, -1):
        way, at = GLASS_WAY[side], lens_at(side)
        t.group += 1
        t.turned(at, way, [(-0.55, 0.92), (0.22, 1.08), (0.52, 1.10), (0.68, 0.98), (0.68, 0.82), (0.45, 0.78)], 14,
                 "brass", "head", around=1.0)
        t.group += 1
        t.disc(at + way * 0.55, way, 0.83, 14, "lens", "head")
        u = unit(np.cross((0.0, 1.0, 0.0), way))
        for k in range(4):
            a = math.pi / 4 + math.pi / 2 * k
            p = at + way * 0.62 + (u * math.cos(a) + np.array([0, 1.0, 0]) * math.sin(a)) * 0.96
            t.group += 1
            t.turned(p, way, [(-0.04, 0.13), (0.09, 0.10), (0.11, 0.02)], 5, "iron", "head")
    t.group += 1
    t.cord([lens_at(1, 0.35) + (-0.85, 0.15, 0.05), (0.0, 38.95, 2.75), lens_at(-1, 0.35) + (0.85, 0.15, 0.05)],
           [0.17, 0.2, 0.17], 6, "brass", "head", smooth=6)


def straps(t):
    """Leather that holds the mask on, from the rims of the glasses round the back."""
    for y0, y1, start in ((38.75, 38.9, 66), (36.55, 35.9, 62)):
        rows = []
        angles = [start + (360 - 2 * start) * k / 14 for k in range(15)]
        for up in (0.34, -0.34):
            rows.append([skull(a, y0 + (y1 - y0) * math.sin(math.pi * k / 14) + up, 0.10)
                         for k, a in enumerate(angles)])
        t.group += 1
        t.sheet(rows, "leather", "head", thick=0.08, out=[(0.0, y, -0.55) for y in (35.0, 37.5, 40.0)])
        for side in (1, -1):
            at = skull(side * (start + 30), y0 + (y1 - y0) * 0.45, 0.16)
            t.group += 1
            t.turned(at, unit(at - (0.0, at[1], -0.55)), [(-0.05, 0.42), (0.12, 0.40), (0.14, 0.24), (0.06, 0.2)], 4,
                     "brass", "head", start=math.pi / 4)


def hat_place(p):
    """A point of the hat as it stands upright on its own middle, where it sits on his head."""
    return HAT + HAT_LIES @ np.asarray(p, float)


def top_hat(t):
    """Tall and narrow, its crown crushed to one side, with a purple band and a note tucked in it."""
    up = HAT_LIES @ np.array([0.0, 1.0, 0.0])
    t.group += 1                        # the brim, curled a little at its edge
    t.turned(HAT, up, [(0.05, 1.9), (-0.12, 3.05), (0.02, 3.55), (0.30, 3.62),
                       (0.36, 3.45), (0.24, 3.0), (0.30, 1.9)],
             16, "felt", "hat", around=2.0, up=tuple(HAT_LIES[:, 2]))
    rings = []
    for h, r, x, z, squash in ((0.15, 2.22, 0.0, 0.0, 1.0), (1.8, 2.02, 0.0, 0.0, 1.0), (3.6, 1.90, 0.05, 0.0, 1.0),
                               (5.0, 1.88, -0.15, 0.0, 0.92), (5.7, 1.62, 0.25, -0.05, 0.85),
                               (6.6, 1.95, 0.85, -0.2, 0.93), (7.8, 2.12, 0.95, -0.35, 1.0),
                               (8.25, 2.10, 0.95, -0.38, 1.0), (8.35, 1.70, 0.95, -0.4, 0.95),
                               (8.2, 0.25, 0.95, -0.4, 1.0)):
        tall = h + 0.5 * max(0.0, h - 1.8)     # the crown above its band is drawn out, to be seen from afar
        rings.append([hat_place((x + math.sin(a) * r, tall + (0.35 * math.cos(a - 1.3) if h > 7 else 0.0),
                                 z + math.cos(a) * r * squash))
                      for a in (2 * math.pi * k / 12 for k in range(12))])
    t.group += 1
    t.rings(rings, "felt", "hat", around=2.0)
    t.group += 1
    t.turned(HAT, up, [(0.32, 2.20), (0.42, 2.38), (1.55, 2.24), (1.68, 2.04)], 14, "band", "hat", around=2.0,
             up=tuple(HAT_LIES[:, 2]))
    for k, (dx, high, lean) in enumerate(((0.0, 2.5, 0.0), (0.35, 2.0, 0.75))):
        a = math.radians(38 + 14 * k)
        out, side = np.array([math.sin(a), 0, math.cos(a)]), np.array([math.cos(a), 0, -math.sin(a)])
        low = out * (2.38 + 0.08 * k) + side * dx + (0, 0.9, 0)
        rows = [[hat_place(low + side * (s * 0.72) + (0, h, 0) + side * lean * h / high + out * 0.18 * h / high)
                 for s in (-1, 1)] for h in (0.0, high * 0.5, high)]
        t.group += 1
        t.sheet(rows, "paper", "hat", thick=0.07, out=[HAT + (0, 3, 0)])
    t.group += 1
    t.turned(hat_place((math.sin(1.2) * 2.3, 1.0, math.cos(1.2) * 2.3)), unit((math.sin(1.2), 0, math.cos(1.2))),
             [(-0.05, 0.45), (0.15, 0.40), (0.22, 0.02)], 8, "silver", "hat")


def collar(t):
    """High and stiff, open before, its points beside his chin."""
    rows = []
    for y, wide, deep, edge, front in ((32.2, 1.75, 1.6, 44, 0.0), (33.6, 1.85, 1.75, 46, 0.0),
                                       (35.4, 2.55, 2.45, 60, 0.6)):
        rows.append([np.array([math.sin(b) * wide, y - front * max(0.0, math.cos(b)) * 1.6,
                               -0.9 + math.cos(b) * deep])
                     for b in (math.radians(edge + (360 - 2 * edge) * k / 14) for k in range(15))])
    t.sheet(rows, "coat", "chest", "lining", thick=0.13, s=(0.30, 0.70), t=(0.02, 0.22), out=[(0, 34, -0.8)])


def cravat(t):
    """A white one, tied high, that spills down his front, with a silver pin."""
    for y0, y1, wide, ahead in ((33.0, 30.9, 1.25, 0.0), (32.4, 29.9, 0.82, 0.32)):
        rows = []
        for k in range(4):
            u = k / 3
            y = y0 + (y1 - y0) * u
            deep = bound(0, y, 0.25 + ahead + 0.25 * math.sin(math.pi * u))[2]
            w = wide * (0.45 + 0.75 * math.sin(math.pi * (0.15 + 0.7 * u)))
            rows.append([np.array((s * w, y - (0.3 if abs(s) < 0.1 and k == 3 else 0.0), deep - 0.35 * abs(s) +
                                   (0.14 if s else 0.0))) for s in (-1, -0.5, 0, 0.5, 1)])
        t.sheet(rows, "linen", "chest", thick=0.09, out=[(0, 31, -1)])
    t.group += 1
    t.turned((0.0, 32.75, 1.35), (0, -0.05, 1), [(-0.6, 0.85), (0.1, 0.80), (0.45, 0.55), (0.55, 0.02)], 9, "linen",
             "chest")
    stud(t, np.array((0.0, 32.0, bound(0, 32.0, 1.05)[2])), (0, 0, 1), 0.36, "silver", "chest")


def stud(t, at, way, r, patch, joint):
    t.group += 1
    t.turned(at, way, [(-0.1, r), (0.12, r * 0.95), (0.26, r * 0.55), (0.3, 0.02)], 7, patch, joint)


# the cape's rows: height, how wide and how deep it is there, how far round from the front its edge is
CAPE_ROWS = ((33.5, 1.95, 1.85, 42), (32.4, 4.0, 2.55, 34), (30.6, 4.95, 3.05, 38), (28.4, 5.45, 3.40, 44))


def cape_part(row, a):
    a = a % 360
    side = "L" if a < 180 else "R"
    from_front = min(a, 360 - a)
    if row == 0:
        return "chest"
    if 56 < from_front < 124:
        return "chest" if row == 1 else f"arm{side}~0.33"
    name = "capeB" if from_front >= 124 else "cape" + side
    return f"{name}~0.5" if row == 1 else name


def cape(t):
    """A short one over his shoulders, in two halves, so that it parts behind."""
    n = 25
    for half in ((0, 12), (12, 24)):
        rows, angles = [], []
        for i, (y, wide, deep, edge) in enumerate(CAPE_ROWS):
            row, round_it = [], []
            for k in range(half[0], half[1] + 1):
                a = edge + (360 - 2 * edge) * k / (n - 1)
                if k == 12 and i == len(CAPE_ROWS) - 1:
                    a += -3 if half[0] == 0 else 3
                b = math.radians(a)
                fold = 1 + (0.045 * math.sin(k * 2.6) if i > 1 else 0)
                # it falls lower on the shoulders' points
                low = 1.3 * abs(math.sin(b)) ** 2 if i >= 2 else 0.0
                row.append(np.array([math.sin(b) * wide * fold, y - (0.5 if i == 3 else 0.0) * math.cos(b) ** 2 +
                                     low * 0.55, -0.85 + math.cos(b) * deep * fold]))
                round_it.append(a)
            rows.append(row)
            angles.append(round_it)
        t.sheet(rows, "cape", lambda i, k: cape_part(i, angles[i][k]), "lining", thick=0.11,
                s=(half[0] / 24, half[1] / 24), out=[(0, y, -0.85) for y in range(26, 35)])
    for side in (1, -1):
        at = np.array((side * 1.55, 31.7, 1.05))
        stud(t, at, unit((side * 0.3, 0.2, 1)), 0.42, "silver", "chest")
    t.group += 1
    t.cord([(1.55, 31.7, 1.35), (0.7, 30.55, 2.15), (0.0, 30.35, 2.3), (-0.7, 30.55, 2.15), (-1.55, 31.7, 1.35)],
           [0.12] * 5, 4, "silver", "chest", smooth=9)


# the coat's skirts: height, how far round from the front its edge is, how far it stands off, and lower down how wide
COAT = ((24.9, 24, 0.22, None), (23.2, 22, 0.40, None), (21.2, 20, None, (3.0, 2.55)), (18.4, 22, None, (3.55, 3.05)),
        (15.2, 24, None, (3.95, 3.5)), (11.8, 25, None, (4.35, 3.95)), (7.9, 26, None, (4.75, 4.4)))


def coat_part(y, a):
    if y > 22.4:
        return FRAME.back_part(y)
    tail = "tailB" if 112 < a < 248 else "tailL" if a <= 112 else "tailR"
    return step_of(y, [(tail + "1~0.5", 21.2), (tail + "1", 18.4), (tail + "2~0.5", 15.2), (tail + "2", 11.8)])


def skirts(t):
    """Long to his calves, open before and split behind."""
    n = 29
    for half in ((0, 14), (14, 28)):
        rows, ways, angles = [], [], []
        for i, (y, edge, lift, wide) in enumerate(COAT):
            row, round_it = [], []
            for k in range(half[0], half[1] + 1):
                a = edge + (360 - 2 * edge) * k / (n - 1)
                if k == 14 and i > 2:
                    a += (-1 if half[0] == 0 else 1) * 1.8 * (i - 2)
                if wide is None:
                    p = bound(a, y, lift)
                else:
                    b = math.radians(a)
                    fold = 1 + 0.040 * math.sin(k * 2.4) * (i - 1) / 4
                    p = np.array([math.sin(b) * wide[0] * fold, y, -0.45 + math.cos(b) * wide[1] * fold])
                if i == len(COAT) - 1:
                    p[1] += (0.0, 0.45, 0.1, 0.65, 0.05, 0.3)[k % 6]
                row.append(p)
                round_it.append(a)
            rows.append(row)
            angles.append(round_it)
            ways.append((24.9 - y) / 17.0)
        t.sheet(rows, "coat", lambda i, k: coat_part(COAT[i][0], angles[i][k]), "lining", ways=ways, thick=0.11,
                s=(half[0] / 28, half[1] / 28), out=[(0, y, -0.45) for y in range(7, 26)])


FRONT_ROWS = ((31.9, 34, 84, 0.34), (29.8, 31, 86, 0.36), (27.4, 25, 86, 0.34), (25.6, 22, 84, 0.36),
              (23.9, 21, 82, 0.55))


def fronts(t):
    """The two fronts of the coat over its waistcoat; the left one he can throw open, and it has his tools inside."""
    for side in (1, -1):
        rows = [[bound(side * (a0 + (a1 - a0) * f), y, lift * w) for f, w in ((0, 1.25), (0.22, 1.0), (0.6, 0.8),
                                                                              (1.0, 0.35))]
                for y, a0, a1, lift in FRONT_ROWS]
        joint = (lambda i, k: ("flap", "flap", "flap~0.5", "chest")[k]) if side > 0 else \
            (lambda i, k: FRAME.back_part(FRONT_ROWS[i][0]))
        t.sheet(rows, "coat", joint, "inside" if side > 0 else "lining", thick=0.12, s=(0.02, 0.34),
                t=(0.02, 0.42), out=[(0, y, -0.5) for y in (23, 27, 32)])
        lapel = [[rows[i][0], (rows[i][0] + rows[i][1]) / 2 + (0, 0, 0.28), rows[i][1] + (side * f, 0, 0.12)]
                 for i, f in ((0, 0.55), (1, 0.3), (2, 0.0))]
        t.sheet(lapel, "cape", "flap" if side > 0 else "chest", thick=0.09, s=(0.0, 0.3), t=(0.0, 0.6),
                out=[(0, y, -0.5) for y in (27, 30, 33)])
        for i in (1, 2, 3):
            y, a0, a1, lift = FRONT_ROWS[i]
            at = bound(side * (a0 + 12), y - 0.3, lift + 0.14)
            stud(t, at, unit((at[0] * 0.4, 0, 1)), 0.33, "silver", "flap" if side > 0 else FRAME.back_part(y))


def cuffs(t):
    """Deep turned cuffs, with two silver buttons each."""
    for s, side in (("L", 1), ("R", -1)):
        elbow, wrist = ELBOW * (side, 1, 1), WRIST * (side, 1, 1)
        way = unit(wrist - elbow)
        at = elbow + way * 1.1
        t.group += 1
        t.turned(at, way, [(-0.15, 0.80), (-0.1, 1.02), (0.9, 1.22), (1.55, 1.40), (1.62, 1.22), (1.1, 0.78)], 11,
                 "cape", "fore" + s, around=3.0)
        out = unit(np.cross(way, (0.0, 0.0, 1.0)))
        out = out if out[0] * side > 0 else -out
        for k in (-1, 1):
            turn = unit(out + np.array([0.0, 0.0, 0.45 * k]))
            turn = unit(turn - way * (turn @ way))
            stud(t, at + way * 0.8 + turn * 1.18, turn, 0.24, "silver", "fore" + s)


def belt(t):
    n = 18
    rings = []
    for up, out in ((-1, -0.1), (-0.9, 0.08), (0.9, 0.08), (1, -0.1)):
        rings.append([bound(360 * k / n, 24.55 + up * 0.48, 0.66 + out) for k in range(n)])
    t.group += 1
    t.rings(rings, "leather", "belly", around=3.999)
    at = bound(0, 24.55, 0.86)
    t.group += 1
    t.cord([at + p for p in np.array([(-0.68, -0.55, 0), (0.68, -0.55, 0), (0.68, 0.55, 0), (-0.68, 0.55, 0),
                                      (-0.68, -0.55, 0)], float)], [0.18] * 5, 5, "silver", "belly")
    # the strap of the bag, from his right shoulder across to a hook at his left hip
    line = [bound(-52, 31.4, 1.0), bound(-24, 29.6, 0.75), bound(2, 28.0, 0.7), bound(30, 26.4, 0.72),
            bound(58, 25.0, 0.9), np.array((4.2, 23.6, 0.3)), BAG + (-0.1, 0.55, 0.0)]
    line = np.array(curve(line, [1.0] * len(line), 15)[0])
    way, rows = np.gradient(line, axis=0), []
    for p, w in zip(line, way):
        out = unit(p - np.array([p[0] * 0.35, p[1], -0.5]))
        over = unit(np.cross(w, out))
        rows.append([p - over * 0.36, p + out * 0.10, p + over * 0.36])
    parts = [FRAME.back_part(min(float(p[1]), 29.5)) if p[1] > 23.8 else "pelvis" for p in line]
    t.sheet(rows, "leather", lambda i, k: parts[i], thick=0.08, out=[(0, y, -0.4) for y in range(22, 32)])
    t.group += 1
    t.turned(BAG + (-0.1, 0.7, 0.0), (0, -1, 0), [(0.0, 0.12), (0.1, 0.34), (0.45, 0.34), (0.55, 0.14)], 8, "brass",
             "pelvis")


def buckles(t):
    for s, side in (("L", 1), ("R", -1)):
        at = np.array((2.42 * side, 2.28, 1.35))
        u, v = np.array((0.80, 0.0, -0.06 * side)), np.array((0.02 * side, -0.17, 0.66))
        t.group += 1
        t.cord([at + u * a + v * b for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1), (-1, -1))], [0.17] * 5, 5,
               "silver", "foot" + s)


def tube(t, a, b, r, patch, joint, around=1.0, sides=12):
    t.group += 1
    t.turned(along_tube(a), TUBE, [(0.0, r * 0.55), (0.02, r), (b - a - 0.02, r), (b - a, r * 0.55)], sides, patch,
             joint, around=around)


def band_on(t, s, r, thick, joint, wide=0.5, patch="brass"):
    t.group += 1
    t.turned(along_tube(s), TUBE, [(-wide / 2, r), (-wide / 2 + 0.07, r + thick), (wide / 2 - 0.07, r + thick),
                                   (wide / 2, r)], 12, patch, joint, around=1.0)


def ring_of(t, at, u, v, r, thick, patch, joint):
    t.group += 1
    points = [at + (u * math.cos(a) + v * math.sin(a)) * r for a in (2 * math.pi * k / 10 for k in range(11))]
    t.cord(points, [thick] * 11, 5, patch, joint)


def syringe(t):
    """A great syringe of brass and glass: two rings for the fingers, one for the thumb, and a long needle."""
    a, b = BARREL
    t.group += 1
    t.turned(along_tube(b), -TUBE, [(0.0, 0.5), (0.02, 1.02), (b - a - 0.02, 1.02), (b - a, 0.5)], 12, "fluid", "syr",
             around=1.0)
    band_on(t, a + 0.15, 0.98, 0.26, "syr", 0.6)
    band_on(t, b - 0.15, 0.98, 0.26, "syr", 0.6)
    band_on(t, 1.6, 0.98, 0.12, "syr", 0.25)
    for k in range(3):                  # the three rods of its cage
        w = 2 * math.pi * k / 3 + 0.4
        u = unit(np.cross(TUBE, (0.0, 1.0, 0.0)))
        v = np.cross(TUBE, u)
        q = (u * math.cos(w) + v * math.sin(w)) * 1.12
        t.group += 1
        t.cord([along_tube(a + 0.2) + q, along_tube(b - 0.2) + q], [0.12, 0.12], 4, "brass", "syr")
    u = unit(np.cross(TUBE, hand_at_rest(ELBOW, WRIST, -1)[:, 1]))
    for side in (1, -1):
        ring_of(t, along_tube(a - 0.1) + u * side * 1.75, u, TUBE, 0.62, 0.22, "brass", "syr")
    t.group += 1                        # the nose, the hub and the needle
    t.turned(along_tube(b + 0.1), TUBE, [(0.0, 0.95), (0.5, 0.62), (0.75, 0.34), (1.2, 0.36), (1.45, 0.24)], 10,
             "brass", "syr", around=1.0)
    t.group += 1
    t.turned(along_tube(b + 1.5), TUBE, [(0.0, 0.22), (TIP - b - 2.3, 0.17), (TIP - b - 1.5, 0.01)],
             6, "silver", "syr",
             around=1.0)
    t.group += 1                        # the plunger, its rod and its ring
    t.turned(along_tube(a - 2.1), TUBE, [(0.0, 0.3), (0.1, 0.34), (2.3, 0.34), (2.35, 0.8), (2.6, 0.8), (2.65, 0.1)],
             8,
             "silver", "plunger", around=1.0)
    ring_of(t, along_tube(a - 2.85), u, TUBE, 0.75, 0.24, "brass", "plunger")


def scalpels(t):
    """Three little knives, fanned between the fingers of his left hand."""
    r = hand_at_rest(ELBOW, WRIST, 1)
    for k, lean in enumerate((-34.0, 0.0, 34.0)):
        a = math.radians(lean)
        way = r @ np.array([math.sin(a), math.cos(a), -0.12])
        root = held((0.3 * (k - 1), 2.0, -0.7), 1)
        side = unit(np.cross(way, r[:, 2]))
        t.group += 1
        t.cord([root - way * 0.5, root + way * 1.9], [0.26, 0.22], 6, "silver", f"dart{k + 1}", flat=0.6,
               side=tuple(r[:, 2]))
        stud(t, root + way * 1.95, way, 0.30, "brass", f"dart{k + 1}")
        outline = ((0.0, -0.22, 0.20), (0.5, -0.48, 0.24), (1.1, -0.55, 0.28), (1.6, -0.34, 0.28), (2.1, 0.22, 0.26))
        rows = [[root + way * (2.0 + s) + side * lo, root + way * (2.0 + s) + side * hi] for s, lo, hi in outline]
        t.group += 1
        t.sheet(rows, "silver", f"dart{k + 1}", thick=0.10, out=[root + way * 3 - r[:, 2] * 4])


def bag_ring(y, wx, wz, n=14):
    """A rounded oblong of the bag, long from front to back."""
    out = []
    for k in range(n):
        a = 2 * math.pi * k / n
        s, c = math.sin(a), math.cos(a)
        out.append(BAG + (wx * math.copysign(abs(s) ** 0.55, s), y, wz * math.copysign(abs(c) ** 0.55, c)))
    return out


def bag(t):
    """A doctor's bag of black leather, with a frame of brass that opens at the top."""
    floor, top = -BAG_DEEP, -BAG_TOP
    rings = [bag_ring(y, wx, wz) for y, wx, wz in (
        (floor, 0.2, 0.4), (floor + 0.05, 1.25, 2.0), (floor + 0.4, 1.48, 2.2), (floor + 1.6, 1.42, 2.1),
        (top - 0.45, 1.15, 1.92), (top, 0.98, 1.85))]
    t.group += 1
    t.rings(rings, "bag", "bag", around=4.0)
    t.group += 1                        # its mouth, dark inside
    mouth = bag_ring(top - 0.04, 0.95, 1.8)
    middle = t.corner(BAG + (0, top - 0.04, 0), "ink", 0.5, 0.5, "bag")
    ids = [t.corner(p, "ink", 0.5, 0.5, "bag") for p in mouth]
    for k in range(14):
        t.face(middle, ids[k], ids[(k + 1) % 14])
    t.group += 1
    t.cord([*bag_ring(top, 1.03, 1.9), bag_ring(top, 1.03, 1.9)[0]], [0.20] * 15, 5, "brass", "bag")
    for side, s in ((1, "L"), (-1, "R")):
        rows = []
        for y, f in ((top + 0.08, 1.0), (top + 0.45, 0.66), (top + 0.62, 0.04)):
            rows.append([BAG + (side * 1.0 * f, y + (0.0 if abs(z) < 0.9 else -0.12), z * 1.85)
                         for z in (-1.0, -0.6, 0.0, 0.6, 1.0)])
        t.group += 1
        t.sheet(rows, "bag", "lid" + s, thick=0.12, s=(0.0, 0.7), t=(0.0, 0.6), out=[BAG + (0, top - 3, 0)])
        t.group += 1
        t.cord([BAG + (side * 0.12, top + 0.68, z) for z in (-1.8, 1.8)], [0.16, 0.16], 5, "brass", "lid" + s)
        t.group += 1
        t.cord([BAG + p for p in np.array([(side * 0.35, top + 0.45, -0.95), (side * 0.12, -0.16, -0.6),
                                           (side * 0.08, 0.0, 0.0), (side * 0.12, -0.16, 0.6),
                                           (side * 0.35, top + 0.45, 0.95)], float)], [0.2] * 5, 6, "leather",
               "lid" + s, smooth=9)
    stud(t, BAG + (1.28, top - 0.55, 0.0), (1, 0.25, 0), 0.45, "brass", "bag")
    for z in (-1.0, 1.0):
        stud(t, BAG + (1.38, top - 1.6, z * 1.15), (1, 0, 0), 0.22, "brass", "bag")


def lantern(t):
    """The ship's purple lantern, which is not his."""
    x, top, z = LANTERN
    down = (0.0, -1.0, 0.0)
    t.group += 1
    t.cord([(x + 1.5, top + 1.9, z + 0.2), (x + 0.35, top + 0.9, z + 0.1), (x, top - 0.25, z)], [0.14] * 3, 5, "iron",
           "lantern")
    for high, profile, patch, around in (
            (0.25, [(0.0, 0.02), (0.05, 0.36), (0.3, 0.48), (0.7, 1.05), (0.88, 1.10), (0.92, 0.88)], "iron", 2.0),
            (1.12, [(0.0, 0.74), (0.26, 0.88), (1.46, 0.88), (1.72, 0.74)], "glass", 1.0),
            (2.8, [(0.0, 0.85), (0.05, 1.13), (0.4, 1.13), (0.48, 0.92), (0.52, 0.02)], "iron", 2.0)):
        t.group += 1
        t.turned((x, top - high, z), down, profile, 8, patch, "lantern", around=around)
    for k in range(4):
        a = math.pi / 4 + math.pi / 2 * k
        q = np.array([math.sin(a) * 0.96, 0, math.cos(a) * 0.96])
        t.group += 1
        t.cord([np.array((x, top - 1.0, z)) + q, np.array((x, top - 2.9, z)) + q], [0.11, 0.11], 4, "iron", "lantern")


def fob_chain(t):
    """The chain across his waistcoat, which sways."""
    a, m, b = FOB
    points = curve([a, (a + m) / 2 + (0.0, -0.45, 0.08), m, (m + b) / 2 + (0.0, -0.35, 0.05), b], [1.0] * 5, 11)[0]
    t.group += 1
    t.cord(points, [0.13] * 11, 4, "silver",
           lambda i, k: "waist" if i in (0, 10) else "fobchain~0.5" if i in (1, 2, 8, 9) else "fobchain")
    t.group += 1
    t.turned(np.asarray(points[5]) + (0, -0.05, 0), (0, -1, 0), [(0.0, 0.08), (0.2, 0.22), (0.55, 0.26), (0.7, 0.02)],
             7, "brass", "fobchain")


def links(t, a, b, joint):
    """A length of fine chain: beads of silver on a line."""
    t.group += 1
    t.cord([a, b], [0.075, 0.075], 4, "silver", joint)
    for k in range(5):
        at = a + (b - a) * (k + 0.5) / 5
        t.group += 1
        t.turned(at, unit(b - a), [(-0.19, 0.03), (-0.1, 0.16), (0.1, 0.16), (0.19, 0.03)], 5, "silver", joint)


def watch(t):
    """A fat silver pocket watch on its chain."""
    mid, low = PINCH + (0, -CHAIN, 0), PINCH + (0, -2 * CHAIN, 0)
    links(t, PINCH, mid, "watch")
    links(t, mid, low, "chain")
    at = WATCH_AT
    t.group += 1
    t.turned(at, (0, 0, 1), [(-0.45, 0.02), (-0.42, 0.9), (-0.22, 1.45), (0.22, 1.50), (0.42, 1.36), (0.42, 1.22)],
             16,
             "silver", "fob", around=2.0)
    t.group += 1
    t.disc(at + (0, 0, 0.40), (0, 0, 1), 1.30, 16, "face", "fob")
    t.group += 1
    t.turned(at + (0, 1.45, 0), (0, 1, 0), [(0.0, 0.18), (0.1, 0.34), (0.45, 0.30), (0.55, 0.02)], 8, "silver", "fob")
    ring_of(t, low + (0, -0.05, 0), np.array([1.0, 0, 0]), np.array([0, 1.0, 0]), 0.34, 0.10, "silver", "fob")


# --- the lights he carries ------------------------------------------------------------------------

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
    table = noise(256, 256, 8, 8, 95)
    coats = {n: COATS[n](spots, table) for n, spots in sheet.spots.items()}
    return {"hl_skin": sheet.picture(coats), "hl_gear": opaque(np.clip(PATCHES.lay(PAINTS), 0, 1), mipmaps=True),
            "hl_violet": coloured(0.62, 0.26, 1.0)}


def coloured(*rgb):
    """The lights' picture in a colour: in a body the corners carry none."""
    from pearl_textures import Picture
    grey = lights().rgba[..., :1].astype(float) / 255
    hot = np.clip(grey - 0.72, 0, 1) / 0.28
    out = np.clip(grey * np.array(rgb) + hot * 0.7, 0, 1)
    alpha = np.full((*grey.shape[:2], 1), 255.0)
    return Picture(np.concatenate([out * 255, alpha], axis=2).astype(np.uint8), "rgb565")


def build(skin_flat):
    """The rig with all his corners on it, at rest: its root is rig.root."""
    rig = Rig(joints())
    under = Part("skin")
    wear(rig, skin_flat, shape, hangs, placed, Paint("hl_skin", lit=1.0), under, SIDES)
    things = Things(PATCHES)
    dress(things)
    lay(rig, things, under, Paint("hl_gear", lit=1.0))
    light = {"violet": Paint("hl_violet", blend="light")}
    rig.root.add(under)                 # what he is seen through comes last
    rig.root.add(shine(rig, "eyes", "head", [(lens_at(s, 0.9), 1.15, "violet", "glow") for s in (1, -1)], light))
    rig.root.add(shine(rig, "lamplight", "lantern", [(LANTERN + (0, -2.0, 0), 2.5, "violet", "glow")], light))
    rig.root.add(Part("aim", np.array(AIM)))
    small(rig.root)
    return rig
