"""The ghost ship's deckhand's light: the fog it climbs aboard in, the cold green water off its mop, the splash on the
one it reaches, and the fog it goes into.

As Cinder Moll's (moll_lights.py): each is one model with a motion of its own, a row a frame from the frame its
command starts at, in its own space or, for what falls on another, in that one's. Light can only be added.
"""

import math

import numpy as np

import deckhand_moves as moves
from deckhand_body import ABOVE, GRIP, joints
from people import unit     # noqa: I001  (it finds the folder of the next)
from bones import Rig, turned
from lights import begun, crescent, flash, motes, plume, sparks, wave
from pearl_file import Part, angles_of
from pearl_flight import smooth
from pearl_pieces import dim, ease_out, pulse
from twin_lights import bloom, frame_of

WHITE, FOAM, SEA = (0.90, 1.0, 0.95), (0.52, 1.0, 0.80), (0.14, 0.66, 0.54)
DEEP, FOG = (0.05, 0.30, 0.32), (0.34, 0.52, 0.46)

FLINGS_AT, REACHES = 22, 14             # the frame the water leaves its mop, and how long it flies
MEETS = np.array([0.0, 7.0, 76.0])      # about where the party stands


def drops(root, name, t, begin, count, at, speeds, rng, big=0.7, lasts=(16, 24), tints=(FOAM, WHITE, SEA)):
    """Drops that fly and fall, drawn out along the way they go. speeds: (k, three numbers) -> a velocity."""
    for k in range(count):
        own = rng.uniform(0, 1, 6)
        v = speeds(k, own)
        age = np.maximum(t - begin - own[3] * 2, 0.0)
        live = lasts[0] + (lasts[1] - lasts[0]) * own[4]
        where = np.asarray(at, float) + v * age[:, None] - np.array((0.0, 0.055, 0.0)) * (age ** 2)[:, None]
        where[:, 1] = np.maximum(where[:, 1], 0.3)
        way = v - np.array((0.0, 0.11, 0.0)) * age[:, None]
        on = (t > begin + own[3] * 2) * (1 - smooth(0.6 * live, live, age))
        part = root.add(Part(f"{name}{k}"))
        plume(part, 1.5, 0.34, tints[k % len(tints)])
        angles = np.array([angles_of(frame_of(unit(w), (0.0, 0.0, 1.0))) for w in way], float)
        angles = np.degrees(np.unwrap(np.radians(angles * (360 / 65536)), axis=0)) * (65536 / 360)
        size = big * (0.7 + 0.6 * own[5]) * on
        part.track = {"pos": where, "ang": angles, "scale": np.repeat(size[:, None], 3, axis=1)}


def fog(root, name, t, rng, at, count, reach, rise, begins, lasts=(22, 34), size=(1.6, 3.0)):
    def drift(k, own, u):
        a, r = 2 * math.pi * own[0], reach * math.sqrt(own[1])
        return np.asarray(at, float) + np.stack([np.sin(a) * r * (0.4 + 0.8 * u), rise * own[2] * u,
                                                 np.cos(a) * r * (0.4 + 0.8 * u)], axis=1)
    motes(root, name, t, count, rng, drift, (dim(FOG, 0.7), dim(SEA, 0.6), dim(DEEP, 0.9)), size=size,
          begins=begins, lasts=lasts)


# --- how it comes ---------------------------------------------------------------------------------

def aboard(first, last):
    """Fog spills over the unseen rail; water runs off it as it lands."""
    root, frames, t, rng = begun(first, last, 981)
    fog(root, "spill", t, rng, (0.0, 4.0, 0.5), 14, 4.5, 5.0, (0, 30))
    flash(root, "slap", (-1.5, 6.5, 3.0), t, 22 - first, 1.8, 1, 8, tints=(WHITE, SEA))
    wave(root, "ground", (0.0, 0.4, 0.0), t, 54 - first, 8, 14, dim(SEA, 0.7))
    drops(root, "drip", t, 54 - first, 10, (0.0, 2.0, 0.0),
          lambda k, o: np.array((math.sin(k * 0.63 + o[0]) * 0.34, 0.5 + 0.35 * o[1],
                                 math.cos(k * 0.63 + o[0]) * 0.34)), rng, 0.6)
    return [root], frames


# --- the swing ------------------------------------------------------------------------------------

def flung(first, last):
    """A sheet of cold water leaves the mop and runs at the one it means, shedding drops."""
    root, frames, t, rng = begun(first, last, 982)
    begin = FLINGS_AT - first
    head = moves.where(Rig(joints()), "swing", "mop", GRIP + (0.0, ABOVE, 0.0))[:, 0]
    start = head[min(FLINGS_AT + 1, len(head) - 1)]
    for n, (lag, wide, lift) in enumerate(((0, 7.5, 0.0), (2, 6.0, -1.0), (4, 4.2, -1.8))):
        u = np.clip((t - begin - lag) / REACHES, 0, 1)
        path = start + (MEETS - start) * u[:, None]
        path[:, 1] += 3.0 * 4 * u * (1 - u) + lift
        on = ((t >= begin + lag) & (t < begin + lag + REACHES)).astype(float)
        holder = root.add(Part(f"sheet{n}", turn=angles_of(frame_of(unit(MEETS - start)))))
        flat = holder.add(Part(f"sheet{n} flat", turn=angles_of(turned(-70, 0, 0))))
        arc = flat.add(Part(f"sheet{n} arc", turn=angles_of(turned(0, 0, 0))))
        crescent(arc, 140.0, 0.20 - 0.04 * n, (FOAM, SEA, DEEP)[n], (WHITE, FOAM, SEA)[n])
        size = wide * ease_out(u * 2.5, 2.0) * on
        holder.track = {"pos": path, "scale": np.repeat(size[:, None], 3, axis=1)}
    flash(root, "leaves", start, t, begin, 3.0, 1, 8, tints=(WHITE, FOAM))
    way = unit(MEETS - start)
    drops(root, "spray", t, begin, 22, start,
          lambda k, o: way * (1.2 + 2.4 * o[0]) + np.array((o[1] - 0.5, 0.25 + 0.9 * o[2], 0.0)), rng, 0.9)
    return [root], frames


def splash(first, last):
    """On the one who is struck, in that one's space: a crown of cold green-white water, and what drips after."""
    root, frames, t, rng = begun(first, last, 983)
    here = (0.0, 8.0, 3.0)
    flash(root, "hits", here, t, 0, 5.0, 2, 10, tints=(WHITE, FOAM))

    def crown(k, o):
        a = 2 * math.pi * (k + o[0]) / 22
        out = 0.35 + 0.45 * o[1]
        return np.array((math.sin(a) * out, 0.25 + 0.75 * o[2], math.cos(a) * out * 0.6))
    drops(root, "crown", t, 0, 22, here, crown, rng, 1.25, (18, 28))
    wave(root, "pool", (0.0, 0.4, 0.0), t, 4, 9, 16, SEA)
    sparks(root, "spark", here, t, 0, 8, 9, rng, size=(0.5, 1.1), tints=(WHITE, FOAM))
    drops(root, "drip", t, 14, 10, (0.0, 11.0, 2.0),
          lambda k, o: np.array(((o[0] - 0.5) * 0.22, 0.04, (o[1] - 0.5) * 0.12)), rng, 0.55, (14, 22))
    return [root], frames


# --- its end --------------------------------------------------------------------------------------

def passing(first, last):
    """It thins into fog that rises off the deck; what is left drips."""
    root, frames, t, rng = begun(first, last, 984)
    goes = 52 - first
    fog(root, "away", t, rng, (0.0, 4.0, 0.0), 18, 3.0, 17.0, (goes - 4, goes + 16), (24, 34), (1.4, 2.8))
    fog(root, "low", t, rng, (0.0, 1.0, 0.0), 10, 5.5, 1.5, (goes + 8, goes + 20), (20, 28))

    def up(k, own, u):
        a, r = 2 * math.pi * own[0] + 2 * u, 2.6 * own[1]
        return np.stack([np.sin(a) * r, 5 + (8 + 12 * own[2]) * u, np.cos(a) * r], axis=1)
    motes(root, "light", t, 12, rng, up, (FOAM, WHITE, SEA), size=(0.5, 1.1), begins=(goes, goes + 14),
          lasts=(22, 30))
    glow = root.add(Part("glow", (0.0, 7.0, 0.0)))
    bloom(glow, "glow", 5.0, dim(SEA, 0.45))
    glow.track = {"scale": np.repeat((pulse(t, goes, 10, 22) * smooth(goes, goes + 2, t))[:, None], 3, axis=1)}
    return [root], frames


# Each light: what makes it, and the frames of its scene it is shown for.
SHOWN = {"aboard": (aboard, 0, 82), "flung": (flung, 20, 50), "splash": (splash, 0, 44),
         "passing": (passing, 40, 104)}

# Its one shot: its first and last frame, then (frame, eye, target). The battle's own camera would undo the fade it
# goes with (docs/modding/models.md), so its end has one.
SHOTS = {"ends": (0, 108, [(0, (-18, 13, 34), (0, 9, 0)), (40, (-13, 12, 30), (0, 9, 0)),
                           (108, (-11, 14, 32), (0, 7, 0))])}
MIDDLE, NEAREST = (0.0, 8.0, 0.0), 22.0        # of it, and how near an eye may come to it
