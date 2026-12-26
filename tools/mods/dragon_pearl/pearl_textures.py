"""The Dragon Pearl's pictures, drawn from nothing with numpy and Pillow.

    python pearl_textures.py OUT_DIR        writes each picture as a .png, to look at

Colours are for the bodies (gold and silver scales, pale belly plates, a mane of flame, the
pearl's own skin) and for the night, whose corners have none. Light is grey (I8): the strips'
corners give it its colour, so one glow serves gold, silver and pearl. The drawer multiplies a
light picture by itself (its grey is its alpha too), so `light` stores the square root and the
fall-off comes out as it was drawn.
"""

import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

from pearl_file import Picture

GOLD, SILVER = "gold", "silver"


def colour(*rgb):
    return np.array(rgb, float)


def smooth(edge0, edge1, x):
    t = np.clip((np.asarray(x, float) - edge0) / (edge1 - edge0), 0, 1)
    return t * t * (3 - 2 * t)


def mix(a, b, t):
    t = np.asarray(t, float)[..., None]
    return a * (1 - t) + b * t


def grid(h, w):
    """(y, x) of every texel's middle, 0 to 1."""
    y, x = np.mgrid[0:h, 0:w]
    return (y + 0.5) / h, (x + 0.5) / w


def noise(h, w, rows, columns, seed, octaves=4):
    """Soft noise that tiles, 0 to 1."""
    y, x = grid(h, w)
    total, weight, out = 0.0, 1.0, np.zeros((h, w))
    for k in range(octaves):
        r, c = rows << k, columns << k
        table = np.random.default_rng(seed + 101 * k).random((r, c))
        fy, fx = y * r, x * c
        iy, ix = np.floor(fy).astype(int), np.floor(fx).astype(int)
        ty, tx = fy - iy, fx - ix
        ty, tx = ty * ty * (3 - 2 * ty), tx * tx * (3 - 2 * tx)
        a, b = table[iy % r, ix % c], table[iy % r, (ix + 1) % c]
        d, e = table[(iy + 1) % r, ix % c], table[(iy + 1) % r, (ix + 1) % c]
        out += weight * ((a * (1 - tx) + b * tx) * (1 - ty) + (d * (1 - tx) + e * tx) * ty)
        total += weight
        weight *= 0.5
    return out / total


def opaque(rgb, form="cmpr", mipmaps=False):
    out = np.empty(rgb.shape[:2] + (4,), np.uint8)
    out[..., :3] = np.clip(np.rint(rgb * 255), 0, 255)
    out[..., 3] = 255
    return Picture(out, form, mipmaps)


def light(strength, form="i8", mipmaps=False):
    """Plain light, `strength` 0 to 1 as it should add up on the screen."""
    v = np.clip(np.rint(np.sqrt(np.clip(strength, 0, 1)) * 255), 0, 255).astype(np.uint8)
    return Picture(np.repeat(v[..., None], 4, axis=2), form, mipmaps)


# --- the dragons' bodies ---------------------------------------------------------------------------

TONES = {
    # back, flank, belly, the edge of a scale, the gap under it
    GOLD: dict(back=colour(0.90, 0.52, 0.12), flank=colour(1.0, 0.82, 0.36), belly=colour(1.0, 0.93, 0.70),
               edge=colour(1.0, 0.97, 0.76), gap=colour(0.30, 0.12, 0.03), skin=colour(1.0, 0.78, 0.32),
               root=colour(0.55, 0.08, 0.05), flame=colour(0.98, 0.40, 0.08), tip=colour(1.0, 0.86, 0.42),
               horn=colour(1.0, 0.94, 0.76), ring=colour(0.60, 0.38, 0.18), glare=colour(0.45, 0.92, 1.0)),
    SILVER: dict(back=colour(0.56, 0.60, 0.70), flank=colour(0.87, 0.88, 0.91), belly=colour(0.97, 0.97, 0.98),
                 edge=colour(1.0, 1.0, 1.0), gap=colour(0.13, 0.15, 0.24), skin=colour(0.85, 0.87, 0.91),
                 root=colour(0.08, 0.13, 0.42), flame=colour(0.22, 0.44, 0.90), tip=colour(0.80, 0.92, 1.0),
                 horn=colour(0.93, 0.95, 1.0), ring=colour(0.38, 0.42, 0.56), glare=colour(1.0, 0.72, 0.20)),
}
SCALED = 0.74       # how much of the half round the body the scales cover; the rest is belly plates


def body_skin(tone, n=128):
    """Half the way round a dragon, u from its back to its belly, and a stretch along it that
    tiles, v toward the tail: scales that lap toward the tail, then the belly's broad plates."""
    c = TONES[tone]
    y, x = grid(n, n)
    across = 5 / SCALED         # scales across the half
    rows = 8
    out = np.zeros((n, n, 3)) + c["gap"]
    tint = np.random.default_rng(71).uniform(0.86, 1.08, (rows, 16))
    for row in range(rows + 1, -4, -1):         # the ones toward the head lie on top
        u = x * across + 0.5 * (row % 2)
        column = np.floor(u).astype(int)
        cu = u - column - 0.5
        v = y * rows - row
        r = np.hypot(cu * 1.08, np.clip(v - 0.85, 0, None) * 0.52)      # straight sides, a round tip
        inside = (v > 0) & (r < 0.5) & (v < 2.0)
        depth = np.clip(v / 1.8, 0, 1)
        base = mix(c["back"], c["flank"], smooth(0.05, 0.62, x))
        lit = 0.50 + 0.55 * depth + 0.16 * np.clip(1 - np.abs(cu) * 6, 0, 1) * depth
        face = base * (lit * tint[row % rows, column % 16])[..., None]
        face = mix(face, c["edge"] * mix(c["back"], c["flank"], np.full((n, n), 0.8)) ** 0.25,
                   0.75 * smooth(0.33, 0.43, r) * smooth(0.8, 1.5, v))
        out = np.where(inside[..., None], mix(face, np.broadcast_to(c["gap"], face.shape), smooth(0.43, 0.5, r)), out)
    plates = 5
    pv = (y * plates + 0.10 * np.cos((x - 1) / (1 - SCALED) * math.pi)) % 1
    plate = c["belly"] * (0.62 + 0.42 * smooth(0.0, 0.55, pv) * (1 - 0.5 * smooth(0.8, 1.0, pv)))[..., None]
    plate = mix(plate, np.broadcast_to(c["gap"], plate.shape) * 1.4,
                0.85 * (smooth(0.90, 0.97, pv) + smooth(0.06, 0.0, pv)))
    out = np.where((x > SCALED + 0.02)[..., None], plate, out)
    seam = np.clip(1 - np.abs(x - SCALED - 0.015) * n / 2.2, 0, 1)
    return mix(out, np.broadcast_to(c["gap"], out.shape), 0.9 * seam)


# places in the dragons' picture for everything that is not body, in texels: left, top, width, height
SIZE = (256, 128)
PLACES = {"skin": (128, 0, 64, 64), "mane": (192, 0, 64, 64), "horn": (128, 64, 64, 32),
          "fin": (192, 64, 64, 64), "mouth": (128, 96, 32, 32), "claw": (160, 96, 32, 16), "eye": (160, 112, 32, 16)}


def spot(place, u, v):
    """The picture's (u, v) for a point 0 to 1 across one of its places, clear of the edges."""
    x, y, w, h = PLACES[place]
    return ((x + 1.5 + np.clip(u, 0, 1) * (w - 3)) / SIZE[0], (y + 1.5 + np.clip(v, 0, 1) * (h - 3)) / SIZE[1])


def dragon_picture(tone):
    c = TONES[tone]
    w, h = SIZE
    out = np.zeros((h, w, 3))
    out[:, :128] = body_skin(tone)

    def put(name, picture):
        x, y, pw, ph = PLACES[name]
        out[y:y + ph, x:x + pw] = picture

    # the face: small round scales that fade to a smooth muzzle (u back to front, v top to bottom)
    y, x = grid(64, 64)
    cells = np.stack([(x * 11 + 0.5 * (np.floor(y * 9) % 2)) % 1 - 0.5, (y * 9) % 1 - 0.5])
    r = np.hypot(*cells)
    bump = 1.12 - 0.50 * smooth(0.25, 0.62, r)
    rough = mix(np.ones((64, 64, 3)), np.ones((64, 64, 3)) * bump[..., None], 1 - 0.8 * smooth(0.45, 0.9, x))
    skin = mix(c["back"], c["skin"], smooth(0.0, 0.45, y)) * rough
    put("skin", skin * (0.92 + 0.16 * noise(64, 64, 6, 6, 91))[..., None])
    # a lock of the mane, v from its root to its tip
    streak = 0.72 + 0.5 * noise(64, 64, 2, 12, 92, 3) * (0.6 + 0.4 * np.cos((x - 0.5) * 2 * math.pi * 3) ** 2)
    lock = mix(np.broadcast_to(c["root"], (64, 64, 3)), np.broadcast_to(c["flame"], (64, 64, 3)),
               smooth(0.0, 0.45, y))
    lock = mix(lock, np.broadcast_to(c["tip"], (64, 64, 3)), smooth(0.45, 1.0, y))
    put("mane", lock * streak[..., None])
    # horn: rings round it, u from its root to its tip
    y, x = grid(32, 64)
    rings = 0.5 + 0.5 * np.cos(x * 2 * math.pi * 9)
    horn = mix(np.broadcast_to(c["ring"], (32, 64, 3)), np.broadcast_to(c["horn"], (32, 64, 3)), smooth(0.0, 0.55, x))
    put("horn", horn * (0.80 + 0.22 * rings * (1 - 0.7 * x))[..., None])
    # the fin on its back: rays from the root (v 0) to the edge (v 1)
    y, x = grid(64, 64)
    rays = 0.5 + 0.5 * np.cos(x * 2 * math.pi * 5)
    fin = mix(np.broadcast_to(c["root"], (64, 64, 3)), np.broadcast_to(c["flame"], (64, 64, 3)), smooth(0.0, 0.5, y))
    fin = mix(fin, np.broadcast_to(c["tip"], (64, 64, 3)), smooth(0.45, 0.95, y))
    put("fin", fin * (0.70 + 0.38 * rays)[..., None])
    y, x = grid(32, 32)
    put("mouth", mix(np.broadcast_to(colour(0.50, 0.05, 0.05), (32, 32, 3)),
                     np.broadcast_to(colour(0.95, 0.35, 0.22), (32, 32, 3)),
                     smooth(0, 1, x)) * (0.85 + 0.3 * noise(32, 32, 5, 5, 93))[..., None])
    y, x = grid(16, 32)
    put("claw", mix(np.broadcast_to(c["ring"], (16, 32, 3)), np.broadcast_to(colour(1.0, 0.98, 0.90), (16, 32, 3)),
                    smooth(0, 0.6, x)))
    # an eye, seen from before it: a slit, a burning iris, a dark rim
    px, py = x * 2 - 1, y * 2 - 1
    r = np.hypot(px, py)
    iris = mix(np.broadcast_to(c["glare"] * 0.3 + 0.7, (16, 32, 3)), np.broadcast_to(c["glare"], (16, 32, 3)),
               smooth(0.1, 0.6, r))
    iris = mix(iris, np.broadcast_to(c["gap"], (16, 32, 3)), smooth(0.78, 0.95, r))
    put("eye", mix(iris, np.broadcast_to(c["gap"] * 0.3, (16, 32, 3)),
                   smooth(1.2, 0.8, np.hypot(px / 0.13, py / 0.62))))
    return opaque(out, mipmaps=True)


def shade_picture(warm, n=64):
    """What the camera sees of the light by the way a face turns: right is +x, up is the top.
    Half grey leaves a colour as it is. A key light high on the left, blue night from below,
    a thin rim of moonlight."""
    y, x = grid(n, n)
    nx, ny = x * 2 - 1, 1 - y * 2
    r = np.hypot(nx, ny)
    away = np.where(r > 0.995, 0.995 / np.maximum(r, 1e-6), 1.0)
    nx, ny = nx * away, ny * away
    nz = np.sqrt(np.clip(1 - nx * nx - ny * ny, 0, 1))
    key = np.clip(nx * -0.42 + ny * 0.66 + nz * 0.62, 0, 1)
    half = np.array([-0.24, 0.40, 0.885])
    gleam = np.clip(nx * half[0] + ny * half[1] + nz * half[2], 0, 1) ** 30
    rim = smooth(0.72, 1.0, np.hypot(nx, ny)) * smooth(-0.6, 0.7, nx * 0.75 + ny * 0.55)
    low = colour(0.29, 0.23, 0.24) if warm else colour(0.235, 0.25, 0.32)
    high = colour(0.56, 0.54, 0.46) if warm else colour(0.54, 0.55, 0.56)
    out = low + high * (key ** 1.15)[..., None]
    out = out + colour(0.55, 0.50, 0.38 if warm else 0.55) * gleam[..., None]
    out = out + (colour(0.30, 0.34, 0.62) if warm else colour(0.26, 0.36, 0.60)) * rim[..., None] * 0.8
    return opaque(out, "rgb565")


# --- light -----------------------------------------------------------------------------------------


def supersampled(h, w, draw, k=4):
    """A grey picture drawn k times as large with Pillow, 0 to 1."""
    img = Image.new("L", (w * k, h * k), 0)
    draw(ImageDraw.Draw(img), w * k, h * k)
    return np.asarray(img.resize((w, h), Image.LANCZOS), float) / 255


def bloom(strength, sigma, amount):
    """The same light with a soft spill round it."""
    img = Image.fromarray(np.clip(strength * 255, 0, 255).astype(np.uint8), "L")
    img = img.filter(ImageFilter.GaussianBlur(sigma))
    return np.clip(strength + amount * np.asarray(img, float) / 255, 0, 1)


def glow(n=64):
    """A round glow, nothing at its edge."""
    y, x = grid(n, n)
    r = np.hypot(x * 2 - 1, y * 2 - 1)
    return np.clip(1 - r, 0, 1) ** 2.4


def star(n=64):
    """A glint with four points."""
    y, x = grid(n, n)
    x, y = np.abs(x * 2 - 1), np.abs(y * 2 - 1)
    ray = np.exp(-(y / (0.012 + 0.085 * (1 - x) ** 2)) ** 1.2) * np.clip(1 - x, 0, 1) ** 1.6
    other = np.exp(-(x / (0.012 + 0.085 * (1 - y) ** 2)) ** 1.2) * np.clip(1 - y, 0, 1) ** 1.6
    return np.clip(np.maximum(ray, other) + 0.85 * np.clip(1 - np.hypot(x, y) * 1.9, 0, 1) ** 2, 0, 1)


def wave(h=32, w=128):
    """The crest of a ring of light, unrolled: v 0 its outer edge, sharp; it trails off inward. Tiles in u."""
    y, x = grid(h, w)
    crest = np.where(y < 0.26, smooth(0.04, 0.26, y), np.clip(1 - (y - 0.26) / 0.70, 0, 1) ** 2.6)
    streaks = 0.45 + 0.75 * noise(h, w, 1, 16, 81, 2) * noise(1, w, 1, 9, 82, 3)
    return np.clip(crest * np.where(y < 0.32, 1.0, 1.0 - (1.0 - streaks) * smooth(0.32, 0.55, y)), 0, 1)


def streak(h=32, w=64):
    """A comet: its head at the right, its tail thinning to the left."""
    y, x = grid(h, w)
    y = np.abs(y * 2 - 1)
    thick = 0.04 + 0.66 * np.clip(x / 0.86, 0, 1) ** 1.7 * np.sqrt(np.clip((1 - x) / 0.14, 0, 1))
    return np.clip(np.exp(-(y / np.maximum(thick * 0.55, 1e-3)) ** 1.6) * smooth(0.0, 0.75, x) * smooth(1.0, 0.94, x),
                   0, 1)


def tongue(h=32, w=64):
    """A flame, its root at the left, licking to a curled tip at the right, brighter at its edge."""
    y, x = grid(h, w)
    middle = 0.50 + 0.24 * np.sin(x * 5.2 - 0.9) * x ** 0.8
    half = 0.27 * np.clip((x + 0.02) / 0.18, 0, 1) ** 0.7 * np.clip(1 - x, 0, 1) ** 0.75
    d = np.abs(y - middle) / np.maximum(half, 1e-3)
    inside = smooth(1.12, 0.72, d)
    edge = np.exp(-((d - 0.72) / 0.26) ** 2)
    return np.clip((0.42 * inside + 0.62 * edge) * smooth(0.0, 0.22, x) * (1 - 0.35 * x) * smooth(1.0, 0.92, x), 0, 1)


# places in the picture of lights, in texels; what tiles along u takes the whole width
LIGHT_SIZE = (128, 128)
LIGHTS = {"glow": (0, 0, 64, 64), "star": (64, 0, 64, 64), "wave": (0, 64, 128, 32), "streak": (0, 96, 64, 32),
          "tongue": (64, 96, 64, 32)}


def lights():
    out = np.zeros((LIGHT_SIZE[1], LIGHT_SIZE[0]))
    for name, made in (("glow", glow()), ("star", star()), ("wave", wave()), ("streak", streak()),
                       ("tongue", tongue())):
        x, y, w, h = LIGHTS[name]
        out[y:y + h, x:x + w] = made
    return light(out)


def light_at(name, u, v, places=None, size=LIGHT_SIZE):
    """The (u, v) for a point 0 to 1 across one of the lights, half a texel clear of its edges;
    along the ones that tile, u runs on past 1."""
    x, y, w, h = (places or LIGHTS)[name]
    across = (x + 0.5 + u * (w - 1)) / size[0] if w < size[0] else u
    return across, (y + 0.5 + v * (h - 1)) / size[1]


def aura(n=32):
    """The light round a body: across u from its middle to nothing, along v faint tongues."""
    y, x = grid(n, n)
    return light(np.clip(1 - x, 0, 1) ** 1.8 * (0.78 + 0.35 * noise(n, n, 4, 2, 94, 3)))


# --- the sigil -------------------------------------------------------------------------------------


def sigil_dragon(d, w, h):
    """A dragon in lines of light along a strip, its tail at the left, its head at the right."""
    n = 320
    t = np.arange(n) / (n - 1)
    x = w * (0.02 + 0.835 * t)
    swing = (0.09 + 0.145 * np.clip(t * 2.5, 0, 1)) * np.sin(2 * math.pi * 3.0 * t ** 0.92 + 2.6)
    y = h * (0.535 + swing * np.clip((1.02 - t) * 7, 0.15, 1))
    pts = np.stack([x, y], 1)
    way = np.gradient(pts, axis=0)
    way /= np.linalg.norm(way, axis=1)[:, None]
    side = np.stack([way[:, 1], -way[:, 0]], 1)         # up, to its back
    full = np.sin(np.clip(t * 1.25 + 0.02, 0, 1) * math.pi / 2) ** 1.4
    r = h * (0.012 + 0.118 * full * (1 - 0.30 * smooth(0.72, 1.0, t)))

    def tup(a):
        return [tuple(q) for q in np.asarray(a)]

    def line(points, value, width):
        d.line(tup(points), fill=int(value * 255), width=max(1, int(round(width))), joint="curve")

    fine = h * 0.011
    for i in range(10, n - 24, 6):                      # the fins down its back
        a, b = pts[i] + side[i] * r[i], pts[min(i + 7, n - 1)] + side[min(i + 7, n - 1)] * r[min(i + 7, n - 1)]
        tip = a + side[i] * r[i] * 0.95 - way[i] * r[i] * 0.9
        d.polygon(tup([a, tip, b]), fill=95)
        line([a, tip, b], 0.95, fine)
    for at, back in ((0.36, -1), (0.40, 1), (0.70, -1), (0.745, 1)):       # legs, each with its claws
        i = int(at * n)
        s, f, k = side[i] * back, way[i], h * 0.105
        knee = pts[i] + s * k * 1.35 - f * k * 0.55
        foot = knee + f * k * 1.05 + s * k * 0.45
        line([pts[i] + s * r[i] * 0.6, knee, foot], 0.45, k * 0.62)
        for off in (-0.32, 0.32):
            q = np.array([-f[1], f[0]]) * k * off
            line([pts[i] + s * r[i] + q, knee + q * 0.7, foot + q * 0.5], 0.9, fine)
        for spread in (-0.9, -0.3, 0.3, 0.9):
            c, z = math.cos(spread), math.sin(spread)
            line([foot, foot + (f * c + s * z) * k * 0.95], 1.0, fine * 1.7)
    d.polygon(tup(np.concatenate([pts + side * r[:, None], (pts - side * r[:, None])[::-1]])), fill=46)
    for i in range(6, n - 4, 5):                        # scales in three rows, and the belly's plates
        for row, off in enumerate((0.62, 0.14, -0.30)):
            j = min(i + (3 if row == 1 else 0), n - 1)
            c, q = pts[j] + side[j] * r[j] * off, r[j] * 0.34
            turn = math.degrees(math.atan2(way[j][1], way[j][0]))
            d.arc([c[0] - q, c[1] - q, c[0] + q, c[1] + q], turn + 95, turn + 265, fill=185,
                  width=max(1, int(round(fine))))
        line([pts[i] - side[i] * r[i] * 0.60, pts[i] - side[i] * r[i] - way[i] * r[i] * 0.14], 0.62, fine)
    line(pts + side * r[:, None], 1.0, fine * 1.5)
    line(pts - side * r[:, None], 1.0, fine * 1.5)
    line(pts - side * r[:, None] * 0.58, 0.55, fine)

    # the head: k its size, f ahead of the neck, s up
    k, o, f = h * 0.205, pts[-1], np.array([1.0, 0.06])
    up = np.array([f[1], -f[0]])

    def at(a, b):
        return o + f * a * k + up * b * k

    def smooth_line(points, value, width, fill=None):
        q = np.array([at(*p) for p in points])
        s_ = np.linspace(0, len(q) - 1, 10 * len(q))
        i = np.clip(s_.astype(int), 0, len(q) - 2)
        u = (s_ - i)[:, None]
        g = np.gradient(q, axis=0)
        c = ((2 * u ** 3 - 3 * u ** 2 + 1) * q[i] + (u ** 3 - 2 * u ** 2 + u) * g[i]
             + (3 * u ** 2 - 2 * u ** 3) * q[i + 1] + (u ** 3 - u ** 2) * g[i + 1])
        if fill is not None:
            d.polygon(tup(c), fill=int(fill * 255))
        line(c, value, width)

    for j in range(6):                                  # the mane, blown back
        b = 0.75 - 0.27 * j
        smooth_line([(-0.05, b), (-0.8, b * 1.25 + 0.1), (-1.6 - 0.16 * (j % 3), b * 1.7 - 0.25 + 0.28 * (j % 2))],
                    0.8, fine * 1.6)
    smooth_line([(0.25, 0.72), (-0.35, 1.25), (-1.15, 1.42), (-1.75, 1.95)], 1.0, fine * 2.6)      # antlers
    smooth_line([(-0.55, 1.32), (-0.75, 1.75), (-1.05, 2.05)], 1.0, fine * 2.0)
    smooth_line([(-0.05, 0.05), (0.05, 0.62), (0.45, 0.84), (0.85, 0.62), (1.30, 0.40), (1.75, 0.50), (2.02, 0.30),
                 (1.98, 0.02),
                 (1.5, 0.0), (1.05, -0.12), (0.72, -0.30)], 1.0, fine * 1.8, fill=0.25)
    smooth_line([(0.72, -0.30), (1.1, -0.45), (1.55, -0.50), (1.70, -0.66), (1.25, -0.82), (0.55, -0.78),
                 (0.0, -0.45), (-0.05, 0.05)],
                1.0, fine * 1.8, fill=0.25)
    for a in (1.15, 1.45, 1.75):
        line([at(a, 0.0), at(a + 0.05, -0.22)], 1.0, fine * 1.4)
    smooth_line([(0.95, -0.38), (1.5, -0.30), (1.95, -0.42), (2.2, -0.22)], 0.8, fine * 1.4)        # its tongue
    smooth_line([(1.85, 0.34), (2.2, 0.75), (2.0, 1.25), (1.5, 1.35), (1.35, 1.05)], 0.95, fine * 1.2)     # whiskers
    smooth_line([(1.80, 0.02), (2.3, -0.35), (2.5, -0.95), (2.1, -1.35), (1.75, -1.1)], 0.95, fine * 1.2)
    smooth_line([(0.45, -0.85), (0.35, -1.25), (-0.1, -1.5)], 0.85, fine * 1.4)
    c = at(0.78, 0.33)
    q = k * 0.17
    d.ellipse([c[0] - q, c[1] - q, c[0] + q, c[1] + q], fill=255)
    d.ellipse([c[0] - q * 0.4, c[1] - q * 0.4, c[0] + q * 0.4, c[1] + q * 0.4], fill=0)


def sigil_cloud(d, w, h, count=6):
    """A border of cloud heads between two lines, the same over again."""
    fine = h * 0.045
    for y in (0.06, 0.94):
        d.line([(0, h * y), (w, h * y)], fill=235, width=int(fine * 1.6))
    step = w / count
    for i in range(-1, count + 1):
        for k, (dx, y, r, start, end) in enumerate(((0.25, 0.60, 0.26, 150, 430), (0.62, 0.52, 0.19, 120, 400),
                                                    (0.86, 0.66, 0.13, 160, 420))):
            cx, cy = (i + dx) * step, h * y
            for shrink in (1.0, 0.55):
                q = h * r * shrink
                d.arc([cx - q, cy - q, cx + q, cy + q], start, end if shrink == 1.0 else start + 230,
                      fill=230 if shrink == 1.0 else 170,
                      width=max(1, int(fine)))
        d.arc([(i + 0.30) * step, h * 0.62, (i + 1.10) * step, h * 1.00], 185, 355, fill=150, width=max(1, int(fine)))


def sigil_fret(d, w, h, count=12):
    """The square key pattern between two lines."""
    fine = max(1, int(h * 0.075))
    for y in (0.08, 0.92):
        d.line([(0, h * y), (w, h * y)], fill=220, width=fine)
    step = w / count
    for i in range(count):
        x, q = i * step, step / 8
        key = [(0.6, 0.74), (0.6, 0.26), (7.0, 0.26), (7.0, 0.74), (2.8, 0.74), (2.8, 0.48), (4.9, 0.48)]
        d.line([(x + a * q, h * b) for a, b in key], fill=240, width=fine)


def sigil_heart(d, w, h):
    """The middle of the sigil: the pearl, a curl in it, seven flames round it, in a ring."""
    c, fine = w / 2, w * 0.012
    for r, value in ((0.478, 235), (0.445, 130)):
        q = w * r
        d.ellipse([c - q, c - q, c + q, c + q], outline=value, width=max(1, int(fine * 1.3)))
    for k in range(7):
        a = 2 * math.pi * k / 7 - math.pi / 2
        for off, value in ((0.0, 240), (0.24, 150)):
            pts = []
            for i in range(25):
                t = i / 24
                r = w * (0.19 + 0.215 * t)
                b = a + off + 0.62 * t * t - 0.12 * math.sin(t * 7)
                pts.append((c + r * math.cos(b), c + r * math.sin(b)))
            d.line(pts, fill=value, width=max(1, int(fine * 1.2)), joint="curve")
    q = w * 0.17
    d.ellipse([c - q, c - q, c + q, c + q], outline=255, width=max(1, int(fine * 1.8)))
    for turn in (0.0, math.pi):
        pts = [(c + w * 0.15 * t * math.cos(turn + 4.4 * t), c + w * 0.15 * t * math.sin(turn + 4.4 * t))
               for t in np.linspace(0.04, 1, 30)]
        d.line(pts, fill=225, width=max(1, int(fine * 1.5)), joint="curve")


def curtain(n=64):
    """Light that stands up from the sigil's rim: v 0 its top, nothing, to 1 the ground; tiles in u."""
    y, x = grid(n, n)
    rays = np.clip(0.30 + 1.15 * noise(1, n, 1, 8, 61, 3) ** 1.6 + 0.10 * np.cos(2 * math.pi * 12 * x), 0, 1.2)
    reach = 0.35 + 0.65 * noise(1, n, 1, 6, 62, 2)
    return np.clip(rays * np.clip((y - 1 + reach) / reach, 0, 1) ** 2.0 * smooth(1.0, 0.90, y), 0, 1)


SIGIL_SIZE = (256, 256)
SIGIL = {"front": (0, 0, 256, 64), "back": (0, 64, 256, 64), "cloud": (0, 128, 256, 32), "fret": (0, 160, 256, 24),
         "heart": (0, 192, 64, 64), "curtain": (64, 192, 64, 64), "glow": (128, 192, 64, 64),
         "star": (192, 192, 64, 64)}


def sigil():
    out = np.zeros((SIGIL_SIZE[1], SIGIL_SIZE[0]))
    dragon = bloom(supersampled(64, 512, sigil_dragon), 1.6, 0.55)
    made = {"front": dragon[:, 256:], "back": dragon[:, :256],
            "cloud": bloom(supersampled(32, 256, sigil_cloud), 1.2, 0.35),
            "fret": bloom(supersampled(24, 256, sigil_fret), 1.0, 0.3),
            "heart": bloom(supersampled(64, 64, sigil_heart), 1.2, 0.5),
            "curtain": curtain(), "glow": glow(), "star": star()}
    for name, some in made.items():
        x, y, w, h = SIGIL[name]
        out[y:y + h, x:x + w] = some
    return light(out)


# --- the pearl -------------------------------------------------------------------------------------


def pearl_skin(n=128):
    """The pearl's nacre: cream that turns rose, blue and gold in slow curls; u goes once round."""
    y, x = grid(n, n)
    curl = 0.55 * (noise(n, n, 3, 3, 41) - 0.5)
    a = noise(n, n, 3, 2, 42) + curl
    b = 0.5 + 0.5 * np.cos(2 * math.pi * (2.0 * y + 1.0 * x + 2.2 * a))
    base = mix(np.broadcast_to(colour(0.80, 0.84, 0.98), (n, n, 3)),
               np.broadcast_to(colour(1.0, 0.97, 0.90), (n, n, 3)), b)
    base = mix(base, np.broadcast_to(colour(1.0, 0.80, 0.82), (n, n, 3)),
               0.55 * smooth(0.55, 0.8, noise(n, n, 4, 3, 43)))
    base = mix(base, np.broadcast_to(colour(0.62, 0.86, 0.98), (n, n, 3)),
               0.55 * smooth(0.55, 0.8, noise(n, n, 4, 3, 44)))
    veins = np.exp(-((b - 0.5) / 0.10) ** 2) * noise(n, n, 6, 4, 45)
    return opaque(np.clip(mix(base, np.broadcast_to(colour(1.0, 0.90, 0.62), (n, n, 3)), 0.8 * veins), 0, 1),
                  mipmaps=True)


def pearl_shade(n=64):
    """The light on the pearl as the camera sees it: a window of light high on the left, a deep
    blue foot, and a rim where gold and silver light come round from behind."""
    y, x = grid(n, n)
    nx, ny = x * 2 - 1, 1 - y * 2
    r = np.minimum(np.hypot(nx, ny), 1.0)
    nz = np.sqrt(np.clip(1 - r * r, 0, 1))
    key = np.clip(nx * -0.42 + ny * 0.62 + nz * 0.66, 0, 1)
    out = mix(np.broadcast_to(colour(0.13, 0.15, 0.36), (n, n, 3)),
              np.broadcast_to(colour(0.52, 0.50, 0.47), (n, n, 3)), smooth(0.0, 1.0, key))
    window = np.exp(-(((nx + 0.38) / 0.15) ** 2 + ((ny - 0.44) / 0.11) ** 2))
    small = np.exp(-(((nx - 0.36) / 0.13) ** 2 + ((ny + 0.50) / 0.07) ** 2))
    rim = smooth(0.66, 0.99, r)
    out = out + colour(0.55, 0.55, 0.52)[None, None] * window[..., None]
    out = out + colour(0.14, 0.18, 0.28)[None, None] * small[..., None]
    out = out + (rim * smooth(-0.3, 0.9, -nx))[..., None] * colour(0.46, 0.28, 0.05)
    out = out + (rim * smooth(-0.3, 0.9, nx))[..., None] * colour(0.08, 0.24, 0.50)
    return opaque(out, "rgb565")


# --- the night, and what falls ----------------------------------------------------------------------


def blur_round(img, sigma):
    """A blur that runs on over the left and right edges. A plain one takes what is past an edge for
    more of the same, and a picture that tiles in u then shows a cut where it meets itself."""
    (w, h), pad = img.size, int(4 * sigma) + 1
    wide = Image.new(img.mode, (w + 2 * pad, h))
    for x in (pad - w, pad, pad + w):
        wide.paste(img, (x, 0))
    return wide.filter(ImageFilter.GaussianBlur(sigma)).crop((pad, 0, pad + w, h))


def night_clouds(h=64, w=256, k=4):
    """Banks of cloud heads with lit edges and curls, light that is added to the sky's own blue.
    v 0 is 30 degrees up, 1 the horizon; tiles in u."""
    rng = np.random.default_rng(51)
    out = np.zeros((h * k, w * k))
    y = grid(h * k, w * k)[0]
    # the far one first
    for bank, (foot, tall, count) in enumerate(((0.40, 0.17, 9), (0.60, 0.19, 8), (0.82, 0.22, 7))):
        heads = []
        for i in range(count):
            x, size = (i + rng.uniform(-0.25, 0.25)) / count, tall * rng.uniform(0.62, 1.05)
            heads.append((x, foot - size * 0.45, size))
            heads.append((x + 0.42 / count, foot + size * 0.10, size * 0.62))
        mask, curls = Image.new("L", (w * k, h * k), 0), Image.new("L", (w * k, h * k), 0)
        d, c = ImageDraw.Draw(mask), ImageDraw.Draw(curls)
        d.rectangle([0, (foot + 0.03) * h * k, w * k, h * k], fill=255)
        for x, top, size in heads:
            for turn in (-1, 0, 1):
                cx, cy, q = (x + turn) * w * k, top * h * k, size * h * k
                d.ellipse([cx - q, cy - q, cx + q, cy + q], fill=255)
                line = []
                for t in np.linspace(0, 1, 34):         # a curl from the head's edge to its middle
                    a, far = 0.7 * math.pi + 2.9 * math.pi * t, q * (0.80 - 0.62 * t)
                    line.append((cx + far * math.cos(a), cy + far * math.sin(a)))
                c.line(line, fill=255, width=max(1, int(k * 0.9)), joint="curve")
        inside = np.asarray(mask, float) / 255
        soft = np.asarray(blur_round(mask, k * 2.6), float) / 255
        edge = np.clip(2 - 2 * soft, 0, 1) ** 1.5
        curl = np.asarray(blur_round(curls, k * 0.45), float) / 255
        near = 0.55 + 0.225 * bank
        body = near * (0.10 + 0.55 * edge + 0.16 * curl * smooth(1.0, 0.85, soft))
        out = np.where(inside > 0.5, body, out)
    out *= smooth(1.0, 0.72, y) * smooth(0.0, 0.08, y)
    img = Image.fromarray(np.clip(out * 255, 0, 255).astype(np.uint8), "L").resize((w, h), Image.BOX)
    strength = np.asarray(img, float) / 255
    tint = np.stack([np.interp(30 * (1 - grid(h, w)[0][:, 0]), (0, 5, 11, 20, 30), v)
                     for v in ((0.0, 0.44, 0.42, 0.34, 0.26), (0.0, 0.36, 0.42, 0.44, 0.38),
                               (0.0, 0.46, 0.62, 0.74, 0.72))], axis=1)
    out = strength[..., None] * tint[:, None]
    # the format has 32 steps of red and blue and 64 of green: a woven threshold hides them
    weave = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16 - 0.47
    out += np.tile(weave, (h // 4, w // 4))[..., None] * colour(1 / 31, 1 / 63, 1 / 31) * (out > 0.004)
    return opaque(np.clip(out, 0, 1), "rgb565")


def ripples(n=128):
    """The lake's skin: thin crests of light that cross; tiles both ways."""
    y, x = grid(n, n)
    bend = 1.5 * (noise(n, n, 3, 2, 31, 3) - 0.5)
    a = np.abs(((y * 7 + bend + 0.7 * noise(n, n, 5, 3, 32, 3)) % 1) * 2 - 1)
    b = np.abs(((y * 5 - bend + 0.8 * noise(n, n, 4, 4, 33, 3) + 0.4) % 1) * 2 - 1)
    lines = np.exp(-(a / 0.10) ** 2) * noise(n, n, 6, 4, 34, 2) ** 1.6
    lines = lines + 0.7 * np.exp(-(b / 0.12) ** 2) * noise(n, n, 5, 5, 35, 2) ** 1.6
    return opaque(np.clip(0.05 + 0.95 * lines, 0, 1)[..., None] * colour(0.42, 0.62, 1.0), mipmaps=True)


# The night's own blue by the height over the horizon, in degrees, and the lake's under it.
SKY = ((0, (0.098, 0.165, 0.360)), (3, (0.078, 0.138, 0.325)), (8, (0.054, 0.104, 0.268)),
       (16, (0.036, 0.073, 0.207)), (28, (0.024, 0.049, 0.152)), (45, (0.016, 0.033, 0.110)),
       (65, (0.011, 0.023, 0.080)), (90, (0.008, 0.017, 0.062)))
LAKE = (0.008, 0.020, 0.074)
SKY_ROWS, SKY_HEIGHT = 60, 64       # of the picture's rows the first are sky, the last the lake
MIST = ((0, 0.18), (22, 0.21), (50, 0.38), (80, 0.62), (110, 0.86), (150, 1.0))     # by the distance


def warmed(rgb, u):
    """The blue, brighter and warmer past the enemies (u 0), where the dragons come from."""
    ahead = np.maximum(0.0, np.cos(2 * math.pi * u))[..., None] ** 2
    return rgb * (0.82 + 0.35 * ahead) + colour(0.55, 0.15, 0.0) * ahead * rgb


def sky_v(up):
    """Where the picture has the sky `up` degrees over the horizon: most of it is near that."""
    return ((up / 90) ** 0.6 * (SKY_ROWS - 1) + 0.5) / SKY_HEIGHT


def night_sky(w=32):
    """u once round the sky, v up from the horizon; the last rows are the lake's dark. In 8 bits a
    colour, since a dark slope shows its steps in fewer."""
    y, x = grid(SKY_HEIGHT, w)
    up = 90 * np.clip(np.arange(SKY_HEIGHT) / (SKY_ROWS - 1), 0, 1) ** (1 / 0.6)
    rgb = np.stack([np.interp(up, [r[0] for r in SKY], [r[1][i] for r in SKY]) for i in range(3)], axis=1)
    out = warmed(np.repeat(rgb[:, None], w, axis=1), x)
    out[SKY_ROWS + 1:] = LAKE
    return opaque(out, "rgba8")


def lake_mist(h=32, w=32):
    """The horizon's blue over the lake, thicker the farther: u round it, v from its middle out."""
    y, x = grid(h, w)
    out = opaque(warmed(np.broadcast_to(colour(*SKY[0][1]), (h, w, 3)), x), "rgba8")
    out.rgba[..., 3] = np.rint(255 * np.interp(y * MIST[-1][0], *zip(*MIST)))
    return out


def far_star(n=16):
    y, x = grid(n, n)
    r = np.hypot(x - 0.5, y - 0.5) * 2
    return light(np.clip(np.exp(-(r / 0.30) ** 2) + 0.28 * np.clip(1 - r, 0, 1) ** 2 - 0.004, 0, 1))


def scale_skin(n=32):
    """A shed scale, v from its root to its round edge; its corners make it gold or silver."""
    y, x = grid(n, n)
    ribs = 0.12 * np.cos((x - 0.5) * 2 * math.pi * 5) * (1 - y)
    lit = 0.55 + 0.40 * y + ribs + 0.25 * np.exp(-((y - 0.86) / 0.07) ** 2)
    return opaque(np.repeat(np.clip(lit, 0, 1)[..., None], 3, axis=2), "rgb565")


def pictures():
    return {
        "dp_gold": dragon_picture(GOLD),
        "dp_silver": dragon_picture(SILVER),
        "dp_gold_shade": shade_picture(True),
        "dp_silver_shade": shade_picture(False),
        "dp_aura": aura(),
        "dp_lights": lights(),
        "dp_sigil": sigil(),
        "dp_pearl": pearl_skin(),
        "dp_pearl_shade": pearl_shade(),
        "dp_clouds": night_clouds(),
        "dp_ripples": ripples(),
        "dp_scale": scale_skin(),
        "dp_sky": night_sky(),
        "dp_mist": lake_mist(),
        "dp_star": far_star(),
    }


def save(picture, path):
    """As a .png, over black where it is see-through."""
    ground = Image.new("RGBA", picture.rgba.shape[1::-1], (0, 0, 0, 255))
    see_through = picture.form in ("rgba8", "rgb5a3", "ia8")
    seen = Image.fromarray(picture.rgba if see_through
                           else np.dstack([picture.rgba[..., :3], np.full(picture.rgba.shape[:2], 255, np.uint8)]))
    Image.alpha_composite(ground, seen).convert("RGB").save(path)


def main():
    out = Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=True)
    for name, picture in pictures().items():
        save(picture, out / f"{name}.png")
        high, wide = picture.rgba.shape[:2]
        print(f"{name}: {wide} x {high} {picture.form}, {len(picture.image())} bytes")


if __name__ == "__main__":
    main()
