"""The ghost ship's deckhand painted and dressed: fog-green skin, a knitted cap with two dim lights behind the wool, a
striped jersey, torn trousers that end in a tail of fog, a dripping moustache, a wet mop and a bucket,
on its bones."""

import math

import numpy as np

import deckhand_shape as shape
from deckhand_shape import CAP_EYES, HEAD
from people import HALF, THIRDS     # noqa: I001  (it finds the folder of the next)
from bones import Rig, unit
from gear import Patches, Things, lay, wear
from paint import Sheet, mix, noise, opaque, smooth, tone
from pearl_file import Paint, Part
from pearl_textures import Picture, light_at, lights
from trims import across, plain, wood

SKIN, GEAR = 256, 256
AIM = (0.0, 9.0, 1.0)
PUFF = np.array([0.0, 7.6, 0.4])

SHOULDER, ELBOW, WRIST = np.array([2.15, 9.75, -0.1]), np.array([3.05, 7.75, -0.15]), np.array([3.4, 5.8, 0.35])
HIP, KNEE = np.array([0.85, 5.9, 0.0]), np.array([1.05, 3.7, 0.3])
GRIP = np.array([-3.6, 7.0, 1.6])           # where its right hand has the mop at rest: it stands upright there
BELOW, ABOVE = 5.4, 6.2                     # how far the shaft goes from that grip
PAIL = np.array([2.45, 5.1, 0.9])           # the bucket's rim, at its belt
PAIL_DEEP = 2.0
FOG = [("fog1", (0.0, 4.1, 0.15)), ("fog2", (0.0, 2.7, -0.4)), ("fog3", (0.0, 1.55, -1.3))]
FOG_END = np.array([0.0, 0.8, -2.8])


def joints():
    out = {"base": (None, (0.0, 0.0, 0.0), ()), "hips": ("base", (0.0, 6.0, 0.0), ()),
           "chest": ("hips", (0.0, 7.8, 0.0), HALF), "neck": ("chest", (0.0, 10.3, 0.3), ()),
           "head": ("neck", (0.0, 10.9, 0.8), HALF)}
    # the cap, and the moustache with it, are not the head's: they stay when it comes to pieces
    out["cap"] = ("base", (0.0, 10.9, 0.8), ())
    out["tip"] = ("cap", (-0.2, 13.8, -0.3), ())
    out["whiskL"] = ("cap", (0.3, 11.15, 2.95), ())
    out["whiskR"] = ("cap", (-0.3, 11.15, 2.95), ())
    for s, side in (("L", 1), ("R", -1)):
        flip = (side, 1, 1)
        out["arm" + s] = ("chest", tuple(SHOULDER * flip), THIRDS)
        out["fore" + s] = ("arm" + s, tuple(ELBOW * flip), HALF)
        out["hand" + s] = ("fore" + s, tuple(WRIST * flip), ())
        out["thigh" + s] = ("hips", tuple(HIP * flip), HALF)
        out["shin" + s] = ("thigh" + s, tuple(KNEE * flip), ())
    parent = "hips"
    for name, at in FOG:
        out[name] = (parent, at, ())
        parent = name
    out["mop"] = ("base", tuple(GRIP), ())
    out["swab"] = ("mop", tuple(GRIP + (0, ABOVE, 0)), ())
    out["pail"] = ("base", tuple(PAIL), ())
    out["puff"] = ("base", tuple(PUFF), ())     # the fog it comes to pieces in
    return out


def hangs(name, side, p):
    """The parts the corners of a piece hang on."""
    s = "L" if side > 0 else "R"
    if name == "hand":
        return ["hand" + s] * len(p)
    if name == "body":
        out = []
        for q in p:
            if q[0] > 1.7 and q[1] > 9.1:
                out.append(f"arm{s}~0.33")
            else:
                y = q[1]
                out.append("hips" if y < 7.0 else "chest~0.5" if y < 8.2 else "chest" if y < 10.3 else "neck")
        return out
    if name == "cap":
        return ["tip" if q[2] < -0.45 and q[1] > 12.9 else "cap" for q in p]
    return ["neck" if q[1] < 10.1 else "head" for q in p]


def placed(name, side, p, n):
    """The hand is made about its wrist, fingers down, and leans as the arm does."""
    if name != "hand":
        return p, n
    way = unit((WRIST - ELBOW) * (side, 1, 1))
    z = unit(np.array([0.0, 0.0, 1.0]) - way * way[2])
    y = -way
    r = np.column_stack([np.cross(y, z), y, z])
    return p @ r.T + WRIST * (side, 1, 1), n @ r.T


SIDES = {"hand": (1, -1)}

# --- its skin -------------------------------------------------------------------------------------

INK = tone(0.06, 0.09, 0.10)
FLESH = tone(0.25, 0.37, 0.35), tone(0.58, 0.74, 0.64), tone(0.86, 0.96, 0.84)
NAVY = tone(0.07, 0.10, 0.17), tone(0.17, 0.26, 0.38), tone(0.33, 0.46, 0.56)
CREAM = tone(0.42, 0.43, 0.39), tone(0.79, 0.78, 0.65), tone(0.97, 0.95, 0.80)
WOOL = tone(0.08, 0.15, 0.17), tone(0.20, 0.34, 0.35), tone(0.38, 0.56, 0.52)
GLOW = tone(0.82, 1.0, 0.78)


def stuff(spots, table, colours, grain=0.2, size=2.0):
    dark, middle, light = colours
    lit = np.clip(0.08 + 0.72 * spots.open ** 1.2 + 0.24 * spots.way[:, 1] + grain * (spots.cloth(table, size) - 0.5),
                  0, 1)
    out = mix(mix(dark, middle, smooth(0.05, 0.6, lit)), light, 0.85 * smooth(0.55, 1.0, lit))
    return out * (0.62 + 0.38 * smooth(0.1, 0.8, spots.near))[:, None]


def paint_body(spots, table):
    """Hoops of faded navy and cream, a belt of rope, and damp at the hem."""
    p = spots.at
    hoop = smooth(0.42, 0.5, np.abs((p[:, 1] / 0.95) % 1 - 0.5) * 2)
    out = mix(stuff(spots, table, CREAM), stuff(spots, table, NAVY), hoop)
    collar = smooth(10.25, 10.35, p[:, 1])
    out = mix(out, stuff(spots, table, NAVY), collar)
    belt = smooth(0.34, 0.26, np.abs(p[:, 1] - 6.25))
    twist = 0.7 + 0.3 * np.sin(np.arctan2(p[:, 0], p[:, 2]) * 22 + p[:, 1] * 9)
    out = mix(out, tone(0.62, 0.52, 0.34) * twist[:, None], belt)
    out = mix(out, stuff(spots, table, NAVY), smooth(6.0, 5.9, p[:, 1]))
    return mix(out, out * (0.62, 0.78, 0.76), smooth(0.55, 0.7, spots.cloth(table, 3.0, 3)))


def paint_head(spots, table):
    """Stubble, a red-less nose, and a mouth that turns down at its corners."""
    p, out = spots.at, stuff(spots, table, FLESH, 0.14, 2.0)
    x, y, z = np.abs(p[:, 0]), p[:, 1], p[:, 2]
    front = smooth(1.9, 2.2, z)
    stubble = smooth(11.0, 10.6, y) * smooth(0.45, 0.6, spots.cloth(table, 0.4, 2))
    out = mix(out, out * (0.72, 0.82, 0.86), 0.7 * stubble)
    out = mix(out, tone(0.42, 0.52, 0.66), 0.8 * smooth(0.6, 0.2, np.hypot(x, y - 11.55)) * front)
    mouth = 10.72 - 0.20 * x * x
    out = mix(out, INK, 0.9 * smooth(0.14, 0.05, np.abs(y - mouth)) * (x < 1.1) * front)
    return mix(out, out * 0.55, smooth(12.0, 12.35, y))                              # the shade of the cap


def paint_cap(spots, table):
    """Knitted: rows of stitches, a ribbed brim, and two lights that show through the wool."""
    p, out = spots.at, stuff(spots, table, WOOL, 0.3, 1.2)
    a = np.arctan2(p[:, 0], p[:, 2] - 1.0)
    brim = smooth(12.5, 12.35, p[:, 1] - 0.12 * np.cos(a))
    stitch = np.abs((p[:, 1] / 0.34 + 0.45 * np.abs((a * 5.5) % 1 - 0.5)) % 1 - 0.5)
    out = mix(out, out * 0.62, smooth(0.20, 0.05, stitch) * (1 - brim))
    rib = np.abs((a * 7.0) % 1 - 0.5)
    out = mix(out, stuff(spots, table, CREAM, 0.3) * (0.62 + 0.75 * rib)[:, None], brim * 0.85)
    out = mix(out, stuff(spots, table, NAVY), smooth(0.16, 0.10, np.abs(p[:, 1] - 12.95)))
    for side in (1, -1):
        d = np.hypot((p[:, 0] - side * CAP_EYES[0]) / 1.25, p[:, 1] - CAP_EYES[1]) + 10 * (p[:, 2] < 1.8)
        out = mix(out, tone(0.45, 0.80, 0.62), 0.85 * smooth(0.62, 0.12, d))
        out = mix(out, GLOW, smooth(0.26, 0.10, d))
    return out


def paint_hand(spots, table):
    out = stuff(spots, table, FLESH, 0.14, 1.0)
    for x in (-0.24, 0.02, 0.28):                                                    # between its fingers
        d = np.abs(spots.at[:, 2] - x)
        out = mix(out, out * 0.5, smooth(0.07, 0.02, d) * smooth(-0.85, -1.05, spots.at[:, 1]))
    return out


COATS = {"body": paint_body, "head": paint_head, "cap": paint_cap, "hand": paint_hand}

# --- what it wears and carries --------------------------------------------------------------------


def jersey(h, w):
    y, x = across(h, w)
    hoop = smooth(0.42, 0.5, np.abs((y * 3.5) % 1 - 0.5) * 2)
    return mix(tone(0.76, 0.76, 0.63), tone(0.15, 0.23, 0.35), hoop) * (0.84 + 0.2 * np.sin(x * math.pi))[..., None]


def arm(h, w):
    y, x = across(h, w)
    out = mix(tone(0.45, 0.60, 0.53), tone(0.76, 0.90, 0.78), np.sin(x * math.pi))
    return mix(out, tone(0.20, 0.30, 0.55), 0.55 * smooth(0.06, 0.02, np.abs(np.hypot(x - 0.5, y - 0.45) - 0.14)))


def trousers(h, w):
    y, x = across(h, w)
    out = mix(tone(0.17, 0.20, 0.22), tone(0.36, 0.40, 0.40), np.sin(x * math.pi) * 0.7 + noise(h, w, 8, 8, 41) * 0.3)
    patch = (np.abs(x - 0.42) < 0.2) & (np.abs(y - 0.55) < 0.16)
    out = np.where(patch[..., None], tone(0.45, 0.36, 0.26), out)
    return out * (1 - 0.3 * smooth(0.7, 1.0, y))[..., None]


def strand(h, w):
    """Wet grey cords of the mop."""
    y, x = across(h, w)
    out = mix(tone(0.42, 0.47, 0.44), tone(0.82, 0.86, 0.76), np.abs(np.sin(x * math.pi * 3 + y * 5)))
    return mix(out, tone(0.24, 0.34, 0.33), smooth(0.45, 1.0, y))


def staves(h, w):
    y, x = across(h, w)
    out = mix(tone(0.20, 0.13, 0.09), tone(0.48, 0.34, 0.20), noise(h, w, 16, 3, 43))
    out = mix(out, tone(0.08, 0.05, 0.04), smooth(0.10, 0.03, np.abs((x * 7) % 1 - 0.5)))
    band = smooth(0.09, 0.06, np.abs(y - 0.16)) + smooth(0.09, 0.06, np.abs(y - 0.82))
    return mix(out, tone(0.36, 0.45, 0.46), band)


def rags(h, w):
    """A ribbon of fog: pale, and darker toward its end."""
    y, x = across(h, w)
    out = mix(tone(0.62, 0.80, 0.70), tone(0.30, 0.48, 0.47), y)
    return mix(out, tone(0.85, 0.98, 0.86), noise(h, w, 6, 12, 47) * (1 - y))


PATCHES = Patches(GEAR, {
    "jersey": (0, 0, 64, 96), "arm": (64, 0, 48, 96), "trousers": (112, 0, 64, 96), "strand": (176, 0, 32, 96),
    "staves": (0, 96, 128, 64), "wood": (208, 0, 32, 96), "rags": (128, 96, 48, 96), "whisk": (176, 96, 32, 64),
    "rope": (208, 96, 32, 32), "iron": (208, 128, 32, 32), "water": (0, 160, 64, 32)})
PAINTS = {"jersey": jersey, "arm": arm, "trousers": trousers, "strand": strand, "staves": staves, "wood": wood,
          "rags": rags, "whisk": plain(0.62, 0.70, 0.60), "rope": plain(0.55, 0.47, 0.32),
          "iron": plain(0.34, 0.42, 0.44), "water": plain(0.45, 0.70, 0.62)}


def arms(t, s, side):
    flip = np.array([side, 1, 1])
    a, b, c = SHOULDER * flip, ELBOW * flip, WRIST * flip
    hung = [f"arm{s}~0.33", f"arm{s}~0.67", "arm" + s, f"fore{s}~0.5", "fore" + s]
    t.group += 1
    # a wide sleeve, rolled up to just past the elbow
    line = [a, (a + b) / 2, b, b + (c - b) * 0.22]
    t.cord(line, [0.70, 0.60, 0.56, 0.62], 7, "jersey", lambda i, k: [f"arm{s}~0.33", f"arm{s}~0.67", "arm" + s,
                                                                      f"fore{s}~0.5"][i], side=(0, 0, 1))
    t.group += 1
    t.cord([b + (c - b) * 0.18, b + (c - b) * 0.55, c], [0.40, 0.44, 0.34], 6, "arm",
           lambda i, k: hung[3 + (i > 0)], side=(0, 0, 1))


def leg(t, s, side):
    flip = np.array([side, 1, 1])
    a, b = HIP * flip, KNEE * flip
    t.group += 1
    t.cord([a + (0, 0.2, 0), (a + b) / 2, b], [0.82, 0.66, 0.60], 7, "trousers",
           lambda i, k: ["hips", f"thigh{s}~0.5", "shin" + s][i], side=(0, 0, 1))
    for k in range(5):                  # its torn ends
        ang = 2 * math.pi * (k + 0.3 * side) / 5
        out = np.array([math.sin(ang), 0.0, math.cos(ang)])
        over = np.array([out[2], 0.0, -out[0]]) * 0.38
        top = b + out * 0.55
        tip = top + out * 0.18 + (0, -0.75 - 0.3 * (k % 3), 0)
        t.sheet([[top - over, top + over], [tip - over * 0.08, tip + over * 0.08]], "trousers", "shin" + s,
                "trousers", thick=0.04, out=b)


def fog(t):
    """Below the knees, nothing but a tail of it: ragged ribbons that hang one in another."""
    spine = [np.array((0.0, 5.0, 0.0))] + [np.array(at, float) for _, at in FOG] + [FOG_END]
    names = ["hips", "fog1", "fog2", "fog3", "fog3"]
    wide = [1.25, 1.2, 0.85, 0.5, 0.06]
    t.group += 1
    t.cord(spine, [0.9, 0.75, 0.55, 0.32, 0.03], 7, "rags", lambda i, k: names[i], side=(1, 0, 0))
    for k in range(7):
        ang = 2 * math.pi * k / 7 + 0.3
        rows = []
        for i, (p, w) in enumerate(zip(spine[1:], wide[1:])):
            out = np.array([math.sin(ang + 0.5 * i), 0.0, math.cos(ang + 0.5 * i)])
            over = np.array([out[2], 0.0, -out[0]]) * w * 0.34
            at = p + out * (w + 0.1) + (0, 0.35 * (k % 2), 0)
            rows.append([at - over, at + over])
        t.sheet(rows, "rags", lambda i, c: names[i + 1], "rags", thick=0.04, out=(0, 2.5, -0.8))


def mop(t):
    low, high = GRIP - (0, BELOW, 0), GRIP + (0, ABOVE, 0)
    t.group += 1
    t.cord([low, GRIP, high], [0.19, 0.21, 0.21], 6, "wood", "mop", side=(1, 0, 0), tip=True)
    t.group += 1
    t.turned(high + (0, -0.45, 0), (0, 1, 0), [(0.0, 0.24), (0.05, 0.42), (0.75, 0.46), (0.95, 0.16)], 8, "rope",
             "swab")
    for k in range(14):                 # the cords: up out of the head and then down, heavy with water
        a = 2 * math.pi * k / 14
        out = np.array([math.sin(a), 0.0, math.cos(a)])
        over = np.array([out[2], 0.0, -out[0]]) * 0.24
        r, drop = 1.05 + 0.18 * (k % 3), 1.9 + 0.55 * (k * 5 % 4)
        rows = [[high + out * x + (0, y, 0) - over * w, high + out * x + (0, y, 0) + over * w]
                for x, y, w in ((0.2, 0.2, 0.8), (r * 0.8, 0.45, 1.0), (r, -0.55, 1.0), (r * 0.95, -drop, 0.55))]
        t.sheet(rows, "strand", "swab", "strand", thick=0.05, out=high + (0, -0.8, 0))


def pail(t):
    at = PAIL
    t.group += 1
    t.turned(at + (0, -PAIL_DEEP, 0), (0, 1, 0), [(0.0, 0.02), (0.02, 0.72), (PAIL_DEEP, 0.95),
                                                  (PAIL_DEEP + 0.02, 0.83), (0.45, 0.66), (0.43, 0.02)], 10,
             "staves", "pail", around=2.0)
    t.group += 1
    bow = [at + (math.cos(a) * 0.9, math.sin(a) * 0.85, 0.0) for a in (math.pi * k / 6 for k in range(7))]
    t.cord(bow, [0.09] * 7, 4, "iron", "pail", side=(0, 0, 1))


def whiskers(t):
    """A walrus's moustache, and what drips from it."""
    for s, side in (("L", 1), ("R", -1)):
        root = np.array((0.12 * side, 11.28, 3.05))
        for k, (x, drop, thick) in enumerate(((1.0, 1.15, 0.36), (1.5, 1.85, 0.30), (0.55, 1.6, 0.26))):
            line = [root, root + (side * x * 0.6, -0.1, 0.1 - 0.15 * k),
                    root + (side * x, -drop * 0.55, -0.2 - 0.2 * k), root + (side * x * 1.1, -drop, -0.25 - 0.2 * k)]
            t.group += 1
            t.cord(line, [0.2, thick, thick * 0.6, 0.02], 5, "whisk", "whisk" + s, side=(0, 0, 1))
        end = root + (side * 1.65, -2.05, -0.4)
        t.group += 1
        t.turned(end, (0, -1, 0), [(0.0, 0.02), (0.22, 0.13), (0.34, 0.12), (0.42, 0.01)], 6, "water", "whisk" + s)


def dress(t):
    for s, side in (("L", 1), ("R", -1)):
        arms(t, s, side)
        leg(t, s, side)
    fog(t)
    mop(t)
    pail(t)
    whiskers(t)
    t.group += 1                        # the bobble of its cap
    t.turned((-0.6, 13.75, -1.45), unit((-0.3, -0.5, -1.0)), [(-0.3, 0.05), (-0.15, 0.36), (0.2, 0.42),
                                                              (0.5, 0.04)], 8, "rope", "tip")
    t.group += 1                        # the rope its bucket hangs by
    t.cord([PAIL + (-0.6, 1.5, -0.3), PAIL + (-0.25, 1.35, -0.1), PAIL + (0, 0.86, 0)], [0.1] * 3, 4, "rope", "pail",
           side=(0, 0, 1))


def glows(rig, light):
    """What is light and not cloth: the two lights behind the wool, and a pale breath round its tail."""
    out = []
    for name, joint, places in (
            ("eyeglow", "cap", [(CAP_EYES * (s, 1, 1) + (0, 0, 0.12), 0.34, "dim", "glow") for s in (1, -1)]),
            ("breath1", "fog1", [((0.0, 3.3, -0.1), 1.9, "dim", "glow")]),
            ("breath2", "fog2", [((0.0, 2.0, -0.9), 1.6, "dim", "glow")]),
            ("breath3", "fog3", [((0.0, 1.0, -2.0), 1.2, "dim", "glow")]),
            ("cloud", "puff", [(PUFF + at, big, "dim", "glow") for at, big in
                               (((0, 0, 0), 3.4), ((1.8, -2.0, 0.3), 2.3), ((-1.7, -1.4, -0.2), 2.5),
                                ((0.4, 2.2, -0.4), 2.0))])):
        part = Part(name)
        for at, big, colour, kind in places:
            planes = (((1, 0, 0), (0, 1, 0)),) if joint == "cap" else (((1, 0, 0), (0, 1, 0)),
                                                                        ((0, 0, 1), (0, 1, 0)))
            for u, v in planes:
                u, v = np.array(u, float) * big, np.array(v, float) * big
                q = [((*rig.corner(joint, np.asarray(at) + u * a + v * b, (0, 1, 0)),
                       light_at(kind, 0.5 + 0.5 * a, 0.5 + 0.5 * b)))
                     for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
                for f in ((0, 1, 2), (0, 2, 3)):
                    part.face(light[colour], *(q[k] for k in f))
        out.append(part)
    return out


def coloured(*rgb):
    """The lights' picture in a colour: in a body the corners carry none."""
    grey = lights().rgba[..., :1].astype(float) / 255
    out = np.clip(grey * np.array(rgb), 0, 1)
    alpha = np.full((*grey.shape[:2], 1), 255.0)
    return Picture(np.concatenate([out * 255, alpha], axis=2).astype(np.uint8), "rgb565")


def pictures(skin_flat):
    sheet = Sheet(skin_flat, {n: shape.PIECES[n][0]() for n in shape.PIECES}, SKIN)
    table = noise(256, 256, 8, 8, 97)
    coats = {n: COATS[n](spots, table) for n, spots in sheet.spots.items()}
    return {"dh_skin": sheet.picture(coats), "dh_gear": opaque(np.clip(PATCHES.lay(PAINTS), 0, 1), mipmaps=True),
            "dh_pale": coloured(0.55, 0.95, 0.68), "dh_dim": coloured(0.16, 0.34, 0.28)}


def build(skin_flat):
    """The rig with all its corners on it, at rest: its root is rig.root."""
    rig = Rig(joints())
    under = Part("skin")
    wear(rig, skin_flat, shape, hangs, placed, Paint("dh_skin", lit=1.0), under, SIDES)
    things = Things(PATCHES)
    dress(things)
    lay(rig, things, under, Paint("dh_gear", lit=1.0))
    rig.root.add(under)                 # what it is seen through comes last
    for part in glows(rig, {"pale": Paint("dh_pale", blend="light"), "dim": Paint("dh_dim", blend="light")}):
        rig.root.add(part)
    rig.root.add(Part("aim", np.array(AIM)))
    return rig
