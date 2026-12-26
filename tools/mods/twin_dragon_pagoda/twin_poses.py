"""How the twin dragons move in their fight: poses, and motions made of them.

A pose is the line of the body from the neck to the tail, as points the line goes through, with the
way its back faces at each point. A motion is poses at frames, with a wave that runs down the body,
the tail a little behind the head. The rings of the body are laid along the line at their own
distances, so the body bends and slides and never stretches (twins.py puts them on the model).

Lengths are the game's: a square of the battle's board is 15, a person about 17 high. The dragon
stands on its square at (0, 0, 0) and faces +z, where the party is.
"""

import math

import numpy as np

UP = (0.0, 1.0, 0.0)
FINE = 24               # steps of the line between two points


def smooth(t):
    t = np.clip(t, 0.0, 1.0)
    return t * t * (3 - 2 * t)


def unit(v):
    v = np.asarray(v, float)
    return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)


class Pose:
    """body: [(x, y, z), way the back faces] from the neck on. look: how the head turns from the way the
    neck points, (up, left, roll) in degrees. jaw: how far it is open. legs: how far the forelegs and the
    hindlegs swing forward. whiskers: how high they stream."""

    def __init__(self, body, look=(0.0, 0.0, 0.0), jaw=6.0, legs=(0.0, 0.0), whiskers=0.0, size=1.0):
        self.points = np.array([p for p, _ in body], float)
        self.backs = np.array([b for _, b in body], float)
        self.rest = np.array([*look, jaw, *legs, whiskers, size], float)

    def but(self, moved=(0.0, 0.0, 0.0), change=None, **rest):
        """This pose, all of it moved, some points replaced ({number: (point, back)}), other values given."""
        body = [(tuple(p + moved), tuple(b)) for p, b in zip(self.points, self.backs)]
        for k, v in (change or {}).items():
            body[k] = v
        old = dict(look=tuple(self.rest[:3]), jaw=self.rest[3], legs=tuple(self.rest[4:6]), whiskers=self.rest[6],
                   size=self.rest[7])
        return Pose(body, **{**old, **rest})


# Coiled on its square: a loop on the ground, the chest rising out of it and the neck bent like an S.
COILED = Pose([
    ((0.0, 31.0, 9.0), UP), ((0.0, 31.5, 2.5), (0.0, 1.0, -0.4)), ((0.4, 27.0, -4.0), (0.0, 0.5, -1.0)),
    ((1.0, 19.5, -4.5), (0.0, 0.0, -1.0)), ((2.4, 12.6, -0.5), (0.0, 0.5, -1.0)), ((7.6, 8.4, 5.4), (0.2, 1.0, -0.4)),
    ((14.0, 7.2, 1.0), UP), ((12.0, 7.6, -9.0), UP), ((1.0, 7.8, -14.0), UP), ((-10.4, 7.2, -10.0), UP),
    ((-15.4, 5.8, 0.0), UP), ((-15.0, 7.0, 9.0), (0.0, 1.0, -0.3)), ((-17.0, 13.0, 14.0), (0.0, 0.6, -1.0)),
    ((-20.0, 21.0, 14.0), (0.0, 0.0, -1.0))], legs=(-62.0, 0.0))

TIRED = COILED.but(change={
    0: ((0.0, 21.5, 13.0), UP), 1: ((0.2, 24.0, 6.5), (0.0, 1.0, -0.2)), 2: ((0.6, 23.0, 0.0), (0.0, 1.0, -0.5)),
    3: ((1.0, 17.5, -4.0), (0.0, 0.4, -1.0)), 11: ((-15.0, 4.0, 9.0), UP), 12: ((-13.0, 3.6, 17.0), UP),
    13: ((-8.0, 3.4, 23.0), UP)}, look=(-14.0, 0.0, 6.0), jaw=17.0, legs=(-78.0, 0.0))

# Drawn back like a spring, and what it lets go of: the bite, a square and a half before its own.
DRAWN = COILED.but(change={
    0: ((0.0, 36.0, -3.0), UP), 1: ((0.0, 35.0, -9.5), (0.0, 1.0, -0.6)), 2: ((0.6, 28.5, -12.5), (0.0, 0.3, -1.0)),
    3: ((1.0, 21.0, -9.0), (0.0, 0.3, -1.0)), 4: ((2.0, 13.4, -3.0), (0.0, 0.6, -1.0))},
    look=(-8.0, 0.0, 0.0), jaw=26.0, legs=(-18.0, 0.0))
STRUCK_OUT = COILED.but(change={
    0: ((0.0, 13.5, 33.0), UP), 1: ((0.0, 15.5, 25.0), (0.0, 1.0, 0.1)), 2: ((0.0, 18.0, 16.5), (0.0, 1.0, 0.0)),
    3: ((0.4, 18.0, 7.5), (0.0, 1.0, -0.2)), 4: ((2.0, 14.0, 0.5), (0.0, 1.0, -0.8))},
    look=(4.0, 0.0, 0.0), jaw=40.0, legs=(-34.0, -10.0))

# Risen to its height, for what it calls down and what it breathes.
RISEN = COILED.but(change={
    0: ((0.0, 42.0, 6.0), (0.0, 1.0, -0.6)), 1: ((0.0, 39.0, 0.5), (0.0, 1.0, -0.8)),
    2: ((0.4, 32.0, -3.5), (0.0, 0.2, -1.0)), 3: ((0.8, 23.0, -4.0), (0.0, 0.0, -1.0)),
    4: ((2.2, 14.0, -1.5), (0.0, 0.4, -1.0))}, look=(24.0, 0.0, 0.0), jaw=34.0, legs=(-8.0, 0.0), whiskers=0.8)
BREATHING = COILED.but(change={
    0: ((0.0, 29.0, 16.0), UP), 1: ((0.0, 31.5, 9.0), (0.0, 1.0, -0.2)), 2: ((0.2, 30.0, 1.5), (0.0, 1.0, -0.6)),
    3: ((0.8, 22.5, -3.0), (0.0, 0.3, -1.0)), 4: ((2.0, 14.0, -0.5), (0.0, 0.5, -1.0))},
    look=(-4.0, 0.0, 0.0), jaw=46.0, legs=(-48.0, 0.0), whiskers=1.0)

# Wound round itself, the head low behind the coil.
GUARDED = Pose([
    ((1.0, 17.0, 6.0), UP), ((0.4, 19.0, -0.5), (0.0, 1.0, -0.3)), ((0.0, 17.0, -7.0), (0.0, 0.8, -1.0)),
    ((-6.0, 13.0, -9.5), (0.0, 1.0, -0.4)), ((-12.6, 12.0, -3.0), UP), ((-11.0, 12.6, 7.5), UP),
    ((0.0, 12.0, 13.0), UP),
    ((11.0, 9.6, 8.0), UP), ((14.0, 6.4, -3.0), UP), ((7.0, 5.4, -13.0), UP), ((-7.0, 5.0, -13.0), UP),
    ((-15.0, 5.0, -4.0), UP), ((-14.0, 5.0, 8.0), UP), ((-6.0, 5.0, 15.0), UP)], look=(-6.0, 0.0, 0.0), jaw=2.0,
    legs=(48.0, -42.0))

# Thrown back by a blow, and the head whipped round by a great one.
REELED = COILED.but(change={
    0: ((3.0, 33.0, 0.0), (0.2, 1.0, -0.5)), 1: ((2.0, 31.5, -6.0), (0.0, 1.0, -0.8)),
    2: ((1.0, 26.0, -10.0), (0.0, 0.3, -1.0)), 3: ((1.0, 19.0, -8.5), (0.0, 0.0, -1.0)),
    4: ((2.4, 12.6, -3.0), (0.0, 0.5, -1.0))}, look=(20.0, -18.0, -14.0), jaw=30.0, legs=(-14.0, 6.0))
WHIPPED = COILED.but(change={
    0: ((-10.0, 27.0, 2.0), (0.4, 1.0, -0.2)), 1: ((-5.0, 30.0, -4.0), (0.3, 1.0, -0.6)),
    2: ((1.0, 27.0, -9.0), (0.0, 0.4, -1.0)), 3: ((2.0, 19.5, -8.0), (0.0, 0.0, -1.0)),
    4: ((2.6, 12.6, -2.0), (0.0, 0.5, -1.0))}, look=(6.0, 36.0, 26.0), jaw=36.0, legs=(-6.0, 10.0))

# Out of a blow's way: the chest thrown to its left and low, the head kept on the one before it.
SWERVED = COILED.but(change={
    0: ((13.0, 24.0, 5.0), (0.3, 1.0, 0.0)), 1: ((12.0, 25.5, -1.5), (0.4, 1.0, -0.4)),
    2: ((8.0, 22.5, -7.5), (0.4, 0.5, -1.0)), 3: ((4.0, 17.0, -7.0), (0.2, 0.2, -1.0)),
    4: ((3.0, 12.0, -2.5), (0.0, 0.5, -1.0))}, look=(0.0, -14.0, -10.0), jaw=12.0, legs=(-20.0, 6.0))

# Its end: up once more, then down along the ground.
LAST_CRY = RISEN.but((0.0, -3.0, -2.0), look=(40.0, 10.0, 0.0), jaw=48.0, legs=(6.0, 0.0))
FALLEN = Pose([
    ((9.0, 3.6, 21.0), UP), ((5.0, 4.6, 14.0), UP), ((-1.0, 4.6, 8.0), UP), ((-7.0, 4.2, 2.0), UP),
    ((-9.0, 4.2, -6.0), UP), ((-2.0, 4.4, -11.0), UP), ((8.0, 4.4, -9.0), UP), ((14.0, 4.2, -1.0), UP),
    ((19.0, 4.0, 6.0), UP), ((26.0, 3.4, 5.0), UP), ((30.0, 2.8, -3.0), UP), ((31.0, 2.4, -12.0), UP),
    ((29.0, 2.0, -21.0), UP), ((25.0, 1.6, -29.0), UP)], look=(-6.0, 8.0, 24.0), jaw=14.0, legs=(62.0, -46.0))

# In the air, on the way down to its square and on the way to one of the party.
ALOFT = Pose([
    ((0.0, 58.0, 4.0), UP), ((0.0, 62.0, -3.0), (0.0, 1.0, 0.5)), ((4.0, 67.0, -9.0), (0.0, 1.0, 0.6)),
    ((10.0, 71.0, -12.0), (-0.3, 1.0, 0.4)), ((15.0, 74.0, -8.0), (-0.6, 1.0, 0.0)),
    ((13.0, 78.0, 1.0), (0.0, 1.0, -0.5)),
    ((4.0, 82.0, 5.0), (0.3, 1.0, -0.5)), ((-6.0, 86.0, 2.0), (0.5, 1.0, 0.0)),
    ((-10.0, 91.0, -6.0), (0.4, 1.0, 0.4)),
    ((-5.0, 97.0, -13.0), (0.0, 1.0, 0.6)), ((4.0, 103.0, -14.0), (0.0, 1.0, 0.4)), ((10.0, 110.0, -9.0), UP),
    ((9.0, 118.0, -2.0), UP), ((3.0, 126.0, 2.0), UP)], look=(-18.0, 0.0, 0.0), jaw=22.0, legs=(-30.0, -30.0),
    whiskers=1.0)
FLYING = Pose([
    ((0.0, 17.0, 14.0), UP), ((0.0, 17.6, 6.0), UP), ((1.6, 18.2, -2.0), UP), ((2.4, 18.6, -10.0), UP),
    ((0.6, 18.6, -18.0), UP), ((-2.0, 18.2, -26.0), UP), ((-2.4, 18.0, -34.0), UP), ((0.0, 18.0, -42.0), UP),
    ((2.2, 18.2, -50.0), UP), ((1.8, 18.6, -58.0), UP), ((-0.6, 19.0, -66.0), UP), ((-2.0, 19.4, -74.0), UP),
    ((-1.0, 19.8, -82.0), UP), ((0.0, 20.0, -90.0), UP)], jaw=16.0, legs=(-38.0, -38.0), whiskers=1.0)


class Motion:
    """keys: [(frame, pose)], the first at 0. loop: the last pose is the first again. wave: (how far a wave
    moves the body sideways, up and down, how long it is, how often it passes in the motion). lag: how many
    frames the tail is behind the head. shake: how far the head trembles, between two frames."""

    def __init__(self, keys, wave=(0.8, 0.6, 60.0, 1), lag=0.0, loop=False, shake=None, breath=0.0):
        self.keys, self.wave, self.lag, self.loop, self.shake, self.breath = keys, wave, lag, loop, shake, breath
        self.frames = keys[-1][0] + 1

    def between(self, frame):
        """(points, backs, rest) at a frame, eased from key to key."""
        first, last = self.keys[0][0], self.keys[-1][0]
        frame = min(max(frame, first), last)
        for (f0, a), (f1, b) in zip(self.keys, self.keys[1:]):
            if frame <= f1:
                t = smooth((frame - f0) / (f1 - f0))
                return tuple(p * (1 - t) + q * t for p, q in ((a.points, b.points), (a.backs, b.backs),
                                                              (a.rest, b.rest)))
        a = self.keys[-1][1]
        return a.points, a.backs, a.rest

    def at(self, frame):
        """(line, backs, rest) at a frame: the line as many points, close together."""
        count = len(self.keys[0][1].points)
        points, backs = np.empty((count, 3)), np.empty((count, 3))
        for i in range(count):
            when = frame - self.lag * i / (count - 1)
            p, b, _ = self.between(when)
            points[i], backs[i] = p[i], b[i]
        rest = self.between(frame)[2].copy()
        turn = 2 * math.pi * frame / (self.frames - 1)
        side, over, long, times = self.wave
        far = np.concatenate([[0.0], np.cumsum(np.linalg.norm(np.diff(points, axis=0), axis=1))])
        phase = turn * times - far / long * 2 * math.pi
        part = np.clip(far / 30.0, 0.15, 1.0)
        way = unit(np.gradient(points, axis=0))
        across = unit(np.cross(way, unit(backs)))
        points = points + across * (np.sin(phase) * side * part)[:, None]
        points[:, 1] += np.sin(phase * 1.0 + 1.0) * over * part + self.breath * math.sin(turn) * (1 - part)
        if self.shake:
            amount, first, last = self.shake
            on = smooth((frame - first) / 4.0) * smooth((last - frame) / 6.0)
            points[0] += np.array([math.sin(frame * 2.4), math.cos(frame * 3.1), 0.0]) * amount * on
        return *line(points, backs), rest


def line(points, backs):
    """A smooth line through the points, and the way the back faces along it."""
    n = len(points)
    before = np.vstack([2 * points[0] - points[1], points[:-1]])
    after = np.vstack([points[1:], 2 * points[-1] - points[-2]])
    slope = (after - before) / 2
    out, ways = [], []
    for k in range(n - 1):
        t = np.arange(FINE + (k == n - 2))[:, None] / FINE
        a, b, c, d = points[k], points[k + 1], slope[k], slope[k + 1]
        out.append((2 * t ** 3 - 3 * t ** 2 + 1) * a + (t ** 3 - 2 * t ** 2 + t) * c
                   + (-2 * t ** 3 + 3 * t ** 2) * b + (t ** 3 - t ** 2) * d)
        ways.append(backs[k] * (1 - t) + backs[k + 1] * t)
    return np.vstack(out), unit(np.vstack(ways))


BITE_LANDS, BREATH_OUT = 30, 46

MOTIONS = {
    "stand": Motion([(0, COILED), (96, COILED)], wave=(1.1, 0.7, 70.0, 1), loop=True, breath=0.9),
    "tired": Motion([(0, TIRED), (72, TIRED)], wave=(0.6, 0.5, 70.0, 1), loop=True, breath=1.4),
    "come": Motion([(0, ALOFT), (52, COILED.but((0.0, 3.0, 0.0), jaw=12.0)), (70, COILED.but((0.0, -1.0, 0.0))),
                    (84, RISEN), (112, RISEN.but((0.0, 0.6, 0.0))), (134, COILED)],
                   wave=(2.0, 1.0, 60.0, 2), lag=12.0, shake=(0.5, 82, 112)),
    "fly": Motion([(0, FLYING), (36, FLYING)], wave=(4.2, 1.2, 62.0, 1), loop=True),
    "bite": Motion([(0, COILED), (18, DRAWN), (22, DRAWN), (BITE_LANDS, STRUCK_OUT),
                    (BITE_LANDS + 5, STRUCK_OUT.but((0.0, -1.0, 0.5), jaw=3.0)), (56, COILED)],
                   wave=(0.6, 0.4, 60.0, 1), lag=3.0),
    "call": Motion([(0, COILED), (20, RISEN), (54, RISEN.but((0.0, 1.0, 0.0))), (78, COILED)],
                   wave=(1.0, 0.6, 60.0, 2), lag=4.0, shake=(0.7, 18, 56)),
    "breathe": Motion([(0, COILED), (26, RISEN.but((0.0, 0.0, -3.0), jaw=10.0)),
                       (36, RISEN.but((0.0, 0.0, -4.0), jaw=8.0)),
                       (BREATH_OUT, BREATHING), (96, BREATHING.but((0.0, -0.6, 0.4))), (124, COILED)],
                      wave=(1.0, 0.6, 60.0, 2), lag=4.0, shake=(0.5, BREATH_OUT, 98)),
    "guard": Motion([(0, GUARDED), (72, GUARDED)], wave=(0.5, 0.4, 70.0, 1), loop=True, breath=0.6),
    "hit": Motion([(0, COILED), (5, REELED), (24, COILED)], wave=(0.5, 0.4, 60.0, 1), lag=2.0),
    "great hit": Motion([(0, COILED), (6, WHIPPED), (14, WHIPPED), (40, COILED)], wave=(1.0, 0.8, 60.0, 1), lag=4.0),
    "dodge": Motion([(0, COILED), (5, SWERVED), (12, SWERVED), (24, COILED)], wave=(0.6, 0.4, 60.0, 1), lag=2.0),
    "fall": Motion([(0, TIRED), (18, LAST_CRY), (40, LAST_CRY.but((0.0, 1.0, 0.0))), (66, FALLEN),
                    (71, FALLEN.but((0.0, 1.2, 0.0), jaw=20.0)), (77, FALLEN), (90, FALLEN)],
                   wave=(0.8, 0.4, 60.0, 1), lag=6.0, shake=(0.9, 14, 44)),
}
