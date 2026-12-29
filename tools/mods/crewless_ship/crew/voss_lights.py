"""Copper Voss's light: the steam he drops out of, the spanner's whirl, the fists of lightning, Full Steam, his end.

As Cinder Moll's (moll_lights.py): each is one model with a motion of its own, a row a frame from the frame its
command starts at, in his own space or, for what falls on another, in that one's. What leaves him follows him through
the motion it is shown with (voss_moves.where).
"""

import math

import numpy as np

import voss_moves as moves
from voss_body import CHIMNEY_TOP, FIRE_DOOR, GAUGE, VALVE, great, joints
from people import SIZE     # noqa: I001  (it finds the folder of the next)
from bones import Rig
from lights import begun, bolt, dust, flash, flown, motes, ribbon, sparks, swish, wave
from pearl_file import Part
from pearl_flight import smooth
from pearl_pieces import dim, ease_out, hoop, pulse
from twin_lights import bloom

WHITE, PALE, YELLOW, AMBER = (1.0, 0.99, 0.88), (1.0, 0.94, 0.52), (1.0, 0.80, 0.14), (0.96, 0.48, 0.06)
COPPER = (0.80, 0.36, 0.16)
STEAM, FAINT = (0.34, 0.36, 0.40), (0.20, 0.21, 0.24)
MEETS = moves.MEETS
UNDER = [(-36.0, 77.0), (-12.0, 72.0), (12.0, 76.0), (36.0, 72.0)]      # along the party's line
KNUCKLES = great((0.0, 7.0, -0.5))
FLIES = 6       # how long a fist of lightning is on its way


def path_of(motion, joint, at, first, frames):
    """Where a point of him is, a row a frame. The battle draws a fighter a frame ahead of its lights."""
    path = moves.where(Rig(joints()), motion, joint, at)[:, 0]
    return path[np.minimum(np.arange(first + 1, first + 1 + frames), len(path) - 1)]


def steam(root, name, at, t, begin, count, size, rng, way=(0.0, 1.0, 0.0), far=10.0, slow=30, every=1.0, rise=9.0,
          colour=STEAM):
    """Puffs that leave a place along a way, spread and rise. at: a place, or a row a frame."""
    way = np.array(way, float)
    at = np.broadcast_to(np.asarray(at, float), (len(t), 3))
    for k in range(count):
        puff = root.add(Part(f"{name}{k}"))
        bloom(puff, "glow", 1.0, colour if k % 2 else dim(colour, 0.75))
        first = min(max(int(begin + every * k), 0), len(t) - 1)
        u = np.clip((t - begin - every * k) / (slow * rng.uniform(0.8, 1.2)), 0, 1)
        go = 1 - (1 - u) ** 2.2
        stray = rng.uniform(-1, 1, 3) * (0.3 * far, 0.2 * far, 0.3 * far)
        where = at[first] + (way * far * rng.uniform(0.4, 1.0) + stray) * go[:, None]
        where[:, 1] = np.maximum(where[:, 1] + rise * u ** 1.4, 0.8)
        big = size * rng.uniform(0.7, 1.2) * (0.3 + 0.7 * go) * (u > 0) * (1 - smooth(0.45, 1.0, u))
        puff.track = {"pos": where, "scale": np.repeat(big[:, None], 3, axis=1)}


def crackle(root, name, at, t, begin, end, rng, count=3, reach=3.0, wide=0.22):
    """Small bolts that leap about a place while it is charged."""
    at = np.broadcast_to(np.asarray(at, float), (len(t), 3))
    for k in range(count):
        way = np.zeros((len(t), 3))
        turn = np.floor((t - begin) / 3)
        a = 2.3 * turn + 2 * math.pi * k / count
        way[:, 0], way[:, 1], way[:, 2] = np.sin(a), np.cos(1.7 * turn + k), np.cos(a)
        way *= reach * (0.75 + 0.25 * np.sin(2.9 * turn + k))[:, None]
        bolt(root, f"{name}{k}", at, at + way, t, begin, end - begin, reach * 0.22, wide, rng, shapes=2, forks=1,
             steps=5, tints=(WHITE, YELLOW))


# --- the spanner ----------------------------------------------------------------------------------

def arrival(first, last):
    """He drops out of a burst of steam, fist first, and his slit lights."""
    root, frames, t, rng = begun(first, last, 801)
    lands = moves.LANDS_AT - first
    fist = path_of("come", "handL", KNUCKLES, first, frames)
    steam(root, "cloud", (0.0, 20.0, 0.0), t, max(2 - first, 0), 8, 8.0, rng, far=14.0, slow=26, every=1.6, rise=-6.0,
          colour=FAINT)
    ground = fist[min(lands, frames - 1)] * (1.0, 0.0, 1.0)
    flash(root, "slam", ground + (0, 1.0, 0), t, lands, 12.0, 1, 12, tints=(WHITE, YELLOW))
    wave(root, "ground", ground + (0, 0.5, 0), t, lands, 24, 16, AMBER)
    dust(root, "dust", ground, t, lands, 8, 14, 7.5, rng)
    sparks(root, "spark", ground + (0, 1.0, 0), t, lands, 12, 12, rng, size=(0.8, 1.7), tints=(WHITE, YELLOW))
    for k, (x, z) in enumerate(((-9.0, 3.0), (9.0, -3.0))):
        steam(root, f"side{k} ", (0.0, 2.0, 0.0), t, lands, 4, 6.0, rng, way=(x / 9, 0.1, z / 9), far=12.0, slow=24,
              every=0.5, rise=5.0)
    lit = 80 - first
    head = path_of("come", "slit", np.array([0.0, 32.7, 4.9]), first, frames)
    flash(root, "lit", head, t, lit - 3, 2.8, 3, 14, tints=(WHITE, YELLOW))
    chimney = path_of("come", "boiler", CHIMNEY_TOP, first, frames)
    steam(root, "puff", chimney, t, lit, 6, 3.4, rng, far=5.0, slow=24, every=1.4, rise=4.0)
    return [root], frames


def whirl(first, last):
    """What the spanner leaves in the air on its way out and back."""
    root, frames, t, rng = begun(first, last, 802)
    begin = moves.THROW_AT - first
    path = []
    for f in range(moves.THROW_AT, moves.CATCH_AT + 1):
        u = (f - moves.THROW_AT) / (moves.CATCH_AT - moves.THROW_AT)
        path.append(SIZE * moves.flight(u))
    path = np.array(path)
    swish(root, "swish", path, t, begin, 1.9, AMBER, core=PALE, stays=6)
    head = path[np.clip((t - begin + 1).astype(int), 0, len(path) - 1)]
    star = root.add(Part("star"))
    bloom(star, "star", 1.6, PALE)
    on = (t >= begin) & (t < begin + len(path) - 2)
    star.track = {"pos": head, "scale": np.repeat((3.2 * on * (1 + 0.3 * np.sin(t * 2.2)))[:, None], 3, axis=1)}
    flash(root, "leaves", path[0], t, begin, 4.0, 1, 7, tints=(WHITE, YELLOW))
    flash(root, "caught", path[-1], t, moves.CATCH_AT - first, 5.5, 1, 10, tints=(WHITE, YELLOW))
    sparks(root, "spark", path[-1], t, moves.CATCH_AT - first, 6, 5, rng, size=(0.6, 1.1))
    return [root], frames


def screw(root, name, t, begin, way, rng):
    """A screw that flies off, turning over: a shank, a head across it and two threads."""
    part = root.add(Part(name))
    size = np.ones(3)
    for a, b, wide in (((-1.3, 0, 0), (1.1, 0, 0), 0.42), ((1.1, -0.95, 0), (1.1, 0.95, 0), 0.42),
                       ((-0.55, -0.55, 0), (-0.25, 0.55, 0), 0.22), ((0.15, -0.55, 0), (0.45, 0.55, 0), 0.22)):
        line = np.array([a, b], float)
        ribbon(part, line, [wide] * 2, [dim(COPPER, 0.9)] * 2, size)
        ribbon(part, line, [wide * 0.34] * 2, [PALE] * 2, size)
    u = np.clip((t - begin) / 26, 0, 1)
    where = np.array([0.0, 9.0, 1.0]) + np.array(way) * (1 - (1 - u) ** 1.5)[:, None]
    where[:, 1] += 9.0 * 4 * u * (1 - u) - 6.0 * u * u
    turns = np.stack([u * rng.uniform(200000, 300000), u * 90000, u * rng.uniform(150000, 250000)], axis=1)
    big = 1.5 * (t >= begin) * (1 - smooth(0.75, 1.0, u))
    part.track = {"pos": where, "ang": turns, "scale": np.repeat(big[:, None], 3, axis=1)}


def clang(first, last):
    """671: the spanner lands on the one he means: a yellow burst and two screws."""
    root, frames, t, rng = begun(first, last, 803)
    at = (0.0, 9.0, 2.0)
    flash(root, "burst", at, t, 0, 10.0, 1, 11, tints=(WHITE, YELLOW))
    wave(root, "ring", at, t, 0, 12, 10, YELLOW, sides=20)
    sparks(root, "spark", at, t, 0, 16, 14, rng, size=(1.0, 2.2), tints=(WHITE, YELLOW))
    for k, way in enumerate(((-12.0, 0.0, 5.0), (11.0, 2.0, 7.0))):
        screw(root, f"screw{k}", t, 1, way, rng)
    return [root], frames


# --- overdrive ------------------------------------------------------------------------------------

def lightning_fist(root, name, path, t, begin, lasts, big):
    """A fist of lightning that flies along a path, knuckles first. It is drawn flat twice, one across the other."""
    part = root.add(Part(name))
    size = np.ones(3)
    outline = np.array([(-0.85, -0.42), (-0.2, -0.62), (0.55, -0.72), (0.98, -0.52), (0.82, -0.34), (1.08, -0.13),
                        (0.84, 0.05), (1.08, 0.24), (0.82, 0.42), (0.96, 0.62), (0.55, 0.78), (0.18, 0.72),
                        (-0.02, 0.98), (-0.3, 0.72), (-0.85, 0.46)])
    creases = ([(0.82, -0.34), (0.2, -0.3), (0.05, -0.12)], [(0.84, 0.05), (0.25, 0.1), (0.1, 0.28)],
               [(0.82, 0.42), (0.3, 0.46)], [(0.55, -0.72), (0.0, -0.3), (0.18, 0.3), (-0.3, 0.72)])
    for flat in ((0, 1), (0, 2)):
        for line, wide in ((outline, 0.14), *((np.array(c), 0.08) for c in creases if flat == (0, 1))):
            points = np.zeros((len(line), 3))
            points[:, flat] = line
            ribbon(part, points, [wide * 2.4] * len(line), [dim(AMBER, 0.65)] * len(line), size,
                   sides=((0, 1, 0), (0, 0, 1)) if flat == (0, 1) else ((0, 0, 1), (0, 1, 0)))
            ribbon(part, points, [wide] * len(line), [PALE] * len(line), size,
                   sides=((0, 1, 0), (0, 0, 1)) if flat == (0, 1) else ((0, 0, 1), (0, 1, 0)))
    bloom(part, "glow", 0.85, dim(YELLOW, 0.7))
    on = (t >= begin) & (t <= begin + lasts)
    grown = big * on * (0.55 + 0.45 * ease_out((t - begin) / 4, 2.0)) * (1 + 0.07 * np.sin(t * 2.4))
    part.track = {"pos": path, "ang": flown(path), "scale": np.repeat(grown[:, None], 3, axis=1)}


def overdrive(first, last, seed, big, bolts, spray):
    """Steam from the valve, the charge in his fist, and the fist of lightning that leaves it. big: how large it is;
    bolts: how many crackle round it; spray: how many sparks."""
    root, frames, t, rng = begun(first, last, seed)
    punch = moves.PUNCH_AT + 2 - first
    hand = path_of("overdrive", "handL", KNUCKLES, first, frames)
    valve = path_of("overdrive", "boiler", VALVE, first, frames)
    chimney = path_of("overdrive", "boiler", CHIMNEY_TOP, first, frames)
    steam(root, "hiss", valve, t, 16 - first, 5, 2.6 + 0.2 * big, rng, way=(1.0, 0.5, -0.6), far=6.0, slow=22,
          every=4.2, rise=4.0)
    steam(root, "toot", chimney, t, punch, 4, 2.4 + 0.4 * big, rng, far=6.0 + big, slow=24, every=1.2, rise=5.0)
    charge = root.add(Part("charge"))
    bloom(charge, "glow", 1.0, AMBER)
    bloom(charge, "star", 1.4, PALE)
    swell = smooth(14 - first, punch - 2, t) * (1 - smooth(punch, punch + 4, t)) * (1 + 0.2 * np.sin(t * 2.7))
    charge.track = {"pos": hand, "scale": np.repeat((big * 0.9 * swell)[:, None], 3, axis=1)}
    crackle(root, "charged", hand, t, 20 - first, punch + 2, rng, bolts, 2.5 + 0.45 * big, 0.14 + 0.02 * big)
    start = hand[punch]
    flash(root, "leaves", start, t, punch, 3.0 + 1.0 * big, 1, 9, tints=(WHITE, YELLOW))
    u = np.clip((t - punch) / FLIES, 0, 1)
    path = start + (MEETS - start) * u[:, None]
    lightning_fist(root, "fist", path, t, punch, FLIES, big)
    bolt(root, "trail", start, path, t, punch, FLIES + 5, 1.0 + 0.2 * big, 0.2 + 0.08 * big, rng, forks=1, steps=8,
         tints=(WHITE, YELLOW))
    for k in range((bolts - 2) // 2):
        bolt(root, f"wild{k} ", start, path + rng.uniform(-3, 3, 3), t, punch + 1, FLIES + 3, 1.5 + 0.3 * big,
             0.12 + 0.05 * big, rng, shapes=2, forks=1, steps=8, tints=(WHITE, AMBER))
    wave(root, "ring", (start[0], 0.5, start[2]), t, punch, 10 + 3 * big, 14, AMBER, sides=22)
    sparks(root, "spark", start, t, punch, spray, 5 + big, rng, size=(0.6, 1.3), tints=(WHITE, YELLOW))
    steam(root, "smoke", hand, t, punch + 14, 3, 2.8, rng, far=3.0, slow=24, every=6.0, rise=6.0, colour=FAINT)
    return [root], frames


def first_drive(first, last):
    return overdrive(first, last, 811, 3.8, 2, 5)


def second_drive(first, last):
    return overdrive(first, last, 812, 5.6, 3, 9)


def third_drive(first, last):
    root, frames = overdrive(first, last, 813, 8.0, 5, 12)
    t, rng = begun(first, last, 814)[2:]
    punch = moves.PUNCH_AT + 2 - first
    hand = path_of("overdrive", "handL", KNUCKLES, first, frames)
    root = root[0]
    for k in range(2):          # bolts that come down to him from all round while the arm is back
        a = math.pi * k + 0.9
        sky = np.array([math.sin(a) * 18.0, 34.0, math.cos(a) * 14.0 - 4.0])
        bolt(root, f"sky{k} ", sky, hand, t, 20 - first + 10 * k, 9, 2.4, 0.45, rng, shapes=2, forks=1,
             steps=9, tints=(WHITE, YELLOW))

    def rises(k, own, u):
        a, r = 2 * math.pi * own[0] + 2 * u, 4 + 9 * own[1]
        return np.stack([np.sin(a) * r, 1 + (10 + 18 * own[2]) * u, np.cos(a) * r], axis=1)
    motes(root, "ember", t, 8, rng, rises, (PALE, YELLOW, AMBER), size=(0.7, 1.6), begins=(10 - first, punch),
          lasts=(16, 24))
    return [root], frames


def jolt(first, last):
    """672: the fist of Overdrive I or II goes off on the one he means."""
    root, frames, t, rng = begun(first, last, 821)
    at = (0.0, 8.0, 1.0)
    flash(root, "burst", at, t, 0, 13.0, 1, 13, tints=(WHITE, YELLOW))
    wave(root, "ring", (0.0, 0.5, 0.0), t, 0, 20, 14, AMBER, sides=24)
    wave(root, "face", at, t, 1, 13, 11, YELLOW, sides=20)
    sparks(root, "spark", at, t, 0, 18, 17, rng, size=(1.0, 2.2), tints=(WHITE, YELLOW))
    for k in range(4):
        a = 2 * math.pi * k / 4 + 0.6
        end = np.array([math.sin(a) * 9.0, max(8.0 + 7.0 * math.cos(1.7 * k), 0.8), math.cos(a) * 6.0])
        bolt(root, f"arc{k} ", at, end, t, k % 2 * 2, 13, 1.8, 0.4, rng, shapes=3, forks=1, steps=7,
             tints=(WHITE, YELLOW))
    steam(root, "smoke", at, t, 6, 5, 6.0, rng, far=7.0, slow=22, colour=FAINT)
    return [root], frames


def thunder(first, last):
    """673: the fist of Overdrive III: the same, much larger, with bolts all round and from above."""
    root, frames, t, rng = begun(first, last, 822)
    at = np.array([0.0, 9.0, 1.0])
    flash(root, "burst", at, t, 0, 18.0, 1, 18, tints=(WHITE, YELLOW))
    flash(root, "again", at + (2.0, 3.0, 0.0), t, 9, 12.0, 1, 14, tints=(WHITE, AMBER))
    for k, (begin, reach) in enumerate(((0, 30), (8, 22))):
        wave(root, f"ring{k} ", (0.0, 0.5, 0.0), t, begin, reach, 18, AMBER, sides=26)
    wave(root, "face", at, t, 1, 20, 13, YELLOW, sides=22)
    bolt(root, "sky", (3.0, 70.0, -4.0), (0.0, 2.0, 0.0), t, 0, 16, 4.0, 1.1, rng, shapes=2, forks=3,
         tints=(WHITE, YELLOW))
    bolt(root, "sky again", (-6.0, 64.0, 2.0), at, t, 9, 12, 4.0, 0.8, rng, shapes=2, forks=2, tints=(WHITE, AMBER))
    for k in range(5):
        a = 2 * math.pi * k / 5 + rng.uniform(-0.2, 0.2)
        far = rng.uniform(13, 20)
        end = np.array([math.sin(a) * far, 0.8 if k % 2 else rng.uniform(10, 19), math.cos(a) * far * 0.6])
        bolt(root, f"arc{k} ", at, end, t, 1 + (k % 3) * 4, 14, 2.8, 0.55, rng, shapes=2, forks=1, steps=8,
             tints=(WHITE, YELLOW))
    sparks(root, "spark", at, t, 0, 18, 28, rng, size=(1.2, 2.8), tints=(WHITE, YELLOW), lasts=(12, 24))
    sparks(root, "more", at, t, 9, 8, 20, rng, size=(1.0, 2.0), tints=(PALE, AMBER))
    steam(root, "smoke", at, t, 12, 5, 11.0, rng, far=11.0, slow=24, colour=FAINT)
    return [root], frames


# --- full steam -----------------------------------------------------------------------------------

def boiling(first, last):
    """The hand comes down, the boiler whistles and steam shoots from the chimney."""
    root, frames, t, rng = begun(first, last, 831)
    slam = moves.SLAM_AT - first
    hand = path_of("full steam", "handL", great((0.0, 4.0, 0.0)), first, frames)
    chimney = path_of("full steam", "boiler", CHIMNEY_TOP, first, frames)
    door = path_of("full steam", "boiler", FIRE_DOOR, first, frames)
    crackle(root, "raised", hand, t, 12 - first, slam, rng, 3, 6.0, 0.32)
    ground = hand[slam] * (1.0, 0.0, 1.0)
    flash(root, "slam", ground + (0, 1.5, 0), t, slam, 11.0, 1, 14, tints=(WHITE, YELLOW))
    wave(root, "ground", ground + (0, 0.5, 0), t, slam, 28, 17, AMBER)
    dust(root, "dust", ground, t, slam, 7, 15, 7.0, rng)
    sparks(root, "spark", ground + (0, 1.0, 0), t, slam, 8, 16, rng, size=(0.9, 2.0), tints=(WHITE, YELLOW))
    crackle(root, "stuck", ground + (0, 3.0, 0), t, slam, slam + 24, rng, 3, 7.0, 0.35)
    fire = root.add(Part("fire"))
    bloom(fire, "glow", 1.0, AMBER)
    big = 6.0 * smooth(slam - 10, slam, t) * (1 - smooth(68 - first, 80 - first, t)) * (1 + 0.2 * np.sin(t * 2.1))
    fire.track = {"pos": door, "scale": np.repeat(big[:, None], 3, axis=1)}
    # the column from the chimney, and the whistle's two thin jets
    steam(root, "column", chimney, t, slam - 2, 10, 5.8, rng, way=(-0.15, 1.0, -0.15), far=20.0, slow=24, every=3.6,
          rise=12.0)
    for side in (-1, 1):
        steam(root, f"whistle{side} ", chimney, t, slam + 4, 4, 2.3, rng, way=(side, 0.35, 0.0), far=10.0, slow=14,
              every=7.0, rise=2.0)
    steam(root, "hand", hand, t, 74 - first, 5, 3.2, rng, far=4.0, slow=26, every=5.6, rise=8.0, colour=FAINT)
    return [root], frames


def web(first, last):
    """Lightning runs over the party's ground in a wide net, and white steam comes out of it."""
    root, frames, t, rng = begun(first, last, 832)
    begin = 34 - first
    hand = path_of("full steam", "handL", great((0.0, 6.0, -1.0)), first, frames)
    start = hand[begin] * (1.0, 0.0, 1.0) + (0.0, 1.0, 0.0)
    near = [np.array([x, 1.2, 46.0]) for x in (-24.0, 2.0, 26.0)]
    knots = [np.array([x, 1.2, z]) for x, z in UNDER]
    back = [np.array([x, 1.2, 92.0]) for x in (-30.0, 0.0, 30.0)]
    lines = [(start, n, 0) for n in near]
    lines += [(near[0], knots[0], 3), (near[0], knots[1], 3), (near[1], knots[1], 3), (near[1], knots[2], 3),
              (near[2], knots[2], 3), (near[2], knots[3], 3)]
    lines += [(knots[k], knots[k + 1], 7) for k in range(3)]
    lines += [(knots[0], back[0], 8), (knots[3], back[2], 8)]
    for k, (a, b, late) in enumerate(lines):
        bolt(root, f"net{k} ", a, b, t, begin + late, 34 - late, 2.6, 0.55, rng, shapes=2, forks=1, steps=6,
             tints=(WHITE, YELLOW))
    for k, knot in enumerate(knots):
        comes = begin + 6 + k
        flash(root, f"knot{k} ", knot + (0, 4.0, 0), t, comes, 14.0, 1, 14, tints=(WHITE, YELLOW))
        bolt(root, f"up{k} ", knot, knot + (rng.uniform(-3, 3), 22.0, 0.0), t, comes, 14, 2.4, 0.6, rng, shapes=2,
             forks=1, steps=7, tints=(WHITE, AMBER))
        sparks(root, f"spark{k} ", knot + (0, 2.0, 0), t, comes, 4, 10, rng, size=(1.0, 2.0), tints=(WHITE, YELLOW))
        steam(root, f"white{k} ", knot, t, comes + 4, 3, 8.0, rng, far=8.0, slow=28, every=5.0, rise=12.0)
    wave(root, "over", (0.0, 0.6, 75.0), t, begin + 6, 64, 24, YELLOW, sides=26)
    return [root], frames


# --- his end --------------------------------------------------------------------------------------

def passing(first, last):
    """The gauge bursts, the boiler blows one last ring, and sparks are all that is left."""
    root, frames, t, rng = begun(first, last, 841)
    burst = moves.BURST_AT - first
    gauge = path_of("fall", "handL", great(GAUGE + (0.0, 0.0, 1.0)), first, frames)
    chimney = path_of("fall", "boiler", CHIMNEY_TOP, first, frames)
    flash(root, "bursts", gauge, t, burst, 7.0, 1, 12, tints=(WHITE, YELLOW))
    sparks(root, "shard", gauge[burst], t, burst, 10, 11, rng, size=(0.7, 1.6), tints=(WHITE, AMBER))
    crackle(root, "short", gauge, t, burst, burst + 22, rng, 3, 3.6, 0.18)
    steam(root, "leak", gauge, t, burst + 3, 4, 2.4, rng, far=3.0, slow=24, every=6.0, rise=7.0, colour=FAINT)
    for k, tap in enumerate(moves.TAPS_AT):
        at = tap - first
        flash(root, f"tap{k}", gauge[at], t, at, 4.0, 1, 7, tints=(WHITE, YELLOW))
        sparks(root, f"tap spark{k} ", gauge[at], t, at, 3, 6, rng, size=(0.5, 1.0), tints=(WHITE, YELLOW))
    # one last smoke ring, which rises and widens
    goes = moves.PUFF_GOES - first
    mouth = chimney[goes]
    u = np.clip((t - goes) / 44, 0, 1)
    lift = np.stack([0 * u, 16.0 * ease_out(u, 1.6), 0 * u], axis=1)
    wide = (1.0 + 4.6 * ease_out(u, 2.0)) * (t > goes)
    thick = 1.7 * (1 - smooth(0.6, 1.0, u))
    for k, (up, colour) in enumerate(((0.0, STEAM), (0.8, FAINT))):
        for part in hoop(root, f"ring{k}", mouth + (0, 1.0 + up, 0), colour, wide, wide - thick, sides=16, around=3):
            part.track["pos"] = mouth + (0, 1.0 + up, 0) + lift
    steam(root, "cough", mouth, t, goes, 4, 3.0, rng, far=2.0, slow=22, every=0.6, rise=5.0, colour=FAINT)
    sits = moves.SITS_AT + 1 - first
    dust(root, "dust", (0.0, 0.0, -1.0), t, sits, 6, 16, 9.0, rng)
    wave(root, "ground", (0.0, 0.5, -1.0), t, sits, 22, 14, dim(AMBER, 0.7))
    eyes = path_of("fall", "slit", np.array([0.0, 32.7, 4.9]), first, frames)
    flash(root, "out", eyes, t, moves.OUT_AT - first, 3.6, 2, 10, tints=(PALE, AMBER))
    gone = 112 - first

    def away(k, own, u):                # he was one of a ghost ship's crew
        a, r = 2 * math.pi * own[0], 9 * math.sqrt(own[1])
        return np.stack([math.sin(a) * r + 1.6 * np.sin(u * 5 + a), 1 + (10 + 24 * own[2]) * u ** 1.2,
                         math.cos(a) * r + 1.6 * np.cos(u * 4 + a)], axis=1)
    motes(root, "away", t, 16, rng, away, (PALE, AMBER, COPPER), size=(1.0, 2.4), begins=(gone, gone + 16),
          lasts=(24, 34))
    glow = root.add(Part("glow", (0.0, 5.0, 0.0)))
    bloom(glow, "glow", 14.0, dim(AMBER, 0.55))
    glow.track = {"scale": np.repeat(pulse(t, gone, 8, 30)[:, None], 3, axis=1)}
    return [root], frames


# Each light: what makes it, and the frames of its scene it is shown for.
SHOWN = {
    "arrival": (arrival, 0, 116), "whirl": (whirl, 22, 66), "clang": (clang, 0, 32),
    "drive one": (first_drive, 10, 76), "drive two": (second_drive, 10, 76), "drive three": (third_drive, 10, 76),
    "jolt": (jolt, 0, 32), "thunder": (thunder, 0, 42), "boiling": (boiling, 8, 120), "web": (web, 30, 100),
    "passing": (passing, 6, 162),
}

# Each shot: its first and last frame, then (frame, eye, target); between those it glides (shots.py).
SHOTS = {
    # Overdrive III: close on the arm as it goes back and the pistons push, then out to the side as the fist flies
    "winds up": (0, 42, [(0, (26, 14, 38), (1, 11, 0)), (22, (34, 17, 22), (3, 12, -1)),
                         (42, (36, 16, 18), (2, 12, 1))]),
    "lets fly": (42, 84, [(42, (52, 30, -8), (0, 10, 32)), (52, (48, 30, 14), (0, 9, 66)),
                          (84, (40, 26, 30), (0, 9, 76))]),
    # Full Steam: low before him as the hand comes down, then the party's ground from behind him, and back
    "slams down": (0, 36, [(0, (12, 6, 46), (1, 14, 0)), (24, (16, 9, 44), (2, 15, 0)),
                           (36, (20, 12, 40), (1, 9, 2))]),
    "the net": (36, 92, [(36, (42, 32, -34), (0, 8, 40)), (70, (38, 40, -40), (0, 4, 54)),
                         (92, (34, 40, -42), (0, 5, 48))]),
    # his end
    "ends": (0, 176, [(0, (-18, 13, 40), (0, 12, 0)), (40, (-12, 13, 36), (2, 12, 2)),
                      (78, (-10, 11, 40), (1, 10, 0)), (110, (-7, 10, 37), (0, 6, 0)),
                      (176, (-4, 17, 38), (0, 10, 0))]),
}
MIDDLE, NEAREST = (0.0, 10.0, 0.0), 24.0       # of him, and how near an eye may come to him
