"""Utsusemi's light: the beams of her six moons, the splinters of one, the glint of the glass, moonlight.

As the twins' (twin_lights.py): each is one model with a motion of its own, a row a frame from the frame its
command starts at, in her own space or, for what falls on another, in that one's. What leaves the mirror follows it
through the motion it is shown with (utsusemi_moves.where).
"""

import math

import numpy as np

import utsusemi_moves as moves
from bones import Rig
from lights import begun, flash, ribbon, sparks, wave
from pearl_file import Part, angles_of
from pearl_flight import smooth, unit
from pearl_pieces import LIGHT, band, byte, card, closing, dim, ease_out, hoop, pulse
from twin_lights import bloom, frame_of
from utsusemi_body import MIRROR, MOONS, joints

WHITE, SILVER, VIOLET = (1.0, 1.0, 1.0), (0.78, 0.88, 1.0), (0.52, 0.42, 1.0)
GLOW = {"yellow": (1.0, 0.80, 0.24), "green": (0.26, 1.0, 0.42), "blue": (0.24, 0.52, 1.0), "red": (1.0, 0.28, 0.20),
        "silver": SILVER, "purple": (0.72, 0.32, 1.0)}
MEETS = np.array([0.0, 8.0, 84.0])      # where a beam meets the one she means, whom she faces
UNDER = [(-38.0, 78.0), (-13.0, 72.0), (12.0, 76.0), (37.0, 71.0)]      # along the party's line
FACE = np.array([[0, 1, 0], [-1, 0, 0], [0, 0, 1.0]])       # a ring that lies flat, set across +x


def mirror_path(motion, first, frames, points=((0.0, 0.0, 1.0),)):
    """Where points of the mirror are, from its middle, a row a frame: (frames, points, 3). The battle draws a
    fighter a frame ahead of its lights, which shows where the mirror turns fast."""
    path = moves.where(Rig(joints()), motion, "mirror", MIRROR + np.array(points))
    return path[np.minimum(np.arange(first + 1, first + 1 + frames), len(path) - 1)]


def on_glass(root, name, motion, first, frames, big, core, colour, out=1.6):
    """A star flat before the glass, through a motion: the mirror hides it from whoever looks from behind."""
    path = mirror_path(motion, first, frames, ((0.0, 0.0, out), (0.0, 0.0, out + 5.0)))
    star, turns, near = root.add(Part(name)), np.empty((frames, 3)), None
    card(star, LIGHT, "glow", 1.0, byte(*dim(colour, 1.1)))
    card(star, LIGHT, "star", 1.5, byte(*core), middle=(0, 0, 0.02))
    for f, (at, before) in enumerate(path):
        near = angles_of(frame_of(before - at)[:, (1, 2, 0)], near)
        turns[f] = near
    star.track = {"pos": path[:, 0], "ang": turns, "scale": np.repeat(big[:, None], 3, axis=1)}


def across(way):
    """The angles of a part whose flat rings stand across a way."""
    return angles_of(frame_of(way) @ FACE)


def beam(root, name, start, goal, t, begin, lasts, wide, colour, core=WHITE):
    """A ray from a place that may move to one that does not: it shoots out, stands, and thins to nothing."""
    line = goal - start
    long = np.linalg.norm(line, axis=1)
    turns, near = np.empty((len(t), 3)), None
    for f in range(len(t)):
        near = angles_of(frame_of(line[f]), near)
        turns[f] = near
    out = ease_out((t - begin) / 5, 2.0) * (t > begin)
    thin = (1 - closing(begin + lasts * 0.5, begin + lasts, t)) * (1 + 0.10 * np.sin(t * 2.6)) * (t < begin + lasts)
    size = np.array([long.mean(), 1.0, 1.0])
    for k, (half, c, many) in enumerate(((wide * 2.6, dim(colour, 0.34), 5), (wide * 1.3, dim(colour, 0.8), 5),
                                         (wide * 0.5, core, 5))):
        part = root.add(Part(f"{name} {k}"))
        points = np.zeros((many, 3))
        points[:, 0] = np.linspace(0, 1, many)
        opens = np.linspace(0.75, 1.35, many)           # wider where it lands
        ribbon(part, points, half * opens, [c] * many, size)
        part.track = {"pos": start, "ang": turns, "scale": np.stack([long * out, thin, thin], axis=1)}


def motes(root, name, t, count, rng, place, colours, size=(1.0, 2.4), lasts=(18, 34), begins=(0, 30)):
    """Points of light, each on a way of its own: place(k, its own numbers, how far it has gone 0 to 1)."""
    for k in range(count):
        mote = root.add(Part(f"{name}{k}"))
        bloom(mote, "star" if k % 3 else "glow", 1.0, colours[k % len(colours)])
        begin, own = rng.uniform(*begins), rng.uniform(0, 1, 5)
        u = np.clip((t - begin) / rng.uniform(*lasts), 0, 1)
        big = rng.uniform(*size) * np.sin(math.pi * u) ** 0.7
        mote.track = {"pos": place(k, own, u), "scale": np.repeat(big[:, None], 3, axis=1)}


# --- how she comes --------------------------------------------------------------------------------

def arrival(first, last):
    """The mirror comes down like a moon; its glass opens in rings, and she steps out of the light."""
    root, frames, t, rng = begun(first, last, 101)
    glass = mirror_path("come", first, frames, ((0.0, 0.0, 1.4),))[:, 0]
    big = 17.0 * (0.55 + 0.45 * smooth(0, 38 - first, t)) * smooth(0, 6, t) * (1 - smooth(56 - first, 74 - first, t))
    opens = 22.0 * pulse(t, 40 - first, 6, 18)
    for side, out in (("", 1.6), (" behind", -1.6)):        # on both sides: the battle's first look goes all round
        on_glass(root, "moon" + side, "come", first, frames, big, dim(SILVER, 0.5), dim(SILVER, 0.8), out)
        on_glass(root, "opens" + side, "come", first, frames, opens, WHITE, SILVER, out * 1.5)
    for k in range(4):                  # rings on the glass, as on water
        ring = root.add(Part(f"glass{k}", (0, 0, 0), across((0, 0, 1.0))))
        ring.track = {"pos": glass + (0, 0, 0.3 + 0.1 * k)}
        u = np.clip((t - (32 - first) - 7 * k) / 20, 0, 1)
        wide = (1.0 + 11.0 * ease_out(u, 1.6)) * (u > 0) * (u < 1)
        hoop(ring, f"ring{k}", (0.0, 0.0, 0.0), SILVER if k % 2 else VIOLET, wide,
             wide * (0.72 + 0.28 * closing(0.4, 1, u)),
             sides=26)
    wave(root, "ground", (0.0, 0.5, 0.0), t, 58 - first, 34, 24, SILVER)

    def out(k, own, u):
        a = 2 * math.pi * own[0]
        far = 6 + 26 * own[1]
        return np.stack([math.sin(a) * far * ease_out(u, 2), 33 + 12 * math.cos(a) * u - 26 * u * u * own[2],
                         -7 + (8 + 30 * own[3]) * ease_out(u, 2)], axis=1)
    motes(root, "mote", t, 20, rng, out, (WHITE, SILVER, VIOLET), begins=(38 - first, 52 - first))
    return [root], frames


# --- the beams ------------------------------------------------------------------------------------

def ray_of(name):
    def ray(first, last):
        """The moon in the glass gathers its light, and sends it along her hand."""
        root, frames, t, rng = begun(first, last, 110 + MOONS.index(name))
        colour = GLOW[name]
        glass = mirror_path("ray", first, frames, ((0.0, 0.0, 1.6), (0.0, 0.0, 9.0)))
        leaves = moves.RAY_LEAVES - first
        big = (4 + 11 * smooth(0, leaves, t)) * smooth(0, 4, t) * (1 - smooth(leaves + 12, leaves + 22, t))
        on_glass(root, "heart", "ray", first, frames, big, WHITE, colour)
        way = glass[leaves, 1] - glass[leaves, 0]
        for k in range(3):              # what it draws in
            ring = root.add(Part(f"draws{k}", (0, 0, 0), across(way)))
            ring.track = {"pos": glass[:, 0] + unit(way) * (1.0 + 3.0 * k)}
            u = np.clip((t - 5 * k) / 11, 0, 1)
            wide = (18 - 15 * ease_out(u, 1.4)) * (u > 0) * (u < 1)
            hoop(ring, f"ring{k}", (0, 0, 0), colour, wide, wide * 0.84, sides=22)
        beam(root, "beam", glass[:, 0], MEETS, t, leaves, 20, 2.3, colour)
        line = MEETS - glass[leaves, 0]
        for k in range(3):              # and rings that run down the beam
            ring = root.add(Part(f"runs{k}", (0, 0, 0), across(line)))
            u = np.clip((t - leaves - 1 - 4 * k) / 11, 0, 1)
            ring.track = {"pos": glass[leaves, 0] + line * u[:, None]}
            wide = (3.0 + 5.0 * u) * (u > 0) * (u < 1)
            hoop(ring, f"rung{k}", (0, 0, 0), dim(colour, 0.9), wide, wide * 0.72, sides=18)
        sparks(root, "spark", glass[leaves, 1], t, leaves, 6, 14, rng, tints=(WHITE, colour))
        return [root], frames
    return ray


def struck_by(name):
    def struck(first, last):
        """Where the beam lands, in the space of the one it lands on."""
        root, frames, t, rng = begun(first, last, 120 + MOONS.index(name))
        colour = GLOW[name]
        flash(root, "flash", np.array([0.0, 8.0, 0.0]), t, 0, 20.0, 2, 16, tints=(WHITE, colour))
        for k in range(3):              # the moon's own rings close round it
            u = np.clip((t - 2 - 4 * k) / 15, 0, 1)
            wide = (20 - 12 * ease_out(u, 1.5)) * (u > 0) * (u < 1)
            hoop(root, f"ring{k}", (0.0, 2.0 + 6.0 * k, 0.0), colour if k % 2 == 0 else WHITE, wide,
                 wide * (0.78 + 0.22 * closing(0.5, 1, u)), sides=22)
        wave(root, "ground", (0.0, 0.5, 0.0), t, 1, 26, 18, colour)
        sparks(root, "spark", (0.0, 8.0, 0.0), t, 1, 12, 18, rng, tints=(WHITE, colour))
        return [root], frames
    return struck


# --- the falling moon -----------------------------------------------------------------------------

def shatter(first, last):
    """The moon breaks in the glass, and its splinters fall on the whole party."""
    root, frames, t, rng = begun(first, last, 131)
    glass = mirror_path("shards", first, frames, ((0.0, 0.0, 0.0),))[:, 0]
    leave = moves.SHARDS_LEAVE - first
    big = 14.0 * smooth(0, leave, t) * (1 - smooth(leave, leave + 10, t))
    on_glass(root, "moon", "shards", first, frames, big, WHITE, SILVER)
    on_glass(root, "breaks", "shards", first, frames, 27.0 * pulse(t, leave - 1, 2, 12), WHITE, VIOLET, out=2.4)
    for k in range(28):                 # each splinter: a blade of light that goes up and falls point first
        x, z = UNDER[k % 4]
        goal = np.array([x + rng.uniform(-9, 9), 0.5, z + rng.uniform(-8, 8)])
        fly, begin = rng.uniform(13, 18), leave + rng.uniform(0, 9)
        u = np.clip((t - begin) / fly, 0, 1)
        start = glass[leave] + (rng.uniform(-7, 7), rng.uniform(-6, 6), 1.0)
        high = rng.uniform(16, 30)
        at = start + (goal - start) * u[:, None]
        at[:, 1] += high * 4 * u * (1 - u) * (1 - 0.35 * u)
        way = np.gradient(at, axis=0)
        way[np.linalg.norm(way, axis=1) < 1e-3] = goal - start
        blade = root.add(Part(f"blade{k}"))
        long = rng.uniform(4.0, 7.0)
        for turn in ((0, 1, 2), (0, 2, 1)):
            flat = Part("card")
            card(flat, LIGHT, "tongue", (long, 1.5), byte(*dim((SILVER, VIOLET, WHITE)[k % 3], 0.9)))
            ids = [blade.corner(tuple(p[i] for i in turn), (0, 1, 0), c) for p, _, c in flat.corners]
            for paint, face in flat.faces:
                blade.face(paint, *((blade, ids[i], uv) for _, i, uv in face))
        turns, near = np.empty((frames, 3)), None
        for f in range(frames):
            near = angles_of(frame_of(-way[f]), near)
            turns[f] = near
        shown = ((u > 0) & (u < 1)).astype(float)
        blade.track = {"pos": at, "ang": turns, "scale": np.repeat(shown[:, None], 3, axis=1)}
        if k < 12:
            flash(root, f"lands{k} ", goal + (0, 1.0, 0), t, int(begin + fly) - 1, rng.uniform(6, 9), 1, 9,
                  tints=(WHITE, (SILVER, VIOLET)[k % 2]))
    for k, (x, z) in enumerate(UNDER):
        wave(root, f"ripple{k}", (x, 0.5 + 0.05 * k, z), t, leave + 16 + 2 * k, 22, 18, SILVER if k % 2 else VIOLET,
             sides=22)
    return [root], frames


# --- the glint ------------------------------------------------------------------------------------

def gleam(first, last):
    """The glass beside her takes the light, and throws it."""
    root, frames, t, rng = begun(first, last, 141)
    glass = mirror_path("glint", first, frames, ((0.0, 0.0, 1.6),))[:, 0]
    begin = moves.GLINTS - first
    at = glass[begin]
    on_glass(root, "flash", "glint", first, frames, 20.0 * pulse(t, begin, 2, 14), WHITE, SILVER)
    for k in range(4):                  # a star with long thin arms
        a = math.pi * k / 4 + 0.3
        arm = root.add(Part(f"arm{k}", at, angles_of(frame_of((math.cos(a), math.sin(a), 0.05), (0, 0, 1.0)))))
        long = (30.0 if k % 2 == 0 else 17.0)
        points = np.zeros((5, 3))
        points[:, 0] = np.linspace(-1, 1, 5)
        ribbon(arm, points, [0.05, 0.6, 1.3, 0.6, 0.05], [dim(SILVER, e) for e in (0.1, 0.6, 1.0, 0.6, 0.1)],
               (long, 1.0, 1.0))
        out = ease_out((t - begin) / 4, 2) * (t > begin) * (1 - closing(begin + 6, begin + 17, t))
        arm.track = {"scale": np.stack([long * out, out, out], axis=1)}
    beam(root, "ray", glass, MEETS + (0.0, 5.0, 0.0), t, begin, 11, 0.9, SILVER)
    sparks(root, "spark", at, t, begin, 8, 15, rng, tints=(WHITE, VIOLET))
    return [root], frames


def dazzle(first, last):
    """The glint in the eyes of the one she means, and a ring that closes on the throat."""
    root, frames, t, rng = begun(first, last, 142)
    flash(root, "flash", np.array([0.0, 14.0, 0.0]), t, 0, 19.0, 1, 15, tints=(WHITE, SILVER))
    for k in range(3):
        u = np.clip((t - 3 - 3 * k) / 16, 0, 1)
        wide = (17 - 13.5 * ease_out(u, 1.7)) * (u > 0) * (u < 1)
        hoop(root, f"ring{k}", (0.0, 13.0 + 0.5 * k, 0.0), VIOLET if k % 2 == 0 else SILVER, wide, wide * 0.80,
             sides=22)
    sparks(root, "spark", (0.0, 13.0, 0.0), t, 1, 10, 12, rng, tints=(WHITE, VIOLET))
    return [root], frames


# --- moonlight ------------------------------------------------------------------------------------

def moonfall(first, last):
    """The mirror hangs over her like the moon, and its light runs down her like water."""
    root, frames, t, rng = begun(first, last, 151)
    glass = mirror_path("moonlight", first, frames, ((0.0, 0.0, 1.0),))[:, 0]
    falls = moves.MOON_FALLS - first
    over = smooth(falls - 4, falls + 8, t) * (1 - smooth(78 - first, 94 - first, t))
    on_glass(root, "moon", "moonlight", first, frames, 14.0 * over * (1 + 0.06 * np.sin(t * 0.7)), WHITE, SILVER)
    at = glass[falls + 6]
    for k, (wide, colour) in enumerate(((10.5, dim(SILVER, 0.30)), (6.5, dim(WHITE, 0.24)))):      # a shaft of it
        shaft = root.add(Part(f"shaft{k}", (at[0], 0.0, at[2])))
        band(shaft, LIGHT, "streak", wide, wide * 1.12, 20, 5, (byte(*colour), byte(*dim(colour, 0.05))),
             y=(at[1], 0.4))
        shaft.track = {"scale": np.stack([over, np.ones(frames), over], axis=1),
                       "ang": np.stack([0 * t, t * 65536 / 360 * (2 if k else -1.4), 0 * t], axis=1)}
    for k in range(4):                  # rings that go down it, and out over the ground
        begin = falls + 4 + 9 * k
        u = np.clip((t - begin) / 18, 0, 1)
        ring = root.add(Part(f"goes{k}"))
        ring.track = {"pos": np.stack([0 * u + at[0], at[1] + (0.6 - at[1]) * u, 0 * u + at[2]], axis=1)}
        wide = 10.5 * (u > 0) * (u < 1)
        hoop(ring, f"ring{k}", (0, 0, 0), SILVER if k % 2 else VIOLET, wide, wide * 0.84, sides=24)
        wave(root, f"out{k}", (at[0], 0.5, at[2]), t, begin + 17, 26, 15, dim(SILVER, 0.8), sides=24)

    def rises(k, own, u):
        a, r = 2 * math.pi * own[0] + 2.2 * u, 4 + 9 * own[1]
        return np.stack([np.sin(a) * r, 2 + (16 + 22 * own[2]) * u, np.cos(a) * r], axis=1)
    motes(root, "mote", t, 24, rng, rises, (WHITE, SILVER, VIOLET), begins=(falls + 4, falls + 34))
    return [root], frames


# --- her end --------------------------------------------------------------------------------------

def passing(first, last):
    """She is drawn back into the glass; the mirror falls, and its light leaves it."""
    root, frames, t, rng = begun(first, last, 161)
    glass = mirror_path("fall", first, frames, ((0.0, 0.0, 1.2),))[:, 0]
    drawn, lands, lies = 56 - first, 70 - first, 90 - first

    def home(k, own, u):                # from where she stood, into the mirror
        a, r = 2 * math.pi * own[0], 5 + 9 * own[1]
        start = np.array([math.sin(a) * r, 4 + 30 * own[2], math.cos(a) * r])
        v = u[:, None] ** 1.6
        return start * (1 - v) + glass * v + np.stack([3 * np.sin(u * 6 + a), 3 * np.sin(math.pi * u), 0 * u], axis=1)
    motes(root, "home", t, 26, rng, home, (WHITE, SILVER, VIOLET), begins=(0, 10), lasts=(10, 18))
    flash(root, "shuts", glass, t, drawn - 2, 22.0, 3, 14, tints=(WHITE, SILVER))
    foot = glass[lands] * (1, 0, 1)
    wave(root, "falls", (foot[0], 0.5, foot[2]), t, lands, 24, 16, SILVER)
    down = glass[lies]
    wave(root, "lies", (down[0], 0.6, down[2]), t, lies, 40, 26, SILVER)
    flash(root, "breaks", down + (0, 2.0, 0), t, lies, 20.0, 1, 18, tints=(WHITE, VIOLET))

    def away(k, own, u):
        a, r = 2 * math.pi * own[0], 10 * math.sqrt(own[1])
        return np.stack([down[0] + math.sin(a) * r + 2.5 * np.sin(u * 5 + a), down[1] + 1 + (26 + 44 * own[2])
                         * u ** 1.2,
                         down[2] + math.cos(a) * r + 2.5 * np.cos(u * 4 + a)], axis=1)
    motes(root, "away", t, 34, rng, away, (WHITE, SILVER, VIOLET), size=(1.4, 3.2), begins=(lies, lies + 22),
          lasts=(26, 38))
    glow = root.add(Part("glow", tuple(down + (0, 1.5, 0))))
    bloom(glow, "glow", 17.0, dim(SILVER, 0.6))
    glow.track = {"scale": np.repeat(pulse(t, lies, 8, 40)[:, None], 3, axis=1)}
    return [root], frames


# Each light: what makes it, and the frames of its scene it is shown for.
SHOWN = {
    "arrival": (arrival, 20, 84),
    **{f"ray {n}": (ray_of(n), 26, 62) for n in MOONS},
    **{f"struck {n}": (struck_by(n), 0, 26) for n in MOONS},
    "shatter": (shatter, 30, 92), "gleam": (gleam, 24, 48), "dazzle": (dazzle, 0, 26),
    "moonfall": (moonfall, 28, 100), "passing": (passing, 36, 154),
}

# Each shot: its first and last frame, then (frame, eye, target); between those it glides (shots.py).
SHOTS = {
    # Moonbeam: the mirror rises over her, then the beam goes to the one she means, from behind her
    "rises": (0, 38, [(0, (-30, 20, 66), (0, 30, 0)), (38, (-26, 14, 70), (0, 38, 0))]),
    "beams": (38, 84, [(38, (-46, 54, -46), (4, 22, 40)), (84, (-42, 50, -52), (4, 18, 44))]),
    # Shattered Moon: her dance, then what falls on the party
    "dances": (0, 46, [(0, (32, 16, 64), (0, 28, 0)), (46, (-6, 14, 74), (0, 35, 0))]),
    "falls": (46, 98, [(46, (44, 58, -44), (-2, 20, 44)), (98, (40, 54, -50), (-2, 12, 48))]),
    # Glint: over her sleeve, then the one it meets, in that one's space
    "looks": (0, 30, [(0, (-10, 30, 58), (4, 29, 0)), (30, (-14, 29, 54), (7, 29, 0))]),
    "meets": (30, 68, [(30, (-26, 16, 44), (0, 12, 0)), (68, (-22, 14, 42), (0, 11, 0))]),
    # Moonlight
    "bathes": (0, 102, [(0, (28, 14, 66), (0, 28, 0)), (40, (20, 10, 72), (0, 33, 2)),
                        (102, (6, 14, 74), (0, 31, 2))]),
    # her end
    "ends": (0, 170, [(0, (-28, 20, 66), (0, 28, 0)), (50, (-24, 18, 66), (0, 30, -4)),
                      (76, (-22, 24, 62), (0, 14, -6)),
                      (96, (-20, 36, 56), (0, 6, -10)), (170, (-12, 40, 56), (0, 12, -10))]),
}
MIDDLE, NEAREST = (0.0, 24.0, 0.0), 40.0       # of her, and how near an eye may come to it
