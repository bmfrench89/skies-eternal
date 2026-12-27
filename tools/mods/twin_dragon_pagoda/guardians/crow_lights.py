"""The crows' light: the wind they come with, the feathers they throw, and those they leave.

As Hayate's (hayate_lights.py), and quicker.
"""

import math

import numpy as np

import crow_moves as moves
from bones import Rig
from crow_body import held, joints
from hayate_lights import BLUE, PALE, SKY, feathers
from hayate_shape import HANDLE
from lights import WHITE, begun, flash, flown, plume, ribbon, sparks, swish, wave
from pearl_file import Part, angles_of
from pearl_flight import unit
from pearl_pieces import closing, dim, ease_out
from twin_lights import frame_of


def swoop(first, last):
    """It brakes over its place: a gust goes out, and a few feathers fall."""
    root, frames, t, rng = begun(first, last, 301)
    stops = 22 - first
    wave(root, "gust", (0.0, 10.0, 0.0), t, stops, 24, 16, PALE, sides=22)
    wave(root, "ground", (0.0, 0.5, 0.0), t, stops + 3, 22, 18, SKY, sides=22)
    flash(root, "light", np.array([0.0, 13.0, 0.0]), t, stops - 1, 13.0, 2, 10, tints=(WHITE, SKY))

    def falls(k, own, u):
        a = 2 * math.pi * own[0]
        r = 6 + 14 * ease_out(u, 1.6) * (0.4 + own[1])
        return np.stack([math.sin(a) * r + 2 * np.sin(u * 7 + a), 20 - (14 + 6 * own[2]) * u, math.cos(a) * r],
                        axis=1)
    feathers(root, "feather", t, 10, rng, falls, (stops, stops + 8), (20, 28), (1.0, 1.9))
    return [root], frames


def knock(first, last):
    """The head of its staff comes down."""
    root, frames, t, rng = begun(first, last, 302)
    head = held(HANDLE - (13.0, 0, 0))
    path = moves.where(Rig(joints()), "strike", "staff", head)[:, 0]
    path = path[np.clip(np.arange(first + 1, first + 1 + frames), 0, len(path) - 1)]
    lands = moves.ROD_LANDS - first
    swish(root, "edge", path[:lands + 2], t, 0, 1.8, SKY, stays=7)
    sparks(root, "spark", path[lands], t, lands, 5, 9, rng, size=(0.8, 1.6), tints=(WHITE, SKY))
    return [root], frames


FLIES = 10          # how many frames a dart takes

MEETS = np.array([0.0, 9.0, 58.0])      # where the one it means stands: a crow is a row nearer than Hayate


def darts(first, last):
    """Three feathers out of its wings, each with a thread of wind after it."""
    root, frames, t, rng = begun(first, last, 303)
    leaves = moves.DART_LEAVES - first
    flash(root, "flash", np.array([0.0, 20.0, 6.0]), t, leaves - 1, 11.0, 1, 8, tints=(WHITE, SKY))
    for k in range(3):
        start = np.array([(k - 1) * 11.0, 20.0 + 2.5 * (k % 2), 6.0])
        goal = MEETS + ((k - 1) * 2.5, 1.5 * (k % 2), 0.0)
        u = np.clip((t - leaves - 1.5 * k) / FLIES, 0, 1)
        at = start + (goal - start) * u[:, None]
        at[:, 0] += (k - 1) * 7 * np.sin(math.pi * u)
        shown = ((u > 0) & (u < 1)).astype(float)
        dart = root.add(Part(f"dart{k}"))
        plume(dart, 4.4, 1.5, WHITE)
        plume(dart, 5.6, 2.4, dim(SKY, 0.8))
        long = 26.0
        points = np.zeros((6, 3))
        points[:, 0] = np.linspace(-1.0, 0.0, 6)
        grows = np.linspace(0, 1, 6)
        tail = root.add(Part(f"tail{k}"))
        ribbon(tail, points, 0.95 * grows, [dim(BLUE, 0.2 + 0.8 * g) for g in grows], (long, 1.0, 1.0))
        turns = flown(at, np.where(shown[:, None] > 0, np.gradient(at, axis=0), 0))
        dart.track = {"pos": at, "ang": turns + np.stack([t * 5200, 0 * t, 0 * t], axis=1),
                      "scale": np.repeat(shown[:, None], 3, axis=1)}
        grown = np.clip(u * 3, 0, 1) * shown
        tail.track = {"pos": at, "ang": turns, "scale": np.stack([long * grown, shown, shown], axis=1)}
    return [root], frames


def pierced(first, last):
    """Where the darts strike, one after another, in the space of the one they mean."""
    root, frames, t, rng = begun(first, last, 304)
    for k, (x, y) in enumerate(((-2.5, 9.0), (0.0, 10.5), (2.5, 9.0))):
        begin = 1 + 1.5 * k
        flash(root, f"flash{k} ", np.array([x, y, 1.0]), t, begin, 10.0 - k, 1, 9, tints=(WHITE, SKY))
        way = unit((x * 0.2, 0.55, -1.0))
        stuck = root.add(Part(f"line{k}", (x, y, 1.0), angles_of(frame_of(way))))
        points = np.zeros((4, 3))
        points[:, 0] = np.linspace(-1, 1, 4)
        ribbon(stuck, points, [0.0, 0.8, 0.8, 0.0], [SKY] * 4, (9.0, 1.0, 1.0))
        out = ease_out((t - begin) / 3, 2) * (t > begin) * (1 - closing(begin + 4, begin + 12, t))
        stuck.track = {"scale": np.stack([9.0 * out, out, out], axis=1)}
    wave(root, "ground", (0.0, 0.5, 0.0), t, 2, 18, 16, SKY, sides=22)
    sparks(root, "spark", (0.0, 9.0, 0.0), t, 2, 7, 12, rng, size=(0.9, 1.8), tints=(WHITE, SKY))
    return [root], frames


def scatter(first, last):
    """What is left of it: feathers, and the wind that takes them."""
    root, frames, t, rng = begun(first, last, 305)
    lies = 30 - first
    wave(root, "ground", (0.0, 0.5, 0.0), t, lies, 20, 16, SKY, sides=22)
    flash(root, "light", np.array([0.0, 4.0, 2.0]), t, lies + 10, 13.0, 4, 16, tints=(WHITE, SKY))

    def away(k, own, u):
        a, r = 2 * math.pi * (own[0] + 0.9 * u), 2 + 12 * ease_out(u, 1.5) * (0.4 + own[1])
        return np.stack([np.sin(a) * r, 2 + (18 + 24 * own[2]) * u ** 1.2, 2 + np.cos(a) * r], axis=1)
    feathers(root, "feather", t, 18, rng, away, (lies + 6, lies + 20), (24, 32), (1.2, 2.4))
    return [root], frames


SHOWN = {"swoop": (swoop, 14, 58), "knock": (knock, 12, 36), "darts": (darts, 18, 46), "pierced": (pierced, 0, 24),
         "scatter": (scatter, 24, 88)}
SHOTS = {
    # Feather Dart: from behind its shoulder, after the feathers
    "looses": (18, 62, [(18, (-40, 34, -22), (4, 14, 34)), (62, (-37, 31, -26), (4, 11, 42))]),
    # its end: its fade needs a camera of the scene's own (docs/modding/models.md, "Its scenes")
    "ends": (0, 98, [(0, (26, 20, 52), (0, 13, 0)), (30, (24, 21, 50), (0, 6, 2)), (98, (18, 24, 50), (0, 9, 2))]),
}
MIDDLE, NEAREST = (0.0, 14.0, 0.0), 30.0
