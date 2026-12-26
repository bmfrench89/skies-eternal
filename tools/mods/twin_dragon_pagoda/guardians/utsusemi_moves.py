"""How Utsusemi moves: she floats, her sleeves say more than her hands, and her mirror goes where she wants it.

She faces +z, where the party is, and her left is +x. A hand is where its wrist is, `palm` the way it looks,
`bend` where its fingers go besides on along the arm. `turn` is how her hips lean and turn, `back` how her back bends
on from there, both in degrees: forward, to her left, to her right side; `head` is the way she looks. `spin`
turns all of her but the mirror, `all` moves her and the mirror. `mirror` is how far the mirror is from its
place behind her, `tilt` how it is turned, `size` how large she herself is: she comes out of it small. What
hangs from her follows on springs (bones.py), over a wave that goes through it all the time (`wave`, how strong).
"""

import math

import numpy as np

from bones import Motion, Player, Pose, Rig, Spring, about, hand_at_rest, limb_turns, part_of, turned, unit
from utsusemi_body import SCARF
from utsusemi_shape import ELBOW, SHOULDER, WRIST

SPRINGS = [                             # the robe before the hair that lies on it
    Spring("skirt1", (0.0, -4.6, 0.0), stiff=0.28, slow=0.68, most=9.0, hangs=0.4),
    Spring("skirt2", (0.0, -4.4, 0.0), stiff=0.24, slow=0.70, most=9.0, hangs=0.2),
    Spring("skirt3", (0.0, -4.0, 0.0), stiff=0.22, slow=0.70, most=12.0),
    Spring("train1", (0.0, -4.6, -1.4), stiff=0.26, slow=0.68, most=9.0, hangs=0.3),
    Spring("train2", (0.0, -4.4, -1.6), stiff=0.22, slow=0.70, most=10.0),
    Spring("train3", (0.0, -4.0, -3.0), stiff=0.20, slow=0.72, most=15.0),
    Spring("hair1", (0.0, -6.5, -1.2), stiff=0.16, slow=0.74, most=30.0, hangs=0.35, behind=("chest", -0.3)),
    Spring("hair2", (0.0, -6.5, -0.6), stiff=0.15, slow=0.74, most=26.0, hangs=0.25, behind=("train1", -0.9)),
    Spring("hair3", (0.0, -6.0, -2.0), stiff=0.14, slow=0.74, most=28.0, behind=("train2", -1.2)),
    Spring("cord", (0.0, -7.0, 1.2), stiff=0.14, slow=0.76, most=50.0, hangs=0.7),
]
for _s, _side in (("L", 1), ("R", -1)):
    SPRINGS += [Spring("sleeve" + _s, (0.0, -7.0, 0.0), stiff=0.16, slow=0.74, most=75.0, hangs=0.8),
                Spring("strand" + _s, (0.0, -6.0, 1.0), stiff=0.18, slow=0.72, most=34.0, hangs=0.6),
                Spring("tassel" + _s, (0.0, -8.0, 0.0), stiff=0.12, slow=0.78, most=80.0, hangs=1.0)]
    SPRINGS += [Spring(f"scarf{_k + 1}{_s}", (SCARF[_k + 1] - SCARF[_k]) * (_side, 1, 1), stiff=0.13, slow=0.76,
                       most=40.0) for _k in range(len(SCARF) - 2)]

STAND = Pose(all=(0, 0, 0), spin=0, hips=(0, 0, 0), turn=(1, -5, 0), back=(-2, 8, 1), head=(4, 0, -3), wave=1.0,
             handL=(8.0, 19.8, 5.6), poleL=(0.2, -0.5, 0), palmL=(-0.5, 0.9, 0.2), bendL=(-0.1, 0.1, 0.5),
             handR=(-5.4, 25.2, 6.6), poleR=(-0.2, -0.6, 0), palmR=(0.3, -0.1, 1.0), bendR=(0.1, 1.2, 0.0),
             mirror=(0, 0, 0), tilt=(0, 0, 0), size=1.0)
TIRED = STAND.but(hips=(0.0, -1.0, 0.4), turn=(9, 4, 2), back=(20, 4, 4), head=(20, 6, 7),
                  handL=(6.4, 16.4, 5.6), palmL=(-0.6, 0.1, -0.4), bendL=(0, -0.2, 0.2),
                  handR=(-0.4, 22.4, 5.0), poleR=(-0.3, -0.8, 0.3), palmR=(0.2, 0.0, -1.0), bendR=(0.8, 0.3, 0.0),
                  mirror=(0, -2.0, -1.0), tilt=(5, 0, 11))

# --- the ray: the mirror rises over her and looks down on the one she means ------------------------
GATHER = STAND.but(hips=(0, 0.6, -0.6), turn=(-2, 0, 0), back=(4, 0, 0), head=(14, 0, 0),
                   handL=(2.0, 22.4, 6.6), palmL=(-1.0, 0.2, 0.0), bendL=(0, 1.2, 0.2),
                   handR=(-2.0, 22.4, 6.6), palmR=(1.0, 0.2, 0.0), bendR=(0, 1.2, 0.2), mirror=(0, 2.0, -2.0),
                   tilt=(-6, 0, 0))
ALOFT = STAND.but(hips=(0, 2.4, -0.6), turn=(-6, 0, 0), back=(-12, 0, 0), head=(-12, 0, 0),
                  handL=(8.4, 33.0, 3.4), poleL=(0.6, -0.4, -0.2), palmL=(-0.5, 0.9, 0.4), bendL=(0.5, 0.2, 0.0),
                  handR=(-8.4, 33.0, 3.4), poleR=(-0.6, -0.4, -0.2), palmR=(0.5, 0.9, 0.4), bendR=(-0.5, 0.2, 0.0),
                  mirror=(0, 15.0, 3.0), tilt=(9, 0, 0))
SENT = ALOFT.but(hips=(0, 1.2, 1.4), turn=(6, 8, 0), back=(8, 10, 0), head=(8, 0, 0),
                 handR=(-3.0, 26.4, 10.0), poleR=(-0.6, -0.6, 0), palmR=(0.1, -0.5, 1.0), bendR=(0, 0.5, 0.5),
                 handL=(10.6, 26.4, -1.0), palmL=(0.0, 0.4, 1.0), bendL=(0.4, 0.4, 0.0),
                 mirror=(0, 14.0, 8.0), tilt=(16, 0, 0))

# --- the falling moon: she turns once like a dancer, and the mirror throws its splinters ------------
FOLDED = STAND.but(hips=(0, -0.8, 0), turn=(8, 26, 0), back=(14, 18, 0), head=(18, 10, 0),
                   handL=(-1.0, 20.0, 6.4), palmL=(-0.2, 0.2, -1.0), bendL=(-0.6, 0.0, 0.1),
                   handR=(-4.0, 24.0, 5.6), palmR=(0.2, 0.0, -1.0), bendR=(0.7, 0.4, 0.0), mirror=(0, 0.0, -3.0),
                   tilt=(0, -30, 0))
WHEEL = STAND.but(spin=250, hips=(0, 3.0, 0), turn=(-3, 0, 0), back=(-8, 0, 5), head=(-6, 0, 0),
                  handL=(12.6, 26.4, 1.0), poleL=(0, -0.2, -0.2), palmL=(0, 0.3, 1.0), bendL=(0.2, 0.4, 0),
                  handR=(-12.6, 24.4, 1.0), poleR=(0, -0.2, -0.2), palmR=(0, 0.3, 1.0), bendR=(-0.2, 0.4, 0),
                  mirror=(0, 11.0, -2.0), tilt=(0, 420, 0))
THROWN = WHEEL.but(spin=360, hips=(0, 2.0, 1.4), turn=(6, 0, 0), back=(6, 0, 0), head=(8, 0, 0),
                   handL=(8.2, 29.0, 6.8), palmL=(-0.1, -0.5, 1.0), bendL=(0.2, 0.4, 0.3),
                   handR=(-8.2, 29.0, 6.8), palmR=(0.1, -0.5, 1.0), bendR=(-0.2, 0.4, 0.3),
                   mirror=(0, 14.0, 6.0), tilt=(14, 720, 0))

# --- the glint: a look over her sleeve, and the mirror flashes beside her ---------------------------
VEILED = STAND.but(hips=(-0.6, 0.2, -0.4), turn=(0, -24, 0), back=(0, -20, 3), head=(8, 6, 4),
                   handL=(0.4, 28.4, 6.0), poleL=(0.5, -0.4, 0.6), palmL=(-0.1, 0.0, -1.0), bendL=(-0.9, 0.2, 0.0),
                   handR=(-5.6, 18.6, 4.0), palmR=(0.6, 0.3, -0.2), bendR=(0, -0.2, 0.2),
                   mirror=(14.0, -4.0, 5.0), tilt=(0, -30, 0))
BARED = VEILED.but(hips=(0.4, 0.4, 0.6), turn=(2, 12, 0), back=(2, 10, -2), head=(6, 0, -4),
                   handL=(10.4, 26.8, 4.4), poleL=(0.2, -0.5, 0), palmL=(0.2, 0.0, 1.0), bendL=(0.3, 0.7, 0.0),
                   mirror=(16.0, -3.0, 8.0), tilt=(0, 0, 0))

# --- moonlight: the mirror stands over her like the moon itself ------------------------------------
BATHED = STAND.but(hips=(0, 1.6, 0), turn=(-4, 0, 0), back=(-16, 0, 0), head=(-34, 0, 0),
                   handL=(6.6, 27.4, 7.4), poleL=(0.4, -0.7, 0), palmL=(-0.4, 1.0, 0.0), bendL=(0.1, 0.4, 0.4),
                   handR=(-6.6, 27.4, 7.4), poleR=(-0.4, -0.7, 0), palmR=(0.4, 1.0, 0.0), bendR=(-0.1, 0.4, 0.4),
                   mirror=(0, 21.0, 9.0), tilt=(84, 0, 0))

# --- struck, and at her end ------------------------------------------------------------------------
REELED = STAND.but(all=(0, 0, -2.4), hips=(0.4, 0.4, -1.4), turn=(-10, 12, 5), back=(-14, 16, 7), head=(-10, 24, 9),
                   handL=(10.4, 26.8, 3.4), palmL=(-0.2, 0.2, 1.0), bendL=(0.2, 0.8, 0),
                   handR=(-8.4, 27.6, 5.4), palmR=(0.3, 0.2, 1.0), bendR=(-0.1, 0.9, 0), mirror=(0, 0.6, -2.0),
                   tilt=(-9, 0, -7))
WHIRLED = REELED.but(all=(0, 0.6, -5.0), turn=(-14, 40, 8), back=(-18, 34, 10), head=(-14, 40, 12),
                     handL=(6.4, 29.6, -6.4), palmL=(0.6, 0.2, -0.6), handR=(-6.0, 26.0, 8.4),
                     mirror=(0, 1.4, -3.0), tilt=(-16, 50, -12))
SLIPPED = STAND.but(all=(9.0, 1.0, -3.0), turn=(0, -40, -10), back=(2, -34, -8), head=(4, 0, 0),
                    handL=(10.0, 27.4, -1.4), palmL=(0.4, 0, 1), bendL=(0.4, 0.5, 0),
                    handR=(-8.6, 24.0, 5.4), palmR=(0, 0, 1), bendR=(-0.4, 0.3, 0.2),
                    mirror=(-6.0, 0, 0), tilt=(0, -60, 0))
REACHING = STAND.but(hips=(0, 1.0, 0), turn=(-6, 0, 0), back=(-14, 10, 0), head=(-26, 16, 4),
                     handL=(6.8, 32.6, 3.6), poleL=(0.6, -0.5, 0), palmL=(-0.2, 0.4, 1.0), bendL=(0.0, 0.6, 0.2),
                     handR=(-3.4, 22.0, 6.0), palmR=(0.3, 0.2, -1.0), bendR=(0.6, 0.4, 0), mirror=(0, 5.0, -1.0),
                     tilt=(-4, 0, 0))

# --- in the glass of the mirror, small: before she comes, and when she has gone -------------------
WITHIN = STAND.but(all=(0, 78, 0), size=0.005, hips=(0, 15.4, -9.6), handL=(2.4, 21.0, 6.0), handR=(-2.4, 21.0, 6.0),
                   palmL=(-1.0, 0.0, 0.0), palmR=(1.0, 0.0, 0.0), back=(0, 0, 0), turn=(0, 0, 0), head=(20, 0, 0),
                   mirror=(0, 0, 0), wave=0.4)
OUT = WITHIN.but(all=(0, 2.0, 0), size=1.0, hips=(0, 3.0, 3.0), handL=(12.4, 27.4, 3.0), handR=(-12.4, 27.4, 3.0),
                 palmL=(0, 0.2, 1.0), palmR=(0, 0.2, 1.0), bendL=(0.2, 0.6, 0), bendR=(-0.2, 0.6, 0), turn=(4, 0, 0),
                 back=(-8, 0, 0), head=(-6, 0, 0), mirror=(0, -1.0, -3.0), wave=1.0)
DRAWN = REACHING.but(size=0.005, hips=(0, 15.4, -9.6), handL=(4.0, 30.0, 3.6), mirror=(0, 0.6, 0), tilt=(0, 0, 0))
EMPTY = DRAWN.but(all=(0, -20.4, 0), mirror=(0, 0, 0), tilt=(-6, 0, 5), wave=0.2)
FELLED = DRAWN.but(all=(0, -31.4, -7.0), mirror=(0, 0, 0), tilt=(-89, 0, 5), wave=0.0)
BOW = STAND.but(hips=(0, -0.6, 0.4), turn=(10, 0, 0), back=(26, 0, 0), head=(34, 0, 0), handL=(1.6, 21.0, 7.4),
                palmL=(-0.2, 0.2, -1.0), bendL=(-0.9, 0, 0), handR=(-1.6, 21.6, 7.0), palmR=(0.2, 0.2, -1.0),
                bendR=(0.9, 0, 0))


def floating(high=0.7, slow=1):
    def life(v, turn, frame):
        b = math.sin(slow * turn)
        v["hips"] = v["hips"] + (0.35 * math.sin(turn), high * b, 0)
        for k, hand in enumerate(("handL", "handR")):
            v[hand] = v[hand] + (0.35 * math.sin(turn), high * math.sin(slow * turn - 0.7), 0.3 * math.sin(turn + k))
        v["back"] = v["back"] + (-1.0 * b, 1.6 * math.sin(turn), 0)
        v["head"] = v["head"] + (1.0 * math.sin(slow * turn - 0.9), 2.4 * math.sin(turn - 0.8), 0)
        v["mirror"] = v["mirror"] + (0, 0.7 * high * math.sin(slow * turn - 1.6), 0)
        v["tilt"] = v["tilt"] + (0.8 * math.sin(turn - 1.0), 2.6 * math.sin(turn), 1.4 * math.sin(turn - 0.5))
    return life


RAY_LEAVES, SHARDS_LEAVE, GLINTS, MOON_FALLS = 40, 46, 26, 34

MOTIONS = {
    "stand": Motion([(0, STAND), (120, STAND)], loop=True, life=floating()),
    "tired": Motion([(0, TIRED), (90, TIRED)], loop=True, life=floating(0.5)),
    "come": Motion([(0, WITHIN), (26, WITHIN.but(all=(0, 2.0, 0)), "soft"), (40, WITHIN.but(all=(0, 2.0, 0))),
                    (62, OUT, "soft"), (74, OUT), (92, BOW), (102, BOW), (124, STAND)]),
    "ray": Motion([(0, STAND), (12, GATHER), (28, ALOFT), (36, ALOFT), (RAY_LEAVES, SENT, "fast"), (60, SENT),
                   (84, STAND)]),
    "shards": Motion([(0, STAND), (13, FOLDED), (36, WHEEL, "even"), (SHARDS_LEAVE, THROWN, "soft"), (72, THROWN),
                      (98, STAND.but(spin=360, tilt=(0, 720, 0)))]),
    "glint": Motion([(0, STAND), (16, VEILED), (22, VEILED), (GLINTS, BARED, "fast"), (46, BARED), (68, STAND)]),
    "moonlight": Motion([(0, STAND), (14, GATHER), (MOON_FALLS, BATHED), (76, BATHED), (102, STAND)]),
    "hit": Motion([(0, STAND), (5, REELED, "soft"), (10, REELED), (30, STAND)]),
    "great hit": Motion([(0, STAND), (6, WHIRLED, "soft"), (15, WHIRLED), (44, STAND)]),
    "dodge": Motion([(0, STAND), (7, SLIPPED, "soft"), (15, SLIPPED), (32, STAND)]),
    "fall": Motion([(0, TIRED), (18, REACHING), (36, REACHING), (56, DRAWN, "fast"), (62, DRAWN), (70, EMPTY, "fast"),
                    (74, EMPTY.plus(all=(0, 0.8, 0)), "soft"), (90, FELLED, "fast"), (110, FELLED)]),
}


def flowing(turns, v, phase):
    """The wave that goes down through her cloth and her hair."""
    much = float(v["wave"])
    for s, side in (("L", 1), ("R", -1)):
        for k in range(len(SCARF) - 2):
            a = much * (4 + 1.5 * k)
            turns[f"scarf{k + 1}{s}"] = turned(a * math.sin(2 * phase - 1.0 * k + 0.6 * side),
                                               0.6 * a * math.sin(phase - 0.9 * k),
                                               0.8 * a * math.sin(2 * phase - 1.1 * k + 1))
    for k in range(3):
        turns[f"hair{k + 1}"] = turned(much * 1.6 * math.sin(phase - 0.8 * k), 0,
                                       much * 1.8 * math.sin(phase - 0.8 * k + 1))
        turns[f"train{k + 1}"] = turned(much * 1.6 * math.sin(phase - 0.9 * k), 0,
                                        much * 2.2 * math.sin(phase - 0.9 * k + 2))
        turns[f"skirt{k + 1}"] = turned(much * 0.8 * math.sin(phase - 0.9 * k), 0,
                                        much * 1.8 * math.sin(phase - 0.9 * k + 2))


def stance(rig: Rig, v):
    """(turns, moved, sizes) of the rig's joints for the values of a pose."""
    spin = about((0, 1, 0), float(v["spin"]))
    turns = {"pelvis": spin @ turned(*v["turn"]), "mirror": turned(*v["tilt"])}
    moved = {"pelvis": v["all"] + spin @ v["hips"], "mirror": v["all"] + v["mirror"]}
    flowing(turns, v, float(v["phase"]))
    for name in ("waist", "chest"):
        turns[name] = turned(*(v["back"] / 2))
    world = rig.world(turns, moved)
    chest, _ = world["chest"]
    look = chest.T @ spin @ turned(*v["head"])
    turns["neck"] = part_of(look, 0.4)
    turns["head"] = turns["neck"].T @ look
    for s, side in (("L", 1), ("R", -1)):
        flip = (side, 1, 1)
        start = world["arm" + s][1]
        goal = spin @ v["hand" + s] + v["all"]
        # the bag of the sleeve hangs under the forearm when the elbow is on the outer side of it
        pole = side * np.cross(unit(goal - start), (0, -1, 0)) + spin @ v["pole" + s]
        arm, fore, way = limb_turns(start, goal, pole, (SHOULDER * flip, ELBOW * flip, WRIST * flip))
        turns["arm" + s] = chest.T @ arm
        turns["fore" + s] = arm.T @ fore
        palm = spin @ v["palm" + s]
        y = unit(way + spin @ v["bend" + s])
        z = -unit(palm - y * (palm @ y))
        turns["hand" + s] = fore.T @ (np.column_stack([np.cross(y, z), y, z]) @ hand_at_rest(ELBOW, WRIST, side).T)
    return turns, moved, {"pelvis": float(v["size"])}


def phased(motion):
    """Every motion has the wave in it: `phase` goes round once in it."""
    life = motion.life

    def both(v, turn, frame):
        v["phase"] = np.asarray(turn)
        if life:
            life(v, turn, frame)
    motion.life = both
    return motion


for _motion in MOTIONS.values():
    phased(_motion)
# Her cloth and hair hang on 60 joints of their own, which swing all the time: kept a little less fine than others.
FINE = (0.05, 150.0, 0.01)

PLAYER = Player(MOTIONS, stance, SPRINGS)
play, world_of, where = PLAYER.play, PLAYER.world_of, PLAYER.where
