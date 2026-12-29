"""Cinder Moll: her skin and clothes painted, her hair of flames, goggles, burnt coat, lantern and gun, on her bones."""

import math

import numpy as np

import moll_shape as shape
from moll_shape import ELBOW, EYE, FRAME, HANDLE, KNEE, SHOULDER, WRIST
from people import HALF, small      # noqa: I001  (it finds the folder of the next)
from bones import Rig, hand_at_rest, unit
from gear import Patches, Things, curve, lay, step_of, wear
from paint import Sheet, mix, noise, opaque, smooth, tone
from pearl_file import Paint, Part
from pearl_textures import light_at, lights
from trims import across, gold, plain, slab, wood

SKIN, GEAR = 512, 512
AIM = (0.0, 22.0, 2.0)
HAND = 1.12         # her gloves, against their clay
UP, REACH = 1.75, 9.8       # how far the barrel lies over her fist, and how far before it its mouth is
BREECH = -2.0       # where the fuse goes into it
LANTERN = np.array([5.0, 17.6, 1.6])
ASKED = {"SPARK": "sparkle"}     # in enemies.lua: the part her program shows and hides

FLAMES = {          # the bundles of her hair: (where each begins, where its outer half begins, what it hangs from)
    "crest": ((0.0, 36.0, -0.2), (0.0, 39.6, -1.7)), "mane": ((0.0, 33.6, -3.4), (0.0, 34.6, -7.2)),
    "waveL": ((2.6, 33.8, -1.2), (5.4, 35.4, -2.8)), "waveR": ((-2.6, 33.8, -1.2), (-5.4, 35.4, -2.8)),
}
TAILS = {"tailL": ((3.6, 15.8, 0.4), (4.4, 11.2, 0.6)), "tailR": ((-3.6, 15.8, 0.4), (-4.4, 11.2, 0.6)),
         "tailB": ((0.0, 15.8, -2.8), (0.0, 11.2, -3.6))}


def joints():
    out = FRAME.joints()
    for name, (root, half) in FLAMES.items():
        out[name + "1"] = ("head", root, HALF)
        out[name + "2"] = (name + "1", half, HALF)
    for name, (root, half) in TAILS.items():
        out[name + "1"] = ("pelvis", root, HALF)
        out[name + "2"] = (name + "1", half, HALF)
    out["lantern"] = ("pelvis", tuple(LANTERN), ())
    out["gun"] = ("handR", tuple(on_gun(0, 0)), ())
    out["fuse"] = ("gun", tuple(on_gun(UP + 1.7, BREECH)), HALF)
    out["spark"] = ("fuse", tuple(FUSE_END), ())
    out["bomb"] = ("handL", tuple(FRAME.held((0.0, 2.3, -1.7), 1, HAND)), ())
    out["satchel"] = ("pelvis", (-3.9, 17.4, -1.2), ())
    return out


def on_gun(up, ahead, side=0.0):
    """A point of her gun at rest: over her fist, along its barrel, and to its side."""
    r = hand_at_rest(ELBOW, WRIST, -1)
    return FRAME.held(HANDLE, -1, HAND) - r[:, 0] * up + r[:, 1] * ahead + r[:, 2] * side


FUSE = [on_gun(UP + 1.5, BREECH), on_gun(UP + 2.7, BREECH - 0.3), on_gun(UP + 3.2, BREECH - 1.6),
        on_gun(UP + 2.4, BREECH - 2.9), on_gun(UP + 0.9, BREECH - 3.6)]
FUSE_END = FUSE[-1]
MUZZLE = on_gun(UP, REACH)

# --- her skin, her shirt, her breeches and her boots ----------------------------------------------


def hangs(name, side, p):
    """The parts the corners of a piece hang on."""
    s = "L" if side > 0 else "R"
    if name in ("fist", "hand"):
        return ["hand" + s if q[1] > -0.3 else f"hand{s}~0.5" if q[1] > -1.3 else "fore" + s for q in p]
    if name != "body":
        return ["head"] * len(p)
    out, near = [], nearest(p)
    for q, what in zip(p, near):
        if what in ("sleeve", "arm", "glove") and q[0] > 3.0:
            out.append(FRAME.arm_part(s, q))
        elif what in ("pants", "boot", "toe") and q[1] < 17.6:
            out.append(FRAME.leg_part(s, q))
        else:
            out.append(FRAME.back_part(q[1]))
    return out


STUFFS = ("shirt", "sleeve", "arm", "glove", "pants", "boot", "toe", "skin")


def nearest(p):
    return [STUFFS[k] for k in CLAY.nearest(p, STUFFS)]


def placed(name, side, p, n):
    if name not in ("fist", "hand"):
        return p, n
    r = hand_at_rest(ELBOW, WRIST, side)
    return p * HAND @ r.T + WRIST * (side, 1, 1), n @ r.T


FLESH = tone(0.52, 0.25, 0.20), tone(0.93, 0.66, 0.50), tone(1.0, 0.86, 0.72)
LINEN = tone(0.42, 0.32, 0.29), tone(0.78, 0.68, 0.54), tone(0.96, 0.89, 0.76)
HIDE = tone(0.10, 0.05, 0.045), tone(0.34, 0.18, 0.11), tone(0.62, 0.38, 0.22)
CORSET = tone(0.09, 0.05, 0.06), tone(0.26, 0.15, 0.13), tone(0.50, 0.32, 0.24)
BREECHES = tone(0.05, 0.06, 0.10), tone(0.16, 0.20, 0.29), tone(0.33, 0.40, 0.50)
LEATHER_BOOT = tone(0.045, 0.035, 0.04), tone(0.17, 0.12, 0.11), tone(0.44, 0.34, 0.28)
BRASS = tone(0.34, 0.17, 0.06), tone(0.78, 0.52, 0.20), tone(1.0, 0.88, 0.56)
SOOT, INK = tone(0.10, 0.08, 0.10), tone(0.08, 0.05, 0.07)
FIRE = [(0.0, tone(0.34, 0.045, 0.05)), (0.30, tone(0.78, 0.13, 0.05)), (0.58, tone(0.98, 0.38, 0.06)),
        (0.82, tone(1.0, 0.70, 0.16)), (1.0, tone(1.0, 0.95, 0.55))]


def fire(t):
    """The colours of her hair from its root, 0, to the tips, 1."""
    out = np.zeros((*np.shape(t), 3)) + FIRE[0][1]
    for (a, _), (b, c) in zip(FIRE, FIRE[1:]):
        out = mix(out, c, smooth(a, b, t))
    return out


def stuff(spots, table, colours, grain=0.2, size=9.0, up=0.22):
    dark, middle, light = colours
    lit = np.clip(0.08 + 0.80 * spots.open ** 1.25 + up * spots.way[:, 1] + grain * (spots.cloth(table, size) - 0.5), 0, 1)
    out = mix(mix(dark, middle, smooth(0.05, 0.6, lit)), light, 0.85 * smooth(0.58, 1.0, lit))
    return out * (0.62 + 0.38 * smooth(0.1, 0.8, spots.near))[:, None]


def smudged(out, spots, table, much):
    """Soot, where a hand has wiped it."""
    blot = smooth(0.56, 0.74, spots.cloth(table, 14.0, 3)) * (0.6 + 0.4 * spots.cloth(table, 4.0, 5)) * much
    return mix(out, out * (0.42, 0.38, 0.42), blot)


def paint_body(spots, table):
    p = spots.at
    near = np.array(nearest(p))
    coats = {"shirt": smudged(stuff(spots, table, LINEN), spots, table, 0.5), "skin": stuff(spots, table, FLESH, 0.1),
             "arm": smudged(stuff(spots, table, FLESH, 0.1), spots, table, 0.7),
             "glove": stuff(spots, table, HIDE, 0.3), "pants": breeches(spots, table),
             "boot": stuff(spots, table, LEATHER_BOOT, 0.35), "toe": stuff(spots, table, BRASS, 0.1, up=0.4)}
    coats["sleeve"] = coats["shirt"]
    out = np.zeros((len(p), 3))
    for name, coat in coats.items():
        out = np.where((near == name)[:, None], coat, out)
    laced = (near == "shirt") & (p[:, 1] < 23.3 - 0.35 * np.abs(p[:, 0] - 1.6))
    out = np.where(laced[:, None], corset(spots, table), out)
    # the seam and the turned top of a boot, its strap and the sole
    boot = near == "boot"
    a = np.arctan2(p[:, 0] - 2.9, p[:, 2] - 0.1)
    out = mix(out, out * 0.45, boot * smooth(0.10, 0.03, np.abs(np.abs(a) - 1.5)) * (p[:, 1] > 3.4) * (p[:, 1] < 8.0))
    out = mix(out, stuff(spots, table, HIDE), boot * smooth(8.0, 8.2, p[:, 1]))
    strap = boot * smooth(0.34, 0.26, np.abs(p[:, 1] - 4.3 - 0.25 * np.cos(a)))
    out = mix(out, HIDE[1], strap)
    out = mix(out, BRASS[1], strap * smooth(0.42, 0.34, np.abs(a - 0.5)))
    return mix(out, tone(0.05, 0.035, 0.03), smooth(0.62, 0.52, p[:, 1]) * np.isin(near, ("boot", "toe")))


def breeches(spots, table):
    """Slate blue, with a stripe of the old ship's uniform down the side and a patch on one knee."""
    p, out = spots.at, stuff(spots, table, BREECHES, 0.25, 10.0)
    a = np.degrees(np.arctan2(p[:, 0] - 2.4, p[:, 2] - 0.2))
    out = mix(out, out * 0.2 + tone(0.62, 0.20, 0.12) * 0.8, smooth(10, 7, np.abs(a - 88)) * (p[:, 1] < 16.6))
    q = np.maximum(np.abs(a - 8) / 26, np.abs(p[:, 1] - 11.4) / 1.35)
    out = mix(out, stuff(spots, table, CORSET), smooth(1.0, 0.95, q))
    return mix(out, tone(0.86, 0.78, 0.62), 0.8 * smooth(0.05, 0.02, np.abs(q - 0.86)) * (np.sin(a * 0.9) > 0))


def corset(spots, table):
    """Of leather, laced before with a cord."""
    p, out = spots.at, stuff(spots, table, CORSET, 0.3)
    x, y = p[:, 0], p[:, 1]
    front = smooth(0.4, 1.0, p[:, 2])
    out = mix(out, out * 0.35, front * smooth(0.55, 0.45, x))
    cross = np.abs(((y - 18.0) / 0.95 + x * 1.1) % 1 - 0.5)
    out = mix(out, tone(0.86, 0.74, 0.52), front * (x < 0.62) * smooth(0.13, 0.07, cross))
    out = mix(out, BRASS[1], front * smooth(0.16, 0.10, np.hypot(x - 0.72, ((y - 18.0) % 0.95 - 0.47) * 1.0)))
    out = mix(out, out * 1.5, 0.5 * smooth(0.10, 0.04, np.abs(np.abs(x - 1.9) - 0.0)) * (p[:, 2] > 0))
    return mix(out, HIDE[2], smooth(0.18, 0.08, np.abs(y - 23.15 + 0.35 * np.abs(x - 1.6))))


def paint_head(spots, table):
    """Freckles, soot round the goggles, brows drawn up, and a grin that shows her teeth."""
    out, p = stuff(spots, table, FLESH, 0.08, 12.0), spots.at
    x, y, z = p[:, 0], p[:, 1], p[:, 2]
    front = smooth(0.8, 1.7, z)
    cheek = np.hypot((x - 1.75) / 0.85, (y - 30.75) / 0.55)
    out = mix(out, out * (1.02, 0.70, 0.62), 0.6 * smooth(1.0, 0.1, cheek) * front)
    rng = np.random.default_rng(31)
    for _ in range(16):
        fx, fy = rng.uniform(0.1, 2.0), rng.uniform(30.6, 31.3)
        out = mix(out, out * (0.72, 0.52, 0.42), 0.8 * smooth(0.075, 0.03, np.hypot(x - fx, y - fy)) * front)
    ring = np.hypot(x - EYE[0], y - EYE[1])
    out = mix(out, out * (0.40, 0.34, 0.38), 0.7 * smooth(1.75, 1.05, ring) * front)
    mouth = 30.02 + 0.16 * x * x                # it goes up at its corners
    half = 0.40 * np.clip(1 - (x / 1.42) ** 2, 0, 1) ** 0.6
    open_to = smooth(0.0, 0.07, half - np.abs(y - mouth)) * (x < 1.42) * front * smooth(1.8, 2.2, z)
    lip = smooth(0.24, 0.10, np.abs(np.abs(y - mouth) - half - 0.08)) * (x < 1.5) * front * smooth(1.7, 2.1, z)
    out = mix(out, tone(0.62, 0.20, 0.18), 0.65 * lip)
    teeth = mix(tone(0.72, 0.62, 0.52), tone(1.0, 0.98, 0.90), smooth(-0.35, 0.05, y - mouth))
    teeth = mix(teeth, INK, 0.75 * smooth(0.05, 0.02, np.abs((x / 0.42) % 1 - 0.5) * 0.42))
    teeth = mix(teeth, INK, 0.9 * smooth(0.06, 0.03, np.abs(y - mouth + 0.12)))
    teeth = mix(teeth, BRASS[1], (np.abs(x - 0.63) < 0.18) * (y > mouth - 0.12) * 1.0)     # and one of brass
    out = mix(out, teeth, open_to)
    edge = smooth(0.09, 0.03, np.abs(np.abs(y - mouth) - half)) * (x < 1.46) * front * smooth(1.8, 2.2, z)
    out = mix(out, INK, 0.85 * edge)
    brow = 33.35 + 0.42 * x - 0.13 * x * x      # over the goggles, one end up
    return mix(out, fire(0.10 + 0.2 * smooth(0.3, 2.0, x)), smooth(0.30, 0.18, np.abs(y - brow)) * smooth(0.35, 0.5, x)
               * smooth(2.35, 2.1, x) * front)


def paint_cap(spots, table):
    p, n = spots.at, len(table)
    a = np.arctan2(p[:, 0], p[:, 1] - 31.0)
    back = p[:, 2] * 0.7 - p[:, 1] * 0.3 + 40
    strand = table[np.floor(back).astype(int) % n, np.floor(a / math.pi * 80).astype(int) % n]
    out = fire(np.clip(0.52 * strand - 0.10 + 0.16 * spots.open + 0.10 * smooth(33.0, 36.5, p[:, 1]), 0, 0.7))
    return out * (0.45 + 0.55 * smooth(0.05, 0.7, spots.near))[:, None]


def paint_glove(spots, table):
    return stuff(spots, table, HIDE, 0.3)


COATS = {"body": paint_body, "head": paint_head, "cap": paint_cap, "fist": paint_glove, "hand": paint_glove}
CLAY = shape.body()

# --- leather, brass and flames --------------------------------------------------------------------


def flame(h, w):
    """A lock of her hair, from its root to its tip."""
    y, x = across(h, w)
    fine = noise(h, w, 3, 30, 11)
    t = np.clip(y * 1.02 + 0.22 * (fine - 0.5) + 0.10 * np.sin(x * math.pi) - 0.05, 0, 1)
    return fire(t) * (0.78 + 0.28 * noise(h, w, 2, 22, 12))[..., None]


def coat(h, w):
    """Oxblood leather, worn at its folds and burnt at its hem; x goes round her, y down."""
    y, x = across(h, w)
    grain = noise(h, w, 12, 24, 21)
    out = mix(tone(0.30, 0.055, 0.06), tone(0.56, 0.13, 0.10), np.clip(0.35 + 0.8 * (grain - 0.4), 0, 1))
    folds = np.sin(x * 34 + 2.6 * noise(h, w, 3, 5, 22)) * smooth(0.40, 0.75, y)
    out = out * (1 + 0.24 * folds)[..., None]
    out = mix(out, tone(0.80, 0.36, 0.22), 0.45 * smooth(0.66, 0.85, noise(h, w, 20, 40, 23)))
    seam = np.minimum(np.abs(x - 0.5), np.minimum(np.abs(x - 0.27), np.abs(x - 0.73)))
    out = mix(out, out * 0.4, smooth(0.007, 0.002, seam))
    burnt = y + 0.12 * (noise(h, w, 5, 14, 24) - 0.5) + 0.05 * (grain - 0.5)
    out = mix(out, tone(0.075, 0.05, 0.055), smooth(0.80, 0.93, burnt))
    ember = smooth(0.018, 0.004, np.abs(burnt - 0.915)) * smooth(0.45, 0.6, noise(h, w, 9, 40, 25))
    out = mix(out, tone(1.0, 0.46, 0.10), ember)
    trim = smooth(0.018, 0.012, np.minimum(x, 1 - x)) * smooth(0.90, 0.84, burnt)
    return mix(out, tone(0.84, 0.60, 0.28), trim)


def lining(h, w):
    y, x = across(h, w)
    out = mix(tone(0.60, 0.34, 0.16), tone(0.20, 0.07, 0.06), y) * (0.86 + 0.26 * noise(h, w, 4, 14, 26))[..., None]
    return mix(out, tone(0.07, 0.05, 0.05), smooth(0.82, 0.95, y))


def leather(h, w):
    y, x = across(h, w)
    out = mix(HIDE[0], HIDE[1], 0.45 + 0.75 * noise(h, w, 8, 24, 31) * np.sin(np.clip(y, 0.04, 0.96) * math.pi) ** 0.5)
    stitch = smooth(0.05, 0.03, np.abs(np.minimum(y, 1 - y) - 0.14)) * (np.sin(x * 150) > 0)
    return mix(out, tone(0.86, 0.72, 0.48), 0.8 * stitch)


def iron(h, w):
    y, x = across(h, w)
    out = mix(tone(0.045, 0.05, 0.065), tone(0.24, 0.25, 0.29), np.sin(np.clip(y, 0, 1) * math.pi) ** 2)
    return mix(out, tone(0.66, 0.68, 0.74), 0.6 * smooth(0.10, 0.0, np.abs(y - 0.34))) * \
        (0.86 + 0.24 * noise(h, w, 10, 10, 32))[..., None]


def bronze(h, w):
    """Her gun's barrel: y from its breech to its mouth, x round it, green where nobody has polished it."""
    y, x = across(h, w)
    round_it = 0.5 + 0.5 * np.cos((x - 0.3) * 2 * math.pi)
    out = mix(tone(0.26, 0.12, 0.05), tone(0.80, 0.50, 0.20), round_it)
    out = mix(out, tone(1.0, 0.86, 0.55), smooth(0.86, 1.0, round_it))
    out = mix(out, tone(0.22, 0.46, 0.40), 0.55 * smooth(0.60, 0.74, noise(h, w, 9, 7, 33)))
    return mix(out, tone(0.07, 0.05, 0.05), 0.85 * smooth(0.90, 1.0, y + 0.1 * (noise(h, w, 5, 12, 34) - 0.5)))


def lens(h, w):
    """Amber glass: dark round its rim, a gleam across it, and her eye behind, narrowed."""
    y, x = across(h, w)
    q = np.hypot(x - 0.5, y - 0.5) * 2
    out = mix(tone(1.0, 0.78, 0.24), tone(0.72, 0.24, 0.05), smooth(0.25, 0.95, q))
    lid = y - 0.40 - 0.10 * (x - 0.5)
    out = mix(out, tone(0.50, 0.15, 0.05), 0.75 * smooth(0.02, -0.06, lid))
    pupil = np.hypot((x - 0.5) / 0.85, y - 0.53) / 0.19
    out = mix(out, tone(0.20, 0.05, 0.04), smooth(1.1, 0.9, pupil) * smooth(-0.02, 0.02, lid))
    slash = np.abs((x - 0.5) + (y - 0.5) * 0.8 + 0.20)
    out = mix(out, tone(1.0, 0.98, 0.86), 0.85 * smooth(0.085, 0.05, slash) * smooth(0.86, 0.74, q))
    out = mix(out, tone(1.0, 0.98, 0.86), 0.7 * smooth(0.03, 0.015, np.abs(slash - 0.14)) * smooth(0.80, 0.7, q))
    return mix(out, INK, smooth(0.93, 1.0, q))


def rope(h, w):
    y, x = across(h, w)
    turn = (x * 1.0 + y * 12) % 1
    out = mix(tone(0.34, 0.25, 0.16), tone(0.88, 0.76, 0.54), np.sin(turn * math.pi) ** 0.7)
    return mix(out, tone(0.10, 0.07, 0.06), smooth(0.84, 0.94, y))


def glass(h, w):
    """The red pane of her lantern, with a flame in the middle."""
    y, x = across(h, w)
    out = mix(tone(0.62, 0.02, 0.03), tone(1.0, 0.16, 0.06), np.sin(np.clip(y, 0, 1) * math.pi))
    q = np.hypot((((x * 4) % 1) - 0.5) / 0.30, (y - 0.55) / 0.34)
    out = mix(out, tone(1.0, 0.92, 0.62), smooth(1.0, 0.3, q))
    return mix(out, tone(0.08, 0.05, 0.06), smooth(0.08, 0.05, np.abs(((x * 4) % 1) - 0.0)) + smooth(0.92, 0.95, (x * 4) % 1))


PATCHES = Patches(GEAR, {
    "coat": (0, 0, 256, 256), "flame": (256, 0, 128, 256), "bronze": (384, 0, 64, 128), "lens": (448, 0, 64, 64),
    "lining": (448, 64, 64, 64), "leather": (384, 128, 128, 32), "glass": (384, 160, 64, 32), "wood": (448, 160, 64, 32),
    "iron": (384, 192, 64, 64), "gold": (448, 192, 64, 64), "rope": (0, 256, 32, 64), "ember": (32, 256, 32, 32),
    "ink": (32, 288, 32, 32), "collar": (64, 256, 128, 32)})
PAINTS = {"coat": coat, "flame": flame, "bronze": bronze, "lens": lens, "lining": lining, "leather": leather,
          "glass": glass, "wood": wood, "iron": iron, "gold": gold, "rope": rope, "ember": plain(1.0, 0.62, 0.20),
          "ink": plain(0.05, 0.04, 0.05), "collar": lambda h, w: coat(256, w)[40:40 + h]}

# --- what she wears and carries -------------------------------------------------------------------


def bound(a, y, lift=0.0):
    """The point of her clothes at a height, `a` degrees round from the front to her left."""
    a = math.radians(a)
    way = np.array([math.sin(a), 0.0, math.cos(a)])
    r = np.linspace(0.3, 7.0, 270)
    d = CLAY.far(np.array([0.0, y, -0.4]) + way * r[:, None], only=("shirt", "pants", "skin"))
    out = np.nonzero(d > 0)[0]
    return np.array([0.0, y, -0.4]) + way * (r[out[0]] + lift)


def dress(t):
    burnt_coat(t)
    belts(t)
    bandolier(t)
    goggles(t)
    hair(t)
    matches(t)
    lantern(t)
    gun(t)
    bomb(t)


# how far round from the front the coat's edge is, how far it stands off, and below her hips how wide and deep it is
COAT = [(27.3, 40, 0.30, None), (26.2, 36, 0.32, None), (24.6, 40, 0.34, None), (22.8, 42, 0.36, None),
        (20.8, 42, 0.42, None), (19.0, 40, 0.50, None), (17.0, 36, None, (4.8, 4.1)), (14.6, 32, None, (5.6, 4.8)),
        (12.0, 29, None, (6.2, 5.4)), (9.4, 27, None, (6.7, 5.9)), (7.0, 26, None, (7.0, 6.4))]


def coat_part(y, a):
    if y > 15.9:
        return FRAME.back_part(min(y, 26.4))
    tail = "tailB" if 118 < a < 242 else "tailL" if a <= 118 else "tailR"
    return step_of(y, [(tail + "1~0.5", 15.2), (tail + "1", 13.4), (tail + "2~0.5", 11.4), (tail + "2", 9.0)])


def burnt_coat(t):
    """A gunner's long coat without sleeves, open before, its hem burnt away in tongues."""
    n, rows, ways = 25, [], []
    for i, (y, edge, lift, wide) in enumerate(COAT):
        row = []
        for k in range(n):
            a = edge + (360 - 2 * edge) * k / (n - 1)
            if wide is None:
                p = bound(a, y, lift)
            else:
                b = math.radians(a)
                fold = 1 + 0.035 * math.sin(k * 2.4) * (i - 5)
                p = np.array([math.sin(b) * wide[0] * fold, y, -0.5 + math.cos(b) * wide[1] * fold])
            if i == len(COAT) - 1:
                p[1] += (0.0, 1.3, 0.4, 1.7, 0.2, 0.9)[k % 6]
            row.append(p)
        rows.append(row)
        ways.append((27.3 - y) / 20.3)
    t.sheet(rows, "coat", lambda i, k: coat_part(COAT[i][0], COAT[i][1] + (360 - 2 * COAT[i][1]) * k / (n - 1)),
            "lining", ways=ways, thick=0.12, out=[(0, y, -0.4) for y in range(6, 28)])
    # its collar, turned up round her neck
    rows = []
    for y, wide, deep, edge in ((26.8, 2.7, 2.2, 52), (28.0, 2.75, 2.35, 50), (29.4, 3.25, 2.9, 58)):
        rows.append([np.array([math.sin(b) * wide, y - 0.9 * max(0.0, math.cos(b)), -0.9 + math.cos(b) * deep])
                     for b in (math.radians(edge + (360 - 2 * edge) * k / 14) for k in range(15))])
    t.sheet(rows, "collar", "chest", "lining", thick=0.14, out=[(0, 28, -0.6)])


def belts(t):
    n = 20
    for y, tall, lift, tilt in ((19.7, 0.75, 0.62, 0.0), (18.3, 0.5, 0.75, 9.0)):
        rings = []
        for up, out in ((-1, -0.12), (-0.9, 0.12), (0.9, 0.12), (1, -0.12)):
            ring = []
            for k in range(n):
                a = 360 * k / n
                at = y + math.tan(math.radians(tilt)) * 3.6 * math.sin(math.radians(a - 20))
                ring.append(bound(a, at + up * tall, lift + out))
            rings.append(ring)
        t.group += 1
        t.rings(rings, "leather", "belly" if tilt == 0 else "pelvis", around=3.999)
    front = bound(0, 19.7, 0.80)
    t.group += 1
    t.turned(front, (0, 0, 1), [(-0.1, 1.25), (0.12, 1.4), (0.34, 1.25), (0.36, 0.8), (0.16, 0.75), (0.14, 0.02)], 12,
             "gold", "belly")
    slab(t, (-4.7, 16.6, -0.9), (0.75, 1.35, 1.35), "leather", "satchel", taper=1.05)
    slab(t, (-5.1, 17.5, -0.9), (0.55, 0.5, 1.45), "leather", "satchel")
    t.group += 1
    t.turned((-5.62, 17.1, -0.9), (-1, 0, 0), [(-0.05, 0.36), (0.12, 0.34), (0.18, 0.02)], 8, "gold", "satchel")


def bandolier(t):
    """A strap from her right shoulder to her left hip, with charges of powder in wooden flasks on it."""
    line = [bound(48, 20.6, 0.55), bound(32, 22.4, 0.5), bound(12, 24.2, 0.5), bound(-14, 25.9, 0.45),
            np.array((-2.2, 27.7, 0.4)), np.array((-2.7, 28.1, -1.0)), np.array((-2.3, 27.4, -2.7)),
            bound(188, 25.2, 0.55), bound(164, 22.8, 0.55), bound(146, 20.6, 0.6)]
    line = np.array(curve(line, [1.0] * len(line), 19)[0])
    way, rows = np.gradient(line, axis=0), []
    outs = [unit(p - np.array([p[0] * 0.35, min(p[1], 26.0), -0.5])) for p in line]
    for p, w, out in zip(line, way, outs):
        over = unit(np.cross(w, out))
        rows.append([p - over * 0.55, p + out * 0.10, p + over * 0.55])
    parts = [FRAME.back_part(min(float(p[1]), 26.0)) for p in line]
    t.sheet(rows, "leather", lambda i, k: parts[i], thick=0.10, out=[(0, y, -0.4) for y in range(19, 28)])
    for i in (1, 2, 3, 4, 5):
        p, out = line[i] + outs[i] * 0.55, outs[i]
        down = unit(np.array([0.0, -1.0, 0.0]) + out * 0.25)
        t.group += 1
        t.turned(p - down * 0.75, down, [(0.0, 0.05), (0.02, 0.24), (0.32, 0.26), (0.40, 0.46), (1.75, 0.50),
                                         (1.95, 0.40), (1.97, 0.02)], 7, "wood", parts[i])


def goggles(t):
    """Round ones of brass, over her eyes, on a strap."""
    n, rings, skull, cap, r = 18, [], shape.head(), shape.cap(), np.linspace(1.5, 5.0, 180)[:, None]
    for up, out in ((-1, 0.0), (-0.85, 0.16), (0.85, 0.16), (1, 0.0)):
        ring = []
        for k in range(n):
            b = 2 * math.pi * k / n
            way, at = np.array([math.sin(b), 0, math.cos(b)]), np.array([0, 32.2 + 0.5 * up + 0.35 * (1 - math.cos(b)), -0.3])
            q = at + way * r
            over = np.nonzero(np.minimum(skull.far(q), cap.far(q)) > 0)[0]
            ring.append(at + way * (r[over[0], 0] + 0.12 + out))
        rings.append(ring)
    t.group += 1
    t.rings(rings, "leather", "head", around=3.999)
    for side in (1, -1):
        way = unit((0.30 * side, -0.02, 1.0))
        at = np.array((EYE[0] * side * 1.06, EYE[1] + 0.02, 2.55))
        t.group += 1
        t.turned(at, way, [(-0.5, 1.02), (0.25, 1.18), (0.62, 1.24), (0.86, 1.14), (0.88, 0.98), (0.62, 0.93)], 14,
                 "gold", "head")
        t.group += 1
        t.disc(at + way * 0.70, way, 0.98, 14, "lens", "head")
        for k in range(4):
            a = math.pi / 4 + math.pi / 2 * k
            u, v = unit(np.cross((0, 1, 0), way)), np.array([0, 1.0, 0])
            t.group += 1
            t.turned(at + way * 0.80 + (u * math.cos(a) + v * math.sin(a)) * 1.10, way, [(-0.05, 0.15), (0.08, 0.11),
                                                                                         (0.10, 0.02)], 5, "iron", "head")
    t.group += 1
    t.cord([(-0.45, 32.1, 3.12), (0.0, 32.2, 3.22), (0.45, 32.1, 3.12)], [0.24, 0.28, 0.24], 6, "gold", "head")


def lock_part(bundle, w):
    return step_of(w, [("head", 0.0), (bundle + "1~0.5", 0.18), (bundle + "1", 0.36), (bundle + "2~0.5", 0.56),
                       (bundle + "2", 0.8)])


def hair(t):
    """Tongues of fire that stand up and back from her head."""
    middle, wide = np.array([0.0, 33.3, -0.6]), np.array([2.7, 2.5, 3.0])
    locks = []          # (round from the front to her left, up, its length, its breadth, which bundle, how it leans)
    for a, up, long, broad in ((0, 74, 8.6, 1.30), (26, 60, 7.4, 1.15), (-30, 62, 7.9, 1.20), (150, 80, 8.4, 1.35),
                               (14, 42, 5.2, 0.95), (-12, 40, 4.6, 0.9), (-172, 62, 8.8, 1.4)):
        locks.append((a, up, long, broad, "crest", (0.0, 1.0, -0.42)))
    for a, up, long, broad in ((180, 34, 9.4, 1.4), (152, 22, 8.6, 1.3), (-150, 18, 8.8, 1.3), (168, 2, 8.2, 1.3),
                               (-166, -12, 7.6, 1.2), (140, -8, 6.8, 1.1), (-138, -14, 6.6, 1.1)):
        locks.append((a, up, long, broad, "mane", (0.0, 0.36, -1.0)))
    for a, up, long, broad in ((180, -46, 6.0, 1.25), (150, -40, 5.6, 1.15), (-152, -42, 5.8, 1.15),
                               (112, -30, 4.4, 0.95), (-114, -32, 4.6, 0.95)):       # over the nape of her neck
        locks.append((a, up, long, broad, "mane", (0.0, -0.25, -0.9)))
    for side, bundle in ((1, "waveL"), (-1, "waveR")):
        for a, up, long, broad in ((62, 46, 7.2, 1.15), (92, 30, 7.8, 1.25), (112, 8, 7.0, 1.15), (78, 8, 4.6, 0.8),
                                   (122, 46, 8.0, 1.25)):
            locks.append((a * side, up, long + 0.3 * side, broad, bundle, (0.62 * side, 0.72, -0.62)))
    for k, (a, up, long, broad, bundle, lean) in enumerate(locks):
        a, up = math.radians(a), math.radians(up)
        out = np.array([math.sin(a) * math.cos(up), math.sin(up), math.cos(a) * math.cos(up)])
        go = unit(out * 0.62 + unit(lean))
        curl = unit(np.cross(go, (math.cos(k * 2.1), 0.3, math.sin(k * 2.1)))) * (0.10 + 0.05 * (k % 3)) * long
        start = middle + out * wide * 0.92
        points = [start, start + go * long * 0.30 - curl * 0.5, start + go * long * 0.62 + curl * 0.45,
                  start + go * long * 0.84 + curl * 0.1 + (0, 0.05 * long, 0), start + go * long + curl * -0.9]
        t.group += 1
        t.cord(points, [broad * 0.72, broad, broad * 0.80, broad * 0.42, 0.0], 6, "flame",
               lambda i, _, b=bundle: lock_part(b, i / 7), flat=0.52, smooth=8, side=out, tip=True, around=2.0)
    for side in (1, -1):                # two short ones that fall over the strap
        t.group += 1
        t.cord([np.array(p) * (side, 1, 1) for p in ((1.5, 35.0, 1.9), (2.5, 35.2, 2.9), (3.2, 34.2, 3.0),
                                                     (3.5, 32.9, 2.4))],
               [0.5, 0.62, 0.45, 0.0], 6, "flame", "head", flat=0.55, smooth=7, side=(0, 0, 1), tip=True)


MATCHES = [[(-2.2, 34.6, 1.0), (-4.0, 35.6, 1.7), (-5.2, 35.2, 2.2), (-6.1, 36.0, 2.2)],
           [(2.4, 34.4, 0.6), (4.2, 34.9, 1.3), (5.3, 34.0, 1.7), (5.9, 32.9, 1.7)]]


def matches(t):
    """Two slow matches in her hair, which smoulder."""
    for line in MATCHES:
        points = curve([np.array(p, float) for p in line], [1] * 4, 8)[0]
        t.group += 1
        t.cord(points, [0.24] * 8, 5, "rope", "head")
        t.group += 1
        t.turned(points[-1], unit(points[-1] - points[-2]), [(-0.1, 0.26), (0.12, 0.30), (0.34, 0.20), (0.42, 0.02)], 6,
                 "ember", "head")


def lantern(t):
    """The ship's red lantern, which is not hers."""
    x, top, z = LANTERN
    down = (0.0, -1.0, 0.0)
    t.group += 1
    t.cord([(x - 1.0, top + 0.9, z - 0.3), (x - 0.2, top + 0.4, z), (x, top - 0.3, z)], [0.16] * 3, 5, "iron", "lantern")
    t.group += 1
    t.turned((x, top - 0.3, z), down, [(0.0, 0.02), (0.05, 0.42), (0.35, 0.55), (0.8, 1.35), (1.0, 1.40), (1.05, 1.1)], 8,
             "iron", "lantern")
    t.group += 1
    t.turned((x, top - 1.35, z), down, [(0.0, 0.92), (0.3, 1.10), (1.7, 1.10), (2.0, 0.92)], 8, "glass", "lantern",
             around=1.0)
    t.group += 1
    t.turned((x, top - 3.3, z), down, [(0.0, 1.05), (0.05, 1.42), (0.45, 1.42), (0.55, 1.15), (0.6, 0.02)], 8, "iron",
             "lantern")
    for k in range(4):
        a = math.pi / 4 + math.pi / 2 * k
        q = np.array([math.sin(a) * 1.20, 0, math.cos(a) * 1.20])
        t.group += 1
        t.cord([np.array((x, top - 1.2, z)) + q, np.array((x, top - 3.4, z)) + q], [0.13, 0.13], 4, "iron", "lantern")


def gun(t):
    """A swivel gun off the ship's rail, on a stock of her own."""
    r = hand_at_rest(ELBOW, WRIST, -1)
    ahead, over = r[:, 1], -r[:, 0]
    t.group += 1
    t.turned(on_gun(UP, 0), ahead, [
        (-4.35, 0.02), (-4.3, 0.42), (-3.9, 0.52), (-3.55, 0.35), (-3.3, 0.9), (-3.0, 1.62), (-2.4, 1.72), (-1.5, 1.66),
        (-1.4, 1.92), (-0.9, 1.92), (-0.8, 1.60), (3.0, 1.38), (3.1, 1.62), (3.5, 1.62), (3.6, 1.34), (7.7, 1.16),
        (7.8, 1.40), (8.2, 1.42), (8.3, 1.22), (9.0, 1.42), (9.5, 1.86), (9.8, 1.80), (9.75, 1.10), (8.2, 1.02)], 12,
             "bronze", "gun", around=1.0, up=tuple(over))
    t.group += 1
    t.disc(on_gun(UP, 8.6), ahead, 1.06, 12, "ink", "gun")
    t.group += 1                        # its stock, down to her fist and back to her hip
    t.cord([on_gun(UP - 1.5, 6.4), on_gun(UP - 1.55, 3.6), on_gun(UP - 1.6, 0.4), on_gun(UP - 1.9, -2.4),
            on_gun(UP - 2.6, -5.0), on_gun(UP - 2.8, -6.6)], [0.42, 0.72, 0.86, 0.80, 1.0, 1.15], 8, "wood", "gun",
           smooth=9, side=tuple(r[:, 2]))
    t.group += 1
    t.cord([on_gun(0.7, 0.2), on_gun(-0.4, 0.0), on_gun(-1.7, -0.5)], [0.52, 0.48, 0.62], 7, "wood", "gun", smooth=5)
    for h in (1.6, 5.4):
        t.group += 1
        t.turned(on_gun(UP - 0.35, h), ahead, [(-0.3, 1.5), (-0.28, 1.88), (0.28, 1.86), (0.3, 1.5)], 12, "iron", "gun")
    t.group += 1
    t.turned(on_gun(UP + 1.5, BREECH), over, [(-0.2, 0.55), (0.18, 0.5), (0.2, 0.3)], 8, "gold", "gun")
    points, _ = curve([np.array(p) for p in FUSE], [1] * len(FUSE), 9)
    t.group += 1
    t.cord(points, [0.26] * 9, 5, "rope", lambda i, k: "gun" if i < 2 else "fuse~0.5" if i < 5 else "fuse")


def bomb(t):
    """A ball of powder as large as her fist, in her left hand: sizes in moll_moves.py say when it is there."""
    at = FRAME.held((0.0, 2.3, -1.7), 1, HAND)
    t.group += 1
    t.turned(at - (0, 1.75, 0), (0, 1, 0), [(0.0, 0.02), (0.13, 0.62), (0.5, 1.22), (1.1, 1.62), (1.75, 1.75), (2.4, 1.62),
                                            (3.0, 1.22), (3.3, 0.7), (3.75, 0.62), (3.8, 0.02)], 11, "iron", "bomb")
    t.group += 1
    t.cord([at + (0, 1.9, 0), at + (0.2, 2.6, 0.1), at + (0.7, 3.0, 0.3)], [0.2, 0.2, 0.2], 5, "rope", "bomb", smooth=5)


# --- the lights she carries -----------------------------------------------------------------------

def shine(rig, name, joint, places, light, hidden=False):
    """Soft lights that hang on a joint: places [(where, how large, its colour, which light)]."""
    part = Part(name)
    part.hidden = hidden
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
    table = noise(256, 256, 8, 8, 91)
    coats = {n: COATS[n](spots, table) for n, spots in sheet.spots.items()}
    return {"mo_skin": sheet.picture(coats), "mo_gear": opaque(np.clip(PATCHES.lay(PAINTS), 0, 1), mipmaps=True),
            "mo_warm": coloured(1.0, 0.58, 0.22), "mo_red": coloured(1.0, 0.16, 0.08)}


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
    wear(rig, skin_flat, shape, hangs, placed, Paint("mo_skin", lit=1.0), under, {"fist": (-1,), "hand": (1,)})
    things = Things(PATCHES)
    dress(things)
    lay(rig, things, under, Paint("mo_gear", lit=1.0))
    light = {"warm": Paint("mo_warm", blend="light"), "red": Paint("mo_red", blend="light")}
    tips = [curve([np.array(p, float) for p in line], [1] * 4, 8)[0][-1] for line in MATCHES]
    lamp = LANTERN + (0, -2.35, 0)
    rig.root.add(under)                 # what she is seen through comes last
    rig.root.add(shine(rig, "glow", "head", [(p, 1.0, "warm", "glow") for p in tips], light))
    rig.root.add(shine(rig, "lamplight", "lantern", [(lamp, 3.0, "red", "glow")], light))
    spark = shine(rig, "sparkle", "spark", [(FUSE_END, 2.6, "warm", "star"), (FUSE_END, 1.9, "warm", "glow")], light, True)
    rig.root.add(spark)
    rig.root.add(Part("aim", np.array(AIM)))
    small(rig.root)
    return rig
