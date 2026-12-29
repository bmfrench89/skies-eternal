"""Mother Hush: her face and dress painted, her veil, cape of stars, long dress, wide sleeves, astrolabe staff,
compass and silver lantern, on her bones.

The cloth that lives is on joints of its own: her veil on followers of her head, neck and chest (so that it can
stay in the air when she is gone) with chains under them, her dress on eight chains, a fold of each sleeve on one.
"""

import math

import numpy as np

import hush_shape as shape
from hush_shape import ELBOW, EYE, FRAME, HANDLE, LIPS, SHOULDER, TIP, WRIST
from people import HALF, small      # noqa: I001  (it finds the folder of the next)
from bones import Rig, hand_at_rest, unit
from gear import Patches, Things, curve, lay, step_of, wear
from paint import Sheet, mix, noise, opaque, smooth, tone
from pearl_file import Paint, Part
from pearl_textures import light_at, lights
from trims import across, plain

SKIN, GEAR = 512, 512
AIM = (0.0, 28.0, 2.0)
HAND = 1.02                     # her hands, against their clay


def held(p, side):
    """A point of one of her hands' own space, where it is at rest."""
    return FRAME.held(p, side, HAND)


# her staff goes through her right fist to the thumb's side; `OUT` is the side its hook sticks to
REST_R = hand_at_rest(ELBOW, WRIST, -1)
GRIP = held(HANDLE, -1)
TUBE, AHEAD, OUT = -REST_R[:, 0], REST_R[:, 1], REST_R[:, 2]
FOOT, TOP, STARS = -19.0, 19.6, 23.6      # along the staff from her fist: its foot, its neck, the astrolabe's middle
HOOK = 15.5


def along(s):
    return GRIP + TUBE * s


ASTRO = along(STARS)
LANTERN = along(HOOK) + OUT * 3.0
COMPASS = np.array([0.0, 27.7, 3.25])
LIPPED = np.array([0.0, 35.05, 3.0])        # where her mouth opens
BIG = 1.14                      # her head and the veil on it, larger than they were modelled
TIP_AT = TIP * HAND             # the tip of her finger, from her left wrist, in the hand's own space

# --- the joints of the cloth ----------------------------------------------------------------------

# the followers of the veil: what they go with
FOLLOWS = {"veil": "head", "veilmid": "neck", "drape": "chest"}
# chains of the veil under "drape": (where each joint begins)
VEIL = {"vfl": [(2.6, 29.8, 2.4)], "vl": [(5.0, 29.8, -0.9), (5.8, 27.6, -1.3)],
        "vb": [(0.0, 29.8, -4.4), (0.0, 27.2, -5.1)], "vr": [(-5.0, 29.8, -0.9), (-5.8, 27.6, -1.3)],
        "vfr": [(-2.6, 29.8, 2.4)]}
# the dress: radius at a height, then eight chains round it
DRESS = [(25.4, 2.15), (23.6, 2.45), (21.8, 2.85), (19.0, 3.35), (16.0, 3.85), (13.0, 4.35), (10.0, 4.9), (7.0, 5.45),
         (4.5, 5.9), (2.4, 6.3)]
CHAINS = 8
LINKS = (21.0, 15.0, 8.0)       # where each of a chain's three joints begins
MIDZ = -0.35


def radius(y):
    ys, rs = zip(*DRESS[::-1])
    return float(np.interp(y, ys, rs))


def round_dress(a, y, r=None):
    a = math.radians(a)
    r = radius(y) if r is None else r
    return np.array([math.sin(a) * r, y, MIDZ + math.cos(a) * r * 0.9])


def joints():
    out = {k: v for k, v in FRAME.joints().items() if not k.startswith(("thigh", "shin", "foot"))}
    for name, of in FOLLOWS.items():
        out[name] = ("base", FRAME.spine[of], ())
    for s, side in (("L", 1), ("R", -1)):
        out["flap" + s] = ("veil", (1.4 * side, 38.4, 2.2), ())
    for name, places in VEIL.items():
        above = "drape"
        for k, at in enumerate(places):
            out[f"{name}{k + 1}"] = (above, at, HALF)
            above = f"{name}{k + 1}"
    for c in range(CHAINS):
        above = "pelvis"
        for k, y in enumerate(LINKS):
            out[f"sk{c}{k + 1}"] = (above, tuple(round_dress(360 * c / CHAINS, y)), ())
            above = f"sk{c}{k + 1}"
    for s, side in (("L", 1), ("R", -1)):
        elbow, wrist = ELBOW * (side, 1, 1), WRIST * (side, 1, 1)
        out["hang" + s] = ("fore" + s, tuple(elbow + (wrist - elbow) * 0.62 + (0.0, -0.9, 0.0)), ())
    out["staff"] = ("handR", tuple(GRIP), ())
    out["astro"] = ("staff", tuple(ASTRO), ())
    out["ring1"] = ("astro", tuple(ASTRO), ())
    out["ring2"] = ("ring1", tuple(ASTRO), ())
    out["ring3"] = ("ring2", tuple(ASTRO), ())
    out["lantern"] = ("staff", tuple(LANTERN), ())
    out["compass"] = ("chest", tuple(COMPASS + (0.0, 1.3, 0.0)), ())
    out["needle"] = ("compass", tuple(COMPASS + (0.0, 0.0, 0.35)), ())
    out["mouth"] = ("head", tuple(LIPPED), ())
    out["smile"] = ("head", tuple(LIPPED), ())
    for name in ("gripL", "hushL", "openL"):
        out[name] = ("handL", tuple(WRIST), ())
    return out


# --- her skin and the bodice ----------------------------------------------------------------------

HANDS = {"fist": "handR", "lfist": "gripL", "hush": "hushL", "open": "openL"}
SIDES = {"fist": (-1,), "lfist": (1,), "hush": (1,), "open": (1,)}
STUFFS = ("dress", "collar", "sleeve", "skin")


def hangs(name, side, p):
    """The parts the corners of a piece hang on."""
    s = "L" if side > 0 else "R"
    if name in HANDS:
        return [HANDS[name] if q[1] > -0.3 else f"hand{s}~0.5" if q[1] > -1.3 else "fore" + s for q in p]
    if name != "body":
        return ["head"] * len(p)
    out = []
    for q, what in zip(p, nearest(p)):
        if what == "sleeve" and q[0] > 2.8 and q[1] < 31.8:
            out.append(FRAME.arm_part(s, q))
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


PALE = tone(0.40, 0.29, 0.31), tone(0.84, 0.74, 0.68), tone(0.97, 0.91, 0.84)
SLATE = tone(0.055, 0.065, 0.11), tone(0.20, 0.23, 0.32), tone(0.43, 0.48, 0.60)
SILVER = tone(0.22, 0.25, 0.34), tone(0.66, 0.71, 0.80), tone(0.99, 1.0, 1.0)
INK = tone(0.07, 0.05, 0.09)


def stuff(spots, table, colours, grain=0.2, size=9.0, up=0.22):
    dark, middle, light = colours
    lit = np.clip(0.08 + 0.80 * spots.open ** 1.25 + up * spots.way[:, 1] + grain * (spots.cloth(table, size) - 0.5),
                  0, 1)
    out = mix(mix(dark, middle, smooth(0.05, 0.6, lit)), light, 0.85 * smooth(0.58, 1.0, lit))
    return out * (0.62 + 0.38 * smooth(0.1, 0.8, spots.near))[:, None]


def paint_body(spots, table):
    p = spots.at
    near = np.array(nearest(p))
    x, y, z = np.abs(p[:, 0]), p[:, 1], p[:, 2]
    dress = stuff(spots, table, SLATE, 0.3, 8.0)
    dress = mix(dress, SILVER[1], 0.85 * smooth(0.13, 0.05, np.abs(x - 0.5 - 0.11 * np.clip(y - 24, 0, 8))) * (z > 0))
    for k in range(5):                  # little buttons down the front
        dress = mix(dress, SILVER[2], smooth(0.26, 0.17, np.hypot(x, y - 23.6 - 1.5 * k)) * (z > 0.5))
    dress = mix(dress, SILVER[1], smooth(0.34, 0.22, np.abs(y - 25.2)))
    coats = {"dress": dress, "skin": stuff(spots, table, PALE, 0.12),
             "sleeve": stuff(spots, table, SLATE, 0.25)}
    coats["collar"] = mix(dress, SILVER[1], smooth(0.2, 0.1, np.abs(y - 33.55)))
    out = np.zeros((len(p), 3))
    for name, c in coats.items():
        out = np.where((near == name)[:, None], c, out)
    return out


def paint_head(spots, table):
    """Old and pale: closed eyes in the shadow of her veil, thin lips, fine folds round them."""
    out, p = stuff(spots, table, PALE, 0.1, 7.0), spots.at
    x, y, z = p[:, 0], p[:, 1], p[:, 2]
    ax = np.abs(x)
    front = smooth(0.9, 1.6, z)

    def line(curve_y, x0, x1, thick, where=ax):
        ends = smooth(x0 - 0.06, x0 + 0.1, where) * smooth(x1 + 0.06, x1 - 0.1, where)
        return smooth(thick, thick * 0.35, np.abs(y - curve_y)) * ends * front
    out = mix(out, out * (1.02, 0.82, 0.82), 0.45 * smooth(1.0, 0.1, np.hypot((ax - 1.35) / 0.7, (y - 36.1) / 0.5))
              * front)
    out = mix(out, out * (0.80, 0.74, 0.82), 0.6 * smooth(1.0, 0.2, np.hypot((ax - 1.4) / 0.6, (y - 35.4) / 0.75))
              * front)               # hollow cheeks
    lx = (ax - EYE[0]) / 0.62
    out = mix(out, out * (0.74, 0.66, 0.80), 0.7 * smooth(1.45, 0.7, np.hypot(lx, (y - EYE[1]) / 0.55)) * front)
    lid = EYE[1] - 0.17 + 0.22 * lx ** 2          # closed: a soft bow that hangs
    out = mix(out, out * 1.07, line(lid + 0.26, 0.55, 1.45, 0.18))
    out = mix(out, INK, 0.95 * line(lid, 0.40, 1.62, 0.115))
    for k in (0.62, 0.88, 1.14, 1.40):            # her lashes
        at = EYE[1] - 0.17 + 0.22 * ((k - EYE[0]) / 0.62) ** 2
        slant = ax - k - (at - y) * (k - 0.85) * 0.7
        out = mix(out, INK, 0.75 * smooth(0.06, 0.025, np.abs(slant)) * (y < at) * (y > at - 0.24) * front)
    out = mix(out, out * 0.70, line(EYE[1] - 0.52 - 0.07 * (1 - lx ** 2), 0.55, 1.45, 0.06))     # bags under them
    for k, slope in enumerate((0.45, -0.25)):
        out = mix(out, out * 0.68, line(EYE[1] - 0.05 + slope * (ax - 1.7) - 0.2 * k, 1.68, 2.05, 0.055))
    out = mix(out, tone(0.70, 0.70, 0.74), 0.85 * line(37.87 + 0.16 * (1 - ((ax - 1.0) / 0.8) ** 2) - 0.1, 0.3, 1.8,
                                                        0.13))
    for h in (38.55, 38.9):                       # her brow
        out = mix(out, out * 0.80, line(h + 0.04 * np.sin(x * 3), 0.0, 1.2, 0.05))
    fold = smooth(0.10, 0.035, np.abs(ax - 0.5 - 0.72 * (35.95 - y))) * (y < 35.95) * (y > 35.0) * front
    out = mix(out, out * 0.68, 0.85 * fold)
    mouth = 35.07 + 0.05 * ax ** 2
    out = mix(out, tone(0.56, 0.30, 0.34), 0.8 * smooth(0.21, 0.09, np.abs(y - mouth)) * (ax < 0.88) * front)
    out = mix(out, INK, 0.85 * line(mouth, -1.0, 0.95, 0.085, x))
    out = mix(out, out * 0.66, 0.8 * line(mouth - 0.06 - 0.5 * (ax - 0.95), 0.95, 1.2, 0.06))
    out = mix(out, out * 0.80, 0.7 * line(34.5 + 0.08 * ax ** 2, -0.5, 0.45, 0.07, x))
    out = mix(out, out * 1.14, 0.7 * smooth(0.14, 0.05, ax) * (y > 36.1) * (y < 37.1) * front)    # down her nose
    shade = smooth(36.25, 37.9, y) * 0.66 + 0.35 * smooth(1.2, 2.3, ax) * smooth(34.6, 36.0, y)
    return mix(out, out * (0.40, 0.42, 0.60), np.clip(shade, 0, 0.75))


def paint_hand(spots, table):
    p = spots.at
    out = stuff(spots, table, PALE, 0.2, 5.0)
    out = mix(out, out * (0.84, 0.78, 0.90), 0.5 * smooth(0.6, 0.75, spots.cloth(table, 3.0, 4)))
    cuff = smooth(-0.35, -0.55, p[:, 1])
    return np.where((cuff > 0.5)[:, None], stuff(spots, table, SLATE, 0.2), out)


COATS = {"body": paint_body, "head": paint_head, "fist": paint_hand, "lfist": paint_hand, "hush": paint_hand,
         "open": paint_hand}
CLAY = shape.body()

# --- cloth, silver and glass ----------------------------------------------------------------------


def star_at(out, x, y, at, r, colour, aspect=1.0):
    """A four-pointed star painted on a patch."""
    dx, dy = np.abs(x - at[0]) * aspect, np.abs(y - at[1])
    q = (np.sqrt(dx / r) + np.sqrt(dy / r))
    out = mix(out, colour, smooth(1.12, 0.9, q))
    return mix(out, colour, 0.35 * smooth(r * 0.9, 0.0, np.hypot(dx, dy)))


def veil(h, w):
    """Thin pale grey, worn: folds, a silver thread, and lace with holes along its hem and front edges."""
    y, x = across(h, w)
    grain = noise(h, w, 24, 30, 61)
    out = mix(tone(0.56, 0.59, 0.66), tone(0.76, 0.78, 0.83), np.clip(0.5 + 1.0 * (grain - 0.45), 0, 1))
    folds = np.sin(x * 58 + 3.5 * noise(h, w, 4, 4, 62) + 1.5 * np.sin(y * 4))
    out = out * (1 + 0.20 * folds * smooth(0.18, 0.75, y))[..., None]
    out = out * (0.92 + 0.14 * smooth(0.0, 0.3, y))[..., None]
    side = np.minimum(x, 1 - x) * 1.7 + 0.5 * smooth(0.22, 0.14, y)        # the edges open only below her brow
    edge = np.minimum(1.0 - y, side)                    # how far from the hem or an opening
    lace = smooth(0.105, 0.095, edge)
    u = np.where(1.0 - y < side, x * 40, y * 48)
    out = mix(out, tone(0.87, 0.89, 0.93), 0.8 * lace)
    scallop = np.hypot((u % 1) - 0.5, (edge - 0.042) / 0.042)
    out = mix(out, tone(0.40, 0.43, 0.55), 0.9 * smooth(0.32, 0.24, scallop))
    ring = smooth(0.08, 0.03, np.abs(scallop - 0.56))
    out = mix(out, tone(0.98, 0.99, 1.0), ring * lace)
    small_hole = np.hypot(((u * 2) % 1) - 0.5, (edge - 0.086) / 0.017)
    out = mix(out, tone(0.48, 0.51, 0.62), smooth(0.45, 0.28, small_hole))
    out = mix(out, tone(0.45, 0.49, 0.62), smooth(0.006, 0.002, np.abs(edge - 0.11)))
    out = mix(out, tone(0.96, 0.97, 1.0), smooth(0.008, 0.003, np.abs(edge - 0.01)))
    tear = smooth(0.70, 0.82, noise(h, w, 16, 9, 63)) * smooth(0.6, 0.95, y)
    return mix(out, tone(0.36, 0.38, 0.48), 0.8 * tear)


def veil_in(h, w):
    """Its inside, in shadow."""
    y, x = across(h, w)
    out = mix(tone(0.22, 0.23, 0.33), tone(0.38, 0.40, 0.52), smooth(0.15, 0.9, y))
    return out * (0.9 + 0.2 * noise(h, w, 16, 10, 64))[..., None]


def dress_cloth(h, w):
    """Dark slate, silver at the seams, stars near the hem, which fades to fog. x round her, y down."""
    y, x = across(h, w)
    grain = noise(h, w, 12, 24, 65)
    out = mix(SLATE[0] * 1.6, SLATE[1] * 1.1, np.clip(0.55 + 1.1 * (grain - 0.45), 0, 1))
    out = out * (1 + 0.34 * np.sin(x * 2 * math.pi * 9 + 1.6) * smooth(0.10, 0.6, y))[..., None]
    for at in (0.0, 0.085, 0.915, 1.0):
        out = mix(out, SILVER[1], smooth(0.004, 0.0015, np.abs(x - at)))
    panel = smooth(0.083, 0.078, np.minimum(x, 1 - x))         # her front panel, paler, with a row of signs
    out = mix(out, out * 0.55 + tone(0.36, 0.40, 0.54) * 0.45, panel)
    for k in range(5):
        for at in (0.035, 0.965):
            out = star_at(out, x, y, (at, 0.24 + 0.13 * k), 0.022 if k % 2 else 0.032, SILVER[1], 2.6)
    out = mix(out, SILVER[1], smooth(0.010, 0.005, np.abs(y - 0.775)))
    out = mix(out, SILVER[1], smooth(0.006, 0.002, np.abs(y - 0.800)))
    wavy = 0.735 + 0.012 * np.sin(x * 2 * math.pi * 18)
    out = mix(out, SILVER[1], 0.8 * smooth(0.006, 0.002, np.abs(y - wavy)))
    rng = np.random.default_rng(5)
    for k in range(22):
        out = star_at(out, x, y, ((k + rng.uniform(0.2, 0.8)) / 22, rng.uniform(0.56, 0.71)),
                      rng.uniform(0.015, 0.032), SILVER[2], 2.6)
    fog = smooth(0.80, 1.0, y + 0.09 * (noise(h, w, 5, 40, 66) - 0.5))
    return mix(out, tone(0.66, 0.70, 0.80), fog)


def cape_cloth(h, w):
    """Midnight blue with the stars and the lines between them in silver."""
    y, x = across(h, w)
    out = mix(tone(0.035, 0.05, 0.16), tone(0.09, 0.14, 0.34), np.clip(noise(h, w, 8, 16, 67), 0, 1))
    out = out * (0.9 + 0.2 * np.sin(x * 40) * smooth(0.3, 1.0, y))[..., None]
    rng = np.random.default_rng(12)
    for k in range(9):                  # constellations
        cx, cy = (k + 0.5) / 9, rng.uniform(0.3, 0.62)
        points = [(cx + rng.uniform(-0.055, 0.055), cy + rng.uniform(-0.24, 0.22)) for _ in range(4)]
        points.sort()
        for (x0, y0), (x1, y1) in zip(points, points[1:]):
            dx, dy = (x1 - x0) * 3.0, y1 - y0
            f = np.clip(((x - x0) * 3.0 * dx + (y - y0) * dy) / (dx * dx + dy * dy + 1e-9), 0, 1)
            d = np.hypot((x - x0) * 3.0 - f * dx, (y - y0) - f * dy)
            out = mix(out, tone(0.56, 0.64, 0.86), 0.8 * smooth(0.016, 0.006, d))
        for i, at in enumerate(points):
            out = star_at(out, x, y, at, 0.085 if i == 1 else 0.055, SILVER[2], 3.0)
    for _ in range(60):
        out = star_at(out, x, y, (rng.uniform(0, 1), rng.uniform(0.05, 0.85)), 0.025, SILVER[1], 3.0)
    out = mix(out, SILVER[1], smooth(0.030, 0.018, np.abs(y - 0.925)))
    out = mix(out, SILVER[2], smooth(0.012, 0.006, np.abs(y - 0.87)) * (np.sin(x * 260) > -0.3))
    return mix(out, SILVER[1], smooth(0.012, 0.006, np.minimum(x, 1 - x)))


def sleeve_cloth(h, w):
    y, x = across(h, w)
    out = mix(SLATE[0] * 1.5, SLATE[1], np.clip(0.5 + 1.2 * (noise(h, w, 10, 10, 68) - 0.45), 0, 1))
    out = out * (1 + 0.22 * np.sin(x * 2 * math.pi * 6) * smooth(0.2, 0.8, y))[..., None]
    out = mix(out, SILVER[1], smooth(0.035, 0.018, np.abs(y - 0.86)))
    out = mix(out, SILVER[2], smooth(0.02, 0.01, np.abs(y - 0.965)))
    stars = np.hypot(((x * 14) % 1) - 0.5, (y - 0.76) * 9)
    return mix(out, SILVER[2], smooth(0.3, 0.18, stars))


def lining(h, w):
    y, _ = across(h, w)
    return mix(tone(0.12, 0.13, 0.22), tone(0.05, 0.055, 0.10), y) * (0.85 + 0.3 * noise(h, w, 4, 14, 69))[..., None]


def silver(h, w):
    y, x = across(h, w)
    round_it = 0.5 + 0.5 * np.cos((x - 0.35) * 2 * math.pi)
    out = mix(SILVER[0], SILVER[1], round_it)
    out = mix(out, SILVER[2], smooth(0.78, 1.0, round_it))
    out = mix(out, tone(0.30, 0.34, 0.44), 0.45 * smooth(0.62, 0.78, noise(h, w, 8, 8, 70)))
    return mix(out, out * 0.6, smooth(0.04, 0.0, np.minimum(y, 1 - y)))


def bright(h, w):
    y, _ = across(h, w)
    return mix(tone(0.62, 0.68, 0.82), SILVER[2], np.sin(np.clip(y, 0, 1) * math.pi))


def wood(h, w):
    """The staff: black wood, worn pale where her hand goes."""
    y, x = across(h, w)
    out = mix(tone(0.08, 0.055, 0.06), tone(0.27, 0.19, 0.18),
              0.5 + 0.5 * np.sin(20 * x + 4 * noise(h, w, 3, 5, 71)))
    return out * (0.85 + 0.3 * noise(h, w, 24, 6, 72))[..., None]


def glass(h, w):
    """The silver-white pane of her lantern, with a flame in the middle."""
    y, x = across(h, w)
    out = mix(tone(0.50, 0.62, 0.86), tone(0.86, 0.93, 1.0), np.sin(np.clip(y, 0, 1) * math.pi))
    q = np.hypot((((x * 4) % 1) - 0.5) / 0.30, (y - 0.55) / 0.34)
    out = mix(out, tone(1.0, 1.0, 0.97), smooth(1.0, 0.3, q))
    return mix(out, tone(0.08, 0.08, 0.14), smooth(0.08, 0.05, (x * 4) % 1) + smooth(0.92, 0.95, (x * 4) % 1))


def dial(h, w):
    """The face of her compass: a rose of eight points."""
    y, x = across(h, w)
    u, v = (x - 0.5) * 2, (y - 0.5) * 2
    q, a = np.hypot(u, v), np.arctan2(u, -v)
    out = mix(tone(0.92, 0.94, 0.90), tone(0.66, 0.72, 0.80), smooth(0.2, 1.0, q))
    for k, long, wide in ((4, 0.80, 0.17), (4, 0.52, 0.12)):
        turn = (a + (math.pi / 4 if long < 0.6 else 0)) % (2 * math.pi / k) - math.pi / k
        point = smooth(1.04, 0.96, q / long + np.abs(q * np.sin(turn)) / wide)
        out = mix(out, mix(tone(0.08, 0.10, 0.28), tone(0.30, 0.38, 0.62), (turn > 0) * 1.0), point)
    for k in range(32):
        d = np.abs(np.angle(np.exp(1j * (a - k * math.pi / 16)))) * q
        out = mix(out, INK, smooth(0.022, 0.012, d) * (q > (0.80 if k % 4 else 0.72)) * (q < 0.90))
    out = mix(out, tone(0.25, 0.28, 0.40), smooth(0.03, 0.015, np.abs(q - 0.90)))
    return out


def hair(h, w):
    y, x = across(h, w)
    strand = noise(h, w, 2, 26, 73)
    return mix(tone(0.52, 0.55, 0.66), tone(0.95, 0.96, 0.98), strand) * (0.85 + 0.15 * (1 - y))[..., None]


def fog(h, w):
    y, x = across(h, w)
    out = mix(tone(0.38, 0.43, 0.56), tone(0.86, 0.90, 0.96), smooth(0.0, 0.9, y))
    return out * (0.9 + 0.2 * noise(h, w, 8, 8, 74))[..., None]


PATCHES = Patches(GEAR, {
    "veil": (0, 0, 256, 256), "veilin": (256, 0, 128, 256), "silver": (384, 0, 64, 128), "wood": (448, 0, 64, 64),
    "glass": (448, 64, 64, 64), "dial": (384, 128, 128, 128), "dress": (0, 256, 256, 256), 
    "cape": (256, 256, 256, 128), "sleeve": (256, 384, 128, 128),
    "lining": (384, 384, 128, 64), "hair": (384, 448, 64, 64),
    "ink": (448, 448, 32, 32), "lip": (448, 480, 32, 32), "bright": (480, 448, 32, 32), "fog": (480, 480, 32, 32)})
PAINTS = {"veil": veil, "veilin": veil_in, "silver": silver, "wood": wood, "glass": glass, "dial": dial,
          "dress": dress_cloth, "cape": cape_cloth, "sleeve": sleeve_cloth, "lining": lining, "hair": hair,
          "ink": plain(0.07, 0.04, 0.07), "lip": plain(0.55, 0.30, 0.36), "bright": bright, "fog": fog}

# --- what she wears and carries -------------------------------------------------------------------


def dress(t):
    long_dress(t)
    tatters(t)
    sleeves(t)
    cape(t)
    the_veil(t)
    circlet(t)
    wisps(t)
    compass(t)
    ring_on_her_finger(t)
    staff(t)
    astrolabe(t)
    lantern(t)
    mouths(t)


def skirt_part(y, a):
    if y >= 22.6:
        return FRAME.back_part(y)
    if y > 20.0:
        return "pelvis"
    c = int(round(a / (360 / CHAINS))) % CHAINS
    return f"sk{c}1" if y > 14.0 else f"sk{c}2" if y > 7.0 else f"sk{c}3"


HEM = (1.3, 3.3, 2.0, 4.1, 1.6, 2.9)


def long_dress(t):
    """From her waist to the air over the ground, in folds that grow as they fall, ending in points."""
    n, rows = 40, []
    for i, (y, r) in enumerate(DRESS):
        row = []
        for k in range(n + 1):
            a = 360 * k / n
            deep = min(i / 7, 1.0) * 0.12
            fold = 1 + deep * math.sin(math.radians(a * 9) + 1.6) + 0.02 * math.sin(math.radians(a * 2))
            low = HEM[k % n % len(HEM)] if i == len(DRESS) - 1 else y
            row.append(round_dress(a, low, r * fold))
        rows.append(row)
    ways = [(25.4 - y) / 23.6 for y, _ in DRESS]
    ways[-1] = 1.0
    t.sheet(rows, "dress", lambda i, k: skirt_part(DRESS[i][0], 360 * k / n), "lining", ways=ways, thick=0.14,
            out=[(0, y, MIDZ) for y in range(1, 27, 2)])


def tatters(t):
    """Wisps that trail from the hem, pale as fog."""
    for k in range(18):
        a = 360 * (k + 0.35) / 18
        y = 3.6 + 1.4 * math.sin(k * 2.7)
        r = radius(y) * 1.02
        start = round_dress(a, y, r)
        side = np.array([math.cos(math.radians(a)), 0.0, -math.sin(math.radians(a))])
        out = unit((start[0], 0.0, start[2] - MIDZ))
        low = max(y - 3.0 - 0.8 * math.sin(k * 1.9), 0.35)
        points = [start, start + out * 0.8 + side * 0.45 + (0, (low - y) * 0.45, 0),
                  np.array([start[0], low, start[2]]) + out * 1.5 - side * 0.5]
        t.group += 1
        t.cord(points, [0.42, 0.28, 0.02], 4, "fog", skirt_part(3.0, a), flat=0.3, smooth=6, side=tuple(out),
               tip=True)


def sleeves(t):
    """Wide ones that open at the wrist and hang low under it."""
    n = 14
    for s, side in (("L", 1), ("R", -1)):
        elbow, wrist = ELBOW * (side, 1, 1), WRIST * (side, 1, 1)
        way = unit(wrist - elbow)
        u = unit(np.cross(way, (0.0, 0.0, 1.0)))
        v = np.cross(way, u)
        length = float(np.linalg.norm(wrist - elbow))
        stops = [(-0.12, 1.05, 0.0), (0.2, 1.30, 0.3), (0.5, 1.55, 1.2), (0.74, 1.95, 2.6), (0.93, 2.35, 3.9)]
        rows, parts = [], []
        for f, r, drop in stops:
            middle = elbow + way * length * f
            row, names = [], []
            for k in range(n + 1):
                b = 2 * math.pi * k / n
                out = u * math.cos(b) + v * math.sin(b)
                low = max(0.0, -out[1])
                row.append(middle + out * r + np.array([0.0, -drop * low ** 2, 0.0]))
                names.append("hang" + s if drop > 1.0 and low > 0.45 else FRAME.arm_part(s, middle * (side, 1, 1)))
            rows.append(row)
            parts.append(names)
        t.sheet(rows, "sleeve", lambda i, k: parts[i][k], "lining", ways=[0.0, 0.3, 0.55, 0.78, 1.0], thick=0.16,
                out=[elbow + way * length * f for f in (0.0, 0.3, 0.6, 0.9)])


CAPE = [(33.0, 1.35, 1.45), (31.9, 3.2, 2.25), (30.8, 4.7, 2.75), (29.4, 6.0, 3.15), (27.9, 6.7, 3.4)]


def cape_part(p):
    s = "L" if p[0] > 0 else "R"
    if abs(p[0]) > 3.0 and p[1] < 31.2:
        return f"arm{s}~0.33" if p[1] > 29.0 else f"arm{s}~0.67"
    return FRAME.back_part(min(float(p[1]), 31.0))


def cape(t):
    """Short, over her shoulders: the night sky."""
    n, rows = 26, []
    for i, (y, rx, rz) in enumerate(CAPE):
        row = []
        for k in range(n + 1):
            a = math.radians(7 + 346 * k / n)
            fold = 1 + 0.025 * i * math.sin(k * 2.2)
            low = y + (0.55 if i == len(CAPE) - 1 and k % 2 else 0.0)
            row.append(np.array([math.sin(a) * rx * fold, low, -0.55 + math.cos(a) * rz * fold]))
        rows.append(row)
    t.sheet(rows, "cape", lambda i, k: cape_part(rows[i][k]), "lining", thick=0.14,
            out=[(0, y, -0.55) for y in (27, 29, 31, 33)])
    t.group += 1                        # its clasp, a star
    for way in ((1.0, 0.0, 0.0), (0.0, 1.0, 0.0)):
        star_piece(t, np.array((0.0, 31.9, 1.85)), np.array(way), 0.75 if way[0] else 0.95, "chest")


def star_piece(t, at, way, long, joint, wide=0.26):
    t.group += 1
    t.cord([at - way * long, at - way * long * 0.25, at, at + way * long * 0.25, at + way * long],
           [0.0, wide * 0.55, wide, wide * 0.55, 0.0], 4, "bright", joint)


# The veil: at a height, how far round from the front it opens, and how wide, deep before and deep behind it is
VEIL_AT = [(41.9, 0, 0.15, 0.15, 0.15), (41.45, 0, 1.55, 1.65, 1.95), (40.4, 0, 2.65, 2.85, 3.15),
           (39.1, 0, 3.05, 3.35, 3.5), (38.5, 28, 3.1, 3.4, 3.55), (37.2, 44, 3.2, 3.4, 3.65),
           (35.6, 49, 3.3, 3.4, 3.75), (33.9, 46, 3.45, 3.45, 3.85), (32.4, 42, 4.1, 3.4, 4.0),
           (31.0, 40, 5.45, 3.55, 4.3)]
LOW = [(31.0, 40, 5.45, 3.55, 4.3), (29.0, 36, 6.45, 4.0, 4.8), (27.0, 37, 7.0, 4.25, 5.3),
       (25.0, 42, 7.0, 4.3, 5.6), (22.0, 44, 6.8, 4.4, 5.8)]
# where its hem is, round from the front
HEM_AT = ((0, 25.0), (40, 25.0), (70, 27.4), (105, 27.0), (140, 24.0), (180, 22.8), (220, 24.0), (255, 27.0),
          (290, 27.4), (320, 25.0), (360, 25.0))
TORN = (0.0, 1.5, 0.3, 2.0, 0.6, 1.1)


def veil_point(y, c):
    """A point of the veil at a height, c of the way round from one front edge to the other."""
    table = VEIL_AT if y >= 31.0 else LOW
    ys = [r[0] for r in table][::-1]
    edge, rx, rf, rb = (float(np.interp(y, ys, [r[k] for r in table][::-1])) for k in (1, 2, 3, 4))
    a = math.radians(edge + (360 - 2 * edge) * c)
    deep = rf if math.cos(a) > 0 else rb
    fold = 1 + 0.05 * math.sin(c * 2 * math.pi * 11) * min(max((34.0 - y) / 5, 0), 1)
    return np.array([math.sin(a) * rx * fold, y, -0.5 + math.cos(a) * deep * fold])


def veil_part(y, c, k, n):
    a = 40 + 280 * c
    if y >= 33.3:
        if (k <= 2 or k >= n - 2) and y <= 38.6:
            return "flapL" if c < 0.5 else "flapR"
        return "veil"
    if y >= 31.8:
        return "veilmid"
    if y >= 29.4:
        return "drape"
    name = "vfl" if a < 75 else "vl" if a < 130 else "vb" if a < 230 else "vr" if a < 285 else "vfr"
    if name in ("vfl", "vfr"):
        return name + ("1~0.5" if y > 28.0 else "1")
    return name + ("1~0.5" if y > 28.6 else "1" if y > 27.2 else "2~0.5" if y > 26.0 else "2")


def the_veil(t):
    """From the crown of her head to her waist, open before her face; its hem torn."""
    n, cols = 32, []
    steps = (0.2, 0.42, 0.64, 0.84, 1.0)
    for k in range(n + 1):
        c = k / n
        a, hem = zip(*HEM_AT)
        low = float(np.interp(40 + 280 * c, a, hem)) + TORN[k % len(TORN)] * (0 < k < n)
        ys = [r[0] for r in VEIL_AT] + [31.0 + (low - 31.0) * f for f in steps]
        cols.append([(veil_point(y, c), y) for y in ys])
    rows = [[col[i][0] for col in cols] for i in range(len(cols[0]))]
    upper = len(VEIL_AT)
    ways = [0.04 * i for i in range(upper)] + [0.04 * (upper - 1) + (1 - 0.04 * (upper - 1)) * f for f in steps]
    t.sheet(rows, "veil", lambda i, k: veil_part(cols[k][i][1], k / n, k, n), "veilin", ways=ways, thick=0.1,
            out=[(0, y, -0.5) for y in range(20, 42, 2)])


def circlet(t):
    """A band of silver round her brow over the veil, a star at its front and a bead at each side."""
    points = []
    for k in range(29):
        a = 2 * math.pi * k / 28
        y = 39.15 - 0.3 * max(0.0, math.cos(a))
        points.append((math.sin(a) * 3.2, y, -0.5 + math.cos(a) * (3.5 if math.cos(a) > 0 else 3.66)))
    t.group += 1
    t.cord(points, [0.24] * 29, 5, "silver", "veil")
    at = np.array((0.0, 38.95, 3.25))
    star_piece(t, at, np.array((1.0, 0.0, 0.0)), 1.05, "veil", 0.3)
    star_piece(t, at, np.array((0.0, 1.0, 0.0)), 1.45, "veil", 0.3)
    for side in (1, -1):
        t.group += 1
        t.turned((3.12 * side, 39.1, -0.5), (side, 0, 0), [(-0.1, 0.5), (0.22, 0.42), (0.36, 0.02)], 8, "bright",
                 "veil")


def wisps(t):
    """Two long strands of white hair that come out by her cheeks."""
    for side in (1, -1):
        for points, r in (([(1.6, 38.6, 1.8), (2.35, 36.6, 1.85), (2.2, 34.6, 1.95), (2.6, 33.0, 2.5),
                            (2.35, 31.5, 2.75)], 0.34),
                          ([(1.9, 38.4, 1.2), (2.55, 35.8, 1.2), (2.7, 34.0, 1.3), (3.0, 32.8, 1.7)], 0.25)):
            t.group += 1
            t.cord([np.array(p) * (side, 1, 1) for p in points],
                   [r * f for f in (0.8, 1.0, 0.85, 0.6, 0.05)[-len(points):]], 5, "hair", "head", flat=0.6,
                   smooth=9, tip=True)


def compass(t):
    """A round silver compass on a chain round her neck; its needle is a part of its own."""
    for side in (1, -1):
        t.group += 1
        t.cord([(1.15 * side, 33.0, 0.4), (1.3 * side, 31.6, 2.0), (0.9 * side, 30.2, 2.65),
                (0.15 * side, 29.15, 3.15)], [0.13] * 4, 4, "silver", "chest", smooth=9)
    c = COMPASS
    z = (0.0, 0.0, 1.0)
    t.group += 1
    t.turned(c, z, [(-0.35, 0.05), (-0.3, 1.2), (0.05, 1.5), (0.28, 1.45), (0.3, 1.18), (0.12, 1.12)], 16, "silver",
             "compass")
    t.group += 1
    t.disc(c + (0, 0, 0.16), z, 1.16, 16, "dial", "compass")
    t.group += 1
    t.turned(c + (0, 1.45, 0), (0, 1, 0), [(0.0, 0.3), (0.25, 0.36), (0.5, 0.2), (0.55, 0.02)], 7, "silver",
             "compass")
    n = c + (0.0, 0.0, 0.35)
    for way, colour in ((1, "ink"), (-1, "bright")):
        t.group += 1
        t.cord([n, n + (0, 0.35 * way, 0.02), n + (0, 1.05 * way, 0)], [0.16, 0.2, 0.0], 4, colour, "needle",
               flat=0.45, side=(0, 0, 1), tip=True)
    t.group += 1
    t.turned(n, z, [(-0.1, 0.22), (0.14, 0.18), (0.2, 0.02)], 8, "silver", "needle")


def ring_on_her_finger(t):
    """A silver ring with a blue-white stone on the finger that goes to her lips."""
    at = held((0.69, 2.75, -0.01), 1)
    r = hand_at_rest(ELBOW, WRIST, 1)
    t.group += 1
    t.turned(at, r[:, 1], [(-0.22, 0.30), (-0.16, 0.42), (0.16, 0.42), (0.22, 0.30)], 9, "silver", "hushL")
    t.group += 1
    t.turned(at - r[:, 2] * -0.36, r[:, 2], [(-0.05, 0.24), (0.2, 0.18), (0.3, 0.02)], 7, "glass", "hushL",
             around=1.0)


def staff(t):
    t.group += 1
    t.cord([along(FOOT), along(-8.0), along(4.0), along(TOP - 1.0)], [0.40, 0.46, 0.46, 0.42], 8, "wood", "staff")
    t.group += 1
    t.turned(along(FOOT - 2.2), TUBE, [(0.0, 0.02), (0.1, 0.12), (1.6, 0.5), (1.9, 0.66), (2.5, 0.66), (2.7, 0.42)],
             8, "silver", "staff")
    for s in (-3.4, 3.4, 10.5, HOOK):
        t.group += 1
        t.turned(along(s), TUBE, [(-0.4, 0.45), (-0.3, 0.68), (0.3, 0.68), (0.4, 0.45)], 8, "silver", "staff")
    t.group += 1                        # the cup that holds the astrolabe
    t.turned(along(TOP - 1.4), TUBE, [(0.0, 0.45), (0.3, 0.8), (0.8, 0.55), (1.2, 1.05), (1.55, 0.9), (1.6, 0.02)],
             10, "silver", "staff")
    t.group += 1                        # the hook for her lantern
    t.cord([along(HOOK - 0.6), along(HOOK + 1.2) + OUT * 1.4, along(HOOK + 1.3) + OUT * 2.6, LANTERN + TUBE * 0.1],
           [0.26, 0.24, 0.2, 0.16], 5, "silver", "staff", smooth=10)


def torus(t, u, v, r, thick, joint, beads):
    """A ring of the astrolabe in the plane of u and v, with beads on it so that its turning shows."""
    t.group += 1
    t.cord([ASTRO + (u * math.cos(a) + v * math.sin(a)) * r for a in np.linspace(0, 2 * math.pi, 27)],
           [thick] * 27, 5, "silver", joint, flat=0.7, side=tuple(np.cross(u, v)))
    for k in range(beads):
        a = 2 * math.pi * (k + 0.25) / beads
        way = u * math.cos(a) + v * math.sin(a)
        t.group += 1
        t.turned(ASTRO + way * r, way, [(-0.45, 0.05), (-0.2, thick * 1.7), (0.2, thick * 1.7), (0.45, 0.05)], 6,
                 "bright", joint)


def astrolabe(t):
    """Three thin rings one in the other, and a star in the middle."""
    torus(t, TUBE, OUT, 4.2, 0.30, "ring1", 4)
    torus(t, OUT, AHEAD, 3.15, 0.25, "ring2", 3)
    torus(t, TUBE, AHEAD, 2.15, 0.21, "ring3", 2)
    for way, long in ((TUBE, 1.45), (OUT, 1.1), (AHEAD, 1.1)):
        star_piece(t, ASTRO, way, long, "astro", 0.34)


def lantern(t):
    """The ship's silver lantern, which is not hers."""
    x, top, z = LANTERN
    down = (0.0, -1.0, 0.0)
    for high, profile, patch, around in (
            (-0.05, [(0.0, 0.02), (0.05, 0.36), (0.3, 0.48), (0.65, 1.15), (0.83, 1.22),
                (0.88, 0.94)], "silver", 2.0),
            (0.78, [(0.0, 0.8), (0.26, 0.96), (1.5, 0.96), (1.76, 0.8)], "glass", 1.0),
            (2.5, [(0.0, 0.92), (0.05, 1.22), (0.4, 1.22), (0.5, 0.98), (0.8, 0.3), (0.95, 0.02)], "silver", 2.0)):
        t.group += 1
        t.turned((x, top - high, z), down, profile, 8, patch, "lantern", around=around)
    for k in range(4):
        a = math.pi / 4 + math.pi / 2 * k
        q = np.array([math.sin(a) * 1.04, 0, math.cos(a) * 1.04])
        t.group += 1
        t.cord([np.array((x, top - 0.7, z)) + q, np.array((x, top - 2.65, z)) + q], [0.11, 0.11], 4, "silver",
               "lantern")


def mouths(t):
    """Her mouth as it opens at her end, and her smile; hush_moves.py sizes them away when they are not there."""
    t.group += 1
    t.cord([LIPPED + p for p in np.array([(-0.55, 0.0, -0.22), (0.0, -0.05, 0.06), (0.55, 0.0, -0.22)])],
           [0.06, 0.36, 0.06], 8, "lip", "mouth", flat=0.55, side=(0, 0, 1), smooth=7)
    t.group += 1
    t.cord([LIPPED + p for p in np.array([(-0.36, 0.0, 0.0), (0.0, -0.05, 0.28), (0.36, 0.0, 0.0)])],
           [0.03, 0.22, 0.03], 7, "ink", "mouth", flat=0.55, side=(0, 0, 1), smooth=7)
    t.group += 1
    t.cord([LIPPED + p for p in np.array([(-1.05, 0.55, -0.55), (-0.6, 0.12, -0.12), (0.0, -0.02, 0.06),
                                           (0.6, 0.12, -0.12), (1.05, 0.55, -0.55)])],
           [0.02, 0.06, 0.08, 0.06, 0.02], 5, "lip", "smile", smooth=11)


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
    table = noise(256, 256, 8, 8, 95)
    coats = {n: COATS[n](spots, table) for n, spots in sheet.spots.items()}
    return {"hu_skin": sheet.picture(coats), "hu_gear": opaque(np.clip(PATCHES.lay(PAINTS), 0, 1), mipmaps=True),
            "hu_moon": coloured(0.62, 0.74, 1.0)}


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
    wear(rig, skin_flat, shape, hangs, placed, Paint("hu_skin", lit=1.0), under, SIDES)
    things = Things(PATCHES)
    dress(things)
    lay(rig, things, under, Paint("hu_gear", lit=1.0))
    light = {"moon": Paint("hu_moon", blend="light")}
    rig.root.add(under)                 # what she is seen through comes last
    rig.root.add(shine(rig, "lamplight", "lantern", [(LANTERN + (0, -1.7, 0), 3.0, "moon", "glow")], light))
    rig.root.add(shine(rig, "starlight", "astro", [(ASTRO, 2.0, "moon", "star")], light))
    rig.root.add(Part("aim", np.array(AIM)))
    small(rig.root)
    return rig
