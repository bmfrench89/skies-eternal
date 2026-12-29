"""The lamplighter's board: two posts, planks and a little roof, six posters, a hook over each, and six lanterns to hang there.

A thing here is a list of flat faces, `(picture, corners, their places in the picture, colour)`, in the board's own space: x to
its left as it looks at you, y up from the ground, +z before it. No light of the town falls on it, so its faces carry their own
shade. A lantern is an object of its own, with the word CAUGHT over its poster, and its shine another, drawn after all else;
the town's script shows them (gen_towns.py).
"""

import math

import numpy as np

from gen_corner import (BOARD, FIGURE, HANGS, HEADING, HOOKS, LANTERN, MAN, MAN_HEADING, PLACE, READ, SHINE, STAMP, TOUCH)
import people       # noqa: F401  (it finds the folders of the next)
import posters
import town_file
from pearl_file import COLOURED, Paint, Part, model_file
from pearl_textures import light, mix, noise, opaque, smooth

POSTER, MIDDLE = (5.7, 8.55), 11.2              # how large a poster is, and how high its middle
TILTS = (-2.0, 1.6, -0.8, 2.4, -1.7, 1.0)       # degrees: no two were pinned up alike
SUN = np.array([0.35, 0.75, 0.56])
WHITE, IRON, BRASS = (1.0, 1.0, 1.0), (0.23, 0.22, 0.25), (0.78, 0.58, 0.26)
LIGHTS = [(1.0, 0.36, 0.26), (0.45, 0.92, 0.36), (0.38, 0.70, 1.0), (0.74, 0.50, 1.0), (1.0, 0.82, 0.28), (0.88, 0.94, 1.0)]


def shade(way):
    return 0.52 + 0.52 * max(0.0, float(np.dot(way, SUN)))


class Thing:
    def __init__(self):
        self.faces = []

    def quad(self, picture, corners, uvs=((0, 0), (1, 0), (1, 1), (0, 1)), colour=WHITE, lit=True, alpha=1.0):
        """Four corners, going round as the clock does not for who looks at the face."""
        p = np.array(corners, float)
        way = np.cross(p[1] - p[0], p[2] - p[0])
        k = shade(way / np.linalg.norm(way)) if lit else 1.0
        self.faces.append((picture, p, uvs, tuple(min(1.0, c * k) for c in colour) + (alpha,)))

    def box(self, picture, low, high, colour=WHITE, turn=None, about=(0, 0, 0), per=9.0, leave=""):
        """A box; `turn` turns it about a place. The picture runs along its longest side, `per` units each time."""
        low, high = np.array(low, float), np.array(high, float)
        longest = int(np.argmax(high - low))
        for axis in range(3):
            for side in (0, 1):
                if "xyz"[axis] + "-+"[side] in leave:
                    continue
                a, b = (axis + 1) % 3, (axis + 2) % 3
                if not side:
                    a, b = b, a
                corners, uvs = [], []
                for s, t in ((0, 0), (1, 0), (1, 1), (0, 1)):
                    p = np.where(np.arange(3) == axis, (low, high)[side], low)
                    p[a], p[b] = (low, high)[s][a], (low, high)[t][b]
                    along, over = (a, b) if b != longest else (b, a)
                    corners.append(p)
                    uvs.append(((p[over] - low[over]) / per + 0.13 * len(self.faces) % 1.0, (p[along] - low[along]) / per))
                corners = np.array(corners)
                if turn is not None:
                    corners = (corners - about) @ np.array(turn).T + about
                self.quad(picture, corners, uvs, colour)

    def round(self, picture, rings, colour, sides=6, lit=True, at=(0, 0, 0), alpha=1.0):
        """A thing turned on a lathe: rings (radius, y), from below."""
        for (r0, y0), (r1, y1) in zip(rings, rings[1:]):
            for k in range(sides):
                a, b = (2 * math.pi * (k + d) / sides for d in (0, 1))
                q = [(r0 * math.sin(a), y0, r0 * math.cos(a)), (r0 * math.sin(b), y0, r0 * math.cos(b)),
                     (r1 * math.sin(b), y1, r1 * math.cos(b)), (r1 * math.sin(a), y1, r1 * math.cos(a))]
                q = np.array(q) + at
                if r0 < 1e-6 or r1 < 1e-6:      # a tip: the way of the face from the corners that differ
                    way = np.array([math.sin((a + b) / 2), 0.5 if r1 < r0 else -0.5, math.cos((a + b) / 2)])
                    c = shade(way / np.linalg.norm(way)) if lit else 1.0
                    self.faces.append((picture, q, ((0, 0), (1, 0), (1, 1), (0, 1)),
                                       tuple(min(1.0, v * c) for v in colour) + (alpha,)))
                else:
                    self.quad(picture, q, colour=colour, lit=lit, alpha=alpha)

    def model(self, name, pictures, blend="solid"):
        """The thing as a model file's bytes."""
        root, paints = Part(name), {}
        for picture, places, uvs, colour in self.faces:
            paint = paints.setdefault(picture, Paint(picture, blend))
            c = [round(255 * v) for v in colour]
            some = [(root, root.corner(p, colour=c), tuple(map(float, uv))) for p, uv in zip(places, uvs)]
            for tri in ((0, 1, 2), (0, 2, 3)):
                a, b, d = (np.array(places[i]) for i in tri)
                if np.linalg.norm(np.cross(b - a, d - a)) > 1e-9:
                    root.face(paint, *(some[i] for i in tri))
        return model_file(name, [root], pictures, kind=COLOURED)[0]


def turn_z(degrees):
    c, s = math.cos(math.radians(degrees)), math.sin(math.radians(degrees))
    return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]])


def poster_at(thing, k, size=POSTER, uvs=None, picture="lampposters", z=0.62, tilt=0.0, high=MIDDLE, colour=WHITE):
    w, h = size[0] / 2, size[1] / 2
    flat = np.array([(-w, -h, 0), (w, -h, 0), (w, h, 0), (-w, h, 0)]) @ turn_z(tilt).T + (HOOKS[k], high, z)
    thing.quad(picture, flat, uvs or ((0, 1), (1, 1), (1, 0), (0, 0)), colour, lit=False)


def board():
    t = Thing()
    for x in (-21.6, 21.6):
        t.box("lampwood", (x - 1.0, -1.0, -1.0), (x + 1.0, 23.4, 1.0), (0.80, 0.72, 0.66), leave="y-")
        t.box("lampwood", (x - 1.5, -1.0, -1.5), (x + 1.5, 1.6, 1.5), (0.62, 0.58, 0.56), leave="y-")
    for k in range(4):          # the planks the posters are pinned to
        y, d = 5.4 + 3.0 * k, 0.06 * (k % 2)
        t.box("lampwood", (-20.6, y, -0.35), (20.6, y + 2.9, 0.4 + d), [(0.95, 0.88, 0.80), (0.86, 0.80, 0.73)][k % 2],
              leave="x-x+")
    t.box("lampwood", (-23.2, 21.9, -0.8), (23.2, 23.3, 0.8), (0.78, 0.70, 0.64))
    for side in (1, -1):        # a little roof against the rain
        lean = math.radians(27) * side
        turn = np.array([[1, 0, 0], [0, math.cos(lean), -math.sin(lean)], [0, math.sin(lean), math.cos(lean)]])
        a, b = (0.0, 4.4) if side > 0 else (-4.4, 0.0)
        t.box("lampwood", (-24.6, 25.3, a), (24.6, 25.9, b), (0.62, 0.36, 0.28), turn, (0, 25.6, 0))
    t.box("lampwood", (-25.0, 25.5, -0.55), (25.0, 26.5, 0.55), (0.55, 0.32, 0.26))
    for k, x in enumerate(HOOKS):
        left, top, right, low = posters.corners(k)
        poster_at(t, k, uvs=((left, low), (right, low), (right, top), (left, top)), tilt=TILTS[k])
        nail = np.array([0, POSTER[1] / 2 - 0.45, 0]) @ turn_z(TILTS[k]).T + (x, MIDDLE, 0.5)
        t.round("lampplain", [(0.22, 0.0), (0.22, 0.32), (0.0, 0.45)], IRON, 5, at=nail)
        hook = [(x, 22.4, 0.8), (x, 22.4, 2.0), (x, 21.6, 2.55), (x, 20.95, 2.0), (x, 21.25, 1.45)]
        for p, q in zip(hook, hook[1:]):
            p, q = np.array(p), np.array(q)
            way = (q - p) / np.linalg.norm(q - p)
            side, up = np.array([0.17, 0, 0]), np.cross(way, (1, 0, 0)) * 0.17
            for a, b in ((side + up, side - up), (side - up, -side - up), (-side - up, -side + up), (-side + up, side + up)):
                t.quad("lampplain", (p + b, q + b, q + a, p + a), colour=IRON)
    return t


def lantern(k):
    """The kth lantern on its hook, lit, and the word over the poster."""
    t, at = Thing(), np.array([HOOKS[k], HANGS - 5.0, 2.0])
    col = np.array(LIGHTS[k])
    for a in np.linspace(0, 2 * math.pi, 9)[:-1]:       # the ring it hangs by
        b = a + 2 * math.pi / 8
        rim = [np.array([r * math.sin(c), 4.55 + r * math.cos(c), 0]) for c in (a, b) for r in (0.42, 0.66)]
        t.quad("lampplain", [at + rim[0], at + rim[1], at + rim[3], at + rim[2]][::-1], colour=BRASS)
    t.round("lampplain", [(0.0, 0.0), (1.25, 0.05), (1.3, 0.4), (1.0, 0.6)], BRASS, 8, at=at)
    t.round("lampflame", [(1.0, 0.6), (1.18, 1.5), (0.95, 2.9)], tuple(0.35 + 0.65 * col), 8, lit=False, at=at)
    t.round("lampplain", [(0.95, 2.9), (1.45, 2.95), (0.85, 3.6), (0.5, 3.75), (0.45, 4.05), (0.0, 4.15)], BRASS, 8, at=at)
    for a in (45, 135, 225, 315):
        x, z = 1.22 * math.sin(math.radians(a)), 1.22 * math.cos(math.radians(a))
        t.box("lampplain", at + (x - 0.09, 0.4, z - 0.09), at + (x + 0.09, 3.0, z + 0.09), BRASS, leave="y-y+")
    return t


def shine(k):
    """Its light: a round glow that looks down the lane, and the word CAUGHT, which is cut out of its picture."""
    t, (x, y, z) = Thing(), (HOOKS[k], HANGS - 3.2, 3.6)
    r = 4.6
    t.quad("lampglow", [(x - r, y - r, z), (x + r, y - r, z), (x + r, y + r, z), (x - r, y + r, z)],
           ((0, 1), (1, 1), (1, 0), (0, 0)), LIGHTS[k], lit=False)
    return t


def stamp(k):
    t = Thing()
    poster_at(t, k, (5.4, 2.6), picture="lampcaught", z=0.86, tilt=16 + TILTS[k], high=MIDDLE - 0.2)
    return t


# --- pictures -----------------------------------------------------------------------------------------------------------


def wood(h=128, w=64):
    grain = noise(h, w, 2, 12, 71) * 0.6 + noise(h, w, 4, 24, 72) * 0.4
    knots = noise(h, w, 3, 2, 73)
    tone = mix(np.array([0.62, 0.45, 0.29]), np.array([0.36, 0.24, 0.15]), smooth(0.35, 0.72, grain))
    return tone * (0.80 + 0.35 * knots)[..., None]


def flame(n=32):
    y, x = (np.mgrid[0:n, 0:n] + 0.5) / n
    core = np.exp(-((x - 0.5) / 0.24) ** 2 - ((y - 0.5) / 0.42) ** 2)
    return np.repeat((0.62 + 0.38 * core)[..., None], 3, 2)


def glow(n=64):
    y, x = (np.mgrid[0:n, 0:n] + 0.5) / n * 2 - 1
    r = np.hypot(x, y)
    return 0.55 * np.clip(1 - r, 0, 1) ** 2.2


def caught(w=128, h=64):
    """The stamp in red ink: what is not ink is clear."""
    from PIL import Image, ImageDraw, ImageFont
    big = Image.new("L", (w * 4, h * 4), 0)
    on = ImageDraw.Draw(big)
    on.rounded_rectangle([10, 10, w * 4 - 11, h * 4 - 11], 26, outline=255, width=15)
    on.text((w * 2, h * 2 + 2), "CAUGHT", font=ImageFont.truetype(str(posters.FONTS / "Fredoka-SemiBold.ttf"), 118), fill=255,
            anchor="mm")
    ink = np.asarray(big.resize((w, h), Image.LANCZOS), float) / 255
    worn = np.clip(1.25 - 0.9 * noise(h, w, 8, 16, 75), 0, 1)
    out = np.empty((h, w, 4), np.uint8)
    out[..., :3] = (178, 30, 26)
    out[..., 3] = np.clip(ink * worn, 0, 1) * 255
    from pearl_file import Picture
    return Picture(out, "rgb5a3")


def pictures():
    plain = np.ones((8, 8, 3))
    return {"lampposters": opaque(posters.sheet() / 255.0, mipmaps=True), "lampwood": opaque(wood(), mipmaps=True),
            "lampplain": opaque(plain), "lampflame": opaque(flame()), "lampglow": light(glow()), "lampcaught": caught()}


# --- the file -----------------------------------------------------------------------------------------------------------


def things():
    """{key: (what stands there, how it is mixed with what is behind it, how the game draws it)}"""
    out = {BOARD: (board(), "solid", 1)}
    for k in range(6):
        out[LANTERN + k] = (lantern(k), "solid", 1)
        out[SHINE + k] = (shine(k), "light", 0x5001)
        out[STAMP + k] = (stamp(k), "veil", 0x5001)
    return out


def town_file_of(man):
    """The bytes of the corner's file, `man` being the model file of the old lamplighter."""
    drawn, out = pictures(), []
    for key, (thing, blend, how) in things().items():
        out.append(town_file.Prop(thing.model(f"lamp{key}", drawn, blend), key, PLACE, HEADING, draw=how))
    out.append(town_file.Figure(man, FIGURE, MAN, MAN_HEADING))
    out.append(town_file.Touch(TOUCH, MAN, (16, 26, 14)))
    out.append(town_file.Touch(READ, (PLACE[0] - 3.0, PLACE[1], PLACE[2] + 1.0), (36, 26, 6)))
    return town_file.write(out)
