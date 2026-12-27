"""Stuffs and small things that more than one of the pagoda's fighters wears: gold, cord, a tassel, a moon's sickle.

A stuff is a function of (height, width) that gives the colours of its patch (gear.Patches); a thing is put on a
gear.Things and wants the patches "gold", "cord" and "tuft" on its sheet.
"""

import math

import numpy as np

from bones import unit
from paint import mix, noise, smooth, tone


def across(h, w):
    """How far down and how far across each point of a patch is, 0 to 1."""
    return np.arange(h)[:, None] / h * np.ones(w), np.arange(w)[None] / w * np.ones((h, 1))


def gold(h, w):
    y, _ = across(h, w)
    out = mix(tone(0.62, 0.36, 0.12), tone(1.0, 0.86, 0.46), np.clip(np.sin(y * math.pi) * 1.15, 0, 1))
    return mix(out, tone(1.0, 0.98, 0.84), smooth(0.16, 0.0, np.abs(y - 0.38))) * \
        (0.92 + 0.14 * noise(h, w, 8, 8, 41))[..., None]


def cord(h, w):
    y, x = across(h, w)
    turn = (x + y * 7) % 1
    return mix(tone(0.42, 0.03, 0.09), tone(0.96, 0.26, 0.24), np.sin(turn * math.pi) ** 0.7)


def tuft(h, w):
    y, x = across(h, w)
    out = mix(tone(0.50, 0.04, 0.10), tone(0.98, 0.30, 0.26), noise(h, w, 2, 20, 51))
    return mix(out, tone(0.98, 0.84, 0.44), smooth(0.16, 0.12, y))


def plain(*rgb):
    def paint(h, w):
        y, _ = across(h, w)
        return tone(*rgb) * (0.80 + 0.24 * np.sin(math.pi * np.clip(y * 1.1, 0, 1)))[..., None]
    return paint


def lacquer(h, w):
    y, x = across(h, w)
    out = mix(tone(0.035, 0.035, 0.07), tone(0.16, 0.18, 0.32), np.sin(y * math.pi) ** 2)
    return mix(out, tone(0.62, 0.70, 0.92), 0.7 * smooth(0.10, 0.0, np.abs(y - 0.34)))


def wood(h, w):
    y, x = across(h, w)
    ring = 0.5 + 0.5 * np.sin(26 * x + 3 * np.sin(4 * y) + 4 * noise(h, w, 3, 5, 51))
    return mix(tone(0.50, 0.28, 0.14), tone(0.68, 0.43, 0.23),
               ring) * (0.85 + 0.15 * noise(h, w, 24, 6, 52))[..., None]


def fluff(h, w):
    """A pompom."""
    y, _ = across(h, w)
    out = mix(tone(0.62, 0.76, 1.0), tone(1.0, 1.0, 1.0), noise(h, w, 12, 12, 33) * 0.7 + 0.35 * np.sin(y * math.pi))
    return out * (0.75 + 0.25 * np.sin(np.clip(y * 1.2, 0, 1) * math.pi))[..., None]


def crescent(t, at, up, out, radius, joint, thick=0.32, open_to=0.62, patch="gold"):
    """A moon's sickle, its horns to `up`, facing `out`."""
    at, up, out = np.asarray(at, float), unit(up), unit(out)
    side = np.cross(up, out)
    outer_line, inner_line = [], []
    for k in range(15):
        a = math.radians(-140 + 280 * k / 14)           # from one horn round the bottom to the other
        outer_line.append(at + (side * math.sin(a) - up * math.cos(a)) * radius)
        w = open_to * math.cos(a / 280 * 180) ** 0.8
        inner_line.append(at + (side * math.sin(a) - up * math.cos(a)) * radius * (1 - w))
    for e in (1, -1):
        t.group += 1
        first = len(t.faces)
        ids = [[t.corner(p, patch, k / 14, f, joint)
                for p, f in ((o, 0.0), ((o + i) / 2 + out * e * thick * (0.3 + 1.2 * (0 < k < 14)), 0.45), (i, 1.0))]
               for k, (o, i) in enumerate(zip(outer_line, inner_line))]
        for a, b in zip(ids, ids[1:]):
            for c in (0, 1):
                t.face(a[c], b[c], b[c + 1], a[c + 1])
        t.outward(first, [at - out * e * 3])


def tassel(t, points, joint, size=1.0, thick=0.2, smooth_to=6):
    """A cord through points, and a tassel at its end that hangs on in the same way."""
    points = [np.asarray(p, float) for p in points]
    t.group += 1
    t.cord(points, [thick] * len(points), 5, "cord", joint, smooth=smooth_to)
    t.group += 1
    t.turned(points[-1], unit(points[-1] - points[-2]),
             [(-0.1, 0.12), (0.2 * size, 0.42 * size), (0.55 * size, 0.36 * size), (0.8 * size, 0.48 * size),
              (2.6 * size, 0.68 * size), (2.65 * size, 0.02)], 7, "tuft", joint)


def slab(t, at, half, patch, joint, turn=None, taper=1.0):
    """A board with sharp edges. half: its half sizes; taper: how wide its underside is against its top."""
    turn = np.eye(3) if turn is None else turn
    at, first = np.asarray(at, float), len(t.faces)
    for axis in range(3):
        for e in (1, -1):
            a, b = (axis + 1) % 3, (axis + 2) % 3
            ids = []
            t.group += 1
            for s, r in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
                p = np.zeros(3)
                p[axis], p[a], p[b] = e, s, r
                if p[1] < 0:
                    p[0], p[2] = p[0] * taper, p[2] * taper
                ids.append(t.corner(at + turn @ (p * half), patch, (s + 1) / 2, (r + 1) / 2, joint))
            t.face(*ids)
            one = len(t.faces) - 2
            t.outward(one, [at])
    return first
