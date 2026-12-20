# The Six-Moon Tempest's pictures, drawn from scratch (numpy + Pillow), fixed seeds.
# python tempest_textures.py OUTDIR
# Every picture is RGBA, a power of two on each side (8..256). The effect models draw them
# additive (source alpha, one) except the full moon (alpha), so alpha is the picture's light.
# Row 0 of a picture is the top (v = 1 in the models).
import sys, os, math
import numpy as np
from PIL import Image, ImageDraw

COLOURS = {  # moon order of the scene: green, red, purple, blue, yellow, silver
    "green": (0.30, 1.00, 0.45),
    "red": (1.00, 0.28, 0.25),
    "purple": (0.72, 0.38, 1.00),
    "blue": (0.28, 0.58, 1.00),
    "yellow": (1.00, 0.86, 0.28),
    "silver": (0.86, 0.93, 1.00),
}


def smoothstep(a, b, x):
    t = np.clip((x - a) / (b - a), 0.0, 1.0)
    return t * t * (3 - 2 * t)


def grid(w, h):
    """x in -1..1 left to right, y in 1..-1 top to bottom (pixel centres), and v = 1 at the top."""
    xs = (np.arange(w) + 0.5) / w * 2 - 1
    ys = 1 - (np.arange(h) + 0.5) / h * 2
    return np.meshgrid(xs, ys)


def value_noise(w, h, cells, seed):
    r = np.random.default_rng(seed).random((cells + 2, cells + 2))
    x = np.arange(w) / w * cells
    y = np.arange(h) / h * cells
    x0 = np.floor(x).astype(int); fx = x - x0; fx = fx * fx * (3 - 2 * fx)
    y0 = np.floor(y).astype(int); fy = y - y0; fy = fy * fy * (3 - 2 * fy)
    a = r[np.ix_(y0, x0)]; b = r[np.ix_(y0, x0 + 1)]
    c = r[np.ix_(y0 + 1, x0)]; d = r[np.ix_(y0 + 1, x0 + 1)]
    fx = fx[None, :]; fy = fy[:, None]
    return (a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy


def fbm(w, h, base, octaves, seed):
    out = np.zeros((h, w)); amp = 1.0; tot = 0.0
    for o in range(octaves):
        out += amp * value_noise(w, h, base * 2 ** o, seed + o); tot += amp; amp *= 0.5
    return out / tot


def save(out, name, rgb, alpha):
    rgb = (np.clip(rgb, 0, 1) * 255 + 0.5).astype(np.uint8)
    a = (np.clip(alpha, 0, 1) * 255 + 0.5).astype(np.uint8)
    h, w = a.shape
    assert w & (w - 1) == 0 and h & (h - 1) == 0 and 8 <= w <= 256 and 8 <= h <= 256, (name, w, h)
    Image.fromarray(np.dstack([rgb, a]), "RGBA").save(os.path.join(out, name + ".png"))


def tint(c, k):
    """k in 0..1 shades the colour; above 1 it burns towards white."""
    c = np.array(c)
    k = np.asarray(k)[..., None]
    lo = c * np.minimum(k, 1)
    hi = np.clip(k - 1, 0, 1)
    return lo + (1 - lo) * hi


# ---------------------------------------------------------------- moons

def moon(size, colour, seed, craters):
    x, y = grid(size, size)
    r = np.hypot(x, y)
    radius = 0.92
    z = np.sqrt(np.clip(1 - (r / radius) ** 2, 0, 1))
    nx, ny = x / radius, y / radius
    light = np.array([-0.45, 0.55, 0.70]); light /= np.linalg.norm(light)
    lam = np.clip(nx * light[0] + ny * light[1] + z * light[2], 0, 1)
    shade = 0.42 + 0.58 * lam
    rng = np.random.default_rng(seed)
    surface = fbm(size, size, 3, 4, seed * 7 + 1)
    shade = shade * (0.82 + 0.30 * surface)
    for _ in range(craters):
        # crater centres on the visible disc, bigger ones rarer
        ang = rng.random() * 2 * math.pi
        rad = math.sqrt(rng.random()) * 0.78
        cx, cy = rad * math.cos(ang), rad * math.sin(ang)
        cr = 0.05 + 0.17 * rng.random() ** 2.2
        d = np.hypot(x - cx, y - cy) / cr
        bowl = smoothstep(1.0, 0.55, d)             # dark floor
        lip = np.exp(-((d - 1.0) / 0.16) ** 2)      # bright rim, lit on the side facing the light
        side = np.clip(0.5 - 0.5 * ((x - cx) * light[0] + (y - cy) * light[1]) / (cr * 0.7), 0, 1)
        shade = shade * (1 - 0.38 * bowl) + 0.22 * lip * (0.3 + side) * lam
    rim = smoothstep(0.62, 1.0, r / radius) * (1 - smoothstep(0.985, 1.0, r / radius))
    shade = shade + 0.55 * rim ** 1.5 * (0.35 + 0.65 * lam)
    rgb = tint(colour, shade * 1.05)
    rgb = rgb + (1 - rgb) * (0.35 * rim)[..., None]       # bright rim leans towards white
    edge = 1 - smoothstep(radius - 0.025, radius + 0.005, r)
    return rgb, edge


def halo(size, colour, tightness=1.0):
    x, y = grid(size, size)
    r = np.hypot(x, y)
    a = np.exp(-(r * 2.6 / tightness) ** 2) * 0.85 + 0.35 * np.exp(-(r * 6) ** 2)
    a = a * (1 - smoothstep(0.80, 1.0, r))
    rgb = tint(colour, 0.9 + a)
    return rgb, a


# ---------------------------------------------------------------- the sigil

def sigil(size=256):
    ss = 4
    n = size * ss
    img = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    c = n / 2
    gold = (255, 236, 190, 255)
    pale = (200, 225, 255, 230)
    faint = (170, 200, 255, 150)
    u = n / 2  # radius unit

    def ring(rad, width, col):
        d.ellipse([c - rad * u, c - rad * u, c + rad * u, c + rad * u], outline=col, width=max(1, int(width * ss)))

    ring(0.97, 1.6, gold)
    ring(0.93, 0.8, pale)
    ring(0.80, 2.4, gold)
    ring(0.64, 1.0, pale)
    ring(0.60, 0.8, faint)
    ring(0.36, 1.4, gold)
    ring(0.20, 0.8, pale)
    # tick marks between the two outer rings
    for i in range(120):
        a = i / 120 * 2 * math.pi
        long = (i % 10 == 0)
        r0, r1 = (0.93, 0.80) if long else (0.93, 0.88)
        d.line([c + math.cos(a) * r0 * u, c + math.sin(a) * r0 * u, c + math.cos(a) * r1 * u, c + math.sin(a) * r1 * u],
               fill=pale if not long else gold, width=ss)
    # runes: short strokes from a fixed random walk, in the band between rings 0.64 and 0.80
    rng = np.random.default_rng(66)
    for i in range(36):
        a0 = (i + 0.5) / 36 * 2 * math.pi
        pts = []
        for k in range(rng.integers(3, 6)):
            rr = 0.67 + 0.10 * rng.random()
            aa = a0 + (rng.random() - 0.5) * 0.10
            pts.append((c + math.cos(aa) * rr * u, c + math.sin(aa) * rr * u))
        d.line(pts, fill=(255, 245, 215, 235), width=ss)
    # hexagram and spokes inside
    for k in range(2):
        pts = []
        for i in range(3):
            a = math.pi / 2 + k * math.pi / 3 + i * 2 * math.pi / 3
            pts.append((c + math.cos(a) * 0.60 * u, c - math.sin(a) * 0.60 * u))
        pts.append(pts[0])
        d.line(pts, fill=gold, width=int(1.4 * ss))
    for i in range(6):
        a = math.pi / 2 + i * math.pi / 3
        d.line([c + math.cos(a) * 0.20 * u, c - math.sin(a) * 0.20 * u, c + math.cos(a) * 0.36 * u, c - math.sin(a) * 0.36 * u],
               fill=pale, width=ss)
    # six small moons on the 0.80 ring, in the scene's colour order
    for i, name in enumerate(COLOURS):
        a = math.pi / 2 - i * math.pi / 3
        mx, my = c + math.cos(a) * 0.80 * u, c - math.sin(a) * 0.80 * u
        col = tuple(int(v * 255) for v in COLOURS[name])
        for rad, alpha in ((0.17, 60), (0.13, 110)):
            d.ellipse([mx - rad * u, my - rad * u, mx + rad * u, my + rad * u], fill=col + (alpha,))
        rr = 0.095 * u
        d.ellipse([mx - rr, my - rr, mx + rr, my + rr], fill=col + (255,), outline=(255, 255, 255, 255), width=int(0.9 * ss))
        rr = 0.04 * u
        d.ellipse([mx - rr - 0.03 * u, my - rr - 0.03 * u, mx + rr - 0.03 * u, my + rr - 0.03 * u], fill=(255, 255, 255, 200))
    img = img.resize((size, size), Image.LANCZOS)
    arr = np.asarray(img).astype(np.float64) / 255
    # a soft glow behind the lines so the sigil reads on a bright floor
    from PIL import ImageFilter
    a8 = Image.fromarray((arr[..., 3] * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(size / 90))
    glow = np.asarray(a8).astype(np.float64) / 255
    alpha = np.clip(arr[..., 3] + glow * 0.45 * (1 - arr[..., 3]), 0, 1)
    rgb = arr[..., :3] * arr[..., 3:4] + np.array([0.75, 0.88, 1.0]) * (alpha - arr[..., 3])[..., None]
    rgb = np.where(alpha[..., None] > 0, rgb / np.maximum(alpha[..., None], 1e-6), 0)
    return rgb, alpha


# ---------------------------------------------------------------- blades, slash, column, small bits

def blade(w, h, colour, seed):
    """u along the blade, v across: v = 1 is the sharp outer edge (hot white), v = 0 the soft inner."""
    x, _ = grid(w, h)
    v = 1 - (np.arange(h) + 0.5) / h
    v = np.broadcast_to(v[:, None], (h, w))
    u = (x + 1) / 2
    streak = fbm(w, h, 2, 3, seed)  # light streaks along the cut
    streak = value_noise(w, 1, 14, seed)[0][None, :] * 0.5 + 0.5 * streak
    ends = np.sin(np.pi * np.clip(u, 0, 1)) ** 0.35
    edge = np.exp(-((1 - v) / 0.10) ** 2)
    body = v ** 1.6 * (0.55 + 0.45 * streak)
    alpha = np.clip(body * 0.85 + edge, 0, 1) * ends
    k = 0.75 + 0.5 * v + 1.1 * edge
    rgb = tint(colour, k)
    return rgb, alpha


def glow_strip(w, h, colour):
    x, _ = grid(w, h)
    v = 1 - (np.arange(h) + 0.5) / h
    v = np.broadcast_to(v[:, None], (h, w))
    u = (x + 1) / 2
    across = np.exp(-(((v - 0.5) / 0.28) ** 2))
    ends = np.sin(np.pi * np.clip(u, 0, 1)) ** 0.6
    alpha = across * ends * 0.8
    rgb = tint(colour, 0.95 + 0.35 * across)
    return rgb, alpha


def column(w=16, h=256):
    _, y = grid(w, h)
    v = (y + 1) / 2  # 1 at the top
    base = np.exp(-((1 - v) / 0.04) ** 2) * 0.4
    alpha = np.clip(0.12 + 0.88 * (1 - v) ** 1.4 + base, 0, 1) * (1 - v ** 6)
    rgb = tint((0.80, 0.92, 1.0), 0.9 + 0.5 * (1 - v) ** 2)
    return rgb, alpha


def sparkle(size=64):
    x, y = grid(size, size)
    r = np.hypot(x, y)
    cross = np.exp(-np.abs(x * y) * 60) * np.exp(-r * 2.2)
    diag = 0.35 * np.exp(-np.abs((x * x - y * y) / 2) * 80) * np.exp(-r * 4)
    core = np.exp(-(r * 5) ** 2)
    a = np.clip(cross + diag + core, 0, 1) * (1 - smoothstep(0.75, 1.0, r))
    rgb = tint((1.0, 0.97, 0.88), 0.95 + 0.6 * core)
    return rgb, a


def dust(size=64):
    x, y = grid(size, size)
    r = np.hypot(x, y)
    n = fbm(size, size, 3, 3, 230)
    a = np.exp(-(r * 2.4) ** 2) * (0.7 + 0.5 * n)
    a = np.clip(a, 0, 1) * (1 - smoothstep(0.7, 1.0, r))
    rgb = tint((0.88, 0.94, 1.0), 0.85 + 0.2 * n)
    return rgb, a * 0.9


def flash_ring(size=128):
    x, y = grid(size, size)
    r = np.hypot(x, y)
    ring = np.exp(-((r - 0.72) / 0.07) ** 2)
    fill = 0.30 * (1 - smoothstep(0.0, 0.78, r)) ** 1.5
    spokes = 0.25 * np.exp(-((r - 0.55) / 0.30) ** 2) * (0.5 + 0.5 * np.cos(np.arctan2(y, x) * 12)) ** 3
    a = np.clip(ring + fill + spokes, 0, 1) * (1 - smoothstep(0.88, 1.0, r))
    rgb = tint((1.0, 0.98, 0.94), 0.9 + 0.7 * ring)
    return rgb, a


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    for i, (name, col) in enumerate(COLOURS.items()):
        rgb, a = moon(128, col, 10 + i, 9)
        save(out, f"moon_{name}", rgb, a)
        rgb, a = halo(128, col)
        save(out, f"halo_{name}", rgb, a)
        rgb, a = blade(256, 64, col, 300 + i)
        save(out, f"blade_{name}", rgb, a)
    rgb, a = sigil(256)
    save(out, "sigil", rgb, a)
    rgb, a = column()
    save(out, "column", rgb, a)
    rgb, a = sparkle()
    save(out, "sparkle", rgb, a)
    rgb, a = dust()
    save(out, "dust", rgb, a)
    rgb, a = flash_ring()
    save(out, "flash_ring", rgb, a)
    rgb, a = moon(256, COLOURS["silver"], 77, 38)
    save(out, "fullmoon", rgb, a)
    rgb, a = halo(256, COLOURS["silver"], 1.25)
    save(out, "fullmoon_halo", rgb, a)
    rgb, a = blade(256, 64, COLOURS["silver"], 500)
    save(out, "slash", rgb, a)
    rgb, a = glow_strip(256, 64, COLOURS["silver"])
    save(out, "slash_glow", rgb, a)
    print("tempest_textures: wrote", len(os.listdir(out)), "pictures to", out)


if __name__ == "__main__":
    main()
