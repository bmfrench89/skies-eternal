"""A mist shade's paint and its body: a serpent's head of thick mist on a neck that fades as it goes down, wisps for a
mane, eyes that shine, and the pool of mist it rises from. SIZE is how large it is beside Kiri-orochi, whose numbers
are used here; the whole of it hangs on one part of that size (shade_moves.py)."""

import math

import numpy as np

import shade_shape as shape
from bones import Rig, unit
from kiri_body import fog_picture, scales, skirt, thin
from paint import Sheet, mix, noise, smooth, tone
from pearl_file import Paint, Part
from pearl_textures import Picture
from shade_shape import EYE, HEAD, JAW, K, ROOT, head_at
from gear import wear

SIZE = 0.62
SKIN = 256
RINGS, LONG = 13, 4.0
AIM = (0.0, 17.0, 3.0)
WISPS = ((0.0, 2.6, 0.4, 0.0), (1.7, 2.2, 0.0, 28.0), (-1.7, 2.2, 0.0, -28.0), (2.9, 0.8, 0.2, 72.0),
         (-2.9, 0.8, 0.2, -72.0), (2.7, -0.9, 0.6, 110.0), (-2.7, -0.9, 0.6, -110.0))    # their roots, and which way


def ring(k):
    """The name of a ring, the first behind its head."""
    return f"r{min(max(k, 0), RINGS - 1) + 1}"


def middle(k):
    return np.array([0.0, ROOT, -(k + 0.5) * LONG])


def thick(k):
    return float(np.interp((k + 0.5) / RINGS, (0.0, 0.15, 0.5, 0.8, 1.0), (3.05, 3.1, 4.0, 5.0, 6.2)))


def joints():
    out = {"base": (None, (0.0, 0.0, 0.0), ()), "head": ("base", tuple(HEAD), ()), "jaw": ("head", tuple(JAW), ())}
    for k in range(RINGS):
        out[ring(k)] = ("base", tuple(middle(k)), ())
    for k, (x, y, z, _) in enumerate(WISPS):
        out[f"wisp{k + 1}"] = ("head", tuple(head_at(x, y, z)), ())
        out[f"wispb{k + 1}"] = (f"wisp{k + 1}", tuple(head_at(x, y, z) + wisp_way(k) * 6.5), ())
    out["fog"] = ("base", (0.0, 0.0, 0.0), ())
    return out


def wisp_way(k):
    a = math.radians(WISPS[k][3])
    return unit((0.50 * math.sin(a), 0.50 * math.cos(a), -1.0))


# --- its paint ------------------------------------------------------------------------------------

PALE, HAZE, DUSK = tone(0.95, 0.98, 1.0), tone(0.60, 0.70, 0.92), tone(0.30, 0.34, 0.62)
HOLLOW = tone(0.10, 0.10, 0.28)
EMBER = tone(0.56, 1.0, 1.0)


def paint_head(spots, table):
    p, clay = spots.at, spots.clay
    x, y, z = ((p - HEAD) / K).T
    d = {k: clay.far(p, only=(k,)) for k in ("skin", "eye")}
    up = spots.way[:, 1]
    drift = spots.cloth(table, 9.0) + 0.5 * spots.cloth(table, 4.0, 2)
    lit = np.clip(0.04 + 0.62 * spots.open + 0.26 * up + 0.55 * (drift - 0.72), 0, 1)
    out = mix(DUSK, mix(HAZE, PALE, smooth(0.42, 0.85, lit)), smooth(0.05, 0.52, lit))
    _, gap, _, _ = scales(np.arctan2(np.abs(x), y + 0.8) * 4.2, -z / 0.82)
    out = mix(out, DUSK, 0.22 * gap * smooth(8.0, 4.0, z))          # hardly any scales are left in it
    e = (p - EYE) / K
    near = np.hypot(e[:, 1], e[:, 2] * 0.62)
    out = mix(out, HOLLOW, 0.95 * smooth(1.25, 0.75, near) * (np.abs(x) > 0.9))
    out = mix(out, HOLLOW, smooth(0.66, 0.42, np.linalg.norm((np.abs(x) - 1.08, y - 0.72, (z - 9.75) * 0.7), axis=0)))
    roof = (up < -0.3) & (y < -0.1) & (z > 2.0) & (np.abs(x) < 1.9)
    out = np.where(roof[:, None], mix(HOLLOW, DUSK, spots.open), out)
    return np.where((d["eye"] < d["skin"] + 0.02)[:, None], EMBER, out)


def paint_jaw(spots, table):
    x, y, z = ((spots.at - HEAD) / K).T
    up = spots.way[:, 1]
    out = mix(DUSK, HAZE, np.clip(0.2 + 0.9 * spots.open - 0.1 * up + 0.5 * (spots.cloth(table, 9.0) - 0.5), 0, 1))
    inside = (up > 0.3) & (np.abs(x) < 1.7) & (y > -1.9) & (z < 9.2)
    return np.where(inside[:, None], mix(HOLLOW, DUSK, spots.open), out)


COATS = {"head": paint_head, "jaw": paint_jaw}


def neck_picture(n=64, m=128):
    """Its neck, from the middle of its throat (left) to its ridge (right), and from the head (above), where it is
    thick, down to where nothing is left of it."""
    y, x = np.meshgrid((np.arange(m) + 0.5) / m, (np.arange(n) + 0.5) / n, indexing="ij")
    puffs = 0.6 * noise(m, n, 6, 3, 101) + 0.4 * noise(m, n, 14, 7, 102)
    free, gap, _, _ = scales((x - 0.22) * 9.0, y * 22.0)
    c = mix(DUSK, mix(HAZE, PALE, smooth(0.45, 0.75, puffs)), smooth(0.10, 0.50, puffs + 0.20 * free))
    c = mix(c, DUSK, 0.24 * gap * (x > 0.22) * smooth(0.7, 0.2, y))
    f = (y * 11.0) % 1
    c = mix(c, DUSK, 0.40 * smooth(0.16, 0.0, np.minimum(f, 1 - f)) * smooth(0.24, 0.20, x))
    much = smooth(0.72, 0.30, y + 0.40 * (puffs - 0.5)) * 0.97      # it comes to the ground at about 0.63
    much[-2:] = 0
    return Picture(np.rint(np.dstack([np.clip(c, 0, 1), np.where(much < 0.05, 0, much)]) * 255).astype(np.uint8),
                   "rgba8")


def wisp_picture(n=64):
    """Left a wisp, its root above; right the shine of an eye."""
    y, x = np.meshgrid((np.arange(n) + 0.5) / n, (np.arange(2 * n) + 0.5) / n, indexing="ij")
    puffs = noise(n, 2 * n, 5, 8, 103)
    middle_ = 0.5 + 0.10 * np.sin(5 * y)
    much = np.clip(1 - np.abs(x - middle_) / (0.40 * (1 - y) ** 0.7 + 0.02), 0, 1) ** 0.8 * smooth(1.0, 0.5, y)
    much = much * (0.5 + 0.7 * puffs)
    c = mix(HAZE, PALE, smooth(0.3, 0.8, much))
    r = np.hypot(x - 1.5, y - 0.5) * 2
    star = np.exp(-(r / 0.30) ** 2) + 0.6 * np.exp(-np.abs(y - 0.5) / 0.03 - np.abs(x - 1.5) / 0.20)
    c = np.where((x < 1)[..., None], c, mix(tone(0.30, 0.60, 1.0), tone(0.94, 1.0, 1.0), smooth(0.4, 0.9, star)))
    much = np.where(x < 1, much, np.clip(star, 0, 1) * smooth(1.0, 0.7, r))
    return Picture(np.rint(np.dstack([np.clip(c, 0, 1), np.where(much < 0.04, 0, np.clip(much, 0, 1))]) * 255)
                   .astype(np.uint8), "rgba8")


# --- its neck, its mane and its eyes --------------------------------------------------------------

def neck(rig, paint, sides=12):
    part = Part("neck")
    rows = []
    for k in range(-1, RINGS):
        r = 2.6 if k < 0 else thick(k)
        at = HEAD + (0, 0, 0.4) if k < 0 else middle(k)
        rows.append([])
        for i in range(sides + 1):
            a = 2 * math.pi * i / sides
            way = np.array([math.sin(a), -math.cos(a), 0.0])
            rows[-1].append((*rig.corner("head" if k < 0 else ring(k), at + way * r, way),
                             (min(2 * i / sides, 2 - 2 * i / sides), (k + 1) / RINGS)))
    for a, b in zip(rows, rows[1:]):
        for i in range(sides):
            part.face(paint, a[i], b[i], b[i + 1])
            part.face(paint, a[i], b[i + 1], a[i + 1])
    return part


def mane(rig, paint):
    """Wisps of mist that blow back from its skull, each two sheets through one another."""
    part = Part("wisps")
    for k, (x, y, z, _) in enumerate(WISPS):
        root, way = head_at(x, y, z), wisp_way(k)
        for turn in (0, 1):
            over = unit(np.cross(way, (0.0, 0.0, 1.0)))
            wide = over if turn else np.cross(way, over)
            rows = []
            for i in range(5):
                u = i / 4
                at = root + way * 13.0 * u - way * 0.8
                rows.append([(*rig.corner(f"wisp{k + 1}" if i < 3 else f"wispb{k + 1}", at + wide * 2.1 * e,
                                          (0, 1, 0)),
                              (0.25 + 0.24 * e, 0.02 + 0.96 * u)) for e in (-1, 1)])
            for a, b in zip(rows, rows[1:]):
                thin(part, paint, a[0], b[0], b[1], a[1])
    return part


def shine(rig, paint):
    """A light on each of its eyes, that lies on the eye."""
    part = Part("shine")
    for side in (1, -1):
        out = unit((0.90 * side, 0.10, 0.42))
        u = unit(np.cross((0, 1.0, 0), out))
        v = np.cross(out, u)
        at = EYE * (side, 1, 1) + out * 0.95 * K
        thin(part, paint, *((*rig.corner("head", at + (u * a + v * b) * 2.3, out), (0.75 + 0.24 * a, 0.5 + 0.48 * b))
                            for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))))
    return part


# --- all of it ------------------------------------------------------------------------------------

def pictures(skin_flat):
    sheet = Sheet(skin_flat, {n: shape.PIECES[n][0]() for n in shape.PIECES}, SKIN)
    table = noise(256, 256, 8, 8, 104)
    coats = {n: COATS[n](spots, table) for n, spots in sheet.spots.items()}
    return {"ms_skin": sheet.picture(coats), "ms_neck": neck_picture(), "ms_wisp": wisp_picture(),
            "ki_fog": fog_picture()}


def build(skin_flat):
    """The rig with all its corners on it, at rest: its root is rig.root."""
    rig = Rig(joints())
    under = Part("skin")
    wear(rig, skin_flat, shape, lambda name, side, p: [name] * len(p), lambda name, side, p, n: (p, n),
         Paint("ms_skin", lit=1.0), under)
    pool = Part("mist")
    skirt(pool, rig, "fog", [(1.0, 10.5), (6.0, 8.6), (11.0, 6.0), (16.5, 2.8), (23.0, 0.4)],
          Paint("ki_fog", blend="veil"), 18)
    for part in (under, pool, neck(rig, Paint("ms_neck", blend="veil", lit=1.0)),
                 mane(rig, Paint("ms_wisp", blend="veil")), shine(rig, Paint("ms_wisp", blend="light"))):
        rig.root.add(part)              # the pool is behind its neck: a veil hides what is drawn later behind it
    rig.root.add(Part("aim", np.array(AIM) / SIZE))
    return rig
