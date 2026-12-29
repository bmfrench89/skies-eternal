#!/usr/bin/env python3
"""The Long Night, the ghost ship of battle route 584 (docs/crewless-ship.md): the disc's galleon in 21 pictures of our
own, drawn here from noise and shapes, with a name tag of its own, and with the number of her own record of enemy ships.
The sky and the rocks of the route get pictures of ours too: she comes at night, in fog.

    python tools/mods/crewless_ship/ghost_ship.py FIELD [--sheet SHEET.png] [--write]

FIELD is the folder `field` of your own disc's files. The mod gets a patch (a584a.mld.patch, made over a573a.mld), which
holds our pictures and nothing of the disc's: of the disc's own only each slot's name, size and format are read.
"""

import argparse
import struct
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parents[3]
FIELD = ROOT / "assets" / "mods" / "crewless_ship" / "files" / "field"
sys.path.insert(0, str(ROOT / "tools" / "models"))
import gx_texture  # noqa: E402
import ninja  # noqa: E402
import patch  # noqa: E402

SOURCE, TARGET = "a573a.mld", "a584a.mld"
NAME, TAG = "The Long Night", "ts105023"  # the slot the disc has the ship's name in
RECORD, DISC_RECORD = 15, 43  # her record of `enemy_ships` (tables/ship.lua), and the one of the ship she is made from
S = 4  # shapes are drawn this much larger, then scaled down
WOOD, WOOD_DARK = (112, 128, 122), (34, 44, 46)
BRASS, BRASS_DARK = (96, 164, 142), (26, 62, 58)
IRON, IRON_DARK = (92, 104, 118), (20, 26, 34)
GLOW, GLOW_EDGE = (196, 255, 236), (54, 190, 176)
BONE, BONE_DARK = (206, 222, 206), (84, 108, 100)


def noise(w, h, sx, sy, seed):
    """Smooth noise 0 to 1 that repeats at the edges; sx, sy are the cells across and down."""
    r = np.random.default_rng(seed).random((sy, sx))
    ys, xs = np.arange(h) * sy / h, np.arange(w) * sx / w
    y0, x0 = ys.astype(int), xs.astype(int)
    fy, fx = (ys - y0)[:, None], (xs - x0)[None, :]
    fy, fx = fy * fy * (3 - 2 * fy), fx * fx * (3 - 2 * fx)
    a = r[y0][:, x0] * (1 - fx) + r[y0][:, (x0 + 1) % sx] * fx
    b = r[(y0 + 1) % sy][:, x0] * (1 - fx) + r[(y0 + 1) % sy][:, (x0 + 1) % sx] * fx
    return a * (1 - fy) + b * fy


def mix(a, b, t):
    t = np.clip(t, 0, 1)[..., None]
    return np.array(a, float) * (1 - t) + np.array(b, float) * t


def wood(w, h, rows, seed, across=True, dark=0.0):
    """Rotted planks: pale grain, black seams, slime running down."""
    if not across:
        return wood(h, w, rows, seed, True, dark).transpose(1, 0, 2)
    grain = noise(w, h, 6, max(2, h // 2), seed) * 0.6 + noise(w, h, 12, max(2, h // 3), seed + 1) * 0.4
    y = np.arange(h) * rows / h
    row, inside = y.astype(int), y % 1
    tone = np.random.default_rng(seed + 2).random(rows + 1)[row][:, None]
    out = mix(WOOD_DARK, WOOD, 0.15 + grain * 0.75 + (tone - 0.5) * 0.35 - dark)
    slime = np.clip(noise(w, h, max(4, w // 10), 3, seed + 3) - 0.62, 0, 1) * 2.2
    out = out * (1 - slime[..., None]) + np.array((58, 118, 96.0)) * slime[..., None]
    rot = noise(w, h, 9, max(3, rows * 2), seed + 4) > 0.83
    out[rot] *= 0.4
    seam = np.minimum(inside, 1 - inside) * h / rows
    out *= np.clip(0.25 + seam / 2.2, 0.25, 1)[:, None, None]
    return out


def metal(w, h, seed, light=BRASS, dark=BRASS_DARK, wear=1.0):
    n = noise(w, h, 5, 5, seed) * 0.5 + noise(w, h, 18, 18, seed + 1) * 0.3 + noise(w, h, w // 2, h // 2, seed + 2) * 0.2
    out = mix(dark, light, 0.1 + n * 0.95)
    pits = noise(w, h, 22, 22, seed + 3) > 0.86
    out[pits] *= 1 - 0.55 * wear
    return out


def frame(a, box, seed, light=BRASS, dark=BRASS_DARK, rivets=0):
    """A plate over part of a picture, lit from the top left, with rivets along it."""
    x0, y0, x1, y1 = box
    m = metal(x1 - x0, y1 - y0, seed, light, dark)
    m[:2] *= 1.35; m[:, :2] *= 1.2; m[-2:] *= 0.4; m[:, -2:] *= 0.5
    a[y0:y1, x0:x1] = m
    if rivets:
        long = x1 - x0 >= y1 - y0
        for k in range(rivets):
            t = (k + 0.5) / rivets
            cx, cy = (x0 + t * (x1 - x0), (y0 + y1) / 2) if long else ((x0 + x1) / 2, y0 + t * (y1 - y0))
            disc(a, cx, cy, 2.4, light)
    np.clip(a, 0, 255, a)


def disc(a, cx, cy, r, light):
    yy, xx = np.mgrid[0:a.shape[0], 0:a.shape[1]]
    d = np.hypot(xx - cx, yy - cy)
    a[d < r + 1] *= 0.45
    a[d < r] = np.array(light, float) * 1.05
    a[np.hypot(xx - cx + 0.8, yy - cy + 0.8) < r * 0.5] = np.clip(np.array(light, float) * 1.6, 0, 255)


def cloth(w, h, seed):
    """Old sailcloth: pale folds, stains from below, stitched seams and dark holes."""
    fold = noise(w, h, 11, 2, seed) * .6 + noise(w, h, 26, 2, seed + 1) * .4
    weave = noise(w, h, w // 2, h // 2, seed + 2)
    out = mix((58, 84, 82), (188, 208, 194), fold * .9 + weave * .25 - .02)
    stain = np.linspace(-.35, .6, h)[:, None] + noise(w, h, 9, 5, seed + 3) * .7 - .35
    out = out * (1 - np.clip(stain, 0, .7)[..., None]) + np.array((30, 66, 60.0)) * np.clip(stain, 0, .7)[..., None]
    out[noise(w, h, 13, 8, seed + 4) > .87] = (8, 16, 18)
    for y in range(h // 4, h, h // 4):
        out[y] *= .5
        out[y - 2:y + 3:4, ::5] = (22, 40, 40)
    return out


def mask(w, h, draw, blur=0.0):
    """A shape as 0 to 1, drawn S times larger; draw(d, s) gets the pen and a scaler."""
    im = Image.new("L", (w * S, h * S), 0)
    draw(ImageDraw.Draw(im), lambda *p: [v * S for v in p])
    im = im.resize((w, h), Image.LANCZOS)
    if blur:
        im = im.filter(ImageFilter.GaussianBlur(blur))
    return np.asarray(im, float) / 255


def lay(a, colour, m):
    a[...] = a * (1 - m[..., None]) + np.array(colour, float) * m[..., None]


def lit(a, draw, spread=5):
    """A hole with ghost light in it, spilling over what is round it."""
    h, w = a.shape[:2]
    core, halo = mask(w, h, draw), mask(w, h, draw, spread)
    a += np.array(GLOW_EDGE, float) * (np.clip(halo * 1.3, 0, 1) * 0.55)[..., None]
    n = noise(w, h, 5, 7, 991)[..., None]
    a[...] = a * (1 - core[..., None]) + (np.array(GLOW, float) * (0.62 + 0.38 * n)) * core[..., None]
    np.clip(a, 0, 255, a)


def skull(w, h, cx, cy, r):
    """(bone, sockets) masks of a skull of radius r."""
    def bone(d, s):
        d.ellipse(s(cx - r, cy - r * 1.05, cx + r, cy + r * 0.62), fill=255)
        d.polygon(s(cx - r * .62, cy + r * .3, cx + r * .62, cy + r * .3, cx + r * .46, cy + r * 1.1, cx - r * .46, cy + r * 1.1), fill=255)
        for k in range(-2, 3):
            d.line(s(cx + k * r * .19, cy + r * .74, cx + k * r * .17, cy + r * 1.1), fill=0, width=max(1, int(r * .07 * S)))
        d.polygon(s(cx, cy + r * .12, cx - r * .14, cy + r * .46, cx + r * .14, cy + r * .46), fill=0)

    def eyes(d, s):
        for k in (-1, 1):
            d.ellipse(s(cx + k * r * .42 - r * .27, cy - r * .22, cx + k * r * .42 + r * .27, cy + r * .28), fill=255)
    return mask(w, h, bone), eyes


def put_skull(a, cx, cy, r):
    h, w = a.shape[:2]
    bone, eyes = skull(w, h, cx, cy, r)
    lay(a, (10, 18, 20), np.clip(np.roll(bone, (2, 2), (0, 1)), 0, 1) * 0.8)
    shade = mix(BONE_DARK, BONE, 0.35 + noise(w, h, 14, 14, 77) * 0.7)
    a[...] = a * (1 - bone[..., None]) + shade * bone[..., None]
    lit(a, eyes, r * 0.12)


def arch(x0, y0, x1, y1):
    def draw(d, s):
        r = (x1 - x0) / 2
        d.pieslice(s(x0, y0, x1, y0 + 2 * r), 180, 360, fill=255)
        d.rectangle(s(x0, y0 + r, x1, y1), fill=255)
    return draw


def t00(w, h):  # what the shiny parts mirror: a dead green sky
    n = noise(w, h, 4, 5, 1) * .6 + noise(w, h, 9, 11, 2) * .4
    return mix((8, 26, 34), (134, 196, 180), n ** 1.7 * 1.5)


def t01(w, h):
    a = wood(w, h, 8, 11)
    for k, y in enumerate(range(132, h, 21)):
        frame(a, (0, y, w, min(h, y + 20)), 20 + k, IRON, IRON_DARK)
        frame(a, (20 + 53 * k % 150, y, 62 + 53 * k % 150, min(h, y + 20)), 30 + k, rivets=3)
    frame(a, (0, 0, w, 22), 12, rivets=6); frame(a, (8, 30, 120, 122), 13)
    frame(a, (18, 40, 110, 112), 14, IRON, IRON_DARK)
    lit(a, lambda d, s: d.regular_polygon((64 * S, 76 * S, 30 * S), 6, 30, fill=255), 9)
    return a


def t02(w, h):
    a = metal(w, h, 41, (122, 132, 112), (38, 46, 42))
    for k, y in enumerate((0, 60, 122, 190)):
        frame(a, (0, y, 190, y + 10), 42 + k, rivets=9)
    frame(a, (190, 40, 206, 206), 50); frame(a, (206, 40, 256, 206), 51, IRON, IRON_DARK)
    lit(a, lambda d, s: [d.ellipse(s(221, 62 + 36 * k, 243, 84 + 36 * k), fill=255) for k in range(4)], 5)
    frame(a, (186, 214, 256, 256), 52, rivets=5)
    return a


def t03(w, h):
    a = metal(w, h, 61)
    a[36:132, 20:] = cloth(w - 20, 96, 62)  # the sails
    def drape(d, s):
        for k in range(5):
            d.line(s(40 + 11 * k, 60, 66 + 11 * k, 130, 118 + 9 * k, 190, 170 + 7 * k, 240), fill=255, width=3 * S)
    lay(a, (18, 48, 46), mask(w, h, drape, 1.2) * .8)
    frame(a, (0, 0, w, 16), 63, rivets=8); frame(a, (0, 17, w, 36), 64)
    frame(a, (214, 120, 256, 256), 65, IRON, IRON_DARK, 4)
    put_skull(a, 52, 190, 38)
    return a


def t04(w, h):  # the great cabin's window, lit
    a = wood(w, h, 5, 71); frame(a, (0, 0, w, 24), 72, rivets=5)
    lay(a, BRASS, mask(w, h, arch(37, 18, 90, 112))); lay(a, (20, 44, 44), mask(w, h, arch(41, 22, 86, 108)))
    def panes(d, s):
        arch(43, 24, 84, 106)(d, s)
        d.rectangle(s(62, 20, 65, 110), fill=0)
        for y in (46, 66, 86):
            d.rectangle(s(40, y, 88, y + 3), fill=0)
    lit(a, panes, 7)
    return a


def t05(w, h):
    a = wood(w, h, 9, 81, across=False)
    frame(a, (0, 0, w, 14), 82, rivets=7); frame(a, (0, 112, w, h), 83, rivets=7)
    return a


def t06(w, h):
    a = wood(w, h, 6, 91); frame(a, (0, 60, w, 70), 92, rivets=8); frame(a, (62, 96, w, h), 93, IRON, IRON_DARK)
    lit(a, lambda d, s: [d.ellipse(s(66 + 21 * k, 104, 82 + 21 * k, 120), fill=255) for k in range(3)], 4)
    return a


def t07(w, h):
    a = metal(w, h, 101)
    for k, y in enumerate((0, 40, 64, 100)):
        frame(a, (0, y, w, y + 7), 102 + k, rivets=6)
    frame(a, (104, 0, w, 40), 108, IRON, IRON_DARK)
    return a


def t08(w, h):
    return wood(w, h, 4, 111, dark=.12)


def t09(w, h):
    a = wood(w, h, 4, 121, dark=.08); frame(a, (0, 0, w, 6), 122); frame(a, (0, 0, 8, h), 123, rivets=7)
    lit(a, lambda d, s: [arch(x, 22, x + 17, 54)(d, s) for x in (24, 88)], 6)
    return a


def t10(w, h):
    a = metal(w, h, 131, IRON, IRON_DARK); frame(a, (64, 44, w, 64), 132, IRON, IRON_DARK, 3)
    hexa = lambda y, r: (lambda d, s: d.regular_polygon((32 * S, y * S, r * S), 6, 0, fill=255))
    lay(a, (150, 172, 178), mask(w, h, hexa(32, 31))); lay(a, IRON_DARK, mask(w, h, hexa(32, 27))); lit(a, hexa(32, 20), 6)
    lay(a, (132, 152, 160), mask(w, h, hexa(96, 31))); lay(a, (44, 56, 66), mask(w, h, hexa(96, 26))); disc(a, 32, 96, 9, IRON)
    return a


def t11(w, h):
    a = metal(w, h, 141)
    for b in ((0, 0, w, 7), (0, h - 7, w, h), (0, 0, 7, h), (w - 7, 0, w, h)):
        frame(a, b, 142, rivets=6)
    return a


def t12(w, h):
    a = wood(w, h, 4, 151); frame(a, (0, 0, w, 32), 152)
    def swag(d, s):
        for k in range(3):
            d.arc(s(k * 48 - 18, -30, k * 48 + 34, 26), 0, 180, fill=255, width=3 * S)
    lay(a, (16, 44, 42), mask(w, h, swag))
    return a


def t13(w, h):
    return wood(w, h, 9, 161)


def t14(w, h):
    a = wood(w, h, 7, 171, dark=.15)
    def hole(d, s):
        d.rounded_rectangle(s(46, 42, 150, 86), 12 * S, fill=255); d.polygon(s(78, 44, 104, 24, 150, 20, 150, 60, 78, 60), fill=255)
    lay(a, BRASS, np.clip(mask(w, h, hole, 3.2) * 3, 0, 1)); frame(a, (38, 92, w, 100), 172, rivets=6)
    lit(a, hole, 5)
    return a


def t15(w, h):
    a = wood(w, h, 9, 181, dark=.3); a[:] *= .55
    for k in range(5):
        a[8:, 20 + 21 * k:30 + 21 * k] = wood(10, h - 8, 2, 182 + k, across=False)
    for k in range(6):
        a[14 + 20 * k:19 + 20 * k, 14:] = wood(w - 14, 5, 1, 190 + k)
    frame(a, (0, 0, 10, h), 189, rivets=6)
    return a


def t16(w, h):
    a = wood(w, h, 8, 201); frame(a, (0, 0, 14, h), 202, rivets=6); frame(a, (114, 0, w, h), 203, rivets=6)
    lay(a, IRON, mask(w, h, arch(24, 32, 98, 122))); door = mask(w, h, arch(31, 39, 91, 122))[..., None]
    a[:] = a * (1 - door) + wood(w, h, 10, 204, across=False, dark=.12) * door
    frame(a, (31, 92, 91, 99), 205, IRON, IRON_DARK, 5)
    lit(a, lambda d, s: d.rectangle(s(60, 44, 62, 120), fill=255), 4)  # light through the crack
    frame(a, (18, 122, 106, h), 206)
    return a


def t17(w, h):
    a = metal(w, h, 211, (122, 132, 112), (38, 46, 42)); frame(a, (0, 0, w, 28), 212, rivets=6)
    for k in range(6):
        frame(a, (48, 32 + 16 * k, w, 46 + 16 * k), 213 + k, IRON, IRON_DARK)
    frame(a, (0, 32, 44, h), 220, rivets=6)
    return a


def t18(w, h):
    a = metal(w, h, 221, IRON, IRON_DARK); frame(a, (0, 0, w, 38), 222, rivets=6); frame(a, (0, 42, w, 62), 223, IRON, IRON_DARK, 4)
    lay(a, (12, 16, 22), mask(w, h, lambda d, s: d.rectangle(s(68, 66, 128, 128), fill=255)))
    lay(a, (120, 140, 150), mask(w, h, lambda d, s: d.polygon(s(96, 68, 124, 118, 68, 118), fill=255)))
    lit(a, lambda d, s: d.ellipse(s(38, 102, 56, 120), fill=255), 4)
    return a


def t19(w, h):  # the rope net: open between the ropes
    a = wood(w, h, 16, 231)
    def net(d, s):
        for k in range(5):
            d.line(s(8 + 23 * k, 0, 8 + 23 * k, h), fill=255, width=7 * S); d.line(s(0, 4 + 31 * k, 112, 4 + 31 * k), fill=255, width=6 * S)
        d.rectangle(s(110, 0, w, h), fill=255)
    m = mask(w, h, net)
    return np.dstack([a, np.where(m > .5, 255.0, 0.0)])


def t20(w, h):  # the captain's mark: a skull in a broken chain, on torn black
    a = mix((10, 14, 18), (44, 54, 58), noise(w, h, 10, 24, 241))
    def ring(d, s):
        for k in range(14):
            if k not in (3, 4):
                d.arc(s(26, 4, 102, 80), k * 360 / 14, k * 360 / 14 + 17, fill=255, width=5 * S)
    lay(a, BRASS, mask(w, h, ring)); put_skull(a, 64, 40, 20)
    a[92:] = wood(w, h - 92, 2, 242, dark=.15); frame(a, (0, 88, w, 95), 243, rivets=7)
    return a


def name_tag():
    """64x64: the ship, 30 across, and under it the name in two rows of 16: what is right of 64 goes into the second."""
    k = 8
    ship = Image.new("RGBA", (32 * k, 32 * k), (0, 0, 0, 0))
    d = ImageDraw.Draw(ship)
    hull, dark, sail, glow = (92, 112, 108), (30, 42, 46), (178, 198, 186), GLOW

    def shape(points, fill, edge=(0, 0, 0)):
        d.polygon([(x * k, y * k) for x, y in points], fill=fill + (255,), outline=edge + (255,), width=k // 2)
    for x, top in ((9, 4), (16, 1), (22, 5)):
        d.line((x * k, top * k, x * k, 21 * k), fill=dark + (255,), width=k)
    shape([(4.5, 7), (12, 6), (13, 16), (10, 13.5), (8, 16.5), (3.5, 14.5)], sail)
    shape([(12.5, 3.5), (19.5, 3), (20.5, 16.5), (17.5, 13.5), (15, 16.5), (12, 15)], sail)
    shape([(20.5, 7), (26, 7.5), (27, 15.5), (24.5, 13.5), (21, 15.5)], sail)
    shape([(1, 16), (5, 19.5), (22, 19.5), (23, 14.5), (29, 14), (28, 21), (25.5, 26.5), (8, 26.5), (4, 22.5)], hull)
    d.line((4.5 * k, 22.5 * k, 27 * k, 22.5 * k), fill=dark + (255,), width=k)
    for x in (24.5, 26.7):
        d.rectangle(((x - .7) * k, 16 * k, (x + .7) * k, 18.6 * k), fill=glow + (255,))
    for x in (9, 13, 17, 21):
        d.rectangle(((x - .7) * k, 23.7 * k, (x + .7) * k, 25 * k), fill=glow + (255,))
    out = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    out.paste(ship.resize((32, 32), Image.BOX), (0, 0))
    font = ImageFont.truetype(str(ROOT / "assets" / "launcher" / "Fredoka-Medium.ttf"), 15)
    words = Image.new("L", (128, 16), 0)
    ImageDraw.Draw(words).text((1, 13), NAME, font=font, fill=255, anchor="ls")
    strip = Image.merge("RGBA", (*[Image.new("L", words.size, 255)] * 3, words))
    out.paste(strip.crop((0, 0, 64, 16)), (0, 32))
    out.paste(strip.crop((64, 0, 128, 16)), (0, 48))
    return np.asarray(out, float)


def layer(colour, alpha):
    """One color, or a picture of colors, seen through as far as `alpha` (0 to 1) says."""
    colour = np.broadcast_to(np.array(colour, float), (*alpha.shape, 3))
    return np.dstack([colour, np.clip(alpha, 0, 1) * 255])


def night(w, h):
    """The dome behind everything, from straight up to straight down: night, a pale green rim, the deep."""
    rows = [(0, (5, 8, 24)), (.3, (11, 20, 46)), (.5, (22, 42, 66)), (.62, (56, 92, 100)), (.8, (62, 100, 106)),
            (.92, (22, 40, 52)), (1, (8, 14, 24))]
    y = (np.arange(h) + .5) / h
    line = np.stack([np.interp(y, [a for a, _ in rows], [c[k] for _, c in rows]) for k in range(3)], -1)
    return np.repeat(line[:, None], w, 1)


def fog_bank(w, h):  # long streaks, one layer over another
    n = noise(w, h, 3, 9, 301) * .5 + noise(w, h, 7, 21, 302) * .32 + noise(w, h, 15, 40, 303) * .18
    return layer((128, 172, 168), (n - .3) * 1.7)


def stars(w, h):  # and a wisp of cloud here and there
    wisp = noise(w, h, 5, 6, 311) * .55 + noise(w, h, 13, 17, 312) * .3 + noise(w, h, 40, 40, 313) * .15
    a = layer((70, 98, 116), (wisp - .56) * 1.5)
    r = np.random.default_rng(314)
    for x, y, size in zip(r.integers(1, w - 2, 150), r.integers(1, h - 2, 150), r.random(150)):
        a[y, x] = (226, 240, 255, 255 if size > .3 else 146)
        if size > .86:
            a[y - 1:y + 2, x, 3] = a[y, x - 1:x + 2, 3] = 219
            a[y - 1:y + 2, x, :3] = a[y, x - 1:x + 2, :3] = (190, 226, 255)
    return a


def deep_cloud(w, h):
    n = noise(w, h, 3, 3, 321) * .5 + noise(w, h, 8, 8, 322) * .32 + noise(w, h, 20, 20, 323) * .18
    return layer((74, 104, 122), (n - .22) * 1.35)


def deep(w, h):
    n = noise(w, h, 4, 4, 331) * .55 + noise(w, h, 11, 11, 332) * .3 + noise(w, h, 30, 30, 333) * .15
    return mix((5, 9, 18), (44, 62, 76), (n - .3) * 1.8)


def rock(w, h, seed, pale=.5, upright=False):
    """Slate under a night sky: grain, darker cracks across or down."""
    grain = noise(w, h, 7, 9, seed) * .45 + noise(w, h, 30, 30, seed + 1) * .3 + noise(w, h, w // 2, h // 2, seed + 2) * .25
    bend = noise(w, h, 4, 4, seed + 3) * 1.6
    yy, xx = np.mgrid[0:h, 0:w]
    line = (xx / w * 5 if upright else yy / h * 5) + bend
    crack = np.clip(1 - np.abs(line % 1 - .5) * 9, 0, 1) * (noise(w, h, 6, 6, seed + 4) > .35)
    return mix((20, 28, 38), (112, 128, 134), grain * .75 + pale - .4) * (1 - .6 * crack[..., None])


def scree(w, h, seed):  # the edge of a slope: nothing above, rock below
    high = np.linspace(-.5, 1.5, h)[:, None] + (noise(w, h, 6, 4, seed) - .5) * .5 + (noise(w, h, w // 2, h // 2, seed + 1) - .5) * .5
    return layer(rock(w, h, seed + 2, .55), high)


SKY = {"s0200d00": night, "s0210d00": fog_bank, "s0203d00": stars, "s0002d00": deep_cloud, "s0001d00": deep}
ROCKS = {"tf049900": (.55, False), "tf049901": (.6, False), "tf049902": (.45, False), "tf049903": (.4, False),
         "tf019904": (.5, True), "tf019906": (.35, True), "tf041300": (.35, False), "tf041301": (.5, True),
         "tf041302": (.4, True), "tf041303": (.6, False)}
SLOPES = {"tf049905", "tf049910", "tf049911"}


def drawn(texture):
    """Our picture for a slot, or None for the ones that stay."""
    short = texture.name.lower()
    if short == TAG:
        return name_tag()
    w, h = texture.width, texture.height
    if short in SKY:
        a = SKY[short](w, h)
        return a if a.shape[2] == 4 else np.dstack([a, np.full((h, w), 255.0)])
    if short in ROCKS:
        return np.dstack([rock(w, h, int(short[2:]), *ROCKS[short]), np.full((h, w), 255.0)])
    if short in SLOPES:
        return scree(w, h, int(short[2:]))
    if not short.startswith("t4300") or texture.format is None:
        return None
    a = globals()["t" + short[-2:]](texture.width, texture.height)
    return a if a.shape[2] == 4 else np.dstack([a, np.full(a.shape[:2], 255.0)])


def put(data, texture, rgba):
    """The picture and its smaller levels in the texture's own bytes."""
    at = data.find(texture.image)
    assert at > 0 and data.find(texture.image, at + 1) < 0, texture.name
    room, start, colours, levels = len(texture.image) - texture.texels, at + texture.texels, None, b""
    if texture.format in (8, 9):  # its palette sits just before the texels; every level shares it
        count = 16 if texture.format == 8 else 256
        _, palette = gx_texture.quantize(rgba, count, texture.flags >> 4)
        data[start - count * 2:start] = palette
        colours = gx_texture.palette_colours(palette, texture.flags >> 4)
    while len(levels) < room:
        one = gx_texture.encode(texture.format, rgba, None if colours is None else gx_texture.nearest_indices(rgba, colours))
        if len(levels) + len(one) > room:
            break
        levels += one
        if rgba.shape[:2] == (1, 1):
            break
        rgba = gx_texture.downsample(rgba)
    data[start:start + len(levels)] = levels


def put_record(data):
    """Which enemy ship she is: the 15th of the 23 numbers of the ship's object (route_auxiliary, party_members.c)."""
    disc = struct.pack(">I56xI", 23, DISC_RECORD)
    at = data.find(disc)
    assert at > 0 and data.find(disc, at + 1) < 0, "the ship's object"
    data[at + 60:at + 64] = struct.pack(">I", RECORD)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("field", type=Path, help="the folder `field` of your disc's files")
    parser.add_argument("--sheet", help="a picture of all of them")
    parser.add_argument("--write", action="store_true", help="put the patch into the mod")
    args = parser.parse_args()
    before = patch.unpacked((args.field / SOURCE).read_bytes())
    data, tiles = bytearray(before), []
    for texture in ninja.texture_archive(bytes(before)):
        a = drawn(texture)
        if a is not None:
            rgba = np.rint(np.clip(a, 0, 255)).astype(np.uint8)
            put(data, texture, rgba)
            tiles.append((texture.name, rgba))
    put_record(data)
    print(len(tiles), "pictures")
    if args.sheet:
        across = 8
        sheet = Image.new("RGB", (across * 170, (len(tiles) + across - 1) // across * 190), (90, 60, 110))
        pen = ImageDraw.Draw(sheet)
        for k, (name, rgba) in enumerate(sorted(tiles, key=lambda t: t[0])):
            x, y = k % across * 170 + 5, k // across * 190 + 5
            im = Image.fromarray(rgba, "RGBA").resize((160, 160), 0)
            sheet.paste(im, (x, y + 20), im)
            pen.text((x, y + 3), name, fill="white")
        sheet.save(args.sheet)
    if args.write:
        (FIELD / (TARGET + ".from")).write_text(f"field/{SOURCE}\n", newline="\n")
        (FIELD / (TARGET + ".patch")).write_bytes(patch.make(before, bytes(data)))
        print(TARGET + ".patch:", (FIELD / (TARGET + ".patch")).stat().st_size, "bytes")


if __name__ == "__main__":
    main()
