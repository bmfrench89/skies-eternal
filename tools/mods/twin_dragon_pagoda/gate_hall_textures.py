# The Great Gate Hall's pictures (room 362b), drawn from scratch with numpy and Pillow.
#   python gate_hall_textures.py OUTDIR
# The hall is a room of its own (models.py room), so its pictures need no disc texture's name
# or size. Those that tile do so both ways unless their line says otherwise. The noise, the
# masonry and the water are the dungeon's (dungeon_textures.py).
import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from dungeon_textures import colour, courses, fbm, periodic_noise, scroll, water, wood  # noqa: E402

GOLD, GOLD_DARK = (232, 184, 84), (92, 58, 20)
SILVER, SILVER_DARK = (206, 214, 228), (66, 72, 92)


def grid(n, m=None):
    y, x = np.mgrid[0:n, 0:m or n]
    return y / n, x / (m or n)


def smooth(edge0, edge1, x):
    t = np.clip((x - edge0) / (edge1 - edge0), 0, 1)
    return t * t * (3 - 2 * t)


def mix(a, b, t):
    return a * (1 - t[..., None]) + b * t[..., None]


def tall(f, h, w, *args):
    """A square picture's top left part, for a picture that is taller than it is wide."""
    return f(max(h, w), *args)[:h, :w]


def picture(img):
    return np.asarray(img.convert("RGB")).astype(float) / 255


def relief(mask, depth=3.0, blur=2.0):
    """How a raised shape catches light from the upper left: 1 on the flat."""
    soft = mask.filter(ImageFilter.GaussianBlur(blur))
    h = np.asarray(soft).astype(float) / 255 * depth
    gy, gx = np.gradient(h)
    return np.clip(1 - (gx + gy) * 1.4, 0.35, 1.9)


# --- floors and walls ------------------------------------------------------------------------------


def flags(n=256):
    """Great flagstones, worn pale down their middles, dirt and a little moss in the joints."""
    sid, g, bev = courses(n, [0.5, 0.5], [2, 2], 1.5, 1201)
    tint = np.random.default_rng(1202).random(sid.max() + 1)[sid]
    nz, fine = fbm(n, 4, 5, 1210), fbm(n, 40, 2, 1220)
    base = colour((0.60, 0.565, 0.51)) * ((0.8 + 0.26 * nz) * (0.88 + 0.18 * tint) * (0.93 + 0.12 * fine))[..., None]
    base = base * (1 + 0.12 * bev[..., None])
    crack = np.clip(1 - np.abs(fbm(n, 5, 4, 1230) - 0.5) * 80, 0, 1) * (fbm(n, 3, 2, 1240) > 0.6)
    base = base * (1 - 0.4 * crack[..., None])
    moss = np.clip((fbm(n, 8, 4, 1250) - 0.56) * 4, 0, 1) * np.clip(g * 1.4 + 0.1, 0, 1)
    base = mix(base, colour((0.25, 0.32, 0.17)), 0.5 * moss)
    return mix(base, colour((0.16, 0.145, 0.125)), g)


def aisle(n=256):
    """The middle aisle's dark polished squares, four a tile, with a thin inlaid line of brass."""
    y, x = grid(n)
    cell = np.stack([(x * 2) % 1, (y * 2) % 1])
    d = np.minimum(np.minimum(cell[0], 1 - cell[0]), np.minimum(cell[1], 1 - cell[1]))
    which = (np.floor(x * 2) + np.floor(y * 2)) % 2
    vein = np.clip(1 - np.abs(fbm(n, 5, 5, 1310) - 0.5) * 22, 0, 1)
    nz = fbm(n, 6, 5, 1320)
    base = colour((0.27, 0.285, 0.31)) * (0.8 + 0.35 * nz)[..., None]
    base = mix(base, colour((0.30, 0.255, 0.235)) * (0.85 + 0.3 * nz)[..., None], which * 0.75)
    base = base + 0.10 * vein[..., None]
    brass = (np.abs(d - 0.075) < 0.012) * (0.6 + 0.4 * fbm(n, 24, 2, 1330))
    base = mix(base, colour((0.66, 0.51, 0.24)), brass * 0.8)
    joint = np.clip(1 - d * n / 2 / 1.5, 0, 1)
    return mix(base, colour((0.09, 0.085, 0.08)), joint)


def curb(n=128):
    """Long dressed stones, one a tile along u, for the aisle's edges, steps and plinths."""
    y, x = grid(n)
    nz, chisel = fbm(n, 5, 4, 1410), fbm(n, 40, 2, 1420)
    base = colour((0.57, 0.535, 0.48)) * ((0.82 + 0.24 * nz) * (0.9 + 0.18 * chisel))[..., None]
    d = np.minimum(np.minimum(x, 1 - x) * n, np.minimum(y, 1 - y) * n)
    base = base * (1 - 0.45 * np.clip(1 - np.minimum(x, 1 - x) * n / 2, 0, 1))[..., None]
    return base * (0.86 + 0.14 * smooth(0, 7, d))[..., None]


def plaster(n=256):
    """Old lime plaster, warm white, clouded, a few fine cracks and rubbed patches."""
    nz, big, fine = fbm(n, 5, 5, 1510), fbm(n, 2, 3, 1520), fbm(n, 64, 2, 1530)
    base = colour((0.80, 0.745, 0.655)) * ((0.86 + 0.16 * nz) * (0.94 + 0.09 * fine))[..., None]
    base = mix(base, colour((0.62, 0.52, 0.40)), np.clip((big - 0.5) * 2.2, 0, 1) * 0.5)
    crack = np.clip(1 - np.abs(fbm(n, 4, 5, 1540) - 0.5) * 95, 0, 1) * (fbm(n, 3, 2, 1550) > 0.58)
    bare = 0.45 * smooth(0.70, 0.76, fbm(n, 7, 4, 1560))
    base = mix(base, colour((0.55, 0.46, 0.35)) * (0.8 + 0.4 * fine)[..., None], bare)
    return base * (1 - 0.3 * crack)[..., None]


def timber(n=256):
    """The frame's dark cedar, the grain along v."""
    return np.clip(wood(n) * colour((1.12, 1.06, 1.0)), 0, 1)


def boards(n=256):
    """Four wide boards a tile along v, for the wing's floor and the dais."""
    y, x = grid(n)
    out = np.zeros((n, n, 3))
    base = wood(n)
    for k in range(4):
        shifted = np.roll(base, (k * 67, k * 41), (0, 1))
        here = (x * 4).astype(int) == k
        out[here] = shifted[here] * (0.92 + 0.07 * ((k * 3) % 4))
    d = np.minimum((x * 4) % 1, 1 - (x * 4) % 1) * n / 4
    butt = np.zeros((n, n))
    for k, at in enumerate((0.13, 0.62, 0.38, 0.87)):
        butt = np.maximum(butt, ((x * 4).astype(int) == k) * np.clip(1 - np.abs(y - at) * n / 1.4, 0, 1))
    worn = 1.35 + 0.35 * fbm(n, 4, 3, 1610)
    out = out * worn[..., None] * colour((1.1, 1.0, 0.9))
    return out * (1 - 0.7 * np.maximum(np.clip(1 - d / 1.6, 0, 1), butt))[..., None]


def moonboards(n=256):
    """The same boards where the moon falls on them."""
    grey = boards(n).mean(2)
    return colour((0.72, 0.83, 1.0)) * (0.10 + 1.7 * grey)[..., None]


def beam(h=64, w=64):
    """Moonlight in the air under a window: brightest at the top, gone at the bottom, its edges
    soft, with the shadows of the window's bars. It is added to what is behind it."""
    y, x = np.mgrid[0:h, 0:w]
    y, x = (y + 0.5) / h, (x + 0.5) / w
    edge = np.sin(math.pi * x) ** 0.8
    bars = 1 - 0.45 * np.maximum(np.exp(-((x - 0.36) / 0.035) ** 2), np.exp(-((x - 0.67) / 0.035) ** 2))
    return colour((0.45, 0.60, 1.0)) * (0.10 * edge * bars * np.sin(math.pi * np.minimum(0.12 + y, 1)) ** 1.2)[..., None]


def lacquer(n=128):
    """Red lacquer over cedar, rubbed down to the wood in thin upright streaks."""
    nz = fbm(n, 4, 4, 1710)
    streak = periodic_noise(n, 32, 1720)[:1, :] * np.ones((n, 1))
    base = colour((0.62, 0.135, 0.085)) * (0.82 + 0.26 * nz + 0.08 * streak)[..., None]
    rubbed = np.clip((0.55 * streak + 0.45 * fbm(n, 6, 4, 1730) - 0.62) * 6, 0, 1)
    return mix(base, colour((0.30, 0.13, 0.08)), rubbed * 0.7)


# --- wood and paper work ---------------------------------------------------------------------------


def window(n=128):
    """A lattice window with the moon behind its paper: one whole window, clamped."""
    y, x = grid(n)
    glow = np.exp(-((x - 0.62) ** 2 * 5 + (y - 0.35) ** 2 * 4))
    paper = colour((0.42, 0.56, 0.86)) * (0.55 + 0.55 * glow)[..., None] * (0.9 + 0.12 * fbm(n, 12, 3, 1810))[..., None]
    paper = np.clip(paper + colour((0.16, 0.17, 0.14)) * (glow ** 3)[..., None], 0, 1)
    bars = np.zeros((n, n), bool)
    for k in range(1, 7):
        bars |= np.abs(x - k / 7) < 0.014
    for at in (0.09, 0.18, 0.5, 0.82, 0.91):
        bars |= np.abs(y - at) < 0.014
    edge = np.minimum(np.minimum(x, 1 - x), np.minimum(y, 1 - y))
    frame = edge < 0.05
    grain = wood(n) * 0.85
    out = np.where((bars | frame)[..., None], grain, paper)
    shade = np.roll(bars, (1, 1), (0, 1)) & ~bars & ~frame
    return np.where(shade[..., None], out * 0.6, out)


def coffer(n=256):
    """One coffer of the ceiling: a deep timber frame round a faded painted roundel."""
    y, x = grid(n)
    d = np.minimum(np.minimum(x, 1 - x), np.minimum(y, 1 - y))
    base = wood(n)
    out = np.where((np.minimum(x, 1 - x) < np.minimum(y, 1 - y))[..., None], base, np.transpose(base, (1, 0, 2)))
    panel = colour((0.12, 0.20, 0.19)) * (0.7 + 0.6 * fbm(n, 6, 4, 1910))[..., None]
    r = np.hypot(x - 0.5, y - 0.5)
    a = np.arctan2(y - 0.5, x - 0.5)
    petals = 0.17 + 0.03 * np.cos(8 * a)
    gilt = colour((0.62, 0.46, 0.20)) * (0.6 + 0.6 * fbm(n, 12, 3, 1920))[..., None]
    worn = smooth(0.35, 0.6, fbm(n, 7, 4, 1930))
    flower = (np.abs(r - petals) < 0.012) | (r < 0.045) | (np.abs(r - 0.27) < 0.008)
    flower |= (r > 0.05) & (r < petals) & (np.abs(np.cos(4 * a)) > 0.97)
    panel = mix(panel, gilt, flower * worn)
    out = np.where((d < 0.12)[..., None], out, panel)
    line = np.clip(1 - np.abs(d - 0.12) * n / 2.2, 0, 1)
    shade = smooth(0.20, 0.12, d) * (d >= 0.12)
    return out * (1 - 0.6 * line)[..., None] * (1 - 0.45 * shade)[..., None]


def lantern(h=64, w=128):
    """A paper lantern's skin, u once round it: ribs, two painted marks, brighter in the middle."""
    y, x = grid(h, w)
    glow = 0.72 + 0.28 * np.sin(np.pi * y) ** 0.7
    out = colour((1.0, 0.83, 0.55)) * glow[..., None]
    rib = np.abs(((y * 9) % 1) - 0.5) > 0.42
    out = np.where(rib[..., None], out * colour((0.86, 0.74, 0.6)), out)
    for cx in (0.25, 0.75):
        r = np.hypot((x - cx) * w / h, y - 0.5)
        a = np.arctan2(y - 0.5, (x - cx) * w / h)
        mark = (np.abs(r - 0.27) < 0.035) | ((r < 0.2) & (np.sin(a * 2 + r * 18) > 0.2))
        out = np.where(mark[..., None], colour((0.66, 0.16, 0.09)), out)
    band = (y < 0.07) | (y > 0.93)
    return np.where(band[..., None], colour((0.13, 0.09, 0.07)), out)


def paper(n=64):
    """Plain lit paper, for the stone lanterns' windows and the lift's panes."""
    y, x = grid(n)
    bars = (np.abs(x - 0.5) < 0.035) | (np.abs(y - 0.5) < 0.035)
    edge = np.minimum(np.minimum(x, 1 - x), np.minimum(y, 1 - y)) < 0.07
    glow = 0.78 + 0.22 * np.exp(-((x - 0.5) ** 2 + (y - 0.55) ** 2) * 6)
    out = colour((1.0, 0.80, 0.50)) * glow[..., None] * (0.94 + 0.08 * fbm(n, 8, 3, 2010))[..., None]
    return np.where((bars | edge)[..., None], colour((0.17, 0.11, 0.07)), out)


def rope(n=64):
    """Twisted straw rope, tiling along u."""
    y, x = grid(n)
    twist = 0.5 + 0.5 * np.cos((x * 3 + y * 1.0) * 2 * np.pi)
    strands = 0.85 + 0.15 * np.sin((x * 3 + y) * 2 * np.pi * 6)
    base = colour((0.72, 0.60, 0.36)) * ((0.45 + 0.55 * twist) * strands)[..., None]
    return base * (0.55 + 0.45 * np.sin(np.pi * y))[..., None]


def gilt(n=64):
    """Hammered gilt bronze, for collars, caps, studs and rings."""
    nz = fbm(n, 8, 3, 2110)
    dents = fbm(n, 12, 2, 2120)
    lit = (np.roll(dents, 1, 0) - np.roll(dents, -1, 0)) + (np.roll(dents, 1, 1) - np.roll(dents, -1, 1))
    base = colour((0.80, 0.60, 0.27)) * (0.76 + 0.32 * nz)[..., None] * np.clip(1 + lit * 0.55, 0.78, 1.25)[..., None]
    return mix(base, colour((0.30, 0.25, 0.14)), np.clip((fbm(n, 5, 4, 2130) - 0.62) * 4, 0, 1) * 0.45)


def iron(n=64):
    """Black iron with a brush of rust."""
    nz = fbm(n, 8, 4, 2210)
    base = colour((0.23, 0.225, 0.23)) * (0.75 + 0.5 * nz)[..., None]
    return mix(base, colour((0.33, 0.19, 0.11)), np.clip((fbm(n, 5, 4, 2220) - 0.58) * 5, 0, 1) * 0.6)


# --- dragons ---------------------------------------------------------------------------------------


def dragon(size, path, thick, bright, dark, belly):
    """A dragon along `path` (tail to head, in parts of the picture's height) on nothing:
    (colours, mask), size = (width, height)."""
    w, h = size
    img = Image.new("RGB", size, dark)
    mask = Image.new("L", size, 0)
    d, m = ImageDraw.Draw(img), ImageDraw.Draw(mask)
    pts = [(x * h, y * h) for x, y in path]
    n = len(pts)

    def way(i):
        a, b = pts[max(i - 2, 0)], pts[min(i + 2, n - 1)]
        length = math.hypot(b[0] - a[0], b[1] - a[1]) or 1.0
        return (b[0] - a[0]) / length, (b[1] - a[1]) / length

    def wide(i):
        t = i / (n - 1)
        return thick * h * min(1.0, 0.16 + 1.25 * t ** 0.75) * (1.0 if t < 0.9 else 1.0 - 2.2 * (t - 0.9))

    def shape(points, fill):
        d.polygon(points, fill=fill)
        m.polygon(points, fill=255)

    def stroke(points, fill, width):
        d.line(points, fill=fill, width=max(1, int(width)), joint="curve")
        m.line(points, fill=255, width=max(1, int(width)), joint="curve")

    # the fins down its back, then legs, then the body over their roots
    for i in range(6, n - 6, 5):
        (fx, fy), r = way(i), wide(i)
        side = 1
        ox, oy = -fy * side, fx * side
        x, y = pts[i]
        shape([(x + ox * r * 0.6 + fx * r * 0.7, y + oy * r * 0.6 + fy * r * 0.7),
               (x + ox * r * 1.95 - fx * r * 0.9, y + oy * r * 1.95 - fy * r * 0.9),
               (x + ox * r * 0.6 - fx * r * 0.7, y + oy * r * 0.6 - fy * r * 0.7)], dark)
    for at, side in ((0.34, -1), (0.40, 1), (0.74, -1), (0.80, 1)):
        i = int(at * (n - 1))
        (fx, fy), r = way(i), wide(i)
        ox, oy = -fy * side, fx * side
        x, y = pts[i]
        knee = (x + ox * r * 2.3 - fx * r * 0.7, y + oy * r * 2.3 - fy * r * 0.7)
        foot = (knee[0] + fx * r * 1.7 + ox * r * 0.5, knee[1] + fy * r * 1.7 + oy * r * 0.5)
        stroke([(x, y), knee, foot], dark, r * 1.05)
        stroke([(x, y), knee, foot], bright, r * 0.62)
        for spread in (-0.75, -0.2, 0.35, 0.95):
            c, s = math.cos(spread), math.sin(spread)
            stroke([foot, (foot[0] + (fx * c - fy * s) * r * 1.15, foot[1] + (fy * c + fx * s) * r * 1.15)], bright, r * 0.24)
    for i in range(n):
        r = wide(i) + 0.006 * h
        x, y = pts[i]
        d.ellipse([x - r, y - r, x + r, y + r], fill=dark)
        m.ellipse([x - r, y - r, x + r, y + r], fill=255)
    for i in range(n):
        r = wide(i)
        x, y = pts[i]
        d.ellipse([x - r, y - r, x + r, y + r], fill=bright)
    step = max(2, n // 64)
    for i in range(2, n - 2, step):      # scales: small arcs across the body, and the belly's plates
        (fx, fy), r = way(i), wide(i)
        x, y = pts[i]
        turn = math.degrees(math.atan2(fy, fx))
        for off in (-0.45, 0.05, 0.5):
            cx, cy = x - fy * r * off, y + fx * r * off
            d.arc([cx - r * 0.42, cy - r * 0.42, cx + r * 0.42, cy + r * 0.42], turn - 80, turn + 80, fill=dark,
                  width=max(1, int(r * 0.14)))
        ax, ay = x + fy * r * 0.62, y - fx * r * 0.62
        d.line([ax + fy * r * 0.3, ay - fx * r * 0.3, ax - fy * r * 0.12, ay + fx * r * 0.12], fill=belly, width=max(1, int(r * 0.3)))

    # the head, looking along the path's end
    (fx, fy), (hx, hy) = way(n - 1), pts[-1]
    k = thick * h * 1.5
    sx, sy = -fy, fx

    def at(f, s):
        return hx + (fx * f + sx * s) * k, hy + (fy * f + sy * s) * k

    for s in (-1, 1):       # mane and antlers
        for j in range(4):
            shape([at(-0.2, s * (0.25 + 0.12 * j)), at(-1.5 - 0.15 * j, s * (0.5 + 0.38 * j)), at(0.1, s * (0.5 + 0.1 * j))], dark)
        stroke([at(-0.2, s * 0.35), at(-1.2, s * 0.85), at(-2.0, s * 0.8)], belly, k * 0.2)
        stroke([at(-1.1, s * 0.82), at(-1.5, s * 1.35)], belly, k * 0.16)
    shape([at(-0.7, -0.75), at(0.2, -0.72), at(1.0, -0.5), at(1.75, -0.42), at(1.8, -0.1), at(0.8, -0.02),
           at(1.6, 0.22), at(1.45, 0.5), at(0.2, 0.72), at(-0.7, 0.75)], dark)
    shape([at(-0.58, -0.6), at(0.2, -0.58), at(1.0, -0.38), at(1.65, -0.3), at(1.68, -0.15), at(0.72, -0.08),
           at(1.46, 0.26), at(1.35, 0.4), at(0.2, 0.58), at(-0.58, 0.6)], bright)
    d.polygon([at(0.8, -0.05), at(1.72, -0.12), at(1.5, 0.24)], fill=(150, 34, 22))
    ex, ey = at(0.45, -0.3)
    d.ellipse([ex - k * 0.17, ey - k * 0.17, ex + k * 0.17, ey + k * 0.17], fill=(250, 244, 220))
    d.ellipse([ex - k * 0.08, ey - k * 0.08, ex + k * 0.08, ey + k * 0.08], fill=(20, 14, 10))
    for s, f in ((-1, 1.6), (1, 1.4)):
        stroke([at(f, s * 0.42), at(1.5, s * 1.0), at(0.9, s * 1.35), at(0.5, s * 1.15)], belly, k * 0.09)
    return img, mask


def clouds(d, size, colour_, count, seed, width):
    """Curling clouds: a few arcs one inside another over a flat foot."""
    w, h = size
    rng = np.random.default_rng(seed)
    for k in range(count):
        cx, cy, r = rng.uniform(0.05, 0.95) * w, (k + rng.uniform(0.2, 0.8)) / count * h, rng.uniform(0.05, 0.09) * h
        for j in range(3):
            q = r * (1 - 0.3 * j)
            d.arc([cx - q, cy - q, cx + q, cy + q], 150, 450, fill=colour_, width=width)
        d.arc([cx + r * 0.7, cy - r * 0.45, cx + r * 1.9, cy + r * 0.75], 190, 400, fill=colour_, width=width)
        d.line([cx - r * 1.5, cy + r, cx + r * 2.3, cy + r], fill=colour_, width=width)


def seal(gold, h=256, w=128, k=4):
    """One leaf of the Twin Seal Door, whole: black lacquer framed in iron, its dragon climbing
    to a round hollow that waits for a scale."""
    bright, dark = (GOLD, GOLD_DARK) if gold else (SILVER, SILVER_DARK)
    size = w * k, h * k
    path = []
    for t in np.linspace(0, 1, 150):
        sway = 0.115 * math.sin(t * 2.75 * math.pi + (0.3 if gold else math.pi + 0.3)) * (1.0 - 0.35 * t)
        path.append((0.25 + sway, 0.90 - 0.50 * t))
    art, mask = dragon(size, path, 0.028, bright, dark, tuple(min(255, c + 22) for c in bright))
    ground = Image.new("RGB", size, (52, 26, 24) if gold else (30, 32, 44))
    d = ImageDraw.Draw(ground)
    clouds(d, size, (98, 58, 34) if gold else (66, 72, 92), 7, 77 if gold else 78, 5)
    cx, cy, r = 0.5 * size[0], 0.215 * size[1], 0.36 * size[0]
    mark = Image.new("L", size, 0)
    ring = ImageDraw.Draw(mark)
    ring.ellipse([cx - r, cy - r, cx + r, cy + r], fill=255)
    ring.ellipse([cx - r * 0.74, cy - r * 0.74, cx + r * 0.74, cy + r * 0.74], fill=0)
    ground.paste(Image.new("RGB", size, bright), (0, 0), mark)
    d.ellipse([cx - r * 0.74, cy - r * 0.74, cx + r * 0.74, cy + r * 0.74], fill=(14, 11, 12))
    for a in range(12):         # studs round the ring, and the hollow's scale shape
        t = a * math.pi / 6
        x, y = cx + r * 0.87 * math.cos(t), cy + r * 0.87 * math.sin(t)
        d.ellipse([x - r * 0.05, y - r * 0.05, x + r * 0.05, y + r * 0.05], fill=dark)
    d.polygon([(cx, cy - r * 0.55), (cx + r * 0.46, cy - r * 0.12), (cx + r * 0.3, cy + r * 0.38), (cx, cy + r * 0.6),
               (cx - r * 0.3, cy + r * 0.38), (cx - r * 0.46, cy - r * 0.12)], outline=dark, fill=(30, 24, 24), width=int(r * 0.07))
    ground.paste(art, (0, 0), mask)
    both = Image.composite(Image.new("L", size, 255), mask, mark)
    lit = relief(both, 26.0, 7.0)
    out = picture(ground) * lit[..., None]
    small = Image.fromarray((np.clip(out, 0, 1) * 255).astype(np.uint8)).resize((w, h), Image.LANCZOS)
    out = picture(small) * (0.86 + 0.24 * tall(fbm, h, w, 6, 4, 2310))[..., None]
    y, x = grid(h, w)
    edge = np.minimum(np.minimum(x, 1 - x) * w, np.minimum(y, 1 - y) * h)
    frame = edge < 8
    out = np.where(frame[..., None], colour((0.24, 0.23, 0.235)) * (0.75 + 0.5 * tall(fbm, h, w, 8, 4, 2320))[..., None], out)
    for px in (4, w - 5):       # rivets down the frame
        for py in range(10, h, 26):
            r2 = np.hypot(x * w - px, y * h - py)
            out = np.where((r2 < 2.6)[..., None], colour((0.52, 0.50, 0.47)), out)
    return out * (1 - 0.5 * np.clip(1 - np.abs(edge - 8) / 1.5, 0, 1))[..., None]


def leaf(gold, n=256, k=3):
    """A sliding door's panel, whole, in squares of gold or silver leaf: a cloud bank, and a
    dragon half hidden in it."""
    bright, dark = (GOLD, GOLD_DARK) if gold else (SILVER, SILVER_DARK)
    size = n * k, n * k
    sheet = colour((0.83, 0.645, 0.31) if gold else (0.68, 0.72, 0.80))
    y, x = grid(n)
    cells = 6
    ids = (np.floor(y * cells) * cells + np.floor(x * cells)).astype(int)
    tint = np.random.default_rng(2401 + gold).uniform(0.84, 1.05, cells * cells)[ids]
    d = np.minimum((x * cells) % 1, 1 - (x * cells) % 1), np.minimum((y * cells) % 1, 1 - (y * cells) % 1)
    lap = np.clip(1 - np.minimum(*d) * n / cells / 1.2, 0, 1)
    out = sheet * (tint * (0.86 + 0.24 * fbm(n, 5, 5, 2410)))[..., None]
    out = out * (1 - 0.22 * lap)[..., None]
    path = []
    for t in np.linspace(0, 1, 160):
        path.append((0.08 + 0.80 * t, 0.52 + 0.17 * math.sin(t * 2.6 * math.pi + 0.6) * (1 - 0.3 * t)))
    ink = tuple(int(c * 0.62) for c in bright)
    art, mask = dragon(size, path, 0.032, ink, dark, bright)
    mask_s = np.asarray(mask.resize((n, n), Image.LANCZOS)).astype(float) / 255
    art_s = picture(art.resize((n, n), Image.LANCZOS))
    bank = smooth(0.42, 0.60, fbm(n, 3, 4, 2430) + 0.35 * (y - 0.55))
    out = mix(out, art_s, mask_s * (1 - 0.85 * bank))
    veil = colour((0.93, 0.80, 0.52) if gold else (0.87, 0.90, 0.96))
    out = mix(out, veil * (0.9 + 0.12 * fbm(n, 10, 3, 2440))[..., None], bank * 0.55)
    edge = np.minimum(np.minimum(x, 1 - x), np.minimum(y, 1 - y)) * n
    return np.where((edge < 9)[..., None], wood(n) * 0.75, out * (1 - 0.35 * np.clip(1 - np.abs(edge - 9) / 2.5, 0, 1))[..., None])


def gate(n=256):
    """A leaf of the great gate, whole: cedar planks under iron straps with round studs."""
    y, x = grid(n)
    out = boards(n) * 0.72
    metal = colour((0.24, 0.23, 0.235)) * (0.7 + 0.55 * fbm(n, 8, 4, 2510))[..., None]
    straps = np.zeros((n, n), bool)
    for at in (0.12, 0.38, 0.64, 0.90):
        straps |= np.abs(y - at) < 0.036
    edge = np.minimum(np.minimum(x, 1 - x), np.minimum(y, 1 - y)) < 0.035
    straps |= edge
    shade = np.roll(straps, 3, 0) & ~straps
    out = np.where(shade[..., None], out * 0.55, out)
    out = np.where(straps[..., None], metal, out)
    for at in (0.12, 0.38, 0.64, 0.90):
        for cx in np.linspace(0.09, 0.91, 7):
            r = np.hypot(x - cx, y - at)
            lit = np.clip(1.25 - ((x - cx) + (y - at)) * 26, 0.5, 1.7)
            out = np.where((r < 0.024)[..., None], colour((0.60, 0.46, 0.24)) * lit[..., None], out)
            out = np.where(((r >= 0.024) & (r < 0.031))[..., None], colour((0.08, 0.07, 0.07)), out)
    return out


def medal(n=256, k=4):
    """The floor's roundel, whole, clamped: the two dragons chase each other round a pearl,
    in brass and tin let into dark stone."""
    size = n * k, n * k
    y, x = grid(n)
    stone = colour((0.30, 0.295, 0.30)) * (0.78 + 0.4 * fbm(n, 6, 5, 2610))[..., None]
    r = np.hypot(x - 0.5, y - 0.5)
    out = stone.copy()
    a = np.arctan2(y - 0.5, x - 0.5)
    ring = (np.abs(r - 0.475) < 0.012) | (np.abs(r - 0.40) < 0.007)
    ring |= (r > 0.41) & (r < 0.463) & (np.sin(a * 24 + (r - 0.43) * 60) > 0.72)
    out = mix(out, colour((0.68, 0.52, 0.25)), ring * 0.85)
    lit = np.ones((n, n))
    for turn, bright, dark in ((0.0, GOLD, GOLD_DARK), (math.pi, SILVER, SILVER_DARK)):
        path = []
        for t in np.linspace(0, 1, 160):
            ang = turn + t * math.pi * 0.98
            rad = 0.262 + 0.045 * math.sin(t * 3.2 * math.pi)
            path.append((0.5 + rad * math.cos(ang), 0.5 + rad * math.sin(ang)))
        art, mask = dragon(size, path, 0.030, bright, dark, tuple(min(255, c + 24) for c in bright))
        m = np.asarray(mask.resize((n, n), Image.LANCZOS)).astype(float) / 255
        out = mix(out, picture(art.resize((n, n), Image.LANCZOS)), m)
        lit *= picture(Image.fromarray((np.clip(relief(mask, 22.0, 5.0) / 2, 0, 1) * 255).astype(np.uint8))
                       .resize((n, n), Image.LANCZOS))[..., 0] * 2
    pearl = smooth(0.082, 0.072, r)
    out = mix(out, colour((0.93, 0.93, 0.98)) * np.clip(1.1 - 3.2 * np.hypot(x - 0.475, y - 0.47), 0.6, 1.1)[..., None], pearl)
    flame = (r > 0.082) & (r < 0.103 + 0.022 * np.cos(a * 9)) & (r < 0.13)
    out = np.where(flame[..., None], colour((0.80, 0.42, 0.14)), out)
    return out * np.clip(lit, 0.45, 1.6)[..., None] * (0.88 + 0.2 * fbm(n, 24, 2, 2620))[..., None]


def banner(h=256, w=128, k=4):
    """A long hanging, whole: indigo cloth, a pale moon, a dragon climbing to it."""
    size = w * k, h * k
    path = [(0.25 + 0.105 * math.sin(t * 3.1 * math.pi + 0.4), 0.83 - 0.46 * t) for t in np.linspace(0, 1, 150)]
    art, mask = dragon(size, path, 0.024, (206, 160, 74), (70, 46, 24), (236, 208, 140))
    y, x = grid(h, w)
    weave = 0.92 + 0.08 * np.sin(x * w * math.pi) * np.sin(y * h * math.pi)
    folds = 0.9 + 0.12 * np.sin(x * 5 * math.pi + 0.6 * np.sin(y * 4))
    out = colour((0.17, 0.19, 0.36)) * ((0.8 + 0.35 * tall(fbm, h, w, 5, 4, 2710)) * weave)[..., None]
    moon = np.hypot((x - 0.5) * w, (y - 0.2) * h) / h
    out = mix(out, colour((0.86, 0.85, 0.76)), smooth(0.108, 0.1, moon))
    m = np.asarray(mask.resize((w, h), Image.LANCZOS)).astype(float) / 255
    out = mix(out, picture(art.resize((w, h), Image.LANCZOS)), m)
    edge = np.minimum(np.minimum(x, 1 - x) * w, np.minimum(y, 1 - y) * h)
    out = np.where(((edge > 5) & (edge < 9))[..., None], colour((0.66, 0.50, 0.24)), out)
    out = np.where((edge <= 5)[..., None], colour((0.42, 0.10, 0.08)), out)
    return out * folds[..., None]


def scales(gold, n=64):
    """A dragon's scales, two rows of four a tile, lapping toward v = 0; for its body and its horns."""
    y, x = grid(n)
    base = colour((0.80, 0.60, 0.27) if gold else (0.62, 0.66, 0.74))
    dark = colour((0.28, 0.17, 0.06) if gold else (0.17, 0.19, 0.26))
    out = np.zeros((n, n, 3)) + dark
    for row in (3, 2, 1, 0, -1):        # each row covers the foot of the one before
        u = (x * 4 + 0.5 * (row % 2)) % 1 - 0.5
        v = y * 4 - row
        r = np.hypot(u, (v - 0.05) * 0.62)
        inside = (r < 0.52) & (v > -0.1)
        lit = np.clip(1.15 - 0.95 * r - 0.25 * v, 0.25, 1.3)
        out = np.where(inside[..., None], mix(dark * lit[..., None], base * lit[..., None], smooth(0.52, 0.42, r)), out)
    return out * (0.9 + 0.2 * fbm(n, 8, 3, 2810))[..., None]


def cask(h=64, w=128):
    """A straw-bound offering cask, u once round it: matting, ropes, a painted mark each side."""
    y, x = grid(h, w)
    straw = 0.8 + 0.2 * np.sin(x * w * 1.1) * np.sin(y * 9) + 0.1 * tall(fbm, h, w, 8, 3, 2910)
    out = colour((0.80, 0.735, 0.58)) * straw[..., None]
    for at in (0.12, 0.88):
        band = np.abs(y - at) < 0.05
        out = np.where(band[..., None], colour((0.60, 0.47, 0.25)) * (0.6 + 0.5 * np.abs(np.sin((x * 24 + y * 8) * np.pi)))[..., None], out)
    for cx, ink in ((0.25, (0.60, 0.13, 0.08)), (0.75, (0.13, 0.14, 0.20))):
        r = np.hypot((x - cx) * w / h, y - 0.5)
        a = np.arctan2(y - 0.5, (x - cx) * w / h)
        mark = (np.abs(r - 0.29) < 0.03) | ((r < 0.22) & (np.sin(a * 2 + r * 16) > 0.15))
        out = np.where(mark[..., None], colour(ink), out)
    return out


def garden(n=256, k=2):
    """The Koi Garden at night, as the moon gate frames it, whole."""
    y, x = grid(n)
    sky = mix(np.zeros((n, n, 3)) + colour((0.05, 0.09, 0.22)), np.zeros((n, n, 3)) + colour((0.20, 0.38, 0.46)), smooth(0.05, 0.60, y))
    r = np.hypot(x - 0.62, y - 0.27)
    sky = sky + colour((0.42, 0.50, 0.55)) * np.exp(-r * r * 34)[..., None]
    sky = mix(sky, colour((0.95, 0.95, 0.86)) * (0.92 + 0.12 * fbm(n, 10, 3, 3010))[..., None], smooth(0.093, 0.085, r))
    cloud = smooth(0.52, 0.70, fbm(n, 3, 5, 3020)) * smooth(0.0, 0.12, y) * smooth(0.55, 0.35, y)
    sky = mix(sky, colour((0.30, 0.42, 0.52)), cloud * 0.55)
    out = sky
    for at, wave, seed, ink in ((0.52, 0.05, 3030, (0.10, 0.20, 0.27)), (0.60, 0.035, 3040, (0.055, 0.125, 0.155))):
        ridge = at + wave * (periodic_noise(n, 6, seed)[:1, :] - 0.5) * 2 * np.ones((n, 1)) \
            + 0.012 * (periodic_noise(n, 48, seed + 1)[:1, :] - 0.5)
        out = mix(out, np.zeros((n, n, 3)) + colour(ink), smooth(-0.006, 0.006, y - ridge))
    pond = smooth(0.668, 0.676, y)
    ripple = 0.5 + 0.5 * np.sin(np.clip(y - 0.67, 0, 1) ** 0.6 * 90 + fbm(n, 6, 3, 3050) * 5)
    water_ = colour((0.08, 0.19, 0.26)) * (0.75 + 0.5 * ripple)[..., None]
    glint = np.exp(-((x - 0.62) / (0.035 + 0.12 * np.clip(y - 0.67, 0, 1))) ** 2) * (ripple ** 2)
    out = mix(out, water_ + colour((0.62, 0.72, 0.74)) * glint[..., None], pond)
    img = Image.fromarray((np.clip(out, 0, 1) * 255).astype(np.uint8)).resize((n * k, n * k), Image.BICUBIC)
    d = ImageDraw.Draw(img)
    rng = np.random.default_rng(3060)
    size = n * k
    # a stone lantern by the water, lit
    lx, ly, q = 0.335 * size, 0.70 * size, 0.0135 * size
    stone, lit = (30, 44, 52), (255, 196, 112)
    d.polygon([(lx - 3 * q, ly), (lx + 3 * q, ly), (lx + 1.6 * q, ly - 1.2 * q), (lx - 1.6 * q, ly - 1.2 * q)], fill=stone)
    d.rectangle([lx - 0.8 * q, ly - 6 * q, lx + 0.8 * q, ly - q], fill=stone)
    d.rectangle([lx - 2.2 * q, ly - 9.4 * q, lx + 2.2 * q, ly - 6 * q], fill=stone)
    d.rectangle([lx - 1.4 * q, ly - 8.8 * q, lx + 1.4 * q, ly - 6.8 * q], fill=lit)
    d.polygon([(lx - 4 * q, ly - 9.2 * q), (lx + 4 * q, ly - 9.2 * q), (lx, ly - 12.4 * q)], fill=stone)
    for j in range(7):
        d.line([lx - q * (1.4 - 0.12 * j), ly + q * (1.5 + 1.7 * j), lx + q * (1.4 - 0.12 * j), ly + q * (1.5 + 1.7 * j)],
               fill=(150, 112, 70), width=k)
    # bamboo to either side, darker as it is nearer
    for foot, lean, thick, ink in ((0.05, 0.03, 0.020, (14, 34, 34)), (0.14, -0.02, 0.013, (24, 54, 52)), (0.21, 0.04, 0.010, (34, 70, 66)),
                                   (0.95, -0.03, 0.021, (12, 30, 31)), (0.875, 0.02, 0.013, (22, 50, 50))):
        x0, x1 = foot * size, (foot + lean) * size
        for j in range(9):
            t0, t1 = j / 9, (j + 1) / 9 - 0.008
            a, b = (x0 + (x1 - x0) * t0, size * (0.99 - t0)), (x0 + (x1 - x0) * t1, size * (0.99 - t1))
            d.line([a, b], fill=ink, width=int(thick * size))
            if j > 2:
                for _ in range(5):
                    turn = rng.uniform(-0.5, 0.9) * (1 if rng.random() < 0.5 else -1)
                    reach = rng.uniform(0.05, 0.10) * size
                    side = 1 if turn > 0 else -1
                    ex, ey = b[0] + side * reach * math.cos(turn), b[1] + reach * abs(math.sin(turn)) * 0.9 + 0.01 * size
                    mx, my = (b[0] + ex) / 2, (b[1] + ey) / 2 - 0.012 * size
                    d.polygon([b, (mx, my - 0.006 * size), (ex, ey), (mx, my + 0.008 * size)], fill=ink)
    # koi: two pale curls in the water
    for cx, cy, ink in ((0.50, 0.86, (232, 178, 92)), (0.70, 0.90, (206, 216, 228))):
        pts = [(cx * size + t * 0.05 * size, cy * size + math.sin(t * 2.4) * 0.012 * size) for t in np.linspace(-1, 1, 14)]
        for i, (px, py) in enumerate(pts):
            w = size * 0.010 * math.sin(math.pi * min(1, (i + 1.5) / 13)) ** 0.7
            d.ellipse([px - w, py - w * 0.8, px + w, py + w * 0.8], fill=ink)
        tx, ty = pts[0]
        d.polygon([(tx + 0.006 * size, ty), (tx - 0.022 * size, ty - 0.012 * size), (tx - 0.018 * size, ty + 0.012 * size)], fill=ink)
    return picture(img.resize((n, n), Image.LANCZOS))


PICTURES = {
    "goldscales": lambda: scales(True), "silverscales": lambda: scales(False), "cask": cask, "garden": garden,
    "flags": flags, "aisle": aisle, "curb": curb, "plaster": plaster, "timber": timber, "boards": boards,
    "moonboards": moonboards, "beam": beam,
    "lacquer": lacquer, "window": window, "coffer": coffer, "lantern": lantern, "paper": paper, "rope": rope,
    "gilt": gilt, "iron": iron, "sealgold": lambda: seal(True), "sealsilver": lambda: seal(False),
    "goldleaf": lambda: leaf(True), "silverleaf": lambda: leaf(False), "gate": gate, "medal": medal, "banner": banner,
    "scroll": lambda: scroll(128), "water": lambda: water(128),
}


def write(out, names=None):
    os.makedirs(out, exist_ok=True)
    for name in names or PICTURES:
        rgb = np.clip(PICTURES[name](), 0, 1)
        Image.fromarray((rgb * 255 + 0.5).astype(np.uint8), "RGB").save(os.path.join(out, name + ".png"))


if __name__ == "__main__":
    write(sys.argv[1], sys.argv[2:])
