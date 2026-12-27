"""How Shirasagi moves: slowly, on one leg, her head as still as a heron's; and all at once when she strikes.

A pose says where the joint of her head is and how it looks (`head`, `look`): her neck finds its own S between that
place and her breast. `wingL`, `wingR` are the five numbers of feathers.Wing.turns. `plumes` is how far her Moon
Feathers lean (forward, and apart), `curlL`, `curlR` how far the toes of a foot close. `loose` 1 is for when she has
no ground under her: her feet go with her body. `calm` 1 takes the halo of her song away.
"""

import math

import numpy as np

from bones import Motion, Player, Pose, Rig, Spring, limb_turns, part_of, turned, unit
from shirasagi_body import WINGS
from shirasagi_shape import ANKLE, HIP, KNEE, LINKS, NECK, NECK_LONG, NECK_WAY

SPRINGS = [
    Spring("crest1", (0.0, -1.1, -4.2), stiff=0.20, slow=0.74, most=50.0),
    Spring("crest2", (0.0, -4.0, -7.0), stiff=0.14, slow=0.78, most=60.0, hangs=0.25),
    Spring("bell", (0.0, -2.4, 0.4), stiff=0.22, slow=0.78, most=60.0, hangs=0.7),
    Spring("bib1", (0.0, -4.2, 1.6), stiff=0.20, slow=0.72, most=40.0, hangs=0.2),
    Spring("bib2", (0.0, -7.0, -0.6), stiff=0.15, slow=0.76, most=60.0, hangs=0.4),
    Spring("train1", (0.0, -3.4, -7.4), stiff=0.22, slow=0.70, most=30.0),
    Spring("train2", (0.0, -4.0, -5.6), stiff=0.16, slow=0.74, most=45.0, hangs=0.1),
    Spring("train3", (0.0, -4.2, -4.4), stiff=0.14, slow=0.76, most=55.0, hangs=0.2),
]
for _k in range(3):
    _x = (_k - 1) * 1.0
    SPRINGS += [Spring(f"moon{_k + 1}a", (3.0 * _x, 4.0, -6.0), stiff=0.22, slow=0.72, most=30.0),
                Spring(f"moon{_k + 1}b", (4.0 * _x, 7.0, -3.0), stiff=0.15, slow=0.78, most=40.0),
                Spring(f"moon{_k + 1}c", (3.4 * _x, 6.6, -0.6), stiff=0.12, slow=0.80, most=45.0)]

SHUT, WIDE = (1.0, 86, 0, 0, 0), (0.0, 0, 22, 6, 6)
UP = (-2.0, 9.6, 2.6)           # where a foot she has drawn up is, for the left; the right one's x is the other way
STAND = Pose(all=(0, 0, 0), tumble=(0, 0, 0), hips=(0.9, 0.2, 0.0), turn=(4, 14, 0), back=(-4, -4, 0),
             head=(0.4, 44.4, 10.6), look=(8, -6, 0), jaw=0, wingL=SHUT, wingR=SHUT,
             footL=(-1.7, 0, -0.4), footR=(1.4, 9.2, 3.0), toeL=(0, 10, 0), toeR=(58, 6, 0), curlL=0, curlR=48,
             tail=0, plumes=(0, 0), loose=0, calm=0)
BOTH = STAND.but(hips=(0, -0.4, 0), turn=(4, 6, 0), footL=(0, 0, 1.4), footR=(0, 0, -1.6), toeR=(0, -10, 0), curlR=0)
TIRED = BOTH.but(hips=(0.4, -2.2, 0.2), turn=(16, 8, 4), back=(4, 0, 2), head=(1.6, 34.6, 15.2), look=(24, 0, 8),
                 jaw=9, wingL=(0.86, 74, -12, 8, 0), wingR=(0.80, 68, -20, 8, 0), tail=-10, plumes=(-16, 6))
FLYING = STAND.but(all=(0, 7.0, 0), hips=(0, 0, 0), turn=(34, 0, 0), back=(-6, 0, 0), head=(0, 29.6, 19.0),
                   look=(6, 0, 0), wingL=(0.04, 6, 8, 4, 2), wingR=(0.04, 6, 8, 4, 2),
                   footL=(-1.2, 12.6, -18.4), footR=(1.2, 12.0, -18.6), toeL=(156, 0, 0), toeR=(156, 0, 0), curlL=16,
                   curlR=16, tail=14, plumes=(-46, -4), loose=1)
WOUND = BOTH.but(hips=(0.2, -2.4, -1.6), turn=(8, 16, 0), back=(-4, 6, 0), head=(0.4, 34.4, 4.6), look=(16, 0, 0),
                 wingL=(0.55, 70, 10, 0, 0), wingR=(0.55, 70, 10, 0, 0), footL=(0, 0, 4.6), footR=(0, 0, -3.0),
                 plumes=(10, 6))
STRUCK = WOUND.but(hips=(0.0, -3.6, 3.6), turn=(34, 0, 0), back=(16, 0, 0), head=(0.0, 21.6, 25.6), look=(24, 0, 0),
                   jaw=10, wingL=(0.20, 52, 30, -8, 4), wingR=(0.20, 52, 30, -8, 4), tail=16, plumes=(-24, 8))
SINGS = BOTH.but(hips=(0, 0.6, -0.4), turn=(-6, 0, 0), back=(-10, 0, 0), head=(0.0, 47.0, 7.4), look=(-26, 0, 0),
                 jaw=17,
                 wingL=(0.62, 62, -6, 14, 0), wingR=(0.62, 62, -6, 14, 0), plumes=(18, 12))
BREATH = SINGS.but(hips=(0, -0.8, -0.4), turn=(2, 0, 0), back=(4, 0, 0), head=(0.0, 39.0, 9.4), look=(20, 0, 0),
                   jaw=0,
                   wingL=(0.86, 78, 0, 4, 0), wingR=(0.86, 78, 0, 4, 0), plumes=(6, 4))
RAISED = BOTH.but(all=(0, 1.0, 0), hips=(0, 0.4, -0.8), turn=(-12, 0, 0), back=(-14, 0, 0), head=(0.0, 45.4, 6.4),
                  look=(4, 0, 0), jaw=0, wingL=(0.0, 24, 44, -8, 10), wingR=(0.0, 24, 44, -8, 10), toeL=(12, 6, 0),
                  toeR=(12, -6, 0), plumes=(16, 14))
SWEPT = RAISED.but(all=(0, 0, 0), hips=(0, -1.4, 1.0), turn=(16, 0, 0), back=(10, 0, 0), head=(0.0, 39.8, 14.2),
                   look=(16, 0, 0), jaw=12, wingL=(0.02, -46, -4, 34, 8), wingR=(0.02, -46, -4, 34, 8),
                   toeL=(0, 6, 0), toeR=(0, -6, 0), plumes=(-20, 10), tail=12)
MANTLED = BOTH.but(hips=(0, -2.8, 0.4), turn=(16, 0, 0), back=(10, 0, 0), head=(0.0, 31.0, 14.6), look=(30, 0, 0),
                   wingL=(0.0, -62, 6, 40, -2), wingR=(0.0, -62, 6, 40, -2), tail=10, plumes=(26, 16))
STABS = STRUCK.but(hips=(0.0, -2.4, 3.0), turn=(24, 0, 0), back=(14, 0, 0), head=(0.0, 27.0, 25.2), look=(14, 0, 0),
                   jaw=0, wingL=(0.0, 30, 34, -10, 6), wingR=(0.0, 30, 34, -10, 6), plumes=(-10, 14))
TURNS = BOTH.but(hips=(0.6, 0.0, 0.0), turn=(2, 26, -2), back=(-2, 10, 0), head=(6.4, 41.0, -0.4), look=(6, 118, 0),
                 wingL=(0.80, 78, -4, 0, 0), wingR=(0.92, 84, 0, 0, 0), plumes=(24, 0))
PLUCKS = TURNS.but(back=(-4, 16, 0), head=(6.6, 39.0, -6.0), look=(20, 152, 0), jaw=12, plumes=(34, 0))
SHAKES = TURNS.but(turn=(0, 8, 0), back=(-6, 0, 0), head=(1.0, 47.6, 6.0), look=(-22, 10, 0), jaw=8,
                   wingL=(0.30, 44, 8, 10, 0), wingR=(0.30, 44, 8, 10, 0), plumes=(10, 14))
GUARDED = BOTH.but(hips=(0, -3.2, -0.6), turn=(12, 0, 0), back=(8, 0, 0), head=(0.0, 31.0, 11.6), look=(22, 0, 0),
                   wingL=(0.22, -58, 4, 52, -10), wingR=(0.22, -58, 4, 52, -10), plumes=(8, 4))
REELED = BOTH.but(hips=(0.4, -0.6, -2.2), turn=(-14, 12, 4), back=(-14, 10, 4), head=(-3.4, 41.0, -2.4),
                  look=(-34, 30, 14), jaw=20, wingL=(0.34, 40, 20, 0, 6), wingR=(0.24, 50, 30, 0, 6),
                  footR=(0, 0, -5.0),
                  plumes=(-26, 10), tail=14)
SPUN = REELED.but(all=(0, 1.0, -2.0), hips=(1.0, -1.0, -3.0), turn=(-22, 34, 10), back=(-20, 26, 8),
                  head=(-6.4, 37.0, -8.6), look=(-60, 60, 20), wingL=(0.04, 10, 40, 0, 10),
                  wingR=(0.04, 40, 46, 0, 10),
                  footL=(0.4, 6.0, 5.0), toeL=(-20, 10, 0))
SWERVED = STAND.but(all=(8.0, 6.0, -2.0), hips=(0, 0, 0), turn=(4, -18, -18), back=(0, -8, -8), head=(6.0, 41.0, 8.0),
                    look=(6, 10, 6), wingL=(0.04, 14, 40, 0, 6), wingR=(0.14, 20, 8, 10, 6),
                    footL=(0.0, 5.0, -3.0), footR=(0.0, 6.0, -5.0), toeL=(50, 0, 0), toeR=(60, 0, 0), curlL=30,
                    curlR=30,
                    loose=0.6, plumes=(-20, 6))
CRIES = BOTH.but(hips=(0.0, 0.2, -1.6), turn=(-16, 0, 6), back=(-18, 0, 4), head=(-1.4, 46.0, -1.0),
                 look=(-58, 10, 10),
                 jaw=26, wingL=(0.02, 16, 42, 0, 10), wingR=(0.06, 24, 34, 0, 10), plumes=(-20, 16), tail=16)
SINKS = BOTH.but(hips=(0.0, -9.0, 0.0), turn=(4, 0, 2), back=(2, 0, 0), head=(0.6, 31.0, 10.4), look=(26, 6, 8),
                 jaw=4,
                 wingL=(0.44, 40, -16, 10, 0), wingR=(0.44, 40, -20, 10, 0), footL=(0.6, 0, 3.6),
                 footR=(-0.6, 0, 2.6),
                 calm=1, plumes=(-30, 14))
LIES = SINKS.but(hips=(0.0, -16.4, 0.0), turn=(12, 0, 0), back=(-6, 0, 0), head=(4.4, 17.6, 5.2), look=(26, 96, 0),
                 jaw=0,
                 wingL=(0.84, 74, -8, 6, 0), wingR=(0.90, 80, -6, 6, 0), footL=(0.8, 0, 1.0), footR=(-0.8, 0, 0.4),
                 plumes=(-52, 22), tail=16)


def breathing(deep, looks=1.0):
    """Her body goes up and down with her breath and her head does not; now and then it turns, in one move."""
    def life(v, turn, frame):
        b = math.sin(2 * turn)
        v["hips"] = v["hips"] + (0.25 * deep * math.sin(turn), 0.22 * deep * b, 0)
        v["back"] = v["back"] + (-1.6 * deep * b, 0, 0)
        for k, wing in enumerate(("wingL", "wingR")):
            v[wing] = v[wing] + (-0.02 * deep * (1 + b), 0, 1.6 * deep * math.sin(2 * turn - 0.6 + k), 0, 0)
        jerk = math.tanh(5 * math.sin(turn + 0.4)) * 11 + math.tanh(5 * math.sin(2 * turn + 1.3)) * 5
        v["look"] = v["look"] + (looks * 0.25 * jerk, looks * jerk, 0)
        v["head"] = v["head"] + (0.05 * looks * jerk, 0.25 * deep * math.sin(2 * turn - 1.2), 0)
        v["plumes"] = v["plumes"] + (3.0 * math.sin(turn), 2.0 * math.sin(2 * turn))
    return life


def beating(first, last, deep, long, rise=0.8):
    """Beats of her wings between two frames, `long` frames each: forward and down, and back with the tips behind."""
    def life(v, turn, frame):
        on = min(max((frame - first) / 6, 0), 1) * min(max((last - frame) / 6, 0), 1) * deep
        a = 2 * math.pi * (frame - first) / long
        for wing in ("wingL", "wingR"):
            v[wing] = v[wing] + (0.05 * on * (1 - math.cos(a)), -24 * on * math.sin(a), -20 * on * math.cos(a - 0.5),
                                 18 * on * math.sin(a - 0.9), 0)
        v["all"] = v["all"] + (0, rise * on * math.cos(a - 1.2), 0)
    return life


def singing(first, last):
    """Her throat and her beak go with the notes of her song."""
    def life(v, turn, frame):
        on = min(max((frame - first) / 6, 0), 1) * min(max((last - frame) / 8, 0), 1)
        a = 2 * math.pi * (frame - first) / 24
        v["head"] = v["head"] + (2.6 * on * math.sin(a / 2), 0.7 * on * math.sin(a), 0)
        v["look"] = v["look"] + (4 * on * math.sin(a), 10 * on * math.sin(a / 2), 6 * on * math.sin(a / 2))
        v["jaw"] = v["jaw"] + 6 * on * math.sin(a + 0.6)
        for wing in ("wingL", "wingR"):
            v[wing] = v[wing] + (0, 0, 5 * on * math.sin(a / 2 - 0.6), 0, 0)
    return life


def trembling(first, last, much):
    def life(v, turn, frame):
        on = min(max((frame - first) / 5, 0), 1) * min(max((last - frame) / 6, 0), 1) * much
        v["head"] = v["head"] + (0.35 * on * math.sin(frame * 2.7), 0.25 * on * math.cos(frame * 2.2), 0)
        v["look"] = v["look"] + (1.6 * on * math.sin(frame * 2.9), 1.8 * on * math.cos(frame * 2.3), 0)
        for k, wing in enumerate(("wingL", "wingR")):
            v[wing] = v[wing] + (0, 2.0 * on * math.sin(frame * 2.1 + k), 2.6 * on * math.cos(frame * 1.7 + k), 0, 0)
    return life


def both(*lives):
    def life(v, turn, frame):
        for one in lives:
            one(v, turn, frame)
    return life


FLY_FRAMES, FLY_SPEED = 24, 2.2             # a beat of her wings, and how far she goes a frame
BEAK_LANDS, SONG, SWEEPS, MANTLES, STAB, PLUCK, SHAKE = 25, (30, 86), (40, 60, 80), 24, 66, 30, 46
OPENS, SHE_LANDS = 34, 60

MOTIONS = {
    "stand": Motion([(0, STAND), (150, STAND)], loop=True, life=breathing(1.0)),
    "tired": Motion([(0, TIRED), (80, TIRED)], loop=True, life=breathing(2.0, 0.3)),
    "come": Motion([(0, FLYING.but(all=(26, 88, -70), turn=(58, -20, 0), wingL=(0.30, 40, 0, 0, 0),
                                   wingR=(0.30, 40, 0, 0, 0))),
                    (24, FLYING.but(all=(6, 30, -16), turn=(34, -16, 0)), "even"),
                    (OPENS, FLYING.but(all=(0, 17, -3), turn=(-14, -4, 0), back=(-10, 0, 0), head=(0, 40.0, 10.0),
                                       footL=(0.4, 3.0, 4.0), footR=(-0.4, 3.4, 2.4), toeL=(20, 6, 0),
                                       toeR=(20, -6, 0),
                                       curlL=20, curlR=20, wingL=(0, 4, 30, 14, 10), wingR=(0, 4, 30, 14, 10),
                                       plumes=(10, 14)), "soft"),
                    (SHE_LANDS, BOTH.but(hips=(0, -2.4, 0), head=(0, 38.0, 11.0), wingL=(0.0, 14, 34, 6, 8),
                                         wingR=(0.0, 14, 34, 6, 8), plumes=(-8, 10))),
                    (68, BOTH.but(hips=(0, -2.0, 0), head=(0, 39.0, 10.6), wingL=(0.0, 18, 40, 0, 8),
                                  wingR=(0.0, 18, 40, 0, 8), plumes=(8, 14))),
                    (90, BOTH), (112, STAND)], life=beating(26, 62, 0.8, 12, 0.7)),
    "fly": Motion([(0, FLYING), (FLY_FRAMES, FLYING)], loop=True, life=beating(-100, 1000, 1.0, FLY_FRAMES, 0.9)),
    "strike": Motion([(0, STAND), (13, WOUND), (20, WOUND.plus(hips=(0, -0.2, -0.3))), (BEAK_LANDS, STRUCK, "fast"),
                      (33, STRUCK.plus(hips=(0, -0.2, 0.0))), (44, BOTH), (60, STAND)]),
    "song": Motion([(0, STAND), (16, BREATH), (22, BREATH), (SONG[0], SINGS), (SONG[1], SINGS), (98, BOTH),
                    (112, STAND)], life=singing(*SONG)),
    "frost": Motion([(0, STAND), (18, BOTH), (32, RAISED), (SWEEPS[0], SWEPT, "fast"), (51, RAISED),
                     (SWEEPS[1], SWEPT, "fast"), (71, RAISED), (SWEEPS[2], SWEPT, "fast"),
                     (96, SWEPT.plus(hips=(0, -0.2, 0))), (110, BOTH), (124, STAND)], life=trembling(80, 100, 0.6)),
    "dream": Motion([(0, STAND), (10, BOTH), (MANTLES, MANTLED), (54, MANTLED.plus(hips=(0, -0.4, 0))),
                     (61, WOUND.but(wingL=(0.0, 10, 20, 10, 4), wingR=(0.0, 10, 20, 10, 4))), (STAB, STABS, "fast"),
                     (80, STABS), (98, BOTH), (112, STAND)], life=trembling(28, 56, 0.6)),
    "feather": Motion([(0, STAND), (16, TURNS), (PLUCK, PLUCKS), (36, PLUCKS.but(jaw=3)), (SHAKE, SHAKES),
                       (84, SHAKES), (98, BOTH), (112, STAND)], life=trembling(SHAKE, 66, 1.2)),
    "guard": Motion([(0, GUARDED), (60, GUARDED)], loop=True, life=breathing(0.7, 0.0)),
    "hit": Motion([(0, STAND), (5, REELED, "soft"), (10, REELED), (18, BOTH), (28, STAND)]),
    "great hit": Motion([(0, STAND), (6, SPUN, "soft"), (15, SPUN), (32, BOTH), (44, STAND)]),
    "dodge": Motion([(0, STAND), (7, SWERVED, "soft"), (14, SWERVED), (30, STAND)]),
    "fall": Motion([(0, TIRED), (14, CRIES, "soft"), (34, CRIES.but(calm=0.8)), (56, SINKS), (78, LIES),
                    (110, LIES)], life=both(trembling(10, 40, 1.4), beating(8, 40, 0.5, 10, 0.3))),
}


def crowned(motion):
    """In every motion the halo of her song goes round behind her head: a sixth of a turn, which brings a snow
    crystal back to itself, in about three seconds."""
    life, steps = motion.life, max(1, round((motion.frames - 1) / 90))

    def all_of_it(v, turn, frame):
        v["round"] = np.asarray(math.degrees(turn) / 6 * steps)
        if life:
            life(v, turn, frame)
    motion.life = all_of_it
    return motion


for _motion in MOTIONS.values():
    crowned(_motion)

FINE = (0.05, 150.0, 0.01)
MIDDLE = np.array([0.0, 24.0, 0.0])         # what she tumbles about
AHEAD = np.cross((1.0, 0.0, 0.0), NECK_WAY)


def standing(side, way):
    """The turn that takes a bone of her neck, at rest, to a way, with its left side to another."""
    way = unit(way)
    side = unit(side - way * (side @ way))
    return np.column_stack([side, way, np.cross(side, way)]) @ np.column_stack([(1.0, 0.0, 0.0), NECK_WAY, AHEAD]).T


def neck_turns(chest, start, goal, look):
    """{joint: its turn on its parent} for her neck and her head: from `start` on the chest to the head's place."""
    line = goal - start
    far, line = min(np.linalg.norm(line), 0.998 * NECK_LONG), unit(line)
    steps = [math.cos(2 * math.pi * (i + 0.5) / LINKS) for i in range(LINKS)]
    low, high = 0.0, 1.9
    for _ in range(24):                 # how deep the S is, so that it reaches just so far
        a = (low + high) / 2
        low, high = (a, high) if sum(math.cos(a * c) for c in steps) / LINKS * NECK_LONG > far else (low, a)
    side = chest[:, 0] + look[:, 0]
    side = side if np.linalg.norm(side) > 0.3 else chest[:, 0]
    side = unit(side - line * (side @ line))
    front, out, before = np.cross(side, line), {}, chest
    for i, c in enumerate(steps):
        share = (i + 0.5) / LINKS
        here = standing(chest[:, 0] * (1 - share) + look[:, 0] * share + 0.4 * side,
                        line * math.cos(low * c) + front * math.sin(low * c))
        out[f"neck{i + 1}"] = before.T @ here
        before = here
    out["head"] = before.T @ look
    return out


def stance(rig: Rig, v):
    """(turns, moved, sizes) of the rig's joints for the values of a pose."""
    whole = turned(*v["tumble"])
    look = turned(*v["look"])
    turns = {"base": whole, "pelvis": turned(*v["turn"]), "chest": turned(*v["back"]),
             "tail": turned(float(v["tail"]), 0, 0), "jaw": turned(float(v["jaw"]), 0, 0),
             "halo": part_of(look, 0.5) @ turned(0, 0, float(v["round"]))}
    for k in range(3):
        lean, apart = map(float, v["plumes"])
        turns[f"moon{k + 1}a"] = turned(lean, 0, -apart * (k - 1))
    moved = {"base": v["all"] + MIDDLE - whole @ MIDDLE, "pelvis": v["hips"]}
    world = rig.world({**turns, "base": np.eye(3)}, {"pelvis": v["hips"]})
    chest, at = world["chest"]
    start = at + chest @ (NECK - rig.at["chest"])
    turns.update(neck_turns(chest, start, v["head"], look))
    line = v["head"] - start
    place = start + unit(line) * min(np.linalg.norm(line), NECK_LONG)
    moved["halo"] = place + part_of(look, 0.5) @ (0.0, 0.8, -4.0) - rig.at["halo"]
    pelvis = world["pelvis"]
    for s, side in (("L", 1), ("R", -1)):
        flip = (side, 1, 1)
        start, loose = world["thigh" + s][1], float(v["loose"])
        rest = ANKLE * flip + v["foot" + s]
        goal = rest * (1 - loose) + (pelvis[1] + pelvis[0] @ (rest - rig.at["pelvis"])) * loose
        under = part_of(pelvis[0], loose)
        behind = under @ turned(0, v["toe" + s][1] * 0.6, 0) @ np.array([0.10 * side, 0.35, -1.0])
        thigh, shin, _ = limb_turns(start, goal, behind, (HIP * flip, KNEE * flip, ANKLE * flip))
        turns["thigh" + s] = pelvis[0].T @ thigh
        turns["shin" + s] = thigh.T @ shin
        turns["foot" + s] = shin.T @ under @ turned(*v["toe" + s])
        turns["toes" + s] = turned(float(v["curl" + s]), 0, 0)
        turns.update(WINGS.turns(side, *map(float, v["wing" + s])))
    halo = 1.0 - 0.996 * float(np.clip(v["calm"], 0, 1))
    return turns, moved, {"halo": (halo, halo, halo)}


PLAYER = Player(MOTIONS, stance, SPRINGS)
play, world_of, where = PLAYER.play, PLAYER.world_of, PLAYER.where
