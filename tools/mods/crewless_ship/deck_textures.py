"""The pictures of the Long Night's deck (deck.py), all drawn from scratch with numpy and Pillow.

    python tools/mods/crewless_ship/deck_textures.py OUTDIR [NAME...]

Those with four channels have holes (a cut-out). Those that are added to what is behind them are black
where nothing is.
"""

import os
import sys

import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "twin_dragon_pagoda"))
from dungeon_textures import colour, fbm  # noqa: E402
from gate_hall_textures import grid, mix, smooth  # noqa: E402


def stretched(h, w, cells_y, cells_x, seed, octaves=4):
    """Noise that tiles, with its own number of cells each way: grain that runs one way."""
    out, amp, total = np.zeros((h, w)), 1.0, 0.0
    for o in range(octaves):
        rng = np.random.default_rng(seed + o)
        ny, nx = min(h, cells_y << o), min(w, cells_x << o)
        cells = rng.random((ny, nx))
        y, x = np.arange(h) * ny / h, np.arange(w) * nx / w
        y0, x0 = y.astype(int), x.astype(int)
        ty, tx = (y - y0)[:, None], (x - x0)[None, :]
        ty, tx = ty * ty * (3 - 2 * ty), tx * tx * (3 - 2 * tx)
        a, b = cells[y0 % ny], cells[(y0 + 1) % ny]
        top = a[:, x0 % nx] * (1 - tx) + a[:, (x0 + 1) % nx] * tx
        low = b[:, x0 % nx] * (1 - tx) + b[:, (x0 + 1) % nx] * tx
        out += amp * (top * (1 - ty) + low * ty)
        total += amp
        amp *= 0.55
    return out / total


def byte(a):
    return np.clip(a, 0, 1)


# --- wood ---------------------------------------------------------------------------------------------


def planks(n=256):
    """Four grey wet deck planks side by side, each its own along v: the deck takes one for each plank."""
    y, x = grid(n)
    k = np.floor(x * 4).astype(int)
    across = (x * 4) % 1.0
    out = np.zeros((n, n, 3))
    for i, base in enumerate(((0.50, 0.55, 0.54), (0.45, 0.50, 0.51), (0.54, 0.57, 0.54), (0.47, 0.52, 0.52))):
        grain = stretched(n, n, 3, 48, 100 + 7 * i)
        fine = stretched(n, n, 12, 128, 130 + 7 * i, 2)
        wet = smooth(0.48, 0.70, stretched(n, n, 3, 8, 160 + 7 * i))
        tone = 0.80 + 0.40 * grain + 0.16 * (fine - 0.5)
        one = colour(base) * tone[..., None]
        one = one * (1 - 0.20 * wet)[..., None] + colour((0.02, 0.05, 0.07)) * wet[..., None]
        for c in range(3):                                          # long checks in the wood
            rng = np.random.default_rng(190 + 11 * i + c)
            at, y0, long = rng.uniform(0.2, 0.8), rng.random(), rng.uniform(0.15, 0.4)
            line = smooth(0.030, 0.008, np.abs(across - at - 0.03 * np.sin(y * 19 + c))) * \
                smooth(long / 2, long / 4, np.abs((y - y0 + 0.5) % 1.0 - 0.5))
            one *= (1 - 0.40 * line)[..., None]
        out = np.where((k == i)[..., None], one, out)
    edge = np.minimum(across, 1 - across) * n / 4                   # in texels from the plank's side
    out *= (1 - 0.14 * smooth(9.0, 2.0, edge))[..., None]
    out += 0.07 * (smooth(1.6, 3.4, edge) * smooth(6.0, 3.6, edge) * (across < 0.5))[..., None]
    seam = smooth(3.0, 1.4, edge)
    out = mix(out, np.zeros((n, n, 3)) + colour((0.07, 0.08, 0.085)), seam)
    for at in (0.13, 0.63):                                         # the nail heads
        for side in (0.22, 0.78):
            d = np.hypot((across - side) * n / 4, (((y - at + 0.5) % 1.0) - 0.5) * n)
            out *= (1 - 0.55 * smooth(3.4, 2.0, d))[..., None]
            out += 0.12 * smooth(1.8, 0.6, np.hypot((across - side) * n / 4 + 1,
                                                    (((y - at + 0.5) % 1.0) - 0.5) * n + 1))[..., None]
    return byte(out)


def boards(n=256):
    """Weathered pale grey-green boards, upright, eight to the picture: the cabin's wall."""
    y, x = grid(n)
    k = np.floor(x * 8).astype(int)
    across = (x * 8) % 1.0
    tone = np.random.default_rng(300).uniform(0.86, 1.10, 8)[k]
    grain = stretched(n, n, 3, 64, 310)
    peel = smooth(0.55, 0.72, stretched(n, n, 6, 12, 320))          # where the old paint is gone
    green = colour((0.55, 0.69, 0.62)) * (tone * (0.82 + 0.36 * grain))[..., None]
    grey = colour((0.52, 0.55, 0.53)) * (0.70 + 0.55 * grain)[..., None]
    out = mix(green, grey, peel)
    run = smooth(0.52, 0.80, stretched(n, n, 2, 40, 330))
    out *= (1 - 0.24 * run)[..., None]
    edge = np.minimum(across, 1 - across) * n / 8
    out *= (1 - 0.55 * smooth(2.6, 0.8, edge))[..., None]
    out += 0.08 * (smooth(1.6, 3.0, edge) * smooth(5.0, 3.0, edge) * (across < 0.5))[..., None]
    for at in (0.07, 0.57):
        d = np.hypot((across - 0.5) * n / 8, (((y - at + 0.5) % 1.0) - 0.5) * n)
        out *= (1 - 0.5 * smooth(3.0, 1.6, d))[..., None]
    return byte(out)


def beam(n=128):
    """A heavy timber, its grain along v: posts, rails, frames."""
    grain = stretched(n, n, 3, 24, 400)
    fine = stretched(n, n, 12, 64, 410, 2)
    out = colour((0.38, 0.43, 0.40)) * (0.62 + 0.75 * grain + 0.20 * (fine - 0.5))[..., None]
    out *= (1 - 0.30 * smooth(0.62, 0.80, stretched(n, n, 2, 20, 420)))[..., None]
    return byte(out)


def hull(n=256):
    """The outside of her: broad strakes along u, tarred, with a green line of old weed."""
    y, x = grid(n)
    row = np.floor(y * 8).astype(int)
    up = (y * 8) % 1.0
    tone = np.random.default_rng(500).uniform(0.80, 1.12, 8)[row]
    grain = stretched(n, n, 64, 3, 510)
    out = colour((0.30, 0.37, 0.36)) * (tone * (0.70 + 0.60 * grain))[..., None]
    out *= (1 - 0.65 * smooth(0.14, 0.03, np.minimum(up, 1 - up)))[..., None]
    out += 0.07 * (smooth(0.08, 0.14, up) * smooth(0.26, 0.16, up))[..., None]
    joint = (x + np.random.default_rng(520).random(8)[row]) % 0.5
    out *= (1 - 0.6 * smooth(0.010, 0.003, joint))[..., None]
    return byte(out)


# --- metal and rope -----------------------------------------------------------------------------------


def brass(n=128):
    """Brass gone to verdigris, with runs of green down it and the metal showing at the high places."""
    a, b = fbm(n, 4, 5, 600), fbm(n, 8, 4, 610)
    run = smooth(0.45, 0.75, stretched(n, n, 3, 24, 620))
    out = mix(colour((0.22, 0.46, 0.40)) * (0.75 + 0.5 * b)[..., None],
              colour((0.45, 0.66, 0.56)) * np.ones((n, n, 1)), run * 0.8)
    out = mix(out, colour((0.58, 0.50, 0.28)) * (0.7 + 0.6 * b)[..., None], smooth(0.56, 0.68, a))
    return byte(out)


def iron(n=64):
    """Blue-black iron, a little pitted, with rust in places."""
    a, b = fbm(n, 6, 4, 700), fbm(n, 3, 3, 710)
    out = colour((0.17, 0.21, 0.27)) * (0.60 + 0.80 * a)[..., None]
    return byte(mix(out, colour((0.28, 0.20, 0.17)) * (0.7 + 0.6 * a)[..., None], smooth(0.58, 0.72, b)))


def rope(n=64):
    """Old rope: three strands laid round, along v."""
    y, x = grid(n)
    lay = (x * 3 + y * 4) % 1.0
    round_ = np.sqrt(np.clip(1 - (2 * lay - 1) ** 2, 0, 1))
    hair = stretched(n, n, 32, 32, 800, 2)
    out = colour((0.62, 0.60, 0.48)) * (0.30 + 0.70 * round_ + 0.30 * (hair - 0.5))[..., None]
    return byte(out)


def barrel(n=128):
    """Staves round (u) and three iron hoops up (v)."""
    y, x = grid(n)
    k = np.floor(x * 10).astype(int)
    across = (x * 10) % 1.0
    tone = np.random.default_rng(900).uniform(0.8, 1.15, 10)[k]
    grain = stretched(n, n, 3, 40, 910)
    out = colour((0.46, 0.44, 0.37)) * (tone * (0.72 + 0.56 * grain))[..., None]
    out *= (1 - 0.55 * smooth(0.12, 0.03, np.minimum(across, 1 - across)))[..., None]
    for at in (0.10, 0.50, 0.90):
        band = smooth(0.070, 0.050, np.abs(y - at))
        metal = colour((0.19, 0.25, 0.30)) * (1.0 + 2.0 * smooth(0.030, 0.0, np.abs(y - at + 0.025)))[..., None]
        out = mix(out, metal * np.ones((n, n, 1)), band)
    return byte(out)


def lid(n=64):
    """A barrel's head: boards in a ring."""
    y, x = grid(n)
    r = np.hypot(x + 0.5 / n - 0.5, y + 0.5 / n - 0.5) * 2
    grain = stretched(n, n, 24, 3, 920)
    out = colour((0.46, 0.45, 0.38)) * (0.72 + 0.56 * grain)[..., None]
    out *= (1 - 0.6 * smooth(0.05, 0.02, np.abs((x * 4) % 1.0 - 0.5) - 0.44))[..., None]
    out = mix(out, colour((0.20, 0.26, 0.31)) * np.ones((n, n, 1)), smooth(0.80, 0.84, r))
    return byte(out)


# --- cloth and net ------------------------------------------------------------------------------------


def sail(n=256):
    """Torn sailcloth, seamed, with holes and a ragged foot (cut-out)."""
    y, x = grid(n)
    cloth = colour((0.64, 0.73, 0.68)) * (0.72 + 0.45 * fbm(n, 4, 5, 1000))[..., None]
    cloth *= (1 - 0.22 * smooth(0.02, 0.005, np.abs((x * 6) % 1.0 - 0.5) - 0.47))[..., None]
    cloth *= (1 - 0.20 * smooth(0.55, 0.75, stretched(n, n, 2, 20, 1010)))[..., None]
    alpha = np.ones((n, n))
    rng = np.random.default_rng(1020)
    wob = fbm(n, 8, 4, 1030) - 0.5
    for _ in range(13):
        cy, cx, r = rng.uniform(0.15, 0.85), rng.random(), rng.uniform(0.02, 0.075)
        d = np.hypot((x - cx) / 1.0, (y - cy) / 1.5) + 0.07 * wob
        alpha = np.minimum(alpha, (d > r).astype(float))
        cloth *= (1 - 0.35 * smooth(r + 0.025, r, d))[..., None]
    teeth = stretched(n, n, 1, 14, 1040, 4)[0]
    foot = 0.58 + 0.75 * (teeth - 0.3)
    alpha = np.minimum(alpha, (y + 0.10 * wob < np.clip(foot, 0.45, 0.96)[None, :]).astype(float))
    return np.dstack([byte(cloth), alpha])


def shrouds(n=256):
    """A net of shrouds and ratlines (cut-out): upright ropes that meet at the top."""
    k = 2
    img = Image.new("L", (n * k, n * k), 0)
    d = ImageDraw.Draw(img)
    for i in range(5):
        foot, head = 0.04 + 0.23 * i, 0.40 + 0.05 * i
        d.line([(foot * n * k, n * k), (head * n * k, 0)], fill=255, width=5 * k)
    rng = np.random.default_rng(1100)
    for j in range(1, 16):
        t = j / 16                                      # up from the foot
        y = (1 - t) * n * k
        left = 0.04 + (0.40 - 0.04) * t
        right = 0.96 + (0.60 - 0.96) * t
        if rng.random() < 0.2:
            right -= (right - left) * rng.uniform(0.2, 0.6)         # one is broken and hangs
            d.line([(right * n * k, y), (right * n * k + 6 * k, y + 20 * k)], fill=255, width=2 * k)
        d.line([(left * n * k, y), ((left + right) / 2 * n * k, y + 3 * k), (right * n * k, y)], fill=255,
               width=3 * k)
    a = np.asarray(img.resize((n, n), Image.BOX)).astype(float) / 255
    out = colour((0.20, 0.24, 0.23)) * np.ones((n, n, 1))
    return np.dstack([byte(out), (a > 0.4).astype(float)])


# --- the cabin's door, windows and name ---------------------------------------------------------------


def door(n=256):
    """Two leaves of dark planks with iron straps, studs and two brass rings."""
    y, x = grid(n)
    k = np.floor(x * 10).astype(int)
    across = (x * 10) % 1.0
    tone = np.random.default_rng(1200).uniform(0.82, 1.15, 10)[k]
    grain = stretched(n, n, 3, 50, 1210)
    out = colour((0.30, 0.37, 0.33)) * (tone * (0.70 + 0.62 * grain))[..., None]
    out *= (1 - 0.55 * smooth(0.10, 0.03, np.minimum(across, 1 - across)))[..., None]
    out *= (1 - 0.8 * smooth(0.012, 0.004, np.abs(x - 0.5)))[..., None]
    for at in (0.14, 0.52, 0.88):
        band = smooth(0.036, 0.026, np.abs(y - at)) * (np.abs(x - 0.5) > 0.02)
        metal = colour((0.15, 0.19, 0.25)) * (1.0 + 1.3 * smooth(0.014, 0.0, np.abs(y - at + 0.014)))[..., None]
        out = mix(out, metal * np.ones((n, n, 1)), band)
        studs = smooth(0.016, 0.009, np.hypot((x * 12) % 1.0 / 12 - 1 / 24, y - at))
        out += 0.22 * (studs * band)[..., None]
    for cx in (0.41, 0.59):
        r = np.hypot(x - cx, y - 0.60)
        plate = smooth(0.030, 0.022, np.hypot(x - cx, y - 0.545))
        ring = smooth(0.016, 0.008, np.abs(r - 0.055))
        brassy = colour((0.62, 0.68, 0.45)) * (1.1 - 2.5 * (y - 0.60))[..., None]
        out = mix(out, byte(brassy) * np.ones((n, n, 1)), np.maximum(ring, plate))
    return byte(out)


def window(n=128):
    """A leaded window with a dim green-blue light behind it."""
    y, x = grid(n)
    y, x = y + 0.5 / n, x + 0.5 / n
    glow = np.exp(-(((x - 0.48) / 0.42) ** 2 + ((y - 0.66) / 0.45) ** 2))
    pane = colour((0.11, 0.38, 0.38)) * (1 - glow)[..., None] + colour((0.66, 0.96, 0.86)) * glow[..., None]
    pane = pane * (0.78 + 0.44 * fbm(n, 6, 4, 1300))[..., None]
    shade = smooth(0.17, 0.09, np.hypot((x - 0.66) / 1.0, (y - 0.56) / 1.3))     # something that stands inside
    shade = np.maximum(shade, smooth(0.12, 0.06, np.abs(x - 0.66)) * smooth(0.66, 0.72, y))
    pane *= (1 - 0.42 * shade)[..., None]
    u, v = ((x + y) * 4) % 1.0, ((x - y) * 4) % 1.0
    lead = smooth(0.085, 0.045, np.minimum(np.minimum(u, 1 - u), np.minimum(v, 1 - v)))
    bars = np.maximum(smooth(0.040, 0.028, np.abs(x - 0.5)), smooth(0.040, 0.028, np.abs(y - 0.45)))
    bars = np.maximum(bars, smooth(0.075, 0.055, np.minimum(np.minimum(x, 1 - x), np.minimum(y, 1 - y))))
    out = mix(pane, colour((0.04, 0.09, 0.10)) * np.ones((n, n, 1)), np.maximum(lead * 0.9, bars))
    return byte(out)


LETTERS = {     # strokes on a grid 4 wide and 6 high, y down
    "T": [[(0, 0), (4, 0)], [(2, 0), (2, 6)]], "H": [[(0, 0), (0, 6)], [(4, 0), (4, 6)], [(0, 3), (4, 3)]],
    "E": [[(4, 0), (0, 0), (0, 6), (4, 6)], [(0, 3), (3, 3)]], "L": [[(0, 0), (0, 6), (4, 6)]],
    "O": [[(1, 0), (3, 0), (4, 1), (4, 5), (3, 6), (1, 6), (0, 5), (0, 1), (1, 0)]],
    "N": [[(0, 6), (0, 0), (4, 6), (4, 0)]], "G": [[(4, 1), (3, 0), (1, 0), (0, 1), (0, 5), (1, 6), (3, 6),
                                                    (4, 5), (4, 3), (2, 3)]],
    "I": [[(1, 0), (3, 0)], [(2, 0), (2, 6)], [(1, 6), (3, 6)]],
}


def name(w=256, h=32):
    """Her name on a board: pale brass letters on dark wood."""
    k = 6
    img = Image.new("L", (w * k, h * k), 0)
    d = ImageDraw.Draw(img)
    text = "THE LONG NIGHT"
    step, space = 17.0, 9.0
    long = sum(space if c == " " else step for c in text) - 6
    x = (w - long) / 2
    for c in text:
        if c != " ":
            for stroke in LETTERS[c]:
                pts = [((x + px * 2.7) * k, (6.5 + py * 3.1) * k) for px, py in stroke]
                d.line(pts, fill=255, width=int(3.0 * k), joint="curve")
                for px, py in (pts[0], pts[-1]):
                    d.ellipse([px - 2 * k, py - 2 * k, px + 2 * k, py + 2 * k], fill=255)
        x += space if c == " " else step
    ink = np.asarray(img.resize((w, h), Image.LANCZOS)).astype(float) / 255
    wood = colour((0.11, 0.17, 0.18)) * (0.7 + 0.6 * stretched(h, w, 12, 3, 1400))[..., None]
    gold = colour((0.76, 0.86, 0.66)) * (0.8 + 0.4 * stretched(h, w, 8, 32, 1410))[..., None]
    out = mix(wood, gold, ink)
    y = (np.arange(h) + 0.5)[:, None]
    rim = ((np.abs(y - 2.0) < 1.0) | (np.abs(y - h + 2.0) < 1.0)) * np.ones((h, w))
    return byte(mix(out, colour((0.45, 0.62, 0.50)) * np.ones((h, w, 1)), rim))


# --- night, fog and light -----------------------------------------------------------------------------


def mottle(n=256):
    """What the sky is multiplied by: nearly white, with slow swells of thicker fog. Tiling."""
    shift = fbm(n, 3, 4, 1500)
    a = stretched(n, n, 4, 3, 1510, 5)
    out = 0.86 + 0.36 * (a - 0.5) + 0.16 * (shift - 0.5)
    return byte(np.repeat(out[..., None], 3, 2))


def fogsea(n=256):
    """The fog that lies below, seen from above: soft heaps with dim hollows between. Tiling."""
    y, x = np.mgrid[0:n, 0:n]
    bend = fbm(n, 4, 4, 1600) - 0.5
    a = fbm(n, 3, 6, 1610)
    a = a[(y + (bend * 40).astype(int)) % n, (x + (bend * 55).astype(int)) % n]
    t = smooth(0.30, 0.72, a)
    out = mix(colour((0.72, 0.77, 0.82)) * np.ones((n, n, 1)), colour((1.0, 1.0, 1.0)) * np.ones((n, n, 1)), t)
    return byte(out)


def drift(h=128, w=256):
    """A band of thin fog, tiling along u and fading out above and below; added to what is behind it."""
    a = stretched(h, w, 4, 4, 1700, 5)
    b = stretched(h, w, 8, 6, 1720, 4)
    y = (np.arange(h) + 0.5)[:, None] / h
    fall = smooth(0.0, 0.45, y) * smooth(1.0, 0.55, y)
    thin = smooth(0.30, 0.80, a) * (0.55 + 0.9 * (b - 0.3)) + 0.16
    out = byte(thin * fall)
    return np.repeat((out * 0.9)[..., None], 3, 2)


def halo(n=64):
    """A round glow; added to what is behind it."""
    y, x = grid(n)
    r = np.hypot(x + 0.5 / n - 0.5, y + 0.5 / n - 0.5) * 2
    return np.repeat((np.clip(1 - r, 0, 1) ** 2.0)[..., None], 3, 2)


def moon(n=128):
    """The moon through fog: a soft-edged pale disc with faint seas."""
    y, x = grid(n)
    r = np.hypot(x + 0.5 / n - 0.5, y + 0.5 / n - 0.5) * 2
    seas = smooth(0.45, 0.65, fbm(n, 3, 5, 1800))
    disc = smooth(0.96, 0.70, r)
    out = colour((0.86, 0.95, 0.93)) * (disc * (1.0 - 0.20 * seas))[..., None]
    return byte(out)


PICTURES = {
    "white": lambda: np.ones((8, 8, 3)), "planks": planks, "boards": boards, "beam": beam, "hull": hull,
    "brass": brass, "iron": iron, "rope": rope, "barrel": barrel, "lid": lid, "sail": sail, "shrouds": shrouds,
    "door": door, "window": window, "name": name, "mottle": mottle, "fogsea": fogsea, "drift": drift,
    "halo": halo, "moon": moon,
}


def write(out, names=None):
    os.makedirs(out, exist_ok=True)
    for one in names or PICTURES:
        dots = (np.clip(PICTURES[one](), 0, 1) * 255 + 0.5).astype(np.uint8)
        Image.fromarray(dots, "RGBA" if dots.shape[2] == 4 else "RGB").save(os.path.join(out, one + ".png"))


if __name__ == "__main__":
    write(sys.argv[1], sys.argv[2:])
