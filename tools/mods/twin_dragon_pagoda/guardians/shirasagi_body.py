"""Shirasagi's paint, her wings, her neck, her plumes, and the bones all of it hangs on."""

import math

import numpy as np

import shirasagi_shape as shape
from bones import Rig, unit
from feathers import Wing, feather, scales
from gear import Patches, Things, along, curve, lay, step_of, wear
from paint import Sheet, mix, noise, opaque, smooth, tone
from pearl_file import Paint, Part
from pearl_textures import Picture
from shirasagi_shape import ANKLE, EYE, HEAD, HIP, JOINTS, KNEE, LINKS, NECK, NECK_LONG, NECK_WAY
from trims import across, cord, crescent, gold, tassel, tuft

SKIN, GEAR = 256, 256
AIM = (0.0, 26.0, 3.0)
HALF = (0.5,)
MOON_FEATHERS = 3
ASKED = {"FIRST_FEATHER": "moonfeather1", "HALO": "halo"}      # in enemies.lua: what her program shows and hides

# Shut, a wing's arm lies in three along her side: back, forward to her shoulder, and back again.
WINGS = Wing(
    places=[(4.0, 28.6, 2.6), (9.0, 32.0, 2.0), (15.2, 35.2, 1.6), (19.4, 35.0, 1.6)],
    groups={
        "priA": (3, [(1.0, 7, 18.0, 2.8), (0.90, -4, 19.4, 2.9), (0.78, -15, 19.8, 3.0)], -24),
        "priB": (3, [(0.62, -26, 19.2, 3.1), (0.44, -36, 18.2, 3.2), (0.26, -46, 17.0, 3.2)], -28),
        "priC": (3, [(0.08, -55, 15.8, 3.2), (-0.08, -63, 14.8, 3.2)], -31),
        "secA": (2, [(0.84, -70, 14.2, 3.3), (0.66, -76, 13.6, 3.3), (0.48, -81, 13.0, 3.3)], -32),
        "secB": (2, [(0.30, -86, 12.4, 3.3), (0.12, -91, 11.8, 3.3)], -36),
        "ter": (1, [(0.82, -97, 11.0, 3.3), (0.54, -103, 10.2, 3.2), (0.26, -109, 9.0, 3.0)], -30)},
    shut=(-30, 170, -16), parent="chest", thick=(1.25, 0.95, 0.75, 0.3),
    coverts=[("priA", 2, 0, -14, 7.4, 2.5), ("priB", 3, -26, -46, 7.6, 2.6), ("priC", 2, -52, -62, 7.4, 2.6),
             ("secA", 3, -68, -80, 7.2, 2.6), ("secB", 2, -86, -92, 7.0, 2.6), ("ter", 3, -96, -110, 6.6, 2.6)])


def joints():
    out = {"base": (None, (0.0, 0.0, 0.0), ()), "pelvis": ("base", JOINTS["pelvis"], ())}
    out["chest"] = ("pelvis", JOINTS["chest"], HALF)
    before = "chest"
    for k in range(LINKS):
        out[f"neck{k + 1}"] = (before, tuple(NECK + NECK_WAY * NECK_LONG * k / LINKS), HALF)
        before = f"neck{k + 1}"
    out["head"] = (before, tuple(HEAD), HALF)
    out["jaw"] = ("head", JOINTS["jaw"], ())
    out["crest1"] = ("head", tuple(HEAD + (0.0, 1.9, -1.2)), ())
    out["crest2"] = ("crest1", tuple(HEAD + (0.0, 0.8, -5.4)), HALF)
    out["bell"] = ("chest", tuple(COLLAR + (0.0, -0.6, 2.6)), ())
    out["bib1"] = ("chest", (0.0, 30.2, 8.0), ())
    out["bib2"] = ("bib1", (0.0, 26.0, 9.6), HALF)
    out["train1"] = ("chest", (0.0, 28.6, -1.0), ())
    out["train2"] = ("train1", (0.0, 25.2, -8.4), HALF)
    out["train3"] = ("train2", (0.0, 21.2, -14.0), HALF)
    out["tail"] = ("pelvis", (0.0, 21.0, -9.6), ())
    for s, side in (("L", 1), ("R", -1)):
        def on(p, side=side):
            return p[0] * side, p[1], p[2]
        out["thigh" + s] = ("pelvis", on(HIP), HALF)
        out["shin" + s] = ("thigh" + s, on(KNEE), HALF)
        out["foot" + s] = ("shin" + s, on(ANKLE), ())
        out["toes" + s] = ("foot" + s, on(ANKLE + (0.0, -0.3, 1.1)), ())
    out.update(WINGS.joints())
    for k in range(MOON_FEATHERS):
        line = streamer(k)[0]
        before = "pelvis"
        for i, at in enumerate((0, 4, 8)):
            out[f"moon{k + 1}{'abc'[i]}"] = (before, tuple(line[at]), HALF if i else ())
            before = f"moon{k + 1}{'abc'[i]}"
    for k in range(MOON_FEATHERS):          # their faces are drawn by parts of their own, one after another
        out[f"moonfeather{k + 1}"] = ("base", (0.0, 0.0, 0.0), ())
    out["halo"] = ("base", tuple(HEAD + (0.0, 0.0, -4.0)), ())
    return out


COLLAR = NECK + NECK_WAY * 0.1
TRUNK = [("pelvis", 0.0), ("chest~0.5", 0.62), ("chest", 1.0)]


def hangs(name, side, p):
    """The parts the corners of a piece hang on."""
    s = "L" if side > 0 else "R"
    if name != "body":
        return [name] * len(p)
    thigh, down = CLAY.far(p, only=("thigh",)), CLAY.far(p, only=("down",))
    out = []
    for i, q in enumerate(p):
        if thigh[i] < down[i]:
            a = along(q, HIP, KNEE)
            out.append(step_of(a, [("pelvis", -0.10), (f"thigh{s}~0.5", 0.16), ("thigh" + s, 0.42)]))
        else:
            out.append(step_of((q[2] + 0.4 * (q[1] - 24) + 4.0) / 6.0, TRUNK))
    return out


def placed(name, side, p, n):
    return p, n


# --- her down, her eye, her beak ------------------------------------------------------------------

SHADE, DOWN, SNOW = tone(0.36, 0.36, 0.74), tone(0.80, 0.84, 1.0), tone(1.0, 1.0, 1.0)
VIOLET, NIGHT = tone(0.42, 0.24, 0.80), tone(0.07, 0.06, 0.16)
INK = tone(0.05, 0.03, 0.08)


def down(spots, table, fine=1.0):
    """White, blue in its hollows, in small feathers that lie one over the other."""
    p = spots.at
    a = np.arctan2(p[:, 0], p[:, 2] + 1.0) * 5.0 / fine
    v = (p[:, 1] - 0.35 * p[:, 2]) / (1.25 * fine)
    k = np.floor(v)
    u = (a + 0.5 * (k % 2)) % 1 - 0.5
    edge = (v - k) - 1.3 * u * u
    lit = np.clip(0.10 + 0.72 * spots.open + 0.32 * spots.way[:, 1] + 0.16 * (spots.cloth(table, 5.0) - 0.5), 0, 1)
    out = mix(mix(SHADE, DOWN, smooth(0.05, 0.55, lit)), SNOW, smooth(0.45, 0.85, lit))
    out = mix(out, mix(SHADE, DOWN, 0.45), smooth(0.14, 0.0, np.abs(edge)) * 0.55)
    return out * (0.78 + 0.22 * smooth(0.1, 0.8, spots.near))[:, None]


def paint_body(spots, table):
    p, clay = spots.at, spots.clay
    out = down(spots, table)
    legs = (clay.far(p, only=("thigh",)) < clay.far(p, only=("down",))) & (p[:, 1] < 20)
    out = mix(out, VIOLET, 0.75 * smooth(17.5, 13.6, p[:, 1]) * legs)
    return mix(out, VIOLET, 0.45 * smooth(-7.5, -11.5, p[:, 2]))


def paint_head(spots, table):
    p, clay = spots.at, spots.clay
    d = {k: clay.far(p, only=(k,)) for k in ("down", "eye", "beak")}
    out = down(spots, table, 0.62)
    x, y, z = (p - EYE).T
    # bare skin from her beak to behind her eye, drawn out to a point, and a dark line over it
    line = np.where(z > 0, 0.95 - 0.10 * z, 0.95 * np.clip(1 + z / 2.6, 0, 1))
    skin = smooth(line + 0.12, line - 0.02, np.abs(y + 0.03 * z)) * (z > -2.6)
    out = mix(out, mix(VIOLET, tone(0.66, 0.46, 0.98), smooth(-0.6, 0.7, y)), skin)
    out = mix(out, NIGHT, smooth(0.20, 0.08, np.abs(np.abs(y + 0.03 * z) - line - 0.04)) * (z > -2.7) * (y > -0.3))
    crown = smooth(1.55, 1.85, y - 0.05 * np.abs(x)) * smooth(1.6, 0.2, z)              # her cap runs into her crest
    out = mix(out, NIGHT + 0.10 * VIOLET, crown * (np.abs(p[:, 0]) < 1.05))
    out = np.where((d["beak"] < np.minimum(d["down"], d["eye"]))[:, None], horn(spots, table), out)
    eye = d["eye"] < np.minimum(d["down"], d["beak"]) + 0.02
    middle = EYE - (0.22, 0.0, 0.0)
    q = np.degrees(np.arccos(np.clip(((p - middle) / np.linalg.norm(p - middle, axis=1)[:, None])
                                     @ unit((1.0, 0.02, 0.42)), -1, 1)))
    iris = mix(tone(1.0, 0.90, 0.40), tone(0.96, 0.52, 0.10), smooth(20, 44, q))
    iris = mix(iris, INK, smooth(46, 54, q))
    iris = mix(iris, INK, smooth(22, 17, q))
    shine = np.linalg.norm(p - middle - unit((0.86, 0.42, 0.50)) * 0.68, axis=1)
    iris = mix(iris, SNOW, smooth(0.20, 0.12, shine))
    iris = mix(iris, NIGHT, smooth(0.30, 0.40, y + 0.12 * z))               # her lid hangs a little
    return np.where(eye[:, None], iris, out)


def horn(spots, table):
    """Her beak: amber where it leaves her face, black as lacquer from there, pale along its ridge."""
    p = spots.at
    far = p[:, 2] - HEAD[2]
    lit = np.clip(0.12 + 0.6 * spots.open + 0.42 * spots.way[:, 1], 0, 1)
    out = mix(tone(0.06, 0.06, 0.14), tone(0.24, 0.24, 0.44), smooth(0.2, 0.8, lit))
    out = mix(out, tone(0.70, 0.72, 0.98), 0.7 * smooth(0.80, 1.0, lit))
    amber = mix(tone(0.80, 0.42, 0.08), tone(1.0, 0.80, 0.30), smooth(0.2, 0.9, lit))
    out = mix(out, amber, smooth(7.6, 5.6, far + 0.5 * np.sin(p[:, 1] * 5)))
    return mix(out, INK, 0.8 * smooth(0.14, 0.05, np.hypot(p[:, 1] - HEAD[1] - 1.25, (far - 6.0) * 0.4)))


COATS = {"body": paint_body, "head": paint_head, "jaw": horn}
CLAY = shape.body()


# --- the stuff of what hangs on her ---------------------------------------------------------------

def vane(tip, dark, seed, much=1.0):
    """A white flight feather, blue at its root, that goes over into the colour of its tip, with a pale quill."""
    def paint(h, w):
        y, x = across(h, w)
        out = np.abs(x - 0.5) * 2
        table = np.random.default_rng(seed).uniform(0, 1, 160)
        fine = table[np.floor((y * 1.6 + 0.35 * (1 - out)) * 60).astype(int) % 160]
        c = mix(tone(*dark), SNOW * 0.98, smooth(0.0, 0.42, y))
        edge = y + 0.14 * (1 - out) - 0.04 * (x < 0.5)
        c = mix(c, tone(*tip), much * smooth(0.66, 0.90, edge))
        c = mix(c, NIGHT, much * 0.75 * smooth(0.90, 1.02, edge))
        c = c * (0.84 + 0.16 * fine + 0.05 * (x < 0.5))[..., None]
        c = mix(c, tone(0.52, 0.54, 0.86), 0.55 * smooth(0.80, 0.97, out) * smooth(1.0, 0.6, y))
        return mix(c, tone(0.62, 0.64, 0.92), smooth(0.07, 0.03, np.abs(x - 0.5)) * (1 - 0.8 * y))
    return paint


def lace(h, w):
    """A plume whose barbs do not hold together: threads of light with blue between them."""
    y, x = across(h, w)
    out = np.abs(x - 0.5) * 2
    thread = 0.5 + 0.5 * np.sin((y * 1.3 - 0.22 * out) * 2 * math.pi * 26)
    c = mix(tone(0.58, 0.62, 0.95), SNOW, np.clip(0.35 + 0.65 * thread, 0, 1))
    c = mix(c, tone(0.56, 0.44, 0.92), 0.6 * smooth(0.72, 1.0, y))
    return mix(c, SNOW, smooth(0.16, 0.06, np.abs(x - 0.5)))


def black_plume(h, w):
    y, x = across(h, w)
    c = mix(NIGHT, tone(0.30, 0.20, 0.62), 0.75 * smooth(0.35, 1.0, y))
    return mix(c, tone(0.62, 0.56, 0.98), 0.6 * smooth(0.14, 0.05, np.abs(x - 0.42)))


def throat(h, w):
    """Her neck, from its foot (top) to her head; x goes from its front to its back. Dark dashes line the front."""
    y, x = across(h, w)
    rows, many = 30, 6
    k = np.floor(y * rows)
    u, v = (x * many + 0.5 * (k % 2)) % 1 - 0.5, y * rows - k
    edge = v - 1.3 * u * u
    c = mix(SNOW, DOWN, smooth(0.55, 0.0, x) * 0.6)
    c = mix(c, mix(SHADE, DOWN, 0.45), 0.5 * smooth(0.16, 0.0, np.abs(edge)))
    drop = (y * 17 + 0.5 * (x > 0.13)) % 1                  # two rows of drops down each side, a point at one end
    dash = smooth(0.02, 0.12, drop) * smooth(0.95, 0.72, drop) \
        * smooth(0.050 * drop + 0.012, 0.050 * drop - 0.006, np.abs(np.where(x > 0.13, x - 0.185, x - 0.062)))
    return mix(c, NIGHT + 0.25 * VIOLET, 0.85 * dash * smooth(0.02, 0.14, y) * smooth(1.0, 0.86, y))


def shank(h, w):
    y, x = across(h, w)
    ring = smooth(0.22, 0.06, np.abs((y * 16) % 1 - 0.5))
    c = mix(tone(0.10, 0.09, 0.20), tone(0.32, 0.30, 0.56), np.sin(x * math.pi))
    return c * (1 - 0.45 * ring)[..., None]


def silver(h, w):
    y, _ = across(h, w)
    out = mix(tone(0.46, 0.50, 0.78), tone(0.94, 0.97, 1.0), np.clip(np.sin(y * math.pi) * 1.2, 0, 1))
    return mix(out, SNOW, smooth(0.16, 0.0, np.abs(y - 0.38)))


PATCHES = Patches(GEAR, {
    "quill": (0, 0, 40, 128), "quill back": (40, 0, 40, 128), "covert": (80, 0, 32, 64),
    "covert back": (112, 0, 32, 64), "scales": (80, 64, 32, 64), "shank": (112, 64, 32, 64),
    "lace": (144, 0, 32, 128),
    "crest": (176, 0, 16, 128), "throat": (192, 0, 64, 192), "tail": (0, 128, 40, 96), "gold": (40, 128, 32, 32),
    "silver": (72, 128, 32, 32), "cord": (104, 128, 32, 32), "tuft": (136, 128, 32, 32)})
PAINTS = {"quill": vane((0.46, 0.26, 0.86), (0.56, 0.60, 0.95), 91),
          "quill back": vane((0.34, 0.20, 0.70), (0.40, 0.44, 0.82), 92),
          "covert": vane((0.66, 0.60, 0.98), (0.62, 0.66, 0.96), 93, 0.55),
          "covert back": vane((0.56, 0.50, 0.92), (0.50, 0.54, 0.90), 94, 0.55),
          "tail": vane((0.46, 0.26, 0.86), (0.66, 0.70, 0.98), 95),
          "scales": scales((0.56, 0.60, 0.92), (0.94, 0.96, 1.0), (1.0, 1.0, 1.0)), "shank": shank, "lace": lace,
          "crest": black_plume, "throat": throat, "gold": gold, "silver": silver, "cord": cord, "tuft": tuft}


# --- what hangs on her ----------------------------------------------------------------------------

def dress(t):
    neck(t)
    for side in (1, -1):
        WINGS.dress(t, side, "quill", "quill back", "scales", "covert", "covert back")
        leg(t, side)
    for k in range(7):                  # her tail
        a = math.radians((k - 3) * 11)
        feather(t, (0.42 * (k - 3), 21.4 - 0.1 * abs(k - 3), -9.8), (math.sin(a), -0.42, -math.cos(a)), (0, 1, -0.4),
                8.6 - 0.4 * abs(k - 3), 2.2, "tail", "tail", "quill back", arc=(3 - k) * 3.0)
    lace_plumes(t)
    crest(t)
    collar(t)


NECK_WIDE = ((0.0, 2.05), (0.14, 1.90), (0.30, 1.62), (0.5, 1.42), (0.7, 1.34), (0.86, 1.34), (1.0, 1.42),
             (1.06, 1.3))


def neck(t):
    """A ring at every bone, on the part that takes half its bend, and one between."""
    rings, hung, sides = [], [], 9
    for i in range(2 * LINKS + 2):
        s = i / (2 * LINKS)
        r = float(np.interp(s, *zip(*NECK_WIDE)))
        at = NECK + NECK_WAY * NECK_LONG * s
        side, front = np.array([1.0, 0, 0]), np.cross((1.0, 0, 0), NECK_WAY)
        rings.append([at + front * r * 1.06 * math.cos(a) + side * r * math.sin(a)
                      for a in (2 * math.pi * k / sides for k in range(sides))])
        k = i // 2
        name = f"neck{k + 1}" if k < LINKS else "head"
        hung.append(name if i % 2 else name + "~0.5")
    t.group += 1
    t.rings(rings, "throat", hung, around=2.0)


def leg(t, side):
    s, flip = "L" if side > 0 else "R", np.array([side, 1, 1])
    line = [(HIP * 0.35 + KNEE * 0.65, 0.80, "thigh" + s), (KNEE + (0, 1.3, 0.35), 0.62, "thigh" + s),
            (KNEE + (0, 0.1, 0.0), 0.86, f"shin{s}~0.5"), (KNEE + (0, -1.2, 0.2), 0.60, "shin" + s),
            (KNEE * 0.45 + ANKLE * 0.55, 0.50, "shin" + s), (ANKLE + (0, 0.7, -0.1), 0.56, "shin" + s),
            (ANKLE + (0, -0.1, 0.1), 0.66, "foot" + s)]
    t.group += 1
    t.cord([p * flip for p, _, _ in line], [r for _, r, _ in line], 6, "shank", [j for _, _, j in line],
           side=(1, 0, 0))
    # three long toes before and one behind; the front ones close when the foot is lifted
    for x, z, long in ((-0.95, 1.0, 4.3), (0.12, 1.0, 5.2), (1.15, 1.0, 4.4), (-0.10, -1.0, 3.2)):
        way = unit((x * 0.72, 0, z)) * long
        toes, foot = ("toes" + s if z > 0 else "foot" + s), "foot" + s
        points = [ANKLE + (0, -0.05, 0.1), ANKLE + way * 0.30 + (0, 0.05, 0), ANKLE + way * 0.62 + (0, -0.32, 0),
                  ANKLE + way * 0.88 + (0, -0.55, 0), ANKLE + way * 1.05 + (0, -0.95, 0)]
        t.group += 1
        t.cord([p * flip for p in points], [0.48, 0.38, 0.34, 0.26, 0.0], 5, "shank",
               lambda i, k, a=foot, b=toes: a if i < 1 else b, side=(1, 0, 0), tip=True)


def ribbon_of(t, line, wide, across_way, patch, hung, out, back=None):
    """A long feather along a line: three corners a row, its middle a little raised, seen from both sides."""
    rows = []
    for i, (p, w) in enumerate(zip(line, wide)):
        way = unit(np.asarray(line[min(i + 1, len(line) - 1)]) - np.asarray(line[max(i - 1, 0)]))
        side = np.asarray(across_way, float)
        side = unit(side - way * (side @ way)) * w / 2
        up = np.cross(way, side)
        up = up if up @ np.asarray(out, float) > 0 else -up
        rows.append([p - side, p + up * 0.22, p + side])
    behind = [np.mean(row, 0) - np.asarray(out, float) * 3 for row in rows]
    t.sheet(rows, patch, lambda i, k: hung[i], back or patch, thick=0.05, out=behind)


def lace_plumes(t):
    """The plumes herons wear to be looked at: a bib of them on her breast, and a train from her back."""
    for k in range(7):
        x = (k - 3) / 3
        far = 1 - 0.30 * abs(x)
        line = [(x * 1.7, 30.4 - 0.8 * abs(x), 8.3 - 1.4 * abs(x)), (x * 2.2, 27.4, 9.6 - 1.2 * abs(x)),
                (x * 2.5, 27.4 - 3.4 * far, 9.7 - 1.0 * abs(x)), (x * 2.7, 27.4 - 6.4 * far, 9.0 - 0.8 * abs(x)),
                (x * 2.8, 27.4 - 8.8 * far, 8.4 - 0.6 * abs(x))]
        ribbon_of(t, np.array(line), (0.5, 1.25, 1.2, 0.8, 0.1), (1, 0, -0.5 * x), "lace",
                  ("bib1", "bib1", "bib2~0.5", "bib2", "bib2"), (0.6 * x, 0.1, 1))
    for k in range(7):
        x = (k - 3) / 3
        far = 1 - 0.16 * abs(x)
        line = [(x * 1.7, 28.9 - 0.4 * abs(x), -0.6), (x * 2.5, 28.0 - 0.6 * abs(x), -4.6 * far),
                (x * 3.3, 25.8, -9.0 * far), (x * 4.1, 23.2, -12.8 * far), (x * 4.9, 20.2, -16.0 * far),
                (x * 5.6, 17.0, -18.4 * far)]
        ribbon_of(t, np.array(line), (0.6, 1.5, 1.5, 1.3, 0.9, 0.1), (1, 0, 0), "lace",
                  ("train1", "train1", "train2~0.5", "train2", "train3~0.5", "train3"), (0.15 * x, 1, -0.5))


def crest(t):
    """Two long black plumes and a short one from the back of her head."""
    for x, long, low in ((0.42, 1.0, 0.0), (-0.42, 0.88, 0.5), (0.0, 0.55, 0.0)):
        line = [HEAD + (x * 0.6, 2.35, 1.4), HEAD + (x, 2.45, -1.0), HEAD + (x * 1.8, 1.9 - low, -3.6 * long),
                HEAD + (x * 2.6, 0.8 - low, -6.6 * long), HEAD + (x * 3.2, -0.9 - low, -9.8 * long),
                HEAD + (x * 3.6, -3.0 - low, -12.4 * long)]
        ribbon_of(t, np.array(line), (0.5, 0.95, 0.9, 0.8, 0.6, 0.06), (1, 0, 0), "crest",
                  ("head", "crest1", "crest1", "crest2~0.5", "crest2", "crest2"), (0, 1, -0.3))
    crescent(t, HEAD + (0.0, 2.62, 4.0), (0, 1.0, -0.25), (0, 0.25, 1.0), 0.95, "head", thick=0.22, open_to=0.55,
             patch="silver")


def collar(t):
    """A red cord round the foot of her neck, a knot, and a bell of gold on it."""
    front = np.cross((1.0, 0, 0), NECK_WAY)
    n, r = 14, 2.20
    tilt = 0.16
    for lift in (0.0, 0.52):
        ring = [COLLAR + NECK_WAY * (lift - tilt * r * math.cos(a)) + (front * math.cos(a)
                + np.array([math.sin(a), 0, 0])) * (r + 0.06 - 0.10 * lift)
                for a in (2 * math.pi * k / n for k in range(n + 1))]
        t.group += 1
        t.cord(ring, [0.36] * (n + 1), 5, "cord", "chest", side=tuple(NECK_WAY), t=(0.0, 3.0))
    at = COLLAR + front * 2.5 + NECK_WAY * -0.35
    for side in (1, -1):
        loop = [at + np.array(p) * (side, 1, 1) for p in ((0.1, 0, 0.1), (1.1, 0.7, 0.1), (1.7, 0.0, -0.1),
                                                         (1.0, -0.5, 0.1), (0.1, 0, 0.2))]
        t.group += 1
        t.cord(loop, [0.26] * 5, 5, "cord", "chest", side=(0, 0, 1), smooth=9)
        tassel(t, [at + (0.2 * side, -0.2, 0.1), at + (0.9 * side, -1.6, 0.5), at + (1.2 * side, -2.7, 0.5)], "bell",
               0.62, 0.15, 3)
    t.group += 1
    t.turned(at + (0, -0.35, 0.35), (0, -1, 0), [(0.0, 0.12), (0.15, 0.62), (0.75, 1.0), (1.35, 0.92), (1.75, 0.5),
                                                (1.85, 0.05)], 9, "gold", "bell")


# --- her three Moon Feathers ----------------------------------------------------------------------

def streamer(k):
    """The line of the k-th from the root of her tail, up and out behind her, and how wide it is there."""
    x = (k - 1) * 1.0
    line = [(x * 1.2, 21.6, -9.4), (x * 3.4, 23.4, -13.6), (x * 6.4, 27.6, -16.6), (x * 9.6, 32.8, -18.0),
            (x * 12.4, 38.2, -18.0)]
    line = [np.array(p, float) + ((-2.6 * f, 3.4 * f, 0.0) if k == 1 else (0, 0, 0))
            for p, f in zip(line, (0, 0.2, 0.5, 0.8, 1.0))]
    points, _ = curve(line, [1.0] * 5, 11)
    wide = [0.5, 0.55, 0.6, 0.7, 0.9, 1.7, 3.3, 4.8, 5.4, 3.8, 0.2]
    return points, wide


def moon_picture(h=128, w=64):
    """A Moon Feather: a stem of silver, and at its end an eye of night with the moon's sickle in it."""
    y, x = across(h, w)
    u, v = (x - 0.5) * 2, (y - 0.77) / 0.155            # the eye, round where the feather is wide
    thread = 0.5 + 0.5 * np.sin((y * 1.2 - 0.18 * np.abs(u)) * 2 * math.pi * 24)
    c = mix(tone(0.60, 0.56, 0.96), tone(0.98, 0.98, 1.0), 0.3 + 0.7 * thread)
    r = np.hypot(u / 0.86, v)
    c = mix(c, tone(1.0, 0.93, 0.66), smooth(1.08, 0.98, r))
    c = mix(c, tone(0.36, 0.22, 0.86), smooth(0.95, 0.86, r))
    c = mix(c, tone(0.10, 0.07, 0.36), smooth(0.80, 0.45, r))
    sickle = smooth(0.58, 0.52, r) * smooth(0.40, 0.48, np.hypot((u - 0.20) / 0.86, v + 0.12))
    c = mix(c, tone(1.0, 0.98, 0.84), sickle)
    c = mix(c, SNOW, smooth(0.12, 0.04, np.abs(u)) * smooth(0.62, 0.50, y))
    return opaque(np.clip(c, 0, 1), mipmaps=True)


def moon_feather(rig, k, paint):
    """The k-th, drawn by a part of its own, so that her program can count them off."""
    under = rig.parts[f"moonfeather{k + 1}"]
    line, wide = streamer(k)
    n = f"moon{k + 1}"
    hung = [n + "a"] * 3 + [n + "b~0.5"] * 2 + [n + "b"] * 3 + [n + "c~0.5"] + [n + "c"] * 2
    for face in (1, -1):
        rows = []
        for i, (p, w) in enumerate(zip(line, wide)):
            for e in (-1, 1):
                q = p + np.array([math.cos(0.16 * (k - 1)), -0.35 * (k - 1), 0.0]) * e * w / 2
                rows.append((*rig.corner(hung[i], q, (0, 0.2 * face, face)), (0.5 + 0.47 * e, 0.01 + 0.98 * i / 10)))
        for i in range(10):
            a, b, c, d = rows[2 * i], rows[2 * i + 1], rows[2 * i + 3], rows[2 * i + 2]
            quad = (a, b, c, d) if face < 0 else (a, d, c, b)
            under.face(paint, quad[0], quad[1], quad[2])
            under.face(paint, quad[0], quad[2], quad[3])


# --- the halo of her song -------------------------------------------------------------------------

HALO = 11.5         # its radius


def halo_picture(n=128):
    """A great snow crystal, of light: six arms with their branches, and a ring that holds them."""
    y, x = np.mgrid[0:n, 0:n]
    x, y = (x + 0.5) / n * 2 - 1, (y + 0.5) / n * 2 - 1
    r, a = np.hypot(x, y), np.arctan2(x, -y)
    a = (a + math.pi / 6) % (math.pi / 3) - math.pi / 6          # one arm stands for all six
    u, v = r * np.cos(a), np.abs(r * np.sin(a))                  # along the arm, and across it
    much = smooth(0.030, 0.012, v) * (u > 0.30) * smooth(0.985, 0.95, u)
    for at, long in ((0.46, 0.13), (0.62, 0.20), (0.78, 0.13)):
        # a branch leaves the arm at 60 degrees
        along_it, off = (u - at) * 0.5 + v * 0.866, np.abs((u - at) * 0.866 - v * 0.5)
        much = np.maximum(much, smooth(0.024, 0.010, off) * (along_it > 0) * smooth(long, long - 0.03, along_it))
    much = np.maximum(much, 0.9 * smooth(0.022, 0.010, np.abs(u - 0.31)))         # the six sides in the middle
    much = np.maximum(much, 0.75 * smooth(0.016, 0.006, np.abs(r - 0.90)))
    glow = 0.30 * np.exp(-((r - 0.62) / 0.24) ** 2) + 0.35 * np.exp(-v / 0.05) * (u > 0.2) * (u < 0.95)
    glow = glow * smooth(1.0, 0.93, r)
    out = np.clip(much + glow, 0, 1)
    colour = mix(tone(0.46, 0.34, 1.0), tone(0.96, 0.98, 1.0), smooth(0.30, 0.95, out))
    out = np.where(out < 0.04, 0, out)
    return Picture(np.rint(np.dstack([np.clip(colour, 0, 1), out]) * 255).astype(np.uint8), "rgba8")


def halo(rig, paint):
    """It stands behind her head, seen from before and behind, and is hidden until her program shows it."""
    part = rig.parts["halo"]
    part.hidden = True
    ids = [part.corner((sx * HALO, sy * HALO, 0.0), (0, 0, 1)) for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    q = [(part, i, uv) for i, uv in zip(ids, ((0, 1), (1, 1), (1, 0), (0, 0)))]
    for a, b, c in ((0, 1, 2), (0, 2, 3)):
        part.face(paint, q[a], q[b], q[c])
        part.face(paint, q[a], q[c], q[b])


# --- all of her -----------------------------------------------------------------------------------

def pictures(skin_flat):
    sheet = Sheet(skin_flat, {n: shape.PIECES[n][0]() for n in shape.PIECES}, SKIN)
    table = noise(256, 256, 8, 8, 79)
    coats = {n: COATS[n](spots, table) for n, spots in sheet.spots.items()}
    return {"sh_skin": sheet.picture(coats), "sh_halo": halo_picture(), "sh_moon": moon_picture(),
            "sh_gear": opaque(np.clip(PATCHES.lay(PAINTS), 0, 1), mipmaps=True)}


def build(skin_flat):
    """The rig with all her corners on it, at rest: its root is rig.root."""
    rig = Rig(joints())
    under = Part("skin")
    wear(rig, skin_flat, shape, hangs, placed, Paint("sh_skin", lit=1.0), under)
    things = Things(PATCHES)
    dress(things)
    lay(rig, things, under, Paint("sh_gear", lit=1.0))
    for k in range(MOON_FEATHERS):
        moon_feather(rig, k, Paint("sh_moon"))
    halo(rig, Paint("sh_halo", blend="light"))
    late = [rig.parts[f"moonfeather{k + 1}"] for k in range(MOON_FEATHERS)] + [rig.parts["halo"]]
    for part in late:
        rig.root.children.remove(part)
    for part in [under, *late]:             # the halo last, for all of her is seen through it
        rig.root.add(part)
    rig.root.add(Part("aim", np.array(AIM)))
    return rig
