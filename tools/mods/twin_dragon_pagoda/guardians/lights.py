"""Pieces of light the guardians' effects are made of: lightning, sparks, dust, rings, flashes.

Each is put on a part `root` and moves by a motion of its own, a row a frame; `t` is the frame each row stands for.
"""

import math

import numpy as np

from pearl_file import Part, angles_of
from pearl_flight import smooth, unit
from pearl_pieces import LIGHT, band, byte, card, closing, dim, ease_out, hoop, pulse, span
from pearl_textures import light_at
from twin_lights import bloom, frame_of

HOT, YELLOW, VIOLET = (1.0, 0.98, 0.86), (1.0, 0.82, 0.26), (0.46, 0.38, 1.0)
DUST = (0.34, 0.33, 0.36)
WHITE = (1.0, 1.0, 1.0)
FACE = np.array([[0, 1, 0], [-1, 0, 0], [0, 0, 1.0]])       # a ring that lies flat, set across +x


def ribbon(part, points, halves, colours, size, sides=((0.0, 1.0, 0.0), (0.0, 0.0, 1.0))):
    """A strip of light along points, seen from every side: two through one another. size: how much larger along
    each axis the part is when it is shown, in which the strip has the breadths given. sides: the ways the two are
    broad, each one way or a row a point, for a line that turns round so far that it goes along one of them."""
    points = np.asarray(points, float) * size
    way = np.gradient(points, axis=0)
    for side in sides:
        rows = []
        for p, w, half, colour, s in zip(points, way, halves, colours, np.broadcast_to(side, points.shape)):
            across = s - unit(w) * (unit(w) @ s)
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


def across(way):
    """The angles of a part whose flat rings stand across a way."""
    return angles_of(frame_of(way) @ FACE)


def beam(root, name, start, goal, t, begin, lasts, wide, colour, core=WHITE):
    """A ray from a place that may move to one that does not: it shoots out, stands, and thins to nothing."""
    line = goal - start
    long = np.linalg.norm(line, axis=1)
    turns, near = np.empty((len(t), 3)), None
    for f in range(len(t)):
        near = angles_of(frame_of(line[f]), near)
        turns[f] = near
    out = ease_out((t - begin) / 5, 2.0) * (t > begin)
    thin = (1 - closing(begin + lasts * 0.5, begin + lasts, t)) * (1 + 0.10 * np.sin(t * 2.6)) * (t < begin + lasts)
    size = np.array([long.mean(), 1.0, 1.0])
    for k, (half, c, many) in enumerate(((wide * 2.6, dim(colour, 0.34), 5), (wide * 1.3, dim(colour, 0.8), 5),
                                         (wide * 0.5, core, 5))):
        part = root.add(Part(f"{name} {k}"))
        points = np.zeros((many, 3))
        points[:, 0] = np.linspace(0, 1, many)
        opens = np.linspace(0.75, 1.35, many)           # wider where it lands
        ribbon(part, points, half * opens, [c] * many, size)
        part.track = {"pos": start, "ang": turns, "scale": np.stack([long * out, thin, thin], axis=1)}


def motes(root, name, t, count, rng, place, colours, size=(1.0, 2.4), lasts=(18, 34), begins=(0, 30)):
    """Points of light, each on a way of its own: place(k, its own numbers, how far it has gone 0 to 1)."""
    for k in range(count):
        mote = root.add(Part(f"{name}{k}"))
        bloom(mote, "star" if k % 3 else "glow", 1.0, colours[k % len(colours)])
        begin, own = rng.uniform(*begins), rng.uniform(0, 1, 5)
        u = np.clip((t - begin) / rng.uniform(*lasts), 0, 1)
        big = rng.uniform(*size) * np.sin(math.pi * u) ** 0.7
        mote.track = {"pos": place(k, own, u), "scale": np.repeat(big[:, None], 3, axis=1)}


def plume(part, long, wide, colour):
    """A feather of light along the part's +x, its middle at the part's: two cards through one another."""
    for turn in ((0, 1, 2), (0, 2, 1)):
        flat = Part("card")
        card(flat, LIGHT, "tongue", (long, wide), byte(*colour))
        ids = [part.corner(tuple(p[i] for i in turn), (0, 1, 0), c) for p, _, c in flat.corners]
        for paint, face in flat.faces:
            part.face(paint, *((part, ids[i], uv) for _, i, uv in face))


def flown(at, way=None):
    """The angles, a row a frame, of a part that looks along its own path, or along `way`, a row a frame."""
    way = np.gradient(at, axis=0) if way is None else way
    turns, near = np.empty((len(at), 3)), np.zeros(3)
    for f, w in enumerate(way):
        if np.linalg.norm(w) > 1e-3:
            near = angles_of(frame_of(w), near)
        turns[f] = near
    return turns


def funnel(root, name, at, t, there, rings, colours, turns=9.0, wide=None):
    """A whirl of wind that stands: bands of light that go round. there: how much of it there is, a row a frame;
    rings: [(its height, its radius)] from the ground up; turns: how many degrees it goes round a frame, the
    lowest; wide: how much wider than that it is, a row a frame."""
    wide = np.ones(len(t)) if wide is None else wide
    for k, ((low, r), (high, s)) in enumerate(zip(rings, rings[1:])):
        part = root.add(Part(f"{name}{k}", at if np.ndim(at) == 1 else (0, 0, 0)))
        band(part, LIGHT, "streak", r, s, 18, 3 + k % 2, (byte(*colours[k % len(colours)]),
                                                         byte(*dim(colours[(k + 1) % len(colours)], 0.7))),
             y=(low, high))
        part.track = {"scale": np.stack([there * wide, 0.35 + 0.65 * there, there * wide], axis=1),
                      "ang": np.stack([0 * t, t * (turns - 1.1 * k) * 65536 / 360, 0 * t], axis=1)}
        if np.ndim(at) == 2:
            part.track["pos"] = at


def swish(root, name, path, t, begin, wide, colour, core=WHITE, stays=7):
    """What a blade or a fan leaves in the air: a strip along its path, a point a frame, which goes as it came."""
    for k in range(len(path) - 1):
        a, b = path[k], path[k + 1]
        long = np.linalg.norm(b - a)
        if long < 1e-3:
            continue
        part = root.add(Part(f"{name}{k}", tuple((a + b) / 2), angles_of(frame_of(b - a))))
        f, g = (k / (len(path) - 1)) ** 0.6, ((k + 1) / (len(path) - 1)) ** 0.6
        points = np.array([[-long * 0.54, 0, 0], [long * 0.54, 0, 0]])
        ribbon(part, points, [wide * f, wide * g], [dim(colour, 0.7)] * 2, np.ones(3))
        ribbon(part, points, [wide * 0.3 * f, wide * 0.3 * g], [core] * 2, np.ones(3))
        u = t - begin - k
        part.track = {"scale": np.repeat(((u >= 0) * (1 - closing(1, stays, u)))[:, None], 3, axis=1)}


def crescent(part, spread, thick, colour, core=WHITE, count=13):
    """A blade of wind, one unit large: an arc that goes to +x, thin at both ends. spread: how many degrees of a
    circle it is."""
    a = np.radians(np.linspace(-spread / 2, spread / 2, count))
    points = np.stack([np.cos(a) - 1, 0 * a, np.sin(a)], axis=1)
    thin = np.sin(np.linspace(0.04, math.pi - 0.04, count))
    for wide, tint in ((thick * 2.4, dim(colour, 0.45)), (thick, colour), (thick * 0.36, core)):
        ribbon(part, points, wide * thin, [dim(tint, 0.25 + 0.75 * e) for e in thin], np.ones(3))


def begun(first, last, seed):
    now = span(first, last)
    return Part("light"), last - first + 1, now - first, np.random.default_rng(seed)
