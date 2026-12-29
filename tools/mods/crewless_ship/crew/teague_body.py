"""Mossy Teague: his skin and clothes painted, his beard of moss with its mushrooms, the pot he wears, his apron,
lantern and ladle, on his bones."""

import math

import numpy as np

import teague_shape as shape
from teague_shape import ELBOW, EYE, FRAME, HANDLE, WRIST
from people import HALF, small      # noqa: I001  (it finds the folder of the next)
from bones import Rig, hand_at_rest, unit
from gear import Patches, Things, curve, lay, step_of, wear
from paint import Sheet, mix, noise, opaque, smooth, tone
from pearl_file import Paint, Part
from pearl_textures import light_at, lights
from trims import across, gold, plain, wood

SKIN, GEAR = 512, 512
AIM = (0.0, 22.0, 2.0)
HAND = 1.36                 # his hands, against their clay
LONG, BEHIND = 16.5, 7.5    # how far the ladle's handle goes on over his fist, and how far it sticks out under it
BOWL_AT = 18.3              # where along it the middle of its bowl is
LANTERN = np.array([8.3, 12.0, 2.6])
POT_R = 4.35                # the lip of the pot
HAT = np.array([0.0, 35.25, -0.25])     # the middle of the pot on his head

BEARD = {          # the three bundles of his beard: (where each begins, where its lower half begins)
    "beardM": ((0.0, 27.6, 3.0), (0.0, 23.4, 6.0)),
    "beardL": ((2.6, 28.2, 2.4), (3.6, 24.2, 5.2)), "beardR": ((-2.6, 28.2, 2.4), (-3.6, 24.2, 5.2)),
}


def joints():
    out = FRAME.joints()
    out["gut"] = ("belly", (0.0, 17.0, -1.5), HALF)
    for name, (root, half) in BEARD.items():
        out[name + "1"] = ("head", root, HALF)
        out[name + "2"] = (name + "1", half, HALF)
    out["apron1"] = ("pelvis", (0.0, 11.6, 5.4), HALF)
    out["apron2"] = ("apron1", (0.0, 8.6, 5.9), HALF)
    out["lantern"] = ("pelvis", tuple(LANTERN), ())
    out["ladle"] = ("handR", tuple(on_ladle(0)), ())
    out["drip"] = ("ladle", tuple(BOWL), ())
    out["hot"] = ("ladle", tuple(BOWL), ())
    out["hat"] = ("head", tuple(HAT), ())
    out["tuft"] = ("head", (0.0, 34.3, -0.3), ())
    out["pot"] = ("handL", tuple(POT), ())
    out["soup"] = ("pot", tuple(POT + (0.0, 1.2, 0.0)), ())
    return out


def on_ladle(along, face=0.0, side=0.0):
    """A point of the ladle at rest: along its handle from his fist, the way its bowl looks, and to its side."""
    r = hand_at_rest(ELBOW, WRIST, -1)
    u, n = -r[:, 0], r[:, 1]
    return FRAME.held(HANDLE, -1, HAND) + u * along + n * face + np.cross(u, n) * side


BOWL = on_ladle(BOWL_AT, 0.9)
GRIP_L = FRAME.held(HANDLE, 1, HAND)
HOLD = np.array([POT_R + 0.55, 1.5, 0.0])       # where the pot's left ring is from its middle, when it stands
POT = GRIP_L - HOLD

# --- his skin, his shirt, his breeches and his clogs ----------------------------------------------

STUFFS = ("shirt", "sleeve", "arm", "band", "pants", "sock", "boot", "skin")


def gut_part(q):
    """The part of a point of his trunk: the front of the belly hangs on a joint of its own, which wobbles."""
    w = smooth(1.0, 6.0, q[2]) * smooth(7.6, 3.6, abs(q[1] - 15.8))
    if w > 0.66:
        return "gut"
    if w > 0.22:
        return "gut~0.5"
    return FRAME.back_part(q[1])


def hangs(name, side, p):
    """The parts the corners of a piece hang on."""
    s = "L" if side > 0 else "R"
    if name in ("fist", "hand"):
        return ["hand" + s if q[1] > -0.3 else f"hand{s}~0.5" if q[1] > -1.2 else "fore" + s for q in p]
    if name != "body":
        return ["head"] * len(p)
    out, near = [], nearest(p)
    for q, what in zip(p, near):
        if what in ("sleeve", "arm", "band") and q[0] > 4.5:
            out.append(FRAME.arm_part(s, q))
        elif what in ("pants", "sock", "boot") and q[1] < 11.8:
            out.append(FRAME.leg_part(s, q))
        else:
            out.append(gut_part(q))
    return out


def nearest(p):
    return [STUFFS[k] for k in CLAY.nearest(p, STUFFS)]


def placed(name, side, p, n):
    if name not in ("fist", "hand"):
        return p, n
    r = hand_at_rest(ELBOW, WRIST, side)
    return p * HAND @ r.T + WRIST * (side, 1, 1), n @ r.T


FLESH = tone(0.50, 0.22, 0.17), tone(0.90, 0.58, 0.43), tone(1.0, 0.80, 0.64)
CREAM = tone(0.46, 0.36, 0.28), tone(0.90, 0.81, 0.62), tone(1.0, 0.95, 0.80)
TOMATO = tone(0.30, 0.04, 0.04), tone(0.76, 0.17, 0.10), tone(0.96, 0.40, 0.24)
BREECHES = tone(0.06, 0.07, 0.05), tone(0.22, 0.24, 0.17), tone(0.42, 0.44, 0.30)
CLOG = tone(0.16, 0.07, 0.03), tone(0.52, 0.29, 0.12), tone(0.84, 0.58, 0.28)
HIDE = tone(0.10, 0.05, 0.045), tone(0.34, 0.18, 0.11), tone(0.62, 0.38, 0.22)
WOOL = tone(0.14, 0.14, 0.16), tone(0.42, 0.42, 0.44), tone(0.66, 0.64, 0.62)
MOSS = tone(0.055, 0.12, 0.045), tone(0.23, 0.40, 0.10), tone(0.62, 0.72, 0.22)
INK, STEW = tone(0.08, 0.05, 0.06), tone(0.42, 0.66, 0.10)


def stuff(spots, table, colours, grain=0.2, size=9.0, up=0.22):
    dark, middle, light = colours
    lit = np.clip(0.08 + 0.80 * spots.open ** 1.25 + up * spots.way[:, 1] + grain * (spots.cloth(table, size) - 0.5),
                  0, 1)
    out = mix(mix(dark, middle, smooth(0.05, 0.6, lit)), light, 0.85 * smooth(0.58, 1.0, lit))
    return out * (0.62 + 0.38 * smooth(0.1, 0.8, spots.near))[:, None]


def stained(out, spots, table, much, colour=(0.50, 0.55, 0.20), seed=3):
    """Old stew, wherever it has splashed."""
    blot = smooth(0.60, 0.70, spots.cloth(table, 11.0, seed)) * (0.5 + 0.5 * spots.cloth(table, 3.0, seed + 2)) * much
    return mix(out, out * colour, blot)


def striped(spots, table, along):
    """Cream and tomato red, in hoops."""
    red = smooth(0.20, 0.27, np.abs((along / 1.9) % 1 - 0.5))[:, None]
    return stuff(spots, table, CREAM, 0.2) * (1 - red) + stuff(spots, table, TOMATO, 0.2) * red


def paint_body(spots, table):
    p = spots.at
    near = np.array(nearest(p))
    q = p * np.where(p[:, :1] < 0, (-1.0, 1.0, 1.0), (1.0, 1.0, 1.0))
    arm = (q - shape.SHOULDER) @ unit(shape.ELBOW - shape.SHOULDER)
    coats = {"shirt": stained(striped(spots, table, p[:, 1] + 0.3), spots, table, 0.8),
             "sleeve": striped(spots, table, arm), "skin": stuff(spots, table, FLESH, 0.1),
             "arm": stuff(spots, table, FLESH, 0.14, 2.0), "band": stuff(spots, table, HIDE, 0.3),
             "pants": stained(stuff(spots, table, BREECHES, 0.3, 10.0), spots, table, 0.6, (0.6, 0.45, 0.3), 9),
             "sock": stuff(spots, table, WOOL, 0.4, 3.0), "boot": stuff(spots, table, CLOG, 0.45, 5.0, up=0.35)}
    out = np.zeros((len(p), 3))
    for name, coat in coats.items():
        out = np.where((near == name)[:, None], coat, out)
    # a tattooed anchor on one forearm
    fore = (near == "arm") & (p[:, 0] > 0)
    on = unit(shape.WRIST - shape.ELBOW)
    a = (p - shape.ELBOW) @ on - 2.3
    b = (p - shape.ELBOW) @ unit(np.cross(on, (0.0, 0.0, 1.0)))
    ring = np.abs(np.hypot(a + 1.1, b) - 0.36) < 0.13
    stem = (np.abs(b) < 0.15) & (a > -0.8) & (a < 1.1) | (np.abs(a + 0.35) < 0.13) & (np.abs(b) < 0.65)
    hook = (np.abs(np.hypot(a - 0.2, b) - 0.95) < 0.16) & (a > 0.55)
    out = mix(out, tone(0.16, 0.30, 0.36), 0.8 * (fore & (ring | stem | hook) & (spots.way[:, 2] > -0.3)))
    # the clogs: a band of iron, and the dark of the sole
    boot = near == "boot"
    out = mix(out, tone(0.25, 0.25, 0.28), boot * smooth(0.26, 0.18, np.abs(p[:, 2] - 0.6)) * (p[:, 1] > 1.0))
    return mix(out, tone(0.09, 0.05, 0.03), smooth(0.70, 0.55, p[:, 1]) * boot)


def face(out, p, front):
    """His open mouth: dark, a row of big teeth with a gap, and a tongue."""
    x, y = np.abs(p[:, 0]), p[:, 1]
    q = np.hypot(x / 1.25, (y - 28.95 - 0.09 * x * x) / 0.56)
    mouth = smooth(1.08, 0.94, q) * front
    inside = mix(tone(0.20, 0.03, 0.04), tone(0.82, 0.28, 0.24), smooth(28.85, 28.45, y) * smooth(0.9, 0.5, x))
    teeth = (y > 29.12 + 0.09 * x * x) & (np.abs((p[:, 0] / 0.50) % 1 - 0.5) < 0.43) & ~((p[:, 0] > 0.0) & (x < 0.5))
    inside = np.where(teeth[:, None], tone(0.96, 0.90, 0.68), inside)
    return mix(out, inside, mouth)


def paint_head(spots, table):
    """Ruddy, with a red nose, small bright eyes and great dark brows."""
    out, p = stuff(spots, table, FLESH, 0.1, 6.0), spots.at
    x, y, z = np.abs(p[:, 0]), p[:, 1], p[:, 2]
    front = smooth(1.4, 2.3, z)
    near = np.array(["eye", "brow", "nose", "skin"])[HEAD.nearest(p, ("eye", "brow", "nose", "skin"))]
    cheek = np.hypot((x - 1.85) / 0.95, (y - 30.35) / 0.75)
    out = mix(out, out * (1.02, 0.62, 0.55), 0.75 * smooth(1.1, 0.2, cheek) * front)
    nose = smooth(1.25, 0.6, np.hypot(x / 1.3, (y - 30.55) / 1.1)) * front
    out = mix(out, out * (1.02, 0.60, 0.54), 0.8 * nose)
    socket = np.hypot((x - EYE[0]) / 0.95, (y - EYE[1]) / 0.70)
    out = mix(out, out * (0.55, 0.40, 0.42), 0.65 * smooth(1.2, 0.7, socket) * front * (near != "nose"))
    eye = np.hypot((x - EYE[0]) / 0.52, (y - EYE[1]) / 0.40)
    out = mix(out, tone(0.98, 0.95, 0.84), smooth(1.12, 0.92, eye) * front)
    pupil = np.hypot(x - EYE[0] + 0.10, y - EYE[1] + 0.02)
    out = mix(out, INK, smooth(0.28, 0.22, pupil) * front)
    out = mix(out, tone(1.0, 1.0, 0.95), smooth(0.11, 0.06, np.hypot(p[:,
                                                                       0] - np.sign(p[:, 0]) * (EYE[0] - 0.10) - 0.11,
                                                                    y - EYE[1] - 0.12)) * front)
    brow = smooth(0.34, 0.24, np.abs(y - (31.95 + 0.38 * (x - 0.35)))) * smooth(0.2, 0.35, x) * smooth(2.55, 2.3, x)
    hair = stuff(spots, table, MOSS, 0.9, 1.2) * 0.8
    out = mix(out, hair, np.maximum(brow * front, (near == "brow") * 1.0))
    stubble = smooth(33.0, 32.2, y) * smooth(29.5, 31.0, y) * smooth(1.2, -0.3, z)
    out = mix(out, out * (0.55, 0.62, 0.45), 0.6 * stubble * smooth(0.45, 0.62, spots.cloth(table, 2.0, 7)))
    out = mix(out, tone(1.0, 0.90, 0.78), 0.55 * smooth(1.3, 0.2, np.hypot(p[:, 0] - 1.0, y - 34.1)))   # it shines
    return face(out, p, smooth(2.2, 2.6, z))


def paint_beard(spots, table):
    """Moss: lumps of it, darker in the clefts, and strands that hang."""
    p, n = spots.at, len(table)
    a = np.arctan2(p[:, 0], p[:, 2] + 1.0)
    strand = table[np.floor(p[:, 1] * 1.5 + 40).astype(int) % n, np.floor(a * 60).astype(int) % n]
    out = stuff(spots, table, MOSS, 0.8, 2.5)
    out = out * (0.55 + 0.90 * strand)[:, None]
    out = mix(out, tone(0.72, 0.78, 0.28), 0.6 * smooth(0.64, 0.76, spots.cloth(table, 1.6, 2)))
    return face(np.clip(out * (0.74, 0.70, 0.80), 0, 1), p, smooth(2.4, 2.9, p[:, 2]))


def paint_hand(spots, table):
    return stuff(spots, table, FLESH, 0.14, 3.0)


COATS = {"body": paint_body, "head": paint_head, "beard": paint_beard, "fist": paint_hand, "hand": paint_hand}
CLAY, HEAD = shape.body(), shape.head()
ROOT = shape.beard()

# --- iron, linen, moss and stew -------------------------------------------------------------------


def moss(h, w):
    """A clump of his beard, from its root to its end."""
    y, x = across(h, w)
    fine = noise(h, w, 4, 34, 11)
    lump = noise(h, w, 10, 22, 12)
    out = mix(MOSS[0], MOSS[1], np.clip(0.55 + 1.7 * (fine - 0.5) + 0.8 * (lump - 0.5), 0, 1))
    out = mix(out, MOSS[2], smooth(0.56, 0.74, noise(h, w, 18, 30, 13) * 0.7 + 0.3 * y))
    return out * (0.80 + 0.25 * smooth(0.0, 0.4, y))[..., None]


def apron(h, w):
    """Linen that was white once; x goes across him, y down."""
    y, x = across(h, w)
    out = mix(tone(0.70, 0.62, 0.46), tone(0.93, 0.87, 0.70), np.clip(0.5 + 1.1 * (noise(h, w, 10, 14, 21) - 0.5), 0,
                                                                      1))
    out = out * (1 + 0.10 * np.sin(x * 40 + 3 * noise(h, w, 3, 4, 22)) * smooth(0.5, 0.9, y))[..., None]
    for k, (cx, cy, r, colour) in enumerate(((0.30, 0.45, 0.13, (0.42, 0.55, 0.14)),
                                             (0.70, 0.68, 0.10, (0.62, 0.22, 0.10)),
                                             (0.55, 0.30, 0.07, (0.45, 0.30, 0.14)),
                                             (0.18, 0.80, 0.09, (0.40, 0.50, 0.14)),
                                             (0.82, 0.38, 0.06, (0.62, 0.22, 0.10)))):
        d = np.hypot(x - cx, (y - cy) * 0.8) + 0.24 * (noise(h, w, 11, 11, 23 + k) - 0.5) + 0.12 * (noise(h, w, 26,
             26, 33 + k) - 0.5)
        out = mix(out, tone(*colour), 0.55 * smooth(r, r * 0.5, d))
        out = mix(out, tone(*colour) * 0.7, 0.5 * smooth(0.010, 0.003, np.abs(d - r * 0.80)))
    drip = smooth(0.012, 0.006, np.abs(x - 0.33)) * smooth(0.50, 0.55, y) * smooth(0.74, 0.66, y)
    out = mix(out, tone(0.40, 0.52, 0.14), drip)
    # a pocket, and the stitches round the edge
    box = np.maximum(np.abs(x - 0.66) / 0.17, np.abs(y - 0.54) / 0.085)
    stitch = (np.sin((x + y) * 190) > -0.2)
    out = mix(out, out * 0.66, smooth(0.09, 0.03, np.abs(box - 1.0)))
    out = mix(out, HIDE[1], 0.8 * smooth(0.05, 0.02, np.abs(box - 0.82)) * stitch)
    edge = np.minimum(np.minimum(x, 1 - x), np.minimum(y, 1 - y))
    out = mix(out, HIDE[1], 0.8 * smooth(0.010, 0.004, np.abs(edge - 0.035)) * stitch)
    return mix(out, out * 0.62, smooth(0.82, 1.0, y + 0.2 * (noise(h, w, 6, 10, 29) - 0.5)))


def pot_iron(h, w):
    """The pot's outside: black iron worn grey, dented, with a run of stew down it and some rust."""
    y, x = across(h, w)
    out = mix(tone(0.20, 0.21, 0.25), tone(0.48, 0.50, 0.55), np.clip(0.5 + 1.3 * (noise(h, w, 9, 11, 31) - 0.5), 0,
                                                                      1))
    out = mix(out, tone(0.78, 0.80, 0.84), 0.75 * smooth(0.10, 0.0, np.abs(((x * 2) % 1) - 0.3)) * smooth(0.02, 0.3,
         y))
    out = mix(out, tone(0.56, 0.29, 0.14), 0.75 * smooth(0.60, 0.74, noise(h, w, 8, 14, 32)))
    for cx, cy, r in ((0.20, 0.45, 0.10), (0.62, 0.62, 0.07), (0.85, 0.35, 0.09), (0.45, 0.30, 0.06)):
        d = np.hypot((x - cx) / 0.8, (y - cy) / 1.3) / r
        out = mix(out, out * 0.55, smooth(1.0, 0.4, d))
        out = mix(out, tone(0.82, 0.84, 0.88), smooth(0.20, 0.0, np.abs(d - 0.95)) * (y > cy))
    return out


def stew(h, w):
    y, x = across(h, w)
    out = mix(tone(0.24, 0.38, 0.05), STEW, np.clip(0.5 + 1.8 * (noise(h, w, 7, 7, 41) - 0.5), 0, 1))
    out = mix(out, tone(0.82, 0.92, 0.30), smooth(0.64, 0.76, noise(h, w, 9, 9, 42)))
    out = mix(out, tone(0.85, 0.40, 0.14), smooth(0.70, 0.76, noise(h, w, 8, 8, 43)))      # something orange
    return mix(out, tone(0.86, 0.80, 0.66), smooth(0.73, 0.78, noise(h, w, 10, 10, 44)))    # and something pale


def inside(h, w):
    y, x = across(h, w)
    return mix(tone(0.13, 0.13, 0.16), tone(0.035, 0.03, 0.04), y) * (0.8 + 0.4 * noise(h, w, 8, 8, 45))[..., None]


def leather(h, w):
    y, x = across(h, w)
    out = mix(HIDE[0], HIDE[1], 0.45 + 0.75 * noise(h, w, 8, 24,
                                                    51) * np.sin(np.clip(y, 0.04, 0.96) * math.pi) ** 0.5)
    stitch = smooth(0.05, 0.03, np.abs(np.minimum(y, 1 - y) - 0.14)) * (np.sin(x * 150) > 0)
    return mix(out, tone(0.86, 0.72, 0.48), 0.8 * stitch)


def iron(h, w):
    y, x = across(h, w)
    out = mix(tone(0.08, 0.09, 0.11), tone(0.36, 0.38, 0.43), np.sin(np.clip(y, 0, 1) * math.pi) ** 2)
    return mix(out, tone(0.76, 0.78, 0.84), 0.6 * smooth(0.10, 0.0, np.abs(y - 0.34))) * \
        (0.86 + 0.24 * noise(h, w, 10, 10, 52))[..., None]


def steel(h, w):
    """The ladle: brighter than the pot, from all the licking."""
    y, x = across(h, w)
    out = mix(tone(0.22, 0.23, 0.28), tone(0.66, 0.68, 0.72), np.clip(0.5 + 1.2 * (noise(h, w, 6, 6, 53) - 0.5)
                                                                      + 0.3 * np.sin(x * 2 * math.pi), 0, 1))
    return mix(out, tone(0.93, 0.95, 0.98), 0.7 * smooth(0.06, 0.0, np.abs(x - 0.25)))


def glass(h, w):
    """The green pane of his lantern, with a flame in the middle."""
    y, x = across(h, w)
    out = mix(tone(0.02, 0.42, 0.16), tone(0.12, 0.92, 0.34), np.sin(np.clip(y, 0, 1) * math.pi))
    q = np.hypot((((x * 4) % 1) - 0.5) / 0.30, (y - 0.55) / 0.34)
    out = mix(out, tone(0.90, 1.0, 0.72), smooth(1.0, 0.3, q))
    return mix(out, tone(0.05, 0.07, 0.06), smooth(0.08, 0.05, (x * 4) % 1) + smooth(0.92, 0.95, (x * 4) % 1))


def toadstool(h, w):
    """A mushroom's cap, from its crown to its brim."""
    y, x = across(h, w)
    out = mix(tone(0.86, 0.22, 0.10), tone(0.60, 0.08, 0.07), y)
    for cx, cy, r in ((0.10, 0.45, 0.09), (0.36, 0.68, 0.11), (0.62, 0.38, 0.10), (0.84, 0.70, 0.09),
                      (0.50, 0.10, 0.09)):
        out = mix(out, tone(0.98, 0.93, 0.76), smooth(1.0, 0.7, np.hypot((x - cx) / r, (y - cy) / (r * 2.0))))
    return mix(out, tone(0.92, 0.80, 0.58), smooth(0.88, 0.94, y))


def rope(h, w):
    y, x = across(h, w)
    turn = (x * 1.0 + y * 12) % 1
    return mix(tone(0.34, 0.25, 0.16), tone(0.88, 0.76, 0.54), np.sin(turn * math.pi) ** 0.7)


PATCHES = Patches(GEAR, {
    "apron": (0, 0, 256, 256), "moss": (256, 0, 128, 256), "pot": (0, 256, 256, 128), "stew": (384, 0, 64, 64),
    "inside": (448, 0, 64, 64), "leather": (384, 64, 128, 32), "glass": (384, 96, 64, 32), "wood": (448, 96, 64, 32),
    "iron": (384, 128, 64, 64), "gold": (448, 128, 64, 64), "steel": (384, 192, 64, 64),
                         "toadstool": (448, 192, 64, 64),
    "rope": (256, 256, 32, 64), "stalk": (288, 256, 32, 32), "ink": (288, 288, 32, 32), "drop": (320, 256, 32, 32),
    "hair": (320, 288, 32, 32)})
PAINTS = {"apron": apron, "moss": moss, "pot": pot_iron, "stew": stew, "inside": inside, "leather": leather,
          "glass": glass, "wood": wood, "iron": iron, "gold": gold, "steel": steel, "toadstool": toadstool,
          "rope": rope, "stalk": plain(0.94, 0.86, 0.64), "ink": plain(0.05, 0.04, 0.05),
          "drop": plain(0.56, 0.86, 0.14), "hair": plain(0.20, 0.30, 0.10)}

# --- what he wears and carries --------------------------------------------------------------------


def bound(a, y, lift=0.0):
    """The point of his clothes at a height, `a` degrees round from the front to his left."""
    a = math.radians(a)
    way = np.array([math.sin(a), 0.0, math.cos(a)])
    r = np.linspace(0.3, 12.0, 470)
    d = CLAY.far(np.array([0.0, y, -0.4]) + way * r[:, None], only=("shirt", "pants", "skin"))
    out = np.nonzero(d > 0)[0]
    return np.array([0.0, y, -0.4]) + way * (r[out[0]] + lift)


def before(x, y):
    """How far forward his front is at a place: chest, belly and the root of his beard."""
    z = np.linspace(11.0, -2.0, 520)
    q = np.stack([np.full_like(z, x), np.full_like(z, y), z], axis=1)
    d = np.minimum(CLAY.far(q, only=("shirt", "skin")), ROOT.far(q))
    hit = np.nonzero(d < 0)[0]
    return float(z[hit[0]]) if len(hit) else 2.0


def dress(t):
    apron_on(t)
    strings(t)
    beard(t)
    moustache(t)
    tuft(t)
    pot(t, HAT, -1, "hat", "hat")
    pot(t, POT, 1, "pot", "soup")
    lantern(t)
    ladle(t)


# the apron: (height, how far round from the front its edge is, below his hips how wide and far forward it hangs)
APRON = [(23.6, 24, None), (21.8, 27, None), (20.0, 36, None), (18.2, 54, None), (16.4, 60, None), (14.6, 62, None),
         (12.8, 62, None), (11.2, 58, None), (9.6, None, (5.4, 6.0)), (7.6, None, (5.5, 6.0)),
         (5.4, None, (5.6, 5.8))]


def apron_on(t):
    n, rows, parts = 17, [], []
    for i, (y, edge, wide) in enumerate(APRON):
        row, hang = [], []
        for k in range(n):
            x = 2 * k / (n - 1) - 1
            if wide is None:
                p = bound(edge * x, y, 0.32)
                hang.append(gut_part(p))
            else:
                p = np.array([wide[0] * x, y, wide[1] - 2.2 * x * x + 0.25 * math.sin(k * 1.9) * (i - 7) / 2])
                if i == len(APRON) - 1:
                    p[1] += (0.0, 0.35, 0.1, 0.5)[k % 4]
                hang.append(step_of(y, [("apron1~0.5", 10.6), ("apron1", 9.6), ("apron2~0.5", 8.2), ("apron2", 6.4)]))
            row.append(p)
        rows.append(row)
        parts.append(hang)
    t.sheet(rows, "apron", lambda i, k: parts[i][k], "apron", ways=[(23.6 - y) / 18.2 for y, _, _ in APRON],
            thick=0.12, out=[(0, y, -0.4) for y in range(4, 26)])
    # its two straps, up into the beard
    for side in (1, -1):
        line = [bound(24 * side, 23.3, 0.45), bound(34 * side, 25.0, 0.45), np.array((3.3 * side, 26.9, 1.2)),
                np.array((2.7 * side, 27.6, -1.6)), bound(150 * side, 24.6, 0.4)]
        t.group += 1
        t.cord(line, [0.55] * 5, 6, "leather", lambda i, k: "chest", flat=0.4, smooth=10, side=(0, 0.4, 1))
        t.group += 1
        t.turned(bound(24 * side, 23.1, 0.45), unit((0.3 * side, 0.1, 1.0)),
                 [(-0.1, 0.62), (0.22, 0.56), (0.34, 0.02)], 9, "gold", "chest")


def strings(t):
    """The apron's strings round his back, a belt under the belly, and a bow behind."""
    n = 25
    for y, tall, lift, edge, patch in ((14.8, 0.28, 0.40, 62, "rope"), (11.6, 0.70, 0.42, 0, "leather")):
        rings = []
        for up, out in ((-1, -0.12), (-0.9, 0.14), (0.9, 0.14), (1, -0.12)):
            rings.append([bound(edge + (360 - 2 * edge) * k / (n - 1), y + up * tall, lift + out) for k in range(n)])
        parts = [gut_part(bound(edge + (360 - 2 * edge) * k / (n - 1), y)) for k in range(n)]
        rows = [[r[k] for k in range(n)] for r in rings]
        t.group += 1
        t.sheet(rows, patch, lambda i, k, parts=parts: parts[k], thick=0.0, out=[(0, y, -0.4)])
    knot = bound(180, 14.8, 0.6)
    t.group += 1
    t.turned(knot, (0, 0, -1), [(-0.3, 0.55), (0.3, 0.60), (0.5, 0.02)], 7, "rope", "belly")
    for side in (1, -1):
        for line in ([(0, 0, 0), (1.8, 0.9, -0.5), (2.2, -0.2, -0.6), (0.3, -0.2, -0.2)],
                     [(0, -0.1, -0.2), (0.8, -1.7, -0.5), (1.1, -3.2, -0.1)]):
            t.group += 1
            t.cord([knot + np.array(p, float) * (side, 1, 1) for p in line], [0.26] * len(line), 5, "rope", "belly",
                   smooth=8)
    buckle = bound(64, 11.6, 0.7)
    t.group += 1
    t.turned(buckle, unit((0.9, 0.0, 0.45)), [(-0.1, 0.95), (0.25, 0.85), (0.27, 0.5), (0.1, 0.45), (0.1, 0.02)], 8,
             "gold", "pelvis")


def lock_part(bundle, w):
    return step_of(w, [("head", 0.0), (bundle + "1~0.5", 0.16), (bundle + "1", 0.36), (bundle + "2~0.5", 0.58),
                       (bundle + "2", 0.82)])


# his beard's clumps: (where one begins: x, y), (where it ends: x, y), how thick, how far out it lies, its bundle
CLUMPS = [((0.0, 27.6), (0.2, 18.6), 1.75, 0.0, "beardM"),
          ((1.3, 27.7), (2.5, 19.6), 1.5, 0.0, "beardM"), ((-1.3, 27.7), (-2.3, 20.2), 1.5, 0.0, "beardM"),
          ((2.4, 28.3), (4.4, 21.2), 1.35, 0.0, "beardL"), ((-2.4, 28.3), (-4.4, 21.6), 1.35, 0.0, "beardR"),
          ((2.9, 29.3), (5.3, 24.0), 1.0, 0.0, "beardL"), ((-2.9, 29.3), (-5.3, 23.8), 1.0, 0.0, "beardR"),
          ((0.7, 27.3), (1.1, 22.0), 1.3, 0.9, "beardM"), ((-0.8, 27.3), (-1.2, 23.0), 1.25, 0.9, "beardM"),
          ((2.1, 27.6), (3.3, 23.4), 1.1, 0.7, "beardL"), ((-2.1, 27.6), (-3.1, 24.0), 1.1, 0.7, "beardR")]


def clump(begin, end, thick, out):
    """The line a clump hangs along, on his front."""
    points = []
    for k, u in enumerate((0.0, 0.22, 0.44, 0.66, 0.85, 1.0)):
        x = begin[0] + (end[0] - begin[0]) * u ** 0.8 + 0.28 * math.sin(k * 2.3 + end[0])
        y = begin[1] + (end[1] - begin[1]) * u
        z = before(x, y) + thick * 0.30 + out * min(1.0, 2.5 * u) + 0.25 * u
        points.append(np.array([x, y, z]))
    return points


def beard(t):
    lines = []
    for k, (begin, end, thick, out, bundle) in enumerate(CLUMPS):
        points = clump(begin, end, thick, out)
        lines.append(points)
        t.group += 1
        t.cord(points, [thick * v for v in (0.55, 1.0, 0.72, 0.95, 0.60, 0.0)], 7, "moss",
               lambda i, _, b=bundle: lock_part(b, i / 10), flat=0.60, smooth=11, side=(0, 0, 1), tip=True,
               around=2.0)
    for k, (line, at, size) in enumerate(((3, 0.55, 0.95), (2, 0.78, 0.70))):
        points, radii = curve(lines[line], [CLUMPS[line][2]] * 6, 21)
        i = int(at * 20)
        mushroom(t, points[i] + (0, 0, radii[i] * 0.45), unit((0.35 * (-1) ** k, 0.75, 0.8)), size,
                 lock_part(CLUMPS[line][4], at))


def moustache(t):
    """Two great tails of it, which droop past his chin."""
    for side in (1, -1):
        for line, wide in ((((0.2, 29.9, 4.25), (1.5, 29.9, 4.35), (2.9, 29.0, 3.85), (4.1, 27.3, 3.9),
                             (4.6, 25.8, 4.4)), 0.85),
                           (((0.6, 29.6, 4.15), (1.8, 29.1, 4.25), (2.6, 27.9, 4.4), (2.7, 26.6, 4.9)), 0.6)):
            points = [np.array(p) * (side, 1, 1) for p in line]
            radii = [wide * 0.8] + [wide] * (len(line) - 3) + [wide * 0.6, 0.0]
            t.group += 1
            t.cord(points, radii, 7, "moss", "head", flat=0.7, smooth=9, side=(0, 0, 1), tip=True, around=2.0)


def mushroom(t, at, way, size, joint):
    t.group += 1
    t.turned(at, way, [(0.0, 0.42 * size), (0.6 * size, 0.30 * size), (1.35 * size, 0.34 * size)], 7, "stalk", joint)
    t.group += 1
    t.turned(at + way * 1.2 * size, way, [(0.0, 0.30 * size), (0.02, 1.05 * size), (0.28 * size, 1.12 * size),
                                          (0.75 * size, 0.80 * size), (1.05 * size, 0.02)], 10, "toadstool", joint,
             t=(1.0, 0.0), around=1.0)


def tuft(t):
    """What is left of his hair."""
    for line in ([(0.2, 34.2, 0.3), (0.6, 36.2, 0.7), (1.8, 36.6, 1.2)], [(-0.5, 34.2, -0.5), (-1.2, 35.9, -0.8),
                 (-1.0, 36.9, -0.1)], [(0.1, 34.3, -1.1), (0.3, 35.8, -2.2), (1.3, 35.6, -2.9)]):
        t.group += 1
        t.cord([np.array(p) for p in line], [0.18, 0.14, 0.05], 4, "hair", "tuft", smooth=7)


def pot(t, at, up, joint, soup):
    """The pot, its middle at `at`: up 1 is as it stands, with what is in it; -1 as he wears it."""
    way = np.array([0.0, float(up), 0.0])
    t.group += 1
    t.turned(at, way, [(-2.85, 0.02), (-2.80, 2.6), (-2.35, 3.65), (-1.0, 4.15), (0.8, 4.10), (2.2, 3.95)], 16, "pot",
             joint, around=1.0)
    t.group += 1
    t.turned(at, way, [(2.15, 3.95), (2.3, POT_R), (2.85, POT_R + 0.02), (2.9, 3.85)], 16, "iron", joint)
    t.group += 1
    t.turned(at, way, [(2.0, 4.12), (2.05, 4.3), (2.2, 4.0)], 16, "iron", joint)
    if up > 0:
        t.group += 1
        first = len(t.faces)
        t.turned(at, way, [(2.9, 3.85), (0.0, 3.8), (-2.2, 3.2), (-2.3, 0.02)], 16, "inside", joint)
        t.inward(first, at + (0, 0.5, 0))
        t.group += 1
        t.disc(at + (0, 1.3, 0), way, 3.84, 16, "stew", soup)
        for x, z, r in ((1.4, 0.8, 0.9), (-1.7, -0.6, 0.7), (-0.3, 1.9, 0.55), (0.6, -1.9, 0.75)):
            t.group += 1
            t.turned(at + (x, 1.2, z), way, [(-0.1, r), (0.45 * r, 0.82 * r), (0.8 * r, 0.02)], 8, "stew", soup)
        t.group += 1            # a fish's tail, which nobody asked for
        t.cord([at + (-1.2, 0.8, 1.0), at + (-1.7, 2.6, 1.4), at + (-1.9, 3.3, 1.6)], [0.5, 0.25, 0.7], 6, "steel",
               soup,
               flat=0.35, smooth=6, side=(0, 0, 1))
    for side in (1, -1):
        ring = [at + np.array((side * (3.9 + 1.0 * math.sin(a)), up * (1.5 + 0.25 * math.sin(a)), 1.35 * math.cos(a)))
                for a in np.linspace(-0.25, math.pi + 0.25, 9)]
        t.group += 1
        t.cord(ring, [0.36] * 9, 6, "iron", joint, side=(0, 1, 0))


def lantern(t):
    """The ship's green lantern, which is not his."""
    x, top, z = LANTERN
    down = (0.0, -1.0, 0.0)
    t.group += 1
    t.cord([(x - 1.6, top - 0.2, z - 0.4), (x - 0.4, top + 0.2, z), (x, top - 0.4, z)], [0.18] * 3, 5, "iron",
           "lantern")
    t.group += 1
    t.turned((x, top - 0.3, z), down, [(0.0, 0.02), (0.05, 0.45), (0.35, 0.6), (0.8, 1.45), (1.0, 1.5), (1.05, 1.2)],
             8,
             "iron", "lantern")
    t.group += 1
    t.turned((x, top - 1.35, z), down, [(0.0, 1.0), (0.3, 1.18), (1.8, 1.18), (2.1, 1.0)], 8, "glass", "lantern",
             around=1.0)
    t.group += 1
    t.turned((x, top - 3.4, z), down, [(0.0, 1.12), (0.05, 1.52), (0.45, 1.52), (0.55, 1.25), (0.6, 0.02)], 8, "iron",
             "lantern")
    for k in range(4):
        a = math.pi / 4 + math.pi / 2 * k
        q = np.array([math.sin(a) * 1.29, 0, math.cos(a) * 1.29])
        t.group += 1
        t.cord([np.array((x, top - 1.2, z)) + q, np.array((x, top - 3.5, z)) + q], [0.14, 0.14], 4, "iron", "lantern")


def ladle(t):
    r = hand_at_rest(ELBOW, WRIST, -1)
    u, n = -r[:, 0], r[:, 1]
    t.group += 1
    t.cord([on_ladle(-BEHIND), on_ladle(-3.0), on_ladle(3.0)], [0.55, 0.62, 0.60], 8, "wood", "ladle", side=tuple(n))
    t.group += 1
    t.cord([on_ladle(3.0), on_ladle(10.0), on_ladle(14.6), on_ladle(15.8, -0.2), on_ladle(16.4, 0.4)],
           [0.46, 0.44, 0.46, 0.58, 0.55], 8, "steel", "ladle", smooth=11, side=tuple(n))
    for h in (-2.4, 3.0):
        t.group += 1
        t.turned(on_ladle(h), u, [(-0.35, 0.64), (-0.3, 0.80), (0.3, 0.80), (0.35, 0.64)], 8, "gold", "ladle",
                 up=tuple(n))
    t.group += 1            # the loop it hangs by
    t.cord([on_ladle(-BEHIND - 0.9 + 0.9 * math.cos(a), 0, 0.9 * math.sin(a)) for a in np.linspace(0, 2 * math.pi,
         9)],
           [0.26] * 9, 5, "iron", "ladle", side=tuple(n))
    rim = BOWL + n * 0.7
    t.group += 1
    t.turned(rim, -n, [(0.0, 2.75), (0.25, 2.95), (1.3, 2.65), (2.3, 1.75), (2.85, 0.02)], 14, "steel", "ladle")
    t.group += 1
    first = len(t.faces)
    t.turned(rim, -n, [(0.0, 2.75), (0.02, 2.45), (1.0, 2.05), (1.7, 0.02)], 14, "steel", "ladle")
    t.inward(first, rim + n * 0.5)
    t.group += 1
    t.disc(rim - n * 0.55, n, 2.3, 14, "stew", "ladle")
    for a, far, size in ((0.4, 1.0, 0.75), (2.6, 1.2, 0.55), (4.4, 0.7, 0.62)):
        at = rim - n * 0.55 + (u * math.cos(a) + np.cross(u, n) * math.sin(a)) * far
        t.group += 1
        t.turned(at, n, [(-0.05, size), (0.45 * size, 0.8 * size), (0.75 * size, 0.02)], 7, "stew", "ladle")
    t.group += 1            # a drop that falls from it, again and again
    t.turned(BOWL, (0, -1, 0), [(-0.9, 0.02), (-0.2, 0.30), (0.45, 0.62), (0.95, 0.52), (1.25, 0.02)], 8, "drop",
             "drip")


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
    table = noise(256, 256, 8, 8, 91)
    coats = {n: COATS[n](spots, table) for n, spots in sheet.spots.items()}
    return {"te_skin": sheet.picture(coats), "te_gear": opaque(np.clip(PATCHES.lay(PAINTS), 0, 1), mipmaps=True),
            "te_green": coloured(0.30, 1.0, 0.24), "te_pale": coloured(0.70, 1.0, 0.40)}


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
    wear(rig, skin_flat, shape, hangs, placed, Paint("te_skin", lit=1.0), under, {"fist": (-1,), "hand": (1,)})
    things = Things(PATCHES)
    dress(things)
    lay(rig, things, under, Paint("te_gear", lit=1.0))
    light = {"green": Paint("te_green", blend="light"), "pale": Paint("te_pale", blend="light")}
    lamp = LANTERN + (0, -2.4, 0)
    n = hand_at_rest(ELBOW, WRIST, -1)[:, 1]
    rig.root.add(under)                 # what he is seen through comes last
    rig.root.add(shine(rig, "lamplight", "lantern", [(lamp, 3.0, "green", "glow")], light))
    rig.root.add(shine(rig, "hotglow", "hot", [(BOWL + n * 0.8, 5.4, "green", "glow"), (BOWL + n * 0.8, 3.6, "pale",
                                                "star"), (BOWL + n * 0.8, 2.6, "pale", "glow")], light))
    rig.root.add(Part("aim", np.array(AIM)))
    small(rig.root)
    return rig
