# The pictures of the pagoda's first floor (rooms 362c to 362i), drawn from scratch with numpy and Pillow.
#   python floor_one_textures.py OUTDIR [NAME...]
# The timbers, stones and lanterns are the Great Gate Hall's (gate_hall_textures.py), the night
# sky's are the Moon Court's (moon_court_textures.py). Those that are added to what is behind
# them are black where nothing is; those with holes have an alpha.
import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gate_hall_textures as hall  # noqa: E402
import moon_court_textures as court  # noqa: E402
from dungeon_textures import colour, fbm, periodic_noise  # noqa: E402
from gate_hall_textures import grid, mix, picture, smooth  # noqa: E402
from moon_court_textures import lit, shrink, warped  # noqa: E402


def flat(c, n, m=None):
    return np.zeros((n, m or n, 3)) + colour(c)


# --- the Lantern Corridor ----------------------------------------------------------------------------


def year(h=128, w=256, k=4):
    """The four scrolls of the year side by side, each a picture on old silk: blossom, sun, leaf, snow."""
    one = w // 4
    out = np.zeros((h, w, 3))
    size = one * k, h * k
    sw, sh = size

    def ink(draw):
        img = Image.new("L", size, 0)
        draw(ImageDraw.Draw(img))
        return np.asarray(img.filter(ImageFilter.GaussianBlur(k * 0.35))).astype(float) / 255

    def branch(d):
        d.line([(0.05 * sw, 0.86 * sh), (0.30 * sw, 0.66 * sh), (0.44 * sw, 0.42 * sh), (0.72 * sw, 0.24 * sh)],
               fill=255,
               width=int(0.05 * sw), joint="curve")
        d.line([(0.30 * sw, 0.66 * sh), (0.66 * sw, 0.60 * sh), (0.86 * sw, 0.52 * sh)], fill=255,
               width=int(0.03 * sw))
        d.line([(0.44 * sw, 0.42 * sh), (0.20 * sw, 0.26 * sh)], fill=255, width=int(0.028 * sw))

    def flowers(part):
        def draw(d):
            for x, y, r in ((0.72, 0.23, 0.115), (0.86, 0.51, 0.10), (0.21, 0.25, 0.10), (0.60, 0.61, 0.085),
                            (0.46, 0.38, 0.12), (0.30, 0.66, 0.08), (0.62, 0.36, 0.07)):
                for n in range(5):
                    a = 2 * math.pi * n / 5 + x * 9
                    cx, cy, q = (x + 0.62 * r * math.cos(a)) * sw, y * sh + 0.62 * r * math.sin(a) * sw, 0.52 * r * sw
                    if part == "petal":
                        d.ellipse([cx - q, cy - q, cx + q, cy + q], fill=255)
                if part == "heart":
                    q = 0.24 * r * sw
                    d.ellipse([x * sw - q, y * sh - q, x * sw + q, y * sh + q], fill=255)
        return draw

    def sun(d):
        d.ellipse([0.20 * sw, 0.20 * sh, 0.80 * sw, 0.20 * sh + 0.60 * sw], fill=255)

    def waves(d):
        for row in range(4):
            y = (0.68 + 0.075 * row) * sh
            for n in range(-1, 4):
                cx = (n + 0.5 * (row % 2) + 0.25) * 0.36 * sw
                for q in (0.18, 0.12, 0.06):
                    d.arc([cx - q * sw, y - q * sw, cx + q * sw, y + q * sw], 180, 360, fill=255,
                          width=int(0.018 * sw))

    def maple(d):
        cx, cy, r = 0.52 * sw, 0.46 * sh, 0.40 * sw
        points = []
        for n, reach in enumerate((1.0, 0.95, 0.72, 0.50, 0.50, 0.72, 0.95)):
            a = math.radians(-90.0) + 2 * math.pi * n / 7
            half = math.pi / 7
            points += [(cx + reach * r * math.cos(a), cy + reach * r * math.sin(a)),
                       (cx + 0.30 * r * math.cos(a + half), cy + 0.30 * r * math.sin(a + half))]
        d.polygon(points, fill=255)
        d.line([(cx, cy), (cx - 0.05 * sw, cy + 0.26 * sh)], fill=255, width=int(0.03 * sw))
        d.polygon([(x * 0.34 + 0.12 * sw, y * 0.34 + 0.62 * sh) for x, y in points], fill=255)

    def snow(d):
        for x, y, r in ((0.50, 0.40, 0.36), (0.24, 0.76, 0.15), (0.76, 0.72, 0.18), (0.80, 0.14, 0.11)):
            for n in range(6):
                a = math.pi * n / 3 + 0.26
                tip = (x * sw + r * sw * math.cos(a), y * sh + r * sw * math.sin(a))
                d.line([(x * sw, y * sh), tip], fill=255, width=int(max(0.030 * sw * r / 0.36, 2)))
                for t in (0.5, 0.75):
                    foot = (x * sw + t * r * sw * math.cos(a), y * sh + t * r * sw * math.sin(a))
                    for turn in (-0.9, 0.9):
                        d.line([foot, (foot[0] + 0.28 * r * sw * math.cos(a + turn),
                                       foot[1] + 0.28 * r * sw * math.sin(a + turn))],
                               fill=255, width=int(max(0.022 * sw * r / 0.36, 2)))

    scrolls = (((0.80, 0.74, 0.60), [(branch, (0.20, 0.12, 0.08)), (flowers("petal"), (0.90, 0.42, 0.50)),
                                     (flowers("heart"), (0.98, 0.86, 0.42))]),
               ((0.82, 0.70, 0.46), [(waves, (0.12, 0.26, 0.48)), (sun, (0.84, 0.20, 0.09))]),
               ((0.78, 0.67, 0.48), [(maple, (0.76, 0.26, 0.06))]),
               ((0.16, 0.24, 0.42), [(snow, (0.90, 0.95, 1.0))]))
    y, x = grid(h, one)
    edge = np.minimum(np.minimum(x, 1 - x) * one, np.minimum(y, 1 - y) * h)
    for n, (silk, paints) in enumerate(scrolls):
        cloth = np.zeros((h, one, 3)) + colour(silk)
        cloth = cloth * (0.82 + 0.28 * hall.tall(fbm, h, one, 5, 5, 6010 + n))[..., None]
        for draw, tone in paints:
            cover = np.asarray(Image.fromarray((ink(draw)
                                                * 255).astype(np.uint8)).resize((one, h), Image.LANCZOS)) / 255
            cloth = mix(cloth, np.zeros((h, one, 3)) + colour(tone), cover * 0.94)
        border = np.zeros((h, one, 3)) + colour((0.40, 0.09, 0.07))
        cloth = mix(cloth, border * (0.8 + 0.3 * hall.tall(fbm, h, one, 16, 2, 6020))[..., None],
                    (edge < 4.5).astype(float))
        out[:, n * one:(n + 1) * one] = mix(cloth, np.zeros((h, one, 3)) + colour((0.72, 0.55, 0.25)),
                                            ((edge >= 4.5) & (edge < 6)).astype(float))
    return out


def flame(h=64, w=32):
    """A small flame, whole; it is added to what is behind it."""
    y, x = np.mgrid[0:h, 0:w]
    y, x = 1 - (y + 0.5) / h, (x + 0.5) / w * 2 - 1
    wide = np.where(y < 0.25, np.sqrt(np.clip(y / 0.25, 0, 1)), np.clip(1 - (y - 0.25) / 0.72, 0, 1) ** 0.8) * 0.62
    sway = 0.12 * np.sin(y * 5)
    body = smooth(1.0, 0.25, np.abs(x - sway) / np.maximum(wide, 1e-3)) * (y < 0.97)
    core = smooth(0.7, 0.0, np.abs(x - sway) / np.maximum(wide * 0.8, 1e-3)) * smooth(0.75, 0.15, y)
    out = colour((1.0, 0.45, 0.12)) * body[..., None] + colour((0.6, 0.55, 0.40)) * core[..., None]
    return np.clip(out, 0, 1)


def charm(h=64, w=32, k=6):
    """A paper charm that seals a door or a chest: brush strokes and a red stamp."""
    img = Image.new("RGB", (w * k, h * k), (226, 214, 180))
    d = ImageDraw.Draw(img)
    s = w * k
    dark, red = (32, 24, 22), (170, 34, 22)
    d.rectangle([0.06 * s, 0.06 * s, 0.94 * s, 1.94 * s], outline=red, width=int(0.045 * s))
    d.ellipse([0.30 * s, 0.17 * s, 0.70 * s, 0.57 * s], outline=red, width=int(0.07 * s))
    for (x0, y0, x1, y1, width) in ((0.5, 0.62, 0.5, 1.45, 0.10), (0.24, 0.78, 0.76, 0.74, 0.08),
                                    (0.28, 1.0, 0.72, 0.96, 0.075),
                                    (0.5, 1.05, 0.22, 1.42, 0.07), (0.5, 1.05, 0.80, 1.40, 0.07),
                                    (0.32, 1.52, 0.70, 1.50, 0.08)):
        d.line([(x0 * s, y0 * s), (x1 * s, y1 * s)], fill=dark, width=int(width * s))
    d.rectangle([0.38 * s, 1.62 * s, 0.62 * s, 1.84 * s], fill=red)
    out = picture(img.resize((w, h), Image.LANCZOS))
    return out * (0.86 + 0.2 * hall.tall(fbm, h, w, 6, 4, 6110))[..., None]


def shoji(n=64):
    """A paper screen with a warm light behind it, one a tile."""
    y, x = grid(n)
    bars = (np.abs((x * 3) % 1 - 0.5) > 0.44) | (np.abs((y * 4) % 1 - 0.5) > 0.43)
    frame = np.minimum(np.minimum(x, 1 - x), np.minimum(y, 1 - y)) < 0.045
    glow = 0.62 + 0.30 * np.sin(np.pi * y) * np.sin(np.pi * x)
    out = colour((1.0, 0.78, 0.48)) * (glow * (0.92 + 0.12 * fbm(n, 8, 3, 6150)))[..., None]
    return np.where((bars | frame)[..., None], colour((0.19, 0.12, 0.08)), out)


# --- the shrines ------------------------------------------------------------------------------------


def drum(n=128, k=4):
    """A drum's skin, whole: three comets that chase each other, and the studs round the edge."""
    s = n * k
    y, x = grid(s)
    dx, dy = (x - 0.5) * 2, (y - 0.5) * 2
    r, a = np.hypot(dx, dy), np.arctan2(dy, dx)
    skin = colour((0.86, 0.74, 0.54)) * (0.80 + 0.22
                                         * fbm(s, 5, 4, 6210))[..., None] * (1.05 - 0.30 * r ** 2)[..., None]
    comet = np.zeros((s, s))
    for n_ in range(3):             # a head, and a tail that thins as it goes round outside it
        t = 2 * math.pi * n_ / 3
        hx, hy = 0.255 * math.cos(t), 0.255 * math.sin(t)
        comet = np.maximum(comet, smooth(0.170, 0.155, np.hypot(dx - hx, dy - hy)))
        turn = (a - t) % (2 * math.pi)
        middle, half = 0.285 + 0.34 * turn / math.pi, 0.130 * np.clip(1 - turn / (1.05 * math.pi), 0, 1) ** 0.8
        comet = np.maximum(comet, smooth(0.012, 0.0, np.abs(r - middle) - half) * (turn < 1.05 * math.pi))
    out = mix(skin, np.zeros((s, s, 3)) + colour((0.10, 0.065, 0.06)), comet * 0.94)
    ring = smooth(0.012, 0.0, np.abs(r - 0.76) - 0.012)
    out = mix(out, np.zeros((s, s, 3)) + colour((0.45, 0.10, 0.07)), ring * 0.9)
    stud = (r > 0.80) & (r < 0.97)
    spots = np.hypot((((a / (2 * math.pi)) * 24) % 1 - 0.5) * 0.24, r - 0.885)
    rim = colour((0.33, 0.10, 0.075)) * (0.8 + 0.3 * fbm(s, 12, 3, 6220))[..., None]
    out = np.where((r > 0.80)[..., None], rim, out)
    out = mix(out, np.zeros((s, s, 3)) + colour((0.88, 0.68, 0.32)), smooth(0.060, 0.045, spots) * stud)
    return shrink(np.where((r > 0.985)[..., None], colour((0.10, 0.05, 0.04)), out), n, n)


def mirror(h=128, w=64):
    """The Mirror Maiden's tall mirror, whole: old silver, a moon in it that is not in the room."""
    y, x = grid(h, w)
    haze = hall.tall(fbm, h, w, 4, 5, 6310)
    out = mix(np.zeros((h, w, 3)) + colour((0.10, 0.16, 0.32)), np.zeros((h, w, 3)) + colour((0.46, 0.60, 0.82)),
              smooth(0.05, 0.95, 1 - y) * (0.5 + 0.7 * haze))
    r = np.hypot((x - 0.60) * w / h, y - 0.24)
    out = out + colour((0.45, 0.55, 0.72)) * np.exp(-(r / 0.13) ** 2)[..., None] * 0.7
    out = mix(out, np.zeros((h, w, 3)) + colour((0.93, 0.97, 1.0)), smooth(0.088, 0.078, r))
    body = np.hypot((x - 0.44) * w / h / (0.055 + 0.10 * smooth(0.45, 1.0, y)), 0) + 6 * smooth(0.52, 0.44, y)
    head = np.hypot((x - 0.44) * w / h / 0.045, (y - 0.42) / 0.060)
    shape = np.maximum(smooth(1.15, 0.75, body), smooth(1.15, 0.8, head))     # somebody who stands there, faint
    out = mix(out, np.zeros((h, w, 3)) + colour((0.04, 0.07, 0.17)), 0.55 * shape)
    streak = smooth(0.10, 0.0, np.abs((x + y * 0.35) % 0.9
                                      - 0.34)) + 0.6 * smooth(0.05, 0.0, np.abs((x + y * 0.35) % 0.9 - 0.52))
    return np.clip(out + 0.12 * streak[..., None], 0, 1)


def inlay(h=64, w=256):
    """A ring's inlay, once along u: silver waves in dark stone."""
    out = court.band(h, w)
    light = out.mean(2)
    return mix(np.zeros((h, w, 3)) + colour((0.12, 0.14, 0.20)) * (0.7 + 0.6 * light)[..., None],
               np.zeros((h, w, 3)) + colour((0.74, 0.80, 0.92)), smooth(0.30, 0.50, light))


# --- the storeroom -----------------------------------------------------------------------------------


def glaze(n=64):
    """A jar's glaze, u round it and v once up it: dark drips over brown clay, a lid of cloth."""
    y, x = grid(n)
    v = 1 - y
    clay = colour((0.43, 0.27, 0.17)) * (0.75 + 0.45 * fbm(n, 6, 4, 6410))[..., None]
    drip = 0.52 - 0.16 * periodic_noise(n, 9, 6420)[:1,
                                                    :] * np.ones((n, 1)) - 0.08 * periodic_noise(n, 24, 6421)[:1, :]
    over = colour((0.12, 0.27, 0.26)) * (0.85 + 0.5 * fbm(n, 5, 4, 6430))[..., None]
    out = mix(clay, over, smooth(-0.015, 0.02, v - drip))
    out = out + 0.16 * (smooth(0.05, 0.0, np.abs((x * 2) % 1 - 0.3)) * smooth(0.25, 0.6, v)
                        * smooth(0.88, 0.75, v))[..., None]
    cloth = colour((0.70, 0.58, 0.40)) * (0.75 + 0.35 * fbm(n, 24, 2, 6440))[..., None]
    out = np.where((v > 0.86)[..., None], cloth, out)
    return np.where((np.abs(v - 0.86) < 0.022)[..., None], colour((0.30, 0.20, 0.11)), out)


def crate(n=128):
    """The side of a box of boards, whole: planks in a frame, a mark burnt into them."""
    y, x = grid(n)
    wood = hall.boards(256)[::2, ::2]
    out = np.transpose(wood, (1, 0, 2)) * 1.15
    edge = np.minimum(np.minimum(x, 1 - x), np.minimum(y, 1 - y))
    out = np.where((edge < 0.10)[..., None], hall.timber(256)[::2, ::2] * 1.45, out)
    out = out * (1 - 0.55 * smooth(0.016, 0.0, np.abs(edge - 0.105)))[..., None]
    r, a = np.hypot(x - 0.5, y - 0.5), np.arctan2(y - 0.5, x - 0.5)
    mark = np.maximum(smooth(0.016, 0.006, np.abs(r - 0.21)), (r < 0.155) * smooth(0.0, 0.4, np.sin(a * 2 + r * 20)))
    out = out * (1 - 0.62 * mark)[..., None]
    nail = np.hypot((np.abs(x - 0.5) - 0.45), (np.abs(y - 0.5) - 0.45))
    return np.where((nail < 0.018)[..., None], colour((0.07, 0.06, 0.055)), out)


def straw(n=64):
    """A rice bag's straw, the stalks along v, tied across twice a tile."""
    y, x = grid(n)
    stalk = periodic_noise(n, 32, 6460)[:1, :] * 0.6 + 0.4 * fbm(n, 24, 2, 6461)
    out = colour((0.72, 0.58, 0.33)) * (0.55 + 0.75 * stalk)[..., None]
    tie = np.abs((y * 2) % 1 - 0.5) < 0.09
    twist = 0.7 + 0.5 * np.sin((x * 10 + y * 8) * 2 * math.pi)
    return np.where(tie[..., None], colour((0.50, 0.37, 0.18)) * twist[..., None], out)


# --- the garden and the grotto ------------------------------------------------------------------------


def moss(n=128):
    """Moss and short grass from above, tiling."""
    rough, fine = fbm(n, 5, 5, 6510), fbm(n, 40, 2, 6520)
    out = mix(flat((0.13, 0.23, 0.12), n), flat((0.33, 0.44, 0.19), n), np.clip(rough * 1.5 - 0.25, 0, 1))
    out = mix(out, flat((0.27, 0.23, 0.15), n), 0.55 * smooth(0.62, 0.72, fbm(n, 4, 4, 6530)))
    return out * (0.62 + 0.75 * fine)[..., None]


def gravel(n=128):
    """White gravel raked in lines along u, four a tile."""
    y, x = grid(n)
    wave = 0.5 + 0.5 * np.cos((y * 4) * 2 * math.pi)
    grain = np.random.default_rng(6550).random((n, n))
    out = colour((0.72, 0.71, 0.68)) * (0.62 + 0.30 * wave + 0.22 * (grain - 0.5))[..., None]
    return out * (0.92 + 0.12 * fbm(n, 4, 3, 6560))[..., None]


def crag(n=128):
    """Bare rock, tiling, for the grotto and the garden's stones; the tint says of what colour."""
    size = n * 2
    shift = fbm(size, 4, 4, 6610) - 0.5
    rough = warped(fbm(size, 3, 6, 6620), 0.10 * shift, 0.18 * shift)
    layers = 0.5 + 0.5 * np.sin((np.mgrid[0:size, 0:size][0] / size * 7 + 2.4 * rough) * 2 * math.pi)
    height = rough + 0.12 * layers
    light = 0.75 * lit(height, 0.45) + 0.25 * fbm(size, 32, 2, 6630)
    crack = np.clip(1 - np.abs(fbm(size, 4, 5, 6640) - 0.5) * 40, 0, 1)
    out = (0.42 + 0.82 * light) * (1 - 0.42 * crack)
    return shrink(np.repeat(out[..., None], 3, 2), n, n)


def cave(n=128):
    """The grotto's walls and floor, tiling: the same rock worn smooth by water."""
    size = n * 2
    shift = fbm(size, 3, 3, 6650) - 0.5
    height = warped(fbm(size, 3, 5, 6660), 0.12 * shift, 0.12 * shift)
    light = 0.70 * lit(height, 0.24) + 0.30 * fbm(size, 24, 2, 6670)
    seam = np.clip(1 - np.abs(warped(fbm(size, 3, 4, 6680), 0.1 * shift, 0.1 * shift) - 0.5) * 55, 0, 1)
    out = (0.58 + 0.46 * light + 0.20 * (fbm(size, 3, 3, 6690) - 0.5)) * (1 - 0.30 * seam)
    return shrink(np.repeat(out[..., None], 3, 2), n, n)


def fall(h=128, w=64):
    """Falling water, tiling both ways: white threads; it is added to what is behind it."""
    y, x = grid(h, w)
    n = h
    threads = np.zeros((h, w))
    for cells, seed, share in ((16, 6710, 0.55), (32, 6711, 0.45)):
        lines = periodic_noise(n, cells, seed)[:1, ::n // w] * np.ones((h, 1))
        breaks = periodic_noise(n, cells // 2, seed + 5)
        breaks = np.repeat(breaks[:, :n // 8], 8, 1)[:, ::n // w][:, :w]
        threads += share * lines * (0.45 + 0.75 * breaks)
    thread = smooth(0.34, 0.78, threads)
    out = colour((0.10, 0.20, 0.27)) + colour((0.62, 0.74, 0.80)) * thread[..., None]
    return np.clip(out, 0, 1)


def foam(n=64):
    """Spray where water strikes, whole, soft at the edge; it is added to what is behind it."""
    y, x = grid(n)
    r = np.hypot(x + 0.5 / n - 0.5, y + 0.5 / n - 0.5) * 2
    puff = smooth(0.25, 0.85, fbm(n, 6, 4, 6750)) * smooth(1.0, 0.35, r)
    return colour((0.58, 0.68, 0.74)) * puff[..., None]


def pond(n=128):
    """The garden's pool at night from above, tiling: dark water with a little light on the ripples."""
    shift = fbm(n, 4, 3, 6810) - 0.5
    rough = warped(fbm(n, 6, 4, 6820), 0.12 * shift, 0.12 * shift)
    line = np.clip(1 - np.abs(rough - 0.5) * 16, 0, 1)
    out = colour((0.045, 0.125, 0.185)) * (0.65 + 0.8 * fbm(n, 3, 4, 6830))[..., None]
    return out + colour((0.20, 0.36, 0.46)) * (0.75 * line ** 2)[..., None]


def fish(d, s, at, ink, spots, seed):
    """A koi from above in a cell of its own, its head to the right."""
    cx, cy = at
    body = []
    for side in (1, -1):
        row = []
        for t in np.linspace(0, 1, 24):
            half = 0.115 * math.sin(math.pi * min(1.0, 0.06 + 0.94 * t) ** 0.62) * (0.25 + 0.75 * t ** 0.5)
            bend = 0.045 * math.sin(t * 4.2)
            row.append((cx + (0.74 * t - 0.34) * s, cy + (bend + side * half) * s))
        body += row if side == 1 else row[::-1]
    tail = [(cx - 0.31 * s, cy + 0.02 * s), (cx - 0.49 * s, cy - 0.13 * s), (cx - 0.42 * s, cy + 0.0 * s),
            (cx - 0.48 * s, cy + 0.14 * s)]
    pale = tuple(int(c * 0.80) for c in ink)
    d.polygon(tail, fill=pale)
    for side in (1, -1):
        d.polygon([(cx + 0.14 * s, cy + side * 0.09 * s), (cx + 0.02 * s, cy + side * 0.23 * s),
                   (cx - 0.03 * s, cy + side * 0.10 * s)], fill=pale)
    d.polygon(body, fill=ink)
    rng = np.random.default_rng(seed)
    for _ in range(4):
        t, q = rng.uniform(0.15, 0.85), rng.uniform(0.04, 0.085) * s
        x, y = cx + (0.74 * t - 0.34) * s, cy + rng.uniform(-0.03, 0.05) * s
        d.ellipse([x - 1.5 * q, y - 0.8 * q, x + 1.5 * q, y + 0.8 * q], fill=spots)
    for side in (1, -1):
        d.ellipse([cx + 0.31 * s, cy + side * 0.045 * s - 0.014 * s, cx + 0.34 * s, cy + side * 0.045 * s + 0.014
                   * s], fill=(20, 16, 16))


def koi(h=64, w=128, k=6):
    """Two koi from above, a gold one and a silver one, each in a square, cut out."""
    s = h * k
    img = Image.new("RGB", (w * k, s), (120, 90, 60))
    d = ImageDraw.Draw(img)
    d.rectangle([s, 0, 2 * s, s], fill=(120, 130, 146))
    cover = Image.new("L", (w * k, s), 0)
    for target, inks in ((d, (((236, 168, 58), (246, 240, 226), 1), ((222, 230, 242), (96, 112, 150), 2))),
                         (ImageDraw.Draw(cover), ((255, 255, 1), (255, 255, 2)))):
        for n, (ink, spots, seed) in enumerate(inks):
            if target is d:
                fish(d, s, ((n + 0.5) * s, 0.5 * s), ink, spots, 6900 + seed)
            else:
                mask = Image.new("RGB", (s, s), 0)
                fish(ImageDraw.Draw(mask), s, (0.5 * s, 0.5 * s), (255, 255, 255), (255, 255, 255), 6900 + seed)
                cover.paste(mask.convert("L").point(lambda v: 255 if v > 10 else 0), (n * s, 0))
    rgb = picture(img.resize((w, h), Image.LANCZOS))
    return np.dstack([rgb, np.asarray(cover.resize((w, h), Image.LANCZOS)).astype(float) / 255])


def spray(blades, n=128, k=4):
    """A cluster of leaves, cut out, in greys for a tint to colour: long blades as bamboo has, or
    small round ones that lie over each other, darker below."""
    s = n * k
    img, cover = Image.new("L", (s, s), 130), Image.new("L", (s, s), 0)
    d, c = ImageDraw.Draw(img), ImageDraw.Draw(cover)
    rng = np.random.default_rng(7000 + blades)
    if blades:
        for _ in range(26):
            x, y = rng.uniform(0.25, 0.75) * s, rng.uniform(0.08, 0.60) * s
            a, reach = math.radians(rng.uniform(35, 145)), rng.uniform(0.26, 0.42) * s
            tip = (x + reach * math.cos(a), y + reach * math.sin(a))
            mid = ((x + tip[0]) / 2, (y + tip[1]) / 2)
            off = (0.030 * s * math.sin(a), -0.030 * s * math.cos(a))
            shape = [(x, y), (mid[0] + off[0], mid[1] + off[1]), tip, (mid[0] - off[0], mid[1] - off[1])]
            tone = int(rng.uniform(95, 225))
            d.polygon(shape, fill=tone)
            d.line([(x, y), tip], fill=int(tone * 0.7), width=k)
            c.polygon(shape, fill=255)
    else:
        for i in range(620):
            t = i / 619
            q, a = 0.44 * math.sqrt(rng.random()), rng.uniform(0, 2 * math.pi)
            x, y = (0.5 + q * math.cos(a)) * s, (0.5 + 0.92 * q * math.sin(a)) * s
            r = rng.uniform(0.018, 0.036) * s
            tone = int(np.clip(70 + 130 * t - 0.16 * (y - 0.5 * s) + rng.uniform(-22, 34), 40, 255))
            d.ellipse([x - r, y - 0.8 * r, x + r, y + 0.8 * r], fill=tone)
            c.ellipse([x - r, y - 0.8 * r, x + r, y + 0.8 * r], fill=255)
    grey = np.asarray(img.resize((n, n), Image.LANCZOS)).astype(float) / 255
    return np.dstack([grey] * 3 + [np.asarray(cover.resize((n, n), Image.LANCZOS)).astype(float) / 255])


def bark(n=64):
    """Old bark, tiling, its cracks along v."""
    y, x = grid(n)
    shift = fbm(n, 4, 3, 7110)
    ridge = periodic_noise(n, 12, 7120)[:1, :] * np.ones((n, 1))
    ridge = warped(ridge, 0 * shift, 0.10 * shift)
    return colour((0.36, 0.26, 0.20)) * (0.45 + 0.75 * ridge + 0.25 * fbm(n, 20, 2, 7130))[..., None]


PICTURES = {
    "year": year, "flame": flame, "charm": charm, "shoji": shoji, "drum": drum, "mirror": mirror, "inlay": inlay,
    "glaze": glaze, "crate": crate, "straw": straw, "moss": moss, "gravel": gravel, "stone": crag, "cave": cave,
    "fall": fall,
    "foam": foam, "pond": pond, "koi": koi, "leaves": lambda: spray(False), "blades": lambda: spray(True),
    "bark": bark,
    **{name: court.PICTURES[name] for name in ("white", "rooftile", "moon", "halo", "star")},
    **hall.PICTURES,
}


def write(out, names=None):
    os.makedirs(out, exist_ok=True)
    for name in names or PICTURES:
        dots = (np.clip(PICTURES[name](), 0, 1) * 255 + 0.5).astype(np.uint8)
        Image.fromarray(dots, "RGBA" if dots.shape[2] == 4 else "RGB").save(os.path.join(out, name + ".png"))


if __name__ == "__main__":
    write(sys.argv[1], sys.argv[2:])
