"""How Kiri-orochi moves: he lies coiled on his square, and all he does he does with his neck.

A pose says where his head is (`head`) and how it stands (`look`: down, to his left, over to his left side). The
line of his body goes from there back into the coil, `bow` being how far it runs on the way it leaves each end before
it turns, so his neck bends like an S. His rings are laid along that line from the head on. So when the head goes
forward the body slides out of the coil after it, and nothing stretches. `wind` turns the coil against his neck,
`flat` lets it sink, `all` moves all of him; `tail` is how high its end stands. `swell` is how much thicker he is at
ring `bulge`: something that goes along his throat.
"""

import math

import numpy as np

from bones import Motion, Player, Pose, Spring, turned, unit
from kiri_body import LONG, RINGS, middle, ring
from kiri_shape import HEAD

SPRINGS = [
    Spring("frillL", (6.0, 1.0, -6.0), stiff=0.24, slow=0.70, most=26.0),
    Spring("frillR", (-6.0, 1.0, -6.0), stiff=0.24, slow=0.70, most=26.0),
    Spring("knot", (0.0, -0.4, -6.0), stiff=0.20, slow=0.80, most=70.0, hangs=0.85),
    Spring("breath1", (0.0, -7.0, 0.0), stiff=0.20, slow=0.78, most=80.0, hangs=1.0),
    Spring("breath2", (0.0, -9.0, 0.0), stiff=0.14, slow=0.80, most=60.0, hangs=1.0),
] + [Spring(f"paper{k}", (0.0, 0.0, -7.0), stiff=0.20, slow=0.78, most=70.0, hangs=0.75) for k in (1, 2, 3, 4)]

# --- the line he lies along -----------------------------------------------------------------------

STEPS = 14          # of the line, between two of its points
LEAVES = np.array([0.40, 1.0, 1.0])                     # the way his neck comes out of the coil


def coil():
    """The coil from where his neck leaves it to his tail, and on along the ground as far as it can ever slide:
    [(x, y, z)], an upper loop, a lower one, and half a turn more."""
    points = []
    for k in range(42):
        a = 268.0 - 38.0 * k                            # from his right side it goes behind him, and on round
        r = float(np.interp(k, (0, 2, 8, 12, 20, 26, 41), (7.6, 8.8, 9.4, 13.6, 14.0, 19.0, 23.0)))
        y = float(np.interp(k, (0, 1, 2, 3, 7, 11, 20, 24, 41), (20, 16, 13, 11.8, 11.2, 4.9, 4.6, 3.4, 1.5)))
        points.append((math.sin(math.radians(a)) * r, y, math.cos(math.radians(a)) * r))
    return np.array(points)


def through(points):
    """A smooth line through points, STEPS steps between two of them; the first way is that of LEAVES."""
    before = np.vstack([points[0] + unit(LEAVES) * np.linalg.norm(points[1] - points[0]), points[:-1]])
    after = np.vstack([points[1:], 2 * points[-1] - points[-2]])
    slope = (after - before) / 2
    t = (np.arange(STEPS) / STEPS)[:, None]
    out = [(2 * t ** 3 - 3 * t ** 2 + 1) * a + (t ** 3 - 2 * t ** 2 + t) * c + (-2 * t ** 3 + 3 * t ** 2) * b
           + (t ** 3 - t ** 2) * d for a, b, c, d in zip(points, points[1:], slope, slope[1:])]
    return np.vstack([*out, points[-1:]])


COIL = through(coil())
FAR = np.concatenate([[0.0], np.cumsum(np.linalg.norm(np.diff(COIL, axis=0), axis=1))])     # along it, from his neck
NECK = (np.arange(48) / 48)[:, None]


def body_line(v):
    """His line, from the head to beyond his tail."""
    turn = np.radians(float(v["wind"])) * np.clip(FAR / 26.0, 0, 1) ** 2 * (3 - 2 * np.clip(FAR / 26.0, 0, 1))
    c, s, flat = np.cos(turn), np.sin(turn), float(v["flat"])
    x, y, z = COIL.T
    wide = 1 + 0.34 * flat * np.clip(FAR / 60.0, 0, 1)
    lies = np.stack([(x * c + z * s) * wide, y * (1 - flat) + np.minimum(y, 4.4) * flat, (z * c - x * s) * wide],
                    axis=1)
    end = lies[0]
    at, way = v["head"], turned(*v["look"])[:, 2]
    bow = v["bow"]
    t = NECK
    side = 16 * t ** 2 * (1 - t) ** 2 * v["side"]
    neck = ((2 * t ** 3 - 3 * t ** 2 + 1) * at - (t ** 3 - 2 * t ** 2 + t) * way * bow[1]
            + (-2 * t ** 3 + 3 * t ** 2) * end - (t ** 3 - t ** 2) * unit(LEAVES) * bow[0] + side)
    return np.vstack([neck, lies]) + v["all"]


def laid(line, rings=RINGS, long=LONG):
    """The joints between rings, `long` from one another, along a line: the head's first."""
    out, at, k = [line[0]], line[0], 0
    for _ in range(rings):
        while k < len(line) - 1 and np.linalg.norm(line[k + 1] - at) < long:
            k += 1
        if k == len(line) - 1:
            at = at + unit(line[-1] - line[-2]) * long
        else:                                           # where the step to the next point is `long` away
            a, b = line[k] - at, line[k + 1] - line[k]
            p, q, r = float(b @ b), float(a @ b), float(a @ a) - long * long
            at = line[k] + b * ((-q + math.sqrt(max(q * q - p * r, 0.0))) / p)
        out.append(at)
    return np.array(out)


def backs(ways, look):
    """The way his back faces at each ring: up where he lies, and from there along his neck without a twist, but for
    the one his head asks for."""
    n = len(ways)
    out = np.empty((n, 3))
    low = next((k for k in range(4, n) if all(abs(w[1]) < 0.6 for w in ways[k:k + 6])), n - 1)
    up = np.array([0.0, 1.0, 0.0])
    for k in range(n - 1, low - 1, -1):
        out[k] = unit(up - ways[k] * ways[k][1])
    for k in range(low - 1, -1, -1):
        out[k] = unit(out[k + 1] - ways[k] * (out[k + 1] @ ways[k]))
    want = unit(look[:, 1] - ways[0] * (look[:, 1] @ ways[0]))
    twist = math.atan2(float(np.cross(out[0], want) @ ways[0]), float(out[0] @ want))
    for k in range(low):
        a = twist * (1 - k / low) ** 1.5
        out[k] = out[k] * math.cos(a) + np.cross(ways[k], out[k]) * math.sin(a)
    return out


NOTHING = 0.004


def stance(rig, v):
    """(turns, moved, sizes) of his joints: a ring is halfway between two joints, and looks along both."""
    look = turned(*v["look"])
    at = laid(body_line(v))
    lift = np.clip((np.arange(RINGS + 1) - (RINGS - 9)) / 9.0, 0, 1) ** 2 * float(v["tail"])
    at[:, 1] += lift
    ways = np.array([unit(w) for w in at[:-1] - at[1:]])
    back = backs(ways, look)
    turns = {"head": look, "jaw": turned(float(v["jaw"]), 0, 0),
             "tongue": turned(float(v["tongue"][1]), 0, 0), "tongue2": turned(float(v["tongue"][1]) * 1.3, 0, 0),
             "frillL": turned(0, -float(v["frill"]), 0), "frillR": turned(0, float(v["frill"]), 0),
             "fog": turned(0, float(v["drift"]), 0), "fog2": turned(0, -float(v["drift"]), 0)}
    moved, out = {"head": at[0] - HEAD}, max(float(v["tongue"][0]), NOTHING)
    fog, beat = max(float(v["fog"]), NOTHING), max(float(v["breath"]), NOTHING)
    thin = max(out, 0.3) if out > NOTHING else NOTHING
    sizes = {"tongue": (thin, thin, out),
             "fog": (fog,) * 3, "fog2": (fog,) * 3, "breath1": (beat,) * 3}
    for k in range(RINGS):
        turns[ring(k)] = np.column_stack([np.cross(back[k], ways[k]), back[k], ways[k]])
        moved[ring(k)] = (at[k] + at[k + 1]) / 2 - middle(k)
    if v["swell"] > 0.01:
        for k in range(26):
            big = 1 + float(v["swell"]) * math.exp(-((k - float(v["bulge"])) / 2.2) ** 2)
            sizes[ring(k)] = (big, big, 1.0)
    return turns, moved, sizes


# --- his poses ------------------------------------------------------------------------------------

STAND = Pose(all=(0, 0, 0), head=(0.0, 38.5, 13.0), look=(8, 0, 0), bow=(20, 40), side=(0, 0, 0), wind=0, flat=0,
             tail=7, jaw=4, tongue=(0, 0), frill=0, swell=0, bulge=0, fog=1, breath=1, drift=0)
TIRED = STAND.but(head=(3.0, 27.0, 17.0), look=(24, -4, 8), bow=(20, 26), jaw=17, frill=-16, tail=1)
DRAWN = STAND.but(head=(0.0, 40.0, 5.0), look=(4, 0, 0), bow=(20, 46), jaw=20, frill=18, tail=10, wind=10)
LUNGED = STAND.but(head=(0.0, 15.0, 44.0), look=(6, 0, 0), bow=(80, 46), jaw=66, frill=10, tail=4, wind=-6)
BITTEN = LUNGED.but(head=(0.0, 13.0, 45.0), look=(16, 0, 0), jaw=6)
RISEN = STAND.but(head=(0.0, 48.0, 8.0), look=(-24, 0, 0), bow=(30, 22), jaw=20, frill=20, tail=12)
POURS = STAND.but(head=(0.0, 31.0, 24.0), look=(40, 0, 0), bow=(40, 32), jaw=54, frill=24, tail=9)
BLESSES = STAND.but(head=(0.0, 45.0, 13.0), look=(14, 0, 0), bow=(24, 50), jaw=26, frill=22, tail=11)
GATHERED = STAND.but(head=(0.0, 44.0, 4.0), look=(-10, 0, 0), bow=(20, 26), jaw=8, frill=16, tail=11)
BREATHES = STAND.but(head=(0.0, 28.0, 28.0), look=(8, 0, 0), bow=(24, 24), jaw=60, frill=26, tail=8)
WINDS = STAND.but(head=(0.0, 35.0, 8.0), look=(14, 0, 0), bow=(20, 24), jaw=10, frill=12, wind=46, tail=13)
WRUNG = STAND.but(head=(0.0, 42.0, 15.0), look=(18, 0, 0), bow=(22, 48), jaw=34, frill=26, wind=-34, tail=5)
GUARDED = STAND.but(head=(0.0, 24.0, 12.0), look=(2, 0, 0), bow=(20, 20), jaw=0, frill=-20, tail=2, wind=14)
REELED = STAND.but(head=(4.0, 37.0, 4.0), look=(-20, 18, 14), bow=(30, 24), jaw=32, frill=22, tail=11)
WHIPPED = STAND.but(head=(-14.0, 33.0, 9.0), look=(-6, 46, 26), bow=(20, 30), jaw=44, frill=26, tail=14, wind=16)
SWAYED = STAND.but(head=(17.0, 30.0, 9.0), look=(4, -20, -18), bow=(30, 46), jaw=14, frill=14, tail=10)
CRIES = STAND.but(head=(2.0, 49.0, 2.0), look=(-58, 6, 6), bow=(30, 20), jaw=62, frill=28, tail=16)
SINKS = STAND.but(head=(6.0, 26.0, 24.0), look=(16, 10, 12), bow=(50, 22), jaw=26, frill=-10, flat=0.4, tail=2)
LIES = STAND.but(head=(11.0, 4.6, 34.0), look=(4, 22, 14), bow=(80, 22), side=(3, 0, 0), jaw=10, frill=-24, flat=1,
                 tail=0)
BELOW = STAND.but(all=(0, -46, 0), head=(0.0, 30.0, 0.0), look=(-60, 0, 0), bow=(30, 20), jaw=0, frill=-24, tail=0,
                  fog=0.2)


def eased(frame, first, last, rise=6, fall=6):
    return min(max((frame - first) / rise, 0), 1) * min(max((last - frame) / fall, 0), 1)


def flick(v, u):
    """His tongue comes out, waves twice and is gone: u from 0 to 1."""
    if 0 < u < 1:
        v["tongue"] = np.array([math.sin(math.pi * u) ** 0.5, 13 * math.sin(4 * math.pi * u)])


def beating(v, turn, frame):
    """What goes on in every motion: the mist drifts round him, and beats at his jaws."""
    v["drift"] = v["drift"] + 120.0 * turn / (2 * math.pi)
    v["breath"] = v["breath"] * (1.0 + 0.10 * math.sin(3 * turn))


def swaying(wide, deep=1.0, tongues=(0.16, 0.62)):
    """He sways as a snake does that has seen someone; his head stays turned to the one before him."""
    def life(v, turn, frame):
        beating(v, turn, frame)
        a, b = math.sin(turn), math.sin(2 * turn)
        v["head"] = v["head"] + (3.6 * wide * a, 0.9 * deep * math.sin(2 * turn + 1.0) - 0.5 * wide * abs(a),
                                 1.6 * deep * math.sin(2 * turn))
        v["look"] = v["look"] + (1.6 * deep * math.sin(2 * turn - 0.6), -3.4 * wide * a, -3.0 * wide * a)
        v["side"] = v["side"] + (-1.6 * wide * math.sin(turn + 0.9), 0, 0)
        v["frill"] = v["frill"] + 4 * deep * b
        v["tail"] = v["tail"] + 1.6 * math.sin(2 * turn + 2.0)
        v["wind"] = v["wind"] + 3.0 * wide * math.sin(turn - 0.5)
        for at in tongues:
            flick(v, (turn / (2 * math.pi) - at) / 0.13)
    return life


def trembling(first, last, much):
    def life(v, turn, frame):
        on = eased(frame, first, last) * much
        v["head"] = v["head"] + (0.35 * on * math.sin(frame * 2.7), 0.3 * on * math.cos(frame * 2.2), 0)
        v["frill"] = v["frill"] + 6 * on * math.sin(frame * 2.3)
        v["jaw"] = v["jaw"] + 2 * on * math.sin(frame * 3.1)
    return life


def swallowing(first, last, start, end, much=0.42):
    """Something goes along his throat from one ring to another."""
    def life(v, turn, frame):
        u = (frame - first) / (last - first)
        if 0 <= u <= 1:
            v["swell"] = np.asarray(much * math.sin(math.pi * u) ** 0.5)
            v["bulge"] = np.asarray(start + (end - start) * u)
    return life


def sweeping(first, last, wide):
    """His head goes from his right to his left: a breath that finds everyone."""
    def life(v, turn, frame):
        on = eased(frame, first, last, 5, 8)
        u = min(max((frame - first) / (last - first), 0), 1)
        a = wide * math.sin(math.pi * (u - 0.5)) * on
        v["look"] = v["look"] + (0, a, 0)
        v["head"] = v["head"] + (0.30 * a, 0, 0)
    return life


def both(*lives):
    def life(v, turn, frame):
        for one in lives:
            one(v, turn, frame)
    return life


HE_RISES, HE_CRIES = 30, 62             # how he comes
JAWS_SHUT = 25                          # his bite: they are open to the last
MIST_FALLS, SHADE_RISES = 44, 56        # Mist Call: it reaches the ground, and what rises out of it
BALM_FALLS = 34                         # Mist Balm
MIST_LEAVES, MIST_LANDS = 42, 56        # Breath of Three
COILS_CLOSE = 48                        # Crushing Coil

MOTIONS = {
    "stand": Motion([(0, STAND), (160, STAND)], loop=True, life=swaying(1.0)),
    "tired": Motion([(0, TIRED), (110, TIRED)], loop=True, life=swaying(0.5, 1.8, (0.4,))),
    "come": Motion([(0, BELOW), (8, BELOW), (HE_RISES, RISEN.but(all=(0, -7, 0), look=(-50, 0, 0), jaw=6), "soft"),
                    (46, GATHERED.but(all=(0, 0, 0))),
                    (HE_CRIES, POURS.but(head=(0, 34, 17), look=(4, 0, 0), jaw=64)),
                    (80, POURS.but(head=(0, 35, 16), look=(6, 0, 0), jaw=58)), (104, STAND)],
                   life=both(beating, trembling(HE_CRIES - 4, 84, 1.4))),
    "strike": Motion([(0, STAND), (14, DRAWN), (19, DRAWN.plus(head=(0, 0.6, -1.4))), (JAWS_SHUT - 1, LUNGED, "fast"),
                      (JAWS_SHUT + 1, BITTEN), (32, BITTEN), (46, GATHERED.but(jaw=4)), (60, STAND)], life=beating),
    "call": Motion([(0, STAND), (20, RISEN), (32, RISEN.plus(head=(0, 1, -1))), (MIST_FALLS - 2, POURS, "soft"),
                    (78, POURS.plus(head=(0, -1.5, 1))), (104, STAND)],
                   life=both(beating, swallowing(10, 40, 15, 0), trembling(MIST_FALLS - 6, 80, 0.9))),
    "balm": Motion([(0, STAND), (22, RISEN.but(jaw=4)), (BALM_FALLS, BLESSES), (66, BLESSES.plus(head=(0, -1.2, 0))),
                    (92, STAND)], life=both(beating, swallowing(8, 32, 14, 0, 0.3))),
    "breath": Motion([(0, STAND), (20, GATHERED), (34, GATHERED.plus(head=(0, 1.5, -2.5), look=(-6, 0, 0))),
                      (MIST_LEAVES, BREATHES, "soft"), (92, BREATHES.plus(head=(0, -1, 1))), (118, STAND)],
                     life=both(beating, swallowing(8, 40, 18, 0), sweeping(MIST_LEAVES, 94, 24.0),
                               trembling(MIST_LEAVES, 94, 0.8))),
    "coil": Motion([(0, STAND), (26, WINDS), (40, WINDS.plus(head=(0, -1.5, -1.5), wind=8)),
                    (COILS_CLOSE, WRUNG, "fast"), (64, WRUNG.plus(wind=-5)), (90, STAND)],
                   life=both(beating, trembling(COILS_CLOSE, 68, 1.2))),
    "guard": Motion([(0, GUARDED), (60, GUARDED)], loop=True, life=swaying(0.25, 0.6, ())),
    "hit": Motion([(0, STAND), (5, REELED, "soft"), (10, REELED), (28, STAND)], life=beating),
    "great hit": Motion([(0, STAND), (6, WHIPPED, "soft"), (15, WHIPPED), (30, TIRED.but(jaw=24)), (46, STAND)],
                        life=beating),
    "dodge": Motion([(0, STAND), (7, SWAYED, "soft"), (15, SWAYED), (32, STAND)], life=beating),
    "fall": Motion([(0, TIRED), (18, CRIES, "soft"), (42, CRIES.plus(head=(0, 1, 0))), (60, SINKS),
                    (76, LIES, "fast"),
                    (80, LIES.but(head=(11.0, 5.4, 34.0), jaw=14)), (86, LIES), (120, LIES.but(fog=0.6, breath=0))],
                   life=both(beating, trembling(14, 46, 1.6))),
}

FINE = (0.09, 230.0, 0.014)
PLAYER = Player(MOTIONS, stance, SPRINGS)
play, world_of, where = PLAYER.play, PLAYER.world_of, PLAYER.where
