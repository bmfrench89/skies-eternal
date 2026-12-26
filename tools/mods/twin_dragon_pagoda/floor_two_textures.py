# The pictures of the pagoda's second floor (rooms 362j to 362q), drawn from scratch with numpy and Pillow.
#   python floor_two_textures.py OUTDIR [NAME...]
# What the rooms share with the first floor is in floor_one_textures.py.
import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import floor_one_textures as one  # noqa: E402
import gate_hall_textures as hall  # noqa: E402
import moon_court_textures as court  # noqa: E402
from dungeon_textures import colour, fbm, periodic_noise  # noqa: E402
from floor_one_textures import flat  # noqa: E402
from gate_hall_textures import grid, mix, smooth  # noqa: E402


def ink(size, draw, blur=0.0):
    """What `draw` draws in white on a big black sheet, as numbers from 0 to 1."""
    img = Image.new("L", size, 0)
    draw(ImageDraw.Draw(img))
    if blur:
        img = img.filter(ImageFilter.GaussianBlur(blur))
    return np.asarray(img).astype(float) / 255


def small(a, h, w):
    """A big picture brought down to h by w."""
    big = Image.fromarray((np.clip(a, 0, 1) * 255 + 0.5).astype(np.uint8))
    return np.asarray(big.resize((w, h), Image.LANCZOS)).astype(float) / 255


# --- the Bell Garden ---------------------------------------------------------------------------------


def bronze(h=128, w=128):
    """A temple bell's bronze, u round it and v once up it: bands, rows of bosses, a lotus where the
    beam strikes, and green where the rain runs."""
    y, x = grid(h, w)
    v = 1 - y
    metal = colour((0.42, 0.33, 0.20)) * (0.70 + 0.45 * fbm(h, 6, 4, 8110))[..., None]
    light = np.zeros((h, w))
    for at in (0.06, 0.13, 0.42, 0.62, 0.92):           # the raised bands
        light += smooth(0.016, 0.006, np.abs(v - at)) - 0.8 * smooth(0.012, 0.0, np.abs(v - at + 0.020))
    up = smooth(0.016, 0.008, np.abs((x * 4) % 1 - 0.5)) * (v > 0.06) * (v < 0.92)
    light += 0.7 * up - 0.5 * smooth(0.016, 0.0, np.abs((x * 4) % 1 - 0.56)) * (v > 0.06) * (v < 0.92)
    bx, by = (x * 16) % 1 - 0.5, ((v - 0.64) / 0.085) % 1 - 0.5
    boss = smooth(0.34, 0.20, np.hypot(bx, by)) * (v > 0.64) * (v < 0.895)
    light += 0.9 * boss - 0.5 * smooth(0.42, 0.34, np.hypot(bx, by + 0.12)) * (v > 0.64) * (v < 0.895) * (1 - boss)
    lx, ly = ((x * 2) % 1 - 0.5) * 2.1, (v - 0.27) * 4.2
    r, a = np.hypot(lx, ly), np.arctan2(ly, lx)
    light += 0.9 * smooth(0.05, 0.0, np.abs(r - 0.30 - 0.05 * np.cos(8 * a))) + 0.6 * smooth(0.13, 0.09, r)
    out = metal * (1 + 0.75 * light)[..., None]
    green = smooth(0.46, 0.70, 0.6 * periodic_noise(h, 14, 8120)[:1, :] + 0.5 * fbm(h, 5, 4, 8121))
    return mix(out, colour((0.22, 0.44, 0.36)) * (0.75 + 0.5 * fbm(h, 12, 3, 8122))[..., None], 0.75 * green)


def feather(h=128, w=64):
    """A tengu's great feather, whole, its shaft along v; clear where it is not."""
    y, x = grid(h, w)
    v, u = 1 - y, (x - 0.5) * 2
    wide = 0.86 * np.clip(np.sin(np.pi * np.clip(v * 0.90 + 0.07, 0, 1)), 0, 1) ** 0.55 * (v > 0.10)
    barb = 0.5 + 0.5 * np.sin((np.abs(u) * 5 - v * 34) * 2)
    tip = smooth(0.62, 0.86, v)
    out = mix(flat((0.09, 0.09, 0.14), h, w), flat((0.70, 0.16, 0.09), h, w), tip)
    out = out * (0.65 + 0.55 * barb + 0.4 * smooth(0.5, 0.0, np.abs(u)))[..., None]
    shaft = np.abs(u) < 0.075 * (1.15 - v)
    out = np.where(shaft[..., None], colour((0.86, 0.80, 0.66)), out)
    torn = 0.10 * (periodic_noise(h, 22, 8130)[:, :w] > 0.72)
    return np.dstack([np.clip(out, 0, 1), ((np.abs(u) < wide - torn) | (shaft & (v < 0.97))).astype(float)])


# --- the Outer Gallery -------------------------------------------------------------------------------


def gust(h=128, w=64):
    """Streaks of wind along v, tiling; they are added to what is behind them."""
    y, x = grid(h, w)
    out = np.zeros((h, w))
    rng = np.random.default_rng(8210)
    for _ in range(17):
        cx, cy, long, thick, much = rng.random(), rng.random(), rng.uniform(0.16, 0.42), rng.uniform(
            0.010, 0.030), rng.uniform(0.25, 0.9)
        bend = 0.03 * np.sin(2 * math.pi * (y - cy))
        dx = np.abs((x - cx - bend + 0.5) % 1 - 0.5)
        dy = np.abs((y - cy + 0.5) % 1 - 0.5)
        out += much * smooth(thick, 0.0, dx) * np.clip(1 - dy / long, 0, 1) ** 1.5
    return np.clip(out, 0, 1)[..., None] * colour((0.62, 0.74, 0.95))


# --- the Hall of Scrolls ------------------------------------------------------------------------------


def rolls(n=128, k=4):
    """A shelf's pigeonholes full of rolled scrolls, seen from their ends, tiling."""
    rng = np.random.default_rng(8310)
    s = n * k
    img = Image.new("RGB", (s, s), (20, 13, 9))
    d = ImageDraw.Draw(img)
    papers = ((222, 200, 156), (205, 180, 134), (232, 215, 178), (188, 160, 118))
    cords = ((150, 38, 30), (40, 70, 110), (170, 128, 44), (50, 92, 66))
    cell = s // 4
    for row in range(4):
        for col in range(4):
            for m in range(9):
                r = cell * rng.uniform(0.125, 0.165)
                x = (col + 0.20 + 0.30 * (m % 3) + rng.uniform(-0.02, 0.02)) * cell
                y = (row + 0.86 - 0.27 * (m // 3)) * cell - r * 0.3
                if m >= 6 and rng.random() < 0.45:
                    continue
                paper = papers[rng.integers(4)]
                d.ellipse([x - r, y - r, x + r, y + r], fill=tuple(int(c * 0.55) for c in paper))
                for f, shade in ((0.90, 1.0), (0.66, 0.62), (0.58, 0.95), (0.36, 0.55), (0.28, 0.9)):
                    d.ellipse([x - r * f, y - r * f, x + r * f, y + r * f], fill=tuple(int(c * shade) for c in paper))
                d.ellipse([x - r * 0.16, y - r * 0.16, x + r * 0.16, y + r * 0.16], fill=cords[rng.integers(4)])
    out = np.asarray(img.resize((n, n), Image.LANCZOS)).astype(float) / 255
    y, x = grid(n)
    bar = np.minimum(np.abs((x * 4 + 0.5) % 1 - 0.5), np.abs((y * 4 + 0.5) % 1 - 0.5)) < 0.055
    wood = colour((0.34, 0.20, 0.11)) * (0.7 + 0.5 * fbm(n, 10, 3, 8311))[..., None]
    return np.where(bar[..., None], wood, out)


def chart(n=128, k=4):
    """A chart of the sky, whole: islands' tracks and stars in gold on dark blue paper."""
    s = n * k
    rng = np.random.default_rng(8320)
    y, x = grid(n)

    def lines(d):
        c = s / 2
        for r in (0.44, 0.34, 0.23, 0.11):
            d.ellipse([c - r * s, c - r * s, c + r * s, c + r * s], outline=255, width=k)
        for i in range(12):
            a = 2 * math.pi * i / 12
            d.line([(c + 0.11 * s * math.cos(a), c + 0.11 * s * math.sin(a)),
                    (c + 0.44 * s * math.cos(a), c + 0.44 * s * math.sin(a))], fill=150, width=k // 2)
        for _ in range(9):          # figures of stars
            px, py = rng.uniform(0.14, 0.86) * s, rng.uniform(0.14, 0.86) * s
            for _ in range(rng.integers(3, 6)):
                qx, qy = px + rng.uniform(-0.09, 0.09) * s, py + rng.uniform(-0.09, 0.09) * s
                d.line([(px, py), (qx, qy)], fill=190, width=k // 2)
                r = rng.uniform(0.004, 0.011) * s
                d.ellipse([qx - r, qy - r, qx + r, qy + r], fill=255)
                px, py = qx, qy
        d.rectangle([0.02 * s, 0.02 * s, 0.98 * s, 0.98 * s], outline=255, width=2 * k)

    paper = colour((0.075, 0.12, 0.27)) * (0.8 + 0.4 * fbm(n, 5, 4, 8321))[..., None]
    out = mix(paper, flat((0.92, 0.76, 0.42), n), small(ink((s, s), lines, k * 0.3), n, n))
    return mix(out, flat((0.90, 0.92, 0.98), n), smooth(0.075, 0.065, np.hypot(x - 0.5, y - 0.5)))


def tablet(h=128, w=128, k=4):
    """The Bell Garden's rule cut in stone, whole: five bells, each as high as it sounds, the last
    between the high ones and the low ones and gilt."""
    stone = colour((0.40, 0.42, 0.45)) * (0.72 + 0.42 * hall.tall(fbm, h, w, 5, 5, 8330))[..., None]
    y, x = grid(h, w)
    size = (w * k, h * k)

    def bell(d, x_, y_, r):
        cx, cy, r = x_ * w * k, y_ * h * k, r * w * k
        d.pieslice([cx - r * 0.8, cy - r * 1.5, cx + r * 0.8, cy + r * 0.3], 180, 360, fill=255)
        d.polygon([(cx - r * 0.8, cy - r * 0.6), (cx + r * 0.8, cy - r * 0.6), (cx + r, cy + r), (cx - r, cy + r)],
                  fill=255)
        d.ellipse([cx - r * 0.25, cy - r * 1.95, cx + r * 0.25, cy - r * 1.4], fill=255)

    spots = ((0.17, 0.32, 0.050), (0.335, 0.70, 0.078), (0.50, 0.70, 0.078), (0.665, 0.32, 0.050))
    cut = small(ink(size, lambda d: [bell(d, *s) for s in spots], k * 0.4), h, w)
    last = small(ink(size, lambda d: bell(d, 0.83, 0.51, 0.064), k * 0.4), h, w)
    frame = smooth(0.010, 0.004, np.abs(np.minimum(np.minimum(x, 1 - x), np.minimum(y, 1 - y)) - 0.055))
    shade = np.roll(cut + last, (-1, -1), (0, 1)) - (cut + last)
    out = stone * (1 - 0.62 * np.clip(cut + frame, 0, 1) - 0.5 * np.clip(shade, 0, 1))[..., None]
    return np.clip(mix(out, flat((0.92, 0.68, 0.26), h, w), last), 0, 1)


# --- the Silver Shrine --------------------------------------------------------------------------------


def snow(n=128):
    """Snow that nobody has walked on, tiling."""
    soft = fbm(n, 3, 4, 8410)
    slope = np.roll(soft, 1, 0) - np.roll(soft, -1, 0) + np.roll(soft, 1, 1) - np.roll(soft, -1, 1)
    grain = np.random.default_rng(8411).random((n, n))
    out = colour((0.80, 0.86, 0.96)) * (0.90 + 0.10 * soft + 1.6 * slope)[..., None]
    return np.clip(out + 0.10 * (grain > 0.985)[..., None], 0, 1)


def flakes(n=128):
    """Falling snow, tiling; it is added to what is behind it."""
    y, x = grid(n)
    out = np.zeros((n, n))
    rng = np.random.default_rng(8420)
    for _ in range(70):
        cx, cy, r, much = rng.random(), rng.random(), rng.uniform(0.008, 0.022), rng.uniform(0.35, 1.0)
        out = np.maximum(out, much * smooth(r, r * 0.2, np.hypot((x - cx + 0.5) % 1 - 0.5, (y - cy + 0.5) % 1 - 0.5)))
    return out[..., None] * colour((0.86, 0.92, 1.0))


def heron(h=256, w=128, k=3):
    """The Snow Heron on a silver screen, whole: she stands on one leg under the moon, a wing half open."""
    leaf = hall.PICTURES["silverleaf"]()
    base = hall.tall(fbm, h, w, 4, 4, 8430)
    out = mix(flat((0.13, 0.19, 0.34), h, w), flat((0.44, 0.54, 0.74), h, w), 0.35 + 0.65 * base)
    y, x = grid(h, w)
    line = np.minimum((x * 4) % 1, (y * 8) % 1) < 0.03      # the squares of the leaf
    out = out * (1 - 0.16 * line)[..., None] + 0.04 * float(leaf.mean())
    r = np.hypot((x - 0.70) * w / h, y - 0.17)
    out = mix(out, flat((0.94, 0.96, 1.0), h, w), smooth(0.090, 0.080, r))
    size = (w * k, h * k)
    sx, sy = size

    def at(points):
        return [(px * sx, py * sy) for px, py in points]

    def body(d):
        d.polygon(at([(0.33, 0.45), (0.50, 0.42), (0.66, 0.50), (0.80, 0.62), (0.93, 0.74), (0.72, 0.68),
                      (0.52, 0.64), (0.37, 0.56)]), fill=255)
        d.line(at([(0.40, 0.48), (0.28, 0.42), (0.27, 0.35), (0.40, 0.31), (0.42, 0.26), (0.36, 0.225)]), fill=255,
               width=int(0.070 * sx), joint="curve")
        d.ellipse([0.285 * sx, 0.200 * sy, 0.445 * sx, 0.252 * sy], fill=255)
        for t in range(9):              # the wing, feather by feather
            a = math.radians(-64 + 11 * t)
            px, py = 0.52 * sx, 0.47 * sy
            qx, qy = px + (0.46 - 0.014 * t) * sx * math.cos(a), py + (0.46 - 0.014 * t) * sx * math.sin(a)
            nx, ny = -math.sin(a) * 0.040 * sx, math.cos(a) * 0.040 * sx
            d.polygon([(px, py), ((px + qx) / 2 + nx, (py + qy) / 2 + ny), (qx, qy),
                       ((px + qx) / 2 - nx, (py + qy) / 2 - ny)], fill=255)

    def dark(d):
        d.line(at([(0.31, 0.226), (0.10, 0.252)]), fill=255, width=int(0.024 * sx))         # her bill
        d.line(at([(0.50, 0.63), (0.49, 0.78), (0.505, 0.93)]), fill=255, width=int(0.020 * sx))
        d.line(at([(0.56, 0.64), (0.62, 0.72), (0.52, 0.745)]), fill=255, width=int(0.020 * sx))
        d.line(at([(0.40, 0.215), (0.56, 0.235), (0.66, 0.262)]), fill=255, width=int(0.018 * sx))   # her crest
        d.ellipse([0.345 * sx, 0.216 * sy, 0.375 * sx, 0.230 * sy], fill=255)

    white = small(ink(size, body, 1.2), h, w)
    out = mix(out, flat((0.05, 0.06, 0.10), h, w), 0.55 * np.roll(white, (3, 2), (0, 1)))
    barbs = 0.95 + 0.05 * np.sin((x * 1.6 + y * 5.0) * 60)
    out = mix(out, flat((0.96, 0.97, 1.0), h, w) * barbs[..., None], white)
    out = mix(out, flat((0.07, 0.07, 0.11), h, w), small(ink(size, dark, 0.8), h, w))
    ground = smooth(0.905, 0.930, y + 0.018 * np.sin(x * 7.0))
    return np.clip(mix(out, flat((0.86, 0.91, 1.0), h, w), ground), 0, 1)


PICTURES = {
    "bronze": bronze, "feather": feather, "gust": gust, "rolls": rolls, "chart": chart, "tablet": tablet,
    "snow": snow, "flakes": flakes, "heron": heron,
    **{name: court.PICTURES[name] for name in ("cloudsea", "wisps")},
    **one.PICTURES,
}


def write(out, names=None):
    os.makedirs(out, exist_ok=True)
    for name in names or PICTURES:
        dots = (np.clip(PICTURES[name](), 0, 1) * 255 + 0.5).astype(np.uint8)
        Image.fromarray(dots, "RGBA" if dots.shape[2] == 4 else "RGB").save(os.path.join(out, name + ".png"))


if __name__ == "__main__":
    write(sys.argv[1], sys.argv[2:])
