"""Ikazuchi's light: lightning, the glow of his drums, the dust of his steps.

As the twins' (twin_lights.py): each is one model with a motion of its own, a row a frame from the frame its
command starts at, in his own space or, for what falls on another, in that one's. Where a light sits on him it
follows the point of his body through the motion it is shown with (ikazuchi_moves.where).
"""

import math

import numpy as np

import ikazuchi_moves as moves
from bones import Rig
from ikazuchi_body import CLUB, club_axis, drum_places, joints
from pearl_file import Part, angles_of
from pearl_flight import smooth, unit
from pearl_pieces import LIGHT, byte, closing, degrees, dim, ease_out, hoop, pulse, span
from pearl_textures import light_at
from twin_lights import bloom, flame, frame_of

HOT, YELLOW, VIOLET = (1.0, 0.98, 0.86), (1.0, 0.82, 0.26), (0.46, 0.38, 1.0)
DUST = (0.34, 0.33, 0.36)
PARTY = 74.0            # how far ahead of him the party's line is
UNDER = [(-38.0, 78.0), (-13.0, 72.0), (12.0, 76.0), (37.0, 71.0)]      # where thunder falls along it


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


def bolt(root, name, start, goal, t, begin, lasts, wild, wide, rng, shapes=3, forks=3, steps=12):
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
            ribbon(part, points, 3.0 * wide * much * ends, [dim(VIOLET, 0.55 * e) for e in ends], size)
            ribbon(part, points, 0.8 * wide * much * ends, [dim(HOT, e) for e in ends], size)
        own = on & ((np.floor((t - begin) / 2) % shapes) == k)
        part.track = {"pos": start, "ang": turns,
                      "scale": np.stack([long, wild * thin, wild * thin], axis=1) * own[:, None]}


def sparks(root, name, at, t, begin, count, reach, rng, up=1.0, size=(1.0, 2.2), lasts=(9, 18)):
    """Points of light thrown out of a place, which fall back."""
    for k in range(count):
        spark = root.add(Part(f"{name}{k}"))
        bloom(spark, "star", 1.0, (HOT, YELLOW)[k % 2])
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


def flash(root, name, at, t, begin, big, rise=2, fall=12):
    heart = root.add(Part(name, at if np.ndim(at) == 1 else (0, 0, 0)))
    bloom(heart, "star", 1.5, HOT)
    bloom(heart, "glow", 1.0, YELLOW)
    heart.track = {"scale": np.repeat(big * pulse(t, begin, rise, fall)[:, None], 3, axis=1)}
    if np.ndim(at) == 2:
        heart.track["pos"] = at


def begun(first, last, seed):
    now = span(first, last)
    return Part("light"), last - first + 1, now - first, np.random.default_rng(seed)


def club_points():
    at, way = club_axis()
    return np.array([at + way * CLUB["long"], at + way * (CLUB["grip"] + 5.0)])


# --- what he does ---------------------------------------------------------------------------------

def arrival(first, last):
    """He comes down with a bolt out of the storm."""
    root, frames, t, rng = begun(first, last, 81)
    bolt(root, "bolt", (6.0, 150.0, -20.0), (0.0, 0.0, 0.0), t, 0, 13, 7.0, 1.5, rng, forks=4, steps=16)
    flash(root, "flash", np.array([0.0, 3.0, 0.0]), t, 1, 26.0, 2, 14)
    wave(root, "ring a", (0.0, 0.5, 0.0), t, 2, 40, 22, YELLOW)
    wave(root, "ring b", (0.0, 0.6, 0.0), t, 6, 27, 18, dim(VIOLET, 0.9))
    dust(root, "puff", (0, 0, 0), t, 3, 14, 26, 7.0, rng, 28)
    sparks(root, "spark", (0.0, 2.0, 0.0), t, 2, 14, 26, rng)
    return [root], frames


def swing(first, last):
    """The way his club has gone, and the blow at its end."""
    root, frames, t, rng = begun(first, last, 82)
    path = moves.where(Rig(joints()), "club", "handR", club_points())
    begin, end = 22, moves.CLUB_LANDS + 1
    for k, f in enumerate(range(begin, end)):
        a, b = path[f], path[f + 1]
        middle = (a.mean(0) + b.mean(0)) / 2
        part = root.add(Part(f"trail{k}", middle))
        bright = 0.25 + 0.75 * (k + 1) / (end - begin)
        ids = [part.corner(p - middle, (0, 1, 0), byte(*dim(c, bright)))
               for p, c in ((a[0], YELLOW), (a[1], dim(VIOLET, 0.3)), (b[1], dim(VIOLET, 0.3)), (b[0], YELLOW))]
        uv = [light_at("glow", 0.5, v) for v in (0.42, 0.98, 0.98, 0.42)]
        for tri in ((0, 1, 2), (0, 2, 3), (2, 1, 0), (3, 2, 0)):
            part.face(LIGHT, *((part, ids[i], uv[i]) for i in tri))
        shown = ((t + first) >= f + 1) * (1 - closing(f + 4, f + 8, (t + first)))
        part.track = {"scale": np.repeat(shown[:, None], 3, axis=1)}
    at = path[moves.CLUB_LANDS][0] + (0.0, 1.0, 1.5)
    hits = moves.CLUB_LANDS - first
    flash(root, "flash", at, t, hits, 11.0, 1, 9)
    sparks(root, "spark", at, t, hits, 12, 15, rng)
    wave(root, "ring", (at[0], 0.6, at[2]), t, hits, 17, 14, YELLOW)
    return [root], frames


def stamps(first, last):
    """His two stamps: the ground answers under the foot."""
    root, frames, t, rng = begun(first, last, 83)
    for k, (when, side) in enumerate(zip(moves.STAMPS, (1, -1))):
        at = (8.8 * side, 0.5, 1.5)
        begin = when - first
        wave(root, f"ring a{k}", at, t, begin, 30, 18, YELLOW)
        wave(root, f"ring b{k}", (at[0], 0.6, at[2]), t, begin + 4, 19, 14, dim(VIOLET, 0.9))
        dust(root, f"puff{k} ", at, t, begin, 9, 17, 5.0, rng)
        sparks(root, f"spark{k} ", at, t, begin, 7, 15, rng)
    return [root], frames


def drumming(first, last):
    """The drums on his back beat one after another, faster and faster, and lightning goes from one to the next."""
    root, frames, t, rng = begun(first, last, 84)
    path = moves.where(Rig(joints()), "roll", "ring", np.array(drum_places()) - (0.0, 0.0, 2.6))
    path = path[np.minimum(np.arange(first, last + 1), len(path) - 1)]
    beats, when, every, k = [], 2.0, 5.0, 0
    while when < frames - 12:
        beats.append((when, k % 7))
        when, every, k = when + every, max(1.6, every * 0.86), k + 1
    for d in range(7):
        heart = root.add(Part(f"drum{d}"))
        bloom(heart, "glow", 1.0, YELLOW)
        bloom(heart, "star", 1.7, HOT)
        big = np.max([7.0 * pulse(t, b, 1, 7) for b, own in beats if own == d], axis=0)
        heart.track = {"pos": path[:, d], "scale": np.repeat(big[:, None], 3, axis=1)}
    for i in (2, 5, 9, 13, 17):
        if i + 1 < len(beats):
            (b, d), (_, e) = beats[i], beats[i + 1]
            bolt(root, f"arc{i}", path[:, d], path[:, e], t, b, 6, 1.8, 0.42, rng, shapes=2, forks=1, steps=7)
    crown = path[:, 3] + (0.0, 5.0, 0.0)
    bolt(root, "crown a", path[:, 1], crown, t, frames - 26, 14, 2.4, 0.5, rng, shapes=2, forks=2, steps=8)
    bolt(root, "crown b", path[:, 5], crown, t, frames - 24, 14, 2.4, 0.5, rng, shapes=2, forks=2, steps=8)
    flash(root, "flash", crown, t, frames - 26, 15.0, 8, 14)
    for k in range(2):                  # what gathers to him over the ground
        u = np.clip((t - 6 - 14 * k) / 26, 0, 1)
        wide = (40 - 28 * ease_out(u, 1.5)) * (u > 0) * np.sin(math.pi * u) ** 0.4
        hoop(root, f"gather{k}", (0.0, 0.5 + 0.1 * k, 0.0), YELLOW if k else VIOLET, wide, wide * 0.8, sides=28,
             around=4)
    return [root], frames


def charge(first, last):
    """Thunderclap: the sky strikes his raised club, the club strikes the ground, and the thunder runs along it to
    the party and falls on all of them."""
    root, frames, t, rng = begun(first, last, 85)
    path = moves.where(Rig(joints()), "clap", "handR", club_points())
    path = path[np.minimum(np.arange(first, last + 1), len(path) - 1)]
    tip, hits = path[:, 0], moves.CLAP_LANDS - first
    called = 6
    bolt(root, "call", tip + (10.0, 110.0, -30.0), tip, t, called, 13, 6.0, 1.3, rng, forks=4, steps=14)
    flash(root, "caught", tip, t, called, 16.0, 2, 12)
    held = root.add(Part("held"))
    bloom(held, "glow", 1.0, YELLOW)
    bloom(held, "star", 1.6, HOT)
    big = 7.0 * smooth(called, called + 5, t) * (1 - smooth(hits, hits + 4, t)) * (1 + 0.16 * np.sin(t * 2.3))
    held.track = {"pos": tip, "scale": np.repeat(big[:, None], 3, axis=1)}
    for k, begin in enumerate((called + 8, called + 16, called + 24)):
        bolt(root, f"round{k}", path[:, 1] - (tip - path[:, 1]) * 0.9, tip, t, begin, 9, 2.4, 0.4, rng, shapes=2,
             forks=1, steps=7)
    at = path[hits][0] * (1, 0, 1)
    flash(root, "blow", at + (0, 3.0, 0), t, hits, 24.0, 1, 14)
    wave(root, "ring a", (at[0], 0.5, at[2]), t, hits, 44, 24, YELLOW)
    wave(root, "ring b", (at[0], 0.6, at[2]), t, hits + 4, 30, 20, dim(VIOLET, 0.9))
    dust(root, "puff", at, t, hits, 10, 22, 6.0, rng)
    sparks(root, "spark", at + (0, 2, 0), t, hits, 12, 24, rng)
    for k, (x, z) in enumerate(UNDER):
        fall = hits + 5 + 3 * ((k * 3) % 4)
        spot = np.array([x, 0.0, z])
        bolt(root, f"run{k}", at + (0, 0.8, 0), spot + (0, 0.8, 0), t, hits + 1, fall - hits + 3, 2.6, 0.7, rng,
             shapes=2, forks=1, steps=9)
        bolt(root, f"fall{k}", spot + (rng.uniform(-16, 16), 130.0, rng.uniform(-10, 20)), spot, t, fall, 15, 6.0,
             1.3, rng, shapes=2, forks=3, steps=14)
        flash(root, f"struck{k}", spot + (0, 4.0, 0), t, fall + 1, 15.0, 1, 12)
        wave(root, f"ripple{k}", tuple(spot + (0, 0.5 + 0.05 * k, 0)), t, fall + 1, 22, 16, YELLOW, sides=22)
    return [root], frames


def drumbeat(first, last):
    """One drum struck with the open hand, and the bolt that leaves it for the sky."""
    root, frames, t, rng = begun(first, last, 86)
    path = moves.where(Rig(joints()), "slap", "ring", np.array(drum_places())[4:5] + (0.0, 0.0, 2.4))[:, 0]
    path = path[np.minimum(np.arange(first, last + 1), len(path) - 1)]
    begin = moves.SLAP_LANDS - first
    flash(root, "flash", path, t, begin, 12.0, 1, 12)
    for k in range(3):
        ring = root.add(Part(f"sound{k}", path[begin], angles_of(frame_of((0.0, 0.25, 1.0)) @ np.array(
            [[0, 1, 0], [-1, 0, 0], [0, 0, 1.0]]))))
        u = np.clip((t - begin - 3 * k) / 14, 0, 1)
        wide = (2 + 15 * ease_out(u, 1.8)) * (u > 0) * (u < 1)
        hoop(ring, f"beat{k}", (0.0, 0.0, 0.0), dim(YELLOW, 0.8), wide, wide * (0.72 + 0.28 * closing(0.4, 1.0, u)),
             sides=22)
    bolt(root, "away", path, path + (14.0, 90.0, 10.0), t, begin + 1, 13, 5.0, 0.95, rng)
    sparks(root, "spark", path[begin], t, begin, 10, 13, rng)
    return [root], frames


def strike(first, last):
    """The bolt that falls on the one he meant, in that one's space."""
    root, frames, t, rng = begun(first, last, 87)
    bolt(root, "bolt", (-9.0, 130.0, 14.0), (0.0, 0.0, 0.0), t, 0, 15, 6.0, 1.5, rng, forks=4, steps=15)
    flash(root, "flash", np.array([0.0, 6.0, 0.0]), t, 1, 21.0, 1, 13)
    wave(root, "ring a", (0.0, 0.5, 0.0), t, 1, 28, 18, YELLOW)
    wave(root, "ring b", (0.0, 0.6, 0.0), t, 5, 18, 14, dim(VIOLET, 0.9))
    sparks(root, "spark", (0.0, 3.0, 0.0), t, 1, 14, 20, rng)
    return [root], frames


def crash(first, last):
    """Club Smash: the ground bursts under the club, and the crack runs ahead."""
    root, frames, t, rng = begun(first, last, 88)
    path = moves.where(Rig(joints()), "smash", "handR", club_points())
    at = path[moves.SMASH_LANDS][0] * (1, 0, 1)
    hits = moves.SMASH_LANDS - first
    flash(root, "blow", at + (0, 3.0, 0), t, hits, 20.0, 1, 12)
    wave(root, "ring a", (at[0], 0.5, at[2]), t, hits, 38, 22, YELLOW)
    wave(root, "ring b", (at[0], 0.6, at[2]), t, hits + 4, 25, 18, dim(YELLOW, 0.6))
    dust(root, "puff", at, t, hits, 14, 25, 7.5, rng, 30)
    sparks(root, "spark", at + (0, 1, 0), t, hits, 14, 25, rng, up=1.4)
    for k in range(7):                  # the crack: tongues of light one after another along the ground
        begin, z = hits + 1 + 1.6 * k, at[2] + 5 + 7.5 * k
        p = root.add(Part(f"burst{k}", (at[0] * (1 - k / 6) + 1.5 * (-1) ** k, 0.0, z),
                          angles_of(frame_of((0.12 * (-1) ** k, 1.0, 0.25)))))
        flame(p, (HOT, YELLOW, YELLOW), 1.0, 0.42, sides=2)
        high = (8.0 + 1.2 * k) * pulse(t, begin, 3, 10)
        p.track = {"scale": np.repeat(high[:, None], 3, axis=1)}
    return [root], frames


def eruption(first, last):
    """Where the crack comes up, under the one he meant: a crown of light out of the ground."""
    root, frames, t, rng = begun(first, last, 89)
    for k in range(9):
        a = 2 * math.pi * k / 9
        lean = 0.42 if k % 2 else 0.22
        p = root.add(Part(f"spike{k}", (math.sin(a) * 5.0, 0.0, math.cos(a) * 5.0),
                          angles_of(frame_of((math.sin(a) * lean, 1.0, math.cos(a) * lean)))))
        flame(p, (HOT, YELLOW, YELLOW), 1.0, 0.36, sides=2)
        high = (13.0 + 5 * (k % 3)) * pulse(t, 1 + 0.4 * (k % 3), 3, 15)
        p.track = {"scale": np.repeat(high[:, None], 3, axis=1)}
    flash(root, "flash", np.array([0.0, 5.0, 0.0]), t, 1, 17.0, 1, 12)
    wave(root, "ring", (0.0, 0.5, 0.0), t, 1, 27, 18, YELLOW)
    dust(root, "puff", (0, 0, 0), t, 1, 12, 20, 6.0, rng, 28)
    sparks(root, "spark", (0.0, 1.0, 0.0), t, 1, 16, 22, rng, up=1.7)
    return [root], frames


def passing(first, last):
    """He goes as he came, as lightning: motes and small bolts that leave his back for the sky."""
    root, frames, t, rng = begun(first, last, 90)
    for k in range(44):
        mote = root.add(Part(f"mote{k}"))
        bloom(mote, "star" if k % 3 else "glow", 1.0, (HOT, YELLOW, VIOLET)[k % 3])
        a, r = rng.uniform(0, 2 * math.pi), 10 * math.sqrt(rng.uniform(0, 1))
        begin = rng.uniform(0, frames * 0.45)
        u = np.clip((t - begin) / (frames * rng.uniform(0.35, 0.5)), 0, 1)
        sway, phase = rng.uniform(1, 3), rng.uniform(0, 6)
        high = 4 + rng.uniform(0, 12) + rng.uniform(24, 46) * u ** 1.3
        at = np.stack([math.sin(a) * r + sway * np.sin(u * 5 + phase), high,
                       4 + math.cos(a) * r + sway * np.cos(u * 4 + phase)], axis=1)
        size = rng.uniform(1.6, 3.4) * np.sin(math.pi * u) ** 0.7
        mote.track = {"pos": at, "scale": np.repeat(size[:, None], 3, axis=1)}
    for k in range(4):
        x, z = rng.uniform(-8, 8), rng.uniform(-4, 10)
        bolt(root, f"home{k}", (x, 14.0, z), (x * 2.2, 110.0, z - 14), t, 8 + 15 * k, 11, 4.5, 0.75, rng, shapes=2,
             forks=2)
    glow = root.add(Part("glow", (0.0, 13.0, 4.0)))
    bloom(glow, "glow", 20.0, dim(YELLOW, 0.6))
    glow.track = {"scale": np.repeat(pulse(t, 4, 16, frames * 0.6)[:, None], 3, axis=1)}
    return [root], frames


# Each light: what makes it, and the frames of its scene it is shown for.
SHOWN = {
    "arrival": (arrival, 22, 62), "swing": (swing, 22, 46), "stamps": (stamps, 30, 78),
    "drumming": (drumming, 60, 112), "charge": (charge, 22, 98), "drumbeat": (drumbeat, 22, 44),
    "strike": (strike, 0, 30), "crash": (crash, 44, 82), "eruption": (eruption, 0, 34), "passing": (passing, 66, 150),
}

# Each shot: its first and last frame, then (frame, eye, target); between those it glides (shots.py).
SHOTS = {
    # Drum Roll: his stamps from the ground before him, then the drums on his back, from behind
    "stamping": (0, 60, [(0, (-30, 10, 62), (0, 22, 2)), (60, (-20, 8, 58), (0, 24, 2))]),
    "drums": (60, 120, [(60, (36, 40, -64), (0, 27, 0)), (120, (12, 38, -70), (0, 28, 0))]),
    # Thunderclap: the sky strikes his club, then what falls on the party, over his shoulder
    "sky": (0, 54, [(0, (-34, 9, 64), (-2, 26, 2)), (22, (-30, 7, 66), (-4, 38, 2)),
                    (54, (-28, 7, 64), (-4, 38, 2))]),
    "clap": (54, 122, [(54, (-42, 45, -44), (6, 14, 46)), (122, (-38, 42, -50), (6, 12, 48))]),
    # Club Smash: he leaps, seen from the side, and the crack runs to the one he meant
    "leap": (0, 42, [(0, (-54, 14, 44), (0, 24, 4)), (20, (-54, 12, 44), (0, 24, 4)),
                     (42, (-54, 12, 46), (0, 34, 6))]),
    "smash": (42, 88, [(42, (-42, 44, -42), (6, 14, 44)), (88, (-38, 40, -46), (6, 12, 48))]),
    # Thunder Drum: the drum he strikes, then the one he points at, in that one's space
    "beat": (0, 31, [(0, (54, 26, 34), (3, 25, 0)), (31, (56, 28, 24), (5, 31, -4))]),
    "bolt": (31, 76, [(31, (-30, 12, 50), (0, 14, 0)), (76, (-26, 10, 46), (0, 11, 0))]),
    # he falls
    "fall": (0, 164, [(0, (-32, 16, 68), (0, 24, 2)), (40, (-32, 14, 66), (0, 25, 2)),
                      (76, (-28, 18, 60), (0, 13, 5)),
                      (164, (-20, 24, 56), (0, 15, 5))]),
}
MIDDLE, NEAREST = (0.0, 20.0, 0.0), 40.0       # of him, and how near an eye may come to it
