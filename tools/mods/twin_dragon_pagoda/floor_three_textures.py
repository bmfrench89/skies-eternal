# The pictures of the pagoda's third floor (rooms 362r to 362y), drawn from scratch with numpy and Pillow.
#   python floor_three_textures.py OUTDIR [NAME...]
# What the rooms share with the floors below is in floor_one_textures.py and floor_two_textures.py.
import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import floor_two_textures as two  # noqa: E402
import gate_hall_textures as hall  # noqa: E402
from dungeon_textures import colour, fbm, periodic_noise  # noqa: E402
from floor_one_textures import flat  # noqa: E402
from floor_two_textures import ink, small  # noqa: E402
from gate_hall_textures import grid, mix, smooth  # noqa: E402

# --- the storm ---------------------------------------------------------------------------------------


def stormclouds(n=128):
    """Heavy clouds, tiling: dark bellies and pale tops."""
    a = 0.55 * fbm(n, 2, 5, 9010, gain=0.5) + 0.45 * fbm(n, 4, 5, 9011, gain=0.5)
    a = (a - a.min()) / (a.max() - a.min())
    lit = np.clip(0.5 + 9.0 * (a - np.roll(a, 3, 0)), 0, 1)          # from above
    shade = 0.10 + 0.52 * smooth(0.20, 0.85, a) * (0.45 + 0.75 * lit) + 0.10 * fbm(n, 12, 3, 9012)
    return shade[..., None] * colour((0.86, 0.94, 1.12))


def rain(h=128, w=64):
    """Streaks of rain along v, tiling; they are added to what is behind them."""
    y, x = grid(h, w)
    out = np.zeros((h, w))
    rng = np.random.default_rng(9020)
    for _ in range(46):
        cx, cy, long, much = rng.random(), rng.random(), rng.uniform(0.05, 0.15), rng.uniform(0.25, 0.8)
        dx = np.abs((x - cx + 0.5) % 1 - 0.5) * w
        dy = np.abs((y - cy + 0.5) % 1 - 0.5)
        out += much * smooth(0.95, 0.25, dx) * np.clip(1 - dy / long, 0, 1)
    return np.clip(out, 0, 1)[..., None] * colour((0.62, 0.74, 0.92))


def ripples(n=128, k=3):
    """Rings that raindrops make in water, tiling; they are added."""
    s, rng = n * k, np.random.default_rng(9030)
    y, x = grid(s)
    out = np.zeros((s, s))
    for _ in range(15):
        cx, cy, r, much = rng.random(), rng.random(), rng.uniform(0.03, 0.115), rng.uniform(0.35, 0.95)
        d = np.hypot((x - cx + 0.5) % 1 - 0.5, (y - cy + 0.5) % 1 - 0.5)
        out += much * (smooth(0.008, 0.0, np.abs(d - r)) + 0.5 * smooth(0.007, 0.0, np.abs(d - 0.55 * r)))
        out += 0.8 * much * smooth(0.008, 0.0, d)
    return small(np.clip(out, 0, 1), n, n)[..., None] * colour((0.60, 0.74, 0.95))


def bolt(h=256, w=64, k=4):
    """A stroke of lightning from the top to the bottom, with two forks; it is added."""
    rng = np.random.default_rng(9042)

    def jag(a, b, rough, deep):
        if deep == 0:
            return [a, b]
        mid = ((a[0] + b[0]) / 2 + rng.uniform(-rough, rough), (a[1] + b[1]) / 2)
        return jag(a, mid, rough * 0.56, deep - 1)[:-1] + jag(mid, b, rough * 0.56, deep - 1)

    size = (w * k, h * k)
    main = jag((0.52, 0.0), (0.50, 1.0), 0.20, 6)
    forks = [jag(main[k], (main[k][0] + dx, main[k][1] + dy), 0.10, 4)
             for k, dx, dy in ((20, 0.30, 0.17), (37, -0.32, 0.20))]

    def draw(thick, forked):
        def on(d):
            for path, share in [(main, 1.0), *((f, 0.55) for f in forks if forked)]:
                d.line([(x * size[0], y * size[1]) for x, y in path], fill=int(255 * min(1.0, 0.4 + 0.6 * share)),
                       width=max(1, int(thick * k * share)), joint="curve")
        return on

    core = ink(size, draw(2.6, True), 1.2 * k / 4)
    near = ink(size, draw(7.0, True), 2.6 * k)
    wide = ink(size, draw(13.0, False), 7.0 * k)
    y, x = grid(h, w)
    rim = smooth(0.0, 0.14, x) * smooth(1.0, 0.86, x)
    core, near, wide = (small(a, h, w) * rim for a in (core, near, wide))
    out = core[..., None] * colour((1.0, 1.0, 1.0)) + near[..., None] * colour((0.50, 0.66, 1.0))
    return np.clip(out + 0.85 * wide[..., None] * colour((0.30, 0.42, 0.95)), 0, 1)


def pale(warm):
    """A lamp's lit paper as a pale flame lights it: what was red is dark blue."""
    def drawn():
        a = warm()
        light, red = a.mean(2) * 1.18, np.clip((a[..., 0] - a[..., 1] - 0.30) * 5, 0, 1)
        return mix(light[..., None] * colour((0.60, 0.82, 1.10)), colour((0.07, 0.14, 0.36)), red)
    return drawn


# --- stone and wood ------------------------------------------------------------------------------------


def slate(n=256):
    """Great slabs of dark stone, wet, a thread of gold in every joint."""
    y, x = grid(n)
    grain = fbm(n, 8, 5, 9110)
    row = np.floor(y * 4)
    u = (x * 2 + 0.5 * (row % 2)) % 1
    v = (y * 4) % 1
    each = np.random.default_rng(9111).uniform(0.82, 1.16, (4, 2))[row.astype(int), np.floor(
        (x * 2 + 0.5 * (row % 2)) % 2).astype(int)]
    near = np.minimum(np.minimum(u, 1 - u) * 2, np.minimum(v, 1 - v))
    stone = colour((0.165, 0.185, 0.235)) * (0.72 + 0.56 * grain)[..., None] * each[..., None]
    stone = stone * (1 - 0.55 * smooth(0.075, 0.03, near))[..., None]
    wet = smooth(0.52, 0.74, fbm(n, 3, 4, 9112))
    stone = stone + (0.050 * wet * (0.4 + 0.6 * smooth(0.45, 0.75, fbm(n, 12, 3, 9113))))[..., None] * colour(
        (0.7, 0.85, 1.2))
    gold = smooth(0.026, 0.014, near) * (0.45 + 0.75 * fbm(n, 16, 3, 9114))
    return mix(stone, colour((0.62, 0.46, 0.17)), np.clip(gold, 0, 1))


def pillar(h=256, w=128):
    """An old cedar pillar's bark-stripped wood, u once round it and v up it: checks, a bronze band with
    nails, and a strip of worn red."""
    y, x = grid(h, w)
    v = 1 - y
    fibre = fbm(h, 24, 3, 9120)[:, :w] * 0.4 + np.repeat(periodic_noise(w, 26, 9121)[:1, :], h, 0) * 0.6
    wood = colour((0.34, 0.235, 0.165)) * (0.50 + 0.85 * fibre)[..., None]
    check = smooth(0.012, 0.004, np.abs((x * 5 + 0.05 * np.sin(v * 9.0) + 0.02 * np.sin(v * 41.0)) % 1 - 0.5) / 5)
    wood = wood * (1 - 0.72 * check * smooth(0.40, 0.62, fbm(h, 4, 3, 9122)[:, :w]))[..., None]
    worn = smooth(0.42, 0.56, fbm(h, 9, 4, 9123)[:, :w])
    red = mix(wood, colour((0.36, 0.075, 0.050)) * (0.7 + 0.5 * fibre)[..., None], 0.85 * worn)
    out = np.where((np.abs(v - 0.44) < 0.115)[..., None], red, wood)
    for at in (0.30, 0.58):
        band = np.abs(v - at) < 0.028
        lit = 0.75 + 0.6 * smooth(0.028, 0.0, np.abs(v - at - 0.010))
        nail = smooth(0.30, 0.16, np.hypot((x * 8) % 1 - 0.5, (v - at) / 0.055))
        metal = colour((0.50, 0.37, 0.17)) * (lit * (0.75 + 0.5 * fibre) + 0.8 * nail)[..., None]
        out = np.where(band[..., None], metal, out * (1 - 0.5 * smooth(0.012, 0.0, at - 0.028 - v) *
                                                      (v < at - 0.028))[..., None])
    return out


def ashlar(n=128):
    """A dam's wall of cut blocks, dark with water, moss in its joints, tiling."""
    y, x = grid(n)
    row = np.floor(y * 4)
    u, v = (x * 2 + 0.5 * (row % 2)) % 1, (y * 4) % 1
    near = np.minimum(np.minimum(u, 1 - u) * 2, np.minimum(v, 1 - v))
    out = colour((0.30, 0.325, 0.345)) * (0.62 + 0.75 * fbm(n, 9, 4, 9130))[..., None]
    out = out * (0.42 + 0.58 * smooth(0.03, 0.13, near))[..., None]
    out = out * (1 + 0.32 * smooth(0.16, 0.05, v) * (v > 0.03))[..., None]
    moss_ = smooth(0.50, 0.72, fbm(n, 5, 4, 9131) + 0.22 * smooth(0.18, 0.02, near))
    return mix(out, colour((0.16, 0.235, 0.115)) * (0.7 + 0.7 * fbm(n, 18, 2, 9132))[..., None], 0.8 * moss_)


def peeling(n=128):
    """Gold leaf on a dark wall: squares of it, some lifted and some gone, tiling."""
    y, x = grid(n)
    cell = np.floor(y * 6).astype(int) * 6 + np.floor(x * 6).astype(int)
    rng = np.random.default_rng(9140)
    each = rng.uniform(0.72, 1.12, 36)[cell]
    gone = rng.uniform(0.0, 0.34, 36)[cell]
    u, v = (x * 6) % 1, (y * 6) % 1
    near = np.minimum(np.minimum(u, 1 - u), np.minimum(v, 1 - v))
    leaf_ = colour((0.86, 0.62, 0.22)) * (each * (0.72 + 0.46 * fbm(n, 7, 4, 9141)))[..., None]
    leaf_ = leaf_ * (1 - 0.30 * smooth(0.07, 0.0, near))[..., None]
    under = colour((0.17, 0.085, 0.055)) * (0.6 + 0.8 * fbm(n, 10, 4, 9142))[..., None]
    hole = fbm(n, 6, 5, 9143) + gone
    out = mix(leaf_, under, smooth(0.66, 0.70, hole))
    return out * (1 + 0.55 * smooth(0.022, 0.0, np.abs(hole - 0.645)))[..., None]


def crack(h=256, w=128, k=3):
    """A crack that runs up a wall and forks, with a little light in it; clear where it is not."""
    rng = np.random.default_rng(9150)
    size = (w * k, h * k)

    def path(x, y, dx, dy, steps, rough):
        out = [(x, y)]
        for _ in range(steps):
            x, y = x + dx + rng.uniform(-rough, rough), y + dy * rng.uniform(0.6, 1.4)
            out.append((x, y))
        return out

    main = path(0.50, 1.0, 0.002, -0.050, 19, 0.045)
    side = [path(*main[at], dx, dy, 7, 0.02)
            for at, dx, dy in ((4, 0.045, -0.030), (7, -0.052, -0.026), (11, 0.050, -0.030), (13, -0.040, -0.035))]

    def draw(thick):
        def on(d):
            for p, share in [(main, 1.0), *((s, 0.45) for s in side)]:
                for j, (a, b) in enumerate(zip(p, p[1:])):
                    wide = thick * share * (1 - 0.8 * j / len(p))
                    d.line([(a[0] * size[0], a[1] * size[1]), (b[0] * size[0], b[1] * size[1])], fill=255,
                           width=max(1, int(wide * k)))
        return on

    gap, lip = small(ink(size, draw(8.0)), h, w), small(ink(size, draw(13.0), 1.0 * k), h, w)
    glow = small(ink(size, draw(3.4), 0.8 * k), h, w)
    out = flat((0.035, 0.030, 0.035), h, w) + glow[..., None] * colour((0.20, 0.30, 0.55))
    out = mix(flat((0.30, 0.22, 0.12), h, w), out, np.clip(gap * 1.4, 0, 1))
    return np.dstack([np.clip(out, 0, 1), (np.maximum(gap, lip * 0.75) > 0.34).astype(float)])


# --- the shrines ----------------------------------------------------------------------------------------


def hoof(n=64, k=8):
    """A hoofprint burnt into the stone, still hot: two pointed toes that spread, two dewclaws behind them. It
    is added."""
    def stamp(shrink):
        im = Image.new("L", (n * k, n * k))
        draw = ImageDraw.Draw(im)
        for side in (-1, 1):
            toe = [(0.05, -0.30), (0.07, 0.10), (0.15, 0.46), (0.27, 0.74), (0.40, 0.46), (0.47, 0.12), (0.45, -0.16),
                   (0.33, -0.36), (0.17, -0.40)]
            claw = [(0.20 + 0.10 * math.sin(a), -0.66 + 0.13 * math.cos(a)) for a in (0.0, 1.0, 2.1, 3.1, 4.2, 5.2)]
            for shape in (toe, claw):
                cx, cy = (sum(p[q] for p in shape) / len(shape) for q in (0, 1))
                draw.polygon([((0.5 + side * (cx + (x - cx) * shrink) / 2) * n * k,
                               (0.5 - (cy + (y - cy) * shrink) / 2)
                               * n * k) for x, y in shape], fill=255)
        return np.asarray(im.filter(ImageFilter.GaussianBlur(0.55 * k)).resize((n, n), Image.LANCZOS)) / 255.0

    y, x = grid(n)
    halo = smooth(1.0, 0.0, np.hypot(x - 0.5, y - 0.5) * 2) ** 2
    hot = stamp(1.0) * (1.0 - 0.55 * stamp(0.6)) * (0.70 + 0.6 * fbm(n, 9, 3, 9210))       # the rim is hottest
    return np.clip(hot[..., None] * colour((1.0, 0.50, 0.14)) + 0.26 * halo[..., None] * colour((0.8, 0.22, 0.05)),
                   0, 1)


def kirin(h=256, w=256, k=3):
    """The thunder kirin on a gold screen, in ink: it rears toward the left, a storm about its feet."""
    s = (w * k, h * k)

    def spots(points):
        return [(x * s[0], y * s[1]) for x, y in points]

    def curve(points, count=16):
        """A smooth line through the points (Catmull-Rom)."""
        p = [points[0], *points, points[-1]]
        out = []
        for a, b, c, d in zip(p, p[1:], p[2:], p[3:]):
            for j in range(count):
                t = j / count
                out.append(tuple(0.5 * (2 * b[i] + (c[i] - a[i]) * t + (2 * a[i] - 5 * b[i] + 4 * c[i] - d[i]) * t * t
                                        + (3 * b[i] - a[i] - 3 * c[i] + d[i]) * t ** 3) for i in (0, 1)))
        return [*out, points[-1]]

    def limb(d, points, widths, fill=255):
        """A line through the points whose width goes with it, round at every place."""
        path = curve(points)
        for j, (x, y) in enumerate(path):
            t = j / (len(path) - 1) * (len(widths) - 1)
            i = min(int(t), len(widths) - 2)
            r = (widths[i] + (widths[i + 1] - widths[i]) * (t - i)) * s[0] / 2
            d.ellipse([x * s[0] - r, y * s[1] - r, x * s[0] + r, y * s[1] + r], fill=fill)

    def body(d):
        limb(d, [(0.70, 0.62), (0.60, 0.53), (0.47, 0.47), (0.38, 0.40)], [0.17, 0.155, 0.165, 0.13])     # barrel
        limb(d, [(0.39, 0.41), (0.33, 0.31), (0.31, 0.22)], [0.13, 0.095, 0.072])                         # neck
        limb(d, [(0.325, 0.205), (0.26, 0.215), (0.195, 0.255)], [0.088, 0.070, 0.045])                   # head
        limb(d, [(0.41, 0.44), (0.30, 0.47), (0.245, 0.40), (0.20, 0.44)], [0.085, 0.052, 0.034, 0.026])  # forelegs
        limb(d, [(0.43, 0.50), (0.33, 0.58), (0.25, 0.545), (0.225, 0.61)], [0.085, 0.050, 0.034, 0.026])
        limb(d, [(0.72, 0.62), (0.655, 0.735), (0.735, 0.79), (0.70, 0.885)], [0.145, 0.080, 0.044, 0.034])
        limb(d, [(0.75, 0.64), (0.785, 0.745), (0.865, 0.785), (0.855, 0.875)], [0.120, 0.074, 0.042, 0.034])
        for x, y in ((0.196, 0.452), (0.221, 0.622), (0.695, 0.897), (0.852, 0.888)):                     # hooves
            d.polygon(spots([(x - 0.022, y - 0.012), (x + 0.020, y - 0.012), (x + 0.026, y + 0.018),
                             (x - 0.030, y + 0.018)]), fill=255)
        limb(d, [(0.315, 0.180), (0.345, 0.115), (0.415, 0.070)], [0.026, 0.017, 0.003])                  # horns
        limb(d, [(0.300, 0.178), (0.310, 0.105), (0.355, 0.045)], [0.022, 0.014, 0.003])
        limb(d, [(0.372, 0.112), (0.395, 0.125), (0.430, 0.118)], [0.014, 0.010, 0.002])
        limb(d, [(0.205, 0.268), (0.190, 0.310), (0.215, 0.345)], [0.018, 0.012, 0.002])                  # beard
        rng = np.random.default_rng(9221)                                                                 # mane, tail
        for j in range(17):
            t = j / 16
            x, y = 0.345 + 0.15 * t, 0.175 + 0.235 * t
            a, long = -0.45 + 0.5 * t + rng.uniform(-0.12, 0.12), rng.uniform(0.09, 0.145)
            limb(d, [(x, y), (x + long * 0.5 * math.cos(a), y + long * 0.5 * math.sin(a) + 0.014),
                     (x + long * math.cos(a - 0.45), y + long * math.sin(a - 0.45))], [0.030, 0.018, 0.002])
        for j in range(11):
            a, long = -1.5 + 0.17 * j, 0.20 + 0.07 * math.sin(j * 1.9)
            limb(d, [(0.765, 0.585), (0.765 + 0.5 * long * math.cos(a) + 0.03, 0.585 + 0.5 * long * math.sin(a)),
                     (0.765 + long * math.cos(a - 0.5), 0.585 + long * math.sin(a - 0.5))], [0.034, 0.024, 0.002])

    def clouds(d):
        for cx, cy, r in ((0.12, 0.90, 0.075), (0.27, 0.945, 0.090), (0.45, 0.965, 0.075), (0.60, 0.955, 0.060),
                          (0.93, 0.94, 0.080), (0.80, 0.975, 0.055), (0.04, 0.97, 0.07), (0.90, 0.12, 0.060),
                          (0.80, 0.085, 0.045), (0.985, 0.155, 0.055)):
            for j in range(3):
                q = r * (1 - 0.30 * j)
                d.arc([(cx - q) * s[0], (cy - q) * s[1], (cx + q) * s[0], (cy + q) * s[1]], 150 - 40 * j,
                      400 - 60 * j,
                      fill=235, width=int(0.0075 * s[0]))

    def stroke(points):
        return lambda d: d.line(spots(points), fill=255, width=int(0.010 * s[0]), joint="curve")

    black, haze = small(ink(s, body), h, w), small(ink(s, clouds, 0.4 * k), h, w)
    flash = sum(small(ink(s, stroke(p), 0.3 * k), h, w) for p in (
        [(0.97, 0.18), (0.90, 0.27), (0.935, 0.29), (0.86, 0.40), (0.90, 0.415), (0.845, 0.52)],
        [(0.06, 0.06), (0.10, 0.16), (0.065, 0.18), (0.12, 0.31), (0.085, 0.33), (0.115, 0.43)]))
    y, x = grid(h, w)
    squares = np.minimum(np.abs((x * 6 + 0.5) % 1 - 0.5), np.abs((y * 6 + 0.5) % 1 - 0.5))
    gold = colour((0.80, 0.58, 0.21)) * (0.78 + 0.40 * fbm(h, 5, 4, 9222))[..., None]
    gold = gold * (1 - 0.13 * smooth(0.030, 0.0, squares))[..., None]
    out = mix(gold, colour((0.36, 0.22, 0.09)), 0.85 * np.clip(haze, 0, 1))
    out = mix(out, colour((0.97, 0.93, 0.74)), np.clip(flash, 0, 1))
    scales_ = 0.5 + 0.5 * np.cos(2 * math.pi * (x * 38 + 0.5 * (np.floor(y * 40) % 2))) * np.cos(2 * math.pi * y * 20)
    coat = flat((0.060, 0.050, 0.065), h, w) + (0.12 * scales_ * smooth(0.6, 1.0, black))[..., None] * colour(
        (0.9, 0.68, 0.30))
    out = mix(out, coat, np.clip(black, 0, 1))
    ex, ey = (x - 0.262) / 0.011, (y - 0.203) / 0.009                                                    # its eye
    return mix(out, colour((1.0, 0.86, 0.42)), smooth(1.2, 0.7, np.hypot(ex, ey)))


def orochi(h=64, w=256, k=4):
    """A long strip of silver on black: a serpent among waves, tiling along u."""
    s = (w * k, h * k)

    def snake(thick):
        def on(d):
            for turn in (-1, 0, 1):
                last = None
                for j in range(200):
                    t = j / 199
                    x = (t + turn) * s[0]
                    y = s[1] * (0.46 + 0.20 * math.sin(2 * math.pi * 3 * t))
                    if last:
                        d.line([last, (x, y)], fill=255, width=int(thick * k))
                    r = thick * k / 2
                    d.ellipse([x - r, y - r, x + r, y + r], fill=255)
                    last = (x, y)
        return on

    y, x = grid(h, w)
    thick = small(ink(s, snake(15.0)), h, w)
    core = small(ink(s, snake(10.0), 1.0 * k), h, w)
    scale = 0.5 + 0.5 * np.cos(2 * math.pi * (x * 64 + 0.5 * (np.floor(y * 16) % 2))) * np.cos(2 * math.pi * y * 8)
    wave = smooth(0.13, 0.05, np.abs(np.hypot((x * 16 + 0.5 * (np.floor(y * 6) % 2)) % 1 - 0.5,
                                              (y * 6) % 1 - 1.0) - 0.5))
    out = flat((0.045, 0.055, 0.080), h, w) + 0.16 * wave[..., None] * colour((0.6, 0.72, 0.95))
    silver = colour((0.60, 0.66, 0.76)) * (0.34 + 0.72 * core * (0.55 + 0.6 * scale))[..., None]
    out = mix(out, silver, np.clip(thick, 0, 1))
    edge = smooth(0.06, 0.03, np.minimum(y, 1 - y))
    return mix(out, colour((0.50, 0.55, 0.64)), 0.8 * edge)


def lotus(n=64, k=5):
    """A lotus leaf on the water, seen from above; clear where it is not."""
    y, x = grid(n)
    u, v = (x - 0.5) * 2, (0.5 - y) * 2
    r, a = np.hypot(u, v), np.arctan2(u, v)
    rim = 0.90 + 0.035 * np.sin(5 * a + 1.0) + 0.02 * np.sin(11 * a)
    notch = np.abs(a) > 0.17 + 0.05 * (1 - r)
    vein = smooth(0.10, 0.02, np.abs((a / (2 * math.pi) * 13) % 1 - 0.5) * r)
    out = colour((0.115, 0.27, 0.145)) * (0.70 + 0.45 * fbm(n, 5, 3, 9310) + 0.28 * vein)[..., None]
    out = mix(out, colour((0.42, 0.50, 0.26)), 0.65 * smooth(0.80, 0.90, r / rim))
    return np.dstack([np.clip(out, 0, 1), ((r < rim) & notch).astype(float)])


def echo(h=64, w=64):
    """A wave that runs along v, tiling; it is added."""
    y, x = grid(h, w)
    wave = 0.5 + 0.5 * np.cos(2 * math.pi * y)
    out = wave ** 5 * (0.72 + 0.28 * np.cos(2 * math.pi * (x * 4))) + 0.25 * (0.5 + 0.5 * np.cos(
        4 * math.pi * y + 1.4)) ** 6
    return np.clip(out, 0, 1)[..., None] * colour((0.42, 0.66, 1.0))


def crystal(n=64):
    """The inside of a pale blue crystal."""
    y, x = grid(n)
    a = np.abs(((x * 3 + y * 2) % 1) - 0.5) * 2
    b = np.abs(((x * 2 - y * 3) % 1) - 0.5) * 2
    light = 0.45 + 0.35 * a * b + 0.35 * fbm(n, 6, 3, 9410) + 0.5 * smooth(0.10, 0.0, a) + 0.3 * smooth(0.08, 0.0, b)
    return np.clip(light[..., None] * colour((0.46, 0.70, 1.0)), 0, 1)


PICTURES = {
    **two.PICTURES, "stormclouds": stormclouds, "rain": rain, "ripples": ripples, "bolt": bolt, "slate": slate,
    "pillar": pillar, "ashlar": ashlar, "peeling": peeling, "crack": crack, "hoof": hoof, "kirin": kirin,
    "orochi": orochi, "lotus": lotus, "echo": echo, "crystal": crystal,
    "palelantern": pale(hall.lantern), "palepaper": pale(hall.paper),
}


def write(out, names=None):
    os.makedirs(out, exist_ok=True)
    for name in names or PICTURES:
        dots = (np.clip(PICTURES[name](), 0, 1) * 255 + 0.5).astype(np.uint8)
        Image.fromarray(dots, "RGBA" if dots.shape[2] == 4 else "RGB").save(os.path.join(out, name + ".png"))


if __name__ == "__main__":
    write(sys.argv[1], sys.argv[2:])
