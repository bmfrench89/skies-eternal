"""Mother Hush's light: her three stars, the ring of silver that shuts round a head, the moonlight that mends her, the
star chart over the party, and the fog she comes out of.

As Cinder Moll's (moll_lights.py): each is one model with a motion of its own, a row a frame from the frame its
command starts at, in her own space or, for what falls on another, in that one's. What leaves her staff or her lips
follows them through the motion it is shown with (hush_moves.where).
"""

import math

import numpy as np

import hush_moves as moves
from hush_body import ASTRO, LANTERN, LIPPED, TIP, held, joints
from people import unit     # noqa: I001  (it finds the folder of the next)
from bones import Rig, turned
from lights import beam, begun, flash, motes, plume, sparks, wave
from pearl_file import Part, angles_of
from pearl_flight import smooth
from pearl_pieces import LIGHT, byte, closing, dim, ease_out, hoop, pulse
from pearl_textures import light_at
from twin_lights import bloom, frame_of

WHITE, SILVER, MOON = (1.0, 1.0, 1.0), (0.80, 0.87, 1.0), (0.50, 0.64, 1.0)
BLUE, NIGHT = (0.26, 0.36, 0.86), (0.14, 0.16, 0.44)
MIST = (0.075, 0.09, 0.13)     # many lie over one another, and light only adds
MEETS, FLIES = moves.MEETS, moves.LANDS_AT
OVER = np.array([0.0, 30.0, 76.0])         # the middle of the star chart, over the party
PARTY = (-36.0, -12.0, 12.0, 36.0)          # the party's line, at z = 80


def path_of(motion, joint, at, first, frames):
    """Where a point of her is, a row a frame. The battle draws a fighter a frame ahead of its lights."""
    path = moves.where(Rig(joints()), motion, joint, at)[:, 0]
    return path[np.minimum(np.arange(first + 1, first + 1 + frames), len(path) - 1)]


def star(root, name, path, t, begin, end, big, rays=4, colour=SILVER, spin=0.0, pop=0.0):
    """A thin four-pointed star of light, facing the party, that stays from `begin` to `end`."""
    there = smooth(begin, begin + 3, t) * (1 - smooth(end - 4, end, t))
    size = big * there * (1 + 0.12 * np.sin(t * 1.9 + big) + pop * pulse(t, begin, 1, 10))
    heart = root.add(Part(f"{name} heart", turn=angles_of(np.eye(3))))
    bloom(heart, "star", 1.0, WHITE)
    bloom(heart, "glow", 0.55, colour)
    heart.track = {"pos": path, "scale": np.repeat(size[:, None], 3, axis=1)}
    for k in range(rays):
        a = math.pi * 2 * k / rays + spin
        ray = root.add(Part(f"{name} ray{k}", turn=angles_of(frame_of((math.cos(a), math.sin(a), 0.0),
                                                                        (0.0, 0.0, 1.0)))))
        plume(ray, 1.0, 0.07, colour)
        long = size * (2.8 if k % 2 == 0 else 2.0)
        way = np.array((math.cos(a), math.sin(a), 0.0))
        ray.track = {"pos": path + way * (0.5 * long)[:, None],
                     "scale": np.stack([long, long, long], axis=1)}


def fog(root, name, t, count, rng, low, high, begin, fade, size=(7.0, 13.0), colour=MIST, drift=(0.0, 0.0, 6.0)):
    """A bank of soft light in a box that rolls slowly on and thins out."""
    low, high = np.array(low, float), np.array(high, float)
    for k in range(count):
        puff = root.add(Part(f"{name}{k}"))
        bloom(puff, "glow", 1.0, dim(colour, 0.7 + 0.3 * (k % 3) / 2))
        at = low + (high - low) * rng.uniform(0, 1, 3)
        u = np.clip((t - begin) / 70, 0, 1)
        where = at + np.array(drift) * u[:, None]
        where[:, 0] += 2.5 * np.sin(t * 0.06 + k)
        up, down = rng.uniform(0, 6), rng.uniform(-6, 6)
        there = smooth(begin + up, begin + 12, t) * (1 - smooth(fade + down, fade + 24, t))
        big = rng.uniform(*size) * there
        puff.track = {"pos": where, "scale": np.stack([big, big * 0.6, big], axis=1)}


def ring_flat(root, name, at, t, wide, thick, colour, sides=32):
    """A ring that lies flat, as wide as the row says."""
    hoop(root, name, at, colour, wide, wide * thick, sides=sides, around=3)


# --- how she comes --------------------------------------------------------------------------------

def arrival(first, last):
    """A bank of fog, in it only her lantern, and she drifts forward out of it."""
    root, frames, t, rng = begun(first, last, 901)
    appears = moves.APPEARS_AT - first
    lantern = path_of("come", "lantern", LANTERN + (0.0, -1.7, 0.0), first, frames)
    lantern = lantern.copy()
    lantern[:appears + 1] = lantern[appears + 1] + np.array((0.0, 0.0, -1.0))
    fog(root, "bank", t, 30, rng, (-17, 2, -26), (17, 17, -4), 0, 56 - first, (8.0, 14.0), drift=(0, 0, 9.0))
    fog(root, "low", t, 12, rng, (-14, 0.5, -22), (14, 3, 6), 0, 76 - first, (6.0, 9.0))
    glow = root.add(Part("lantern"))
    bloom(glow, "glow", 1.0, MOON)
    bloom(glow, "star", 1.5, WHITE)
    big = 3.6 * smooth(2, 10, t) * (1 - smooth(appears + 10, appears + 26, t)) * (1 + 0.1 * np.sin(t * 0.7))
    glow.track = {"pos": lantern, "scale": np.repeat(big[:, None], 3, axis=1)}
    wave(root, "ground", (0.0, 0.5, -12.0), t, appears, 20, 30, dim(MOON, 0.3))
    lips = path_of("come", "head", LIPPED, first, frames)
    star(root, "shh", lips + (0.0, 0.4, 1.6), t, 100 - first, 112 - first, 1.1)
    return [root], frames


# --- three stars ----------------------------------------------------------------------------------

def stars(first, last):
    """Three small stars leave the astrolabe, one after the other, and drop on the one she means."""
    root, frames, t, rng = begun(first, last, 911)
    astro = path_of("stars", "astro", ASTRO, first, frames)
    for k, at in enumerate(moves.STARS_AT):
        begin = at - first - 1
        start = astro[begin]
        goal = MEETS + ((k - 1) * 2.0, (1 - abs(k - 1)) * 1.5 - 1.0, 0.0)
        u = np.clip((t - begin) / FLIES, 0, 1)
        path = start + (goal - start) * (u ** 1.4)[:, None]
        path[:, 1] += 9.0 * 4 * u * (1 - u)
        flash(root, f"leaves{k}", start, t, begin, 4.0, 1, 8, tints=(WHITE, MOON))
        star(root, f"star{k}", path, t, begin, begin + FLIES + 2, 2.4, spin=0.3 * k)
        for n in range(4):
            back = path[np.clip(np.arange(frames) - 1 - n, 0, frames - 1)]
            dot = root.add(Part(f"trail{k}{n}"))
            bloom(dot, "star", 1.0, (SILVER, MOON)[n % 2])
            on = ((t > begin + 1 + n) & (t < begin + FLIES)).astype(float) * (1.2 - 0.22 * n)
            dot.track = {"pos": back, "scale": np.repeat(on[:, None], 3, axis=1)}
    return [root], frames


def pricks(first, last):
    """Thin silver flashes where they land, in the space of the one they land on."""
    root, frames, t, rng = begun(first, last, 912)
    for k, (x, y) in enumerate(((-2.2, 10.0), (2.4, 12.0), (0.0, 8.0))):
        begin = 9 * k
        at = np.array((x, y, 2.5))
        star(root, f"star{k}", np.broadcast_to(at, (frames, 3)), t, begin - 1, begin + 12, 2.2, spin=0.4 * k)
        flash(root, f"mark{k}", at, t, begin, 3.6, 1, 8, tints=(WHITE, MOON))
        sparks(root, f"spark{k} ", at, t, begin, 5, 8, rng, size=(0.6, 1.2), tints=(WHITE, SILVER))
        hoop_wide = 7.0 * ease_out((t - begin) / 11, 2.0) * (t > begin)
        ring_flat(root, f"ring{k}", (x, y - 1.0, 0.0), t, hoop_wide, 0.9, dim(MOON, 0.8), 20)
    return [root], frames


# --- not a word -----------------------------------------------------------------------------------

def hushing(first, last):
    """A point of light at her fingertip, a ring of stillness that goes out, and nothing."""
    root, frames, t, rng = begun(first, last, 921)
    tip = path_of("word", "hushL", held(TIP, 1), first, frames) + np.array((0.1, 0.2, 0.5))
    star(root, "tip", tip, t, 30 - first, 66 - first, 0.42, spin=0.0)
    wide = 30.0 * ease_out((t - (38 - first)) / 24, 1.6) * (t > 38 - first)
    thin = 0.9 + 0.1 * smooth(38 - first, 62 - first, t)
    hoop(root, "still", (0.0, 0.6, 0.0), dim(MOON, 0.6), wide, wide * thin, sides=40, around=3)
    motes(root, "mote", t, 14, rng,
          lambda k, own, u: np.stack([14 * (own[0] - 0.5) + 0 * u, 8 + 14 * own[1] + 0.4 * u,
                                      10 * (own[2] - 0.3) + 0 * u], axis=1),
          (SILVER, MOON), size=(0.35, 0.8), begins=(30 - first, 40 - first), lasts=(26, 34))
    return [root], frames


def hushed(first, last):
    """In the space of the one she means: a ring of silver about their head draws tight, and snaps shut."""
    root, frames, t, rng = begun(first, last, 922)
    shuts = moves.SNAPS_AT - moves.CLOSES_AT
    head = np.array((0.0, 12.2, 0.0))
    u = np.clip(t / shuts, 0, 1)
    tight = 3.0 + 7.5 * (1 - u ** 1.7)
    there = smooth(0, 5, t) * (1 - smooth(shuts + 1, shuts + 3, t))
    wide = tight * there
    ring_flat(root, "band", head, t, wide, 0.84, SILVER, 36)
    ring_flat(root, "soft", head + (0.0, -0.1, 0.0), t, wide * 1.22, 0.78, dim(BLUE, 0.8), 36)
    for k in range(8):                  # beads of light that go round with it
        a = 2 * math.pi * k / 8 + 2.6 * u ** 2
        bead = root.add(Part(f"bead{k}"))
        bloom(bead, "star", 1.0, WHITE)
        bloom(bead, "glow", 0.5, MOON)
        where = head + np.stack([np.sin(a) * tight, 0 * a, np.cos(a) * tight], axis=1)
        bead.track = {"pos": where, "scale": np.repeat((0.75 * there)[:, None], 3, axis=1)}
    flash(root, "shut", head + (0.0, 0.0, 3.0), t, shuts, 4.2, 1, 10, tints=(WHITE, SILVER))
    star(root, "seal", np.broadcast_to(head + (0.0, 0.0, 3.4), (frames, 3)), t, shuts, shuts + 16, 1.9)
    wave(root, "burst", (head[0], head[1], head[2]), t, shuts + 1, 10, 14, dim(MOON, 0.7))
    sparks(root, "spark", head, t, shuts, 14, 10, rng, size=(0.7, 1.4), tints=(WHITE, SILVER))
    return [root], frames


# --- quiet mending --------------------------------------------------------------------------------

def mending(first, last):
    """Moonlight gathers at the astrolabe and flows down her veil with slow motes."""
    root, frames, t, rng = begun(first, last, 931)
    astro = path_of("mending", "astro", ASTRO, first, frames)
    star(root, "moon", astro, t, 12 - first, 70 - first, 1.5, spin=0.0)
    glow = root.add(Part("halo"))
    bloom(glow, "glow", 1.0, dim(MOON, 0.45))
    glow.track = {"pos": astro, "scale": np.repeat((8.0 * smooth(12 - first, 28 - first, t)
                                                    * (1 - smooth(58 - first, 72 - first, t)))[:, None], 3, axis=1)}
    head = path_of("mending", "head", np.array((0.0, 41.0, -0.5)), first, frames)[20 - first]
    for k in range(34):                 # down over the veil and the dress
        a, r = rng.uniform(0, 2 * math.pi), rng.uniform(0.6, 1.0)
        begin = rng.uniform(14, 46) - first
        u = np.clip((t - begin) / rng.uniform(22, 30), 0, 1)
        out = 1.8 + 3.4 * np.sin(u * math.pi * 0.5) * r
        where = np.stack([head[0] + np.sin(a + u) * out, head[1] - (head[1] - 1.5) * u,
                          head[2] + np.cos(a + u) * out], axis=1)
        mote = root.add(Part(f"flow{k}"))
        bloom(mote, "star" if k % 3 else "glow", 1.0, (WHITE, SILVER, MOON)[k % 3])
        big = rng.uniform(0.6, 1.3) * np.sin(math.pi * u) ** 0.7
        mote.track = {"pos": where, "scale": np.repeat(big[:, None], 3, axis=1)}
    for k, at in enumerate((22, 32, 42)):
        wide = 9.0 * ease_out((t - (at - first)) / 20, 1.8) * (t > at - first)
        ring_flat(root, f"ring{k}", (0.0, 0.5, 0.0), t, wide,
                  0.75 + 0.25 * closing(at - first + 8, at - first + 24, t).mean(), dim(MOON, 0.7))
    flash(root, "mended", (0.0, 12.0, 2.0), t, 56 - first, 5.0, 4, 16, tints=(SILVER, MOON))
    return [root], frames


# --- dead reckoning -------------------------------------------------------------------------------

def line(part, points, half, colour):
    """A thin flat line of light through points on the chart (x, z)."""
    points = np.array([(p[0], 0.0, p[1]) for p in points])
    way = np.gradient(points, axis=0)
    rows = []
    for p, w in zip(points, way):
        side = unit(np.cross(w, (0.0, 1.0, 0.0))) * half
        rows.append([(part, part.corner(p + side * s, (0, 1, 0), byte(*colour)), light_at("glow", 0.5, 0.5 + 0.5 * s))
                     for s in (-1, 1)])
    for a, b in zip(rows, rows[1:]):
        part.face(LIGHT, a[0], a[1], b[1])
        part.face(LIGHT, a[0], b[1], b[0])


def around(r, a):
    return np.array((math.sin(a) * r, math.cos(a) * r))


# the stars of the chart, from its middle (x, z): the lines between them, in the order they light
CHART = [(-36.0, 4.0), (-25.0, 24.0), (-12.0, 4.0), (-2.0, -22.0), (12.0, 4.0), (22.0, 27.0), (36.0, 4.0),
         (24.0, -20.0), (-27.0, -17.0), (1.0, 25.0)]
LINKS = ((0, 1), (1, 9), (9, 5), (5, 6), (6, 7), (7, 3), (3, 8), (8, 0), (2, 9), (4, 9), (2, 3), (4, 3),
         (0, 2), (4, 6))


def chart_turn(t, first):
    """How far the chart has turned, in radians: it comes round once it is there and stands still for the beams."""
    f = t + first
    return -1.3 * (1 - smooth(moves.APPEARS_AT, moves.BEAMS_AT - 8, f))


def turned_point(p, a):
    """A point (x, z) of the chart turned about +y."""
    c, s = np.cos(a), np.sin(a)
    return OVER + np.stack([p[0] * c + p[1] * s, 0 * c, -p[0] * s + p[1] * c], axis=1)


def reckoning(first, last):
    """A silver chart of the sky over the party: rings, a compass rose, its stars; they light, and beams fall."""
    root, frames, t, rng = begun(first, last, 941)
    appears, falls = moves.APPEARS_AT - first, moves.BEAMS_AT - first
    there = ease_out((t - appears) / 18, 2.0) * (t > appears) * (1 - closing(falls + 14, falls + 26, t))
    turn = chart_turn(t, first)
    track = {"ang": np.stack([0 * t, turn * 65536 / (2 * math.pi), 0 * t], axis=1),
             "scale": np.stack([there, there, there], axis=1)}
    rings = root.add(Part("rings", tuple(OVER)))
    for r, half, colour in ((46.0, 0.55, SILVER), (43.0, 0.30, MOON), (30.0, 0.30, BLUE), (9.0, 0.35, MOON)):
        line(rings, [around(r, a) for a in np.linspace(0, 2 * math.pi, 49)], half, colour)
    for k in range(48):                 # the marks round its rim
        a = 2 * math.pi * k / 48
        line(rings, [around(43.0 if k % 6 else 40.5, a), around(46.0, a)], 0.25, MOON)
    for k in range(8):                  # a rose of eight points
        a = math.pi / 4 * k
        long, wide = (30.0, 6.0) if k % 2 == 0 else (19.0, 4.5)
        tip, side = around(long, a), around(wide, a + math.pi / 2)
        in_ = around(wide * 1.25, a)
        line(rings, [in_ + side * 0.5, tip, in_ - side * 0.5], 0.38, SILVER if k % 2 == 0 else BLUE)
        line(rings, [around(0.0, a), tip], 0.18, BLUE)
    rings.track = track
    for g in range(3):                              # the constellation's lines are drawn as its stars light
        part = root.add(Part(f"links{g}", tuple(OVER)))
        for a, b in LINKS[g * 5:g * 5 + 5]:
            line(part, [np.array(CHART[a]), np.array(CHART[b])], 0.32, MOON)
        on = smooth(44 - first + 9 * g, 52 - first + 9 * g, t) * (t < falls + 16)
        part.track = {"ang": track["ang"], "scale": track["scale"] * on[:, None]}
    for k, p in enumerate(CHART):
        at = turned_point(p, turn)
        begin = 40 - first + 3.4 * k
        star(root, f"point{k}", at, t, begin, falls + 18, 2.4, rays=2, spin=math.pi / 2, pop=1.6)
    lift = path_of("reckoning", "astro", ASTRO, first, frames)
    star(root, "raised", lift, t, 26 - first, falls + 4, 2.6)
    beam(root, "calls", lift, OVER + (0.0, 0.0, -44.0), t, appears - 6, 22, 0.35, MOON)
    # and they fall, one on each of the party and between them
    ends = [(x, 2.0, 80.0) for x in PARTY] + [(-25.0, 0.5, 96.0), (22.0, 0.5, 100.0), (-1.0, 0.5, 56.0),
                                              (25.0, 0.5, 58.0)]
    starts = [0, 2, 4, 6, 1, 5, 3, 7]
    for k, (end, n) in enumerate(zip(ends, starts)):
        start = turned_point(CHART[n], turn)
        beam(root, f"beam{k}", start, np.array(end), t, falls, 20, 0.62, MOON)
        if k >= len(PARTY):
            continue
        flash(root, f"strikes{k}", (end[0], end[1] + 1.0, end[2]), t, falls + 3, 9.0, 1, 14, tints=(WHITE, MOON))
        wave(root, f"splash{k}", (end[0], 0.5, end[2]), t, falls + 3, 13, 16, dim(MOON, 0.8))
        sparks(root, f"spark{k} ", (end[0], 2.0, end[2]), t, falls + 3, 4, 11, rng, size=(0.8, 1.5),
               tints=(WHITE, SILVER))
    return [root], frames


# --- her end --------------------------------------------------------------------------------------

def passing(first, last):
    """The needle stops; fog takes her as she sinks, and the empty veil goes down into silver motes."""
    root, frames, t, rng = begun(first, last, 951)
    stops = moves.STOPS_AT - first
    compass = path_of("fall", "compass", np.array((0.0, 27.7, 3.8)), first, frames)
    star(root, "stops", compass, t, stops, stops + 14, 1.2)
    sinks = moves.SINKS_AT - first
    fog(root, "puff", t, 20, rng, (-7, 1, -7), (7, 9, 7), sinks + 6, sinks + 26, (5.0, 8.0), drift=(0.0, -2.0, 0.0))
    wave(root, "ground", (0.0, 0.5, 0.0), t, sinks + 14, 17, 26, dim(MOON, 0.5))
    goes = 118 - first

    def away(k, own, u):                # she was one of a ghost ship's crew
        a, r = 2 * math.pi * own[0], 11 * math.sqrt(own[1])
        return np.stack([math.sin(a) * r + 1.6 * np.sin(u * 5 + a), 0.8 + (10 + 24 * own[2]) * u ** 1.2,
                         math.cos(a) * r + 1.6 * np.cos(u * 4 + a)], axis=1)
    motes(root, "away", t, 34, rng, away, (WHITE, SILVER, MOON, (1.0, 0.62, 0.36)), size=(0.8, 1.9),
          begins=(goes, goes + 18), lasts=(24, 34))
    glow = root.add(Part("glow", (0.0, 3.0, 0.0)))
    bloom(glow, "glow", 12.0, dim(BLUE, 0.6))
    glow.track = {"scale": np.repeat(pulse(t, goes, 10, 30)[:, None], 3, axis=1)}
    return [root], frames


# Each light: what makes it, and the frames of its scene it is shown for.
SHOWN = {
    "arrival": (arrival, 0, 112), "stars": (stars, 28, 66), "pricks": (pricks, 0, 34), "hushing": (hushing, 28, 74),
    "hushed": (hushed, 0, 40), "mending": (mending, 10, 80), "reckoning": (reckoning, 18, 110),
    "passing": (passing, 12, 158),
}

# Each shot: its first and last frame, then (frame, eye, target); between those it glides (shots.py).
SHOTS = {
    # Not a Word: very near on her lips and her finger, then the ring closing, before the one she means
    "her finger": (0, 48, [(0, (8, 18, 19), (0, 17, 1)), (30, (5.5, 18.5, 15), (0.3, 17.5, 3)),
                           (48, (4.5, 18.4, 14), (0.3, 17.5, 3))]),
    "shuts": (48, 95, [(48, (13, 15, 24), (0, 11.5, 0)), (68, (7, 13, 19), (0, 12, 0)), 
                        (95, (9, 14, 21), (0, 11, 0))]),
    # Dead Reckoning: from low before her as she lifts the staff, then from above over the chart
    "lifts": (0, 40, [(0, (12, 6, 40), (-1, 13, 0)), (20, (14, 4, 38), (-2, 17, 0)), 
                        (40, (13, 3.5, 52), (-3, 21, 0))]),
    "over the chart": (40, 112, [(40, (-30, 118, -30), (0, 14, 66)), (72, (-12, 122, -22), (0, 14, 68)),
                                 (86, (20, 62, -28), (0, 14, 70)), (112, (28, 56, -34), (0, 12, 68))]),
    # her end
    "ends": (0, 175, [(0, (-15, 14, 38), (0, 14, 0)), (44, (-10, 16, 30), (0, 16, 0)), (80, (-9, 17, 28), (0, 16, 0)),
                      (112, (-14, 17, 38), (0, 8, 0)), (175, (-10, 24, 40), (0, 4, 0))]),
}
MIDDLE, NEAREST = (0.0, 14.0, 0.0), 12.0       # of her, and how near an eye may come to it
