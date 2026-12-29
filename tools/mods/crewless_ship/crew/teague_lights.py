"""Mossy Teague's light: green stew slung, stirred and heaved, the glow of his hot ladle, and the steam off all of it.

As Cinder Moll's (moll_lights.py): each is one model with a motion of its own, a row a frame from the frame its
command starts at, in his own space or, for what falls on another, in that one's. What leaves his ladle or his pot
follows them through the motion it is shown with (teague_moves.where).
"""

import math

import numpy as np

import teague_moves as moves
from teague_body import BOWL, HAT, POT, joints
import people       # noqa: F401,I001  (it finds the folder of the next)
from bones import Rig
from lights import begun, dust, flash, motes, ribbon, sparks, wave
from pearl_file import Part
from pearl_flight import smooth
from pearl_pieces import dim, ease_out, pulse
from twin_lights import bloom

PALE, GOO, DEEP = (0.88, 1.0, 0.52), (0.46, 0.86, 0.10), (0.18, 0.44, 0.05)
ORANGE, WHITE, STEAM = (0.95, 0.52, 0.12), (0.97, 1.0, 0.90), (0.22, 0.34, 0.18)
MEETS = np.array([0.0, 8.0, 80.0])      # where a glob meets the one he means, whom he faces
UNDER = [(-36.0, 77.0), (-12.0, 72.0), (12.0, 76.0), (36.0, 72.0)]      # along the party's line
RIM = POT + (0.0, 2.9, 0.0)             # the mouth of the pot in his hand
SLING_FLIES = 8


def path_of(motion, joint, at, first, frames):
    """Where a point of him is, a row a frame. The battle draws a fighter a frame ahead of its lights."""
    path = moves.where(Rig(joints()), motion, joint, at)[:, 0]
    return path[np.minimum(np.arange(first + 1, first + 1 + frames), len(path) - 1)]


def thrice(values):
    return np.repeat(np.asarray(values)[:, None], 3, axis=1)


def steam(root, name, at, t, begin, count, size, rng, far=4.0, rise=10.0, slow=30, every=2.0, tint=STEAM):
    """Puffs that leave a place, which may move, and rise."""
    at = np.broadcast_to(np.asarray(at, float), (len(t), 3))
    for k in range(count):
        puff = root.add(Part(f"{name}{k}"))
        bloom(puff, "glow", 1.0, tint)
        born = begin + every * k
        u = np.clip((t - born) / (slow * rng.uniform(0.8, 1.2)), 0, 1)
        go = 1 - (1 - u) ** 2.0
        stray = rng.uniform(-1, 1, 3) * (far, 0.2 * far, far)
        where = at[min(max(int(born), 0), len(t) - 1)] + stray * go[:, None]
        where[:, 1] += rise * u
        big = size * rng.uniform(0.7, 1.2) * (0.35 + 0.65 * go) * (u > 0) * (1 - smooth(0.4, 1.0, u))
        puff.track = {"pos": where, "scale": thrice(big)}


def splash(root, name, at, t, begin, count, reach, size, rng, up=1.0, lasts=16, tints=(GOO, PALE, GOO, ORANGE)):
    """Gobs of stew thrown out of a place, which fall and lie flat where they land."""
    at = np.asarray(at, float)
    for k in range(count):
        gob = root.add(Part(f"{name}{k}"))
        bloom(gob, "glow", 1.7, tints[k % len(tints)])
        bloom(gob, "glow", 0.8, tints[k % len(tints)])
        if k % 4 == 1:
            bloom(gob, "star", 0.7, PALE)
        a, far = 2 * math.pi * (k + rng.uniform(-0.3, 0.3)) / count, reach * rng.uniform(0.35, 1.0)
        high = reach * rng.uniform(0.3, 0.9) * up
        long = lasts * rng.uniform(0.8, 1.2)
        u = np.clip((t - begin) / long, 0, 1)
        where = np.stack([at[0] + math.sin(a) * far * u, at[1] * (1 - u) + 0.5 * u + high * 4 * u * (1 - u),
                          at[2] + math.cos(a) * far * u], axis=1)
        where[:, 1] = np.maximum(where[:, 1], 0.5)
        lies = smooth(long, long + 3, t - begin)
        big = size * rng.uniform(0.6, 1.2) * (t >= begin) * (1 - smooth(long + 6, long + 14, t - begin))
        gob.track = {"pos": where, "scale": np.stack([big * (1 + 0.9 * lies), big * (1 - 0.7 * lies),
                                                      big * (1 + 0.9 * lies)], axis=1)}


def bubbles(root, name, places, t, begin, end, size, rng, count=10):
    """Bubbles that swell where the stew lies, or in the pot, and pop. places: [(3,)] or a row a frame."""
    for k in range(count):
        heart = root.add(Part(f"{name}{k}"))
        bloom(heart, "glow", 1.0, GOO if k % 3 else PALE)
        bloom(heart, "star", 0.5, WHITE)
        long = int(rng.integers(8, 14))
        start = begin + rng.uniform(0, long)
        turn = np.floor((t - start) / long)
        own = (t - start) / long - turn
        a, r = 2.4 * turn + 2 * math.pi * k / count, np.abs(np.sin(1.7 * turn + k))
        spot = places[k % len(places)]
        off = np.stack([np.sin(a) * r * spot[1], 0.4 + size * 0.7 * own, np.cos(a) * r * spot[1]], axis=1)
        on = (t >= start) & (t < end)
        big = size * on * np.where(own < 0.85, own ** 0.7, 1.35 * (1 - own) / 0.15) * rng.uniform(0.7, 1.2)
        heart.track = {"pos": spot[0] + off, "scale": thrice(np.maximum(big, 0))}


def glob(root, name, path, t, begin, lasts, size, rng, tail=5):
    """A lump of stew along a path, which wobbles, and what drips off it."""
    on = (t >= begin) & (t <= begin + lasts)
    for k, (tint, big, late) in enumerate(((GOO, 3.4, 0), (PALE, 1.3, 0), (GOO, 2.5, 1), (GOO, 1.6, 2))):
        lump = root.add(Part(f"{name} {k}"))
        bloom(lump, "glow", 1.0, tint)
        where = path[np.clip(np.arange(len(t)) - late, 0, len(path) - 1)]
        wobble = np.sin(t * 2.3 + 2 * k)
        base = size * big * on
        lump.track = {"pos": where, "scale": np.stack([base * (1 + 0.2 * wobble), base * (1 - 0.2 * wobble), base],
                                                      axis=1)}
    for k in range(tail):
        f = int(begin + (k + 0.3) * lasts / tail)
        drop = root.add(Part(f"{name} drop{k}"))
        bloom(drop, "glow", 1.0, GOO)
        u = np.maximum(t - f, 0)
        where = path[min(f, len(path) - 1)] + rng.uniform(-0.8, 0.8, 3) + np.stack([0 * u, -0.25 * u * u, 0 * u],
             axis=1)
        where[:, 1] = np.maximum(where[:, 1], 0.4)
        drop.track = {"pos": where, "scale": thrice(size * 0.8 * (t >= f) * (1 - smooth(f + 4, f + 14, t)))}


def arc(start, goal, t, begin, lasts, high):
    u = np.clip((t - begin) / lasts, 0, 1)
    path = start + (goal - start) * u[:, None]
    path[:, 1] += high * 4 * u * (1 - u)
    return path


# --- how he comes ---------------------------------------------------------------------------------

def arrival(first, last):
    """He hits the deck, bounces, hits it again, and the ladle drops into his fist."""
    root, frames, t, rng = begun(first, last, 801)
    lands, again = moves.LANDS_AT - first, moves.LANDS_AT + 15 - first
    for k, (begin, much) in enumerate(((lands, 1.0), (again, 0.6))):
        dust(root, f"dust{k} ", (0, 0, 0), t, begin, 10, 17 * much, 8.0 * much, rng)
        wave(root, f"ground{k}", (0.0, 0.5, 0.0), t, begin, 19 * much, 14, dim(GOO, 0.7))
    sparks(root, "spark", (0.0, 1.0, 0.0), t, lands, 10, 12, rng, size=(0.8, 1.6), tints=(PALE, GOO))
    bowl = path_of("come", "ladle", BOWL, first, frames)
    catch = moves.CATCH_AT - first
    flash(root, "caught", bowl[catch], t, catch, 5.0, 2, 9, tints=(WHITE, GOO))
    splash(root, "slops", bowl[catch], t, catch, 9, 8.0, 1.2, rng, up=0.8)
    return [root], frames


# --- a ladle of stew ------------------------------------------------------------------------------

def slung(first, last):
    """It leaves the bowl of the ladle and sails at the one he means."""
    root, frames, t, rng = begun(first, last, 811)
    begin = moves.SLUNG_AT - first
    bowl = path_of("sling", "ladle", BOWL, first, frames)
    at = bowl[begin]
    flash(root, "leaves", at, t, begin, 4.0, 1, 7, tints=(PALE, GOO))
    splash(root, "spill", at, t, begin, 7, 6.0, 1.0, rng, up=0.5, lasts=14)
    glob(root, "glob", arc(at, MEETS, t, begin, SLING_FLIES, 4.0), t, begin, SLING_FLIES, 1.6, rng, tail=7)
    return [root], frames


def splat(first, last):
    """Where it lands, in the space of the one it lands on."""
    root, frames, t, rng = begun(first, last, 812)
    flash(root, "smack", (0.0, 8.0, 2.0), t, 0, 7.0, 1, 10, tints=(GOO, DEEP))
    splash(root, "drop", (0.0, 9.0, 0.0), t, 0, 22, 16.0, 2.4, rng)
    for k in range(5):                  # and what sticks runs down
        run = root.add(Part(f"run{k}"))
        bloom(run, "glow", 1.0, GOO if k % 2 else DEEP)
        x, y = rng.uniform(-3.5, 3.5), rng.uniform(7, 12)
        u = np.clip((t - 1) / (frames - 4), 0, 1)
        big = rng.uniform(1.6, 2.8) * (t >= 1) * (1 - smooth(0.6, 1.0, u))
        run.track = {"pos": np.stack([x + 0 * u, y - 6 * u ** 1.6, 3.0 + 0 * u], axis=1),
                     "scale": np.stack([big * 0.8, big * (1 + 1.6 * u), big * 0.8], axis=1)}
    steam(root, "steam", (0.0, 8.0, 0.0), t, 4, 7, 6.0, rng, far=5.0, slow=22, every=1.5)
    return [root], frames


# --- yesterday's stew -----------------------------------------------------------------------------

def stirred(first, last):
    """It bubbles and reeks in the pot while he stirs."""
    root, frames, t, rng = begun(first, last, 821)
    mouth = path_of("stew", "pot", RIM, first, frames)
    off = moves.POT_OFF - first
    flash(root, "lid", mouth[off + 6], t, off + 5, 2.4, 2, 8, tints=(GOO, DEEP))
    open_at, shut = 20 - first, moves.STEW_AT - first
    steam(root, "reek", mouth, t, open_at, 20, 4.0, rng, far=3.0, rise=12.0, slow=26, every=2.4)
    bubbles(root, "bubble", [(mouth - (0.0, 0.3, 0.0), 1.6)], t, open_at, shut, 1.1, rng, count=7)
    bowl = path_of("stew", "ladle", BOWL, first, frames)
    for k, f in enumerate((34, 40, 47, 53)):
        splash(root, f"slop{k} ", bowl[f - first], t, f - first, 4, 6.0, 0.9, rng, up=1.2, lasts=13)

    def flies(k, own, u):               # and something buzzes round it
        a = 2 * math.pi * own[0] + (9 + 5 * own[1]) * u * (1 if k % 2 else -1)
        r = 2.5 + 2.5 * own[2]
        return mouth + np.stack([np.sin(a) * r, 2.0 + 1.5 * np.sin(2.3 * a) + 2 * own[3], np.cos(a) * r], axis=1)
    motes(root, "fly", t, 6, rng, flies, (PALE, GOO), size=(0.45, 0.7), begins=(open_at, open_at + 8), lasts=(30, 40))
    return [root], frames


def heaved(first, last):
    """The whole pot's worth, in one wide wave over the party's ground."""
    root, frames, t, rng = begun(first, last, 831)
    begin = moves.STEW_AT - first
    at = path_of("stew", "pot", RIM, first, frames)[begin]
    flash(root, "out", at, t, begin, 6.0, 2, 9, tints=(PALE, GOO))
    splash(root, "spill", at, t, begin, 10, 12.0, 1.4, rng, up=0.6, lasts=15)
    wave_front(root, t, begin, at)
    for k in range(9):                  # the lumps of the wave, side by side
        x = -44 + 88 * k / 8
        goal = np.array([x, 2.0, 74 + 5 * math.sin(k * 2.2) - 6 * (k % 2)])
        lands = 11 + (k * 3) % 5
        glob(root, f"wave{k} ", arc(at, goal, t, begin + (k % 3), lands, 13.0 + 3 * (k % 3)), t, begin + (k % 3),
             lands,
             2.3, rng, tail=2)
    for k, (x, z) in enumerate(UNDER):
        lands = begin + 12 + 2 * k
        flash(root, f"smack{k}", (x, 4.0, z), t, lands, 10.0, 1, 11, tints=(PALE, GOO))
        splash(root, f"burst{k} ", (x, 3.0, z), t, lands, 8, 14.0, 2.8, rng, lasts=15)
    wave(root, "front", (0.0, 0.7, 74.0), t, begin + 12, 62, 24, GOO, sides=32)
    return [root], frames


def wave_front(root, t, begin, at):
    """The body of the wave: a curling band as wide as the party's line, which rolls out from the pot to them."""
    u = np.clip((t - begin) / 17, 0, 1)
    where = np.stack([at[0] * (1 - u), at[1] * (1 - u) ** 2 + 2.0 + 9.0 * np.sin(math.pi * u),
                      at[2] + (74 - at[2]) * u],
                     axis=1)
    there = (t >= begin) * (1 - smooth(begin + 15, begin + 23, t))
    wide = (3.0 + 45.0 * ease_out(u, 1.6)) * (t >= begin)
    x = np.linspace(-1, 1, 25)
    for k, (tint, half, high, back) in enumerate(((DEEP, 6.0, -2.5, -5.0), (GOO, 4.0, 0.0, -1.5),
                                                  (PALE, 1.1, 3.2, 0.0))):
        band = root.add(Part(f"front{k}"))
        points = np.stack([x, high + 1.7 * np.sin(x * 11 + 2 * k), back - 6.0 * x * x], axis=1)
        ends = np.clip(1.25 - np.abs(x) ** 3 * 1.2, 0, 1)
        ribbon(band, points, half * ends, [dim(tint, 0.3 + 0.7 * e) for e in ends], np.array((45.0, 1.0, 1.0)),
               sides=((0.0, 1.0, 0.25),))
        band.track = {"pos": where, "scale": np.stack([wide * there, there * (1 + 0.15 * np.sin(t * 1.9 + k)),
                                                       there], axis=1)}


def mire(first, last):
    """It lies there, bubbling and steaming."""
    root, frames, t, rng = begun(first, last, 832)
    for k in range(20):
        x, z = UNDER[k % 4]
        pool = root.add(Part(f"pool{k}", (x + rng.uniform(-11, 11), 0.5, z + rng.uniform(-9, 9))))
        bloom(pool, "glow", 1.0, DEEP if k % 3 else GOO)
        begin, end = rng.uniform(0, 5), frames - rng.uniform(1, 12)
        big = rng.uniform(9, 15) * smooth(begin, begin + 5, t) * (1 - smooth(end - 12, end, t))
        pool.track = {"scale": np.stack([big * (1 + 0.06 * np.sin(t * 0.7 + k)), 0.16 * big, big], axis=1)}
    places = [(np.broadcast_to((x, 0.5, z), (frames, 3)), 11.0) for x, z in UNDER]
    bubbles(root, "bubble", places, t, 2, frames - 6, 4.2, rng, count=24)
    for k, (x, z) in enumerate(UNDER):
        steam(root, f"steam{k} ", (x, 2.0, z), t, 3 + 2 * k, 6, 7.0, rng, far=9.0, rise=17.0, slow=24, every=4.0)
    return [root], frames


# --- the hot ladle --------------------------------------------------------------------------------

def heating(first, last):
    """The bowl drinks in light until it glows, and he brings it down on the deck."""
    root, frames, t, rng = begun(first, last, 841)
    bowl = path_of("slam", "ladle", BOWL, first, frames)
    ready, down = 30 - first, moves.SMASH_AT - first

    def drawn_in(k, own, u):            # motes that come to the bowl from all round
        a, b = 2 * math.pi * own[0], math.pi * (own[1] - 0.5)
        way = np.array([math.cos(b) * math.sin(a), math.sin(b), math.cos(b) * math.cos(a)])
        return bowl + way * ((8 + 5 * own[2]) * (1 - u) ** 1.3)[:, None]
    motes(root, "draw", t, 22, rng, drawn_in, (PALE, GOO, WHITE), size=(0.6, 1.3), begins=(12 - first, 27 - first),
          lasts=(9, 14))
    flash(root, "glows", bowl, t, ready, 8.0, 4, 10, tints=(WHITE, GOO))
    heart = root.add(Part("heat"))
    bloom(heart, "glow", 1.0, GOO)
    heat = 5.0 * smooth(14 - first, ready, t) * (1 - smooth(down + 4, down + 16, t)) * (1 + 0.14 * np.sin(t * 2.4))
    heart.track = {"pos": bowl, "scale": thrice(heat)}
    steam(root, "steam", bowl, t, ready - 6, 9, 3.2, rng, far=2.0, rise=9.0, slow=20, every=2.5)
    at = (bowl[down][0], 0.6, bowl[down][2])
    flash(root, "strikes", bowl[down], t, down, 11.0, 1, 13, tints=(WHITE, GOO))
    wave(root, "deck", at, t, down, 20, 14, GOO)
    wave(root, "deck2", at, t, down + 3, 13, 12, DEEP)
    sparks(root, "spark", at, t, down, 14, 16, rng, size=(0.9, 1.9), tints=(WHITE, GOO))
    return [root], frames


def great_ladle(first, last):
    """A ladle of green light as long as three of the party comes down on the one he means."""
    root, frames, t, rng = begun(first, last, 842)
    hits, pivot, long = 9, np.array([0.0, 10.0, 23.0]), 23.0
    ladle = root.add(Part("ladle", tuple(pivot)))
    one = np.ones(3)
    handle = np.array([(0.0, 0.0, 5.0 - (long + 1) * u) for u in np.linspace(0, 1, 9)])
    for half, tint in ((2.2, DEEP), (1.1, GOO), (0.4, PALE)):
        ribbon(ladle, handle, [half] * 9, [tint] * 9, one)
    middle = np.array([0.0, 0.0, -long])
    turn = np.linspace(0, 2 * math.pi, 19)
    for high, wide, half in ((0.0, 7.0, 1.1), (-2.8, 5.8, 0.6)):        # the bowl: two hoops and its ribs
        ring = middle + np.stack([wide * np.sin(turn), high + 0 * turn, wide * np.cos(turn)], axis=1)
        for much, tint in ((2.2, DEEP), (1.0, GOO), (0.35, PALE)):
            ribbon(ladle, ring, [half * much] * 19, [tint] * 19, one, sides=((0.0, 1.0, 0.0), (0.7, 0.2, 0.7)))
    deep = np.linspace(-math.pi / 2, math.pi / 2, 9)
    for a in (0.0, math.pi / 3, 2 * math.pi / 3):
        rib = middle + np.stack([7.0 * np.sin(deep) * math.sin(a), -5.0 * np.cos(deep),
                                 7.0 * np.sin(deep) * math.cos(a)],
                                axis=1)
        ribbon(ladle, rib, [1.3] * 9, [dim(GOO, 0.7)] * 9, one, sides=((1.0, 0.0, 0.3), (0.0, 0.3, 1.0)))
    u = np.clip(t / hits, 0, 1)
    lean = 100.0 * (1 - u ** 2.4) - 4.0 + 7.0 * np.sin(np.clip((t - hits) / 6, 0, 1) * math.pi)
    size = ease_out(t / 4, 2.0) * (1 - smooth(hits + 9, hits + 18, t))
    ladle.track = {"ang": np.stack([lean * 65536 / 360, 0 * t, 0 * t], axis=1), "scale": thrice(size)}
    rad = np.radians(lean)
    bowl = pivot + np.stack([0 * t, np.sin(rad) * long, -np.cos(rad) * long], axis=1) * size[:, None]
    full = root.add(Part("full"))
    bloom(full, "glow", 1.4, GOO)
    bloom(full, "star", 1.0, PALE)
    full.track = {"pos": bowl, "scale": thrice(6.0 * size)}
    flash(root, "smack", (0.0, 9.0, 0.0), t, hits, 13.0, 1, 13, tints=(WHITE, GOO))
    wave(root, "ground", (0.0, 0.6, 0.0), t, hits, 19, 13, GOO)
    splash(root, "drop", (0.0, 8.0, 0.0), t, hits, 18, 18.0, 2.2, rng, lasts=14)
    sparks(root, "spark", (0.0, 8.0, 0.0), t, hits, 12, 17, rng, tints=(WHITE, GOO))
    steam(root, "steam", (0.0, 6.0, 0.0), t, hits + 3, 7, 8.0, rng, far=8.0, rise=14.0, slow=20, every=1.0)
    return [root], frames


# --- his own bowl ---------------------------------------------------------------------------------

def helping(first, last):
    """Green steam and drops of light that rise round him: it does him good."""
    root, frames, t, rng = begun(first, last, 851)
    bowl = path_of("eats", "ladle", BOWL, first, frames)
    steam(root, "sip", bowl, t, 6 - first, 10, 2.6, rng, far=2.0, rise=7.0, slow=20, every=3.0)
    for k, begin in enumerate((36, 48, 60)):
        ring = root.add(Part(f"ring{k}"))
        u = np.clip((t - (begin - first)) / 22, 0, 1)
        turn = np.linspace(0, 2 * math.pi, 25)
        points = np.stack([np.sin(turn), 0 * turn, np.cos(turn)], axis=1) * 9.0
        ribbon(ring, points, [0.7] * 25, [PALE if k == 1 else GOO] * 25, np.ones(3), sides=((0.0, 1.0, 0.0),))
        wide = (1.15 - 0.45 * u) * (u > 0) * (u < 1)
        ring.track = {"pos": np.stack([0 * u, 1 + 21 * u, 0 * u], axis=1),
                      "scale": np.stack([wide, np.sin(math.pi * u), wide], axis=1)}

    def rises(k, own, u):
        a, r = 2 * math.pi * own[0] + 2.0 * u, 6 + 4 * own[1]
        return np.stack([np.sin(a) * r, 1 + (14 + 12 * own[2]) * u, np.cos(a) * r], axis=1)
    motes(root, "good", t, 26, rng, rises, (PALE, GOO, WHITE), size=(0.8, 1.8), begins=(32 - first, 58 - first),
          lasts=(18, 28))
    steam(root, "steam", (0.0, 2.0, 0.0), t, 36 - first, 9, 5.0, rng, far=7.0, rise=14.0, slow=24, every=2.5)
    glow = root.add(Part("glow", (0.0, 9.0, 0.0)))
    bloom(glow, "glow", 12.0, dim(GOO, 0.6))
    glow.track = {"scale": thrice(pulse(t, 38 - first, 10, 26))}
    return [root], frames


# --- his end --------------------------------------------------------------------------------------

def passing(first, last):
    """A last puff out of the empty pot, he sits down on it, and moss and embers are all that is left."""
    root, frames, t, rng = begun(first, last, 861)
    off = 23 - first
    mouth = path_of("fall", "pot", RIM, first, frames)
    steam(root, "last", mouth[50 - first], t, 52 - first, 4, 3.0, rng, far=2.0, rise=8.0, slow=30, every=5.0)
    head = path_of("fall", "head", HAT, first, frames)
    flash(root, "off", head[off], t, off, 6.0, 2, 10, tints=(PALE, GOO))
    sits = moves.SITS_AT - first
    dust(root, "dust", (0.0, 0.0, -3.0), t, sits, 10, 15, 6.0, rng)
    wave(root, "ground", (0.0, 0.5, -3.0), t, sits, 21, 14, dim(GOO, 0.7))
    goes = 112 - first

    def away(k, own, u):                # he was one of a ghost ship's crew
        a, r = 2 * math.pi * own[0], 8 * math.sqrt(own[1])
        return np.stack([math.sin(a) * r + 1.6 * np.sin(u * 5 + a), 1 + (12 + 22 * own[2]) * u ** 1.2,
                         -2 + math.cos(a) * r + 1.6 * np.cos(u * 4 + a)], axis=1)
    motes(root, "away", t, 30, rng, away, (PALE, GOO, ORANGE, DEEP), size=(0.9, 2.0), begins=(goes, goes + 16),
          lasts=(24, 34))
    glow = root.add(Part("glow", (0.0, 5.0, -2.0)))
    bloom(glow, "glow", 13.0, dim(GOO, 0.55))
    glow.track = {"scale": thrice(pulse(t, goes, 8, 30))}
    return [root], frames


# Each light: what makes it, and the frames of its scene it is shown for.
SHOWN = {
    "arrival": (arrival, 16, 72), "slung": (slung, 28, 56), "splat": (splat, 0, 30), "stirred": (stirred, 14, 80),
    "heaved": (heaved, 68, 112), "mire": (mire, 84, 116), "heating": (heating, 10, 74), "ladle": (great_ladle, 0, 34),
    "helping": (helping, 6, 86), "passing": (passing, 6, 170),
}

# Each shot: its first and last frame, then (frame, eye, target); between those it glides (shots.py).
SHOTS = {
    # Yesterday's Stew: close on the pot while he stirs, and then from behind him over the party's ground
    "stirs": (0, 66, [(0, (14, 13, 36), (0, 11, 0)), (26, (9, 19, 28), (1, 11, 2)), (52, (4, 20, 29), (1, 10, 3)),
                      (66, (-6, 15, 35), (1, 11, 2))]),
    "over them": (66, 116, [(66, (38, 32, -36), (0, 7, 42)), (116, (32, 40, -42), (0, 3, 54))]),
    # Hot Ladle: from below while the bowl heats, then on the one it falls on
    "heats": (0, 46, [(0, (-18, 9, 38), (-1, 12, 0)), (34, (-15, 6, 38), (-1, 15, 0)),
                      (46, (-20, 10, 40), (-1, 9, 3))]),
    "comes down": (46, 84, [(46, (22, 14, 34), (0, 12, 3)), (84, (18, 17, 36), (0, 8, 0))]),
    # his end
    "ends": (0, 176, [(0, (-16, 12, 38), (0, 12, 0)), (34, (-4, 16, 33), (0, 11, 2)), (70, (10, 13, 34), (0, 10, 0)),
                      (100, (26, 11, 24), (0, 7, -2)), (176, (24, 18, 30), (0, 8, -2))]),
}
MIDDLE, NEAREST = (0.0, 10.0, 0.0), 22.0       # of him, and how near an eye may come to it
