"""Kiri-orochi's light: the mist he breathes, what rises out of it, what it closes on, and the moon's in his balm.

As the twins' (twin_lights.py): each is one model with a motion of its own, a row a frame from the frame its command
starts at, in his own space or, for what falls on another, in that one's. Light only adds to what is behind it, so
mist here is many dim lights, large and soft; the mist he lies in is a part of his body (kiri_body.fog).
"""

import math

import numpy as np

import kiri_moves as moves
from bones import Rig
from kiri_body import MOUTH, joints
from lights import WHITE, begun, flash, motes, ribbon, sparks, wave
from pearl_file import Part, angles_of
from pearl_flight import smooth
from pearl_pieces import closing, dim, ease_out, pulse
from twin_lights import FIRE, balm, bloom, flame, frame_of, jaws

PALE, HAZE, DEEP = FIRE["mist"]
MOON, RED = (0.86, 0.94, 1.0), (1.0, 0.20, 0.16)
MISTS = (dim(PALE, 0.30), dim(HAZE, 0.42), dim(DEEP, 0.85))


def mouth(motion, first, last):
    """His open mouth, a row a frame from the light's first one on."""
    path = moves.where(Rig(joints()), motion, "head", MOUTH)[:, 0]
    return path[np.minimum(np.arange(first, last + 1), len(path) - 1)]


def puffs(root, name, t, count, rng, place, begins, lasts, size, tints=MISTS):
    """Mist: soft lights that grow as they drift, each on a way of its own, place(k, its own numbers, how far it has
    gone 0 to 1)."""
    for k in range(count):
        puff = root.add(Part(f"{name}{k}"))
        bloom(puff, "glow", 1.0, tints[k % len(tints)])
        begin, own = rng.uniform(*begins), rng.uniform(0, 1, 5)
        u = np.clip((t - begin) / rng.uniform(*lasts), 0, 1)
        big = rng.uniform(*size) * (0.45 + 0.55 * u) * smooth(0, 0.16, u) * (1 - smooth(0.55, 1.0, u))
        puff.track = {"pos": place(k, own, u), "scale": np.repeat(big[:, None], 3, axis=1)}


def rolling(at, inner, reach, high=2.0):
    """A way for puffs: over the ground, away from a place."""
    def place(k, own, u):
        a = 2 * math.pi * (k * 0.382 + 0.1 * own[0])
        out = inner + reach * (0.45 + 0.55 * own[1]) * ease_out(u, 1.8)
        return np.stack([at[0] + math.sin(a) * out, at[1] + high + 4 * own[2] * u, at[2] + math.cos(a) * out], axis=1)
    return place


def rising(at, wide, high):
    """And one up from the ground, that winds."""
    def place(k, own, u):
        a, r = 2 * math.pi * own[0], wide * (0.35 + 0.65 * own[1])
        return np.stack([at[0] + np.sin(a + 1.8 * u) * r, at[1] + 2 + high * (0.5 + 0.5 * own[2]) * u ** 1.2,
                         at[2] + np.cos(a + 1.8 * u) * r], axis=1)
    return place


def stream(root, name, start, goal, t, begin, end, rng, count=9, every=12, big=11.0):
    """Mist that is breathed from a place at a place, both a row a frame: tongues that fly along it and grow, one
    after another, and a light where it leaves."""
    way = goal - start
    turns, near = np.empty((len(t), 3)), None
    for f in range(len(t)):
        near = angles_of(frame_of(way[f]), near)
        turns[f] = near
    heart = root.add(Part(f"{name} heart"))
    bloom(heart, "glow", 1.0, dim(HAZE, 0.9))
    bloom(heart, "star", 1.3, dim(PALE, 0.9))
    there = smooth(begin - 4, begin, t) * (1 - smooth(end - 2, end + 5, t)) * (1 + 0.10 * np.sin(t * 2.1))
    heart.track = {"pos": start, "scale": np.repeat((0.6 * big * there)[:, None], 3, axis=1)}
    for k in range(count):
        tongue = root.add(Part(f"{name}{k} "))
        flame(tongue, (dim(PALE, 0.8), dim(HAZE, 0.9), DEEP), 1.0, 0.60, sides=2)
        when = t - begin - every * k / count
        lap = np.floor(when / every)
        s = when / every - lap
        on = (when >= 0) & (begin + lap * every + every * k / count < end)
        grown = (2.0 + big * s ** 0.9) * np.sin(math.pi * np.clip(s * 0.92 + 0.08, 0, 1)) ** 0.6 * on
        stray = np.array([rng.uniform(-1, 1), rng.uniform(-0.2, 0.8), 0.0]) * 5.0
        tongue.track = {"pos": start + way * (0.02 + 0.93 * s)[:, None] + stray * (s ** 1.4)[:, None], "ang": turns,
                        "scale": np.repeat(grown[:, None], 3, axis=1)}


# --- what he does ---------------------------------------------------------------------------------

def arrival(first, last):
    """The mist on his place opens, he comes up out of it, and hisses."""
    root, frames, t, rng = begun(first, last, 601)
    rises = moves.HE_RISES - 12 - first
    wave(root, "ring a", (0.0, 0.5, 0.0), t, rises, 44, 26, HAZE)
    wave(root, "ring b", (0.0, 0.7, 0.0), t, rises + 5, 30, 22, dim(PALE, 0.7))
    puffs(root, "puff", t, 26, rng, rolling((0, 0, 0), 10, 30), (0, rises + 10), (24, 40), (9, 15))
    puffs(root, "climbs", t, 14, rng, rising((0, 0, 0), 15, 34), (rises, rises + 12), (22, 34), (6, 10))
    cries = moves.HE_CRIES - first
    path = mouth("come", first, last)
    flash(root, "eyes", path + (0, 4.0, -3.0), t, cries - 6, 9.0, 3, 12, tints=(WHITE, RED))
    goal = path + (0.0, -16.0, 46.0)
    stream(root, "hiss", path, goal, t, cries, cries + 18, rng, 7, 12, 9.0)
    return [root], frames


def pours(first, last):
    """Mist Call: his mist falls out of his jaws, runs over the ground to both sides, and stands up again there."""
    root, frames, t, rng = begun(first, last, 603)
    path, lands = mouth("call", first, last), moves.MIST_FALLS - first
    spot = path[lands] * (1, 0, 1) + (0, 0.5, 3.0)
    stream(root, "falls", path, np.broadcast_to(spot, path.shape), t, lands - 9, lands + 26, rng, 9, 11, 8.0)
    wave(root, "ring a", tuple(spot), t, lands, 40, 24, HAZE)
    wave(root, "ring b", tuple(spot + (0, 0.2, 0)), t, lands + 6, 28, 20, dim(PALE, 0.7))
    puffs(root, "runs", t, 26, rng, rolling(spot, 3, 44, 2.5), (lands, lands + 22), (20, 34), (8, 14))
    for k, begin in enumerate((lands + 4, lands + 14)):
        wave(root, f"low{k}", (0.0, 0.6, 0.0), t, begin, 60, 30, dim(DEEP, 1.0))
    return [root], frames


def blesses(first, last):
    """Mist Balm: the moon stands over his head, and what falls from it is mist that heals."""
    root, frames, t, rng = begun(first, last, 604)
    path = mouth("balm", first, last)
    over = path[moves.BALM_FALLS - first] + (0.0, 21.0, -8.0)
    moon = root.add(Part("moon", tuple(over)))
    line = []
    for k in range(17):                         # a crescent that lies on its back, as Ginryu's on his brow
        a = math.radians(-100 + 200 * k / 16)
        line.append((math.sin(a) * 6.0, -math.cos(a) * 6.0, 0.0))
    thin = [math.sin(math.pi * (0.03 + 0.94 * k / 16)) for k in range(17)]
    for wide, tint in ((3.4, dim(HAZE, 0.5)), (1.7, MOON), (0.7, WHITE)):
        ribbon(moon, line, [wide * e for e in thin], [tint] * 17, np.ones(3))
    glow = moon.add(Part("glow"))
    bloom(glow, "glow", 17.0, dim(HAZE, 0.55))
    there = smooth(4, 20, t) * (1 - smooth(frames - 18, frames - 3, t))
    moon.track = {"scale": np.repeat(there[:, None], 3, axis=1)}

    def falls(k, own, u):
        a, r = 2 * math.pi * own[0], 4 + 17 * own[1] * u ** 0.6
        return np.stack([over[0] + np.sin(a + 2 * u) * r, over[1] - 2 - (over[1] - 6) * u, over[2] + np.cos(a + 2 * u)
                         * r], axis=1)
    motes(root, "mote", t, 24, rng, falls, (MOON, HAZE, WHITE), (1.4, 2.8), (22, 34), (14, frames * 0.55))
    puffs(root, "puff", t, 12, rng, falls, (14, frames * 0.5), (26, 36), (6, 10))
    wave(root, "ring", (0.0, 0.5, 0.0), t, moves.BALM_FALLS - first + 8, 36, 26, MOON)
    return [root], frames


SHADES = np.array([37.5, 19.0, 22.0])       # the jaws of a shade that stands where the fight begins with it


def three(first, last):
    """Breath of Three: his mist, and one from each of his shades, meet and go over the whole party."""
    root, frames, t, rng = begun(first, last, 605)
    path, leaves = mouth("breath", first, last), moves.MIST_LEAVES - first
    end = 92 - moves.MIST_LEAVES + leaves
    u = np.clip((t - leaves) / (end - leaves), 0, 1)
    across = np.sin(math.pi * (u - 0.5))
    goal = np.stack([40 * across, 0 * t + 3.0, 0 * t + 78.0], axis=1)
    stream(root, "breath", path, goal, t, leaves, end - 4, rng, 13, 13, 22.0)
    for k, side in enumerate((1, -1)):
        start = np.tile(SHADES * (side, 1, 1), (len(t), 1))
        far = np.stack([side * (34 - 40 * u), 0 * t + 3.0, 0 * t + 76.0], axis=1)
        stream(root, f"other{k} ", start, far, t, leaves + 3 + 2 * k, end - 6, rng, 9, 12, 14.0)
    lands = moves.MIST_LANDS - first
    puffs(root, "lies", t, 30, rng, lambda k, own, v: np.stack(
        [-48 + 96 * own[0] + 8 * (own[1] - 0.5) * v, 3 + 9 * own[2] * v, 76 + 16 * (own[3] - 0.5) + 8 * v], axis=1),
        (lands - 4, lands + 28), (22, 34), (11, 18))
    for k, x in enumerate((-30, 0, 30)):
        wave(root, f"ring{k}", (x, 0.5 + 0.1 * k, 76.0), t, lands + 7 * k, 30, 24, HAZE)
    return [root], frames


def crushed(first, last):
    """Crushing Coil, in the space of the one he means: the mist round that one is a serpent, and it closes."""
    root, frames, t, rng = begun(first, last, 606)
    closes, steps = 12, 52
    there = smooth(0, 7, t) * (1 - closing(closes + 14, closes + 24, t))
    bites = smooth(closes, closes + 3, t) * (1 - smooth(closes + 3, closes + 9, t))
    tight = 27 - 18.5 * smooth(1, closes, t) - 2.2 * bites
    size = np.array([8.5, 1.0, 8.5])
    spin = np.radians(t * 9.0 + 60 * smooth(0, closes, t))
    for k in range(34):                         # its body is mist, and a line of light goes through it
        f = (k + 0.5) / 34
        a = 2 * math.pi * 2.6 * f + spin
        puff = root.add(Part(f"body{k}"))
        bloom(puff, "glow", 1.0, (dim(PALE, 0.62), dim(HAZE, 0.9))[k % 2])
        thick = there * (2.0 + 2.8 * math.sin(math.pi * min(1, 0.15 + f)))
        high = 1.5 + 19 * f * (0.6 + 0.4 * there)
        puff.track = {"pos": np.stack([np.sin(a) * tight, high, np.cos(a) * tight], axis=1),
                      "scale": np.repeat(thick[:, None], 3, axis=1)}
    for k, (wide, tint) in enumerate(((1.0, dim(HAZE, 0.5)), (0.36, dim(PALE, 0.8)))):
        coil = root.add(Part(f"coil{k}"))
        points, much = [], []
        for i in range(steps + 1):
            f = i / steps
            a = 2 * math.pi * 2.6 * f
            points.append((math.sin(a), 1.5 + 19.0 * f, math.cos(a)))
            much.append(min(1.0, 6 * f + 0.05) * (1.0 if f < 0.93 else 1.35 * (1 - (f - 0.93) / 0.07) + 0.02))
        out = np.array(points) * (1, 0, 1)
        ribbon(coil, points, [wide * m for m in much], [dim(tint, min(1, 0.3 + m)) for m in much], size,
               ((0.0, 1.0, 0.0), out))
        coil.track = {"scale": np.stack([tight * there, 0.6 + 0.4 * there, tight * there], axis=1),
                      "ang": np.stack([0 * t, np.degrees(spin) * 65536 / 360, 0 * t], axis=1)}
    heart = np.array([0.0, 10.0, 0.0])
    flash(root, "flash", heart, t, closes, 12.0, 1, 12, tints=(WHITE, HAZE))
    wave(root, "ring", (0.0, 0.5, 0.0), t, closes, 30, 20, HAZE)
    wave(root, "ring b", (0.0, 11.0, 0.0), t, closes + 2, 22, 14, dim(PALE, 0.8), sides=22)
    sparks(root, "spark", heart, t, closes, 9, 16, rng, tints=(WHITE, HAZE))
    puffs(root, "puff", t, 12, rng, rolling((0, 0, 0), 6, 20), (0, closes + 6), (18, 28), (7, 11))
    return [root], frames


def passing(first, last):
    """What he was made of goes up as mist, and the red goes out last."""
    root, frames, t, rng = begun(first, last, 607)
    puffs(root, "puff", t, 30, rng, rising((0, 0, 4), 20, 40), (0, frames * 0.45), (frames * 0.34, frames * 0.5),
          (8, 14))

    def place(k, own, u):
        a, r = 2 * math.pi * own[0], 5 + 13 * own[1]
        return np.stack([np.sin(a + 1.4 * u) * r, 3 + (24 + 26 * own[2]) * u ** 1.2, 4 + np.cos(a + 1.4 * u) * r],
                        axis=1)
    motes(root, "mote", t, 26, rng, place, (WHITE, HAZE, MOON), (1.6, 3.2), (frames * 0.35, frames * 0.5),
          (0, frames * 0.45))
    glow = root.add(Part("glow", (0.0, 7.0, 4.0)))
    bloom(glow, "glow", 22.0, dim(HAZE, 0.6))
    glow.track = {"scale": np.repeat(pulse(t, 4, 16, frames * 0.6)[:, None], 3, axis=1)}
    for k in range(2):
        fire = root.add(Part(f"red{k}", (8.0 + 6.0 * k, 9.0, 33.0)))
        bloom(fire, "star", 1.0, RED)
        up = np.clip((t - 10) / (frames - 24), 0, 1)
        fire.track = {"pos": np.stack([8 + 6 * k - 3 * up, 9 + 34 * up ** 1.5, 33 - 6 * up], axis=1),
                      "scale": np.repeat((4.0 * pulse(t, 8, 8, frames - 26))[:, None], 3, axis=1)}
    return [root], frames


def healed(first, last):
    """What his balm does to the one it falls on, in that one's space (twin_lights.balm, as Ginryu's)."""
    return balm("mist", first, last)


def maw(first, last):
    """His bite, on the one he means: jaws of mist (twin_lights.jaws), which shut ten frames on."""
    return jaws("mist", first, last)


# Each light: what makes it, and the frames of its scene it is shown for.
SHOWN = {
    "arrival": (arrival, 4, 104), "maw": (maw, 0, 26), "pours": (pours, 32, 104), "blesses": (blesses, 14, 92),
    "three": (three, 36, 116), "crushed": (crushed, 0, 40), "healed": (healed, 0, 60),
    "passing": (passing, 78, 162),
}

# Each shot: its first and last frame, then (frame, eye, target); between those it glides (shots.py).
SHOTS = {
    # Mist Call: he throws his head up, and it falls out of him; then the one that comes, in that one's space
    "calls": (0, 58, [(0, (-44, 16, 64), (0, 31, 4)), (34, (-42, 12, 68), (0, 38, 4)),
                      (58, (-40, 14, 70), (0, 20, 14))]),
    "rises": (58, 104, [(58, (24, 11, 48), (0, 11, 0)), (104, (18, 14, 46), (0, 18, 2))]),
    # Mist Balm: he, and the moon over him; then the one it falls on, in that one's space
    "blesses": (0, 34, [(0, (42, 18, 66), (0, 34, 4)), (34, (38, 14, 72), (0, 46, 4))]),
    "blessed": (34, 92, [(34, (-44, 28, 76), (0, 24, 0)), (92, (-34, 24, 78), (0, 25, 0))]),
    # Breath of Three: he draws it in; then the three of them from beside the party, as it comes
    "draws": (0, 42, [(0, (40, 14, 68), (0, 32, 4)), (42, (36, 12, 72), (0, 34, 6))]),
    "over": (42, 118, [(42, (76, 30, 78), (-4, 17, 24)), (74, (80, 34, 86), (-6, 13, 40)),
                       (118, (84, 38, 92), (-6, 10, 52))]),
    # Crushing Coil: his coils tighten; then the one they close on, in that one's space
    "winds": (0, 44, [(0, (-46, 20, 62), (0, 24, 2)), (44, (-40, 15, 64), (0, 26, 4))]),
    "crushed": (44, 90, [(44, (32, 17, 42), (0, 10, 0)), (90, (25, 14, 40), (0, 10, 0))]),
    # he falls
    "fall": (0, 176, [(0, (-38, 15, 68), (0, 30, 4)), (42, (-38, 13, 72), (0, 34, 4)),
                      (78, (-34, 20, 72), (2, 10, 14)),
                      (176, (-24, 27, 70), (2, 13, 10))]),
}
MIDDLE, NEAREST = (0.0, 18.0, 0.0), 44.0       # of him, and how near an eye may come to it
