"""Captain Blackwick: his bones and coat painted, his torn skirts, hat, lantern and sword, on his joints.

The six colours his blade and lantern burn in are twelve hidden parts, blade_red to blade_silver and then lamp_red
to lamp_silver, six numbers running each: the fight's program or a scene shows the two of one colour.
"""

import math

import numpy as np

import blackwick_shape as shape
from blackwick_shape import ELBOW, EYE, FRAME, HANDLE, JAW, WRIST
from people import HALF, small      # noqa: I001  (it finds the folder of the next)
from bones import Rig, hand_at_rest, unit
from gear import Patches, Things, curve, lay, step_of, wear
from paint import Sheet, mix, noise, opaque, smooth, tone
from pearl_file import Paint, Part
from pearl_textures import Picture, glow, tongue
from trims import across, gold, plain

SKIN, GEAR = 512, 512
AIM = (0.0, 32.0, 2.5)
HAND = 1.22         # his fists, against their clay
ASKED = {"BLADE": "blade_red", "LANTERN": "lamp_red"}   # in enemies.lua: the first of the parts his program shows
COLOURS = ("red", "green", "blue", "purple", "yellow", "silver")        # the order the lanterns were won in
HUES = ((1.0, 0.16, 0.08), (0.18, 1.0, 0.26), (0.12, 0.42, 1.0), (0.66, 0.18, 1.0), (1.0, 0.74, 0.06),
        (0.66, 0.80, 0.94), (1.0, 0.66, 0.14), (0.30, 0.46, 0.40))     # and then the amber of his eyes, and fog
AMBER, FOG = 6, 7

r = hand_at_rest(ELBOW, WRIST, -1)
GRIP = FRAME.held(HANDLE, -1, HAND)         # the middle of his right fist
BLADE, WIDE, FLAT = -r[:, 0], r[:, 1], r[:, 2]      # along the sword, across its blade, through it
LONG = 23.0         # from the grip to the tip
RING = FRAME.held(HANDLE, 1, HAND)          # where his left fist holds the lantern's ring
LAMP = 6.6          # how far under it the middle of its glass is
EYES = 1.05         # how much larger his eyes' lights are than their clay holds

# The torn skirts: how far round from the front each begins and ends, and how low its point hangs.
PANELS = ((27, 78, 4.6), (78, 130, 3.0), (130, 180, 5.0), (180, 230, 3.4), (230, 282, 5.4), (282, 333, 3.8))
SKIRT = ((27.6, 3.45, 2.75), (23.0, 5.7, 4.4), (18.0, 6.4, 5.1), (13.5, 7.0, 5.7), (9.0, 7.6, 6.2), (4.5, 8.1, 6.6))


def on_sword(ahead, wide=0.0, flat=0.0):
    """A point of his sword at rest: from the grip to the tip, across the blade and through it."""
    return GRIP + BLADE * ahead + WIDE * wide + FLAT * flat


def round_him(deg, y, wide, deep):
    a = math.radians(deg)
    return np.array([math.sin(a) * wide, y, -0.5 + math.cos(a) * deep])


def joints():
    out = FRAME.joints()
    out["jaw"] = ("head", tuple(JAW), ())
    out["beard1"] = ("jaw", (0.0, 38.6, 3.8), HALF)
    out["beard2"] = ("beard1", (0.0, 33.8, 4.6), HALF)
    out["hat"] = ("head", (0.0, 48.6, -0.6), ())
    for s, side in (("L", 1), ("R", -1)):
        out["eye" + s] = ("head", (EYE[0] * side, EYE[1], EYE[2]), ())
    for k, (a, b, _) in enumerate(PANELS):
        out[f"strip{k}a"] = ("pelvis", tuple(round_him((a + b) / 2, 18.5, 5.6, 4.6)), HALF)
        out[f"strip{k}b"] = (f"strip{k}a", tuple(round_him((a + b) / 2, 11.5, 6.7, 5.6)), HALF)
    out["sword"] = ("handR", tuple(GRIP), ())
    out["flare1"] = ("sword", tuple(on_sword(5.0)), ())
    out["flare2"] = ("sword", tuple(on_sword(14.0)), ())
    out["lantern"] = ("handL", tuple(RING), ())
    return out


# --- his bones, his coat, his breeches and his boots ----------------------------------------------

STUFFS = ("coat", "cuff", "bone", "pants", "boot", "top", "shirt")
CLAY = shape.body()


def nearest(p, clay=CLAY, names=STUFFS):
    return [names[k] for k in clay.nearest(p, names)]


def hangs(name, side, p):
    """The parts the corners of a piece hang on."""
    s = "L" if side > 0 else "R"
    if name == "fist":
        return ["hand" + s if q[1] > -0.3 else f"hand{s}~0.5" if q[1] > -1.2 else "fore" + s for q in p]
    if name == "head":
        return ["head"] * len(p)
    if name == "jaw":
        return ["jaw"] * len(p)
    if name == "beard":
        return [beard_part(q[1]) for q in p]
    out = []
    for q, what in zip(p, nearest(p)):
        if what in ("coat", "cuff", "bone") and q[0] > 5.0 and q[1] < 41.0:
            out.append(FRAME.arm_part(s, q))
        elif what in ("pants", "boot", "top") and q[1] < 24.0:
            out.append(FRAME.leg_part(s, q))
        else:
            out.append(FRAME.back_part(q[1]))
    return out


def beard_part(y):
    return step_of(y, [("head", 41.8), ("jaw", 39.6), ("beard1~0.5", 37.6), ("beard1", 35.6), ("beard2~0.5", 33.2),
                       ("beard2", 30.8)])


def placed(name, side, p, n):
    if name != "fist":
        return p, n
    m = hand_at_rest(ELBOW, WRIST, side)
    return p * HAND @ m.T + WRIST * (side, 1, 1), n @ m.T


IVORY = tone(0.36, 0.40, 0.38), tone(0.84, 0.86, 0.79), tone(0.99, 0.99, 0.93)
SEA = tone(0.026, 0.070, 0.078), tone(0.078, 0.190, 0.182), tone(0.24, 0.41, 0.37)
SLATE = tone(0.09, 0.14, 0.16), tone(0.25, 0.35, 0.36), tone(0.45, 0.56, 0.55)
GREY = tone(0.20, 0.28, 0.29), tone(0.53, 0.63, 0.62), tone(0.82, 0.88, 0.85)
NIGHT = tone(0.025, 0.035, 0.045), tone(0.075, 0.105, 0.125), tone(0.20, 0.27, 0.29)
LINEN = tone(0.30, 0.34, 0.32), tone(0.66, 0.70, 0.62), tone(0.88, 0.90, 0.80)
BRASS = tone(0.20, 0.17, 0.08), tone(0.58, 0.48, 0.22), tone(0.95, 0.85, 0.50)
INK = tone(0.025, 0.045, 0.055)
BOOT = tone(0.035, 0.040, 0.045), tone(0.135, 0.140, 0.140), tone(0.34, 0.36, 0.34)
MIST = tone(0.34, 0.47, 0.44)


def stuff(spots, table, colours, grain=0.2, size=9.0, up=0.22):
    dark, middle, light = colours
    lit = np.clip(0.08 + 0.80 * spots.open ** 1.25 + up * spots.way[:,
        1] + grain * (spots.cloth(table, size) - 0.5), 0, 1)
    out = mix(mix(dark, middle, smooth(0.05, 0.6, lit)), light, 0.85 * smooth(0.58, 1.0, lit))
    return out * (0.62 + 0.38 * smooth(0.1, 0.8, spots.near))[:, None]


def paint_body(spots, table):
    p = spots.at
    near = np.array(nearest(p))
    x, y, z = np.abs(p[:, 0]), p[:, 1], p[:, 2]
    coats = {"coat": wet(spots, table), "cuff": wet(spots, table), "bone": stuff(spots, table, IVORY, 0.12),
             "pants": stuff(spots, table, NIGHT, 0.25), "boot": stuff(spots, table, NIGHT, 0.35, up=0.35),
             "top": stuff(spots, table, BOOT, 0.4, 3.0, up=0.4), "shirt": stuff(spots, table, LINEN, 0.3, 4.0)}
    out = np.zeros((len(p), 3))
    for name, coat in coats.items():
        out = np.where((near == name)[:, None], coat, out)
    # the waistcoat between the fronts of his coat, its buttons, and the pale edges of the coat beside it
    open_to = 0.9 + 0.17 * np.clip(y - 27.0, 0, 9) + 0.35 * np.clip(y - 36.0, 0, 3)
    front = (near == "coat") * smooth(0.3, 1.0, z) * (y > 25.0) * (y < 39.5)
    vest = front * smooth(0.1, -0.1, x - open_to)
    cloth = stuff(spots, table, SLATE, 0.25, 6.0)
    cloth = mix(cloth, cloth * 0.55, smooth(0.14, 0.06, x))
    for by in (28.6, 30.8, 33.0, 35.2):
        cloth = mix(cloth, BRASS[1], smooth(0.36, 0.26, np.hypot(x - 0.55, y - by)))
    out = mix(out, cloth, vest)
    edge = front * smooth(0.55, 0.4, np.abs(x - open_to - 0.55))
    out = mix(out, stuff(spots, table, (SEA[1], SEA[2], tone(0.50, 0.68, 0.58)), 0.3, 3.0), edge)
    out = mix(out, INK, 0.8 * front * smooth(0.14, 0.05, np.abs(x - open_to)))
    cuff = near == "cuff"
    on = (WRIST - ELBOW) / np.linalg.norm(WRIST - ELBOW)
    far = (p * (np.sign(p[:, 0]) + (p[:, 0] == 0))[:, None] - ELBOW) @ on
    length = np.linalg.norm(WRIST - ELBOW)
    out = mix(out, BRASS[1], cuff * smooth(0.28, 0.18, np.abs(far - length + 1.6)))
    # his boots give out into fog, and there is nothing under them
    feet = np.isin(near, ("boot", "top"))
    ragged = y + 1.6 * (spots.cloth(table, 2.2, 7) - 0.5)
    out = mix(out, mix(SLATE[0], MIST, smooth(5.5, 2.0, ragged)), feet * smooth(9.5, 5.0, ragged))
    return mix(out, BRASS[1], (near == "top") * smooth(0.2, 0.1, np.abs(y - 15.7)))


def wet(spots, table):
    """Black-green cloth that has been long at sea: it shines where it is wet, and salt has dried on it."""
    out = stuff(spots, table, SEA, 0.3, 11.0)
    shine = smooth(0.62, 0.78, spots.cloth(table, 7.0, 3)) * smooth(-0.1, 0.8,
        spots.way[:, 1] + 0.4 * spots.way[:, 2])
    out = mix(out, SEA[2] * 1.15, 0.35 * shine)
    salt = smooth(0.66, 0.76, spots.cloth(table, 4.0, 5)) * smooth(0.6, 0.7, spots.cloth(table, 17.0, 9))
    return mix(out, GREY[1], 0.4 * salt)


def paint_head(spots, table):
    """Bone: black eye holes, a hole for a nose, a row of teeth, and the cracks of a long time."""
    p = spots.at
    out = stuff(spots, table, IVORY, 0.14, 7.0, up=0.18)
    x, y, z = np.abs(p[:, 0]), p[:, 1], p[:, 2]
    front = smooth(0.8, 1.8, z)
    ring = np.hypot((x - EYE[0] - 0.05) / 1.08, (y - EYE[1] + 0.08 - 0.12 * (x - EYE[0])) / 0.96)
    out = mix(out, tone(0.20, 0.27, 0.28), 0.75 * smooth(1.55, 1.15, ring) * front)
    out = mix(out, INK * 0.6, smooth(1.3, 1.12, ring) * front)
    nose = np.maximum(x / np.maximum(0.12 + 0.42 * (44.15 - y), 0.02), np.abs(y - 43.55) / 0.68)
    out = mix(out, INK, smooth(1.12, 0.92, nose) * front)
    teeth = front * smooth(2.0, 2.5, z) * (x < 2.1) * smooth(41.95, 41.8, y) * (y > 40.9)
    ivory = mix(tone(0.66, 0.66, 0.52), tone(0.96, 0.95, 0.84), smooth(41.1, 41.6, y))
    ivory = mix(ivory, INK, smooth(0.09, 0.04, np.abs((x / 0.56 + 0.5) % 1 - 0.5) * 0.56))
    out = mix(out, ivory, teeth)
    out = mix(out, INK, 0.7 * front * smooth(0.12, 0.05, np.abs(y - 41.95)) * (x < 2.2) * (z > 2.0))
    out = mix(out, out * 0.55, 0.6 * smooth(1.2, 0.2, np.hypot((x - 2.9) / 0.9, (y - 42.5) / 1.1)) * front)
    crack = np.abs(x - 1.15 - 0.45 * np.sin(y * 2.9) - 0.25 * np.sin(y * 7.1) + 0.3 * (y - 49.0))
    out = mix(out, tone(0.20, 0.25, 0.24), 0.9 * smooth(0.11, 0.04, crack) * (y > 47.4) * (y < 50.3) * (z > 0))
    moustache = nearest(p, HEAD, ("beard", "bone", "teeth", "socket"))
    hair = stuff(spots, table, GREY, 0.5, 1.6, up=0.3)
    return np.where((np.array(moustache) == "beard")[:, None], hair, out)


def paint_jaw(spots, table):
    p = spots.at
    out = stuff(spots, table, IVORY, 0.14, 6.0)
    x, y, z = np.abs(p[:, 0]), p[:, 1], p[:, 2]
    teeth = smooth(1.5, 2.2, z) * smooth(39.7, 39.85, y) * (x < 1.9)
    ivory = mix(tone(0.93, 0.92, 0.80), INK, smooth(0.09, 0.04, np.abs((x / 0.56 + 0.5) % 1 - 0.5) * 0.56))
    return mix(out, ivory, teeth)


def paint_beard(spots, table):
    """Long and grey, its strands running down to the point."""
    p, n = spots.at, len(table)
    across_it = p[:, 0] / (0.30 + 0.70 * np.clip((p[:, 1] - 27.0) / 12.0, 0, 1)) + 0.30 * np.sin(p[:, 1] * 0.6)
    strand = table[np.floor(p[:, 1] * 0.25).astype(int) % n, np.floor(across_it * 5.0 + 40).astype(int) % n]
    lit = np.clip(0.04 + 0.60 * spots.open + 1.1 * (strand - 0.5) + 0.18 * spots.way[:, 1], 0, 1)
    out = mix(mix(GREY[0], GREY[1], smooth(0.05, 0.55, lit)), GREY[2], smooth(0.6, 1.0, lit))
    return out * (0.6 + 0.4 * smooth(0.05, 0.7, spots.near))[:, None]


def paint_fist(spots, table):
    return stuff(spots, table, IVORY, 0.16, 3.0)


HEAD = shape.head()
COATS = {"body": paint_body, "head": paint_head, "jaw": paint_jaw, "beard": paint_beard, "fist": paint_fist}

# --- cloth, steel, brass and iron -----------------------------------------------------------------


def skirt(h, w):
    """The skirts of his coat: wet black-green, deep folds, and towards the hem it turns to fog."""
    y, x = across(h, w)
    grain = noise(h, w, 14, 24, 121)
    out = mix(SEA[0] * 1.5, SEA[1] * 1.08, np.clip(0.45 + 0.9 * (grain - 0.4), 0, 1))
    folds = np.sin(x * 40 + 3.0 * noise(h, w, 3, 5, 122))
    out = out * (1 + 0.34 * folds * smooth(0.12, 0.6, y))[..., None]
    out = mix(out, SEA[2], 0.45 * smooth(0.62, 0.82, noise(h, w, 9, 34, 123)) * smooth(0.95, 0.4, y))
    out = mix(out, GREY[1], 0.4 * smooth(0.68, 0.80, noise(h, w, 9, 9, 124)) * smooth(0.45, 0.8, y))
    ragged = y + 0.20 * (noise(h, w, 4, 22, 125) - 0.5)
    return mix(out, MIST, smooth(0.72, 1.02, ragged))


def lining(h, w):
    y, x = across(h, w)
    out = mix(tone(0.10, 0.17, 0.19), tone(0.04, 0.08, 0.09), np.clip(y * 1.6, 0, 1))
    out = out * (0.85 + 0.3 * noise(h, w, 4, 14, 126))[..., None]
    return mix(out, MIST * 0.8, smooth(0.80, 1.0, y))


def hat_felt(h, w):
    y, x = across(h, w)
    out = mix(tone(0.040, 0.075, 0.090), tone(0.115, 0.185, 0.200),
              np.clip(noise(h, w, 10, 10, 127) * 1.5 - 0.3, 0, 1))
    return mix(out, tone(0.24, 0.34, 0.35), 0.8 * smooth(0.90, 1.0, y))


def band(h, w):
    y, x = across(h, w)
    out = mix(tone(0.78, 0.54, 0.18), tone(1.0, 0.82, 0.40), np.sin(np.clip(y, 0, 1) * math.pi) ** 1.5)
    return out * (0.86 + 0.24 * noise(h, w, 4, 30, 128))[..., None]


def steel(h, w):
    """Blackened steel: x goes round the blade, so its edges and ridges catch the light."""
    y, x = across(h, w)
    edge = np.abs(np.cos(x * math.pi * 2))
    out = mix(tone(0.085, 0.10, 0.125), tone(0.24, 0.29, 0.33), noise(h, w, 20, 6, 129))
    out = mix(out, tone(0.66, 0.74, 0.78), 0.9 * smooth(0.80, 1.0, edge))
    return mix(out, tone(0.02, 0.03, 0.04), 0.7 * smooth(0.68, 0.82, noise(h, w, 24, 5, 130)))


def iron(h, w):
    y, x = across(h, w)
    out = mix(tone(0.05, 0.065, 0.07), tone(0.27, 0.31, 0.31), np.sin(np.clip(y, 0, 1) * math.pi) ** 2)
    out = mix(out, tone(0.62, 0.70, 0.66), 0.55 * smooth(0.10, 0.0, np.abs(y - 0.3)))
    return mix(out, tone(0.20, 0.42, 0.34), 0.6 * smooth(0.62, 0.78, noise(h, w, 8, 8, 131)))


def dark_glass(h, w):
    y, x = across(h, w)
    out = mix(tone(0.05, 0.09, 0.11), tone(0.22, 0.32, 0.36), np.sin(np.clip(y, 0, 1) * math.pi))
    return mix(out, tone(0.60, 0.74, 0.76), 0.6 * smooth(0.07, 0.03, np.abs((x * 3 + y * 0.3) % 1 - 0.25)))


def leather(h, w):
    y, x = across(h, w)
    out = mix(tone(0.07, 0.05, 0.05), tone(0.27, 0.19, 0.14), 0.3 + 0.8 * noise(h, w, 8, 24, 132))
    return mix(out, tone(0.55, 0.46, 0.34), 0.7 * smooth(0.05, 0.03,
                                                         np.abs(np.minimum(y, 1 - y) - 0.14)) * (np.sin(x * 90) > 0))


def fringe(h, w):
    y, x = across(h, w)
    out = mix(tone(0.40, 0.52, 0.50), tone(0.76, 0.84, 0.78), noise(h, w, 3, 20, 133))
    return out * (1.05 - 0.35 * y)[..., None]


def wisp(h, w):
    y, x = across(h, w)
    out = mix(tone(0.40, 0.50, 0.50), tone(0.72, 0.80, 0.78), noise(h, w, 2, 22, 134))
    return out * (1.0 - 0.3 * y)[..., None]


def weed(h, w):
    y, x = across(h, w)
    out = mix(tone(0.08, 0.20, 0.08), tone(0.34, 0.52, 0.16), noise(h, w, 6, 6, 135))
    return mix(out, tone(0.62, 0.72, 0.30), 0.5 * smooth(0.12, 0.0, np.abs(x - 0.5)))


def shell(h, w):
    y, x = across(h, w)
    out = mix(tone(0.80, 0.80, 0.68), tone(0.42, 0.46, 0.40), y)
    return out * (0.82 + 0.3 * np.abs(np.sin(x * 22)))[..., None]


PATCHES = Patches(GEAR, {
    "skirt": (0, 0, 256, 256), "steel": (256, 0, 64, 256), "lining": (320, 0, 64, 128), "hat": (384, 0, 128, 128),
    "band": (320, 128, 128, 32), "gold": (448, 128, 64, 64), "iron": (320, 160, 64, 64), "glass": (384, 160, 64, 32),
    "leather": (384, 192, 128, 32), "fringe": (0, 256, 64, 64), "wisp": (64, 256, 64, 128),
    "weed": (128, 256, 32, 128), "shell": (160, 256, 32, 32), "ink": (192, 256, 32, 32)})
PAINTS = {"skirt": skirt, "steel": steel, "lining": lining, "hat": hat_felt, "band": band, "gold": gold,
          "iron": iron, "glass": dark_glass, "leather": leather, "fringe": fringe, "wisp": wisp, "weed": weed,
          "shell": shell, "ink": plain(0.02, 0.04, 0.05)}


class Hues(Patches):
    """The picture of the six colours, twice as wide as high: a cell a colour, with a core, a glow and a flame."""

    def __init__(self):
        places = {}
        for k in range(len(HUES)):
            x, y = 64 * (k % 4), 64 * (k // 4)
            places.update({f"core{k}": (x, y, 32, 32), f"glow{k}": (x + 32, y, 32, 32),
                           f"tongue{k}": (x, y + 32, 64, 32)})
        super().__init__(256, places, inset=1.0)

    def spot(self, name, s, t):
        u, v = super().spot(name, s, t)
        return u, v * 2


def hues():
    out = np.zeros((128, 256, 3))
    for k, rgb in enumerate(HUES):
        x, y = 64 * (k % 4), 64 * (k // 4)
        rgb = np.array(rgb)
        up = np.sin(np.linspace(0.06, 0.94, 32) * math.pi)[:, None, None]
        core = mix(rgb * 0.82, rgb * 0.35 + 0.72, smooth(0.65, 1.0, up[..., 0]) * np.ones((32, 32)))
        out[y:y + 32, x:x + 32] = core
        much = {AMBER: 0.75, FOG: 0.45}.get(k, 1.0)
        for (w, h, left, top), made in (((32, 32, 32, 0), glow(32)), ((64, 32, 0, 32), tongue(32, 64))):
            hot = np.clip(made - 0.70, 0, 1)[..., None] * (0.0 if k == FOG else 1.6)
            out[y + top:y + top + h, x + left:x + left + w] = (made[..., None] * rgb + hot) * much
    return Picture(np.dstack([np.clip(out, 0, 1) * 255, np.full((128, 256), 255.0)]).astype(np.uint8), "rgb565")


# --- what he wears and carries --------------------------------------------------------------------

def bound(a, y, lift=0.0, x0=0.0):
    """The point of his coat at a height, `a` degrees round from the front to his left."""
    a = math.radians(a)
    way = np.array([math.sin(a), 0.0, math.cos(a)])
    far = np.linspace(0.3, 12.0, 400)
    d = CLAY.far(np.array([x0, y, -0.6]) + way * far[:, None], only=("coat",))
    out = np.nonzero(d > 0)[0]
    return np.array([x0, y, -0.6]) + way * (far[out[0]] + lift)


def dress(t):
    skirts(t)
    collar(t)
    front(t)
    epaulettes(t)
    sea_things(t)
    mouth(t)
    beard_locks(t)
    hair(t)
    hat(t)
    sword(t)
    lantern(t)


def skirt_part(k, y):
    if y > 22.0:
        return FRAME.back_part(min(y, 27.0))
    return step_of(y, [(f"strip{k}a~0.5", 20.5), (f"strip{k}a", 17.0), (f"strip{k}b~0.5", 12.5), (f"strip{k}b", 8.0)])


def skirts(t):
    """Six strips from his waist down, side by side at the top and torn apart below, each to a point of its own."""
    heights = (27.6, 25.0, 23.0, 20.5, 18.0, 15.5, 13.0, 10.5, 8.0, 5.6, 3.2)
    wides = np.array([(wide, deep) for _, wide, deep in SKIRT])
    at = [y for y, _, _ in SKIRT]
    for k, (a, b, low) in enumerate(PANELS):
        rows, ways, n = [], [], 6
        heights_k = [y for y in heights if y > low + 1.6]
        for i, y in enumerate(heights_k + [low]):
            wide = np.interp(y, at[::-1], wides[::-1, 0])
            deep = np.interp(y, at[::-1], wides[::-1, 1])
            torn = float(np.clip((15.5 - y) / (15.5 - low), 0, 1))
            middle, half = (a + b) / 2 + 5 * torn * math.sin(k * 2.3), (b - a) / 2 * (1 - 0.86 * torn ** 1.6)
            row = []
            for j in range(n):
                u = j / (n - 1) * 2 - 1
                fold = 1 + 0.07 * math.cos(u * 4.4 + k) * min((27.6 - y) / 8, 1) - (0.012 if abs(u) == 1 else 0)
                p = round_him(middle + half * u, y, wide * fold, deep * fold)
                if y == low:
                    p[1] += (1.7, 0.2, 1.1, -0.4, 1.5, 0.8)[(j + k) % n]
                elif torn > 0.3:
                    p[1] += 0.5 * math.sin(j * 3.1 + i + k)
                row.append(p)
            rows.append(row)
            ways.append(min((27.6 - y) / 24.0, 1.0))
        t.sheet(rows, "skirt", lambda i, j, k=k, hs=heights_k + [low]: skirt_part(k, hs[i]), "lining",
                s=(k / 6, (k + 1) / 6), ways=ways, thick=0.14, out=[(0, y, -0.5) for y in range(2, 30, 2)])


def collar(t):
    """Turned up high behind his head."""
    rows = []
    for y, wide, deep, edge, drop in ((38.6, 3.3, 3.0, 50, 1.6), (40.8, 3.9, 3.6, 56, 1.2),
                                      (43.4, 5.1, 4.6, 74, -0.6)):
        row = []
        for k in range(17):
            a = math.radians(edge + (360 - 2 * edge) * k / 16)
            row.append(np.array([math.sin(a) * wide, y - drop * max(0.0, math.cos(a)) + 0.3 * (k % 2) * (y > 42),
                                 -1.0 + math.cos(a) * deep]))
        rows.append(row)
    t.sheet(rows, "skirt", "chest", "lining", t=(0.0, 0.35), thick=0.2, out=[(0, 40, -0.8)])


def button(t, at, way, much, joint):
    t.group += 1
    t.turned(at, way, [(-0.1, much), (0.18, much * 0.95), (0.34, much * 0.55), (0.36, 0.02)], 9, "gold", joint)


def front(t):
    """Tarnished buttons, a wide belt with its buckle, and the chain across his waistcoat."""
    for y in (36.2, 33.2, 30.2):
        for a in (44, -44):
            at = bound(a, y, 0.02)
            button(t, at, (math.sin(math.radians(a)), 0.05, math.cos(math.radians(a))), 0.62, FRAME.back_part(y))
    n, rings = 24, []
    for up, out in ((-1, -0.1), (-0.9, 0.3), (0.9, 0.3), (1, -0.1)):
        rings.append([bound(360 * k / n, 26.7 + up * 0.85, 0.2 + out) for k in range(n)])
    t.group += 1
    t.rings(rings, "leather", "belly", around=3.999)
    at = bound(0, 26.7, 0.65)
    t.group += 1
    t.cord([at + p for p in np.array([(-1.3, 1.0, 0), (1.3, 1.0, 0), (1.3, -1.0, 0), (-1.3, -1.0, 0), (-1.3, 1.0, 0),
                                      (1.3, 1.0, 0)], float)], [0.3] * 6, 5, "gold", "belly")
    chain = [bound(0, 31.6, 0.3, 0.3), bound(14, 29.9, 0.4, 0.6), bound(30, 29.4, 0.4, 0.6), bound(44, 30.3, 0.3)]
    chain = curve(chain, [1] * 4, 13)[0]
    t.group += 1
    t.cord(chain, [0.17, 0.27] * 6 + [0.17], 5, "gold", "waist")


def epaulettes(t):
    """Pale and torn, one on each great shoulder."""
    for s, side in (("L", 1), ("R", -1)):
        joint = f"arm{s}~0.33"
        middle = np.array([6.9 * side, 39.9, -0.9])
        way = unit((0.22 * side, 1.0, 0.0))
        t.group += 1
        t.turned(middle, way, [(-0.3, 2.9), (0.25, 2.95), (0.55, 2.55), (0.85, 1.5), (0.95, 0.02)], 14, "fringe",
                 joint)
        button(t, middle + way * 0.9, way, 0.6, joint)
        across_it = unit(np.cross(way, (0.0, 0.0, 1.0)))
        for k in range(15):
            a = math.radians(-20 + 220 * k / 14)        # round the outer side of it
            out = across_it * -side * math.sin(a) + np.array([0.0, 0.0, math.cos(a)])
            start = middle + out * 2.75
            long = (2.2, 1.2, 1.9, 0.7, 2.6)[k % 5]
            end = start + out * 0.5 + np.array([0.0, -long, 0.0])
            t.group += 1
            t.cord([start, start + out * 0.45 - (0, 0.3, 0), end], [0.34, 0.27, 0.1], 4, "fringe", joint)


def sea_things(t):
    """Barnacles and a little weed on his left shoulder."""
    for at, big in (((4.6, 39.9, 1.0), 1.0), ((5.9, 39.3, 1.5), 0.75), ((4.0, 40.2, -0.2), 0.65),
                    ((5.2, 40.3, 0.4), 0.55), ((4.9, 38.4, 2.0), 0.6), ((3.9, 40.0, -2.4), 0.8)):
        at = np.array(at)
        way = unit(CLAY.way(at[None], 0.1)[0] + (0, 0.3, 0))
        on = CLAY.onto(at[None], 6, 0.6)[0]
        t.group += 1
        t.turned(on, way, [(-0.3, big), (0.45 * big, 0.72 * big), (0.85 * big, 0.45 * big), (0.86 * big, 0.3 * big),
                           (0.45 * big, 0.02)], 7, "shell", "chest")
    for line, wide in ((((5.6, 40.6, 0.4), (6.2, 39.2, 2.2), (5.5, 36.8, 2.7), (6.2, 34.4, 2.8), (5.6, 32.0, 2.6)),
                        0.6),
                       (((4.8, 40.2, 1.4), (4.4, 37.8, 2.8), (4.9, 36.2, 2.9), (4.3, 34.8, 2.8)), 0.42)):
        points = curve([np.array(p, float) for p in line], [1] * len(line), 11)[0]
        t.group += 1
        t.cord(points, [wide * (0.7 + 0.45 * abs(math.sin(i * 1.9))) for i in range(10)] + [0.08], 4, "weed", "chest",
               flat=0.3, side=(0, 0, 1))


def beard_locks(t):
    """Locks that lie on his beard, each to a point of its own."""
    clay, far = shape.beard(), np.linspace(9.0, -1.0, 500)
    for k, (x0, top, low, broad) in enumerate(((0.0, 38.4, 28.4, 0.62), (1.15, 39.0, 30.6, 0.6),
                                               (-1.15, 39.0, 31.4, 0.6),
                                               (2.0, 40.0, 33.8, 0.55), (-2.0, 40.0, 33.0, 0.55),
                                               (0.55, 36.0, 29.4, 0.42), (-0.55, 36.6, 29.9, 0.42))):
        points = []
        for u in np.linspace(0, 1, 6):
            y = top + (low - top) * u
            x = x0 * (1 - 0.72 * u ** 1.6) + 0.22 * math.sin(u * 7 + k) * (u > 0)
            d = clay.far(np.stack([np.full(len(far), x), np.full(len(far), y), far], axis=1))
            inside = np.nonzero(d < 0)[0]
            z = far[inside[0]] if len(inside) else 3.0
            points.append(np.array([x, y, z + 0.05 + 0.5 * u ** 3]))
        t.group += 1
        ys = np.linspace(top, low, 9)
        t.cord(points, [broad * 0.5, broad, broad * 0.95, broad * 0.7, broad * 0.4, 0.03], 4, "wisp",
               lambda i, _, ys=ys: beard_part(ys[min(i, 8)]), flat=0.45, smooth=9, side=(0, 0, 1), tip=True)


def mouth(t):
    """The dark behind his teeth."""
    t.group += 1
    t.turned((0.0, 39.5, 0.9), (0, 1, 0), [(0.0, 0.02), (0.25, 1.3), (1.0, 1.95), (1.8, 1.75), (2.4, 0.02)], 10,
             "ink",
             "head")


def hair(t):
    """What is left of it: thin grey wisps from under his hat, at the sides and behind."""
    for k, a in enumerate(range(76, 290, 17)):
        b = math.radians(a)
        way = np.array([math.sin(b), 0.0, math.cos(b)])
        start = np.array([0.0, 48.3, -0.6]) + way * 3.6
        long = 6.0 + 3.0 * math.sin(math.radians(a - 76) * 0.85) + (1.2 if k % 2 else 0.0)
        points = [start, start + way * 0.8 - (0, long * 0.35, 0), start + way * 0.5 - (0, long * 0.7, 0),
                  start + way * 1.5 - (0, long, 0)]
        t.group += 1
        t.cord(points, [0.55, 0.6, 0.36, 0.04], 4, "wisp", "head", flat=0.4, smooth=7, side=tuple(way), tip=True)


def brim(a, f):
    """A point of the hat's brim: a, radians from the front to his left; f, 0 at the crown and 1 at its edge."""
    s, c = math.sin(a), math.cos(a)
    wide, deep = 4.0 + f * (7.0 + 0.8 * abs(s) ** 6), 4.0 + f * (4.4 + 0.8 * max(-c, 0))
    drop = -3.7 * s * s + 0.35 * max(c, 0) ** 2 - 1.7 * max(-c, 0) ** 2
    lift = 0.7 * f * (1 - f)        # it swells up from the crown before it comes down
    return np.array([s * wide, 48.7 + drop * f ** 2 + 1.5 * lift, -0.6 + c * deep])


def hat(t):
    """Very broad and black, its brim swept down at the sides, with a band of gold."""
    n = 29
    rows = [[brim(2 * math.pi * k / (n - 1), f) for k in range(n)] for f in (0.0, 0.3, 0.62, 0.86, 1.0)]
    t.sheet(rows, "hat", "hat", "hat", ways=(0.0, 0.3, 0.6, 0.85, 1.0), thick=0.4, out=[(0, 38, -0.6)])
    t.group += 1
    t.cord(rows[-1] + rows[-1][1:2], [0.3] * (n + 1), 4, "hat", "hat", t=(0.93, 0.93))
    base = (0.0, 48.5, -0.6)
    t.group += 1
    t.turned(base, (0, 1, 0), [(0.0, 4.3), (1.8, 4.15), (4.4, 3.95), (5.9, 3.55), (6.6, 2.6), (6.75, 1.2),
                               (6.6, 0.02)],
             16, "hat", "hat")
    t.group += 1
    t.turned(base, (0, 1, 0), [(0.35, 4.3), (0.5, 4.5), (1.9, 4.38), (2.05, 4.15)], 16, "band", "hat", around=1.0)


def sword(t):
    """A heavy straight blade of blackened steel with a wide crossguard."""
    n, rings = 4, []
    for ahead, half in ((2.0, 1.25), (3.0, 1.55), (10.0, 1.42), (17.0, 1.34), (20.2, 1.18)):
        rings.append([on_sword(ahead, half), on_sword(ahead, 0, 0.45), on_sword(ahead, -half),
                      on_sword(ahead, 0, -0.45)])
    t.group += 1
    t.rings(rings, "steel", "sword", around=1.0, tip=on_sword(LONG))
    for side in (1, -1):        # the line down the middle of each face
        t.group += 1
        t.cord([on_sword(2.2, 0, 0.45 * side), on_sword(15.5, 0, 0.45 * side)], [0.2, 0.08], n, "ink", "sword")
    t.group += 1
    t.cord([on_sword(2.9, -4.4), on_sword(1.6, -2.4), on_sword(1.5), on_sword(1.6, 2.4), on_sword(2.9, 4.4)],
           [0.42, 0.55, 0.85, 0.55, 0.42], 6, "iron", "sword", side=tuple(FLAT), smooth=11)
    for side in (1, -1):
        button(t, on_sword(2.95, 4.45 * side), unit(BLADE + WIDE * 0.7 * side), 0.7, "sword")
    t.group += 1
    t.turned(on_sword(0.9), BLADE, [(0.0, 0.02), (0.05, 0.9), (1.2, 0.85), (1.4, 0.55)], 8, "gold", "sword")
    t.group += 1
    t.cord([on_sword(-2.7), on_sword(-0.5), on_sword(1.0)], [0.5, 0.62, 0.55], 7, "leather", "sword")
    t.group += 1
    t.turned(on_sword(-4.4), BLADE, [(0.0, 0.02), (0.1, 0.55), (0.6, 0.98), (1.3, 0.85), (1.75, 0.5)], 8, "iron",
             "sword")


def under(y):
    """A point so far under the lantern's ring."""
    return RING - np.array([0.0, y, 0.0])


def lantern(t):
    """The ship's great lantern, on its ring."""
    t.group += 1
    loop = [RING + np.array([math.sin(a) * 1.25, -1.15 + math.cos(a) * 1.25, 0.0]) for a in np.linspace(0,
        2 * math.pi, 15)]
    t.cord(loop, [0.24] * 15, 5, "iron", "lantern", side=(0, 0, 1))
    down = (0.0, -1.0, 0.0)
    t.group += 1
    t.turned(under(2.2), down, [(0.0, 0.02), (0.05, 0.5), (0.5, 0.62), (0.75, 1.3), (1.7, 2.6), (2.0, 3.0),
                                (2.25, 2.85),
                                (2.3, 2.2)], 8, "iron", "lantern", start=math.pi / 8)
    t.group += 1
    t.turned(under(4.4), down, [(0.0, 1.85), (0.5, 2.15), (3.9, 2.15), (4.4, 1.85)], 10, "glass", "lantern",
             around=1.0)
    t.group += 1
    t.turned(under(8.7), down, [(0.0, 2.2), (0.05, 2.85), (0.65, 2.9), (0.8, 2.35), (1.25, 1.7), (1.3, 0.6),
                                (1.75, 0.5),
                                (1.8, 0.02)], 8, "iron", "lantern", start=math.pi / 8)
    for k in range(4):
        a = math.pi / 4 + math.pi / 2 * k
        q = np.array([math.sin(a) * 2.38, 0, math.cos(a) * 2.38])
        t.group += 1
        t.cord([under(4.2) + q * 0.95, under(6.6) + q * 1.06, under(8.9) + q * 0.95], [0.24] * 3, 4, "iron",
               "lantern")
    for y in (4.75, 8.4):
        t.group += 1
        t.cord([under(y) + np.array([math.sin(a) * 2.3, 0, math.cos(a) * 2.3]) for a in np.linspace(0, 2 * math.pi,
            11)],
               [0.19] * 11, 4, "iron", "lantern")


# --- what of him is light -------------------------------------------------------------------------

def card(part, rig, paint, table, patch, joint, middle, along_it, broad):
    """A flat light: along_it and broad are its half sizes as ways, the patch's left to right and top to bottom."""
    ids = []
    for u, v in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
        at = middle + along_it * u + broad * v
        ids.append((*rig.corner(joint, at, (0, 1, 0)), table.spot(patch, (u + 1) / 2, (v + 1) / 2)))
    part.face(paint, ids[0], ids[1], ids[2])
    part.face(paint, ids[0], ids[2], ids[3])


def soft(part, rig, paint, table, k, joint, at, big, sides=3):
    """A round glow that shows from all round."""
    axes = (np.array([1.0, 0, 0]), np.array([0, 1.0, 0]), np.array([0, 0, 1.0]))
    for a, b in ((0, 1), (2, 1), (0, 2))[:sides]:
        card(part, rig, paint, table, f"glow{k}", joint, at, axes[a] * big, axes[b] * big)


def burning_blade(k, rig, table, solid, light):
    """The burning edge of the sword in one colour: a core along both edges and the ridge, and flames off them."""
    part, core = Part("blade_" + COLOURS[k]), Things(table)
    part.hidden = True
    patch = f"core{k}"

    def strip(line, faces):
        ids = [[core.corner(p, patch, j / 1, i / (len(line) - 1), "sword") for j, p in enumerate(pair)]
               for i, pair in enumerate(line)]
        for a, b in zip(ids, ids[1:]):
            core.face(a[0], b[0], b[1], a[1])
            core.face(a[0], a[1], b[1], b[0])       # from both sides
    for side in (1, -1):
        for flat in (0.14, -0.14):
            line = [(on_sword(d, side * (w - 0.34), flat), on_sword(d, side * (w + 0.22), flat * 0.3))
                    for d, w in ((2.6, 1.5), (10.0, 1.42), (17.0, 1.34), (20.3, 1.18))]
            line.append((on_sword(LONG - 0.7, 0.05 * side, flat), on_sword(LONG + 0.5)))
            strip(line, side)
        strip([(on_sword(d, -0.30, 0.56 * side), on_sword(d, 0.30, 0.56 * side)) for d in (2.6, 10.0, 16.5)], side)
    lay(rig, core, part, solid)
    for side in (1, -1):
        for i, d in enumerate((3.6, 7.0, 10.4, 13.8, 17.2, 20.4)):
            d += 0.7 * (side < 0)
            joint = "flare1" if d < 11 else "flare2"
            way = unit(BLADE + WIDE * side * (0.38 + 0.12 * (i % 2)))
            over = unit(np.cross(FLAT, way))
            long, broad = 2.7 + 0.5 * ((i + k) % 3), 1.25
            root = on_sword(d, side * 1.15) + way * long * 0.75
            card(part, rig, light, table, f"tongue{k}", joint, root, way * long, over * broad * side)
            card(part, rig, light, table, f"tongue{k}", joint, root, way * long * 0.8, FLAT * broad)
    way = BLADE
    card(part, rig, light, table, f"tongue{k}", "flare2", on_sword(LONG + 0.8), way * 3.2, WIDE * 1.5)
    for d in (6.0, 12.0, 18.0):
        soft(part, rig, light, table, k, "flare1" if d < 11 else "flare2", on_sword(d), 2.6, 2)
    return part


def burning_lamp(k, rig, table, solid, light):
    """The lantern's glass lit in one colour, and its glow."""
    part, core = Part("lamp_" + COLOURS[k]), Things(table)
    part.hidden = True
    core.turned(under(4.45), (0, -1, 0), [(0.0, 1.9), (0.5, 2.2), (3.85, 2.2), (4.35, 1.9)], 10, f"core{k}",
                "lantern",
                around=1.0)
    lay(rig, core, part, solid)
    soft(part, rig, light, table, k, "lantern", under(LAMP), 6.0)
    soft(part, rig, light, table, k, "lantern", under(LAMP), 3.4)
    return part


def eyes(rig, table, under_skin, solid, light):
    """Two small amber lights far back in the holes. Their joints' sizes make them dim."""
    core = Things(table)
    for s, side in (("L", 1), ("R", -1)):
        at = np.array([EYE[0] * side, EYE[1], EYE[2]])
        core.group += 1
        core.turned(at - (0, 0, 0.3), (0, 0, 1), [(0.0, 0.3), (0.3, 0.56 * EYES), (0.65, 0.44 * EYES),
                                                  (0.85, 0.02)], 9,
                    f"core{AMBER}", "eye" + s)
    lay(rig, core, under_skin, solid)
    halo = Part("eyeglow")
    for s, side in (("L", 1), ("R", -1)):
        at = np.array([EYE[0] * side, EYE[1], EYE[2] + 0.75])
        card(halo, rig, light, table, f"glow{AMBER}", "eye" + s, at, np.array([1.25, 0, 0]), np.array([0, 1.25, 0]))
    return halo


def mist(rig, table, light):
    """The fog his boots and the torn ends of his coat give out into."""
    part = Part("mist")
    for s, side in (("L", 1), ("R", -1)):
        soft(part, rig, light, table, FOG, "foot" + s, np.array([3.5 * side, 3.0, 0.3]), 2.7)
    for k, (a, b, low) in enumerate(PANELS):
        soft(part, rig, light, table, FOG, f"strip{k}b", round_him((a + b) / 2, low + 0.6, 7.5, 6.2), 2.0, 2)
    return part


def pictures(skin):
    sheet = Sheet(skin, {n: shape.PIECES[n][0]() for n in shape.PIECES}, SKIN)
    table = noise(256, 256, 8, 8, 93)
    coats = {n: COATS[n](spots, table) for n, spots in sheet.spots.items()}
    return {"bw_skin": sheet.picture(coats), "bw_gear": opaque(np.clip(PATCHES.lay(PAINTS), 0, 1), mipmaps=True),
            "bw_hues": hues()}


def build(skin):
    """The rig with all his corners on it, at rest: its root is rig.root."""
    rig = Rig(joints())
    body = Part("skin")
    wear(rig, skin, shape, hangs, placed, Paint("bw_skin", lit=1.0), body, {"fist": (1, -1)})
    things = Things(PATCHES)
    dress(things)
    lay(rig, things, body, Paint("bw_gear", lit=1.0))
    table = Hues()
    solid, light = Paint("bw_hues"), Paint("bw_hues", blend="light")
    halo = eyes(rig, table, body, solid, light)
    rig.root.add(body)                  # what he is seen through comes last
    rig.root.add(halo)
    rig.root.add(mist(rig, table, light))
    for make in (burning_blade, burning_lamp):
        for k in range(len(COLOURS)):
            rig.root.add(make(k, rig, table, solid, light))
    rig.root.add(Part("aim", np.array(AIM)))
    small(rig.root)
    return rig
