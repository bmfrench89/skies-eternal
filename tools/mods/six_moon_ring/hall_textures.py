# The Six-Moon Ring hall's textures, drawn from scratch (numpy + Pillow).
# python hall_textures.py OUTDIR
# Each image takes the name and size of a texture the Sanctum room (field/a028e.mld) already
# holds, so the imported file keeps the disc's texture memory. All but the sky and the stele
# tile in both directions.
import sys, os, math
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

OUT = sys.argv[1]
os.makedirs(OUT, exist_ok=True)
rng = np.random.default_rng(6)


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


def save(name, rgb, alpha=None):
    rgb = np.clip(rgb, 0, 1)
    img = (rgb * 255 + 0.5).astype(np.uint8)
    if alpha is not None:
        a = (np.clip(alpha, 0, 1) * 255 + 0.5).astype(np.uint8)
        Image.fromarray(np.dstack([img, a]), "RGBA").save(os.path.join(OUT, name + ".png"))
    else:
        Image.fromarray(img, "RGB").save(os.path.join(OUT, name + ".png"))
    print("wrote", name, img.shape[1], "x", img.shape[0])


def colour(c):
    return np.array(c, dtype=float)[None, None, :]


def slabs(n, rows, cols, offset, grout, seed):
    """A slab id per pixel (for tinting) and a grout mask with a soft bevel, tiling."""
    y, x = np.mgrid[0:n, 0:n]
    rh = n / rows; cw = n / cols
    row = (y // rh).astype(int)
    shift = (row % 2) * offset * cw
    xs = (x + shift) % n
    col = (xs // cw).astype(int)
    fy = (y % rh) / rh; fx = (xs % cw) / cw
    d = np.minimum.reduce([fy * rh, (1 - fy) * rh, fx * cw, (1 - fx) * cw])  # pixels to the slab's edge
    g = np.clip(1 - (d - grout) / 1.5, 0, 1)  # 1 in the grout
    bevel = np.clip(1 - (d - grout) / 4.0, 0, 1) * (1 - g)
    sid = row * cols + col
    tint = np.random.default_rng(seed).random(rows * cols + cols)[sid]
    # light from the top left: the top and left edges catch it, the others fall dark
    lit = np.where((fy * rh < (1 - fy) * rh) | (fx * cw < (1 - fx) * cw), 1.0, -1.0)
    return tint, g, bevel * lit


# 1. h28a009: the fighting floor, lapis slabs with gold flecks (2 x 2 slabs a tile).
n = 256
tint, g, bev = slabs(n, 2, 2, 0.0, 1.5, 11)
nz = fbm(n, 4, 5, 100)
base = colour((0.12, 0.2, 0.5)) * (0.75 + 0.4 * nz[..., None]) * (0.9 + 0.2 * tint[..., None])
vein = fbm(n, 8, 4, 200)
base = base + colour((0.1, 0.12, 0.2)) * np.clip((vein[..., None] - 0.62) * 4, 0, 1)
fleck = rng.random((n, n)) > 0.9975
base = np.where(fleck[..., None], base * 0.4 + colour((0.95, 0.78, 0.35)) * 0.6, base)
base = base * (1 + 0.18 * bev[..., None])
base = base * (1 - g[..., None]) + colour((0.04, 0.05, 0.12)) * g[..., None]
save("h28a009", base)

# 2. h28a021: the walkway, ivory flagstones in a running bond (4 rows of 2 a tile).
tint, g, bev = slabs(n, 4, 2, 0.5, 1.2, 21)
nz = fbm(n, 4, 5, 300)
base = colour((0.86, 0.8, 0.68)) * (0.82 + 0.25 * nz[..., None]) * (0.92 + 0.12 * tint[..., None])
base = base * (1 + 0.12 * bev[..., None])
base = base * (1 - g[..., None]) + colour((0.45, 0.4, 0.33)) * g[..., None]
save("h28a021", base)

# 3. h28a001: the walls, ivory ashlar (4 courses of 2 blocks a tile, staggered).
tint, g, bev = slabs(n, 4, 2, 0.5, 1.5, 31)
nz = fbm(n, 6, 5, 400)
base = colour((0.9, 0.84, 0.72)) * (0.8 + 0.26 * nz[..., None]) * (0.9 + 0.14 * tint[..., None])
base = base * (1 + 0.15 * bev[..., None])
base = base * (1 - g[..., None]) + colour((0.5, 0.45, 0.37)) * g[..., None]
save("h28a001", base)

# 4. h28a002: the night sky through the arches; tiles across, runs from the horizon (bottom)
# up. A violet glow low down, deep blue above, a faint nebula and stars.
y = np.linspace(0, 1, n)[:, None]  # 0 at the top row
horizon = np.clip((y - 0.45) / 0.55, 0, 1) ** 1.6
sky = colour((0.02, 0.03, 0.12)) * (1 - horizon[..., None]) + colour((0.36, 0.15, 0.42)) * horizon[..., None]
neb = fbm(n, 3, 5, 500)
sky = sky + colour((0.18, 0.08, 0.3)) * np.clip((neb[..., None] - 0.55) * 2.5, 0, 1) * (1 - 0.5 * horizon[..., None])
neb2 = fbm(n, 4, 4, 510)
sky = sky + colour((0.05, 0.12, 0.3)) * np.clip((neb2[..., None] - 0.6) * 2.5, 0, 1)
stars = np.zeros((n, n))
for k in range(260):
    sx, sy = rng.integers(0, n), rng.integers(0, int(n * 0.85))
    b = rng.random() ** 2.2
    stars[sy, sx] = max(stars[sy, sx], 0.35 + 0.65 * b)
    if b > 0.75:  # the brighter ones get a small cross
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            stars[(sy + dy) % n, (sx + dx) % n] = max(stars[(sy + dy) % n, (sx + dx) % n], 0.35 * b)
sky = sky + stars[..., None] * colour((0.95, 0.95, 1.0))
save("h28a002", sky)

# 5. h28a024: gold, brushed along the length.
n = 128
streak = periodic_noise(n, 64, 600)[:, :1] * np.ones((1, n))
streak = 0.6 * streak + 0.4 * fbm(n, 4, 4, 610)
y = np.linspace(0, 1, n)[:, None]
band = 0.75 + 0.35 * np.cos((y - 0.35) * math.pi * 2) ** 2
gold = colour((0.88, 0.64, 0.24)) * (0.72 + 0.4 * streak[..., None]) * band[..., None]
save("h28a024", gold)

# 6. h28a027: the frieze, an ivory band of crescent moons between fillets (2 moons a tile
# across; v runs top to bottom of the band).
S = 4 * n
img = Image.new("RGB", (S, S), (222, 208, 178))
d = ImageDraw.Draw(img)
for yy in (0.0, 0.1, 0.9):
    d.rectangle([0, yy * S, S, yy * S + 0.06 * S], fill=(196, 174, 128))
d.rectangle([0, 0.12 * S, S, 0.125 * S], fill=(150, 130, 95))
d.rectangle([0, 0.875 * S, S, 0.88 * S], fill=(150, 130, 95))
for k in range(2):
    cx = (k + 0.5) * S / 2; cy = S / 2; r = 0.26 * S
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(200, 160, 80))
    d.ellipse([cx - r + 0.12 * S, cy - r - 0.02 * S, cx + r + 0.12 * S, cy + r - 0.02 * S], fill=(222, 208, 178))
    for dx in (-0.25, 0.25):
        x0 = cx + dx * S; rr = 0.03 * S
        d.ellipse([x0 - rr, cy - rr, x0 + rr, cy + rr], fill=(170, 140, 90))
img = img.resize((n, n), Image.LANCZOS)
fr = np.asarray(img).astype(float) / 255 * (0.9 + 0.15 * fbm(n, 4, 4, 700)[..., None])
save("h28a027", fr)

# 7. h28a025: dark bronze with a green patina.
nz = fbm(n, 4, 5, 800); pat = fbm(n, 6, 4, 810)
br = colour((0.36, 0.22, 0.12)) * (0.7 + 0.5 * nz[..., None])
br = br * (1 - 0.6 * np.clip((pat[..., None] - 0.55) * 3, 0, 1)) + colour((0.16, 0.32, 0.26)) * 0.6 * np.clip((pat[..., None] - 0.55) * 3, 0, 1)
save("h28a025", br)

# 8. h28a026: banner cloth, pale (the vertex colour dyes it a moon's colour), a gold-ish hem
# down both sides, a woven moon in the middle. u across the banner, v down it.
S = 4 * n
img = Image.new("RGB", (S, S), (236, 236, 236))
d = ImageDraw.Draw(img)
d.rectangle([0, 0, 0.07 * S, S], fill=(250, 226, 150)); d.rectangle([0.93 * S, 0, S, S], fill=(250, 226, 150))
cx, cy, r = S / 2, 0.42 * S, 0.22 * S
d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(255, 255, 255), outline=(250, 226, 150), width=int(0.03 * S))
d.ellipse([cx - 0.6 * r, cy - 0.6 * r, cx + 0.6 * r, cy + 0.6 * r], fill=(190, 190, 190))
d.ellipse([cx - 0.6 * r + 0.25 * r, cy - 0.6 * r - 0.1 * r, cx + 0.6 * r + 0.25 * r, cy + 0.6 * r - 0.1 * r], fill=(255, 255, 255))
for k in range(3):
    yy = (0.75 + 0.06 * k) * S
    d.rectangle([0.2 * S, yy, 0.8 * S, yy + 0.015 * S], fill=(210, 210, 210))
img = img.resize((n, n), Image.LANCZOS)
weave = 0.92 + 0.08 * np.cos(np.arange(n) * math.pi)[None, :] * np.cos(np.arange(n) * math.pi)[:, None]
cl = np.asarray(img).astype(float) / 255 * weave[..., None] * (0.92 + 0.1 * fbm(n, 4, 3, 900)[..., None])
save("h28a026", cl)

# 9. h28a028: moon crystal, bright facets (dyed by the vertex colour).
y, x = np.mgrid[0:n, 0:n] / n
ang = np.arctan2(y - 0.5, x - 0.5); rad = np.hypot(x - 0.5, y - 0.5)
facet = 0.5 + 0.5 * np.cos(ang * 6)
cr = 0.72 + 0.28 * (1 - np.clip(rad * 1.6, 0, 1)) + 0.08 * facet - 0.06 * fbm(n, 4, 3, 1000)
save("h28a028", np.repeat(cr[..., None], 3, axis=2))

# 10. ob017203: polished ivory, faint veins (pillars, the daises).
nz = fbm(n, 3, 5, 1100); vein = np.abs(fbm(n, 4, 5, 1110) - 0.5)
iv = colour((0.92, 0.88, 0.78)) * (0.88 + 0.14 * nz[..., None]) - colour((0.12, 0.1, 0.06)) * np.clip(0.04 - vein, 0, 1)[..., None] * 12
save("ob017203", iv)

# 11. h28a000: the stele's face. A dark slate panel in a gold frame, the six moons along the
# top in gold rings, and four carved rows of marks below (the four trials).
n = 256; S = 4 * n
img = Image.new("RGB", (S, S), (40, 44, 62))
d = ImageDraw.Draw(img)
d.rectangle([0, 0, S - 1, S - 1], outline=(214, 168, 80), width=int(0.035 * S))
d.rectangle([0.06 * S, 0.06 * S, 0.94 * S, 0.94 * S], outline=(160, 120, 60), width=int(0.008 * S))
moons = [(70, 220, 90), (240, 60, 40), (170, 80, 240), (60, 120, 255), (255, 200, 50), (170, 200, 255)]
for k, c in enumerate(moons):
    cx = (0.14 + 0.144 * k) * S; cy = 0.2 * S; r = 0.055 * S
    d.ellipse([cx - r - 10, cy - r - 10, cx + r + 10, cy + r + 10], fill=(214, 168, 80))
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=c)
    d.ellipse([cx - r * 0.5, cy - r * 0.7, cx - r * 0.1, cy - r * 0.3], fill=tuple(min(255, v + 70) for v in c))
d.rectangle([0.1 * S, 0.31 * S, 0.9 * S, 0.317 * S], fill=(214, 168, 80))
mark = np.random.default_rng(1200)
for row in range(4):
    yy = (0.38 + 0.14 * row) * S
    # a trial's number: one to four gold pips, then a line of carved marks
    for p in range(row + 1):
        cx = 0.12 * S + p * 0.035 * S
        d.ellipse([cx - 10, yy + 18, cx + 10, yy + 38], fill=(214, 168, 80))
    x0 = 0.28 * S
    while x0 < 0.88 * S:
        w = mark.integers(18, 46)
        kind = mark.integers(0, 4)
        if kind == 0:
            d.rectangle([x0, yy + 8, x0 + w * 0.3, yy + 50], fill=(110, 116, 140))
        elif kind == 1:
            d.ellipse([x0, yy + 14, x0 + w * 0.8, yy + 44], outline=(110, 116, 140), width=6)
        elif kind == 2:
            d.line([x0, yy + 50, x0 + w * 0.5, yy + 8, x0 + w, yy + 50], fill=(110, 116, 140), width=7)
        else:
            d.rectangle([x0, yy + 26, x0 + w, yy + 32], fill=(110, 116, 140))
        x0 += w + 14
img = img.resize((n, n), Image.LANCZOS)
st = np.asarray(img).astype(float) / 255 * (0.92 + 0.12 * fbm(n, 6, 4, 1300)[..., None])
save("h28a000", st)

# 12. ob017202: the moon font's water, blue ripples with light caustics.
n = 128
r1 = fbm(n, 4, 4, 1400); r2 = fbm(n, 8, 3, 1410)
caus = np.clip(1 - np.abs(r1 - r2) * 9, 0, 1) ** 3
wa = colour((0.1, 0.32, 0.55)) * (0.8 + 0.3 * r1[..., None]) + colour((0.7, 0.9, 1.0)) * 0.55 * caus[..., None]
save("ob017202", wa)

# 13. ob017201: shadow stone (the backs of niches and the gate's passage).
n = 64
sh = colour((0.24, 0.24, 0.32)) * (0.8 + 0.3 * fbm(n, 4, 4, 1500)[..., None])
save("ob017201", sh)

# 14. ob017205: plain white, for surfaces the vertex colour paints alone (glows).
save("ob017205", np.ones((32, 32, 3)))
