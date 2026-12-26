"""What the pagoda's pictures share: noise that tiles, masonry, and the timber, the scroll and the water of
the mod's first rooms (drawn from scratch with numpy and Pillow)."""

import math

import numpy as np
from PIL import Image, ImageDraw


def periodic_noise(n, cells, seed):
    """Value noise that tiles: a cells x cells random grid, smoothly interpolated to n x n."""
    r = np.random.default_rng(seed).random((cells, cells))
    t = np.arange(n) * cells / n
    i0 = np.floor(t).astype(int); f = t - i0
    f = f * f * (3 - 2 * f)
    i1 = (i0 + 1) % cells
    a = r[np.ix_(i0, i0)]; b = r[np.ix_(i0, i1)]; c = r[np.ix_(i1, i0)]; d = r[np.ix_(i1, i1)]
    fy = f[:, None]; fx = f[None, :]
    return (a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy


def fbm(n, base, octaves, seed, gain=0.5):
    out = np.zeros((n, n)); amp = 1.0; tot = 0.0
    for o in range(octaves):
        cells = min(n, base * 2 ** o)
        out += amp * periodic_noise(n, cells, seed + o); tot += amp; amp *= gain
    return out / tot


def colour(c):
    return np.array(c, dtype=float)[None, None, :]


def courses(n, heights, widths_per_row, grout, seed):
    """Masonry that tiles: rows of the given heights (fractions summing to 1), each cut into
    blocks of random widths. Returns a block id per pixel, the grout mask and a bevel lit
    from the top left."""
    rng = np.random.default_rng(seed)
    y, x = np.mgrid[0:n, 0:n]
    sid = np.zeros((n, n), int); g = np.zeros((n, n)); bev = np.zeros((n, n))
    top = 0.0; k = 0
    for row, h in enumerate(heights):
        y0, y1 = top * n, (top + h) * n
        inrow = (y >= y0) & (y < y1)
        m = widths_per_row[row]
        # evenly spaced joints, each moved a little, the row shifted as a whole
        cuts = ((np.arange(m) + 0.5 + rng.uniform(-0.28, 0.28, m)) / m + rng.random()) % 1.0
        cuts = np.sort(cuts) * n
        # distance to the nearest cut, wrapping
        dx = np.full((n, n), 1e9)
        for c in cuts:
            d = np.abs(x - c); d = np.minimum(d, n - d); dx = np.minimum(dx, d)
        # the block each pixel is in: how many cuts lie left of it
        bid = (x[..., None] >= cuts[None, None, :]).sum(-1) % len(cuts)
        dy = np.minimum(y - y0, y1 - 1 - y)
        d = np.minimum(dx, dy)
        sid = np.where(inrow, k + bid, sid)
        gg = np.clip(1 - (d - grout) / 1.5, 0, 1)
        g = np.where(inrow, gg, g)
        lit = np.where(dy < (y1 - y0) / 2, 1.0, -1.0)
        bev = np.where(inrow, np.clip(1 - (d - grout) / 4.0, 0, 1) * (1 - gg) * lit, bev)
        top += h; k += len(cuts)
    return sid, g, bev


def wood(n=256):
    """Old dark timber, the grain running along v (down the picture)."""
    x = np.arange(n)[None, :] / n
    warp = fbm(n, 4, 4, 500)
    rings = np.sin((x * 9 + warp * 1.6) * 2 * math.pi)
    grain = 0.5 + 0.5 * rings
    streak = periodic_noise(n, 64, 510)[:1, :] * np.ones((n, 1))
    fine = periodic_noise(n, 128, 520)[:1, :] * np.ones((n, 1))
    v = 0.62 + 0.18 * grain + 0.14 * streak + 0.08 * fine
    v = v * (0.9 + 0.15 * fbm(n, 4, 3, 530))
    base = colour((0.36, 0.24, 0.15)) * v[..., None]
    # a plank seam down each side of the tile, so a wide face reads as boards
    seam = np.clip(1 - np.minimum(np.arange(n), n - 1 - np.arange(n)) / 1.5, 0, 1)[None, :] * np.ones((n, 1))
    base = base * (1 - 0.6 * seam[..., None])
    return base


def scroll(n=128):
    """A hanging scroll: aged paper between dark rollers, a dragon in ink winding up through
    clouds, a red seal in the corner."""
    S = 4 * n
    img = Image.new("RGB", (S, S), (222, 208, 176))
    d = ImageDraw.Draw(img)
    for y0, y1 in ((0, 0.06), (0.94, 1)):
        d.rectangle([0, S * y0, S, S * y1], fill=(40, 28, 20))
    for x0, x1 in ((0, 0.08), (0.92, 1)):
        d.rectangle([S * x0, S * 0.06, S * x1, S * 0.94], fill=(120, 96, 70))
    ink = (34, 30, 30)
    for k in range(5):  # clouds: loose spirals
        cx, cy, r = S * (0.25 + 0.5 * ((k * 37) % 10) / 10), S * (0.2 + 0.15 * k), S * 0.07
        for j in range(3):
            d.arc([cx - r * (1 - j * 0.3), cy - r * (1 - j * 0.3), cx + r * (1 - j * 0.3), cy + r * (1 - j * 0.3)],
                  180, 450, fill=(120, 110, 100), width=int(S * 0.008))
    pts = [(S * (0.5 + 0.22 * math.sin(t * 2.4 * math.pi)), S * (0.88 - 0.72 * t)) for t in np.linspace(0, 1, 60)]
    for i, (x, y) in enumerate(pts):  # the body, thick at the head (top), thin to the tail
        w = S * (0.012 + 0.03 * i / len(pts))
        d.ellipse([x - w, y - w, x + w, y + w], fill=ink)
    hx, hy = pts[-1]
    d.ellipse([hx - S * 0.05, hy - S * 0.04, hx + S * 0.05, hy + S * 0.04], fill=ink)
    d.line([hx, hy, hx - S * 0.1, hy - S * 0.05], fill=ink, width=int(S * 0.012))
    d.line([hx, hy, hx + S * 0.08, hy - S * 0.07], fill=ink, width=int(S * 0.012))
    d.rectangle([S * 0.74, S * 0.8, S * 0.84, S * 0.88], fill=(170, 40, 30))
    out = np.asarray(img.resize((n, n), Image.LANCZOS)).astype(float) / 255
    return out * (0.9 + 0.12 * fbm(n, 4, 3, 800)[..., None])


def water(n=128):
    """Water: blue-green, ripples running down (for a falling sheet, or a basin seen from above)."""
    r1 = fbm(n, 4, 4, 900)
    streak = periodic_noise(n, 32, 910)[:1, :] * np.ones((n, 1))
    lines = np.clip(1 - np.abs(((np.arange(n)[:, None] / n * 6 + r1 * 2) % 1) - 0.5) * 8, 0, 1)
    return (colour((0.16, 0.36, 0.42)) * (0.75 + 0.35 * r1[..., None])
            + colour((0.55, 0.8, 0.85)) * (0.25 * lines + 0.2 * streak)[..., None])
