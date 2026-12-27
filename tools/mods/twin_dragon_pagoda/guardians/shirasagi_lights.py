"""Shirasagi's light: snow and its crystals, the moon, the voice she sings with, the ice of a sleeper.

As the others' (hayate_lights.py): each is one model with a motion of its own, a row a frame from the frame its
command starts at, in her own space or, for what falls on another, in that one's. What leaves her beak or her wings
follows it through the motion it is shown with (shirasagi_moves.where).
"""

import math

import numpy as np

import shirasagi_moves as moves
from bones import Rig
from lights import WHITE, across, begun, crescent, flash, flown, funnel, motes, plume, ribbon, sparks, swish, wave
from pearl_file import Part, angles_of
from pearl_flight import smooth, unit
from pearl_pieces import LIGHT, byte, closing, dim, ease_out, hoop, pulse
from pearl_textures import light_at
from shirasagi_body import joints
from shirasagi_shape import HEAD, JAW
from twin_lights import bloom, frame_of

VIOLET, ICE, PALE = (0.42, 0.24, 1.0), (0.36, 0.62, 1.0), (0.78, 0.88, 1.0)
MOON = (1.0, 0.93, 0.66)
PARTY = np.array([0.0, 0.0, 75.0])      # the middle of the party's line, before her
TIP, THROAT = HEAD + (0.0, -0.1, 12.2), JAW + (0.0, 0.2, 5.0)
FLAT = np.array([[1.0, 0, 0], [0, 0, 1], [0, -1, 0]])       # what stands up, laid on the ground


def path_of(motion, joint, places, first, frames):
    """Where points of her are, a row a frame: (frames, points, 3). The battle draws a fighter a frame ahead of its
    lights."""
    path = moves.where(Rig(joints()), motion, joint, np.array(places))
    return path[np.clip(np.arange(first + 1, first + 1 + frames), 0, len(path) - 1)]


def crystal(part, thick, tint, branches=True, core=WHITE):
    """A snow crystal in the part's x and y, one unit from its middle to its tips."""
    for k in range(6):
        a = math.pi / 3 * k
        way, side = np.array([math.sin(a), math.cos(a), 0.0]), np.array([math.cos(a), -math.sin(a), 0.0])
        if k < 3:
            line = [way * s for s in (-1.0, -0.4, 0.4, 1.0)]
            ribbon(part, line, [thick * 0.3, thick, thick, thick * 0.3], [dim(tint, 0.5), tint, tint, dim(tint, 0.5)],
                   np.ones(3))
            ribbon(part, [line[0], line[3]], [thick * 0.3] * 2, [core] * 2, np.ones(3))
        for at, long in ((0.50, 0.30), (0.76, 0.18)) if branches else ():
            for e in (1, -1):
                start = way * at
                ribbon(part, [start, start + (way * 0.5 + side * 0.866 * e) * long], [thick * 0.6, thick * 0.2],
                       [tint, dim(tint, 0.4)], np.ones(3))


def snow(root, name, t, count, rng, place, begins, lasts, size=(0.9, 1.9), tints=(PALE, ICE, WHITE)):
    """Flakes of snow, every fifth of them a crystal that turns: place(k, its own numbers, how far it has gone)."""
    for k in range(count):
        flake = root.add(Part(f"{name}{k}"))
        begin, own = rng.uniform(*begins), rng.uniform(0, 1, 5)
        u = np.clip((t - begin) / rng.uniform(*lasts), 0, 1)
        big = rng.uniform(*size) * np.sin(math.pi * u) ** 0.5
        flake.track = {"pos": place(k, own, u)}
        if k % 5 == 0:
            big = big * 1.7
            crystal(flake, 0.13, tints[k // 5 % 2], branches=False)
            flake.track["ang"] = np.stack([t * 500 * (own[3] - 0.3), t * 700 * (own[4] - 0.5),
                                           t * 900 * (own[2] - 0.5)],
                                          axis=1)
        else:
            bloom(flake, "star" if k % 5 == 1 else "glow", 1.0, dim(tints[k % 3], 0.85))
        flake.track["scale"] = np.repeat(big[:, None], 3, axis=1)


def feathers(root, name, t, count, rng, place, begins, lasts, long=(1.8, 3.4), colours=(PALE, WHITE, VIOLET)):
    for k in range(count):
        one = root.add(Part(f"{name}{k}"))
        size = rng.uniform(*long)
        plume(one, size, size * 0.36, dim(colours[k % len(colours)], 0.85))
        begin, own = rng.uniform(*begins), rng.uniform(0, 1, 5)
        u = np.clip((t - begin) / rng.uniform(*lasts), 0, 1)
        at = place(k, own, u)
        big = np.sin(math.pi * u) ** 0.5
        turns = flown(at) + np.stack([t * (300 + 700 * own[4]), 0 * t, 3600 * np.sin(t * 0.20 + 9 * own[3])], axis=1)
        one.track = {"pos": at, "ang": turns, "scale": np.repeat(big[:, None], 3, axis=1)}


def shard(root, name, at, way, long, thick, grown, tint=ICE):
    """A crystal of ice that stands on a place and points along a way: six sides and a point, each side of its own
    brightness, light along three of its edges. grown: how large it is, a row a frame."""
    part = root.add(Part(name, tuple(at), angles_of(frame_of(way))))
    ring = [np.array([0.0, math.sin(a), math.cos(a)]) for a in (math.pi / 3 * k for k in range(6))]
    low, high, tip = 0.62 * thick, thick, np.array([long, 0.0, 0.0])
    here = light_at("glow", 0.5, 0.5)
    for k in range(6):
        a, b = ring[k], ring[(k + 1) % 6]
        much = (0.55, 0.16, 0.34, 0.60, 0.20, 0.30)[k]
        dark, lit = byte(*dim(tint, 0.35 * much)), byte(*dim(tint, much))
        top = byte(*dim(PALE, min(1.3 * much, 1)))
        q = [(part, part.corner(p, (0, 1, 0), c), here) for p, c in
             ((a * low, dark), (b * low, dark), (b * high + tip * 0.74, lit), (a * high + tip * 0.74, lit),
              (tip, top))]
        part.face(LIGHT, q[0], q[1], q[2])
        part.face(LIGHT, q[0], q[2], q[3])
        part.face(LIGHT, q[3], q[2], q[4])
        if k % 2 == 0:
            ribbon(part, [a * low, a * high + tip * 0.74, tip], [0.10 * thick, 0.20 * thick, 0.05 * thick],
                   [dim(tint, 0.4), PALE, WHITE], np.ones(3))
    part.track = {"scale": np.stack([grown, 0.25 * (grown > 0) + 0.75 * grown, 0.25 * (grown > 0) + 0.75 * grown],
                                    axis=1)}


def sickle(root, name, at, t, there, big, tilt=24.0):
    """The moon's sickle, upright, its light round it. at: its place, a row a frame."""
    part = root.add(Part(name))
    a = np.radians(np.linspace(-128, 128, 15))
    points = np.stack([-np.cos(a) * 0.86, np.sin(a), 0 * a], axis=1)
    thin = np.sin(np.linspace(0.03, math.pi - 0.03, 15))
    for wide, tint in ((0.40, dim(VIOLET, 0.55)), (0.23, MOON), (0.10, WHITE)):
        ribbon(part, points + np.outer(thin * 0.12, (-1.0, 0, 0)), wide * thin, [tint] * 15, np.ones(3))
    bloom(part, "glow", 2.1, dim(VIOLET, 0.42))
    size = big * there
    part.track = {"pos": at, "ang": np.tile(np.array([0, 0, tilt * 65536 / 360]), (len(t), 1)),
                  "scale": np.repeat(size[:, None], 3, axis=1)}


def sign(root, name, at, t, begin, wide, stays, tint=ICE, thick=0.035):
    """A great snow crystal on the ground, that opens from its middle and thins away."""
    part = root.add(Part(name, tuple(at), angles_of(FLAT)))
    crystal(part, thick, tint)
    size = wide * ease_out((t - begin) / 14, 2.4) * (t > begin)
    gone = 1 - closing(begin + stays * 0.55, begin + stays, t)
    part.track = {"scale": np.stack([size * gone ** 0.2, size * gone ** 0.2, 0.02 + size * gone], axis=1)}


# --- how she comes --------------------------------------------------------------------------------

def descent(first, last):
    """Moonlight stands on her place, with snow in it; she comes down through it, and a crystal opens under her."""
    root, frames, t, rng = begun(first, last, 301)
    opens, lands = moves.OPENS - first, moves.SHE_LANDS - first
    there = smooth(0, 12, t) * (1 - smooth(lands - 4, lands + 18, t))
    funnel(root, "moon", (0.0, 0.0, 0.0), t, there, [(0.5, 15.0), (30.0, 14.0), (70.0, 13.0), (120.0, 12.0)],
           (dim(VIOLET, 0.42), dim(ICE, 0.36)), 2.0)
    sign(root, "sign", (0.0, 0.6, 0.0), t, lands - 8, 27.0, 44)
    wave(root, "opens", (0.0, 30.0, 0.0), t, opens, 34, 20, PALE)
    wave(root, "lands", (0.0, 0.5, 0.0), t, lands, 36, 24, ICE)

    def falls(k, own, u):
        a, r = 2 * math.pi * (own[0] + 0.5 * u), 4 + 15 * own[1]
        return np.stack([np.sin(a) * r, 72 * (1 - u) + 1, np.cos(a) * r], axis=1)
    snow(root, "snow", t, 26, rng, falls, (0, lands - 20), (28, 44))

    def drifts(k, own, u):
        a, r = 2 * math.pi * (own[0] + 0.4 * u), 7 + 22 * ease_out(u, 1.5) * (0.5 + own[1])
        return np.stack([np.sin(a) * r, 40 - 34 * u - 8 * own[2] + 3 * np.sin(9 * u), np.cos(a) * r], axis=1)
    feathers(root, "feather", t, 14, rng, drifts, (opens - 4, opens + 14), (34, 46))
    return [root], frames


# --- her beak -------------------------------------------------------------------------------------

def thrust(first, last):
    """The line her beak leaves in the air, and a star where it strikes."""
    root, frames, t, rng = begun(first, last, 305)
    path = path_of("strike", "head", [TIP], first, frames)[:, 0]
    lands = moves.BEAK_LANDS - first
    swish(root, "line", path[lands - 5:lands + 1], t, lands - 5, 2.0, ICE, stays=8)
    flash(root, "star", path[lands], t, lands - 1, 9.0, 1, 9, tints=(WHITE, ICE))
    sparks(root, "spark", path[lands], t, lands, 7, 12, rng, tints=(WHITE, ICE))
    return [root], frames


# --- her song -------------------------------------------------------------------------------------

def song(first, last):
    """Rings go up from her open beak, one with every note, and snow comes down round her."""
    root, frames, t, rng = begun(first, last, 310)
    path = path_of("song", "head", [THROAT, TIP], first, frames)
    begins, ends = moves.SONG[0] - first, moves.SONG[1] - first
    for k in range(6):
        at = begins + 1 + 9 * k
        way = unit(path[at + 3, 1] - path[at + 3, 0])
        u = np.clip((t - at) / 34, 0, 1)
        ring = root.add(Part(f"note{k}", (0, 0, 0), across((0.5 * (k % 2) - 0.25, 0.1, 1.0))))
        goal = path[at + 3, 1] + way * 4 + ((k % 2 - 0.5) * 34, -16.0, 46.0)
        ring.track = {"pos": path[at + 3, 1] + np.outer(u, goal - path[at + 3, 1])
                      + np.outer(4 * np.sin(6 * u), (0, 1.0, 0))}
        wide = (1.0 + 9 * ease_out(u, 1.4)) * (u > 0) * (u < 1)
        hoop(ring, "ring", (0, 0, 0), dim((VIOLET, PALE, ICE)[k % 3], 0.9), wide,
             wide * (0.80 + 0.20 * closing(0.5, 1, u)), sides=24)
        flake = root.add(Part(f"flake{k}", (0, 0, 0), None))
        crystal(flake, 0.06, (PALE, ICE)[k % 2])
        flake.track = {"pos": ring.track["pos"], "ang": np.stack([0 * t, 0 * t, 260 * t], axis=1),
                       "scale": np.repeat((0.62 * wide)[:, None], 3, axis=1)}
    heart = root.add(Part("heart"))
    bloom(heart, "glow", 1.0, dim(VIOLET, 0.95))
    much = smooth(begins - 2, begins + 4, t) * (1 - smooth(ends - 2, ends + 8, t)) * (1 + 0.25 * np.sin(t * 0.52))
    heart.track = {"pos": path[:, 0], "scale": np.repeat(5.0 * much[:, None], 3, axis=1)}

    def falls(k, own, u):
        a, r = 2 * math.pi * own[0] + 0.8 * u, 9 + 26 * own[1]
        return np.stack([np.sin(a) * r, 60 - (46 + 12 * own[2]) * u, np.cos(a) * r - 4], axis=1)
    snow(root, "snow", t, 22, rng, falls, (begins - 4, ends - 26), (30, 44))
    return [root], frames


def drowse(first, last):
    """On the one she sings to, in that one's space: a small moon over the head, and rings that sink and close."""
    root, frames, t, rng = begun(first, last, 311)
    there = smooth(2, 14, t) * (1 - smooth(frames - 14, frames - 3, t))
    at = np.stack([1.4 * np.sin(t * 0.09), 27 + 1.2 * np.sin(t * 0.13), 0 * t], axis=1)
    sickle(root, "moon", at, t, there, 4.6)
    for k in range(4):
        begin = 6 + 9 * k
        u = np.clip((t - begin) / 26, 0, 1)
        ring = root.add(Part(f"ring{k}"))
        ring.track = {"pos": np.stack([0 * u, 24 - 23 * u, 0 * u], axis=1)}
        wide = (13 - 6.5 * smooth(0, 1, u)) * (u > 0) * (u < 1)
        hoop(ring, "ring", (0, 0, 0), dim((VIOLET, ICE)[k % 2], 0.9), wide,
             wide * (0.78 + 0.22 * closing(0.6, 1, u)), sides=22)

    def sinks(k, own, u):
        a, r = 2 * math.pi * own[0] + 3.2 * u, 3 + 6 * own[1]
        return np.stack([np.sin(a) * r, 25 - 22 * u * (0.6 + 0.4 * own[2]), np.cos(a) * r], axis=1)
    motes(root, "mote", t, 26, rng, sinks, (MOON, PALE, VIOLET), size=(1.1, 2.3), begins=(4, frames - 34),
          lasts=(20, 30))
    return [root], frames


# --- the storm of her wings -----------------------------------------------------------------------

def frost(first, last):
    """Three beats of her wings, three fronts of snow over the party; where the last one comes down, ice stands up
    out of a crystal on the ground."""
    root, frames, t, rng = begun(first, last, 320)
    for k, lands in enumerate(moves.SWEEPS):
        a = lands - first
        for j in range(3):
            blade = root.add(Part(f"front{k} {j}"))
            crescent(blade, 130, 0.05, (ICE, PALE, VIOLET)[j])
            u = np.clip((t - a - 2 * j + 2) / 20, 0, 1)
            start, goal = np.array([0.0, 26.0, 14.0]), np.array([(j - 1) * 30.0 * (1 - 2 * (k % 2)), 6.0 + 5 * j,
                                                                 112.0])
            big = (8 + 32 * ease_out(u, 1.3)) * (u > 0) * (u < 1) * (1 - closing(0.72, 1, u))
            lean = angles_of(frame_of(goal - start, (0.30 * (j - 1), 1.0, 0.0)))
            blade.track = {"pos": start + (goal - start) * u[:, None], "ang": np.tile(lean, (frames, 1)),
                           "scale": np.repeat(big[:, None], 3, axis=1)}

        def blown(i, own, u, k=k):
            x = (own[0] - 0.5) * (24 + 96 * u)
            return np.stack([x + 5 * np.sin(6 * u + i), 30 - 24 * u * own[1] + 7 * np.sin(math.pi * u + own[2]),
                             8 + (92 + 26 * own[3]) * u], axis=1)
        snow(root, f"snow{k} ", t, 24, rng, blown, (a - 3, a + 7), (16, 24), size=(1.1, 2.6))
    stands = moves.SWEEPS[2] + 9 - first
    sign(root, "sign", tuple(PARTY + (0, 0.6, 0)), t, stands - 6, 46.0, 40)
    wave(root, "ground", tuple(PARTY + (0, 0.5, 0)), t, stands, 54, 22, ICE, sides=26)
    for k in range(15):                 # the ice, from the middle outward
        x, z = (k - 7) * 6.6 + rng.uniform(-1.5, 1.5), rng.uniform(-7, 7)
        begin = stands + abs(k - 7) * 0.7
        up = ease_out((t - begin) / 5, 2.4) * (t > begin) * (1 - closing(stands + 17, stands + 26, t))
        shard(root, f"ice{k}", PARTY + (x, 0.0, z), unit((0.045 * x / 6.6 + rng.uniform(-0.2, 0.2), 1.0,
                                                          rng.uniform(-0.25, 0.25))),
              rng.uniform(13, 25) * (1.12 - 0.05 * abs(k - 7)), rng.uniform(1.6, 2.7), up, (ICE, VIOLET)[k % 3 == 2])
    sparks(root, "spark", tuple(PARTY + (0, 9, 0)), t, stands + 1, 14, 40, rng, size=(1.4, 2.8), tints=(WHITE, ICE))
    return [root], frames


# --- the dream that freezes -----------------------------------------------------------------------

def mantle(first, last):
    """Under her wings it is night, with a moon in it; then her beak strikes, and light leaves it."""
    root, frames, t, rng = begun(first, last, 330)
    path = path_of("dream", "head", [TIP, THROAT], first, frames)
    begins, lands = moves.MANTLES - first, moves.STAB - first
    there = smooth(begins - 6, begins + 8, t) * (1 - smooth(lands - 9, lands - 3, t))
    sickle(root, "moon", np.stack([0 * t, 14.0 + 1.0 * np.sin(t * 0.12), 21.0 + 0 * t], axis=1), t, there, 5.6)

    def under(k, own, u):
        a, r = 2 * math.pi * own[0] + 2.0 * u, 12 * (1 - 0.8 * u) + 2 * own[1]
        return np.stack([np.sin(a) * r, 3 + 20 * own[2] * (1 - u) + 11 * u, 20 + np.cos(a) * r * 0.7], axis=1)
    motes(root, "mote", t, 20, rng, under, (PALE, VIOLET, ICE), begins=(begins - 6, lands - 26), lasts=(16, 26))
    wave(root, "ground", (0.0, 0.5, 14.0), t, begins, 30, 26, VIOLET)
    swish(root, "line", path[lands - 5:lands + 1, 0], t, lands - 5, 2.4, PALE, stays=9)
    flash(root, "flash", path[lands, 0], t, lands - 1, 13.0, 1, 11, tints=(WHITE, VIOLET))
    return [root], frames


BREAKS = moves.STAB - 32        # how many frames the ice of the dream stands before her beak breaks it


def ice(first, last):
    """In the sleeper's space: ice grows out of the ground round them, stands, and breaks."""
    root, frames, t, rng = begun(first, last, 331)
    whole = (t < BREAKS).astype(float)
    sign(root, "sign", (0.0, 0.6, 0.0), t, 0, 19.0, 52, VIOLET, 0.05)
    for k in range(11):
        a = 2 * math.pi * (k + rng.uniform(-0.25, 0.25)) / 11
        r = 5.2 + 3.2 * (k % 2)
        begin = 2 + 1.9 * ((k * 4) % 11)
        up = ease_out((t - begin) / 9, 2.2) * (t > begin) * whole
        shard(root, f"ice{k}", (math.sin(a) * r, 0.0, math.cos(a) * r),
              unit((math.sin(a) * (0.10 + 0.22 * (k % 2)), 1.0, math.cos(a) * (0.10 + 0.22 * (k % 2)))),
              (23.0 if k % 2 == 0 else 14.0) * rng.uniform(0.85, 1.12), 2.5 if k % 2 == 0 else 1.9, up,
              (ICE, VIOLET)[k % 3 == 1])
    glow = root.add(Part("glow", (0.0, 10.0, 0.0)))
    bloom(glow, "glow", 13.0, dim(VIOLET, 0.55))
    glow.track = {"scale": np.repeat((smooth(0, 24, t) * whole * (1 + 0.1 * np.sin(t * 0.5)))[:, None], 3, axis=1)}

    def closes(k, own, u):
        a, r = 2 * math.pi * own[0] + 1.5 * u, 24 * (1 - u) ** 1.4 + 3
        return np.stack([np.sin(a) * r, 2 + 24 * own[1] * (1 - 0.4 * u), np.cos(a) * r], axis=1)
    snow(root, "snow", t, 16, rng, closes, (0, BREAKS - 18), (14, 20))
    flash(root, "flash", np.array([0.0, 11.0, 0.0]), t, BREAKS - 1, 30.0, 1, 14, tints=(WHITE, ICE))
    for k in range(3):
        wave(root, f"ring{k}", (0.0, 0.5 + 5 * k, 0.0), t, BREAKS + 2 * k, 38 - 6 * k, 18, (PALE, ICE, VIOLET)[k])
    for k in range(16):                 # the pieces it goes in
        bit = root.add(Part(f"bit{k}"))
        a, own = 2 * math.pi * k / 16 + rng.uniform(-0.2, 0.2), rng.uniform(0, 1, 4)
        ribbon(bit, [(-1, 0, 0), (0, 0.1, 0), (1, 0, 0)], [0.0, 0.42, 0.0], [ICE, PALE, WHITE], np.ones(3))
        u = np.clip((t - BREAKS) / (18 + 10 * own[0]), 0, 1)
        far = 6 + (16 + 18 * own[1]) * (1 - (1 - u) ** 1.7)
        at = np.stack([np.sin(a) * far, np.maximum(6 + 13 * own[2] + 26 * u - 52 * u * u, 0.4), np.cos(a) * far],
                      axis=1)
        big = (1.4 + 2.2 * own[3]) * (u > 0) * (1 - closing(0.5, 1, u))
        bit.track = {"pos": at, "ang": np.stack([t * 2600 * own[1], t * 3400 * own[2], t * 3000 * own[3]], axis=1),
                     "scale": np.repeat(big[:, None], 3, axis=1)}
    sparks(root, "spark", (0.0, 9.0, 0.0), t, BREAKS, 14, 26, rng, size=(1.4, 2.8), tints=(WHITE, ICE))
    return [root], frames


# --- her Moon Feather -----------------------------------------------------------------------------

def moonlight(first, last):
    """She draws a Moon Feather, lifts it, and it goes up from her beak as a moon whose light falls on her."""
    root, frames, t, rng = begun(first, last, 340)
    tip = path_of("feather", "head", [TIP], first, frames)[:, 0]
    takes, lifts = moves.PLUCK - first, moves.SHAKE - first
    flash(root, "takes", tip[takes], t, takes - 1, 7.0, 2, 10, tints=(WHITE, VIOLET))
    held = smooth(takes, takes + 4, t) * (1 - smooth(lifts + 10, lifts + 14, t))
    quill = root.add(Part("held"))
    plume(quill, 5.0, 1.6, PALE)
    bloom(quill, "glow", 4.0, dim(MOON, 0.7))
    rises = tip + np.outer(9 * smooth(lifts, lifts + 14, t) ** 1.4, (0, 1.0, 0))
    quill.track = {"pos": rises, "ang": np.tile(angles_of(frame_of((0.5, 0.8, 0.2))), (frames, 1)),
                   "scale": np.repeat(held[:, None], 3, axis=1)}
    there = smooth(lifts + 8, lifts + 20, t) * (1 - smooth(frames - 14, frames - 3, t))
    top = np.array([0.0, 50.0, -7.0])
    sickle(root, "moon", np.tile(top, (frames, 1)), t, there, 14.0)
    funnel(root, "light", (0.0, 0.0, 0.0), t, there, [(0.5, 19.0), (22.0, 16.0), (44.0, 12.0), (66.0, 7.0)],
           (dim(VIOLET, 0.36), dim(MOON, 0.20)), 2.6)
    for k in range(3):
        u = np.clip((t - lifts - 10 - 11 * k) / 22, 0, 1)
        wide = 28 * (1 - 0.8 * u) * (u > 0) * (u < 1)
        hoop(root, f"ring{k}", (0.0, 0.6 + 0.1 * k, 0.0), dim((VIOLET, PALE, MOON)[k], 0.8), wide,
             wide * (0.82 + 0.18 * closing(0.5, 1, u)), sides=26)

    def showers(k, own, u):
        a, r = 2 * math.pi * own[0] + 1.6 * u, 3 + 14 * u ** 0.6 * (0.3 + own[1])
        return np.stack([np.sin(a) * r, 64 * (1 - u) + 2, np.cos(a) * r - 2], axis=1)
    motes(root, "mote", t, 34, rng, showers, (MOON, PALE, VIOLET, WHITE), begins=(lifts + 10, frames - 34),
          lasts=(22, 32))
    return [root], frames


# --- her end --------------------------------------------------------------------------------------

def passing(first, last):
    """She lies down to sleep; snow falls on her, the moon stands over her, and she goes up into it as feathers."""
    root, frames, t, rng = begun(first, last, 350)
    lies, lifts = 74 - first, 104 - first
    wave(root, "ground", (0.0, 0.5, 0.0), t, lies - 6, 32, 24, ICE)
    sign(root, "sign", (0.0, 0.6, 0.0), t, lies, 26.0, 80, VIOLET)
    there = smooth(lies - 10, lies + 10, t) * (1 - smooth(frames - 26, frames - 4, t))
    sickle(root, "moon", np.tile((0.0, 35.0, -12.0), (frames, 1)), t, there, 8.0)

    def falls(k, own, u):
        a, r = 2 * math.pi * own[0] + 0.6 * u, 3 + 24 * own[1]
        return np.stack([np.sin(a) * r, 56 * (1 - u) + 1, np.cos(a) * r], axis=1)
    snow(root, "snow", t, 30, rng, falls, (0, frames - 50), (34, 48))

    def away(k, own, u):
        a, r = 2 * math.pi * (own[0] + 0.7 * u), (3 + 9 * own[1]) * (1 + 0.6 * np.sin(math.pi * u)) * (1 - 0.7 * u)
        return np.stack([np.sin(a) * r, 3 + 9 * own[2] + (40 - 9 * own[2]) * u ** 1.2, np.cos(a) * r - 8 * u], axis=1)
    feathers(root, "feather", t, 36, rng, away, (lifts - 6, lifts + 22), (28, 38), (2.0, 4.0))
    glow = root.add(Part("glow", (0.0, 8.0, 0.0)))
    bloom(glow, "glow", 17.0, dim(VIOLET, 0.6))
    glow.track = {"scale": np.repeat(pulse(t, lifts - 4, 12, 34)[:, None], 3, axis=1)}
    return [root], frames


# Each light: what makes it, and the frames of its scene it is shown for.
SHOWN = {
    "descent": (descent, 0, 96), "thrust": (thrust, 18, 42), "song": (song, 26, 106), "drowse": (drowse, 0, 62),
    "frost": (frost, 34, 122), "mantle": (mantle, 14, 82), "ice": (ice, 0, 66), "moonlight": (moonlight, 24, 108),
    "passing": (passing, 40, 156),
}

# Each shot: its first and last frame, then (frame, eye, target); between those it glides (shots.py).
SHOTS = {
    # Lullaby: before her while she sings, then the one she sings to, in that one's space
    "sings": (0, 54, [(0, (34, 26, 68), (0, 32, 4)), (54, (26, 26, 80), (0, 37, 8))]),
    "sleeps": (54, 114, [(54, (26, 20, 46), (0, 16, 0)), (114, (14, 24, 48), (0, 15, 0))]),
    # Frost Wing: low before her as she opens, then from behind and above what it does to the party
    "opens": (0, 41, [(0, (-34, 16, 70), (0, 28, 0)), (41, (-18, 12, 80), (0, 34, 0))]),
    "snows": (41, 126, [(41, (-46, 66, -44), (2, 24, 44)), (126, (-40, 60, -52), (2, 12, 52))]),
    # Frozen Dream: her wings close before her, the ice closes round the sleeper; she strikes, and it breaks
    "closes": (0, 36, [(0, (36, 26, 64), (0, 28, 4)), (36, (30, 20, 66), (0, 22, 8))]),
    "freezes": (36, 58, [(36, (30, 9, 50), (0, 13, 0)), (58, (26, 11, 52), (0, 14, 0))]),
    "stabs": (58, 67, [(58, (54, 22, 36), (0, 26, 14)), (67, (52, 21, 38), (0, 25, 18))]),
    "breaks": (67, 114, [(67, (-28, 14, 52), (0, 12, 0)), (114, (-22, 20, 58), (0, 10, 0))]),
    # Moon Feather
    "plucks": (0, 114, [(0, (30, 26, 62), (2, 34, 0)), (40, (38, 30, 58), (4, 36, -2)),
                        (62, (16, 24, 82), (0, 38, 0)),
                        (114, (-8, 28, 86), (0, 34, 0))]),
    # her end
    "ends": (0, 170, [(0, (32, 22, 66), (0, 30, 0)), (44, (26, 18, 66), (0, 28, 0)), (80, (24, 20, 60), (2, 11, 0)),
                      (112, (22, 22, 60), (0, 13, 0)), (170, (12, 24, 68), (0, 32, -2))]),
}
MIDDLE, NEAREST = (0.0, 24.0, 2.0), 40.0       # of her, and how near an eye may come to it
