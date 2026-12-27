"""A crow tengu: its feathers, its tunic, its wings and its ringed staff, painted and hung on its bones."""

import math

import numpy as np

import crow_shape as shape
from bones import Rig, hand_at_rest, unit
from crow_shape import ANKLE, ELBOW, EYE, HIP, JOINTS, KNEE, SHOULDER, WRIST
from feathers import Wing, feather, quill, scales
from gear import Patches, Things, along, lay, step_of, wear
from hayate_shape import HANDLE
from paint import Sheet, mix, noise, opaque, smooth, tone
from pearl_file import Paint, Part      # noqa: I001  (paint.py finds its folder)
from trims import across, cord, crescent, gold, lacquer, plain, tassel, tuft

SKIN, GEAR = 256, 256
AIM = (0.0, 13.0, 1.0)
HALF = (0.5,)

WINGS = Wing(
    places=[(0.9, 11.6, -1.5), (3.5, 14.2, -2.1), (7.2, 16.5, -2.4), (9.8, 16.3, -2.4)],
    groups={
        "priA": (3, [(1.0, 8, 9.6, 1.9), (0.84, -8, 10.4, 2.0), (0.62, -22, 10.2, 2.1)], -86),
        "priB": (3, [(0.30, -38, 9.2, 2.2), (0.02, -54, 8.2, 2.3)], -90),
        "sec": (2, [(0.74, -68, 7.4, 2.4), (0.46, -78, 6.8, 2.4), (0.16, -88, 6.1, 2.4)], -92),
        "ter": (1, [(0.70, -98, 5.2, 2.2)], -97)},
    shut=(66, 82, -92), coverts=[(3, 3, -8, -56, 4.2, 2.0), (2, 4, -62, -90, 3.8, 1.8)],
    thick=(0.8, 0.7, 0.55, 0.22))


def joints():
    out = {"base": (None, (0.0, 0.0, 0.0), ()), "pelvis": ("base", JOINTS["pelvis"], ())}
    for name, parent in (("waist", "pelvis"), ("chest", "waist"), ("head", "chest")):
        out[name] = (parent, JOINTS[name], HALF)
    for s, side in (("L", 1), ("R", -1)):
        def on(p, side=side):
            return p[0] * side, p[1], p[2]
        out["arm" + s] = ("chest", on(SHOULDER), HALF)
        out["fore" + s] = ("arm" + s, on(ELBOW), HALF)
        out["hand" + s] = ("fore" + s, on(WRIST), ())
        out["thigh" + s] = ("pelvis", on(HIP), HALF)
        out["shin" + s] = ("thigh" + s, on(KNEE), HALF)
        out["foot" + s] = ("shin" + s, on(ANKLE), ())
    out["scarf1"] = ("chest", (0.0, 12.3, -1.7), HALF)
    out["scarf2"] = ("scarf1", (0.0, 10.4, -3.4), HALF)
    out["sash"] = ("waist", (0.0, 8.4, 1.6), ())
    out["tail"] = ("pelvis", (0.0, 7.8, -1.4), ())
    out.update(WINGS.joints())
    out["staff"] = ("handR", tuple(held(HANDLE)), ())
    out["ring"] = ("staff", tuple(held(HANDLE - (9.6 / HAND, 0, 0))), ())
    return out


HAND = 0.70         # its hands, against their clay


def held(p, side=-1):
    """A point of a hand's own space, where it is at rest."""
    return hand_at_rest(ELBOW, WRIST, side) @ (np.asarray(p, float) * HAND) + WRIST * (side, 1, 1)


SPINE = [("pelvis", 7.4), ("waist~0.5", 8.4), ("waist", 9.2), ("chest~0.5", 10.0), ("chest", 11.0),
         ("head~0.5", 12.6),
         ("head", 13.6)]


def hangs(name, side, p):
    """The parts the corners of a piece hang on."""
    s = "L" if side > 0 else "R"
    if name == "fist":
        return ["hand" + s if q[1] > -1.0 else "fore" + s for q in p]
    if name != "body":
        return ["head"] * len(p)
    out = []
    d = {k: CLAY.far(p, only=(k,)) for k in ("robe", "sleeve", "arm", "pants", "leg")}
    for i, q in enumerate(p):
        if min(d["sleeve"][i], d["arm"][i]) < d["robe"][i] and q[0] > 1.6:
            a, b = along(q, SHOULDER, ELBOW), along(q, ELBOW, WRIST)
            out.append(step_of(a, [("chest", -0.35), (f"arm{s}~0.5", 0.0), ("arm" + s, 0.4)]) if a < 0.8 else
                       step_of(b, [("arm" + s, -0.25), (f"fore{s}~0.5", 0.04), ("fore" + s, 0.4)]))
        elif min(d["pants"][i], d["leg"][i]) < d["robe"][i]:
            a, b = along(q, HIP, KNEE), along(q, KNEE, ANKLE)
            out.append("pelvis" if q[0] < 0.2 and a < 0.12 else
                       step_of(a, [("pelvis", -0.25), (f"thigh{s}~0.5", 0.04), ("thigh" + s, 0.4)]) if a < 0.75 else
                       step_of(b, [("thigh" + s, -0.35), (f"shin{s}~0.5", 0.0), ("shin" + s, 0.4),
                                   ("foot" + s, 1.05)]))
        else:
            out.append(step_of(q[1], SPINE))
    return out


def placed(name, side, p, n):
    if name != "fist":
        return p, n
    r = hand_at_rest(ELBOW, WRIST, side)
    return p * HAND @ r.T + WRIST * (side, 1, 1), n @ r.T


# --- its feathers, its beak, its clothes ----------------------------------------------------------

DOWN_DARK, DOWN, DOWN_LIT = tone(0.025, 0.03, 0.09), tone(0.09, 0.13, 0.34), tone(0.30, 0.46, 0.90)
HORN_DARK, HORN, HORN_LIT = tone(0.42, 0.17, 0.05), tone(0.95, 0.60, 0.14), tone(1.0, 0.90, 0.50)
INK = tone(0.05, 0.03, 0.08)


def down(spots, table):
    """Small feathers that lie one over the other."""
    p = spots.at
    a = np.arctan2(p[:, 0], p[:, 2]) * 2.6
    v = p[:, 1] / 0.62
    k = np.floor(v)
    u = (a + 0.5 * (k % 2)) % 1 - 0.5
    edge = (v - k) - 1.3 * u * u
    lit = np.clip(0.05 + 0.62 * spots.open + 0.30 * spots.way[:, 1] + 0.3 * (spots.cloth(table, 3.0) - 0.5), 0, 1)
    out = mix(mix(DOWN_DARK, DOWN, smooth(0.05, 0.6, lit)), DOWN_LIT, 0.55 * smooth(0.5, 1.0, lit))
    out = mix(out, out * 0.45, smooth(0.16, 0.0, np.abs(edge)) * 0.8)
    return out * (0.6 + 0.4 * smooth(0.1, 0.8, spots.near))[:, None]


def horn(spots, table):
    lit = np.clip(0.15 + 0.7 * spots.open + 0.35 * spots.way[:, 1] + 0.12 * (spots.cloth(table, 4.0) - 0.5), 0, 1)
    return mix(mix(HORN_DARK, HORN, smooth(0.05, 0.5, lit)), HORN_LIT, 0.8 * smooth(0.55, 1.0, lit))


def linen(spots, table):
    lit = np.clip(0.10 + 0.80 * spots.open ** 1.2 + 0.22 * spots.way[:, 1] + 0.25 * (spots.cloth(table, 5.0) - 0.5),
                  0, 1)
    return mix(mix(tone(0.36, 0.44, 0.66), tone(0.80, 0.87, 0.96), smooth(0.05, 0.6, lit)), tone(1.0, 1.0, 1.0),
               smooth(0.55, 1.0, lit))


def paint_body(spots, table):
    p, clay = spots.at, spots.clay
    d = {k: clay.far(p, only=(k,)) for k in ("robe", "sleeve", "arm", "pants", "leg", "down")}
    out = linen(spots, table)
    # its tunic is crossed over its breast, with moon blue at its edge, and hemmed at the sleeves
    edge = np.abs(p[:, 0] * 1.05 + p[:, 1] - 11.9 - 0.2 * p[:, 2])
    out = mix(out, tone(0.14, 0.32, 0.82), smooth(0.36, 0.28, edge) * (p[:, 2] > 0.2) * (p[:, 1] < 12.4))
    arm = d["arm"] < d["sleeve"]
    at = np.array([along(q, SHOULDER, ELBOW) for q in p])
    out = mix(out, tone(0.14, 0.32, 0.82), smooth(0.80, 0.86, at) * (p[:, 0] > 2.2))
    out = np.where((arm & (p[:, 0] > 3.4))[:, None], down(spots, table), out)
    out = np.where((d["down"] < d["robe"])[:, None], down(spots, table), out)
    legs = (np.minimum(d["pants"], d["leg"]) < d["robe"]) & (p[:, 1] < 8.4) & (p[:, 0] < 3.6)
    lit = np.clip(0.08 + 0.8 * spots.open ** 1.3 + 0.25 * spots.way[:, 1], 0, 1)
    pants = mix(mix(tone(0.03, 0.05, 0.16), tone(0.10, 0.20, 0.56), smooth(0.05, 0.6, lit)), tone(0.26, 0.46, 0.92),
                0.8 * smooth(0.55, 1.0, lit))
    a = np.arctan2(p[:, 0] - KNEE[0], p[:, 2] - 0.4)
    pants = mix(pants, tone(0.90, 0.95, 1.0), smooth(0.13, 0.07, np.abs(p[:, 1] - 4.75 - 0.22 * np.sin(5 * a))))
    return np.where(legs[:, None], np.where((d["leg"] < d["pants"])[:, None], horn(spots, table), pants), out)


def paint_head(spots, table):
    p, clay = spots.at, spots.clay
    d = {k: clay.far(p, only=(k,)) for k in ("down", "eye", "beak", "under")}
    out = down(spots, table)
    tip = smooth(13.6, 12.4, p[:, 1]) + smooth(17.6, 18.6, p[:, 1])
    out = mix(out, tone(0.36, 0.62, 1.0), 0.6 * np.clip(tip, 0, 1))         # the ends of its ruff and crest
    ring = np.linalg.norm(p - EYE - (0.0, 0.0, -0.2), axis=1)
    out = mix(out, tone(0.62, 0.10, 0.12), 0.9 * smooth(1.22, 0.95, ring)
              * (p[:, 1] < 16.7))       # red round its eyes
    beak = np.minimum(d["beak"], d["under"]) < np.minimum(d["down"], d["eye"])
    bill = horn(spots, table)
    bill = mix(bill, tone(0.12, 0.08, 0.14), smooth(4.3, 5.3, p[:, 2]))
    bill = mix(bill, INK, 0.8 * smooth(0.10, 0.04, np.hypot(p[:, 1] - 15.75, p[:, 2] - 2.7)))         # its nostril
    out = np.where(beak[:, None], bill, out)
    eye = d["eye"] < np.minimum(d["down"], d["beak"]) + 0.02
    way = unit(np.array([0.62, 0.02, 1.0]))
    middle = np.array([1.3, 15.85, 1.35])
    q = np.degrees(np.arccos(np.clip(((p - middle) / np.linalg.norm(p - middle, axis=1)[:, None]) @ way, -1, 1)))
    iris = mix(tone(1.0, 0.92, 0.36), tone(0.98, 0.50, 0.05), smooth(14, 40, q))
    iris = mix(iris, INK, smooth(46, 54, q))
    iris = mix(iris, INK, smooth(17, 13, q))
    shine = np.linalg.norm(p - middle - unit(way + (0.10, 0.34, 0.0)) * 0.82, axis=1)
    iris = mix(iris, tone(1.0, 1.0, 1.0), smooth(0.20, 0.12, shine))
    lid = p[:, 1] - 16.05 - 0.38 * (p[:, 0] - 1.3)
    iris = mix(iris, DOWN_DARK, smooth(-0.10, 0.02, lid))                   # its lid is drawn down too
    return np.where(eye[:, None], iris, out)


def paint_fist(spots, table):
    out = horn(spots, table)
    return mix(out, out * 0.6, 0.5 * smooth(0.12, 0.04, np.abs((spots.at[:, 1] * 2.2) % 1 - 0.5)))


COATS = {"body": paint_body, "head": paint_head, "fist": paint_fist}
CLAY = shape.body()


def scarf(h, w):
    y, x = across(h, w)
    out = mix(tone(0.16, 0.40, 0.95), tone(0.05, 0.10, 0.42), smooth(0.2, 1.0, y))
    q = np.abs((y * 9) % 1 - 0.5) + np.abs((x * 3) % 1 - 0.5)
    out = mix(out, tone(0.80, 0.92, 1.0), smooth(0.10, 0.04, np.abs(q - 0.5)) * smooth(0.45, 0.8, y))
    out = mix(out, tone(0.98, 0.84, 0.44), smooth(0.05, 0.03, np.abs(y - 0.95)))
    return out * (0.86 + 0.2 * np.sin(x * 9))[..., None]


def belt_cloth(h, w):
    y, x = across(h, w)
    out = mix(tone(0.07, 0.10, 0.32), tone(0.16, 0.28, 0.72), np.sin(y * math.pi))
    return mix(out, tone(0.98, 0.82, 0.40), smooth(0.12, 0.06, np.abs((x * 8 + y) % 1 - 0.5)))


PATCHES = Patches(GEAR, {
    "quill": (0, 0, 40, 128), "quill back": (40, 0, 40, 128), "down": (80, 0, 32, 64), "down back": (112, 0, 32, 64),
    "scales": (80, 64, 32, 64), "scarf": (144, 0, 48, 96), "belt": (112, 96, 80, 32), "horn": (112, 64, 32, 32),
    "gold": (192, 0, 32, 32), "cord": (224, 0, 32, 32), "tuft": (192, 32, 32, 32),
    "lacquer": (192, 64, 32, 32), "snow": (224, 64, 16, 16)})
PAINTS = {"quill": quill((0.05, 0.06, 0.18), (0.10, 0.18, 0.50), (0.30, 0.58, 1.0), (0.42, 0.62, 0.98), 85),
          "quill back": quill((0.02, 0.025, 0.07), (0.05, 0.07, 0.20), (0.12, 0.26, 0.64), (0.22, 0.34, 0.70), 86),
          "down": quill((0.04, 0.05, 0.15), (0.12, 0.22, 0.58), (0.40, 0.66, 1.0), (0.50, 0.70, 1.0), 87),
          "down back": quill((0.02, 0.025, 0.07), (0.05, 0.07, 0.20), (0.12, 0.22, 0.54), (0.24, 0.36, 0.72), 88),
          "scales": scales((0.03, 0.04, 0.12), (0.08, 0.13, 0.36), (0.30, 0.46, 0.84)), "scarf": scarf,
          "belt": belt_cloth, "horn": plain(0.94, 0.60, 0.16), "gold": gold, "cord": cord, "tuft": tuft,
          "lacquer": lacquer, "snow": plain(1.0, 1.0, 1.0)}


# --- what it wears and carries --------------------------------------------------------------------

def dress(t):
    for side in (1, -1):
        claw(t, side)
        WINGS.dress(t, side, "quill", "quill back", "scales", "down", "down back")
        s, flip = "L" if side > 0 else "R", np.array([side, 1, 1])
        t.group += 1                    # a ring of gold on its arm
        t.turned((ELBOW * 0.35 + WRIST * 0.65) * flip, unit(WRIST - ELBOW) * flip,
                 [(-0.28, 0.6), (-0.2, 0.84), (0.2, 0.80), (0.28, 0.6)], 7, "gold", "fore" + s)
    for k in range(5):                  # its tail
        a = math.radians(-90 + (k - 2) * 17)
        feather(t, (0.35 * (k - 2), 7.8, -1.4 - 0.08 * abs(k - 2)), (math.cos(a), math.sin(a) * 0.8, -0.75),
                (0, 0.5, 1),
                5.6 - 0.35 * abs(k - 2), 1.7, "quill", "tail", "quill back", arc=(k - 2) * 4.0)
    belt(t)
    neck(t)
    brooch(t)
    cap(t)
    staff(t)


def claw(t, side):
    """Three toes before and one behind, with black nails; they hang down when it flies."""
    s, flip = "L" if side > 0 else "R", np.array([side, 1, 1])
    at = ANKLE
    for x, z, long in ((-0.55, 1.0, 1.75), (0.1, 1.15, 2.0), (0.8, 0.95, 1.75), (0.1, -1.0, 1.25)):
        way = unit((x, 0, z)) * long
        t.group += 1
        t.cord([(at + (0, 0.1, 0)) * flip, (at + way * 0.45 + (0, -0.75, 0)) * flip, (at + way + (0, -1.35, 0))
                * flip,
                (at + way * 1.22 + (0, -2.2, 0)) * flip], [0.36, 0.30, 0.27, 0.0], 4,
               "horn", "foot" + s, side=(1, 0, 0), tip=True)


def belt(t):
    line = [(7.55, 1.75, 1.58), (7.7, 2.02, 1.84), (8.4, 2.0, 1.80), (8.55, 1.72, 1.55)]
    t.group += 1
    t.rings([[(math.sin(a) * wide, y, math.cos(a) * deep - 0.03) for a in (2 * math.pi * k / 12 for k in range(12))]
             for y, wide, deep in line], "belt", lambda i, k: "pelvis" if i < 2 else "waist~0.5", around=2.0)
    for x, long in ((-0.45, 3.6), (0.5, 3.0)):
        tassel(t, [(x * 0.5, 8.1, 1.85), (x * 1.3, 7.3, 2.25), (x * 1.6, 8.4 - long, 2.3)], "sash", 0.55, 0.13, 3)


def neck(t):
    """Its scarf: once about its neck, and two long ends behind."""
    t.group += 1
    n = 12
    around = [np.array([math.sin(a) * 1.75, 12.35 + 0.25 * math.cos(a), math.cos(a) * 1.7 - 0.25])
              for a in (2 * math.pi * k / n for k in range(n + 1))]
    t.cord(around, [0.52 + 0.12 * (k % 2) for k in range(n + 1)], 6, "scarf", "chest", flat=0.8, side=(0, 1, 0),
           t=(0.0, 0.4))
    for x, long, wide in ((-0.55, 1.0, 1.05), (0.6, 0.82, 0.95)):
        rows = []
        for i in range(7):
            f = i / 6 * long
            at = np.array([x * (1 + 1.1 * f), 12.2 - 6.6 * f, -1.75 - 3.6 * f ** 0.8])
            rows.append([at + (e * wide * (0.6 + 0.5 * f), 0.0, 0.12 * math.cos(3 * e + i)) for e in (-1, 0, 1)])
        parts = ("chest", "scarf1~0.5", "scarf1", "scarf1", "scarf2~0.5", "scarf2", "scarf2")
        t.sheet(rows, "scarf", lambda i, k, q=parts: q[i], "scarf", thick=0.06, out=(0, 9, 20))


def brooch(t):
    """The sign of its lord, on its breast: the moon on a black plate."""
    at, out = np.array((0.0, 10.9, 1.45)), unit((0, 0.12, 1.0))
    t.group += 1
    t.turned(at, out, [(-0.1, 0.95), (0.25, 0.98), (0.36, 0.78), (0.37, 0.02)], 10, "lacquer", "chest", t=(0.1, 0.5))
    crescent(t, at + out * 0.42, (0, 1, 0), out, 0.72, "chest", thick=0.2)


def cap(t):
    at, up = np.array((0.0, 17.35, 1.0)), unit((0, 1.0, 0.45))
    t.group += 1
    t.turned(at, up, [(-0.4, 0.85), (0.0, 0.98), (0.95, 0.80), (1.35, 0.3), (1.38, 0.02)], 7, "lacquer", "head")
    t.group += 1
    t.turned(at, up, [(-0.02, 0.96), (0.05, 1.10), (0.24, 1.08), (0.28, 0.9)], 7, "gold", "head")


def staff(t):
    """A priest's staff with a moon at its head and rings that sound when it is shaken."""
    r = hand_at_rest(ELBOW, WRIST, -1)
    turn, at = np.column_stack([r[:, 1], -r[:, 0], r[:, 2]]), held(HANDLE)

    def on(x, y, z=0.0):
        return at + turn @ (x, y, z)
    t.group += 1
    t.cord([on(0, -5.6), on(0, -5.4), on(0, 7.6), on(0, 7.8)], [0.12, 0.27, 0.27, 0.12], 6, "lacquer", "staff")
    for y in (-5.3, -1.4, 2.0, 6.9):
        t.group += 1
        t.turned(on(0, y), turn[:, 1], [(-0.22, 0.25), (-0.16, 0.40), (0.16, 0.40), (0.22, 0.25)], 6, "gold", "staff")
    crescent(t, on(0, 9.5), turn[:, 1], turn[:, 2], 1.75, "staff", thick=0.26, open_to=0.5)
    t.group += 1
    t.turned(on(0, 7.7), turn[:, 1], [(0.0, 0.36), (0.3, 0.42), (2.0, 0.16), (3.0, 0.02)], 5, "gold", "staff")
    for side in (1, -1):
        n = 9
        loop = [on(side * (1.55 + 0.75 * math.sin(a)), 8.6 - 0.75 * math.cos(a), 0.10 * side)
                for a in (2 * math.pi * k / n for k in range(n + 1))]
        t.group += 1
        t.cord(loop, [0.12] * (n + 1), 3, "gold", "ring", side=turn[:, 2])


# --- all of it ------------------------------------------------------------------------------------

def pictures(skin_flat):
    sheet = Sheet(skin_flat, {n: shape.PIECES[n][0]() for n in shape.PIECES}, SKIN)
    table = noise(256, 256, 8, 8, 78)
    coats = {n: COATS[n](spots, table) for n, spots in sheet.spots.items()}
    return {"cr_skin": sheet.picture(coats), "cr_gear": opaque(np.clip(PATCHES.lay(PAINTS), 0, 1), mipmaps=True)}


def build(skin_flat):
    """The rig with all its corners on it, at rest: its root is rig.root."""
    rig = Rig(joints())
    under = Part("skin")
    wear(rig, skin_flat, shape, hangs, placed, Paint("cr_skin", lit=1.0), under, {"fist": (1, -1)})
    things = Things(PATCHES)
    dress(things)
    lay(rig, things, under, Paint("cr_gear", lit=1.0))
    rig.root.add(under)
    rig.root.add(Part("aim", np.array(AIM)))
    return rig
