# The Moon Court's pictures (the pagoda's battle stage), drawn from scratch with numpy and Pillow.
#   python moon_court_textures.py OUTDIR
# The timbers, the stone, the dragons' scales and the lanterns are the Great Gate Hall's
# (gate_hall_textures.py). Those that are added to what is behind them are black where nothing is.
import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gate_hall_textures as hall  # noqa: E402
from dungeon_textures import colour, fbm  # noqa: E402
from gate_hall_textures import grid, mix, smooth  # noqa: E402


def shrink(a, h, w):
    """A picture made smaller, each pixel the mean of those it was."""
    n, m = a.shape[0] // h, a.shape[1] // w
    return a.reshape(h, n, w, m, -1).mean((1, 3)).squeeze()


def warped(a, dy, dx):
    """A tiling picture with every point fetched from (dy, dx) of its width away."""
    n = len(a)
    y, x = np.mgrid[0:n, 0:n]
    return a[(y + np.round(dy * n).astype(int)) % n, (x + np.round(dx * n).astype(int)) % n]


def lit(height, depth, toward=(-0.7, -0.7)):
    """How a tiling height field catches light from one side: 0 in the shade, 1 where it faces it."""
    gy = (np.roll(height, -1, 0) - np.roll(height, 1, 0)) * depth * len(height) / 2
    gx = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) * depth * len(height) / 2
    slope = (gy * toward[0] + gx * toward[1]) / np.sqrt(1 + gx ** 2 + gy ** 2)
    return np.clip(0.5 - 0.5 * slope, 0, 1)


# --- the court ---------------------------------------------------------------------------------------


def band(h=64, w=256):
    """A ring's inlay, once along u: brass waves that curl over one after another, in dark stone
    between two brass lines."""
    k = 4
    ink = Image.new("L", (w * k, h * k), 0)
    d = ImageDraw.Draw(ink)
    for y in (0.08, 0.92):
        d.line([(0, y * h * k), (w * k, y * h * k)], fill=255, width=int(0.045 * h * k))
    waves, foot, r = 4, 0.80, 0.29
    for n in range(-1, waves + 1):
        cx = (n + 0.5) * w / waves
        path = [(cx - 0.72 * w / waves, foot * h)]
        for i in range(61):                     # up its far side, over, and in to its middle
            t = i / 60
            a, q = math.pi / 2 - 2 * math.pi * 1.55 * t, r * h * (1 - 0.86 * t)
            path.append((cx + q * math.cos(a), (foot - r) * h + q * math.sin(a)))
        d.line([(x * k, y * k) for x, y in path], fill=255, width=int(0.065 * h * k), joint="curve")
    stone = colour((0.235, 0.245, 0.275)) * (0.8 + 0.4 * hall.tall(fbm, h * k, w * k, 9, 5, 4110))[..., None]
    brass = colour((0.70, 0.54, 0.26)) * (0.72 + 0.5 * hall.tall(fbm, h * k, w * k, 24, 3, 4120))[..., None]
    out = mix(stone, brass, np.asarray(ink).astype(float) / 255)
    x = (np.arange(w * k) + 0.5) / (w * k)
    joint = (np.minimum(x, 1 - x) * w < 0.7)[None, :, None]
    return shrink(np.where(joint, colour((0.09, 0.09, 0.10)), out), h, w)


def rooftile(n=128):
    """Glazed tiles, four round ribs a tile along u and four rows of them, lapping toward v = 0."""
    k = 4
    y, x = grid(n * k)
    u, v = (x * 4) % 1, ((1 - y) * 4) % 1
    row, rib = np.floor((1 - y) * 4), np.floor(x * 4)
    round_ = np.sqrt(np.clip(1 - ((u - 0.5) / 0.30) ** 2, 0, 1))
    trough = np.clip(np.abs(u - 0.5) - 0.30, 0, 0.2) / 0.2
    light = np.where(round_ > 0, 0.42 + 0.62 * round_ * (0.65 + 0.35 * np.cos((u - 0.40) * 6)), 0.34 - 0.16 * trough)
    light = light * (0.55 + 0.45 * smooth(0.0, 0.16, v)) * (1 + 0.35 * smooth(0.90, 1.0, v))
    shade = np.random.default_rng(4210).random((4, 4))[row.astype(int) % 4, rib.astype(int) % 4]
    glaze = mix(np.zeros((n * k, n * k, 3)) + colour((0.16, 0.36, 0.40)), colour((0.13, 0.27, 0.42)), shade)
    glint = np.exp(-(((u - 0.40) / 0.05) ** 2)) * (round_ > 0) * smooth(0.25, 0.7, v)
    out = glaze * (light * (0.85 + 0.3 * fbm(n * k, 12, 4, 4220)))[..., None] * 1.5 + 0.20 * glint[..., None]
    return shrink(out, n, n)


# --- the sky -----------------------------------------------------------------------------------------


def heap(out, balls, shade, light, toward, soft):
    """Paint cloud onto a picture that wraps round: soft balls (y, x, r in parts of its width, and
    how much light falls on that part of the heap), the first ones behind, lit from `toward`
    (y down, x right, out of the picture)."""
    h, w = out.shape[:2]
    toward = np.array(toward) / np.linalg.norm(toward)
    for cy, cx, r, tone in balls:
        q = max(2, int(math.ceil(r * w)))
        iy, ix = int(cy * w), int(cx * w)
        dy, dx = np.mgrid[-q:q + 1, -q:q + 1] / (r * w)
        far = np.hypot(dy, dx)
        up = np.sqrt(np.clip(1 - far ** 2, 0, 1))
        face = 0.5 + 0.5 * (dy * toward[0] + dx * toward[1] + up * toward[2])
        cover = smooth(1.0, 1.0 - soft, far)
        rows, cols = np.arange(iy - q, iy + q + 1), np.arange(ix - q, ix + q + 1) % w
        inside = (rows >= 0) & (rows < h) if h != w else np.ones(len(rows), bool)
        at = np.ix_(rows[inside] % h, cols)
        painted = mix(colour(shade), colour(light), np.clip(0.52 * tone + 0.62 * (face - 0.18), 0, 1))
        out[at] = mix(out[at], painted[inside], cover[inside])
    return out


def cloudsea(n=256):
    """The sea of clouds from above, tiling: heaps of cumulus, their moonlit sides pale."""
    size = n * 2
    rng = np.random.default_rng(4300)
    out = np.zeros((size, size, 3)) + colour((0.24, 0.32, 0.56))
    out = out * (0.75 + 0.6 * fbm(size, 4, 4, 4310))[..., None]
    balls = []
    for _ in range(34):             # each heap: great balls below, small ones on them and round them
        cy, cx, wide = *rng.random(2), rng.uniform(0.06, 0.17)
        for k in range(30):
            t = k / 29
            q, a = wide * math.sqrt(rng.random()) * (1.2 - 0.4 * t), rng.uniform(0, 2 * math.pi)
            y, x = 0.66 * q * math.sin(a) - 0.22 * wide * t, q * math.cos(a)
            tone = np.clip(0.55 - (0.75 * y + 0.35 * x) / wide * 0.62, 0, 1)
            balls.append((t + rng.uniform(0, 0.3), cy + y, cx + x, wide * (0.66 - 0.36 * t) * rng.uniform(0.75, 1.2),
                          tone))
    heap(out, [b[1:] for b in sorted(balls)], (0.25, 0.34, 0.58), (0.86, 0.93, 1.0), (-0.75, -0.35, 0.45), 0.62)
    veil = 0.84 + 0.28 * fbm(size, 6, 5, 4330)
    return shrink(out * veil[..., None], n, n)


def wisps(n=256):
    """Thin cloud that drifts over the sea, tiling; it is added to what is behind it."""
    size = n * 2
    shift = fbm(size, 2, 4, 4410) - 0.5
    a = warped(fbm(size, 4, 6, 4420), 0.22 * shift, 0.05 * shift)
    thin = smooth(0.42, 0.78, a) * smooth(0.30, 0.60, fbm(size, 2, 3, 4430))
    return shrink(colour((0.42, 0.50, 0.66)) * thin[..., None], n, n)


def bank(h=128, w=512):
    """Clouds that stand on the horizon, tiling along u; added to the sky behind them."""
    k = 2
    rng = np.random.default_rng(4520)
    foot, balls = h / w, []
    for x, wide, tall in ((0.10, 0.10, 0.17), (0.27, 0.08, 0.09), (0.43, 0.14, 0.135), (0.60, 0.085, 0.20),
                          (0.70, 0.10, 0.12),
                          (0.88, 0.12, 0.09), (0.985, 0.09, 0.115)):
        for _ in range(130):        # a tower, narrower toward its top
            t, side = rng.random() ** 1.3, rng.uniform(-1, 1)
            half = wide * (1 - 0.70 * t ** 0.8)
            tone = np.clip(0.12 + 0.75 * t - 0.25 * side, 0, 1)
            balls.append((t, foot - tall * t * 0.94 + 0.01, x + half * side,
                          rng.uniform(0.014, 0.036) * (1.15 - 0.5 * t), tone))
    balls.sort(key=lambda b: -b[0])
    out = heap(np.zeros((h * k, w * k, 3)), [b[1:] for b in balls], (0.02, 0.035, 0.10), (0.62, 0.72, 0.96),
               (-0.85, 0.15, 0.30), 0.5)
    y = 1 - (np.arange(h * k)[:, None, None] + 0.5) / (h * k)
    return shrink(out * smooth(0.0, 0.42, y) * smooth(1.0, 0.94, y), h, w)


def moon(n=256):
    """The Blue Moon, whole: a disc as wide as the picture, dark seas and worn craters on it."""
    k = 2
    y, x = grid(n * k)
    dy, dx = (y - 0.5) * 2, (x - 0.5) * 2
    r = np.hypot(dx, dy)
    ball = np.sqrt(np.clip(1 - r ** 2, 0, 1))
    shift = fbm(n * k, 5, 4, 4640) - 0.5
    seas = smooth(0.42, 0.62, warped(fbm(n * k, 3, 5, 4611), 0.10 * shift, 0.08 * shift))
    out = mix(np.zeros((n * k, n * k, 3)) + colour((0.88, 0.95, 1.0)), colour((0.42, 0.58, 0.90)), 0.85 * seas)
    out = out * (0.86 + 0.26 * fbm(n * k, 9, 5, 4620))[..., None]
    rng = np.random.default_rng(4630)
    for _ in range(70):             # a crater: a faint bright rim round a floor a little darker
        a, q = rng.uniform(0, 2 * math.pi), math.sqrt(rng.random()) * 0.95
        size = 0.012 + 0.050 * rng.random() ** 3
        d = np.hypot(dx - q * math.cos(a), dy - q * math.sin(a)) / size
        out = out * (1 + 0.08 * np.exp(-((d - 1) / 0.3) ** 2) - 0.07 * smooth(1.0, 0.6, d))[..., None]
    return shrink(out * (0.60 + 0.42 * ball ** 0.5)[..., None], n, n)


def halo(n=64):
    """A round glow; added to what is behind it."""
    y, x = grid(n)
    r = np.hypot(x + 0.5 / n - 0.5, y + 0.5 / n - 0.5) * 2
    return np.repeat((np.clip(1 - r, 0, 1) ** 2.2)[..., None], 3, 2)


def star(n=16):
    y, x = grid(n)
    dy, dx = np.abs(y + 0.5 / n - 0.5) * 2, np.abs(x + 0.5 / n - 0.5) * 2
    core = np.exp(-(np.hypot(dx, dy) / 0.28) ** 2)
    rays = np.exp(-np.minimum(dx, dy) / 0.07) * np.clip(1 - np.maximum(dx, dy), 0, 1) ** 2
    return np.repeat(np.clip(core + 0.7 * rays, 0, 1)[..., None], 3, 2)


def crag(n=64):
    """Weathered rock with grass in its hollows, for the islands: the tint says how much of it."""
    size = n * 4
    rough, fine = fbm(size, 4, 5, 4710), fbm(size, 16, 3, 4720)
    light = lit(rough, 0.5) * 0.7 + 0.3 * fine
    return shrink(np.repeat((0.35 + 0.85 * light)[..., None], 3, 2), n, n)


PICTURES = {
    "white": lambda: np.ones((8, 8, 3)),
    "courtmedal": lambda: hall.medal(512, 2), "band": band, "rooftile": rooftile, "cloudsea": cloudsea,
    "wisps": wisps, "bank": bank, "moon": moon, "halo": halo, "star": star, "crag": crag,
    **{name: hall.PICTURES[name] for name in ("flags", "curb", "lacquer", "gilt", "iron", "timber", "lantern",
                                              "paper", "banner", "goldscales", "silverscales")},
}


def write(out, names=None):
    os.makedirs(out, exist_ok=True)
    for name in names or PICTURES:
        rgb = np.clip(PICTURES[name](), 0, 1)
        Image.fromarray((rgb * 255 + 0.5).astype(np.uint8), "RGB").save(os.path.join(out, name + ".png"))


if __name__ == "__main__":
    write(sys.argv[1], sys.argv[2:])
