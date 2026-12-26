"""Pieces of light the guardians' effects are made of: lightning, sparks, dust, rings, flashes.

Each is put on a part `root` and moves by a motion of its own, a row a frame; `t` is the frame each row stands for.
"""

import math

import numpy as np

from pearl_file import Part, angles_of
from pearl_flight import smooth, unit
from pearl_pieces import LIGHT, byte, closing, dim, ease_out, hoop, pulse, span
from pearl_textures import light_at
from twin_lights import bloom, frame_of

HOT, YELLOW, VIOLET = (1.0, 0.98, 0.86), (1.0, 0.82, 0.26), (0.46, 0.38, 1.0)
DUST = (0.34, 0.33, 0.36)


def ribbon(part, points, halves, colours, size):
    """A strip of light along points, seen from every side: two through one another. size: how much larger along
    each axis the part is when it is shown, in which the strip has the breadths given."""
    points = np.asarray(points, float) * size
    way = np.gradient(points, axis=0)
    for side in ((0.0, 1.0, 0.0), (0.0, 0.0, 1.0)):
        rows = []
        for p, w, half, colour in zip(points, way, halves, colours):
            across = np.asarray(side) - unit(w) * (unit(w) @ np.asarray(side))
            across = unit(across) * half
            rows.append([(part, part.corner((p + across * s) / size, (0, 1, 0), byte(*colour)),
                          light_at("glow", 0.5, 0.5 + 0.5 * s)) for s in (-1, 1)])
        for a, b in zip(rows, rows[1:]):
            part.face(LIGHT, a[0], a[1], b[1])
            part.face(LIGHT, a[0], b[1], b[0])


def jagged(rng, steps, wild):
    """A line from 0 to 1 along x that is broken at every step."""
    points = np.zeros((steps + 1, 3))
    points[:, 0] = np.linspace(0, 1, steps + 1)
    points[1:-1, 0] += rng.uniform(-0.3, 0.3, steps - 1) / steps
    points[1:-1, 1:] = rng.uniform(-1, 1, (steps - 1, 2)) * wild
    points[1:-1, 1:] += 0.5 * np.roll(points[1:-1, 1:], 1, axis=0)
    return points


def bolt(root, name, start, goal, t, begin, lasts, wild, wide, rng, shapes=3, forks=3, steps=12,
         tints=(HOT, VIOLET)):
    """Lightning from a place to a place, which takes a new shape every other frame. wild: how far it strays,
    wide: how broad it is, both in the game's units. start and goal may be a row a frame."""
    start, goal = (np.broadcast_to(np.asarray(v, float), (len(t), 3)) for v in (start, goal))
    line = goal - start
    long = np.linalg.norm(line, axis=1)
    turns, near = np.empty((len(t), 3)), None
    for f in range(len(t)):
        near = angles_of(frame_of(line[f], (0.3, 0.2, 1.0)), near)
        turns[f] = near
    on = (t >= begin) & (t < begin + lasts)
    size = np.array([long[on].mean(), wild, wild])
    thin = 1 - closing(begin + lasts * 0.55, begin + lasts, t)
    for k in range(shapes):
        part = root.add(Part(f"{name} {k}"))
        main = jagged(rng, steps, 1.0)
        lines = [(main, 1.0)]
        for _ in range(forks):
            i = int(rng.integers(2, steps - 2))
            fork = jagged(rng, 4, 0.5) * (rng.uniform(0.12, 0.26), 1, 1)
            fork[:, 1:] += fork[:, :1] / fork[-1, 0] * rng.uniform(-3.4, 3.4, 2)
            lines.append((main[i] + fork, 0.55))
        for points, much in lines:
            ends = np.linspace(1.0, 1.0 if much == 1.0 else 0.15, len(points))
            ribbon(part, points, 3.0 * wide * much * ends, [dim(tints[1], 0.55 * e) for e in ends], size)
            ribbon(part, points, 0.8 * wide * much * ends, [dim(tints[0], e) for e in ends], size)
        own = on & ((np.floor((t - begin) / 2) % shapes) == k)
        part.track = {"pos": start, "ang": turns,
                      "scale": np.stack([long, wild * thin, wild * thin], axis=1) * own[:, None]}


def sparks(root, name, at, t, begin, count, reach, rng, up=1.0, size=(1.0, 2.2), lasts=(9, 18),
           tints=(HOT, YELLOW)):
    """Points of light thrown out of a place, which fall back."""
    for k in range(count):
        spark = root.add(Part(f"{name}{k}"))
        bloom(spark, "star", 1.0, tints[k % 2])
        a, far = 2 * math.pi * rng.uniform(0, 1), reach * rng.uniform(0.4, 1.0)
        high = reach * rng.uniform(0.35, 0.9) * up
        u = np.clip((t - begin) / rng.uniform(*lasts), 0, 1)
        go = 1 - (1 - u) ** 1.6
        where = np.stack([at[0] + math.sin(a) * far * go, np.maximum(at[1] + high * 4 * u * (1 - u) * 0.9, 0.4),
                          at[2] + math.cos(a) * far * go], axis=1)
        big = rng.uniform(*size) * np.where(u > 0, 1 - u, 0) ** 0.6 * (u < 1)
        spark.track = {"pos": where, "scale": np.repeat(big[:, None], 3, axis=1)}


def dust(root, name, at, t, begin, count, reach, size, rng, slow=22):
    for k in range(count):
        puff = root.add(Part(f"{name}{k}"))
        bloom(puff, "glow", 1.0, DUST)
        a = 2 * math.pi * (k + rng.uniform(-0.3, 0.3)) / count
        out = reach * (0.3 + rng.uniform(0.5, 0.9) * ease_out((t - begin) / slow, 2.0))
        big = size * rng.uniform(0.7, 1.2) * smooth(0, 4, t - begin) * (1 - smooth(slow * 0.35, slow, t - begin))
        puff.track = {"pos": np.stack([at[0] + math.sin(a) * out, 1.5 + 0.14 * np.maximum(t - begin, 0),
                                       at[2] + math.cos(a) * out], axis=1),
                      "scale": np.repeat(big[:, None], 3, axis=1)}


def wave(root, name, at, t, begin, reach, slow, colour, sides=28):
    wide = reach * ease_out((t - begin) / slow, 2.2) * (t > begin)
    hoop(root, name, at, colour, wide, wide * (0.62 + 0.38 * closing(begin + slow * 0.45, begin + slow * 1.15, t)),
         sides=sides, around=4)


def flash(root, name, at, t, begin, big, rise=2, fall=12, tints=(HOT, YELLOW)):
    heart = root.add(Part(name, at if np.ndim(at) == 1 else (0, 0, 0)))
    bloom(heart, "star", 1.5, tints[0])
    bloom(heart, "glow", 1.0, tints[1])
    heart.track = {"scale": np.repeat(big * pulse(t, begin, rise, fall)[:, None], 3, axis=1)}
    if np.ndim(at) == 2:
        heart.track["pos"] = at


def begun(first, last, seed):
    now = span(first, last)
    return Part("light"), last - first + 1, now - first, np.random.default_rng(seed)
