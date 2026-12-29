"""High Ansa's light: her dart feathers, the rings of her bell, the sun off her spyglass, and what it all does.

As Cinder Moll's (moll_lights.py): each is one model with a motion of its own, a row a frame from the frame its
command starts at, in her own space or, for what falls on another, in that one's. What leaves her hand, her bell or
her lens follows them through the motion it is shown with (ansa_moves.where). Light can only be added, so her black
feathers fly as dark blue ones.
"""

import math

import numpy as np

import ansa_moves as moves
from ansa_body import GRIP_L, LENS, along_tube, held, joints
from people import unit     # noqa: I001  (it finds the folder of the next)
from bones import Rig, turned
from lights import beam, begun, crescent, dust, flash, flown, motes, plume, sparks, wave
from pearl_file import Part, angles_of
from pearl_flight import smooth
from pearl_pieces import closing, dim, ease_out, hoop, pulse
from twin_lights import bloom, frame_of

WHITE, SUN, GOLD = (1.0, 0.99, 0.92), (1.0, 0.90, 0.50), (1.0, 0.66, 0.18)
PALE, SEA, DEEP = (0.66, 0.86, 1.0), (0.24, 0.52, 1.0), (0.12, 0.20, 0.72)
LENS_AT = along_tube(LENS + 0.2)
BELL_AT = GRIP_L + np.array([0.0, -3.0, 0.0])
HAND_AT = held((0.0, 3.2, -0.8), 1)
MEETS, FLIES = moves.MEETS, moves.FLIES


def path_of(motion, joint, at, first, frames):
    """Where a point of her is, a row a frame. The battle draws a fighter a frame ahead of its lights."""
    path = moves.where(Rig(joints()), motion, joint, at)[:, 0]
    return path[np.minimum(np.arange(first + 1, first + 1 + frames), len(path) - 1)]


def feathers(root, name, at, t, begin, count, reach, rng, lasts=(20, 32), long=3.4):
    """Loose feathers that are thrown out, turn over and sink."""
    for k in range(count):
        own = rng.uniform(0, 1, 6)
        part = root.add(Part(f"{name}{k}"))
        plume(part, long * (0.7 + 0.6 * own[5]), 0.95, (SEA, DEEP, PALE)[k % 3])
        u = np.clip((t - begin - rng.uniform(0, 2)) / rng.uniform(*lasts), 0, 1)
        go = 1 - (1 - u) ** 2.4
        a = 2 * math.pi * (k + own[0]) / count
        out = np.array([math.sin(a), own[1] - 0.2, math.cos(a)]) * reach * (0.5 + 0.5 * own[2])
        where = np.asarray(at, float) + out * go[:, None]
        where[:, 0] += 1.6 * np.sin(7 * u + 6 * own[3]) * u
        where[:, 1] = np.maximum(where[:, 1] - 9.0 * u * u, 0.6)
        turns = np.stack([0.9 * np.sin(9 * u + 5 * own[4]), a + 3 * u, 0.7 * np.sin(8 * u + 4 * own[3])], axis=1)
        big = (u > 0) * (1 - smooth(0.6, 1.0, u))
        part.track = {"pos": where, "ang": turns * 65536 / (2 * math.pi),
                      "scale": np.repeat(big[:, None], 3, axis=1)}


def star(root, name, path, t, begin, big, rise=2, fall=14, tints=(WHITE, SUN)):
    """A flash that stays where a point of her goes, with long rays."""
    heart = root.add(Part(name))
    bloom(heart, "star", 1.5, tints[0])
    bloom(heart, "glow", 0.8, tints[1])
    size = big * pulse(t, begin, rise, fall)
    heart.track = {"pos": path, "scale": np.repeat(size[:, None], 3, axis=1)}
    for k, (way, much) in enumerate((((1, 0, 0), 1.0), ((0, 1, 0), 0.8), ((0.7, 0.7, 0), 0.5),
                                     ((-0.7, 0.7, 0), 0.5))):
        ray = root.add(Part(f"{name} ray{k}", turn=angles_of(frame_of(way, (0.0, 0.0, 1.0)))))
        plume(ray, 1.0, 0.09, tints[1])
        long = 3.0 * size * much
        ray.track = {"pos": path, "scale": np.stack([long, long, long], axis=1)}


def upright(root, name, at):
    """A part in which a flat ring stands and faces the party."""
    return root.add(Part(name, at if np.ndim(at) == 1 else (0, 0, 0), angles_of(turned(90, 0, 0))))


def ring(root, name, at, t, begin, reach, slow, colour, sides=26, wide=0.55):
    """A ring of sound that widens as it faces the party."""
    holder = upright(root, name, at)
    out = reach * ease_out((t - begin) / slow, 2.0) * (t > begin)
    thin = wide + (1 - wide) * closing(begin + slow * 0.4, begin + slow * 1.1, t)
    hoop(holder, name + " r", (0, 0, 0), colour, out, out * thin, sides=sides, around=3)


# --- how she comes --------------------------------------------------------------------------------

def arrival(first, last):
    """Off the rope onto her toes; she snaps the spyglass out, and its lens winks."""
    root, frames, t, rng = begun(first, last, 801)
    lands = moves.LANDS_AT - first
    dust(root, "dust", (0, 0, 0), t, lands, 9, 12, 5.5, rng)
    wave(root, "ground", (0.0, 0.5, 0.0), t, lands, 18, 14, PALE)
    feathers(root, "feather", (0.0, 8.0, 0.0), t, lands, 7, 10.0, rng)
    lens = path_of("come", "glass", LENS_AT, first, frames)
    star(root, "snaps", lens, t, moves.SNAPS_AT - first, 4.5)
    star(root, "winks", lens, t, 76 - first, 3.0, 3, 10)
    return [root], frames


# --- three feathers -------------------------------------------------------------------------------

def flicks(first, last):
    """Each feather leaves her fingers and flies to the one she means."""
    root, frames, t, rng = begun(first, last, 811)
    hand = path_of("darts", "handL", HAND_AT, first, frames)
    for k, at in enumerate(moves.FLICKS):
        begin = at - first - 1
        start = hand[begin]
        goal = MEETS + ((k - 1) * 2.6, (1 - abs(k - 1)) * 2.0 - 1.0, 0.0)
        u = np.clip((t - begin) / FLIES, 0, 1)
        path = start + (goal - start) * u[:, None]
        path[:, 1] += 2.5 * 4 * u * (1 - u)
        on = ((t >= begin) & (t <= begin + FLIES)).astype(float)
        way = unit(goal - start)
        dart = root.add(Part(f"dart{k}", turn=angles_of(frame_of(way))))
        plume(dart, 9.0, 1.9, DEEP)        # a glow round the black feather of her model
        plume(dart, 6.0, 0.5, SEA)
        dart.track = {"pos": path, "scale": np.repeat(on[:, None], 3, axis=1)}
        streak = root.add(Part(f"streak{k}", turn=angles_of(frame_of(way))))
        plume(streak, 1.0, 0.10, DEEP)
        long = 18.0 * np.minimum(u * 2.5, 1) * on
        streak.track = {"pos": path - way * (0.5 * long + 2.0)[:, None],
                        "scale": np.stack([long, long, long], axis=1) * np.array([1, 1, 1.0])}
        star(root, f"leaves{k}", np.broadcast_to(start, (frames, 3)), t, begin, 1.8, 1, 7, (PALE, SEA))
    return [root], frames


def cut(root, name, t, begin, lean, side, rng):
    """One quick cut across the one struck, seen from the front."""
    way = np.array([math.cos(math.radians(lean)), math.sin(math.radians(lean)), 0.0])
    at = np.array([side, 8.0, 3.0])
    blade = root.add(Part(name, turn=angles_of(frame_of(way, (0.0, 0.0, 1.0)))))
    plume(blade, 1.0, 0.10, SEA)
    plume(blade, 0.8, 0.045, WHITE)
    u = np.clip((t - begin) / 9, 0, 1)
    long = 26.0 * ease_out(u * 2.5, 2.0) * (u > 0) * (u < 1)
    thick = long * (1 - 0.8 * u)
    blade.track = {"pos": at + way * (10.0 * (u - 0.4))[:, None], "scale": np.stack([long, thick, thick], axis=1)}
    bow = upright(root, name + " bow", at)
    arc = bow.add(Part(name + " arc", turn=angles_of(turned(0, -lean, 0))))
    crescent(arc, 120.0, 0.07, SEA, PALE)
    wide = 9.0 * ease_out(u * 2, 2.0) * (u > 0) * (1 - closing(0.35, 1.0, u))
    arc.track = {"scale": np.repeat(wide[:, None], 3, axis=1)}


def cuts(first, last):
    """Where they land, in the space of the one they land on."""
    root, frames, t, rng = begun(first, last, 812)
    for k, (lean, side) in enumerate(((35, -1.0), (145, 1.0), (8, 0.0))):
        begin = 9 * k
        cut(root, f"cut{k}", t, begin, lean, side, rng)
        flash(root, f"mark{k}", (side, 8.0, 2.0), t, begin, 5.0 + k, 1, 7, tints=(WHITE, SEA))
        feathers(root, f"feather{k} ", (side, 8.0, 0.0), t, begin + 1, 3, 9.0, rng, (14, 22))
        sparks(root, f"spark{k} ", (side, 8.0, 1.0), t, begin, 5, 9, rng, tints=(WHITE, PALE))
    return [root], frames


# --- eight bells ----------------------------------------------------------------------------------

def ringing(first, last):
    """Rings of pale light go out from the bell with each stroke; her whistle is shrill and small, and then
    something answers from the sky."""
    root, frames, t, rng = begun(first, last, 821)
    bell = path_of("bells", "hbell", BELL_AT, first, frames)
    for k, at in enumerate(moves.STROKES):
        begin = at - first
        here = bell[begin]
        flash(root, f"stroke{k}", here, t, begin, 2.4, 1, 8, tints=(WHITE, GOLD))
        for n, (lag, reach, colour) in enumerate(((0, 11.0, dim(PALE, 0.75)), (3, 8.0, dim(SEA, 0.8)))):
            ring(root, f"ring{k} {n} ", here, t, begin + lag, reach, 18, colour)
        wave(root, f"under{k}", (0.0, 0.5, 0.0), t, begin + 2, 15, 18, dim(SEA, 0.45))
    mouth = path_of("bells", "head", np.array([0.0, 35.2, 3.4]), first, frames)
    for k in range(3):
        begin = 76 - first + 4 * k
        ring(root, f"whistle{k} ", mouth[begin] + (0.0, 0.0, 1.0), t, begin, 6.0, 9, WHITE, 20, 0.75)
    calls = moves.CALLS_AT - first

    def rises(k, own, u):
        a, r = 2 * math.pi * own[0] + 2.0 * u, 4 + 9 * own[1]
        return np.stack([np.sin(a) * r, 8 + (16 + 18 * own[2]) * u, np.cos(a) * r], axis=1)
    motes(root, "sky", t, 18, rng, rises, (PALE, WHITE, SEA), size=(0.7, 1.6), begins=(calls - 6, calls + 8),
          lasts=(18, 28))
    feathers(root, "feather", (0.0, 27.0, -2.0), t, calls + 8, 9, 13.0, rng, (24, 34), 4.0)
    return [root], frames


# --- sunglint -------------------------------------------------------------------------------------

def glinting(first, last):
    """The sun comes down into the lens, it flashes like a star, and a thin burning beam leaves it."""
    root, frames, t, rng = begun(first, last, 831)
    lens = path_of("sunglint", "glass", LENS_AT, first, frames)
    flashes, shoots = moves.FLASH_AT - first, moves.BEAM_AT - first
    star(root, "eye", path_of("sunglint", "head", np.array([-1.0, 37.3, 3.2]), first, frames), t, 24 - first, 1.0, 4,
         10)
    sun = lens[flashes] + (-8.0, 30.0, 8.0)
    beam(root, "sunray", np.broadcast_to(sun, (frames, 3)), lens[flashes], t, flashes - 9, 17, 0.45, GOLD)
    star(root, "flash", lens, t, flashes - 1, 4.0, 3, 16)
    sparks(root, "glitter", lens[flashes], t, flashes, 9, 8, rng, size=(0.7, 1.4), tints=(WHITE, SUN))
    beam(root, "beam", lens, MEETS - (0.0, 6.0, 0.0), t, shoots, 22, 0.65, GOLD)
    star(root, "burning", lens, t, shoots - 1, 2.2, 2, 20)
    return [root], frames


def burnt(first, last):
    """The beam falls on that one and draws a small white-hot circle, in that one's space."""
    root, frames, t, rng = begun(first, last, 832)
    here = np.array([0.0, 7.0, 3.0])
    top = here + (-6.0, 46.0, 10.0)
    beam(root, "ray", np.broadcast_to(top, (frames, 3)), here, t, 0, 24, 0.5, GOLD)
    there = smooth(3, 7, t) * (1 - smooth(20, 27, t))
    for n, (reach, thick, colour) in enumerate(((3.6, 0.62, WHITE), (4.8, 0.74, GOLD))):
        holder = upright(root, f"circle{n}", here + (0.0, 0.0, 0.4 * n))
        wide = reach * there * (1 + 0.07 * np.sin(t * 2.9 + n))
        hoop(holder, f"circle{n} r", (0, 0, 0), colour, wide, wide * thick, sides=24, around=4)
    core = root.add(Part("core", tuple(here)))
    bloom(core, "glow", 1.0, SUN)
    bloom(core, "star", 1.4, WHITE)
    core.track = {"scale": np.repeat((2.0 * there * (1 + 0.2 * np.sin(t * 3.7)))[:, None], 3, axis=1)}
    flash(root, "strikes", here, t, 4, 6.0, 2, 14, tints=(WHITE, GOLD))
    sparks(root, "spark", here, t, 5, 16, 15, rng, size=(0.8, 1.7), tints=(WHITE, GOLD))
    ring(root, "bursts ", here, t, 16, 13.0, 12, SUN)

    def rises(k, own, u):
        a, r = 2 * math.pi * own[0], 3.5 * own[1]
        return here + np.stack([np.sin(a) * r + 0 * u, (6 + 10 * own[2]) * u, np.cos(a) * r + 0 * u], axis=1)
    motes(root, "ember", t, 12, rng, rises, (SUN, GOLD, WHITE), size=(0.6, 1.3), begins=(8, 18), lasts=(10, 18))
    return [root], frames


# --- her end --------------------------------------------------------------------------------------

def passing(first, last):
    """The feather leaves her cap, she sinks to her knees, and goes as embers and dark feathers."""
    root, frames, t, rng = begun(first, last, 841)
    head = path_of("fall", "head", np.array([2.0, 40.0, -1.0]), first, frames)
    drops, kneels = moves.DROPS_AT - first, moves.KNEELS_AT - first
    flash(root, "loose", head[drops], t, drops, 4.0, 2, 12, tints=(WHITE, SEA))
    dust(root, "dust", (0.0, 0.0, 0.0), t, kneels, 9, 12, 5.0, rng)
    wave(root, "ground", (0.0, 0.5, 0.0), t, kneels, 17, 14, dim(SEA, 0.7))
    goes = 100 - first

    def away(k, own, u):                # she was one of a ghost ship's crew
        a, r = 2 * math.pi * own[0], 6 * math.sqrt(own[1])
        return np.stack([math.sin(a) * r + 1.6 * np.sin(u * 5 + a), 1 + (14 + 26 * own[2]) * u ** 1.2,
                         math.cos(a) * r + 1.6 * np.cos(u * 4 + a)], axis=1)
    motes(root, "away", t, 26, rng, away, (PALE, SEA, DEEP), size=(0.9, 1.9), begins=(goes, goes + 16),
          lasts=(24, 34))
    for k in range(3):
        feathers(root, f"feather{k} ", (0.0, 8.0 + 4 * k, 0.0), t, goes + 4 + 7 * k, 5, 14.0, rng, (26, 40), 4.2)
    glow = root.add(Part("glow", (0.0, 6.0, 0.0)))
    bloom(glow, "glow", 12.0, dim(DEEP, 0.7))
    glow.track = {"scale": np.repeat(pulse(t, goes, 8, 30)[:, None], 3, axis=1)}
    return [root], frames


# Each light: what makes it, and the frames of its scene it is shown for.
SHOWN = {
    "arrival": (arrival, 18, 98), "flicks": (flicks, 28, 66), "cuts": (cuts, 0, 40), "ringing": (ringing, 24, 128),
    "glinting": (glinting, 14, 82), "burnt": (burnt, 0, 34), "passing": (passing, 12, 154),
}

# Each shot: its first and last frame, then (frame, eye, target); between those it glides (shots.py).
SHOTS = {
    # Eight Bells: low before her as she rings, and up after her arm
    "rings out": (0, 92, [(0, (19, 12, 45), (1, 13, 0)), (26, (14, 10, 43), (1, 15, 0)),
                          (60, (7, 10, 46), (0, 15, 0)),
                          (92, (-10, 7, 47), (0, 19, 0))]),
    # it goes on in the space of the crow that comes, wherever that is
    "answers": (92, 128, [(92, (18, 14, 44), (0, 26, 0)), (108, (15, 13, 42), (0, 14, 0)),
                          (128, (13, 13, 40), (0, 11, 0))]),
    # Sunglint: close on her eye and the lens, then from behind her after the beam
    "sights": (0, 56, [(0, (-25, 18, 23), (-1, 18, 3)), (40, (-19, 19, 24), (-1, 19, 4)),
                       (56, (-23, 15, 30), (-2, 20, 4))]),
    "falls on them": (56, 92, [(56, (30, 30, -30), (0, 10, 46)), (92, (26, 33, -38), (0, 8, 56))]),
    # her end
    "ends": (0, 170, [(0, (-18, 13, 40), (0, 14, 0)), (40, (-14, 12, 40), (0, 16, 0)), (76, (-12, 11, 34), (0, 9, 0)),
                      (170, (-7, 17, 36), (0, 10, 0))]),
}
MIDDLE, NEAREST = (0.0, 13.0, 0.0), 22.0       # of her, and how near an eye may come to it
