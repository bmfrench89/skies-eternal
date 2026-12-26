"""Ikazuchi, the Thunder Oni: his skin and what he wears, painted and hung on his bones."""

import math

import numpy as np

import ikazuchi_shape as shape
from bones import Rig, about, unit
from gear import Patches, Things
from ikazuchi_shape import ANKLE, ELBOW, HANDLE, HIP, JOINTS, KNEE, SHOULDER, WRIST
from paint import Sheet, mix, noise, opaque, smooth
from pearl_file import Paint, Part      # noqa: I001  (paint.py finds its folder)

SKIN, GEAR = 512, 256
AIM = (0.0, 20.0, 3.0)
THIRDS, QUARTERS, HALF = (0.33, 0.67), (0.25, 0.5, 0.75), (0.5,)


def joints():
    def on(name, side):
        x, y, z = JOINTS[name]
        return x * side, y, z
    out = {"pelvis": (None, JOINTS["pelvis"], ())}
    for name, parent in (("belly", "pelvis"), ("waist", "belly"), ("chest", "waist"), ("neck", "chest"),
                         ("head", "neck")):
        out[name] = (parent, JOINTS[name], HALF)
    out["jaw"] = ("head", JOINTS["jaw"], ())
    for s, side in (("L", 1), ("R", -1)):
        out["arm" + s] = ("chest", on("arm", side), THIRDS)
        out["fore" + s] = ("arm" + s, on("fore", side), QUARTERS)
        out["hand" + s] = ("fore" + s, on("hand", side), HALF)
        out["thigh" + s] = ("pelvis", on("thigh", side), THIRDS)
        out["shin" + s] = ("thigh" + s, on("shin", side), QUARTERS)
        out["foot" + s] = ("shin" + s, on("foot", side), HALF)
        out["mane" + s] = ("head", (0.6 * side, 30.4, 0.0), ())
    out["maneB"] = ("head", (0.0, 30.0, -0.6), ())
    out["beard"] = ("jaw", (0.0, 25.4, 3.2), ())
    out["ring"] = ("chest", (0.0, 20.0, -5.0), ())
    out["flapF"] = ("pelvis", (0.0, 12.6, 4.4), ())
    out["flapB"] = ("pelvis", (0.0, 12.6, -4.0), ())
    out["tails"] = ("pelvis", (2.6, 12.6, 4.9), ())
    return out


# --- which part a corner of the skin goes with ----------------------------------------------------

SPINE = [("pelvis", 11.5), ("belly~0.5", 13.0), ("belly", 14.2), ("waist~0.5", 15.6), ("waist", 17.0),
         ("chest~0.5", 18.4), ("chest", 19.8), ("neck~0.5", 24.6), ("neck", 25.6), ("head~0.5", 26.7), ("head", 27.8)]


def share_of(before, joint, shares, t):
    """The part that takes the share nearest to t: 0 the bone before the joint, 1 the one after."""
    steps = [(0.0, before), *((s, f"{joint}~{s}") for s in shares), (1.0, joint)]
    return min(steps, key=lambda q: abs(q[0] - t))[1]


def hang_body(p):
    """The parts the corners of the body (the side +x) hang on, L for the side."""
    clay = shape.body()
    d = {k: clay.far(p, only=(k,)) for k in ("torso", "arm", "leg")}
    fore, up, down = unit(WRIST - ELBOW), unit(ELBOW - SHOULDER), unit(ANKLE - KNEE)
    out = []
    for i, q in enumerate(p):
        spine = min(SPINE, key=lambda s: abs(s[1] - q[1]))[0]
        own = smooth(-0.9, 0.9, d["torso"][i] - d["arm"][i]) if q[0] > 3.5 else 0.0
        t = own * smooth(-2.2, 2.6, (q - SHOULDER) @ unit((0.9, -0.45, 0.0)))
        if t > 0.9:
            t = np.clip((q - ELBOW) @ unit(up + fore) / 2.6 + 0.5, 0, 1)
            w = np.clip((q - WRIST) @ fore / 1.4 + 0.5, 0, 1)
            out.append(share_of("foreL", "handL", HALF, w) if w > 0.25 else share_of("armL", "foreL", QUARTERS, t))
            continue
        if t > 0.16:
            out.append(share_of(spine, "armL", THIRDS, t))
            continue
        own = smooth(-0.8, 0.8, d["torso"][i] - d["leg"][i]) if q[1] < 13 else 0.0
        t = own * smooth(0.0, 1.6, q[0]) * smooth(12.4, 8.6, q[1])
        if t > 0.9:
            t = np.clip((q - KNEE) @ unit(unit(KNEE - HIP) + down) / 2.8 + 0.5, 0, 1)
            w = np.clip((ANKLE[1] + 0.5 - q[1]) / 1.4 + 0.5, 0, 1)
            out.append(share_of("shinL", "footL", HALF, w) if w > 0.25 else share_of("thighL", "shinL", QUARTERS, t))
        else:
            out.append(share_of("pelvis", "thighL", THIRDS, t) if t > 0.16 else spine)
    return out


def rest_hand(side):
    """How a hand of the clay stands at rest: its +y goes on with the arm, its thumb looks ahead."""
    way = unit((WRIST - ELBOW) * (side, 1, 1))
    thumb = unit(np.array([0.0, 0.0, 1.0]) - way * way[2])
    if side < 0:
        thumb = -thumb          # the other hand's thumb is on its -x
    return np.column_stack([thumb, way, np.cross(thumb, way)])


GROWN = 1.18        # his hands, against their clay


def skin(rig, sheet_of, paint, under):
    """All skin: every piece's corners on their parts, its faces on `under`, the last part of the tree."""
    count = 0
    for name in shape.PIECES:
        piece, clay = sheet_of[name], shape.PIECES[name][0]()
        p = np.array(piece["places"])
        n = clay.way(p, 0.12)
        if name in shape.MIRRORED:      # the middle belongs to both halves
            n[p[:, 0] < 1e-6, 0] = 0
        sides = (1, -1) if name in shape.MIRRORED else (1,) if name == "claw" else (-1,)
        for side in sides:
            s = "L" if side > 0 else "R"
            q, m = p * (side, 1, 1), n * (side, 1, 1)
            if name in ("fist", "claw"):
                r = rest_hand(side)
                q, m = q * GROWN @ r.T + WRIST * (side, 1, 1), m @ r.T
                hangs = ["hand" + s] * len(p)
            elif name == "body":
                hangs = [h.replace("L", s) for h in hang_body(p)]
            else:
                hangs = [name] * len(p)
            made = {}

            def corner(i, uv):
                key = (i, tuple(uv))
                if key not in made:
                    made[key] = (*rig.corner(hangs[i], q[i], m[i]), tuple(uv))
                return made[key]
            for face, flat in zip(piece["faces"], piece["uvs"]):
                c = [corner(i, uv) for i, uv in zip(face, flat)]
                under.face(paint, *(c if side > 0 else c[::-1]))
            count += len(made)
    return count


# --- the paint ------------------------------------------------------------------------------------

def tone(*rgb):
    return np.array(rgb, float)


DEEP, RED, WARM = tone(0.27, 0.04, 0.10), tone(0.74, 0.12, 0.10), tone(0.95, 0.38, 0.22)
GOLD, INK = tone(1.0, 0.80, 0.30), tone(0.10, 0.07, 0.13)


def flesh(spots, table):
    """Red skin: dark and cool in the creases, warm where the light of the sky falls."""
    grain = spots.cloth(table, 14.0) - 0.5
    fine = spots.cloth(table, 3.6, 1) - 0.5
    up = spots.way[:, 1]
    lit = np.clip(0.18 + 0.72 * spots.open ** 1.3 + 0.20 * up + 0.30 * grain + 0.10 * fine, 0, 1)
    out = mix(DEEP, RED, smooth(0.0, 0.55, lit))
    out = mix(out, WARM, 0.75 * smooth(0.52, 1.0, lit))
    out *= (0.55 + 0.45 * smooth(0.1, 0.8, spots.near))[:, None]
    out *= (1 + 0.28 * np.clip(-spots.bend, -0.9, 1.0))[:, None]        # edges catch the light, folds do not
    return out


def zigzag(along, across, teeth, high):
    """How far a point is over a jagged line round a limb."""
    saw = np.abs(((across * teeth) % 1.0) * 2 - 1)
    return along - saw * high


def paint_body(spots, table):
    out, p = flesh(spots, table), spots.at
    front = smooth(0.1, 0.7, spots.way[:, 2])
    out = mix(out, out * (1.10, 1.22, 1.15) + (0.05, 0.05, 0.03), front * smooth(8, 13, p[:, 1]) * (p[:, 0] < 6.5))
    q = np.hypot(p[:, 0] - 3.5, p[:, 1] - 20.6) + 4 * (spots.way[:, 2] < 0.2)
    out = mix(out, DEEP * 1.5, 0.75 * smooth(0.62, 0.42, q))
    # thunder drawn on him in ink with a gold edge: two jagged bands round each upper arm and each calf
    up = unit(ELBOW - SHOULDER)
    a = (p - SHOULDER) @ up
    side = np.cross(up, (0, 0, 1))
    r = p - SHOULDER - a[:, None] * up
    round_it = np.arctan2(r @ side, r[:, 2]) / (2 * math.pi)
    arm = (p[:, 0] > 7.0) & (a > 0.8) & (a < 6.0) & (p[:, 1] > 15)
    b = p[:, 1] - 4.6
    leg = (p[:, 1] < 7.5) & (p[:, 1] > 2.6)
    round_leg = np.arctan2(p[:, 0] - 5.2, p[:, 2]) / (2 * math.pi)
    for on, line in ((arm, zigzag(a - 2.6, round_it, 6, 1.0)), (arm, zigzag(a - 4.1, round_it, 6, 1.0)),
                     (leg, zigzag(b + 0.4, round_leg, 5, 0.9))):
        lines = np.abs(line)
        shade = (0.55 + 0.45 * spots.open)[:, None]
        out = np.where((on & (lines < 0.52))[:, None], mix(out, GOLD * shade, smooth(0.52, 0.42, lines)), out)
        out = np.where((on & (lines < 0.36))[:, None], mix(out, INK, smooth(0.36, 0.28, lines)), out)
    return out


def paint_head(spots, table):
    out, p, clay = flesh(spots, table), spots.at, spots.clay
    nose = smooth(2.0, 0.7, np.linalg.norm(p - (0.3, 28.6, 6.2), axis=1))
    out = mix(out, out * (1.05, 0.72, 0.72) + (0.04, 0, 0), 0.7 * nose)
    ear = smooth(4.4, 6.0, p[:, 0])
    out = mix(out, out * (0.9, 0.55, 0.6), 0.6 * ear)
    rim = smooth(0.42, 0.10, np.abs(clay.far(p, only=("eye",)))) * (p[:, 2] > 3)
    out = mix(out, INK, 0.92 * rim)
    eye = np.abs(clay.far(p, only=("eye",))) < np.abs(clay.far(p, only=("skin",)))
    eye &= (p[:, 2] > 3.6) & (p[:, 1] > 28.2) & (p[:, 1] < 31.2)
    q = np.hypot((p[:, 0] - 1.62) * 1.0, p[:, 1] - 29.52)
    ball = mix(tone(1.0, 0.95, 0.55), tone(1.0, 0.66, 0.10), smooth(0.25, 0.95, q))
    ball = mix(ball, tone(0.25, 0.05, 0.02), smooth(0.30, 0.22, q))
    ball = mix(ball, INK, smooth(0.35, 0.75, p[:, 1] - 29.65) * 0.6)
    out = np.where(eye[:, None], ball, out)
    inside = clay.far(p, only=("mouth",))
    return mix(out, tone(0.16, 0.02, 0.05), smooth(-0.15, 0.1, 0.3 - np.abs(inside)) * (p[:, 1] < 27.5))


def paint_jaw(spots, table):
    out, p = flesh(spots, table), spots.at
    lip = smooth(0.75, 0.35, np.abs(p[:, 1] - 26.5)) * smooth(2.2, 4.6, p[:, 2])
    out = mix(out, out * (0.75, 0.45, 0.5), 0.6 * lip)
    gum = (spots.way[:, 1] > 0.3) & (p[:, 2] < 5.35) & (p[:, 1] > 25.2)
    return np.where(gum[:, None], tone(0.18, 0.03, 0.06), out)


def paint_hand(spots, table):
    out, p = flesh(spots, table), spots.at
    tips = smooth(5.0, 6.5, p[:, 1]) if spots.at[:, 1].max() > 6 else 0 * p[:, 1]
    return mix(out, out * (0.8, 0.5, 0.55), 0.5 * tips)


COATS = {"body": paint_body, "head": paint_head, "jaw": paint_jaw, "fist": paint_hand, "claw": paint_hand}


def tiger(h, w):
    y, x = np.arange(h)[:, None] / h * np.ones(w), np.arange(w)[None] / w * np.ones((h, 1))
    a, b = noise(h, w, 4, 4, 5), noise(h, w, 8, 6, 6)
    fur = noise(h, w, 32, 64, 7)
    out = mix(tone(0.86, 0.42, 0.06), tone(1.0, 0.72, 0.22), smooth(0.1, 0.9, y + 0.5 * (a - 0.5)))
    band = np.sin(2 * math.pi * (y * 4.5 + 0.55 * (a - 0.5) * 2 + 0.35 * np.sin(2 * math.pi * x * 2)))
    wide = 0.62 + 0.6 * (b - 0.5)
    out = mix(out, tone(0.13, 0.06, 0.05), smooth(wide - 0.12, wide + 0.12, band))
    out = mix(out, tone(1.0, 0.94, 0.80), smooth(0.90, 0.97, y))
    out *= (0.78 + 0.34 * fur)[..., None]
    return out * (0.62 + 0.38 * smooth(0.0, 0.25, y))[..., None]


def hair(h, w):
    y, x = np.arange(h)[:, None] / h * np.ones(w), np.arange(w)[None] / w * np.ones((h, 1))
    strands = noise(h, w, 2, 12, 11)
    out = mix(tone(0.36, 0.38, 0.60), tone(0.93, 0.93, 0.97), smooth(0.02, 0.55, y + 0.35 * (strands - 0.5)))
    out = mix(out, tone(1.0, 0.96, 0.72), smooth(0.6, 1.0, y))
    out *= (0.72 + 0.42 * strands)[..., None]
    return out * (0.80 + 0.20 * np.cos((x - 0.5) * 2.6))[..., None]


def horn(h, w):
    y, x = np.arange(h)[:, None] / h * np.ones(w), np.arange(w)[None] / w * np.ones((h, 1))
    out = mix(tone(0.44, 0.22, 0.06), tone(1.0, 0.80, 0.30), smooth(0.0, 0.5, y))
    out = mix(out, tone(1.0, 0.97, 0.80), smooth(0.55, 1.0, y))
    rings = 0.5 + 0.5 * np.sin(2 * math.pi * y * 9)
    out *= (0.72 + 0.32 * smooth(0.1, 0.6, rings) * smooth(0.95, 0.6, y) + 0.32 * smooth(0.6, 0.95, y))[..., None]
    return out * (0.82 + 0.22 * np.sin(x * math.pi))[..., None]


def ivory(h, w):
    y = np.arange(h)[:, None] / h * np.ones(w)
    return mix(tone(0.62, 0.42, 0.24), tone(1.0, 0.95, 0.80), smooth(0.0, 0.5, y)) * \
        (0.86 + 0.2 * noise(h, w, 2, 8, 3))[..., None]


def drum_skin(h, w):
    """The three commas of thunder, going round."""
    y, x = np.mgrid[0:h, 0:w]
    x, y = (x + 0.5) / w * 2 - 1, (y + 0.5) / h * 2 - 1
    r = np.hypot(x, y)
    out = mix(tone(0.98, 0.93, 0.80), tone(0.84, 0.72, 0.52), smooth(0.3, 0.9, r))
    dark = np.zeros((h, w))
    for k in range(3):
        a = 2 * math.pi * k / 3
        for s in range(40):         # a round head and a tail that thins as it goes round
            t = s / 39
            b = a + t * 1.9
            d = np.hypot(x - math.cos(b) * (0.33 + 0.33 * t), y - math.sin(b) * (0.33 + 0.33 * t))
            dark = np.maximum(dark, smooth(0.03, -0.03, d - 0.20 * (1 - t) ** 0.75))
    out = mix(out, INK, dark)
    out = mix(out, tone(0.72, 0.42, 0.12), smooth(0.80, 0.84, r))
    stud = np.hypot(((np.arctan2(y, x) / (2 * math.pi) * 14) % 1 - 0.5) * 0.42, r - 0.905)
    return mix(out, tone(1.0, 0.86, 0.42), smooth(0.075, 0.045, stud))


def drum_side(h, w):
    y, x = np.arange(h)[:, None] / h * np.ones(w), np.arange(w)[None] / w * np.ones((h, 1))
    out = mix(tone(0.05, 0.20, 0.27), tone(0.10, 0.42, 0.48), np.sin(y * math.pi)) * \
        (0.85 + 0.3 * noise(h, w, 3, 6, 21))[..., None]
    edge = np.minimum(y, 1 - y)
    out = mix(out, tone(0.98, 0.76, 0.28), smooth(0.2, 0.15, edge))
    dots = np.hypot((x * 6 % 1 - 0.5) / 6 * w, (edge - 0.09) * h)
    return mix(out, tone(0.36, 0.20, 0.05), smooth(2.2, 1.4, dots))


def gold(h, w):
    y, x = np.arange(h)[:, None] / h * np.ones(w), np.arange(w)[None] / w * np.ones((h, 1))
    out = mix(tone(0.66, 0.36, 0.08), tone(1.0, 0.84, 0.38), np.clip(np.sin(y * math.pi) * 1.1, 0, 1))
    mark = np.abs(((x * 4) % 1) * 2 - 1) * 0.3 + 0.35
    return mix(out, tone(0.42, 0.18, 0.04), 0.8 * smooth(0.07, 0.03, np.abs(y - mark)))


def iron(h, w):
    y = np.arange(h)[:, None] / h * np.ones(w)
    a, b = noise(h, w, 4, 4, 31), noise(h, w, 16, 16, 32)
    out = mix(tone(0.13, 0.13, 0.19), tone(0.36, 0.37, 0.46), np.clip(a * 0.9 + 0.35 * b - 0.1, 0, 1))
    out = mix(out, tone(0.40, 0.20, 0.10), 0.5 * smooth(0.62, 0.8, b))
    return mix(out, tone(0.95, 0.72, 0.28), smooth(0.05, 0.03, np.abs(y - 0.94)) + smooth(0.05, 0.03, y))


def straw(h, w):
    """A twisted rope: the strands go round it aslant."""
    y, x = np.arange(h)[:, None] / h * np.ones(w), np.arange(w)[None] / w * np.ones((h, 1))
    turn = (x + y * 6) % 1
    out = mix(tone(0.48, 0.33, 0.14), tone(0.98, 0.88, 0.60), np.sin(turn * math.pi) ** 0.7)
    return out * (0.80 + 0.3 * noise(h, w, 24, 6, 41))[..., None]


def paper(h, w):
    y = np.arange(h)[:, None] / h * np.ones(w)
    fold = np.floor(y * 4) % 2
    return tone(0.97, 0.97, 1.0) * (0.80 + 0.2 * fold + 0.05 * noise(h, w, 4, 4, 51))[..., None]


def leather(h, w):
    y = np.arange(h)[:, None] / h * np.ones(w)
    turn = (y * 8 + np.arange(w)[None] / w) % 1
    return mix(tone(0.20, 0.08, 0.14), tone(0.46, 0.16, 0.22), np.sin(turn * math.pi) ** 0.6)


PATCHES = Patches(GEAR, {
    "tiger": (0, 0, 128, 128), "hair": (128, 0, 64, 128), "horn": (192, 0, 32, 128), "ivory": (224, 0, 32, 64),
    "leather": (224, 64, 32, 64), "drum skin": (0, 128, 128, 128), "drum side": (128, 128, 64, 48),
    "gold": (128, 176, 64, 32), "iron": (192, 128, 64, 80), "straw": (128, 208, 64, 48), "paper": (192, 208, 64, 48)})
PAINTS = {"tiger": tiger, "hair": hair, "horn": horn, "ivory": ivory, "leather": leather, "drum skin": drum_skin,
          "drum side": drum_side, "gold": gold, "iron": iron, "straw": straw, "paper": paper}

# --- what he wears --------------------------------------------------------------------------------

DRUMS, RING_AT, RING_WIDE = 7, np.array([0.0, 25.6, -7.6]), 11.6


def drum_places():
    """The drums on the ring, from his right hand side over his head to his left."""
    out = []
    for k in range(DRUMS):
        a = math.radians(90 + 38 * ((DRUMS - 1) / 2 - k))
        out.append(RING_AT + (math.cos(a) * RING_WIDE, math.sin(a) * RING_WIDE, 0.0))
    return out


def lock(t, root, way, bow, long, wide, joint, tips, steps=5, thick=0.42):
    """A lock of hair: a leaf that bows and comes to a point; its far part hangs on `tips`."""
    way, root = unit(way), np.asarray(root, float)
    bow = np.asarray(bow, float)
    points = [root + way * long * s + bow * long * s * s for s in np.linspace(0, 1, steps + 1)]
    radii = [wide * (0.75 + 1.4 * s * (1 - s)) * (1 - s ** 1.7) for s in np.linspace(0, 1, steps + 1)]
    t.group += 1
    side = np.cross(way, np.cross(root - (0.0, 29.8, 0.6), way))
    t.cord(points, radii, 6, "hair", lambda i, k: joint if i < 2 else tips, flat=thick,
           side=side if np.linalg.norm(side) > 1e-3 else (0, 1, 0), tip=True, around=2.0)


def dress(t):
    # the horns, out of his brow, up and then in
    for s in (1, -1):
        t.group += 1
        t.cord([(1.9 * s, 32.3, 3.4), (3.0 * s, 34.2, 4.3), (3.9 * s, 36.4, 3.9), (3.6 * s, 38.9, 2.6)],
               [1.05, 0.88, 0.6, 0.0], 8, "horn", "head", smooth=9, tip=True, around=2.0)
        t.group += 1
        t.turned((1.75 * s, 31.95, 3.25), (0.5 * s, 1.0, 0.42), [(-0.2, 1.2), (0.15, 1.38), (0.6, 1.3), (0.8, 1.05)],
                 8, "gold", "head")
        # the tusks, out of the lower jaw, and the teeth between them
        t.group += 1
        t.cord([(1.95 * s, 26.1, 5.0), (2.25 * s, 27.4, 5.75), (2.35 * s, 28.9, 5.7)], [0.52, 0.42, 0.0], 6, "ivory",
               "jaw", smooth=5, tip=True)
        for x, high in ((0.45, 0.55), (1.2, 0.6)):
            t.group += 1
            t.cord([(x * s, 26.5, 5.55 - 0.18 * x), (x * s, 26.5 + high, 5.6 - 0.18 * x)], [0.36, 0.0], 4, "ivory",
                   "jaw", tip=True, side=(1, 0, 0))
        # his brows burn upward
        for k, (x, y, z, long) in enumerate(((1.1, 30.9, 5.7, 2.0), (2.2, 31.5, 5.1, 2.5), (3.2, 31.9, 4.2, 2.6))):
            lock(t, (x * s, y, z), (0.75 * s, 0.62, 0.05), (0.0, 0.35, -0.15), long, 0.62, "head", "head", steps=3)
    # the mane: rows of locks round the back of the head, the lower ones sweep down
    for row, (high, count, long, wide, rise) in enumerate(((68, 5, 6.4, 1.5, 1.0), (40, 7, 7.6, 1.8, 0.62),
                                                          (10, 8, 7.4, 1.8, 0.12), (-18, 7, 6.2, 1.6, -0.55))):
        for k in range(count):
            a = math.radians(-118 + 236 * k / (count - 1)) + 0.07 * math.sin(5 * k + row)
            e = math.radians(high)
            out = np.array([math.sin(a) * math.cos(e), math.sin(e), -math.cos(a) * math.cos(e)])
            root = np.array([0.0, 29.9, 0.9]) + out * (3.6, 3.3, 3.7)
            way = out + (0.0, rise * 0.9, -0.25)
            tips = "maneB" if abs(out[0]) < 0.45 else "maneL" if out[0] > 0 else "maneR"
            more = 1 + 0.16 * math.sin(3 * k + 2 * row)
            lock(t, root, way, (0.0, 0.18 - 0.25 * (row == 3), -0.12), long * more, wide, "head", tips)
    # the beard, along the jaw
    for k in range(9):
        a = (k - 4) / 4
        x = 3.35 * math.sin(a * 1.45)
        z = 1.4 + 3.9 * math.cos(a * 1.45)
        root = (x, 25.35 + 1.5 * abs(a) ** 2, z)
        lock(t, root, (0.55 * a, -0.85, 0.42 * math.cos(a * 1.4)), (0.0, -0.05, 0.14), 4.0 - 1.1 * abs(a), 0.95,
             "jaw", "beard", steps=4)
    skirt(t)
    girdle(t)
    # bands of gold round his wrists and ankles
    for s, side in (("L", 1), ("R", -1)):
        way = unit((WRIST - ELBOW) * (side, 1, 1))
        t.group += 1
        t.turned(WRIST * (side, 1, 1) - way * 1.5, way, [(-0.3, 1.55), (0.0, 1.95), (1.1, 1.9), (1.4, 1.5)], 12,
                 "gold", "fore" + s)
        t.group += 1
        t.turned(ANKLE * (side, 1, 1) - (0, 0.1, 0), (0, 1, 0), [(-0.3, 1.45), (0.0, 1.95), (1.0, 1.9), (1.3, 1.5)],
                 12, "gold", "shin" + s)
    claws(t)
    drums(t)
    club(t)


def skirt(t):
    """A tiger's skin round his hips, with a ragged hem: its sides go with the thighs, front and back swing."""
    around, rows = 24, 5
    rings = []
    for i in range(rows):
        h = i / (rows - 1)
        ring = []
        for k in range(around):
            a = 2 * math.pi * k / around
            rag = (0.8 if k % 2 else -0.7) * (h == 1.0) + 0.6 * math.sin(3 * a + 1) * h
            wide = 1 + 0.30 * h ** 0.8 + 0.035 * math.sin(6 * a) * h
            ring.append((math.sin(a) * 5.35 * wide, 13.1 - 6.0 * h - rag, 0.1 + math.cos(a) * 4.9 * wide))
        rings.append(ring)

    def hangs(i, k):
        a = 2 * math.pi * k / around
        front, side = math.cos(a), math.sin(a)
        if i == 0:
            return "pelvis"
        if abs(side) > 0.55:
            s = "L" if side > 0 else "R"
            return f"thigh{s}~0.33" if i == 1 else f"thigh{s}~0.67"
        return "flapF" if front > 0 else "flapB"
    t.group += 1
    ids = t.rings(rings, "tiger", hangs, around=4.0)
    t.group += 1                        # and its inside
    first = len(t.faces)
    back = [[t.corner(np.array(t.places[c]) * (0.985, 1, 0.985), "leather", 0.5, 0.2, t.joints[c]) for c in row]
            for row in ids]
    for a, b in zip(back, back[1:]):
        for k in range(around):
            t.face(a[k], b[k], b[k + 1], a[k + 1])
    t.inward(first, (0.0, 10.0, 0.0))


def girdle(t):
    """A thick rope of straw with folded paper, as round a holy tree."""
    n, rings = 20, []
    for k in range(n + 1):
        a = 2 * math.pi * k / n
        rings.append(((math.sin(a) * 5.55, 13.0 + 0.35 * math.cos(a), 0.15 + math.cos(a) * 5.25), 1.0))
    t.group += 1
    for k in range(n):
        t.cord([rings[k][0], rings[k + 1][0]], [1.0, 1.0], 8, "straw", "pelvis", t=(0.0, 0.5))
    for x, long in ((2.2, 5.2), (3.3, 4.2)):        # its two ends, and the knot
        t.group += 1
        t.cord([(2.6, 13.0, 5.4), (x, 11.4, 6.2), (x + 0.2, 13.0 - long, 6.1)], [0.8, 0.75, 0.95], 7, "straw",
               "tails", smooth=5)
        t.disc((x + 0.2, 13.0 - long, 6.1), (0, -1, 0), 0.95, 7, "straw", "tails")
    t.group += 1
    t.turned((2.6, 13.1, 4.9), (0.35, 0.0, 1.0), [(0.0, 0.7), (0.5, 1.55), (1.2, 1.45), (1.6, 0.6), (1.62, 0.02)], 9,
             "straw", "pelvis")
    for x in (-3.9, -1.2):              # the paper hangs in steps
        t.group += 1
        corners, wide = [], 0.85
        for i in range(5):
            dx, y = 0.55 * (i % 2) * (1 if x < -2 else -1), 12.4 - 1.05 * i
            for e in (-1, 1):               # just before the skirt, which spreads downward
                far = 1 + 0.30 * ((13.1 - y) / 6.0) ** 0.8
                at = x + dx + e * wide
                z = 0.1 + 4.9 * far * math.sqrt(1 - (at / 5.35 / far) ** 2) + 0.55 + 0.2 * (i % 2)
                corners.append(t.corner((at, y, z), "paper", 0.5 + 0.5 * e, i / 4, "flapF" if i else "pelvis"))
        for i in range(4):
            a = 2 * i
            t.face(corners[a], corners[a + 2], corners[a + 3], corners[a + 1])


def claws(t):
    for side in (1, -1):
        s = "L" if side > 0 else "R"
        for x, z, r in ((3.95, 4.45, 0.52), (5.5, 4.95, 0.55), (6.95, 4.25, 0.48)):
            t.group += 1
            t.cord([(x * side, 1.05, z), (x * side, 1.0, z + 0.8), (x * side, 0.25, z + 1.7)], [r, r * 0.8, 0.0], 5,
                   "ivory", "foot" + s, smooth=4, tip=True)
    r = rest_hand(1)

    def on(p):
        return np.array(p) * GROWN @ r.T + WRIST
    for x, out in ((-1.25, -0.75), (0.05, 0.0), (1.35, 0.7)):
        t.group += 1
        t.cord([on((x + out * 1.29, 6.4, -1.8)), on((x + out * 1.3, 7.0, -2.9)), on((x + out * 1.2, 6.7, -4.1))],
               [0.58, 0.45, 0.0], 5, "ivory", "handL", smooth=4, tip=True, side=r[:, 0])
    t.group += 1
    t.cord([on((3.12, 3.9, -2.55)), on((3.0, 4.8, -3.3)), on((2.5, 5.0, -4.3))], [0.58, 0.45, 0.0], 5, "ivory",
           "handL", smooth=4, tip=True, side=r[:, 0])


def drums(t):
    n = 28                              # the ring that carries them
    ring = [RING_AT + (math.cos(2 * math.pi * k / n) * RING_WIDE, math.sin(2 * math.pi * k / n) * RING_WIDE, 0)
            for k in range(n + 1)]
    t.group += 1
    sides = 5
    rows = [[p + ((p - RING_AT) / RING_WIDE * math.cos(b) + np.array([0, 0, 1.0]) * math.sin(b)) * 0.42
             for b in (2 * math.pi * k / sides for k in range(sides))] for p in ring]
    t.rings(rows, "leather", "ring", around=2.0, ways=[k % 2 for k in range(n + 1)])
    for k, at in enumerate(drum_places()):
        out = unit(at - RING_AT)
        way = unit((0, 0, 1) + out * 0.10)
        t.group += 1
        t.turned(at, way, [(-1.55, 2.25), (-0.7, 2.72), (0.7, 2.72), (1.55, 2.25)], 12, "drum side", "ring", up=out)
        for e in (1, -1):
            t.group += 1
            t.disc(at + way * 1.56 * e, way * e, 2.27, 12, "drum skin", "ring", up=about(way, 40 * k) @ out)
    for s in (1, -1):                   # what holds it on his back
        t.group += 1
        t.cord([(2.0 * s, 22.4, -4.2), (2.6 * s, 23.6, -6.6), (9.3 * s, 32.6, -7.6)], [0.62, 0.5, 0.42], 6, "leather",
               "ring", smooth=6)


# from the middle of the grip: its end, where the iron starts, its tip
CLUB = {"back": 4.4, "grip": 4.6, "long": 19.0}


def club_axis():
    """(a point, a way) of what he holds at rest: through the fist, out on the side of the thumb."""
    r = rest_hand(-1)
    return HANDLE * (-1, 1, 1) * GROWN @ r.T + WRIST * (-1, 1, 1), -r[:, 0]


def club(t):
    at, way = club_axis()
    up = (0.0, 1.0, 0.0)
    t.group += 1
    t.turned(at, way, [(-CLUB["back"], 0.62), (CLUB["grip"], 0.72)], 8, "leather", "handR", up=up)
    t.group += 1
    t.turned(at, way, [(-CLUB["back"] - 1.0, 0.3), (-CLUB["back"] - 0.8, 1.0), (-CLUB["back"] - 0.1, 1.05),
                       (-CLUB["back"] + 0.1, 0.6)], 8, "gold", "handR", up=up)
    t.disc(at - way * (CLUB["back"] + 1.0), -way, 0.31, 8, "gold", "handR", up=up)
    t.group += 1
    a, b = CLUB["grip"], CLUB["long"]
    profile = [(a - 0.2, 0.75), (a, 1.25), (a + 0.7, 1.3), (a + 5.0, 1.72), (b - 1.2, 2.25), (b, 1.75)]
    t.turned(at, way, profile, 8, "iron", "handR", up=up)
    t.group += 1
    t.disc(at + way * b, way, 1.76, 8, "iron", "handR", up=up)
    u = unit(np.cross(up, way))
    v = np.cross(way, u)
    wide_at = ([h for h, _ in profile], [r for _, r in profile])
    for row in range(5):                # the studs
        h = a + 2.4 + 2.55 * row
        wide = float(np.interp(h, *wide_at)) * math.cos(math.pi / 8)
        for k in range(8):
            if (k + row) % 2:
                continue
            c = 2 * math.pi * (k + 0.5) / 8
            out = u * math.cos(c) + v * math.sin(c)
            t.group += 1
            t.cord([at + way * h + out * (wide - 0.1), at + way * h + out * (wide + 1.05)], [0.62, 0.0], 4, "gold",
                   "handR", tip=True, side=way, t=(0.3, 0.6))


# --- all of him -----------------------------------------------------------------------------------

def pictures(skin_flat):
    sheet = Sheet(skin_flat, {n: shape.PIECES[n][0]() for n in shape.PIECES}, SKIN)
    table = noise(256, 256, 8, 8, 77)
    coats = {n: COATS[n](spots, table) for n, spots in sheet.spots.items()}
    return {"ik_skin": sheet.picture(coats), "ik_gear": opaque(np.clip(PATCHES.lay(PAINTS), 0, 1), mipmaps=True)}


def build(skin_flat):
    """The rig with all his corners on it, at rest: his root is rig.root."""
    rig = Rig(joints())
    under = Part("skin")
    skin(rig, skin_flat, Paint("ik_skin", lit=1.0), under)
    things, paint = Things(PATCHES), Paint("ik_gear", lit=1.0)
    dress(things)
    ways = things.normals()
    corners = [(*rig.corner(j, p, n), uv) for j, p, n, uv in zip(things.joints, things.places, ways, things.uvs)]
    for f in things.faces:
        under.face(paint, *(corners[c] for c in f))
    rig.root.add(under)
    rig.root.add(Part("aim", np.array(AIM) - rig.at["pelvis"]))
    return rig
