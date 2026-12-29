"""Captain Blackwick's light: his arrival out of fog, the pale cut, the lantern blade in six colours, the fog that
brings his hands, the light that runs into the lantern and Last Light, and how he goes out.

As Cinder Moll's (moll_lights.py): each is one model with a motion of its own, a row a frame from the frame its
command starts at, in his own space or, for what falls on another, in that one's. What leaves his sword or his lantern
follows them through the motion it is shown with (blackwick_moves.where).
"""

import math

import numpy as np

import blackwick_moves as moves
from blackwick_body import COLOURS, EYES, HUES, LAMP, LONG, joints, on_sword, under
from blackwick_shape import EYE
from people import unit     # noqa: I001  (it finds the folder of the next)
from bones import Rig
from lights import begun, crescent, flash, motes, plume, ribbon, sparks, swish, wave
from pearl_file import Part, angles_of
from pearl_flight import smooth
from pearl_pieces import closing, dim, ease_out, hoop, pulse
from twin_lights import bloom, frame_of

WHITE, PALE, GHOST = (1.0, 0.99, 0.95), (0.70, 0.86, 0.88), (0.42, 0.62, 0.62)
FOG, DEEPFOG, GREEN = (0.20, 0.30, 0.28), (0.09, 0.16, 0.16), (0.40, 0.72, 0.52)
AMBER, GOLD = (1.0, 0.72, 0.20), (1.0, 0.55, 0.10)
MEETS = np.array([0.0, 8.0, 80.0])      # where a blow meets the one he means, whom he faces
UNDER = [(-36.0, 77.0), (-12.0, 72.0), (12.0, 76.0), (36.0, 72.0)]      # along the party's line
SIX = HUES[:6]


def pale(colour, much=0.55):
    """A colour on its way to white."""
    return tuple(c + (1 - c) * much for c in colour)


def path_of(motion, joint, at, first, frames):
    """Where a point of him is, a row a frame. The battle draws a fighter a frame ahead of its lights."""
    path = moves.where(Rig(joints()), motion, joint, at)[:, 0]
    return path[np.minimum(np.arange(first + 1, first + 1 + frames), len(path) - 1)]


def glows(root, name, at, size, colours=(WHITE, AMBER), star=1.4):
    """A light with a bright heart, at a place or a path, its size a row a frame."""
    heart = root.add(Part(name, at if np.ndim(at) == 1 else (0, 0, 0)))
    bloom(heart, "star", star, colours[0])
    bloom(heart, "glow", 1.0, colours[1])
    heart.track = {"scale": np.repeat(np.asarray(size, float)[:, None], 3, axis=1)}
    if np.ndim(at) == 2:
        heart.track["pos"] = at
    return heart


def fog(root, name, t, count, rng, centre, spread, size, begins, lasts, colour=FOG, rise=8.0, drift=(0, 0, 0)):
    """Banks of fog: soft puffs that well up, drift and thin out."""
    for k in range(count):
        puff = root.add(Part(f"{name}{k}"))
        bloom(puff, "glow", 1.0, colour if k % 2 else dim(colour, 0.65))
        begin, long = rng.uniform(*begins), rng.uniform(*lasts)
        u = np.clip((t - begin) / long, 0, 1)
        at = np.asarray(centre, float) + rng.uniform(-1, 1, 3) * spread
        where = at + np.asarray(drift, float) * u[:, None]
        where[:, 0] += 2.0 * np.sin(u * 4 + k)
        where[:, 1] += rise * u
        big = size * rng.uniform(0.7, 1.25) * smooth(0, 0.25, u) * (1 - smooth(0.6, 1.0, u))
        puff.track = {"pos": where, "scale": np.stack([big, 0.65 * big, big], axis=1)}


def line(root, name, ends, colours, wide, size=None):
    """A straight ray of one unit along +x, broad from all round, for a part to stretch and turn."""
    part = root.add(Part(name))
    points = np.zeros((5, 3))
    points[:, 0] = np.linspace(0, ends, 5)
    opens = np.linspace(0.45, 1.5, 5)
    for much, colour in zip((2.6, 1.2, 0.42), (dim(colours[0], 0.32), dim(colours[0], 0.85), colours[1])):
        ribbon(part, points, wide * much * opens, [colour, colour, colour, dim(colour, 0.7), dim(colour, 0.15)],
               np.ones(3))
    return part


def stretched(part, start, ways, long, thin):
    """Puts a ray at a place, pointing a way a row a frame, so long and so broad."""
    turns, near = np.empty((len(long), 3)), np.zeros(3)
    for f, way in enumerate(ways):
        near = angles_of(frame_of(unit(way), (0.0, 1.0, 0.05)), near)
        turns[f] = near
    part.track = {"pos": np.broadcast_to(start, (len(long), 3)).copy(), "ang": turns,
                  "scale": np.stack([long, thin, thin], axis=1)}


# --- how he comes ---------------------------------------------------------------------------------

def arrival(first, last):
    """Fog; two amber eyes in it; the lantern; and at last the sword, drawn with one stroke."""
    root, frames, t, rng = begun(first, last, 901)
    fog(root, "bank", t, 12, rng, (0.0, 4.0, 3.0), (20.0, 4.0, 8.0), 13.0, (-8 - first, 40 - first), (48, 80),
        dim(FOG, 0.6), rise=7.0)
    fog(root, "shroud", t, 9, rng, (0.0, 17.0, 3.0), (7.0, 9.0, 3.0), 12.0, (2 - first, 30 - first), (30, 46),
        dim(DEEPFOG, 0.7), rise=4.0)
    lit = moves.EYES_AT - first - 14
    for side, joint in ((1, "eyeL"), (-1, "eyeR")):
        at = path_of("come", joint, np.array([EYE[0] * side, EYE[1], EYE[2] + 1.0]), first, frames)
        at[:moves.APPEARS_AT + 12 - first] = at[moves.APPEARS_AT + 12 - first]   # they are there before he is
        size = 1.4 * EYES * smooth(lit, lit + 6, t) * (1 - smooth(68 - first, 84 - first, t))
        glows(root, "eye " + joint, at, size * (1 + 0.6 * pulse(t, lit + 4, 3, 14)), star=1.6)
    lamp = path_of("come", "lantern", under(LAMP), first, frames)
    on = moves.LAMP_AT - first
    glows(root, "lamp", lamp, 6.0 * pulse(t, on, 8, 40), (dim(WHITE, 0.6), dim(GHOST, 0.8)), star=1.0)
    wave(root, "stir", (0.0, 0.6, 0.0), t, on + 2, 22, 30, GHOST)
    comes = moves.APPEARS_AT - first
    flash(root, "comes", (0.0, 13.0, 1.0), t, comes - 2, 15.0, 6, 18, tints=(dim(PALE, 0.55), dim(GHOST, 0.6)))
    drawn = moves.DRAW_AT - first
    tips = path_of("come", "sword", on_sword(LONG), first, frames)
    mids = path_of("come", "sword", on_sword(LONG * 0.55), first, frames)
    swish(root, "stroke", (tips[drawn - 4:drawn + 6] + mids[drawn - 4:drawn + 6]) / 2, t, drawn - 4, 3.0, PALE,
          stays=9)
    flash(root, "bright", tips[min(drawn + 3, frames - 1)], t, drawn + 2, 5.0, 2, 14, tints=(WHITE, GHOST))
    sparks(root, "spark", tips[min(drawn + 3, frames - 1)], t, drawn + 3, 8, 9, rng, size=(0.7, 1.5),
           tints=(WHITE, PALE))
    return [root], frames


# --- one slow cut ---------------------------------------------------------------------------------

FLIES = 9


def cut(first, last):
    """What his blade leaves in the air, and the crescent of pale light that flies off it."""
    root, frames, t, rng = begun(first, last, 911)
    tips = path_of("cut", "sword", on_sword(LONG), first, frames)
    mids = path_of("cut", "sword", on_sword(LONG * 0.55), first, frames)
    a, b = moves.CUT_AT - 7 - first, moves.CUT_AT + 8 - first
    swish(root, "trail", (tips[a:b] + mids[a:b]) / 2, t, a, 3.4, PALE, stays=8)
    begin = moves.CUT_AT - first
    start = np.array([-2.0, 14.0, 12.0])
    flash(root, "off", start, t, begin, 5.5, 2, 10, tints=(WHITE, GHOST))
    u = np.clip((t - begin) / FLIES, 0, 1)
    path = start + (MEETS - start) * u[:, None]
    way = unit(MEETS - start)
    for k, (back, big, colour) in enumerate(((0.0, 13.0, PALE), (5.0, 11.0, GHOST), (9.5, 8.5, DEEPFOG))):
        wing = root.add(Part(f"crescent{k}", turn=angles_of(frame_of(way, (0.55, 1.0, 0.0)))))
        crescent(wing, 150, 0.17, colour, WHITE if k == 0 else colour)
        size = big * ease_out((t - begin) / 4, 2.0) * ((t > begin) & (t < begin + FLIES + k))
        wing.track = {"pos": path - way * back, "scale": np.repeat(size[:, None], 3, axis=1)}
    sparks(root, "spark", start, t, begin, 8, 12, rng, size=(0.6, 1.4), tints=(WHITE, PALE))
    return [root], frames


def slash(first, last):
    """Where it lands: one broad pale crescent right across, in the space of the one it lands on."""
    root, frames, t, rng = begun(first, last, 912)
    u = ease_out(t / 7, 2.2)
    for k, (late, big, colour, core) in enumerate(((0, 15.0, PALE, WHITE), (1, 17.0, GHOST, PALE))):
        way = unit((0.92, -0.38, 0.0))
        wing = root.add(Part(f"slash{k}", turn=angles_of(frame_of(way, (0.0, 0.0, 1.0)))))
        crescent(wing, 160, 0.14, colour, core)
        go = ease_out((t - late) / 7, 2.2)
        size = big * (t >= late) * (1 - closing(5, 16, t - late))
        wing.track = {"pos": np.array([-4.0, 11.0, 4.0]) + way * (14 * go)[:, None],
                      "scale": np.stack([size, size, size * (1 + 0.3 * u)], axis=1)}
    flash(root, "hit", (0.0, 8.0, 2.0), t, 2, 7.0, 2, 12, tints=(WHITE, GHOST))
    sparks(root, "spark", (0.0, 8.0, 0.0), t, 2, 12, 15, rng, tints=(WHITE, PALE))
    wave(root, "ring", (0.0, 0.5, 0.0), t, 3, 17, 14, GHOST)
    return [root], frames


# --- the lantern blade ----------------------------------------------------------------------------

def kindle(colour):
    """He draws the blade along the lantern, and it takes fire; he lifts it, and brings it down."""
    def make(first, last):
        root, frames, t, rng = begun(first, last, 921)
        catches, chop = moves.CATCHES_AT - first, moves.CHOP_AT - first
        lamp = path_of("blade", "lantern", under(LAMP), first, frames)
        tips = path_of("blade", "sword", on_sword(LONG), first, frames)
        mids = path_of("blade", "sword", on_sword(LONG * 0.55), first, frames)
        swell = smooth(8, catches, t) * (1 - smooth(catches + 10, chop, t))
        glows(root, "lamp", lamp, 4.5 * swell * (1 + 0.12 * np.sin(t * 1.9)), (pale(colour), dim(colour, 0.7)))
        flash(root, "takes", lamp[catches], t, catches, 7.0, 3, 14, tints=(pale(colour), colour))
        # sparks that run off where the blade goes past the glass
        for k in range(3):
            born = int(catches - 6 + k * 7)
            sparks(root, f"grind{k} ", lamp[born] + (0, 0, 2.0), t, born, 2, 7.0, rng, up=0.6, size=(0.6, 1.3),
                   lasts=(8, 13), tints=(pale(colour), colour))

        def up_it(k, own, u):           # embers that rise along the blade while he holds it high
            hold = tips[min(moves.CHOP_AT - 8 - first, frames - 1)]
            a = 2 * math.pi * own[0] + 5 * u
            r = (2 + 9 * own[1]) * (1 - u)
            return hold + np.stack([np.cos(a) * r, -18 * (1 - u) + 6 * u * own[2], np.sin(a) * r], axis=1)
        motes(root, "rise", t, 4, rng, up_it, (pale(colour), colour), size=(0.9, 2.0),
              begins=(catches + 6, chop - 20), lasts=(14, 22))
        high = moves.CHOP_AT - 12 - first
        flash(root, "high", tips[high], t, high - 2, 8.0, 5, 12, tints=(pale(colour), colour))
        a, b = chop - 7, chop + 3
        swish(root, "fall", (tips[a:b] + mids[a:b]) / 2, t, a, 4.6, colour, core=pale(colour), stays=9)
        wave(root, "ground", (0.0, 0.6, 6.0), t, chop, 26, 18, colour)
        return [root], frames
    return make


def drop(colour):
    """A tall burning blade of the colour comes down on the one he means, in that one's space."""
    def make(first, last):
        root, frames, t, rng = begun(first, last, 931)
        lands = 9
        u = np.clip(t / lands, 0, 1) ** 2.2
        high = 62.0 * (1 - u)                               # of its point above the ground
        there = smooth(0, 3, t) * (1 - closing(lands + 8, lands + 20, t))
        blade = root.add(Part("blade"))
        ys = np.array([0.0, 3.0, 8.0, 20.0, 30.0, 34.0])
        points = np.stack([0 * ys, ys, 0 * ys], axis=1)
        sides = ((1.0, 0.0, 0.0), (0.0, 0.0, 1.0))
        for halves, tint in (((0.1, 3.8, 5.4, 4.6, 3.6, 0.6), dim(colour, 0.45)),
                             ((0.1, 1.9, 2.9, 2.6, 2.2, 0.4), colour),
                             ((0.05, 0.4, 0.7, 0.6, 0.5, 0.1), pale(colour))):
            ribbon(blade, points, halves, [tint] * len(ys), np.ones(3), sides)
        ribbon(blade, [(-8, 34, 0), (0, 34, 0), (8, 34, 0)], (0.3, 1.7, 0.3), [colour] * 3, np.ones(3),
               ((0, 1, 0),) * 2)
        ribbon(blade, [(0, 34, 0), (0, 40, 0)], (0.9, 0.7), [dim(colour, 0.8)] * 2, np.ones(3), sides)
        where = np.stack([0 * t, high, 0 * t], axis=1)
        blade.track = {"pos": where, "scale": np.stack([there, smooth(0, 4, t), there], axis=1)}
        # the flames off its edges
        for k in range(7):
            side, y = (-1) ** k, 4.0 + 4.4 * k
            lick = root.add(Part(f"lick{k}", turn=angles_of(frame_of(unit((side * 0.45, 1.0, 0.0)), (0, 0, 1)))))
            plume(lick, 1.0, 0.45, colour if k % 3 else pale(colour, 0.35))
            long = (8.0 + 2 * (k % 3)) * there * (1 + 0.25 * np.sin(t * 2.3 + k))
            lick.track = {"pos": where + (side * 3.2, y, 0.0), "scale": np.repeat(long[:, None], 3, axis=1)}
        flash(root, "hit", (0.0, 7.0, 0.0), t, lands, 12.0, 2, 14, tints=(pale(colour), colour))
        wave(root, "ring", (0.0, 0.5, 0.0), t, lands, 24, 15, colour)
        sparks(root, "spark", (0.0, 5.0, 0.0), t, lands, 5, 20, rng, size=(1.0, 2.4), tints=(pale(colour), colour))

        def flames(k, own, v):
            a, r = 2 * math.pi * own[0], 3 + 9 * own[1]
            return np.stack([np.sin(a) * r + 0 * v, 1 + (8 + 20 * own[2]) * v, np.cos(a) * r + 0 * v], axis=1)
        motes(root, "ember", t, 4, rng, flames, (pale(colour), colour), size=(1.0, 2.4), begins=(lands, lands + 6),
              lasts=(14, 22))
        return [root], frames
    return make


# --- All Hands ------------------------------------------------------------------------------------

def hands(first, last):
    """Cold green-white fog wells up at his sides, and the deck rings twice under his sword."""
    root, frames, t, rng = begun(first, last, 941)
    begin = moves.CALL_AT - first
    for side in (1, -1):
        fog(root, f"well{side} ", t, 8, rng, (20.0 * side, 1.0, 8.0), (5.0, 1.0, 6.0), 13.0, (begin, begin + 40),
            (30, 48), (0.17, 0.34, 0.26), rise=15.0, drift=(2.0 * side, 0, 4.0))
        for k in range(5):
            tongue = root.add(Part(f"wisp{side}{k}", turn=angles_of(frame_of(unit((0.15 * side, 1.0, 0.0)),
                (0, 0, 1)))))
            plume(tongue, 1.0, 0.30, GREEN if k % 2 else GHOST)
            u = np.clip((t - begin - 6 - 8 * k) / 30, 0, 1)
            x, z = side * (17 + 2.2 * k), 6 + 3.0 * math.sin(k * 2.0)
            long = (9.0 + 2 * (k % 3)) * np.sin(math.pi * u) ** 0.7
            tongue.track = {"pos": np.stack([x + 1.5 * np.sin(u * 7 + k), 2 + 16 * u, z + 0 * u], axis=1),
                            "scale": np.repeat(long[:, None], 3, axis=1)}
    call = path_of("hands", "head", np.array([0.0, 41.0, 4.0]), first, frames)
    for k in range(3):
        at = begin + 4 + 7 * k
        holder = root.add(Part(f"call{k}", tuple(call[min(at, frames - 1)]), [16384, 0, 0]))
        out = 20 * ease_out((t - at) / 18, 2.0) * (t > at)
        hoop(holder, f"cry{k}", (0, 0, 0), dim(GREEN, 0.7), out, out * (0.7 + 0.3 * closing(at + 7, at + 20, t)),
             sides=24)
    for k, knock in enumerate(moves.KNOCKS):
        at = knock - first
        tip = path_of("hands", "sword", on_sword(LONG), first, frames)[at] * (1, 0, 1) + (0, 0.6, 0)
        wave(root, f"knock{k}", tuple(tip), t, at, 30, 18, GREEN)
        wave(root, f"under{k}", tuple(tip), t, at + 3, 18, 16, PALE)
        flash(root, f"strikes{k}", tip + (0, 1.0, 0), t, at, 9.0, 1, 10, tints=(WHITE, GREEN))
        sparks(root, f"chip{k} ", tip, t, at, 5, 10, rng, size=(0.8, 1.6), tints=(WHITE, GREEN))
    return [root], frames


# --- the light dims -------------------------------------------------------------------------------

def dims(first, last):
    """All the light there is runs into the lantern: motes and thin rays from all round."""
    root, frames, t, rng = begun(first, last, 951)
    lamp = path_of("dims", "lantern", under(LAMP), first, frames)
    begin = moves.DIM_AT - first
    for k in range(18):
        a, up = 2 * math.pi * rng.uniform(0, 1), rng.uniform(-0.35, 1.0)
        way = unit((math.cos(a), up, math.sin(a)))
        born, long = begin - 8 + rng.uniform(0, 34), rng.uniform(13, 20)
        u = np.clip((t - born) / long, 0, 1)
        far = 34.0 * rng.uniform(0.6, 1.2)
        path = lamp + way * (far * (1 - u ** 1.7))[:, None]
        mote = root.add(Part(f"in{k}"))
        bloom(mote, "star" if k % 3 else "glow", 1.0, (WHITE, PALE, GHOST)[k % 3])
        size = rng.uniform(1.4, 2.8) * np.sin(math.pi * u) ** 0.6
        mote.track = {"pos": path, "scale": np.repeat(size[:, None], 3, axis=1)}
    goal = lamp[min(40, frames - 1)]
    for k in range(9):
        a = 2 * math.pi * (k + 0.3) / 9
        way = unit((math.cos(a), 0.9 * math.sin(a * 2 + k) + 0.25, math.sin(a)))
        born = begin - 2 + (k * 11) % 28
        u = np.clip((t - born) / 16, 0, 1)
        ray = line(root, f"ray{k}", 1.0, (GHOST, WHITE), 0.28)
        near, far = 36 * (1 - u ** 1.8), 36 * (1 - u ** 3.5) + 9 * np.sin(math.pi * u)
        on = ((u > 0) & (u < 1)) * np.sin(math.pi * u) ** 0.5
        turns = np.broadcast_to(way, (frames, 3))
        stretched(ray, goal, turns, np.maximum(far, near + 0.1) * (u < 1), on)
        ray.track["pos"] = goal + way * near[:, None]
        ray.track["scale"][:, 0] = np.maximum(far - near, 0.1)
    full = smooth(begin, 46 - first + 14, t) * (1 - smooth(68 - first, 82 - first, t))
    glows(root, "full", lamp, 6.0 * full * (1 + 0.10 * np.sin(t * 2.4)), (WHITE, dim(PALE, 0.6)), star=1.3)
    for k in range(3):
        at = begin + 6 + 12 * k
        holder = root.add(Part(f"close{k}", tuple(goal), [16384, 0, 0]))
        u = np.clip((t - at) / 14, 0, 1)
        out = 14 * (1 - u) * ((u > 0) & (u < 1))
        hoop(holder, f"ring{k}", (0, 0, 0), dim(GHOST, 0.8), out, out * 0.82, sides=24)
    return [root], frames


# --- Last Light -----------------------------------------------------------------------------------

JOINS, BREAKS = 90, 96


def gather(first, last):
    """Six colours spiral into the lantern at his breast, and it bursts open."""
    root, frames, t, rng = begun(first, last, 961)
    lamp = path_of("last", "lantern", under(LAMP), first, frames)
    burst = moves.BURST_AT - first
    for k in range(18):
        colour = SIX[k % 6]
        born, long = rng.uniform(2, burst - 20), rng.uniform(15, 20)
        u = np.clip((t - born) / long, 0, 1)
        a = 2 * math.pi * (k % 6) / 6 + 0.35 * (k // 6) + 4.5 * u
        r = 30 * (1 - u) ** 1.2
        path = lamp + np.stack([np.cos(a) * r, (k % 3 - 0.6) * 0.5 * r, np.sin(a) * r], axis=1)
        mote = root.add(Part(f"in{k}"))
        bloom(mote, "star" if k % 2 else "glow", 1.2, pale(colour, 0.25))
        size = rng.uniform(1.8, 3.0) * np.sin(math.pi * u) ** 0.6
        mote.track = {"pos": path, "scale": np.repeat(size[:, None], 3, axis=1)}
    swell = smooth(8, burst - 2, t) * (1 - smooth(burst, burst + 6, t))
    glows(root, "held", lamp, 5.0 * swell * (1 + 0.2 * np.sin(t * 2.9)), (WHITE, dim(PALE, 0.8)))
    flash(root, "burst", lamp[burst + 1], t, burst - 1, 15.0, 3, 16, tints=(WHITE, PALE))
    for k, colour in enumerate(SIX):
        sparks(root, f"out{k} ", lamp[burst + 1], t, burst + k % 3, 2, 24, rng, size=(1.2, 2.6), lasts=(14, 24),
               tints=(pale(colour), colour))
    wave(root, "ground", (0.0, 0.6, 0.0), t, burst, 40, 22, PALE)
    return [root], frames


def beacon(first, last):
    """Six beams in the six colours turn round once like a lighthouse's, and join to one white light."""
    root, frames, t, rng = begun(first, last, 962)
    lamp = path_of("last", "lantern", under(LAMP), first, frames)
    burst, joins = moves.BURST_AT - first, JOINS - first
    heart = lamp[min(joins - 8, frames - 1)]
    aim = unit(np.array([0.0, 7.0, 76.0]) - heart)
    out = ease_out((t - burst) / 6, 2.0) * (t > burst)
    spin = smooth(burst, joins - 8, t)                     # once round
    closes = smooth(joins - 10, joins, t)
    for k, colour in enumerate(SIX):
        a = 2 * math.pi * (k / 6 + spin)
        round_it = np.stack([np.sin(a), 0.10 + 0.08 * np.sin(2 * a + k), np.cos(a)], axis=1)
        ways = round_it * (1 - closes)[:, None] + aim * closes[:, None]
        ray = line(root, f"beam{k}", 1.0, (colour, pale(colour)), 1.2)
        long = out * (62 + 24 * closes)
        thin = (1 + 0.10 * np.sin(t * 2.7 + k)) * (1 - closing(joins - 1, joins + 6, t)) * (t > burst)
        stretched(ray, heart, ways, np.maximum(long, 0.1), thin)
    white = line(root, "white", 1.0, (PALE, WHITE), 2.4)
    long = 1 + 86 * ease_out((t - joins + 3) / 6, 2.0)
    thin = smooth(joins - 4, joins + 2, t) * (1 - closing(joins + 16, joins + 34, t)) * (1 + 0.12 * np.sin(t * 3.1))
    stretched(white, heart, np.broadcast_to(aim, (frames, 3)), long, thin)
    there = smooth(burst, burst + 4, t) * (1 - closing(joins + 20, joins + 36, t))
    glows(root, "lamp", np.broadcast_to(heart, (frames, 3)), there * (4.5 + 4 * pulse(t, joins - 2, 4, 16))
          * (1 + 0.08 * np.sin(t * 2.2)), (dim(WHITE, 0.8), dim(PALE, 0.6)), star=1.5)
    for k in range(3):
        at = burst + 4 + 11 * k
        holder = root.add(Part(f"halo{k}", tuple(heart)))
        wide = 34 * ease_out((t - at) / 20, 2.0) * (t > at)
        hoop(holder, f"round{k}", (0, 0, 0), dim(SIX[2 * k], 0.8), wide,
             wide * (0.75 + 0.25 * closing(at + 8, at + 22, t)))
    return [root], frames


def breaks(first, last):
    """The white light breaks over the party: a great burst, and six colours that fall from it."""
    root, frames, t, rng = begun(first, last, 963)
    at = BREAKS - first
    middle = np.array([0.0, 10.0, 75.0])
    flash(root, "white", middle, t, at - 2, 30.0, 4, 22, tints=(WHITE, PALE))
    for k, (x, z) in enumerate(UNDER):
        flash(root, f"each{k}", (x, 8.0, z), t, at + 2 * k, 11.0, 2, 16, tints=(WHITE, SIX[k]))
        pillar = root.add(Part(f"pillar{k}", (x, 0.0, z)))
        for turn, tint in ((((1, 0, 0), (0, 0, 1)), SIX[(k + 2) % 6]),):
            ribbon(pillar, [(0, 0, 0), (0, 20, 0), (0, 52, 0)], (3.6, 2.4, 0.2),
                   [tint, dim(tint, 0.8), dim(tint, 0.1)],
                   np.ones(3), turn)
            ribbon(pillar, [(0, 0, 0), (0, 20, 0), (0, 44, 0)], (1.2, 0.8, 0.1), [WHITE, pale(tint), dim(tint, 0.3)],
                   np.ones(3), turn)
        thin = smooth(at + 2 * k, at + 2 * k + 3, t) * (1 - closing(at + 2 * k + 8, at + 2 * k + 22, t))
        pillar.track = {"scale": np.stack([thin, smooth(at + 2 * k, at + 2 * k + 5, t), thin], axis=1)}
    for k, colour in enumerate(SIX):
        wave(root, f"ring{k}", (0.0, 0.6 + 0.2 * k, 75.0), t, at + 3 * k, 56 - 4 * k, 22, colour, sides=26)

    def falls(k, own, u):
        a, r = 2 * math.pi * own[0], 8 + 38 * own[1]
        go = 1 - (1 - u) ** 1.8
        return np.stack([np.sin(a) * r * go, 10 + (30 * own[2] * np.sin(math.pi * u * 0.9)) - 6 * u * u,
                         75 + np.cos(a) * r * 0.5 * go], axis=1)
    for k, colour in enumerate(SIX):
        motes(root, f"fall{k} ", t, 3, rng, falls, (pale(colour), colour), size=(1.2, 2.8), begins=(at, at + 8),
              lasts=(18, 30))
    return [root], frames


# --- his end --------------------------------------------------------------------------------------

def passing(first, last):
    """The sword goes down through the planks, he takes off his hat, and goes out from below like a candle."""
    root, frames, t, rng = begun(first, last, 971)
    sinks = 82 - first
    fog(root, "where", t, 8, rng, (-10.0, 1.0, 10.0), (3.0, 0.5, 3.0), 7.0, (sinks, sinks + 12), (20, 30), rise=4.0)
    wave(root, "ripple", (-9.5, 0.6, 10.5), t, sinks, 13, 24, GHOST)
    lamp = path_of("fall", "lantern", under(LAMP), first, frames)
    looks = 40 - first
    there = smooth(looks, looks + 14, t) * (1 - smooth(136 - first, 164 - first, t))
    glows(root, "warm", lamp, 6.5 * there * (1 + 0.08 * np.sin(t * 0.9)), (dim(WHITE, 0.6), dim(GOLD, 0.6)), star=1.0)
    goes = moves.GOES_AT - first
    # the candle: a flame at the foot of what is left of him, which climbs as he goes
    climbs = smooth(goes - 4, goes + 40, t)
    low = np.stack([0 * t, 2.0 + 24 * climbs, 1.0 + 0 * t], axis=1)
    lit = smooth(goes - 6, goes + 4, t) * (1 - closing(goes + 40, goes + 54, t))
    glows(root, "candle", low, 12.0 * lit * (1 + 0.14 * np.sin(t * 1.7) + 0.08 * np.sin(t * 2.9)),
          (dim(WHITE, 0.8), dim(GOLD, 0.6)), star=1.0)
    for k, colour in enumerate(SIX):
        def rises(j, own, u, k=k):
            a = 2 * math.pi * (own[0] + k / 6) + 2.2 * u
            r = 2 + 8 * own[1] * (1 - 0.5 * u)
            start = 1.0 + 26 * own[3] ** 1.5
            return np.stack([np.sin(a) * r + 1.5 * np.sin(u * 6 + j), start + (18 + 26 * own[2]) * u ** 1.25,
                             1 + np.cos(a) * r], axis=1)
        motes(root, f"away{k} ", t, 4, rng, rises, (pale(colour, 0.35), colour), size=(1.3, 2.6),
              begins=(goes - 2, goes + 26), lasts=(24, 36))
    last_of = np.broadcast_to(np.array([0.0, 30.0, 1.0]), (frames, 3))
    glows(root, "last", last_of, 8.0 * pulse(t, goes + 40, 6, 20), (WHITE, dim(PALE, 0.7)), star=1.8)
    return [root], frames


# Each light: what makes it, and the frames of its scene it is shown for.
SHOWN = {
    "arrival": (arrival, 0, 110), "cut": (cut, 26, 58), "slash": (slash, 0, 24),
    **{f"kindle {name}": (kindle(SIX[k]), 8, 86) for k, name in enumerate(COLOURS)},
    **{f"drop {name}": (drop(SIX[k]), 0, 32) for k, name in enumerate(COLOURS)},
    "hands": (hands, 10, 100), "dims": (dims, 6, 82), "gather": (gather, 2, 70), "beacon": (beacon, 48, 128),
    "breaks": (breaks, 90, 138), "passing": (passing, 36, 172),
}

# Each shot: its first and last frame, then (frame, eye, target); between those it glides (shots.py).
SHOTS = {
    # Lantern Blade: close as the blade takes fire and goes up, then the one it comes down on
    "takes fire": (0, 58, [(0, (10, 15, 48), (0, 17, 0)), (24, (6, 14, 40), (0, 17, 0)),
                           (40, (-2, 14, 42), (-2, 19, 0)),
                           (58, (-16, 10, 50), (-1, 23, 0))]),
    "comes down": (58, 100, [(58, (38, 16, 58), (0, 20, 0)), (68, (36, 14, 54), (0, 18, 0)),
                             (100, (32, 18, 54), (0, 15, 0))]),
    # All Hands: before him and low
    "calls": (0, 104, [(0, (-18, 9, 56), (0, 16, 0)), (40, (-10, 8, 52), (0, 17, 0)),
                       (104, (10, 12, 62), (0, 15, 0))]),
    # The Light Dims: slowly into the lantern and his face
    "draws in": (0, 84, [(0, (14, 20, 52), (0, 18, 0)), (40, (7, 20, 38), (1, 20, 0)),
                         (84, (5, 21, 34), (1, 20, 0))]),
    # Last Light: near on the lantern and his face, then from behind him over the party
    "the lantern": (0, 62, [(0, (13, 15, 40), (1, 18, 0)), (38, (6, 17, 33), (1, 18, 0)),
                            (50, (8, 16, 38), (2, 22, 0)),
                            (62, (12, 14, 54), (1, 23, 0))]),
    "over them": (62, 140, [(62, (-34, 44, -52), (0, 16, 34)), (90, (-28, 46, -50), (0, 12, 50)),
                            (140, (-44, 40, -32), (0, 8, 66))]),
    # his end
    "goes out": (0, 172, [(0, (-18, 14, 56), (0, 15, 0)), (40, (10, 18, 42), (1, 18, 0)),
                          (76, (8, 18, 44), (0, 17, 0)),
                          (108, (0, 18, 46), (0, 19, 0)), (172, (0, 14, 62), (0, 24, 0))]),
}
MIDDLE, NEAREST = (0.0, 15.0, 0.0), 24.0       # of him, and how near an eye may come to him
