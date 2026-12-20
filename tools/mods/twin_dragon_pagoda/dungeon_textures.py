# The Twin Dragon Pagoda's dungeon textures, drawn from scratch (numpy + Pillow).
# python dungeon_textures.py SHELL OUTDIR
# Each picture takes the name and size of a texture the shell room (field/a<SHELL>.mld)
# already holds (ROLES), so the imported file keeps the disc's texture memory. All tile both
# ways but the atlas, whose four quarters are each used whole.
import sys, os, math
import numpy as np
from PIL import Image, ImageDraw

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from shells import ROLES  # noqa: E402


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


def save(out, name, rgb, alpha=None):
    rgb = np.clip(rgb, 0, 1)
    img = (rgb * 255 + 0.5).astype(np.uint8)
    Image.fromarray(img, "RGB").save(os.path.join(out, name + ".png"))
    print("wrote", name, img.shape[1], "x", img.shape[0])


def floor(n=256):
    """Big worn flagstones, three courses of two a tile, cracked, dirt in the joints and a
    little moss along them."""
    sid, g, bev = courses(n, [0.36, 0.3, 0.34], [2, 2, 2], 1.6, 11)
    tint = np.random.default_rng(12).random(sid.max() + 1)[sid]
    nz = fbm(n, 4, 5, 100); fine = fbm(n, 32, 2, 110)
    base = colour((0.50, 0.47, 0.42)) * (0.78 + 0.3 * nz[..., None]) * (0.86 + 0.22 * tint[..., None])
    base = base * (0.93 + 0.12 * fine[..., None])
    # worn: each slab lighter in its middle
    base = base * (1 + 0.1 * bev[..., None])
    crack = np.clip(1 - np.abs(fbm(n, 6, 4, 120) - 0.5) * 70, 0, 1) * (fbm(n, 3, 2, 130) > 0.55)
    base = base * (1 - 0.45 * crack[..., None])
    moss = np.clip((fbm(n, 8, 4, 140) - 0.52) * 4, 0, 1) * np.clip(g * 1.5 + 0.2, 0, 1)
    base = base * (1 - 0.5 * moss[..., None]) + colour((0.22, 0.3, 0.14)) * 0.5 * moss[..., None]
    base = base * (1 - g[..., None]) + colour((0.12, 0.11, 0.1)) * g[..., None]
    return base


def walk(n=256):
    """Small stone setts in a running bond (four rows of four a tile), browner than the flags."""
    sid, g, bev = courses(n, [0.25, 0.25, 0.25, 0.25], [4, 4, 4, 4], 1.4, 21)
    tint = np.random.default_rng(22).random(sid.max() + 1)[sid]
    nz = fbm(n, 4, 5, 300); fine = fbm(n, 32, 2, 310)
    base = colour((0.5, 0.44, 0.36)) * (0.8 + 0.28 * nz[..., None]) * (0.82 + 0.26 * tint[..., None])
    base = base * (0.92 + 0.14 * fine[..., None]) * (1 + 0.14 * bev[..., None])
    base = base * (1 - g[..., None]) + colour((0.13, 0.11, 0.09)) * g[..., None]
    return base


def wall(n=256):
    """Rough coursed stone: four courses of uneven height, blocks of uneven length, damp
    streaks running down."""
    sid, g, bev = courses(n, [0.22, 0.28, 0.24, 0.26], [3, 2, 3, 2], 1.8, 31)
    tint = np.random.default_rng(32).random(sid.max() + 1)[sid]
    nz = fbm(n, 6, 5, 400); chisel = fbm(n, 48, 2, 410)
    base = colour((0.52, 0.48, 0.42)) * (0.76 + 0.3 * nz[..., None]) * (0.82 + 0.25 * tint[..., None])
    base = base * (0.88 + 0.2 * chisel[..., None]) * (1 + 0.2 * bev[..., None])
    # damp: streaks that run down the wall (noise stretched along v)
    streak = periodic_noise(n, 24, 420)[:1, :] * np.ones((n, 1))
    streak = np.clip((0.6 * streak + 0.4 * fbm(n, 4, 3, 430) - 0.55) * 3, 0, 1)
    base = base * (1 - 0.3 * streak[..., None])
    base = base * (1 - g[..., None]) + colour((0.14, 0.13, 0.12)) * g[..., None]
    return base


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


def ceil(n=256):
    """One coffer a tile: a dark timber frame round sunken boards."""
    b = wood(n)
    y, x = np.mgrid[0:n, 0:n] / n
    d = np.minimum.reduce([x, 1 - x, y, 1 - y])
    frame = d < 0.13
    inner = colour((0.6, 0.6, 0.6)) * b
    # the boards inside run across: the wood turned
    inner = np.transpose(inner, (1, 0, 2)) * 0.8
    out = np.where(frame[..., None], b, inner)
    edge = np.clip(1 - np.abs(d - 0.13) * n / 2.0, 0, 1)
    out = out * (1 - 0.55 * edge[..., None])
    return out


# The atlas is stored in the disc's format for it, CI4: sixteen colours for all four pictures
# (the importer makes the palette from the picture's own colours, gx_texture.quantize). Drawn
# in any more, the quantiser merges them: the first medallion's gold came out the flame's
# orange and its edges as speckle (perf80). So the atlas is drawn in these sixteen, chosen
# together, and every texel is put to the nearest of them before it is saved.
ATLAS_PALETTE = {
    "black": (28, 20, 14), "ring": (44, 40, 35), "field": (60, 57, 55), "stone": (88, 82, 74),
    "rivet": (124, 124, 130), "paper": (255, 224, 152), "rib": (190, 146, 92),
    "core": (255, 250, 224), "yellow": (255, 204, 84), "orange": (248, 132, 40), "red": (196, 56, 24),
    "gold": (226, 176, 62), "gold_dark": (118, 78, 22), "silver": (204, 212, 226), "silver_dark": (92, 98, 120),
    "white": (244, 246, 250),
}


def to_palette(rgb, palette):
    """Each texel of an RGB uint8 picture put to the nearest of the palette's colours."""
    pal = np.array(list(palette.values()), dtype=float)
    flat = rgb.reshape(-1, 3).astype(float)
    d = ((flat[:, None, :] - pal[None, :, :]) ** 2 * np.array([0.3, 0.59, 0.11])).sum(-1)
    return pal[d.argmin(1)].reshape(rgb.shape).astype(np.uint8)


def atlas(n=256):
    """Four pictures, each used whole: paper lantern (top left), iron (top right), flame
    (bottom left), the twin dragons' medallion (bottom right); in ATLAS_PALETTE's colours."""
    C = {k: colour(v) / 255 for k, v in ATLAS_PALETTE.items()}
    h = n // 2
    out = np.zeros((n, n, 3))
    y, x = np.mgrid[0:h, 0:h] / h
    # paper lantern: warm paper between dark bands, with ribs across
    rib = (np.abs(((y * 7) % 1) - 0.5) > 0.44)
    band = (y < 0.1) | (y > 0.9)
    out[:h, :h] = np.where(band[..., None], C["black"], np.where(rib[..., None], C["rib"], C["paper"]))
    # iron: dark with lighter pitting, a ringed rivet in each corner and the middle
    nz = fbm(h, 8, 4, 600)
    iron = np.where((nz > 0.6)[..., None], C["stone"], C["field"])
    for cx, cy in ((0.15, 0.15), (0.85, 0.15), (0.15, 0.85), (0.85, 0.85), (0.5, 0.5)):
        r = np.hypot(x - cx, y - cy)
        iron = np.where((r < 0.085)[..., None], C["black"], iron)
        iron = np.where((r < 0.06)[..., None], C["rivet"], iron)
    out[:h, h:] = iron
    # flame: bands from a white core at the bottom middle out through yellow and orange to red
    r = np.hypot((x - 0.5) * 1.6, (y - 0.75) * 1.0)
    out[h:, :h] = np.select([r[..., None] < 0.22, r[..., None] < 0.45, r[..., None] < 0.7],
                            [C["core"], C["yellow"], C["orange"]], C["red"])
    out[h:, h:] = np.asarray(medallion(4 * h).resize((h, h), Image.LANCZOS)).astype(float) / 255
    img = to_palette((np.clip(out, 0, 1) * 255 + 0.5).astype(np.uint8), ATLAS_PALETTE)
    return img.astype(float) / 255


def medallion(S):
    """The twin dragons' medallion, drawn at S x S: on a dark stone disc a gold dragon and a
    silver one chase each other round a flaming pearl. Each has a long horned head with open
    jaws and whiskers, a mane, spines down its back, a pale belly, four clawed legs and a
    tufted tail, drawn bold enough to read at a quarter of the size."""
    K = ATLAS_PALETTE
    img = Image.new("RGB", (S, S), K["field"])
    d = ImageDraw.Draw(img)
    c = S / 2

    def P(v):
        return v * S

    d.ellipse([P(0.03), P(0.03), P(0.97), P(0.97)], fill=K["field"], outline=K["black"], width=int(P(0.025)))
    d.ellipse([P(0.085), P(0.085), P(0.915), P(0.915)], outline=K["ring"], width=int(P(0.014)))
    # clouds round the rim between the two rings: little scrolls in a lighter stone
    for k in range(16):
        a = 2 * math.pi * k / 16
        x0, y0 = c + P(0.43) * math.cos(a), c + P(0.43) * math.sin(a)
        d.arc([x0 - P(0.03), y0 - P(0.03), x0 + P(0.03), y0 + P(0.03)], math.degrees(a) + 30, math.degrees(a) + 300,
              fill=K["stone"], width=int(P(0.012)))

    dragons = []
    for k, (col, belly, dark) in enumerate(((K["gold"], K["paper"], K["gold_dark"]),
                                            (K["silver"], K["white"], K["silver_dark"]))):
        # the body runs back from the head, round the ring behind it, winding in and out
        a0 = math.pi * k + 0.5
        pts = []
        N = 120
        for s in range(N):
            t = s / (N - 1)
            ang = a0 - t * math.pi * 0.86
            rad = P(0.27 + 0.045 * math.sin(t * math.pi * 3.2 + 0.4))
            w = P(0.048 * (1 - t) ** 0.55 + 0.007)
            pts.append((c + rad * math.cos(ang), c + rad * math.sin(ang), w, ang))
        dragons.append((a0, pts, col, belly, dark))

    def toward(p, q):
        dx, dy = q[0] - p[0], q[1] - p[1]
        L = math.hypot(dx, dy) or 1.0
        return dx / L, dy / L

    for a0, pts, col, belly, dark in dragons:
        # spines down the back (the outer side), drawn under the body so only their points show
        for i in range(4, len(pts) - 8, 6):
            x0, y0, w, ang = pts[i]
            ox, oy = math.cos(ang), math.sin(ang)  # outward from the middle
            bx, by = toward(pts[i], pts[i + 3])  # back along the body
            tip = (x0 + ox * (w + P(0.035)) + bx * P(0.02), y0 + oy * (w + P(0.035)) + by * P(0.02))
            d.polygon([(x0 + ox * w * 0.5 - bx * P(0.016), y0 + oy * w * 0.5 - by * P(0.016)), tip,
                       (x0 + ox * w * 0.5 + bx * P(0.022), y0 + oy * w * 0.5 + by * P(0.022))], fill=dark)
        # four legs: out from the body, a crooked limb, three claws
        for i, side in ((14, 1), (20, -1), (62, 1), (68, -1)):
            x0, y0, w, ang = pts[i]
            ox, oy = math.cos(ang) * side, math.sin(ang) * side
            fx, fy = toward(pts[i + 1], pts[i])  # forward along the body
            knee = (x0 + ox * (w + P(0.04)) - fx * P(0.01), y0 + oy * (w + P(0.04)) - fy * P(0.01))
            foot = (knee[0] + fx * P(0.035) + ox * P(0.01), knee[1] + fy * P(0.035) + oy * P(0.01))
            d.line([(x0, y0), knee, foot], fill=dark, width=int(P(0.03)), joint="curve")
            d.line([(x0, y0), knee, foot], fill=col, width=int(P(0.017)), joint="curve")
            for spread in (-0.6, 0.0, 0.6):
                cx_, cy_ = fx * math.cos(spread) - fy * math.sin(spread), fy * math.cos(spread) + fx * math.sin(spread)
                d.line([foot, (foot[0] + cx_ * P(0.022), foot[1] + cy_ * P(0.022))], fill=dark, width=int(P(0.008)))
        # the tail's tuft: three flames fanning back
        x0, y0, w, ang = pts[-1]
        bx, by = toward(pts[-4], pts[-1])
        for spread in (-0.7, 0.0, 0.7):
            tx, ty = bx * math.cos(spread) - by * math.sin(spread), by * math.cos(spread) + bx * math.sin(spread)
            d.line([(x0, y0), (x0 + tx * P(0.05), y0 + ty * P(0.05))], fill=dark, width=int(P(0.014)))
        # the body: an outline, the scales' colour, a pale belly on the inner side
        for (x0, y0, w, ang) in pts[::-1]:
            o = w + P(0.009)
            d.ellipse([x0 - o, y0 - o, x0 + o, y0 + o], fill=dark)
        for (x0, y0, w, ang) in pts[::-1]:
            d.ellipse([x0 - w, y0 - w, x0 + w, y0 + w], fill=col)
        for (x0, y0, w, ang) in pts[::-1][:-6]:
            ix, iy = -math.cos(ang), -math.sin(ang)  # towards the middle
            bw = w * 0.45
            d.ellipse([x0 + ix * w * 0.5 - bw, y0 + iy * w * 0.5 - bw, x0 + ix * w * 0.5 + bw, y0 + iy * w * 0.5 + bw], fill=belly)

    for a0, pts, col, belly, dark in dragons:
        # the head: turned in a little towards the pearl, jaws open
        hx, hy = pts[0][0], pts[0][1]
        tx, ty = -math.sin(a0), math.cos(a0)  # along its travel
        ix, iy = -math.cos(a0), -math.sin(a0)  # towards the middle
        fx, fy = tx * 0.8 + ix * 0.6, ty * 0.8 + iy * 0.6
        sx, sy = -fy, fx  # across the head

        def H(f, s):
            return (hx + (fx * f + sx * s) * S, hy + (fy * f + sy * s) * S)

        # mane and antlers behind the head
        for s in (-1, 1):
            d.line([H(-0.03, s * 0.04), H(-0.13, s * 0.085), H(-0.17, s * 0.07)], fill=dark, width=int(P(0.016)), joint="curve")
            d.line([H(-0.1, s * 0.07), H(-0.12, s * 0.115)], fill=dark, width=int(P(0.012)))
            for m in range(3):
                d.polygon([H(-0.05, s * (0.02 + 0.02 * m)), H(-0.12 - 0.01 * m, s * (0.045 + 0.03 * m)), H(-0.03, s * (0.04 + 0.02 * m))], fill=dark)
        skull = [H(-0.065, -0.062), H(0.02, -0.058), H(0.09, -0.04), H(0.15, -0.032), H(0.155, -0.008),
                 H(0.06, -0.004), H(0.135, 0.022), H(0.125, 0.045), H(0.02, 0.058), H(-0.065, 0.062)]
        d.polygon(skull, fill=dark)
        inner = [H(-0.055, -0.05), H(0.02, -0.047), H(0.088, -0.03), H(0.142, -0.024), H(0.145, -0.012),
                 H(0.06, -0.006) , H(0.124, 0.024), H(0.117, 0.037), H(0.02, 0.047), H(-0.055, 0.05)]
        d.polygon(inner, fill=col)
        d.polygon([H(0.065, -0.004), H(0.15, -0.01), H(0.13, 0.02)], fill=K["red"])  # the mouth
        for e in (-0.026,):
            ex, ey = H(0.035, e)
            d.ellipse([ex - P(0.016), ey - P(0.016), ex + P(0.016), ey + P(0.016)], fill=belly)
            d.ellipse([ex - P(0.009), ey - P(0.009), ex + P(0.009), ey + P(0.009)], fill=K["black"])
        # whiskers curling back from the snout
        for s, f0 in ((-1, 0.14), (1, 0.12)):
            d.line([H(f0, s * 0.035), H(0.125, s * 0.075), H(0.09, s * 0.095), H(0.075, s * 0.08)], fill=dark, width=int(P(0.009)), joint="curve")
    # the pearl, in a ring of flame
    for k in range(10):
        a = 2 * math.pi * k / 10 + 0.15
        d.polygon([(c + P(0.06) * math.cos(a - 0.3), c + P(0.06) * math.sin(a - 0.3)),
                   (c + P(0.115) * math.cos(a + 0.12), c + P(0.115) * math.sin(a + 0.12)),
                   (c + P(0.06) * math.cos(a + 0.3), c + P(0.06) * math.sin(a + 0.3))], fill=K["orange"])
    d.ellipse([c - P(0.07), c - P(0.07), c + P(0.07), c + P(0.07)], fill=K["white"], outline=K["stone"], width=int(P(0.01)))
    d.ellipse([c - P(0.045), c - P(0.05), c - P(0.005), c - P(0.015)], fill=K["core"])
    return img


def scroll(n=128):
    """A hanging scroll: aged paper between dark rollers, a dragon in ink winding up through
    clouds, a red seal in the corner."""
    S = 4 * n
    img = Image.new("RGB", (S, S), (222, 208, 176))
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, S, S * 0.06], fill=(40, 28, 20)); d.rectangle([0, S * 0.94, S, S], fill=(40, 28, 20))
    d.rectangle([0, S * 0.06, S * 0.08, S * 0.94], fill=(120, 96, 70)); d.rectangle([S * 0.92, S * 0.06, S, S * 0.94], fill=(120, 96, 70))
    ink = (34, 30, 30)
    for k in range(5):  # clouds: loose spirals
        cx, cy, r = S * (0.25 + 0.5 * ((k * 37) % 10) / 10), S * (0.2 + 0.15 * k), S * 0.07
        for j in range(3):
            d.arc([cx - r * (1 - j * 0.3), cy - r * (1 - j * 0.3), cx + r * (1 - j * 0.3), cy + r * (1 - j * 0.3)], 180, 450,
                  fill=(120, 110, 100), width=int(S * 0.008))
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
    w = colour((0.16, 0.36, 0.42)) * (0.75 + 0.35 * r1[..., None]) + colour((0.55, 0.8, 0.85)) * (0.25 * lines + 0.2 * streak)[..., None]
    return w


def main():
    shell, out = sys.argv[1], sys.argv[2]
    os.makedirs(out, exist_ok=True)
    roles = ROLES[shell]
    for role, draw in (("floor", floor), ("walk", walk), ("wall", wall), ("wood", wood), ("ceil", ceil), ("atlas", atlas),
                       ("scroll", scroll), ("water", water)):
        if role in roles:
            save(out, roles[role], draw())


if __name__ == "__main__":
    main()
