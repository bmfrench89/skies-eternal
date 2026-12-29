"""The ship's crow's light: the air under its wings as it brakes, its claws, what they leave on the one struck, and
the feathers it comes apart in.

As Cinder Moll's (moll_lights.py): each is one model with a motion of its own, a row a frame from the frame its
command starts at, in the crow's own space or, for what falls on another, in that one's. Light can only be added, so
its black feathers fly as dark blue and violet ones.
"""

import math

import numpy as np

from lights import begun, crescent, dust, flash, motes, plume, sparks, wave
from pearl_file import Part, angles_of
from pearl_flight import smooth
from pearl_pieces import closing, dim, ease_out, pulse
from people import turned      # noqa: I001  (it finds the folder of the next)
from twin_lights import bloom, frame_of

WHITE, PALE, SEA = (0.92, 0.97, 1.0), (0.62, 0.82, 1.0), (0.18, 0.40, 1.0)
DEEP, VIOLET = (0.08, 0.14, 0.68), (0.40, 0.18, 0.80)


def feathers(root, name, at, t, begin, count, reach, rng, lasts=(20, 32), long=2.4):
    """Loose feathers that are thrown out, turn over and sink."""
    for k in range(count):
        own = rng.uniform(0, 1, 6)
        part = root.add(Part(f"{name}{k}"))
        plume(part, long * (0.7 + 0.6 * own[5]), 0.95, (SEA, DEEP, VIOLET)[k % 3])
        u = np.clip((t - begin - rng.uniform(0, 2)) / rng.uniform(*lasts), 0, 1)
        go = 1 - (1 - u) ** 2.4
        a = 2 * math.pi * (k + own[0]) / count
        out = np.array([math.sin(a), own[1] - 0.2, math.cos(a)]) * reach * (0.5 + 0.5 * own[2])
        where = np.asarray(at, float) + out * go[:, None]
        where[:, 0] += 1.1 * np.sin(7 * u + 6 * own[3]) * u
        where[:, 1] = np.maximum(where[:, 1] - 7.0 * u * u, 0.5)
        turns = np.stack([0.9 * np.sin(9 * u + 5 * own[4]), a + 3 * u, 0.7 * np.sin(8 * u + 4 * own[3])], axis=1)
        big = (u > 0) * (1 - smooth(0.6, 1.0, u))
        part.track = {"pos": where, "ang": turns * 65536 / (2 * math.pi),
                      "scale": np.repeat(big[:, None], 3, axis=1)}


def upright(root, name, at):
    """A part in which a flat ring stands and faces the party."""
    return root.add(Part(name, at, angles_of(turned(90, 0, 0))))


def cut(root, name, t, begin, at, lean):
    """One quick cut across the one struck, seen from the front: dark blue, with a thin bright edge."""
    way = np.array([math.cos(math.radians(lean)), math.sin(math.radians(lean)), 0.0])
    at = np.array(at, float)
    blade = root.add(Part(name, turn=angles_of(frame_of(way, (0.0, 0.0, 1.0)))))
    plume(blade, 1.0, 0.16, DEEP)
    plume(blade, 0.9, 0.08, SEA)
    plume(blade, 0.6, 0.02, PALE)
    u = np.clip((t - begin) / 9, 0, 1)
    long = 13.0 * ease_out(u * 2.5, 2.0) * (u > 0) * (u < 1)
    thick = long * (1 - 0.8 * u)
    blade.track = {"pos": at + way * (5.0 * (u - 0.4))[:, None], "scale": np.stack([long, thick, thick], axis=1)}
    bow = upright(root, name + " bow", tuple(at))
    arc = bow.add(Part(name + " arc", turn=angles_of(turned(0, -lean, 0))))
    crescent(arc, 120.0, 0.11, DEEP, SEA)
    wide = 6.0 * ease_out(u * 2, 2.0) * (u > 0) * (1 - closing(0.35, 1.0, u))
    arc.track = {"scale": np.repeat(wide[:, None], 3, axis=1)}


# --- how it comes ---------------------------------------------------------------------------------

def arrival(first, last):
    """It falls out of the sky with a streak behind it, and throws the air down as it spreads its wings."""
    root, frames, t, rng = begun(first, last, 901)
    brakes = 26 - first
    for k, x in enumerate((-2.2, 0.0, 2.2)):
        streak = root.add(Part(f"streak{k}", turn=angles_of(frame_of((-0.05 * x, 0.72, -0.62)))))
        plume(streak, 1.0, 0.07, (SEA, PALE, VIOLET)[k])
        long = 15.0 * pulse(t, brakes - 9 - k, 8, 9)
        at = np.array([2.0 + x, 16.0, -9.0])
        streak.track = {"pos": np.broadcast_to(at, (frames, 3)), "scale": np.repeat(long[:, None], 3, axis=1)}
    for k, lag in enumerate((0, 5)):
        wave(root, f"air{k}", (0.0, 9.0, 0.0), t, brakes + lag, 8, 12, dim(PALE, 0.5))
    wave(root, "ground", (0.0, 0.5, 0.0), t, brakes + 3, 11, 14, dim(SEA, 0.6))
    feathers(root, "feather", (0.0, 12.0, 0.0), t, brakes, 4, 8.0, rng)
    return [root], frames


# --- its claws ------------------------------------------------------------------------------------

def swipe(first, last):
    """Two thin arcs of dark blue where its claws go through."""
    root, frames, t, rng = begun(first, last, 911)
    hits = 20 - first
    for k, x in enumerate((-1.4, 1.4)):
        side = root.add(Part(f"rake{k}", (x, 8.8, 6.0), angles_of(turned(0, 0, 78 + 10 * k))))
        arc = side.add(Part(f"rake{k} arc", turn=angles_of(turned(-20, 0, 0))))
        crescent(arc, 130.0, 0.09, SEA, PALE)
        wide = 5.0 * pulse(t, hits - 2 + k, 3, 8)
        arc.track = {"scale": np.repeat(wide[:, None], 3, axis=1)}
    sparks(root, "spark", (0.0, 8.2, 7.0), t, hits, 7, 6, rng, size=(0.5, 1.0), tints=(WHITE, PALE))
    return [root], frames


def cuts(first, last):
    """Two quick dark-blue cuts on the one who is struck, and three loose feathers, in that one's space."""
    root, frames, t, rng = begun(first, last, 912)
    for k, (lean, side) in enumerate(((40, -0.8), (138, 0.8))):
        begin = 6 * k
        cut(root, f"cut{k}", t, begin, (side, 8.0, 3.0), lean)
        flash(root, f"mark{k}", (side, 8.0, 2.5), t, begin, 3.0, 1, 6, tints=(PALE, SEA))
        sparks(root, f"spark{k} ", (side, 8.0, 2.0), t, begin, 5, 7, rng, tints=(WHITE, SEA))
    feathers(root, "feather", (0.0, 9.0, 3.5), t, 5, 3, 6.0, rng, (20, 30), 3.0)
    return [root], frames


# --- its end --------------------------------------------------------------------------------------

def passing(first, last):
    """It bursts into feathers where it is struck, sheds a few more as it tumbles, and goes as embers and feathers,
    as she does."""
    root, frames, t, rng = begun(first, last, 941)
    struck, lies, goes = 5 - first, 32 - first, 40 - first
    flash(root, "struck", (0.0, 13.0, 1.0), t, struck, 3.5, 2, 9, tints=(WHITE, SEA))
    feathers(root, "burst", (0.0, 13.0, 0.0), t, struck, 6, 9.0, rng, (24, 36))
    feathers(root, "shed", (0.0, 9.0, -1.0), t, 17 - first, 3, 5.0, rng)
    dust(root, "dust", (0.0, 0.0, 0.0), t, lies, 6, 7, 2.4, rng)

    def away(k, own, u):                # it was one of a ghost ship's crew
        a, r = 2 * math.pi * own[0], 4 * math.sqrt(own[1])
        return np.stack([math.sin(a) * r + 1.2 * np.sin(u * 5 + a), 1 + (8 + 14 * own[2]) * u ** 1.2,
                         math.cos(a) * r + 1.2 * np.cos(u * 4 + a)], axis=1)
    motes(root, "away", t, 14, rng, away, (PALE, SEA, DEEP), size=(0.6, 1.3), begins=(goes, goes + 8),
          lasts=(18, 26))
    feathers(root, "last", (0.0, 4.0, 0.0), t, goes + 2, 5, 8.0, rng, (24, 32))
    glow = root.add(Part("glow", (0.0, 3.0, 0.0)))
    bloom(glow, "glow", 7.0, dim(DEEP, 0.7))
    glow.track = {"scale": np.repeat((pulse(t, goes, 8, 20) * smooth(goes, goes + 2, t))[:, None], 3, axis=1)}
    return [root], frames


# Each light: what makes it, and the frames of its scene it is shown for.
SHOWN = {"arrival": (arrival, 10, 60), "swipe": (swipe, 14, 34), "cuts": (cuts, 0, 40), "passing": (passing, 2, 76)}

# Its one shot: its first and last frame, then (frame, eye, target). The battle's own camera would undo the fade it
# goes with (docs/modding/models.md), so its end has one.
SHOTS = {"ends": (0, 84, [(0, (-19, 15, 34), (0, 11, 0)), (30, (-17, 13, 32), (0, 5, 0)),
                          (84, (-12, 14, 32), (0, 6, 0))])}
MIDDLE, NEAREST = (0.0, 8.0, 0.0), 22.0        # of it, and how near an eye may come to it
