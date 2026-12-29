"""Cinder Moll's light: the flash and the smoke of her gun, the sparks of the long fuse, and what it does to the party.

As the pagoda guardians' (utsusemi_lights.py): each is one model with a motion of its own, a row a frame from the frame its
command starts at, in her own space or, for what falls on another, in that one's. What leaves the gun, the fuse or her
hand follows them through the motion it is shown with (moll_moves.where).
"""

import math

import numpy as np

import moll_moves as moves
from moll_body import FUSE_END, HAND, MATCHES, MUZZLE, joints
from moll_shape import FRAME
from people import unit     # noqa: I001  (it finds the folder of the next)
from bones import Rig
from lights import begun, dust, flash, flown, motes, plume, sparks, wave
from pearl_file import Part, angles_of
from pearl_flight import smooth
from pearl_pieces import closing, dim, ease_out, pulse
from twin_lights import bloom, frame_of

WHITE, HOT, FIRE, RED = (1.0, 0.97, 0.84), (1.0, 0.80, 0.34), (1.0, 0.46, 0.12), (0.92, 0.16, 0.06)
SMOKE = (0.26, 0.23, 0.24)
MEETS = np.array([0.0, 8.0, 80.0])      # where a shot meets the one she means, whom she faces
UNDER = [(-36.0, 77.0), (-12.0, 72.0), (12.0, 76.0), (36.0, 72.0)]      # along the party's line
BOMB = FRAME.held((0.0, 2.3, -1.7), 1, HAND)
SHOT_FLIES, BOMB_FLIES = 7, 16


def path_of(motion, joint, at, first, frames):
    """Where a point of her is, a row a frame. The battle draws a fighter a frame ahead of its lights."""
    path = moves.where(Rig(joints()), motion, joint, at)[:, 0]
    return path[np.minimum(np.arange(first + 1, first + 1 + frames), len(path) - 1)]


def smoke(root, name, at, t, begin, count, size, rng, way=(0.0, 1.0, 0.0), far=8.0, slow=34):
    """Puffs that leave a place along a way, and rise."""
    way = np.array(way, float)
    for k in range(count):
        puff = root.add(Part(f"{name}{k}"))
        bloom(puff, "glow", 1.0, SMOKE)
        u = np.clip((t - begin - 0.6 * k) / (slow * rng.uniform(0.8, 1.2)), 0, 1)
        go = 1 - (1 - u) ** 2.2
        stray = rng.uniform(-1, 1, 3) * (0.35 * far, 0.2 * far, 0.35 * far)
        where = np.asarray(at) + (way * far * rng.uniform(0.35, 1.0) + stray) * go[:, None]
        where[:, 1] = np.maximum(where[:, 1] + 0.22 * slow * u ** 1.5, 0.8)
        big = size * rng.uniform(0.7, 1.2) * (0.35 + 0.65 * go) * (u > 0) * (1 - smooth(0.45, 1.0, u))
        puff.track = {"pos": where, "scale": np.repeat(big[:, None], 3, axis=1)}


def burst(root, name, at, t, begin, big, rng, tongues=7, balls=5):
    """Powder that goes off: a flash, balls of fire that roll up, tongues that shoot out, a ring over the ground."""
    at = np.asarray(at, float)
    flash(root, name + " flash", at, t, begin, 1.5 * big, 1, 12, tints=(WHITE, FIRE))
    for k in range(balls):
        ball = root.add(Part(f"{name} ball{k}"))
        bloom(ball, "glow", 1.0, (HOT, FIRE, RED)[k % 3])
        a = 2 * math.pi * (k + rng.uniform(0, 0.6)) / balls
        u = np.clip((t - begin - rng.uniform(0, 3)) / rng.uniform(15, 22), 0, 1)
        go = 1 - (1 - u) ** 2.4
        out = np.array([math.sin(a), rng.uniform(0.5, 1.3), math.cos(a)]) * big * rng.uniform(0.35, 0.6)
        where = at + out * go[:, None]
        where[:, 1] += 0.35 * big * u ** 1.6
        size = big * rng.uniform(0.6, 0.9) * (u > 0) * (0.4 + 0.6 * go) * (1 - smooth(0.4, 1.0, u))
        ball.track = {"pos": where, "scale": np.repeat(size[:, None], 3, axis=1)}
    for k in range(tongues):
        a = 2 * math.pi * (k + rng.uniform(-0.2, 0.2)) / tongues
        way = unit((math.sin(a), rng.uniform(0.35, 1.1), math.cos(a)))
        tongue = root.add(Part(f"{name} tongue{k}", at, angles_of(frame_of(way))))
        plume(tongue, 1.0, 0.42, (HOT, FIRE)[k % 2])
        u = np.clip((t - begin) / rng.uniform(10, 15), 0, 1)
        long = big * rng.uniform(0.9, 1.4) * ease_out(u, 2.0) * (u > 0) * (u < 1)
        tongue.track = {"pos": at + way * (0.55 * big * ease_out(u, 1.5))[:, None],
                        "scale": np.stack([long, long * (1 - 0.8 * u), long * (1 - 0.8 * u)], axis=1)}
    wave(root, name + " ring", (at[0], 0.5, at[2]), t, begin, 1.7 * big, 17, FIRE, sides=22)


def fizz(root, name, path, t, begin, end, rng, count=8, reach=3.2):
    """The sparks of a fuse that burns, at a place that moves."""
    heart = root.add(Part(name))
    bloom(heart, "star", 1.6, WHITE)
    bloom(heart, "glow", 1.0, FIRE)
    there = smooth(begin, begin + 3, t) * (1 - smooth(end - 2, end, t))
    beat = 2.0 * there * (1 + 0.3 * np.sin(t * 2.7) + 0.2 * np.sin(t * 4.3 + 1))
    heart.track = {"pos": path, "scale": np.repeat(beat[:, None], 3, axis=1)}
    for k in range(count):
        spark = root.add(Part(f"{name} spark{k}"))
        bloom(spark, "star", 1.0, (WHITE, HOT)[k % 2])
        long = int(rng.integers(6, 11))
        own = (t - begin + rng.integers(0, long)) % long / long
        turn = np.floor((t - begin) / long)
        a, up = 2.4 * turn + 2 * math.pi * k / count, rng.uniform(0.1, 1.0)
        out = np.stack([np.sin(a), up + 0 * a, np.cos(a)], axis=1) * (reach * own)[:, None]
        out[:, 1] -= 1.6 * own * own
        on = there * (t >= begin) * (t < end) * (1 - own) * rng.uniform(0.7, 1.3)
        spark.track = {"pos": path + out, "scale": np.repeat(on[:, None], 3, axis=1)}


def flies(root, name, path, t, begin, lasts, size, rng, tail=6):
    """A ball of fire along a path, and what it leaves behind."""
    on = (t >= begin) & (t <= begin + lasts)
    ball = root.add(Part(name))
    bloom(ball, "glow", 1.6, FIRE)
    bloom(ball, "star", 1.5, WHITE)
    bloom(ball, "glow", 0.8, WHITE)
    ball.track = {"pos": path, "scale": np.repeat((size * on * (1 + 0.15 * np.sin(t * 2.1)))[:, None], 3, axis=1)}
    comet = root.add(Part(name + " tail"))
    plume(comet, 1.0, 0.36, FIRE)
    way = np.gradient(path, axis=0)
    way[np.linalg.norm(way, axis=1) < 1e-3] = (0, 0, 1.0)
    back = path - way / np.linalg.norm(way, axis=1)[:, None] * size * 2.2
    comet.track = {"pos": back, "ang": flown(path, -way), "scale": np.repeat((4.6 * size * on)[:, None], 3, axis=1)}
    for k in range(tail):
        f = int(begin + (k + 0.5) * lasts / tail)
        puff = root.add(Part(f"{name} trail{k}", tuple(path[min(f, len(path) - 1)] + rng.uniform(-0.4, 0.4, 3))))
        bloom(puff, "glow", 1.0, dim(FIRE, 0.7) if k % 2 else SMOKE)
        big = size * 1.5 * (t >= f) * (1 - closing(f + 1, f + 14, t))
        puff.track = {"scale": np.repeat(big[:, None], 3, axis=1)}


# --- how she comes --------------------------------------------------------------------------------

def arrival(first, last):
    """She lands on both boots, looks at her gun, and laughs."""
    root, frames, t, rng = begun(first, last, 701)
    lands = moves.LANDS_AT - first
    dust(root, "dust", (0, 0, 0), t, lands, 10, 15, 7.0, rng)
    wave(root, "ground", (0.0, 0.5, 0.0), t, lands, 24, 16, FIRE)
    sparks(root, "spark", (0.0, 1.0, 0.0), t, lands, 10, 11, rng, size=(0.8, 1.6), tints=(WHITE, FIRE))
    muzzle = path_of("come", "gun", MUZZLE, first, frames)
    smoke(root, "smoke", muzzle[46 - first], t, 46 - first, 6, 3.4, rng, far=4.0, slow=26)
    fizz(root, "match", path_of("come", "head", np.array(MATCHES[1][-1]), first, frames), t, 76 - first, 100 - first,
         rng, 6, 2.6)
    return [root], frames


# --- a shot ---------------------------------------------------------------------------------------

def mouth(root, motion, t, first, frames, begin, big, rng, name="muzzle"):
    """What comes out of the gun with the shot."""
    path = path_of(motion, "gun", MUZZLE, first, frames)
    before = path_of(motion, "gun", MUZZLE - 6 * unit(MUZZLE - path_rest()), first, frames)
    at, way = path[begin], unit(path[begin] - before[begin])
    flash(root, name + " flash", at + way * 0.2 * big, t, begin, 1.5 * big, 1, 8, tints=(WHITE, FIRE))
    for k in range(7):
        a = 2 * math.pi * k / 7
        side = unit(np.cross(way, (0.0, 1.0, 0.1)))
        lean = unit(way + (0.0 if k == 0 else 0.5) * (side * math.sin(a) + np.cross(side, way) * math.cos(a)))
        tongue = root.add(Part(f"{name} tongue{k}", at, angles_of(frame_of(lean))))
        plume(tongue, 1.0, 0.40, HOT if k % 2 else FIRE)
        u = np.clip((t - begin) / (9 if k == 0 else rng.uniform(6, 9)), 0, 1)
        long = big * (1.9 if k == 0 else rng.uniform(0.8, 1.2)) * ease_out(u * 2, 2.0) * (u > 0) * (u < 1)
        tongue.track = {"pos": at + lean * (0.5 * long)[:, None],
                        "scale": np.stack([long, long * (1 - 0.7 * u), long * (1 - 0.7 * u)], axis=1)}
    smoke(root, name + " smoke", at, t, begin + 2, 8, 0.9 * big, rng, way * 1.4 + (0, 0.2, 0), far=1.6 * big, slow=30)
    sparks(root, name + " spark", at, t, begin, 8, 1.3 * big, rng, size=(0.7, 1.4), tints=(WHITE, HOT))
    return at


def path_rest():
    from moll_body import on_gun, UP
    return on_gun(UP, 0)


def way_to(start, goal, t, begin, lasts, high):
    u = np.clip((t - begin) / lasts, 0, 1)
    path = start + (goal - start) * u[:, None]
    path[:, 1] += high * 4 * u * (1 - u)
    return path


def shot(first, last):
    """A ball from the hip."""
    root, frames, t, rng = begun(first, last, 711)
    begin = moves.SHOT_AT - first
    at = mouth(root, "shoot", t, first, frames, begin, 7.0, rng)
    flies(root, "ball", way_to(at, MEETS, t, begin, SHOT_FLIES, 1.5), t, begin, SHOT_FLIES, 1.7, rng)
    return [root], frames


def hit(first, last):
    """Where it lands, in the space of the one it lands on."""
    root, frames, t, rng = begun(first, last, 712)
    burst(root, "burst", (0.0, 8.0, 0.0), t, 0, 10.0, rng)
    sparks(root, "spark", (0.0, 8.0, 0.0), t, 0, 10, 16, rng, tints=(WHITE, FIRE))
    smoke(root, "smoke", (0.0, 8.0, 0.0), t, 4, 5, 8.0, rng, far=8.0, slow=20)
    return [root], frames


# --- the long fuse --------------------------------------------------------------------------------

def lighting(first, last):
    """A match out of her hair, and the fuse that takes the flame and hisses."""
    root, frames, t, rng = begun(first, last, 721)
    lit = moves.LIT_AT - first
    tip = path_of("light", "handL", FRAME.held((0.0, 4.4, -0.8), 1, HAND), first, frames)
    fizz(root, "match", tip, t, 22 - first, lit + 8, rng, 6, 2.0)
    fuse = path_of("light", "spark", FUSE_END, first, frames)
    fizz(root, "fuse", fuse, t, lit, frames + 4, rng, 12, 4.4)
    flash(root, "takes", fuse[lit], t, lit, 9.0, 2, 12, tints=(WHITE, FIRE))
    smoke(root, "smoke", fuse[lit], t, lit + 2, 6, 3.0, rng, far=4.0, slow=36)

    def rises(k, own, u):               # and sparks go up from her while she laughs
        a, r = 2 * math.pi * own[0] + 1.5 * u, 3 + 6 * own[1]
        return np.stack([np.sin(a) * r, 3 + (14 + 16 * own[2]) * u, np.cos(a) * r], axis=1)
    motes(root, "ember", t, 14, rng, rises, (HOT, FIRE, RED), size=(0.8, 1.7), begins=(54 - first, 78 - first), lasts=(18, 28))
    return [root], frames


def blast(first, last):
    """The fuse burns down, the gun goes off, and all of the party's ground burns."""
    root, frames, t, rng = begun(first, last, 731)
    begin = moves.BLAST_AT - first
    fizz(root, "fuse", path_of("blast", "spark", FUSE_END, first, frames), t, 0, begin, rng, 8, 4.0)
    at = mouth(root, "blast", t, first, frames, begin, 13.0, rng)
    for k, (x, z) in enumerate(UNDER):
        lands = begin + 8 + 3 * k
        goal = np.array([x, 4.0, z])
        flies(root, f"ball{k}", way_to(at, goal, t, begin + 1 + k, lands - begin - 1 - k, 9.0 + 3 * (k % 2)), t, begin + 1 + k,
              lands - begin - 1 - k, 1.9, rng, tail=2)
        burst(root, f"burst{k}", goal, t, lands, 17.0, rng, tongues=5, balls=4)
    wave(root, "over", (0.0, 0.6, 75.0), t, begin + 10, 74, 26, HOT, sides=32)
    return [root], frames


def flames(first, last):
    """And it goes on burning there for a while."""
    root, frames, t, rng = begun(first, last, 732)
    for k in range(26):
        x, z = UNDER[k % 4]
        at = np.array([x + rng.uniform(-13, 13), 0.0, z + rng.uniform(-10, 10)])
        flame = root.add(Part(f"flame{k}", tuple(at), angles_of(frame_of(unit((rng.uniform(-0.2, 0.2), 1.0,
                                                                              rng.uniform(-0.2, 0.2)))))))
        plume(flame, 1.0, 0.55, (HOT, FIRE, RED)[k % 3])
        begin, end = rng.uniform(0, 8), frames - rng.uniform(2, 14)
        there = smooth(begin, begin + 5, t) * (1 - smooth(end - 12, end, t))
        long = rng.uniform(8, 15) * there * (1 + 0.22 * np.sin(t * rng.uniform(0.7, 1.2) + k))
        flame.track = {"pos": at + np.stack([0 * t, 0.5 * long, 0 * t], axis=1),
                       "scale": np.stack([long, 0.8 * long, 0.8 * long], axis=1)}

    def rises(k, own, u):
        x, z = UNDER[k % 4]
        return np.stack([x + 20 * (own[0] - 0.5) + 3 * np.sin(5 * u + k), 1 + (16 + 24 * own[2]) * u,
                         z + 18 * (own[1] - 0.5) + 0 * u], axis=1)
    motes(root, "ember", t, 24, rng, rises, (HOT, FIRE, RED), size=(1.0, 2.2), begins=(0, 22), lasts=(16, 26))
    return [root], frames


# --- a ball of powder -----------------------------------------------------------------------------

def thrown(first, last):
    """She lights it at her hair and throws it."""
    root, frames, t, rng = begun(first, last, 741)
    begin = moves.THROWN_AT - first
    hand = path_of("toss", "bomb", BOMB + (0.7, 3.0, 0.3), first, frames)
    fizz(root, "fuse", hand, t, 0, begin + 1, rng, 8, 2.8)
    path = way_to(hand[begin], MEETS - (0, 4, 0), t, begin, BOMB_FLIES, 20.0)
    flies(root, "bomb", path, t, begin, BOMB_FLIES, 1.8, rng, tail=8)
    return [root], frames


def bang(first, last):
    """It lands before the one she means."""
    root, frames, t, rng = begun(first, last, 742)
    burst(root, "burst", (0.0, 5.0, 0.0), t, 0, 17.0, rng, tongues=9, balls=7)
    burst(root, "again", (rng.uniform(-6, 6), 11.0, 5.0), t, 6, 10.0, rng, tongues=5, balls=4)
    sparks(root, "spark", (0.0, 6.0, 0.0), t, 0, 14, 26, rng, tints=(WHITE, FIRE))
    smoke(root, "smoke", (0.0, 6.0, 0.0), t, 5, 7, 12.0, rng, far=12.0, slow=24)
    return [root], frames


# --- her end --------------------------------------------------------------------------------------

def passing(first, last):
    """Her hair goes out with a hiss, she sits down hard, and smoke is all that is left of the fire."""
    root, frames, t, rng = begun(first, last, 751)
    head = path_of("fall", "head", np.array([0.0, 37.0, -2.0]), first, frames)
    sits = moves.SITS_AT - first
    flash(root, "pops", head[2], t, 2, 12.0, 2, 14, tints=(WHITE, FIRE))
    sparks(root, "spark", head[2], t, 2, 10, 13, rng, size=(0.8, 1.6), tints=(WHITE, FIRE))
    for k in range(4):
        f = min(6 + 16 * k, frames - 1)
        smoke(root, f"smoke{k} ", head[f], t, f, 5, 4.6, rng, far=4.0, slow=40)
    dust(root, "dust", (0.0, 0.0, -2.0), t, sits, 10, 14, 6.0, rng)
    wave(root, "ground", (0.0, 0.5, -2.0), t, sits, 20, 14, dim(FIRE, 0.7))
    goes = 100 - first

    def away(k, own, u):                # she was one of a ghost ship's crew
        a, r = 2 * math.pi * own[0], 7 * math.sqrt(own[1])
        return np.stack([math.sin(a) * r + 1.6 * np.sin(u * 5 + a), 1 + (12 + 24 * own[2]) * u ** 1.2,
                         -2 + math.cos(a) * r + 1.6 * np.cos(u * 4 + a)], axis=1)
    motes(root, "away", t, 28, rng, away, (HOT, FIRE, RED), size=(0.9, 2.0), begins=(goes, goes + 16), lasts=(24, 34))
    glow = root.add(Part("glow", (0.0, 4.0, -2.0)))
    bloom(glow, "glow", 13.0, dim(RED, 0.7))
    glow.track = {"scale": np.repeat(pulse(t, goes, 8, 30)[:, None], 3, axis=1)}
    return [root], frames


# Each light: what makes it, and the frames of its scene it is shown for.
SHOWN = {
    "arrival": (arrival, 18, 102), "shot": (shot, 28, 68), "hit": (hit, 0, 26), "lighting": (lighting, 18, 106),
    "blast": (blast, 2, 92), "flames": (flames, 38, 90), "thrown": (thrown, 14, 72), "bang": (bang, 0, 36),
    "passing": (passing, 6, 154),
}

# Each shot: its first and last frame, then (frame, eye, target); between those it glides (shots.py).
SHOTS = {
    # Light the Fuse: her hand goes to her hair, down to the fuse, and she laughs
    "strikes a light": (0, 106, [(0, (17, 9, 34), (0, 12, 0)), (40, (9, 11, 28), (-1, 12, 1)),
                                 (62, (4, 5, 36), (0, 13, 0)), (106, (-4, 5, 38), (0, 13, 0))]),
    # Long Fuse: down the barrel, and then the party's ground from behind her
    "down the barrel": (0, 26, [(0, (-7, 9, 40), (-1, 9.5, 0)), (26, (-3, 9, 32), (-1.5, 9.5, 0))]),
    "goes off": (26, 92, [(26, (40, 34, -36), (0, 6, 46)), (92, (34, 42, -44), (0, 5, 52))]),
    # Powder Toss: from her hair to her hand, and past her shoulder after it
    "kindles": (0, 40, [(0, (20, 10, 30), (1, 12, 0)), (40, (14, 8, 34), (1, 13, 0))]),
    "after it": (40, 74, [(40, (-30, 26, -34), (2, 14, 34)), (57, (-24, 22, 14), (0, 9, 76)),
                          (74, (-22, 21, 20), (0, 8, 80))]),
    # her end
    "ends": (0, 170, [(0, (-16, 11, 36), (0, 13, 0)), (46, (-13, 10, 34), (0, 9, -1)), (100, (-9, 13, 33), (0, 6, -2)),
                      (170, (-6, 16, 34), (0, 10, -2))]),
}
MIDDLE, NEAREST = (0.0, 10.0, 0.0), 22.0       # of her, and how near an eye may come to it
