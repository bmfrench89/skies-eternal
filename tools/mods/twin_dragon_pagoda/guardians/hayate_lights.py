"""Hayate's light: the wind of his fan, the voice of his conch, the blade he throws, the star he falls as.

As the twins' (twin_lights.py): each is one model with a motion of its own, a row a frame from the frame its
command starts at, in his own space or, for what falls on another, in that one's. What leaves his fan or his conch
follows it through the motion it is shown with (hayate_moves.where).
"""

import math

import numpy as np

import hayate_moves as moves
from bones import Rig
from hayate_body import joints, on_fan, on_horn
from lights import (WHITE, across, begun, crescent, dust, flash, flown, funnel, motes, plume, ribbon, sparks, swish,
                    wave)
from pearl_file import Part, angles_of
from pearl_flight import smooth, unit
from pearl_pieces import closing, dim, ease_out, hoop, pulse
from twin_lights import bloom, frame_of

BLUE, SKY, PALE = (0.16, 0.40, 1.0), (0.36, 0.72, 1.0), (0.74, 0.90, 1.0)
PARTY = np.array([0.0, 0.0, 75.0])      # the middle of the party's line, before him
MEETS = np.array([0.0, 9.0, 82.0])      # where the one he means stands, whom he faces


def path_of(motion, joint, places, first, frames):
    """Where points of him are, a row a frame: (frames, points, 3). The battle draws a fighter a frame ahead of its
    lights."""
    path = moves.where(Rig(joints()), motion, joint, np.array(places))
    return path[np.clip(np.arange(first + 1, first + 1 + frames), 0, len(path) - 1)]


def feathers(root, name, t, count, rng, place, begins, lasts, long=(1.6, 3.0), colours=(SKY, BLUE, PALE)):
    """Feathers in the wind: place(k, its own numbers, how far it has gone 0 to 1) is where one is."""
    for k in range(count):
        one = root.add(Part(f"{name}{k}"))
        size = rng.uniform(*long)
        plume(one, size, size * 0.34, dim(colours[k % len(colours)], 0.85))
        begin, own = rng.uniform(*begins), rng.uniform(0, 1, 5)
        u = np.clip((t - begin) / rng.uniform(*lasts), 0, 1)
        at = place(k, own, u)
        big = np.sin(math.pi * u) ** 0.5 * (u > 0) * (u < 1)
        turns = flown(at) + np.stack([t * (900 + 1500 * own[4]), 0 * t, 2600 * np.sin(t * 0.32 + 9 * own[3])], axis=1)
        one.track = {"pos": at, "ang": turns, "scale": np.repeat(big[:, None], 3, axis=1)}


# --- how he comes ---------------------------------------------------------------------------------

def whirl(first, last):
    """A whirlwind stands on his place; he falls down it, opens his wings, and it bursts."""
    root, frames, t, rng = begun(first, last, 201)
    opens, lands = moves.OPENS - first, 52 - first
    there = smooth(0, 14, t) * (1 - smooth(opens + 2, lands + 6, t))
    funnel(root, "wind", (0.0, 0.0, 0.0), t, there,
           [(0.5, 7.0), (12.0, 9.0), (26.0, 13.0), (42.0, 19.0), (60.0, 27.0)], (dim(BLUE, 0.8), dim(SKY, 0.7)), 15.0,
           1 + 1.3 * smooth(opens, lands, t))
    wave(root, "ground", (0.0, 0.5, 0.0), t, 2, 20, 20, SKY)
    wave(root, "bursts", (0.0, 18.0, 0.0), t, opens, 40, 20, PALE)
    wave(root, "lands", (0.0, 0.5, 0.0), t, lands, 36, 22, SKY)
    flash(root, "light", np.array([0.0, 22.0, 0.0]), t, opens - 1, 26.0, 2, 14, tints=(WHITE, SKY))
    dust(root, "dust", (0.0, 0.0, 0.0), t, lands - 1, 7, 30, 9.0, rng, 24)

    def drifts(k, own, u):
        a, r = 2 * math.pi * (own[0] + 1.1 * u), 8 + 26 * ease_out(u, 1.6) * (0.5 + own[1])
        return np.stack([np.sin(a) * r, 8 + 34 * own[2] - 14 * u + 8 * np.sin(math.pi * u), np.cos(a) * r], axis=1)
    feathers(root, "feather", t, 20, rng, drifts, (opens - 8, lands + 6), (24, 40))
    return [root], frames


# --- his fan --------------------------------------------------------------------------------------

def slash(first, last):
    """The fan's edge across the one beside him."""
    root, frames, t, rng = begun(first, last, 205)
    path = path_of("strike", "fan", [on_fan(0, 11.0)], first, frames)[:, 0]
    a, b = 20 - first, 28 - first
    swish(root, "edge", path[a:b + 1], t, a, 3.4, SKY, stays=8)
    sparks(root, "spark", path[moves.FAN_LANDS - first], t, moves.FAN_LANDS - first, 6, 12, rng, tints=(WHITE, SKY))
    return [root], frames


def gale(first, last):
    """Three sweeps: each leaves its trace and sends a front of wind over the party; the last stands up as a
    whirlwind round them."""
    root, frames, t, rng = begun(first, last, 210)
    path = path_of("gale", "fan", [on_fan(0, 11.0), on_fan(0, 6.0)], first, frames)
    for k, lands in enumerate(moves.SWEEPS):
        a = lands - first
        swish(root, f"trace{k} ", path[max(a - 6, 0):a + 3, 0], t, max(a - 6, 0), 3.0 + k, SKY, stays=9)
        start = path[a, 1]
        for j in range(3):              # its front: three blades, one after another
            blade = root.add(Part(f"front{k} {j}"))
            crescent(blade, 120, 0.055, (BLUE, SKY, BLUE)[j])
            u = np.clip((t - a - 3 * j + 1) / 19, 0, 1)
            goal = np.array([(j - 1) * 26.0 * (1 - 2 * (k % 2)), 7.0 + 5 * j, 112.0])
            at = start + (goal - start) * u[:, None]
            big = (9 + 30 * ease_out(u, 1.3)) * (u > 0) * (u < 1) * (1 - closing(0.72, 1, u))
            lean = angles_of(frame_of(goal - start, (0.25 * (j - 1), 1.0, 0.0)))
            blade.track = {"pos": at, "ang": np.tile(lean, (frames, 1)), "scale": np.repeat(big[:, None], 3, axis=1)}
    blows = moves.SWEEPS[0] - first
    for k in range(22):                 # threads of wind between the pillars
        begin = blows + rng.uniform(0, 44)
        u = np.clip((t - begin) / rng.uniform(11, 16), 0, 1)
        x, y = rng.uniform(-52, 52), rng.uniform(3, 34)
        thread = root.add(Part(f"thread{k}", (0, 0, 0), angles_of(frame_of((0, 0, 1.0)))))
        long = rng.uniform(16, 30)
        points = np.zeros((6, 3))
        points[:, 0] = np.linspace(-1, 1, 6)
        points[:, 1] = 0.05 * np.sin(np.linspace(0, 5, 6) + k)
        ends = np.sin(np.linspace(0.05, math.pi - 0.05, 6))
        ribbon(thread, points, 0.7 * ends, [dim((PALE, SKY)[k % 2], 0.8 * e) for e in ends], (long, 1.0, 1.0))
        shown = (u > 0) * (u < 1) * np.sin(math.pi * u) ** 0.5
        thread.track = {"pos": np.stack([x + 6 * np.sin(u * 3 + k), y + 0 * u, 6 + 118 * u], axis=1),
                        "scale": np.stack([long * shown, shown, shown], axis=1)}
    stands = moves.SWEEPS[2] + 9 - first
    there = smooth(stands, stands + 8, t) * (1 - smooth(stands + 18, frames - 2, t))
    funnel(root, "storm", tuple(PARTY), t, there,
           [(0.5, 14.0), (10.0, 20.0), (22.0, 29.0), (36.0, 42.0)], (dim(BLUE, 0.85), dim(SKY, 0.75)), 21.0,
           1.0 + 0.5 * smooth(stands, frames, t))
    for k in range(3):
        wave(root, f"ground{k}", tuple(PARTY + (0, 0.5, 0)), t, stands + 6 * k, 52, 20, (SKY, BLUE, PALE)[k],
             sides=26)

    def torn(k, own, u):
        a, r = 2 * math.pi * (own[0] + 1.6 * u), 12 + 30 * u * (0.5 + own[1])
        return PARTY + np.stack([np.sin(a) * r, 3 + 44 * u * (0.4 + own[2]), np.cos(a) * r], axis=1)
    feathers(root, "feather", t, 18, rng, torn, (stands - 2, stands + 12), (16, 24), (1.8, 3.4))
    return [root], frames


# --- his conch ------------------------------------------------------------------------------------

def voice(first, last):
    """Rings of sound from the conch's lip, and an answer from above."""
    root, frames, t, rng = begun(first, last, 220)
    path = path_of("call", "horn", [on_horn(3.0), on_horn(6.0)], first, frames)
    blows = moves.CALLS + 2 - first
    lip, way = path[blows + 4, 0], unit(path[blows + 4, 1] - path[blows + 4, 0])
    for k in range(7):
        u = np.clip((t - blows - 6 * k) / 24, 0, 1)
        ring = root.add(Part(f"ring{k}", (0, 0, 0), across(way)))
        ring.track = {"pos": lip + way * (34.0 * u[:, None])}
        wide = (1.5 + 21 * ease_out(u, 1.3)) * (u > 0) * (u < 1)
        hoop(ring, "sound", (0, 0, 0), dim((SKY, PALE, BLUE)[k % 3], 0.9), wide,
             wide * (0.80 + 0.20 * closing(0.45, 1, u)), sides=24)
    heart = root.add(Part("heart"))
    bloom(heart, "glow", 1.0, dim(SKY, 0.9))
    much = smooth(blows - 2, blows + 3, t) * (1 - smooth(blows + 40, blows + 48, t)) * (1 + 0.25 * np.sin(t * 1.3))
    heart.track = {"pos": path[:, 0], "scale": np.repeat(5.5 * much[:, None], 3, axis=1)}

    def falls(k, own, u):
        a = 2 * math.pi * own[0] + 1.4 * u
        r = 12 + 26 * own[1]
        return np.stack([np.sin(a) * r, 62 - (40 + 18 * own[2]) * u, np.cos(a) * r - 6], axis=1)
    feathers(root, "feather", t, 16, rng, falls, (blows + 6, blows + 26), (26, 36))
    return [root], frames


# --- the scythe -----------------------------------------------------------------------------------

def scythe(first, last):
    """He turns once, and a blade of wind as tall as a man leaves the fan."""
    root, frames, t, rng = begun(first, last, 230)
    path = path_of("scythe", "fan", [on_fan(0, 11.0), on_fan(0, 6.0)], first, frames)
    leaves = moves.CUT_LEAVES - first
    swish(root, "round", path[:leaves + 1, 0], t, 0, 3.6, SKY, stays=9)
    start = path[leaves, 1]
    for k, (thick, spread, late) in enumerate(((0.115, 150, 0), (0.065, 125, 2), (0.05, 120, 4))):
        blade = root.add(Part(f"blade{k}"))
        crescent(blade, spread, thick, (SKY, BLUE, BLUE)[k])
        u = np.clip((t - leaves - late) / 11, 0, 1)
        at = start + (MEETS - start) * (u ** 0.85)[:, None]
        big = (10 + 6 * u) * (1 - 0.18 * k) * (u > 0) * (u < 1)
        lean = angles_of(frame_of(MEETS - start,
                                  unit((1.0, 0.45, 0.0))))       # it stands on its edge, a little aslant
        blade.track = {"pos": at, "ang": np.tile(lean, (frames, 1)), "scale": np.repeat(big[:, None], 3, axis=1)}
    flash(root, "flash", start, t, leaves - 1, 13.0, 1, 9, tints=(WHITE, SKY))

    def behind(k, own, u):
        at = start + (MEETS - start) * (0.15 + 0.8 * own[0])
        return at + np.stack([18 * (own[1] - 0.5) * u, 12 * (own[2] - 0.4) * u, 10 * u], axis=1)
    feathers(root, "feather", t, 8, rng, behind, (leaves + 2, leaves + 9), (12, 18))
    return [root], frames


def cut(first, last):
    """Where the blade goes through, in the space of the one it meets."""
    root, frames, t, rng = begun(first, last, 231)
    middle = np.array([0.0, 9.0, 0.0])
    for k, (a, late) in enumerate(((58, 0), (112, 3), (20, 6))):        # three cuts, one after another
        way = np.array([math.cos(math.radians(a)), math.sin(math.radians(a)), 0.0])
        gash = root.add(Part(f"gash{k}", tuple(middle), angles_of(frame_of(way, (0, 0, 1.0)))))
        points = np.zeros((7, 3))
        points[:, 0] = np.linspace(-1, 1, 7)
        thin = np.sin(np.linspace(0.03, math.pi - 0.03, 7))
        long = 21.0 - 3 * k
        ribbon(gash, points, 1.7 * thin, [dim(SKY, 0.9)] * 7, (long, 1.0, 1.0))
        ribbon(gash, points, 0.55 * thin, [WHITE] * 7, (long, 1.0, 1.0))
        out = ease_out((t - late) / 3, 2) * (t > late)
        gone = 1 - closing(late + 5, late + 15, t)
        gash.track = {"scale": np.stack([long * out, out * gone, out * gone], axis=1)}
    flash(root, "flash", middle, t, 0, 17.0, 1, 13, tints=(WHITE, SKY))
    wave(root, "ground", (0.0, 0.5, 0.0), t, 1, 26, 18, SKY)
    sparks(root, "spark", tuple(middle), t, 1, 10, 17, rng, tints=(WHITE, SKY))
    return [root], frames


# --- the falling star -----------------------------------------------------------------------------

def leap(first, last):
    """He is gone upward: a ring on the ground, and a line of wind after him."""
    root, frames, t, rng = begun(first, last, 240)
    up = moves.LEAPS + 1 - first
    wave(root, "ground", (0.0, 0.5, 0.0), t, up, 38, 20, SKY)
    wave(root, "again", (0.0, 0.6, 0.0), t, up + 5, 26, 18, BLUE)
    dust(root, "dust", (0.0, 0.0, 0.0), t, up, 8, 32, 10.0, rng, 24)
    there = smooth(up, up + 5, t) * (1 - smooth(up + 9, up + 24, t))
    funnel(root, "after", (0.0, 0.0, 0.0), t, there, [(1.0, 10.0), (22.0, 7.0), (50.0, 5.0), (90.0, 3.0)],
           (dim(SKY, 0.8), dim(BLUE, 0.8)), 24.0)
    return [root], frames


STAR_IN = 12        # how many frames the star is seen falling before it strikes


def star(first, last):
    """He comes down on the one he means as a falling star, in that one's space."""
    root, frames, t, rng = begun(first, last, 241)
    start, goal = np.array([-34.0, 150.0, -58.0]), np.array([0.0, 6.0, 0.0])
    u = np.clip(t / STAR_IN, 0, 1)
    at = start + (goal - start) * (u ** 1.25)[:, None]
    head = root.add(Part("head", (0, 0, 0), angles_of(frame_of(goal - start))))
    points = np.zeros((9, 3))
    points[:, 0] = np.linspace(-1.0, 0.03, 9)
    grows = np.linspace(0.0, 1.0, 9) ** 1.4
    long = 74.0
    for wide, tint in ((8.5, dim(BLUE, 0.6)), (4.6, SKY), (1.7, WHITE)):
        ribbon(head, points, wide * grows + 0.02, [dim(tint, 0.1 + 0.9 * g) for g in grows], (long, 1.0, 1.0))
    bloom(head, "star", 11.0, WHITE)
    left = (t < STAR_IN + 1).astype(float)
    head.track = {"pos": at, "scale": np.stack([1 + (long - 1) * left, left, left], axis=1)}
    for side in (1, -1):                # his wings in the light, laid back
        wing = root.add(Part("wing", (0, 0, 0), angles_of(frame_of(goal - start))))
        for k in range(4):
            line = np.array([[0.0, 0, 0], [-7.0 - 4 * k, 0, side * (8.0 + 1.6 * k)],
                             [-20.0 - 5 * k, 0, side * (10.0 + 2 * k)]])
            ribbon(wing, line, [1.3, 1.1, 0.0], [PALE, SKY, dim(BLUE, 0.3)], np.ones(3))
        wing.track = {"pos": at, "scale": np.repeat(left[:, None], 3, axis=1)}
    hit = STAR_IN
    flash(root, "flash", goal + (0, 3, 0), t, hit - 1, 34.0, 1, 18, tints=(WHITE, SKY))
    for k in range(3):
        wave(root, f"ring{k}", (0.0, 0.5 + 0.1 * k, 0.0), t, hit + 3 * k, 46 - 8 * k, 20, (PALE, SKY, BLUE)[k])
    there = smooth(hit, hit + 4, t) * (1 - smooth(hit + 8, hit + 24, t))
    funnel(root, "burst", (0.0, 0.0, 0.0), t, there, [(0.5, 8.0), (14.0, 10.0), (32.0, 16.0), (52.0, 26.0)],
           (dim(SKY, 0.9), dim(BLUE, 0.8)), 26.0)
    sparks(root, "spark", (0.0, 5.0, 0.0), t, hit, 12, 30, rng, size=(1.6, 3.0), tints=(WHITE, SKY))
    dust(root, "dust", (0.0, 0.0, 0.0), t, hit, 8, 36, 11.0, rng, 26)

    def thrown(k, own, u):
        a, r = 2 * math.pi * (own[0] + 0.7 * u), 4 + 30 * ease_out(u, 1.6) * (0.5 + own[1])
        return np.stack([np.sin(a) * r, 4 + 40 * u * own[2] + 10 * np.sin(math.pi * u), np.cos(a) * r], axis=1)
    feathers(root, "feather", t, 14, rng, thrown, (hit, hit + 5), (20, 28))
    return [root], frames


# --- his end --------------------------------------------------------------------------------------

def passing(first, last):
    """The wind lets him go; then it comes for him, and takes him as feathers."""
    root, frames, t, rng = begun(first, last, 250)
    kneels, lifts = 52 - first, 104 - first
    wave(root, "ground", (0.0, 0.5, 0.0), t, kneels, 32, 22, SKY)
    dust(root, "dust", (0.0, 0.0, 0.0), t, kneels, 7, 26, 8.0, rng, 24)
    there = smooth(lifts - 14, lifts + 8, t) * (1 - smooth(lifts + 22, lifts + 48, t))
    funnel(root, "wind", (0.0, 0.0, 3.0), t, there, [(0.5, 10.0), (12.0, 11.0), (26.0, 14.0), (44.0, 20.0)],
           (dim(BLUE, 0.8), dim(SKY, 0.7)), 13.0, 1 + 0.5 * smooth(lifts, lifts + 48, t))

    def away(k, own, u):
        a, r = 2 * math.pi * (own[0] + 1.3 * u), (3 + 8 * own[1]) * (1 + 1.6 * u)
        return np.stack([np.sin(a) * r, 2 + 14 * own[2] + (34 + 46 * own[3]) * u ** 1.3, 3 + np.cos(a) * r - 24 * u
                         * u],
                        axis=1)
    feathers(root, "feather", t, 38, rng, away, (lifts - 4, lifts + 24), (28, 40), (1.8, 3.6))

    def rises(k, own, u):
        a, r = 2 * math.pi * own[0] + 2.4 * u, 4 + 9 * own[1]
        return np.stack([np.sin(a) * r, 2 + 40 * u * (0.4 + own[2]), 3 + np.cos(a) * r], axis=1)
    motes(root, "mote", t, 16, rng, rises, (WHITE, SKY, BLUE), begins=(lifts, lifts + 26), lasts=(24, 34))
    glow = root.add(Part("glow", (0.0, 9.0, 4.0)))
    bloom(glow, "glow", 16.0, dim(SKY, 0.6))
    glow.track = {"scale": np.repeat(pulse(t, lifts, 10, 34)[:, None], 3, axis=1)}
    return [root], frames


# Each light: what makes it, and the frames of its scene it is shown for.
SHOWN = {
    "whirl": (whirl, 0, 84), "slash": (slash, 18, 44), "gale": (gale, 30, 122), "voice": (voice, 30, 100),
    "scythe": (scythe, 18, 58), "cut": (cut, 0, 26), "leap": (leap, 16, 52), "star": (star, 0, 46),
    "passing": (passing, 48, 162),
}

# Each shot: its first and last frame, then (frame, eye, target); between those it glides (shots.py).
SHOTS = {
    # Gale Fan: low before him while he winds the wind up, then from behind him what it does to the party
    "winds": (0, 54, [(0, (34, 12, 64), (0, 24, 0)), (54, (20, 9, 72), (0, 29, 0))]),
    "blows": (54, 124, [(54, (46, 62, -44), (-2, 20, 44)), (124, (40, 58, -52), (-2, 14, 50))]),
    # Crow Call
    "calls": (0, 56, [(0, (-32, 18, 62), (0, 25, 0)), (56, (-20, 13, 69), (0, 30, 2))]),
    # Wind Scythe: before him as he turns, then beside the way the blade takes
    "turns": (0, 34, [(0, (-32, 22, 62), (0, 24, 0)), (34, (-36, 26, 58), (0, 27, 4))]),
    "cuts": (34, 80, [(34, (-62, 50, 30), (0, 15, 41)), (80, (-56, 45, 38), (0, 11, 51))]),
    # Falling Star: up after him, then down on the one he means, in that one's space, then he is back
    "leaps": (0, 34, [(0, (28, 8, 68), (0, 22, 0)), (18, (28, 7, 68), (0, 20, 0)), (34, (28, 7, 68), (0, 58, 0))]),
    "strikes": (34, 66, [(34, (34, 12, 58), (0, 34, 0)), (47, (34, 13, 58), (0, 13, 0)),
                         (66, (31, 15, 62), (0, 13, 0))]),
    "lands": (66, 116, [(66, (-30, 10, 66), (0, 30, 0)), (86, (-28, 11, 66), (0, 22, 0)),
                        (116, (-24, 14, 68), (0, 24, 0))]),
    # his end
    "ends": (0, 172, [(0, (30, 18, 66), (0, 26, 0)), (50, (26, 16, 64), (0, 24, 0)), (84, (20, 18, 60), (0, 11, 4)),
                      (110, (18, 20, 60), (0, 12, 4)), (172, (14, 26, 64), (0, 24, 0))]),
    # Crow Call goes on in the space of the crow that comes, wherever that is
    "answers": (56, 112, [(56, (24, 13, 50), (0, 34, 0)), (84, (20, 13, 48), (0, 16, 0)),
                          (112, (15, 15, 47), (0, 15, 0))]),
}
MIDDLE, NEAREST = (0.0, 22.0, 0.0), 40.0       # of him, and how near an eye may come to it
