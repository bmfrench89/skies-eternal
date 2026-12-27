"""Raikirin's light: the prints his hooves burn, the bolt his horn catches and the lance it throws, and the storm.

As the twins' (twin_lights.py): each is one model with a motion of its own, a row a frame from the frame its command
starts at, in his own space or, for what falls on another, in that one's. Where a light sits on him it follows the
point of his body through the motion it is shown with (raikirin_moves.where).
"""

import math

import numpy as np

import raikirin_moves as moves
from bones import Rig, turned
from lights import (HOT, VIOLET, WHITE, YELLOW, across, beam, begun, bolt, dust, flash, funnel, motes, ribbon, sparks,
                    swish, wave)
from pearl_file import Part, angles_of
from pearl_flight import smooth
from pearl_pieces import closing, dim, ease_out, hoop, pulse
from raikirin_body import TIP, joints
from raikirin_shape import LEGS, head_at
from twin_lights import bloom, flame, frame_of

BLUE = (0.40, 0.62, 1.0)
STORM = (0.26, 0.24, 0.62)
UNDER = [(-38.0, 78.0), (-13.0, 72.0), (12.0, 76.0), (37.0, 71.0)]      # where he runs the party down


def horn(motion, first, last):
    """The tip of his horn and its root, a row a frame from the light's first one on."""
    path = moves.where(Rig(joints()), motion, "head", np.array([TIP, head_at(0.0, 5.0, 3.0)]))
    return path[np.minimum(np.arange(first, last + 1), len(path) - 1)]


def hoof(motion, leg):
    """Where a hoof touches the ground, a row a frame."""
    limb, side = ("fore" if leg[0] == "f" else "hind"), (1 if leg[1] == "l" else -1)
    under = (LEGS[limb][3] + (0.0, -2.9, 1.6)) * (side, 1, 1)
    return moves.where(Rig(joints()), motion, f"{limb}{leg[1].upper()}4", under[None])[:, 0]


def burnt(root, name, at, t, begin, stays, big, tint=YELLOW, way=0.0):
    """The print of a cloven hoof that he leaves in the ground, and that burns out."""
    part = root.add(Part(name, (at[0], 0.5, at[2]), turned(0, way, 0)))
    for side in (1, -1):
        line = []
        for k in range(12):
            a = 2 * math.pi * k / 11
            z = math.cos(a)
            line.append((side * (0.42 + 0.30 * math.sin(a) * (1 - 0.45 * z)), 0.0, 0.95 * z))
        ribbon(part, line, [0.22] * 12, [dim(tint, 0.9)] * 12, np.ones(3))
        ribbon(part, line, [0.07] * 12, [WHITE] * 12, np.ones(3))
    glow = part.add(Part("glow", (0.0, 0.3, 0.0)))
    bloom(glow, "glow", 1.5, dim(tint, 0.7))
    there = smooth(0, 2, t - begin) * (1 - smooth(stays * 0.5, stays, t - begin)) * (t >= begin)
    part.track = {"scale": np.repeat((big * there)[:, None], 3, axis=1)}


def held(root, at, t, size, name="held"):
    """What sits on the tip of his horn: a ball of light, a size a frame."""
    heart = root.add(Part(name))
    bloom(heart, "glow", 1.0, VIOLET)
    bloom(heart, "star", 1.7, HOT)
    heart.track = {"pos": at, "scale": np.repeat((size * (1 + 0.14 * np.sin(t * 2.3)))[:, None], 3, axis=1)}


def gathering(root, name, at, t, begins, reach, tints, slow=16):
    """Rings that close on a point, as when something is drawn into it."""
    for k, begin in enumerate(begins):
        u = np.clip((t - begin) / slow, 0, 1)
        ring = root.add(Part(f"{name}{k}", (0, 0, 0), turned(33 * math.sin(2.1 * k), 0, 38 * math.cos(1.7 * k))))
        wide = reach * (1 - ease_out(u, 1.4)) * (u > 0) * np.sin(math.pi * np.clip(u, 0.02, 1)) ** 0.3
        hoop(ring, "ring", (0, 0, 0), tints[k % len(tints)], wide, wide * 0.80, sides=18, around=3)
        ring.track = {"pos": at}


# --- what he does ---------------------------------------------------------------------------------

def arrival(first, last):
    """He gallops down out of the storm, each hoof a print in the air, and the bolt he came on follows him."""
    root, frames, t, rng = begun(first, last, 501)
    start, goal = np.array([20.0, 96.0, -76.0]), np.array([0.0, 0.0, -2.0])
    for k in range(6):
        u = (k + 0.4) / 6.4
        at = start + (goal - start) * u + (3.0 * (-1) ** k, 0, 0)
        spot = root.add(Part(f"step{k}", tuple(at)))
        burnt(spot, "print", (0, 0, 0), t, moves.HE_LANDS * u, 16, 3.0, (BLUE, YELLOW)[k % 2])
    lands = moves.HE_LANDS
    bolt(root, "bolt", start * 1.3, goal + (0, 0.5, 4.0), t, lands, 13, 6.0, 1.4, rng, forks=4, steps=16)
    flash(root, "flash", goal + (0, 3.0, 6.0), t, lands, 25.0, 1, 13)
    wave(root, "ring a", (0.0, 0.5, 2.0), t, lands, 42, 22, YELLOW)
    wave(root, "ring b", (0.0, 0.6, 2.0), t, lands + 4, 28, 18, dim(VIOLET, 0.9))
    dust(root, "puff", (0, 0, 2.0), t, lands, 9, 25, 6.5, rng, 28)
    sparks(root, "spark", (0.0, 1.0, 4.0), t, lands, 10, 26, rng)
    tip = horn("come", first, last)[:, 0]       # he rears, and his horn answers the sky
    up = moves.HE_REARS + 2
    bolt(root, "answer", tip, tip + (-12.0, 90.0, 10.0), t, up, 14, 5.0, 0.9, rng, shapes=2, forks=3)
    flash(root, "lit", tip, t, up, 12.0, 2, 14)
    return [root], frames


def gore(first, last):
    """The way the tip of his horn goes, and the blow at its end."""
    root, frames, t, rng = begun(first, last, 502)
    path = horn("strike", 0, 60)[:, 0]
    begin = moves.HORN_LANDS - 5
    swish(root, "trail", path[begin:moves.HORN_LANDS + 5], t, begin - first, 2.2, YELLOW, HOT, 8)
    at, hits = path[moves.HORN_LANDS], moves.HORN_LANDS - first
    flash(root, "flash", at, t, hits, 11.0, 1, 9)
    sparks(root, "spark", at, t, hits, 9, 15, rng)
    bolt(root, "bolt", at, at + (4.0, -at[1] + 0.5, 6.0), t, hits, 8, 2.4, 0.6, rng, shapes=2, forks=2, steps=8)
    return [root], frames


def stamps(first, last):
    """Twin Hoof, where he stands: the ground answers under each hoof, and what it says runs ahead."""
    root, frames, t, rng = begun(first, last, 503)
    for k, (when, leg) in enumerate(zip(moves.HOOVES, ("fl", "fr"))):
        at, begin = hoof("twin", leg)[when], when - first
        burnt(root, f"print{k}", at, t, begin, 34, 4.4)
        flash(root, f"flash{k}", at * (1, 0, 1) + (0, 2.0, 0), t, begin, 13.0, 1, 9)
        wave(root, f"ring a{k}", (at[0], 0.5, at[2]), t, begin, 28, 17, YELLOW)
        wave(root, f"ring b{k}", (at[0], 0.6, at[2]), t, begin + 3, 18, 13, dim(VIOLET, 0.9))
        dust(root, f"puff{k} ", at, t, begin, 6, 16, 5.0, rng)
        sparks(root, f"spark{k} ", at, t, begin, 6, 15, rng)
        bolt(root, f"run{k}", at * (1, 0, 1) + (0, 0.9, 1.0), np.array([4.0 - 8.0 * k, 0.9, 72.0]), t, begin, 7, 3.0,
             0.7, rng, shapes=2, forks=3, steps=12)
    return [root], frames


def hoofs(big, side, seed):
    def light(first, last):
        """A hoof of the storm comes down on the one he meant, in that one's space."""
        root, frames, t, rng = begun(first, last, seed)
        at = np.array([side, 0.0, 1.0])
        for k, x in enumerate((-1.1, 1.1)):     # two claws of light, as a hoof has two
            bolt(root, f"claw{k}", at + (x * 5.0 + 5.0 * side, 90.0, 16.0), at + (x * 1.6 * big, 0.3, 0), t, 0, 9,
                 3.4, 0.9 * big, rng, shapes=2, forks=2, steps=12)
        burnt(root, "print", at, t, 1, 30, 6.4 * big, way=180.0)
        flash(root, "flash", at + (0, 4.0, 0), t, 1, 15.0 * big, 1, 10)
        wave(root, "ring a", (at[0], 0.5, at[2]), t, 1, 21 * big, 15, YELLOW)
        wave(root, "ring b", (at[0], 0.6, at[2]), t, 4, 14 * big, 12, dim(VIOLET, 0.9))
        dust(root, "puff", at, t, 1, int(6 * big), 15 * big, 5.5, rng)
        sparks(root, "spark", at, t, 1, int(8 * big), 16 * big, rng)
        return [root], frames
    return light


def calling(first, last):
    """Gathering Storm: the sky draws together over his horn, strikes it, and stays on it."""
    root, frames, t, rng = begun(first, last, 505)
    tip = horn("storm", first, last)[:, 0]
    hits = moves.HORN_CATCHES - first
    over = tip[hits] + (0.0, 34.0, -4.0)
    there = smooth(0, 16, t) * (1 - smooth(hits + 8, hits + 30, t))
    funnel(root, "cloud", tuple(over), t, there, [(0, 9), (3, 20), (5, 30), (7, 40)], (dim(VIOLET, 0.7), STORM, BLUE),
           6.0)
    for k, (a, b) in enumerate((((-24, 5, 6), (10, 4, -12)), ((20, 6, -14), (-6, 5, 16)))):
        bolt(root, f"far{k}", over + a, over + b, t, 5 + 8 * k, 8, 2.6, 0.5, rng, shapes=2, forks=2, steps=9)
    bolt(root, "call", over + (0, 4.0, 0), tip, t, hits, 15, 4.0, 1.5, rng, forks=4, steps=12)
    flash(root, "caught", tip, t, hits, 24.0, 1, 14)
    for k, begin in enumerate((hits + 2, hits + 7)):
        turned = root.add(Part(f"struck{k}", tuple(tip[hits]), across((0.2 * (-1) ** k, 1.0, 0.3))))
        wave(turned, "ring", (0, 0, 0), t, begin, 24 - 7 * k, 15, (YELLOW, dim(VIOLET, 0.9))[k])
    sparks(root, "spark", tip[hits], t, hits, 11, 22, rng)
    held(root, tip, t, 6.0 * smooth(hits, hits + 5, t) * (1 - smooth(frames - 14, frames - 2, t)))
    return [root], frames


def aiming(first, last):
    """Heaven's Lance: all that his horn holds is drawn to its tip, and leaves as one straight line."""
    root, frames, t, rng = begun(first, last, 506)
    path = horn("lance", first, last)
    tip, leaves = path[:, 0], moves.LANCE_LEAVES - first
    held(root, tip, t, (2.0 + 7.0 * smooth(4, leaves - 4, t)) * smooth(0, 6, t)
         * (1 - smooth(leaves + 1, leaves + 6, t)))
    gathering(root, "drawn", tip, t, (2, 8, 14, 20), 20.0, (YELLOW, VIOLET), 11)
    for k in range(3):
        out = np.array([math.cos(1.9 * k) * 11, 9 + 3 * math.sin(k), math.sin(1.9 * k) * 9])
        bolt(root, f"drawn in{k}", tip + out, tip, t, 6 + 6 * k, 8, 2.0, 0.4, rng, shapes=2, forks=1, steps=7)
    goal = np.array([0.0, 12.0, 82.0])
    beam(root, "lance", tip, goal, t, leaves, 17, 2.6, YELLOW, HOT)
    bolt(root, "round", tip, goal, t, leaves, 15, 3.2, 0.8, rng, shapes=3, forks=5, steps=18, tints=(HOT, BLUE))
    flash(root, "leaves", tip, t, leaves, 24.0, 1, 12)
    for k in range(4):                          # the rings it leaves in the air behind it
        far = 0.10 + 0.22 * k
        ring = root.add(Part(f"through{k}", tuple(tip[leaves] + (goal - tip[leaves]) * far),
                             across(goal - tip[leaves])))
        wave(ring, "ring", (0, 0, 0), t, leaves + 1 + k, 13 - 1.5 * k, 13, (YELLOW, VIOLET)[k % 2], sides=22)
    return [root], frames


def pierced(first, last):
    """Where it goes through the one he meant, in that one's space. The lance itself is the light before this one."""
    root, frames, t, rng = begun(first, last, 507)
    heart = np.array([0.0, 10.0, 0.0])
    flash(root, "flash", heart, t, 1, 19.0, 1, 14)
    for k in range(3):
        ring = root.add(Part(f"through{k}", tuple(heart + (0, 0.5 * k, 6.0 - 9.0 * k)), across((0.0, 0.1, 1.0))))
        wave(ring, "ring", (0, 0, 0), t, 1 + 3 * k, 25 - 6 * k, 17, (YELLOW, dim(VIOLET, 0.9), BLUE)[k])
    for k in range(4):                          # and it goes to ground all round that one
        a = 2 * math.pi * k / 4 + 0.4
        bolt(root, f"ground{k}", heart, np.array([math.sin(a) * 21, 0.4, math.cos(a) * 21]), t, 3 + 2 * k, 9, 2.4,
             0.55, rng, shapes=2, forks=1, steps=8)
    wave(root, "ring", (0.0, 0.5, 0.0), t, 3, 30, 18, YELLOW)
    sparks(root, "spark", heart, t, 1, 13, 24, rng)
    return [root], frames


def wrapping(first, last):
    """Storm Mantle: the storm goes round him, lower and closer, strikes him, and lies down on his back."""
    root, frames, t, rng = begun(first, last, 508)
    hits = moves.STORM_LANDS - first
    there = smooth(0, 14, t) * (1 - smooth(hits + 2, hits + 16, t))
    funnel(root, "storm", (0.0, 1.0, 0.0), t, there, [(0, 30), (10, 34), (24, 32), (38, 24), (50, 12)],
           (dim(VIOLET, 0.75), STORM, dim(BLUE, 0.55), STORM), 11.0, 1.25 - 0.60 * smooth(8, hits, t))
    for k in range(5):
        a = 2.4 * k
        spot = np.array([math.sin(a) * 27, 0.4, math.cos(a) * 25])
        bolt(root, f"round{k}", spot + (4.0 * math.cos(a), 92.0, -6.0), spot, t, 6 + 5 * k, 9, 4.0, 0.8, rng,
             shapes=2, forks=2, steps=12)
        wave(root, f"ripple{k}", tuple(spot), t, 7 + 5 * k, 13, 12, (YELLOW, VIOLET)[k % 2], sides=20)
    bolt(root, "strikes", (6.0, 150.0, -12.0), (0.0, 25.0, 0.0), t, hits, 15, 6.0, 2.0, rng, forks=5, steps=16)
    flash(root, "flash", np.array([0.0, 26.0, 0.0]), t, hits, 42.0, 1, 18)
    wave(root, "ring a", (0.0, 0.5, 0.0), t, hits + 1, 48, 24, YELLOW)
    wave(root, "ring b", (0.0, 0.6, 0.0), t, hits + 5, 34, 20, dim(VIOLET, 0.9))
    dust(root, "puff", (0, 0, 0), t, hits + 1, 10, 28, 7.5, rng, 28)
    sparks(root, "spark", (0.0, 24.0, 0.0), t, hits, 11, 28, rng)
    return [root], frames


def running(first, last):
    """Thunder Gallop: his hooves burn all the way to the party, and the sky follows them over it."""
    root, frames, t, rng = begun(first, last, 509)
    body = moves.where(Rig(joints()), "gallop", "chest", np.array([[0.0, 0.0, 0.0]]))[:, 0]
    begin = moves.BOLTS
    for k, f in enumerate(range(begin + 2, 50, 5)):
        side = 3.6 * (-1) ** k
        burnt(root, f"print{k}", (side, 0.0, body[f][2] + 4.0), t, f - first, 26, 3.6, (YELLOW, BLUE)[k % 2])
    flash(root, "off", np.array([0.0, 4.0, -8.0]), t, begin - first, 18.0, 1, 11)
    wave(root, "ring", (0.0, 0.5, -6.0), t, begin - first, 30, 16, YELLOW)
    dust(root, "puff", (0, 0, -8.0), t, begin - first, 6, 20, 6.5, rng)
    for k, (x, z) in enumerate(UNDER):
        fall = moves.PASSES - first + 3 * ((k * 3) % 4)
        spot = np.array([x, 0.0, z])
        bolt(root, f"fall{k}", spot + (rng.uniform(-14, 14), 130.0, rng.uniform(-20, 6)), spot, t, fall, 14, 6.0, 1.2,
             rng, shapes=2, forks=2, steps=12)
        flash(root, f"struck{k}", spot + (0, 4.0, 0), t, fall + 1, 15.0, 1, 12)
        wave(root, f"ripple{k}", tuple(spot + (0, 0.5 + 0.05 * k, 0)), t, fall + 1, 22, 15, YELLOW, sides=22)
        burnt(root, f"trod{k}", spot, t, fall + 1, 30, 5.6)
    lands = moves.COMES_BACK - first
    flash(root, "back", np.array([0.0, 3.0, 5.0]), t, lands, 20.0, 1, 12)
    wave(root, "ring back", (0.0, 0.5, 3.0), t, lands, 36, 20, YELLOW)
    dust(root, "puff back", (0, 0, 3.0), t, lands, 6, 22, 6.5, rng)
    return [root], frames


def passing(first, last):
    """He goes as he came: what he was made of goes back up, bolt by bolt."""
    root, frames, t, rng = begun(first, last, 510)

    def place(k, own, u):
        a, r = 2 * math.pi * own[0], 4 + 9 * own[1]
        return np.stack([math.sin(a) * r + 2.5 * np.sin(u * 5 + 6 * own[2]), 3 + 8 * own[3] + (26 + 26 * own[4])
                         * u ** 1.3,
                         -2 + 1.7 * math.cos(a) * r + 2.0 * np.cos(u * 4 + 6 * own[2])], axis=1)
    motes(root, "mote", t, 32, rng, place, (HOT, YELLOW, VIOLET, BLUE), (1.6, 3.4), (frames * 0.35, frames * 0.5),
          (0, frames * 0.45))
    for k in range(3):
        x, z = rng.uniform(-7, 7), rng.uniform(-16, 10)
        bolt(root, f"home{k}", (x, 9.0, z), (x * 2.2, 110.0, z - 14), t, 8 + 18 * k, 12, 4.5, 0.75, rng, shapes=2,
             forks=2)
    glow = root.add(Part("glow", (0.0, 9.0, -1.0)))
    bloom(glow, "glow", 20.0, dim(YELLOW, 0.6))
    glow.track = {"scale": np.repeat(pulse(t, 4, 16, frames * 0.6)[:, None], 3, axis=1)}
    for k in range(3):                          # his mane's fire goes out last
        p = root.add(Part(f"fire{k}", (3.0 * k - 3.0, 6.0, 4.0 - 4.0 * k),
                          angles_of(frame_of((0.1 * k - 0.1, 1.0, -0.2)))))
        flame(p, (WHITE, BLUE, VIOLET), 1.0, 0.36, sides=2)
        high = 11.0 * pulse(t, 6 + 7 * k, 10, 26) * (1 - closing(frames - 12, frames - 1, t))
        p.track = {"scale": np.repeat(high[:, None], 3, axis=1)}
    return [root], frames


# Each light: what makes it, and the frames of its scene it is shown for.
SHOWN = {
    "arrival": (arrival, 0, 70), "gore": (gore, 19, 42), "stamps": (stamps, 30, 90),
    "hoof": (hoofs(1.0, -4.0, 511), 0, 32),
    "second hoof": (hoofs(1.35, 4.0, 512), 0, 34), "calling": (calling, 14, 92), "aiming": (aiming, 14, 66),
    "pierced": (pierced, 0, 32), "wrapping": (wrapping, 8, 88), "running": (running, 16, 98),
    "passing": (passing, 66, 150),
}

# Each shot: its first and last frame, then (frame, eye, target); between those it glides (shots.py).
SHOTS = {
    # Twin Hoof: he rears, from the ground before him; then the one he means, in that one's space
    "rearing": (0, 31, [(0, (-34, 12, 64), (0, 28, 2)), (31, (-26, 8, 60), (0, 36, 0))]),
    "trodden": (31, 88, [(31, (-34, 13, 46), (0, 11, 0)), (88, (-28, 10, 42), (0, 9, 0))]),
    # Gathering Storm: from below, his horn against the sky
    "horn": (0, 96, [(0, (36, 14, 62), (0, 28, 4)), (40, (34, 10, 66), (0, 44, 2)), (96, (28, 12, 62), (0, 38, 4))]),
    # Heaven's Lance: he aims, from the side; then along the lance; then the one it goes through
    "aiming": (0, 43, [(0, (56, 18, 42), (0, 28, 6)), (43, (52, 16, 40), (0, 24, 14))]),
    "lance": (43, 52, [(43, (24, 46, -58), (-2, 16, 40)), (52, (23, 45, -56), (-2, 15, 42))]),
    "pierced": (52, 96, [(52, (-36, 15, 44), (0, 11, 0)), (96, (-29, 11, 40), (0, 10, 0))]),
    # Storm Mantle: the storm comes round him
    "mantle": (0, 108, [(0, (-46, 16, 62), (0, 24, 0)), (48, (-46, 13, 66), (0, 33, 0)),
                        (108, (-60, 26, 40), (0, 29, 0))]),
    # Thunder Gallop: he comes at them, and past them; then down into his place
    "charge": (0, 53, [(0, (-40, 14, 58), (0, 24, 4)), (18, (-44, 14, 66), (0, 20, 8)),
                       (30, (-52, 24, 40), (0, 14, 52)),
                       (53, (-52, 30, 24), (0, 10, 74))]),
    "back": (53, 112, [(53, (40, 14, 62), (2, 40, -8)), (74, (38, 12, 62), (0, 24, 2)),
                       (112, (32, 13, 60), (0, 24, 4))]),
    # he falls
    "fall": (0, 164, [(0, (-34, 16, 66), (0, 26, 2)), (40, (-34, 14, 66), (0, 28, 0)),
                      (76, (-30, 18, 60), (0, 12, 4)),
                      (164, (-20, 24, 56), (0, 14, 2))]),
}
MIDDLE, NEAREST = (0.0, 20.0, 0.0), 40.0       # of him, and how near an eye may come to it
