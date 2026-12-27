"""The light of the twin dragons' fight: what they breathe, the flash of a bite, the rings of a roar and
of a landing, the scales of a fallen one.

Each is one model with a motion of its own, a row a frame from the frame its command starts at, in the
dragon's own space (the ground under it is the origin, +z the way it faces). The battle's camera may
stand anywhere, so no piece is turned to it: a glow is three cards through one another, a stream has its
cards round its line. They use the Dragon Pearl's picture of lights.
"""

import math
import sys
from pathlib import Path

import numpy as np

PEARL = Path(__file__).resolve().parent.parent / "dragon_pearl"
if str(PEARL) not in sys.path:
    sys.path.insert(0, str(PEARL))
from pearl_file import Paint, Part, angles_of       # noqa: E402
from pearl_flight import smooth, unit       # noqa: E402
from pearl_pieces import LIGHT, byte, card, closing, degrees, dim, ease_out, hoop, pulse, span      # noqa: E402
from pearl_textures import light_at     # noqa: E402

FIRE = {"gold": ((1.0, 0.86, 0.50), (1.0, 0.50, 0.12), (0.80, 0.18, 0.04)),
        "silver": ((0.92, 0.97, 1.0), (0.42, 0.70, 1.0), (0.12, 0.28, 0.80)),      # hot, middle, last
        "mist": ((0.94, 1.0, 1.0), (0.52, 0.66, 0.90), (0.20, 0.26, 0.56))}     # Kiri-orochi's and its shades'
MOUTH, LANDS = np.array([0.0, 23.0, 25.5]), np.array([0.0, 4.0, 74.0])      # of the breath


def frame_of(way, up=(0.0, 1.0, 0.0)):
    """A turn that takes +x along `way`."""
    x = unit(way)
    z = unit(np.cross(x, up))
    return np.column_stack([x, np.cross(z, x), z])


def bloom(part, name, half, colour):
    """A light that looks the same from all sides: three cards through one another, a third of it each."""
    for turn in ((0, 1, 2), (2, 1, 0), (0, 2, 1)):
        flat = Part("card")
        card(flat, LIGHT, name, half, byte(*dim(colour, 0.6)))
        ids = [part.corner(tuple(p[i] for i in turn), (0, 1, 0), c) for p, _, c in flat.corners]
        for paint, face in flat.faces:
            part.face(paint, *((part, ids[i], uv) for _, i, uv in face))


def flame(part, colours, long, wide, sides=3):
    """Tongues round the part's +x, their roots at its middle."""
    hot, middle, _ = colours
    for k in range(sides):
        a = math.pi * k / sides
        for name, k_long, k_wide, colour in (("tongue", 1.0, 1.0, dim(middle, 0.62)),
                                             ("streak", 0.7, 0.5, dim(hot, 0.5))):
            flat = Part("card")
            card(flat, LIGHT, name, (long * k_long, wide * k_wide), byte(*colour))
            ids = [part.corner((p[0] + long * 0.6, p[1] * math.cos(a), p[1] * math.sin(a)), (0, 1, 0), c)
                   for p, _, c in flat.corners]
            for paint, face in flat.faces:
                part.face(paint, *((part, ids[i], uv) for _, i, uv in face))


def breath(tone, first, last):
    """A stream from the open mouth down to the ground before it: tongues that fly along it and grow, a bright
    core, two ribbons wound round it, sparks, and a ring where it lands."""
    frames, now = last - first + 1, span(first, last)
    t = now - first
    colours, rng = FIRE[tone], np.random.default_rng(71 if tone == "gold" else 72)
    root = Part("breath")
    line = LANDS - MOUTH
    far, turn = np.linalg.norm(line), frame_of(line)
    angles = angles_of(turn)
    out = frames - 14                                  # when the mouth closes on it

    heart = root.add(Part("heart", MOUTH))
    bloom(heart, "glow", 1.0, colours[1])
    bloom(heart, "star", 1.5, colours[0])
    big = 9.0 * smooth(0, 5, t) * (1 - smooth(out, out + 7, t)) * (1 + 0.10 * np.sin(t * 1.9))
    heart.track = {"scale": np.repeat(big[:, None], 3, axis=1),
                   "ang": np.stack([degrees(t * 7), degrees(t * 11), t * 0], axis=1)}

    core = root.add(Part("core", MOUTH, angles))
    for k in range(3):
        a = math.pi * k / 3
        rows = []
        for x, wide, fade in ((0.0, 0.10, 0.5), (0.35, 0.55, 0.55), (0.7, 0.85, 0.34), (1.0, 1.0, 0.0)):
            rows.append([(core, core.corner((x, s * wide * math.cos(a), s * wide * math.sin(a)), (0, 1, 0),
                                            byte(*dim(colours[1], fade))), uv)
                         for s, uv in ((-1, light_at("glow", 0.5, 0.0)), (0, light_at("glow", 0.5, 0.5)),
                                       (1, light_at("glow", 0.5, 1.0)))])
        for a_row, b_row in zip(rows, rows[1:]):
            for i in (0, 1):
                core.face(LIGHT, a_row[i], a_row[i + 1], b_row[i + 1])
                core.face(LIGHT, a_row[i], b_row[i + 1], b_row[i])
    long = far * ease_out(t / 9, 2.0) * (1 - closing(out + 2, out + 12, t))
    thick = 8.0 * smooth(0, 8, t) * (1 - smooth(out, out + 11, t)) * (1 + 0.08 * np.sin(t * 2.3))
    core.track = {"scale": np.stack([np.maximum(long, 0.0), thick, thick], axis=1)}

    # the tongues: each flies the line again and again, one after another
    every, count = 13, 13
    for k in range(count):
        p = root.add(Part(f"tongue{k}"))
        flame(p, colours, 1.0, 0.62)
        when = t - every * k / count
        lap = np.floor(when / every)
        s = when / every - lap
        on = (when >= 0) & (lap * every + every * k / count < out)
        grown = (2.6 + 11.5 * s ** 0.9) * np.sin(math.pi * np.clip(s * 0.92 + 0.08, 0, 1)) ** 0.6 * on
        grown = grown * (1 - smooth(out + 3, out + 12, t))
        side = rng.uniform(0, 2 * math.pi)
        stray = 5.0 * s ** 1.4
        at = MOUTH + line * (0.02 + 0.93 * s)[:, None]
        at = at + (turn[:, 1] * math.cos(side) + turn[:, 2] * math.sin(side)) * stray[:, None]
        spin = degrees(np.stack([rng.uniform(0, 360) + 160 * s, 0 * s, 0 * s], axis=1))
        rows = np.empty((frames, 3))
        near = None
        for f in range(frames):
            c, n = math.cos(spin[f, 0] / 65536 * 2 * math.pi), math.sin(spin[f, 0] / 65536 * 2 * math.pi)
            near = angles_of(turn @ np.array([[1, 0, 0], [0, c, -n], [0, n, c]]), near)
            rows[f] = near
        p.track = {"pos": at, "ang": rows, "scale": np.repeat(np.maximum(grown, 0.0)[:, None], 3, axis=1)}

    # two ribbons wound round the stream, that turn
    for b in range(2):
        ribbon = root.add(Part(f"ribbon{b}", MOUTH, angles))
        rows, steps = [], 26
        for i in range(steps + 1):
            x = i / steps
            a = 2 * math.pi * (1.9 * x + 0.5 * b)
            r, wide = 0.25 + 0.95 * x, 0.02 + 0.055 * x        # as wide as this along the stream: no folds
            shade = byte(*dim(colours[1], 0.9 * math.sin(math.pi * min(1.0, 0.1 + x * 0.9)) ** 0.7))
            rows.append([(ribbon, ribbon.corner((x + s * wide, r * math.cos(a), r * math.sin(a)), (0, 1, 0), shade),
                          light_at("glow", 0.5, 0.5 + 0.5 * s))
                         for s in (-1, 1)])
        for a_row, b_row in zip(rows, rows[1:]):
            ribbon.face(LIGHT, a_row[0], a_row[1], b_row[1])
            ribbon.face(LIGHT, a_row[0], b_row[1], b_row[0])
        near, turns = None, np.empty((frames, 3))
        for f in range(frames):
            a = -0.42 * t[f]
            c, n = math.cos(a), math.sin(a)
            near = angles_of(turn @ np.array([[1, 0, 0], [0, c, -n], [0, n, c]]), near)
            turns[f] = near
        ribbon.track = {"ang": turns, "scale": np.stack([np.maximum(long, 0) * 0.98, thick * 0.95, thick * 0.95],
                                                        axis=1)}

    for k in range(20):
        spark = root.add(Part(f"spark{k}"))
        bloom(spark, "star", 1.0, colours[k % 2])
        begin = rng.uniform(4, out - 4)
        u = np.clip((t - begin) / rng.uniform(11, 20), 0, 1)
        side, reach = rng.uniform(0, 2 * math.pi), rng.uniform(3, 11)
        at = MOUTH + line * (0.05 + u * rng.uniform(0.6, 1.0))[:, None]
        at = at + (turn[:, 1] * math.cos(side) + turn[:, 2] * math.sin(side)) * (reach * u)[:, None]
        at[:, 1] += (6 if tone == "gold" else -3) * u * u
        at[:, 1] = np.maximum(at[:, 1], 0.6)
        size = rng.uniform(1.2, 2.4) * np.sin(math.pi * u) ** 0.8
        spark.track = {"pos": at, "scale": np.repeat(size[:, None], 3, axis=1)}

    for k in range(3):
        begin = 8 + k * (out - 10) / 3
        wide = (15 + 4 * k) * ease_out((t - begin) / 16, 2.2) * (t > begin)
        hoop(root, f"ring{k}", (0.0, 0.6 + 0.1 * k, LANDS[2]), colours[1], wide,
             wide * (0.55 + 0.45 * closing(begin + 6, begin + 20, t)), sides=24, around=3)
    return [root], frames


def bite(tone, first, last):
    """Where the jaws close: three rows of claws of light, a glint and a small ring."""
    frames, now = last - first + 1, span(first, last)
    t, colours = now - first, FIRE[tone]
    at = np.array([0.0, 11.0, 47.0])
    root = Part("bite")
    for k, tilt in enumerate((68, -68, 90)):
        claw = root.add(Part(f"claw{k}", at + (0.0, 0.0, 0.5 * k)))
        for j in (-1, 0, 1):
            card(claw, LIGHT, "streak", (12.0 - 2.0 * abs(j), 1.5), byte(*dim(colours[1 if k < 2 else 0], 0.9)),
                 (0.0, 4.2 * j, 0.0))
        go, gone = ease_out((t - k) / 5) * (t > k), 1 - closing(6 + k, 13 + k, t)
        claw.track = {"ang": np.tile(degrees([0, 0, tilt]), (frames, 1)),
                      "scale": np.stack([go, go * gone, go], axis=1)}
    glint = root.add(Part("glint", at))
    bloom(glint, "star", 12.0, colours[0])
    bloom(glint, "glow", 9.0, colours[1])
    glint.track = {"scale": np.repeat(pulse(t, 0, 2, 10)[:, None], 3, axis=1)}
    wide = 13.0 * ease_out(t / 10)
    hoop(root, "ring", (0.0, 0.8, at[2]), colours[1], wide, wide * (0.6 + 0.4 * closing(5, 15, t)), sides=24)
    return [root], frames


def jaws(tone, first, last):
    """A maw of light round the one it bites from afar, in that one's space: a ring of fangs above and one
    below, which stand open, snap shut ten frames on, and break. The same from all sides, since that one may
    face any way."""
    frames, now = last - first + 1, span(first, last)
    t, colours = now - first, FIRE[tone]
    shut, count = 10, 9
    root = Part("jaws")
    open_, close = smooth(0, 6, t), smooth(shut - 4, shut, t)
    shown = open_ * (1 - closing(shut + 5, shut + 13, t))
    for down in (True, False):
        row = root.add(Part("upper" if down else "lower"))
        for k in range(count):
            a = 2 * math.pi * (k + (0.0 if down else 0.5)) / count
            outward = np.array([math.sin(a), 0.0, math.cos(a)])
            way = unit(np.array([0.0, -1.0 if down else 1.0, 0.0]) - 0.28 * outward)
            fang = row.add(Part(f"fang{k}", 9.5 * outward, angles_of(frame_of(way, outward))))
            for wide, long, colour in ((3.0, 9.5, dim(colours[1], 0.8)), (1.4, 8.0, dim(colours[0], 0.9))):
                flame(fang, (colour, colour, colour), long, wide, sides=2)
        away = 30.0 * (1 - open_) + 25.0 * (1 - close) * open_ + 17.0 * close
        high = 9.0 + (away - 4.0 if down else 4.0 - away)
        row.track = {"pos": np.stack([t * 0, high, t * 0], axis=1),
                     "ang": np.stack([t * 0, degrees(t * (1.4 if down else -1.4)), t * 0], axis=1),
                     "scale": np.repeat(np.maximum(shown, 0.0)[:, None], 3, axis=1)}
    glint = root.add(Part("glint", (0.0, 9.0, 0.0)))
    bloom(glint, "star", 17.0, colours[0])
    bloom(glint, "glow", 12.0, colours[1])
    glint.track = {"scale": np.repeat(pulse(t, shut - 1, 2, 12)[:, None], 3, axis=1)}
    wide = 24.0 * ease_out((t - shut) / 12) * (t > shut)
    hoop(root, "ring", (0.0, 0.8, 0.0), colours[1], wide, wide * (0.62 + 0.38 * closing(shut + 5, shut + 15, t)),
         sides=26)
    return [root], frames


def roar(tone, first, last):
    """Rings of sound from the raised head, a light in its mouth, and one over the ground."""
    frames, now = last - first + 1, span(first, last)
    t, colours = now - first, FIRE[tone]
    head = np.array([0.0, 47.0, 12.0])
    root = Part("roar")
    heart = root.add(Part("heart", head))
    bloom(heart, "glow", 1.0, colours[1])
    bloom(heart, "star", 1.6, colours[0])
    big = 9.0 * smooth(0, 6, t) * (1 - smooth(frames - 14, frames - 3, t)) * (1 + 0.14 * np.sin(t * 2.2))
    heart.track = {"scale": np.repeat(big[:, None], 3, axis=1)}
    quarter = np.array([[0, 1, 0], [-1, 0, 0], [0, 0, 1.0]])
    tilted = root.add(Part("tilted", head, angles_of(frame_of((0.0, 0.88, 0.47)) @ quarter)))
    for k in range(4):
        begin = 3 + 6 * k
        rise = tilted.add(Part(f"rise{k}"))
        u = np.clip((t - begin) / 20, 0, 1)
        wide = (3 + 27 * ease_out(u, 1.8)) * (t > begin) * (u < 1)
        hoop(rise, f"sound{k}", (0.0, 0.0, 0.0), dim(colours[k % 2], 0.8), wide,
             wide * (0.72 + 0.28 * closing(0.4, 1.0, u)), sides=26, around=4)
        rise.track = {"pos": np.stack([u * 0, 4 + 20 * u, u * 0], axis=1)}
    wide = 42 * ease_out((t - 2) / 26, 2.0) * (t > 2)
    hoop(root, "ground", (0.0, 0.6, 0.0), colours[1], wide, wide * (0.70 + 0.30 * closing(12, 30, t)), sides=34,
         around=5)
    return [root], frames


def landing(tone, first, last):
    """What it stirs when it comes down on its square: two rings and tufts of cloud that roll outward."""
    frames, now = last - first + 1, span(first, last)
    t, colours = now - first, FIRE[tone]
    rng = np.random.default_rng(73)
    root = Part("landing")
    for k, (reach, slow, colour) in enumerate(((36, 20, colours[1]), (24, 14, dim(colours[0], 0.7)))):
        wide = reach * ease_out((t - 2 * k) / slow, 2.2) * (t > 2 * k)
        hoop(root, f"ring{k}", (0.0, 0.5 + 0.1 * k, 0.0), colour, wide,
             wide * (0.64 + 0.36 * closing(slow * 0.5, slow * 1.2, t)), sides=30, around=4)
    for k in range(16):
        puff = root.add(Part(f"puff{k}"))
        bloom(puff, "glow", 1.0, (0.34, 0.36, 0.42))
        a = 2 * math.pi * (k + rng.uniform(-0.3, 0.3)) / 16
        out = 12 + rng.uniform(15, 24) * ease_out(t / 24, 2.0)
        size = rng.uniform(5, 8) * smooth(0, 4, t) * (1 - smooth(8, 24, t)) * (1 + 0.04 * t)
        puff.track = {"pos": np.stack([math.sin(a) * out, 2.0 + 0.16 * t, math.cos(a) * out], axis=1),
                      "scale": np.repeat(size[:, None], 3, axis=1)}
    return [root], frames


def passing(tone, first, last):
    """A fallen dragon goes as light: motes that leave the length of its body and rise, a glow over it."""
    frames, now = last - first + 1, span(first, last)
    t, colours = now - first, FIRE[tone]
    rng = np.random.default_rng(74)
    root = Part("passing")
    body = np.array([(9, 21), (5, 14), (-1, 8), (-7, 2), (-9, -6), (-2, -11), (8, -9), (14, -1), (19, 6), (26, 5),
                     (30, -3), (31, -12), (29, -21)], float)
    for k in range(48):
        mote = root.add(Part(f"mote{k}"))
        bloom(mote, "star" if k % 3 else "glow", 1.0, colours[k % 2])
        x, z = body[k % len(body)] + rng.uniform(-3, 3, 2)
        begin = rng.uniform(0, frames * 0.45)
        u = np.clip((t - begin) / (frames * rng.uniform(0.35, 0.5)), 0, 1)
        sway, phase = rng.uniform(1, 3), rng.uniform(0, 6)
        at = np.stack([x + sway * np.sin(u * 5 + phase), 3 + rng.uniform(24, 46) * u ** 1.3,
                       z + sway * np.cos(u * 4 + phase)],
                      axis=1)
        size = rng.uniform(1.8, 3.6) * np.sin(math.pi * u) ** 0.7
        mote.track = {"pos": at, "scale": np.repeat(size[:, None], 3, axis=1)}
    for k in range(5):
        glow = root.add(Part(f"glow{k}", (*body[k * 3][:1], 5.0, body[k * 3][1])))
        bloom(glow, "glow", 13.0, dim(colours[1], 0.7))
        glow.track = {"scale": np.repeat(pulse(t, 2 + 3 * k, 12, frames * 0.6)[:, None], 3, axis=1)}
    return [root], frames


def balm(tone, first, last):
    """Moonlight on the one it heals: a ring that draws in on it, motes that rise round it, a glow in the middle."""
    frames, now = last - first + 1, span(first, last)
    t, colours = now - first, FIRE[tone]
    rng = np.random.default_rng(75)
    root = Part("balm")
    for k in range(2):
        u = np.clip((t - 7 * k) / 26, 0, 1)
        wide = (30 - 19 * ease_out(u, 1.6)) * (t > 7 * k) * np.sin(math.pi * u) ** 0.4
        hoop(root, f"ring{k}", (0.0, 0.6 + 0.1 * k, 0.0), colours[k], wide, wide * 0.8, sides=30, around=4)
    for k in range(26):
        mote = root.add(Part(f"mote{k}"))
        bloom(mote, "star" if k % 3 else "glow", 1.0, dim(colours[k % 2], 0.9))
        begin, a = rng.uniform(4, frames * 0.5), 2 * math.pi * rng.uniform(0, 1)
        u = np.clip((t - begin) / (frames * 0.42), 0, 1)
        out = rng.uniform(9, 20) * (1 - 0.35 * u)
        at = np.stack([np.sin(a + 1.6 * u) * out, 2 + rng.uniform(22, 34) * u, np.cos(a + 1.6 * u) * out], axis=1)
        size = rng.uniform(1.6, 3.0) * np.sin(math.pi * u) ** 0.8
        mote.track = {"pos": at, "scale": np.repeat(size[:, None], 3, axis=1)}
    heart = root.add(Part("heart", (0.0, 16.0, 0.0)))
    bloom(heart, "glow", 17.0, dim(colours[1], 0.5))
    heart.track = {"scale": np.repeat(pulse(t, 10, 12, frames * 0.6)[:, None], 3, axis=1)}
    return [root], frames


PIECES = {"breath": breath, "bite": bite, "jaws": jaws, "roar": roar, "landing": landing, "passing": passing,
          "balm": balm}
