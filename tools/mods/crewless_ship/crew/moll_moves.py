"""How Cinder Moll moves: boots wide apart, her gun over her shoulder, and very pleased with what she is about to do.

She faces +z, where the party is, and her left is +x; the gun is in her right hand, on -x. people.py says what the
values of a pose are; hers besides those: `bomb` 1 is the ball of powder in her left hand, and `out` 1 her hair of
flames when it has gone out. What her left hand does at the gun (its fuse, its stock) is worked out from where the gun is,
by on_it().
"""

import math

import numpy as np

from moll_body import BREECH, HAND, HANDLE, REACH, UP
from moll_shape import FRAME
from people import People, breathing, trembling, turned, unit      # noqa: I001  (it finds the folder of the next)
from bones import Motion, Pose, Spring

SPRINGS = [Spring("crest1", (0.0, 5.0, -1.6), stiff=0.20, slow=0.74, most=26.0),
           Spring("crest2", (0.0, 4.6, -1.6), stiff=0.17, slow=0.76, most=34.0),
           Spring("mane1", (0.0, 1.6, -4.4), stiff=0.20, slow=0.74, most=26.0),
           Spring("mane2", (0.0, 1.0, -4.6), stiff=0.17, slow=0.76, most=34.0),
           Spring("lantern", (0.0, -4.2, 0.0), stiff=0.12, slow=0.80, most=48.0, hangs=0.9),
           Spring("satchel", (0.0, -2.6, 0.0), stiff=0.24, slow=0.70, most=16.0, hangs=0.4),
           Spring("fuse", (0.0, -2.6, -1.6), stiff=0.22, slow=0.72, most=40.0)]
for _s, _side in (("L", 1), ("R", -1)):
    SPRINGS += [Spring("wave" + _s + "1", (3.6 * _side, 3.2, -2.6), stiff=0.20, slow=0.74, most=26.0),
                Spring("wave" + _s + "2", (3.2 * _side, 3.0, -2.8), stiff=0.17, slow=0.76, most=34.0)]
for _s in ("L", "R", "B"):
    SPRINGS += [Spring("tail" + _s + "1", (0.0, -4.6, 0.0), stiff=0.17, slow=0.74, most=44.0, hangs=0.55),
                Spring("tail" + _s + "2", (0.0, -4.4, 0.0), stiff=0.15, slow=0.75, most=40.0, hangs=0.4)]


def on_it(hand, aim, over, ahead, up, side=0.0):
    """A point of the gun when her right wrist is at `hand`, the barrel points `aim` and its upper side looks `over`:
    along the barrel, over her fist and to the gun's left."""
    y = unit(aim)
    z = unit(np.array(over, float) - y * (np.asarray(over, float) @ y))
    x = np.cross(-z, y)
    return np.asarray(hand, float) + y * (HANDLE[1] * HAND + ahead) + x * (HANDLE[2] * HAND) + z * up - x * side


def both_hands(pose, ahead=4.6, **more):
    """Her left hand under the stock."""
    v = pose.values
    at = on_it(v["handR"], v["aimR"], v["upR"], ahead, UP - 2.6)
    y, z = unit(v["aimR"]), unit(v["upR"])
    return pose.but(handL=at - z * 0.8 + np.cross(z, y) * 1.2 - y * 1.3, palm=z + 0.4 * np.cross(y, z),
                    bend=y * 0.9 + z * 0.3, poleL=(1.0, -0.9, 0.1), **more)


STAND = Pose(all=(0, 0, 0), tumble=(0, 0, 0), hips=(0.7, -0.5, 0.0), turn=(-2, 14, -3), back=(-3, -10, 5), head=(3, 2, -3),
             handR=(-6.6, 24.6, 4.4), poleR=(-1.0, -0.7, -0.4), aimR=(-0.42, 0.80, -0.55), upR=(0.0, 0.6, 0.8),
             handL=(6.4, 19.4, 0.4), poleL=(1.0, 0.1, -0.9), palm=(-1.0, 0.1, 0.1), bend=(-0.7, -0.5, 0.5),
             footL=(1.5, 0, 1.5), footR=(-1.3, 0, -1.0), toeL=(0, 20, 0), toeR=(0, -26, 0), loose=0, bomb=0, out=0)
TIRED = STAND.but(hips=(0.0, -2.2, 0.2), turn=(14, 8, 2), back=(24, -4, 3), head=(8, -4, 5),
                  handR=(-7.2, 16.2, 6.0), poleR=(-1.0, 0.1, -0.7), aimR=(-0.28, -0.80, 0.66), upR=(0.1, 0.6, 0.8),
                  handL=(4.6, 13.6, 5.0), poleL=(1.0, 0.5, -0.3), palm=(0.0, -1.0, -0.1), bend=(-0.2, -0.6, 0.4),
                  footL=(1.7, 0, 1.6), footR=(-1.6, 0, -1.4))

# --- a shot from the hip --------------------------------------------------------------------------
SWUNG = STAND.but(hips=(0.2, -1.2, -0.4), turn=(4, -26, 0), back=(4, -18, 0), head=(6, 0, 0),
                  handR=(-6.2, 20.8, 1.8), poleR=(-1.0, -0.1, -0.8), aimR=(0.05, 0.28, 1.0), upR=(0.0, 1.0, -0.1),
                  footL=(1.6, 0, 3.4), footR=(-1.8, 0, -2.2), toeR=(0, -34, 0))
AIMS = both_hands(SWUNG.but(hips=(0.2, -1.9, 0.6), back=(8, -16, 0), head=(12, 2, 6), handR=(-5.4, 21.0, 2.6),
                            aimR=(0.10, -0.02, 1.0)))
KICKED = both_hands(AIMS.but(hips=(0.1, -1.5, -1.8), turn=(-6, -24, 0), back=(-14, -16, 0), head=(-10, 2, 4),
                             handR=(-5.6, 23.4, -0.2), aimR=(0.08, 0.55, 1.0), upR=(0.0, 1.0, -0.5)))

# --- she lights the long fuse ---------------------------------------------------------------------
PLUCKS = STAND.but(hips=(0.2, -0.8, 0.0), turn=(2, -6, 0), back=(4, -6, -3), head=(10, 14, -10),
                   handR=(-4.8, 19.6, 5.0), poleR=(-1.0, -0.2, -0.6), aimR=(-0.42, 0.62, 0.66), upR=(0.3, 0.7, -0.6),
                   handL=(8.6, 30.0, 2.6), poleL=(1.0, -0.8, 0.0), palm=(-1.0, 0.0, 0.1), bend=(-0.7, 0.8, -0.1))


def at_the_fuse(pose, away=0.0):
    v = pose.values
    at = on_it(v["handR"], v["aimR"], v["upR"], BREECH - 3.2, UP + 1.2)
    return pose.but(handL=at + np.array([3.3 + away, 2.6 + 0.6 * away, 0.8]), palm=(-0.5, -0.8, 0.1), bend=(-1.0, -0.8, -0.3),
                    poleL=(1.0, 0.1, 0.1))


LIGHTS = at_the_fuse(PLUCKS.but(hips=(0.2, -1.4, 0.2), turn=(8, -4, 0), back=(14, -2, -2), head=(26, -14, 0)))
LAUGHS = PLUCKS.but(hips=(0.4, 0.0, -0.4), turn=(-6, 6, 0), back=(-18, 0, 0), head=(-20, 0, 0),
                    handR=(-9.4, 29.4, 2.0), poleR=(-1.0, -0.8, 0.0), aimR=(-0.25, 1.0, 0.05), upR=(0.0, 0.0, 1.0),
                    handL=(9.8, 25.4, 3.2), poleL=(1.0, -0.8, -0.2), palm=(0.0, 0.9, 0.5), bend=(0.4, 0.2, 0.4),
                    footL=(1.9, 0, 1.2), footR=(-1.9, 0, -0.8))

# --- and it goes off ------------------------------------------------------------------------------
BRACED = both_hands(SWUNG.but(hips=(0.0, -4.2, 0.2), turn=(16, -20, 0), back=(14, -12, 0), head=(6, 0, 0),
                              handR=(-5.0, 18.8, 3.4), aimR=(0.08, 0.10, 1.0),
                              footL=(2.4, 0, 4.6), footR=(-2.6, 0, -3.6), toeR=(0, -40, 0)))
THROWN = both_hands(BRACED.but(all=(0, 1.2, -5.0), hips=(0.0, -2.4, -2.2), turn=(-14, -16, 0), back=(-24, -8, 0),
                               head=(-18, 0, 0), handR=(-5.4, 24.6, -1.6), aimR=(0.05, 0.85, 1.0), upR=(0.0, 1.0, -0.8),
                               footL=(2.0, 1.4, 5.2), toeL=(-26, 14, 0)))
SLID = BRACED.but(all=(0, 0, -6.4), hips=(0.0, -3.4, -0.6), turn=(6, -14, 0), back=(8, -8, 0), head=(2, 0, 0),
                  handR=(-6.4, 20.6, 2.6), aimR=(0.0, 0.62, 1.0), handL=(9.6, 21.0, 1.6), poleL=(1.0, -0.4, -0.5),
                  palm=(0.0, -0.9, 0.4), bend=(0.4, 0.2, 0.2))

# --- a ball of powder over the heads of the party -------------------------------------------------
REACHED = STAND.but(hips=(0.2, -0.6, 0.0), turn=(0, 20, 0), back=(2, 14, 4), head=(12, 26, 4),
                    handL=(6.6, 16.6, -1.8), poleL=(1.0, 0.3, -0.7), palm=(-0.9, 0.3, 0.1), bend=(-0.1, -0.6, -0.4))
KINDLED = STAND.but(hips=(0.4, -0.3, 0.2), turn=(0, 4, 0), back=(0, 0, 2), head=(8, 22, -8), bomb=1,
                    handL=(9.0, 28.8, 3.4), poleL=(1.0, -0.8, 0.0), palm=(-0.9, 0.2, 0.2), bend=(-0.5, 0.7, 0.0))
WOUND = STAND.but(hips=(0.8, -1.4, -2.2), turn=(-8, 40, 4), back=(-14, 28, 6), head=(-4, -4, -4), bomb=1,
                  handL=(9.4, 27.4, -7.0), poleL=(1.0, -0.1, -0.6), palm=(0.2, 0.8, 0.6), bend=(0.0, 0.3, -0.9),
                  handR=(-6.8, 23.6, 6.4), aimR=(-0.55, 0.70, 0.45), upR=(0.0, 0.5, -0.8),
                  footL=(1.8, 0, -2.4), footR=(-1.6, 0, 2.6), toeL=(0, 34, 0), toeR=(0, -10, 0))
THREW = WOUND.but(bomb=0, hips=(-0.6, -1.8, 2.6), turn=(16, -34, -4), back=(20, -26, -4), head=(4, 4, 0),
                  handL=(1.8, 25.6, 9.6), poleL=(1.0, 0.1, 0.3), palm=(-0.2, -0.9, 0.2), bend=(-0.2, -0.3, 0.9),
                  handR=(-9.0, 21.0, -2.4), poleR=(-1.0, 0.0, -0.8), aimR=(-0.70, 0.62, -0.30), upR=(0.2, 0.6, 0.6),
                  toeL=(30, 22, 0))

# --- struck, on guard, and at her end -------------------------------------------------------------
GUARDED = STAND.but(hips=(0.0, -2.6, -0.6), turn=(12, 0, 0), back=(18, 0, 0), head=(4, 0, 0),
                    handR=(-4.6, 20.4, 6.6), poleR=(-1.0, -0.2, 0.0), aimR=(0.72, 0.72, 0.05), upR=(0.0, 0.05, 1.0),
                    handL=(4.6, 27.4, 6.4), poleL=(1.0, -0.6, 0.0), palm=(-0.2, -0.1, 1.0), bend=(-0.3, 0.8, 0.0),
                    footL=(1.8, 0, 1.6), footR=(-1.8, 0, -1.2))
REELED = STAND.but(hips=(0.6, -0.9, -2.4), turn=(-12, 14, 4), back=(-18, 16, 6), head=(-16, 22, 8),
                   handR=(-9.8, 24.4, 3.2), aimR=(-0.72, 0.62, 0.30), handL=(10.6, 24.6, 2.6), poleL=(1.0, -0.4, -0.2),
                   palm=(-0.1, 0.0, 1.0), bend=(0, 0.6, 0), toeL=(-10, 16, 0))
SPUN = REELED.but(all=(0, 1.0, -2.0), hips=(1.4, -1.0, -3.0), turn=(-14, 36, 10), back=(-22, 32, 10), head=(-18, 46, 14),
                  handR=(-7.0, 28.4, 6.0), aimR=(-0.40, 0.90, 0.20), handL=(9.4, 27.2, -5.0), footR=(-1.4, 2.2, -3.2),
                  toeR=(28, -20, 0))
SWERVED = STAND.but(all=(8.0, 2.6, -2.4), hips=(0, 0, 0), turn=(8, -30, -16), back=(8, -14, -10), head=(6, 0, 0),
                    handR=(-3.8, 23.4, 6.6), aimR=(-0.50, 0.85, 0.20), handL=(10.0, 21.6, -1.0), palm=(0.0, -0.8, 0.4),
                    loose=1, toeL=(30, 10, 0), toeR=(36, -10, 0))
FALLS_IN = STAND.but(all=(0, 90.0, 0), turn=(4, 0, 0), back=(4, 0, 0), head=(18, 0, 0), loose=1,
                     handR=(-9.6, 30.0, 1.0), poleR=(-1.0, -0.3, 0.0), aimR=(-0.35, 1.0, 0.10), upR=(0.0, 0.0, 1.0),
                     handL=(9.4, 29.6, 2.0), poleL=(1.0, -0.3, 0.0), palm=(0.0, -0.2, 1.0), bend=(0.2, 0.4, 0.0),
                     footL=(1.0, 1.6, 1.6), footR=(-1.0, 0.4, -0.6), toeL=(20, 6, 0), toeR=(24, -6, 0))
LANDS = STAND.but(hips=(0, -5.2, -0.4), turn=(26, 0, 0), back=(26, 0, 0), head=(-4, 0, 0),
                  handR=(-9.4, 17.4, 3.0), poleR=(-1.0, 0.0, -0.5), aimR=(-0.80, 0.30, 0.50), upR=(0.0, 1.0, 0.0),
                  handL=(4.8, 11.4, 6.6), poleL=(1.0, 0.2, -0.2), palm=(0.0, -1.0, 0.0), bend=(0, -0.3, 0.6),
                  footL=(2.0, 0, 1.8), footR=(-2.0, 0, -1.0))
BLOWS = both_hands(STAND.but(hips=(0.4, -0.2, 0.0), turn=(0, 4, 0), back=(2, 0, 0), head=(14, -10, 0),
                             handR=(-4.0, 17.4, 5.6), poleR=(-1.0, -0.1, -0.7), aimR=(0.08, 1.0, 0.16),
                             upR=(0.0, -0.1, 1.0)), ahead=3.2)

TOTTERS = REELED.but(hips=(0.4, -1.2, -1.4), turn=(-8, 0, 6), back=(-16, 0, 8), head=(-20, 8, 14), out=0.35,
                     handR=(-9.0, 21.0, 4.0), aimR=(-0.50, 0.10, 0.85), upR=(0.0, 1.0, 0.0), handL=(9.4, 26.6, 2.4))
SITS = STAND.but(hips=(0.0, -12.4, -4.4), turn=(-12, 4, 0), back=(6, 2, 0), head=(4, 0, 0), out=0.9,
                 handR=(-8.4, 8.0, 2.8), poleR=(-1.0, 0.4, -0.6), aimR=(-0.34, -0.22, 1.0), upR=(0.1, 1.0, 0.1),
                 handL=(7.6, 5.4, -5.6), poleL=(0.8, 0.4, -1.0), palm=(0.0, -1.0, 0.0), bend=(0.3, 0.2, -0.6),
                 footL=(1.4, 0.4, 4.4), footR=(-1.4, 0.4, 3.6), toeL=(-62, 22, 0), toeR=(-60, -20, 0))
SLUMPED = SITS.but(hips=(0.0, -12.9, -4.6), turn=(-2, 6, 0), back=(34, 4, 3), head=(44, 6, 6), out=1,
                   handR=(-8.0, 5.4, 4.6), handL=(6.2, 5.0, 1.2), bend=(0.1, 0.0, 0.4))

SHOT_AT, LIT_AT, BLAST_AT, THROWN_AT = 30, 34, 26, 40
LANDS_AT, SITS_AT = 20, 46

MOTIONS = {
    "stand": Motion([(0, STAND), (110, STAND)], loop=True, life=breathing(1.2, 0.5)),
    "tired": Motion([(0, TIRED), (56, TIRED)], loop=True, life=breathing(2.2, 0.2)),
    "come": Motion([(0, FALLS_IN), (LANDS_AT - 3, FALLS_IN.but(all=(0, 13, 0)), "even"), (LANDS_AT, LANDS, "even"),
                    (LANDS_AT + 6, LANDS.plus(hips=(0, -0.6, 0))), (44, BLOWS), (64, BLOWS.plus(head=(4, 0, 0))),
                    (78, LAUGHS), (92, LAUGHS.plus(back=(-3, 0, 0))), (118, STAND)], life=trembling(76, 96, 0.8)),
    "shoot": Motion([(0, STAND), (12, SWUNG), (22, AIMS), (SHOT_AT - 1, AIMS.plus(hips=(0, -0.1, 0.2))),
                     (SHOT_AT + 3, KICKED, "soft"), (40, KICKED), (60, STAND)]),
    "light": Motion([(0, STAND), (16, PLUCKS), (22, PLUCKS.plus(head=(0, 2, -2))), (LIT_AT, LIGHTS), (46, LIGHTS),
                     (60, LAUGHS), (84, LAUGHS.plus(back=(-3, 0, 0))), (106, STAND)], life=trembling(58, 88, 1.3)),
    "blast": Motion([(0, STAND), (14, BRACED), (BLAST_AT - 1, BRACED.plus(hips=(0, -0.5, 0.3))),
                     (BLAST_AT + 4, THROWN, "soft"), (BLAST_AT + 13, SLID, "fast"), (66, SLID.plus(hips=(0, -0.2, 0))),
                     (92, STAND)], life=trembling(4, BLAST_AT, 1.2)),
    "toss": Motion([(0, STAND), (10, REACHED), (12, REACHED.but(bomb=1), "even"), (20, KINDLED), (26, KINDLED),
                    (35, WOUND), (THROWN_AT, THREW.but(bomb=1), "fast"), (THROWN_AT + 1, THREW, "even"),
                    (52, THREW.plus(hips=(0, -0.3, 0.3))), (74, STAND)]),
    "guard": Motion([(0, GUARDED), (60, GUARDED)], loop=True, life=breathing(0.6, 0.2)),
    "hit": Motion([(0, STAND), (5, REELED, "soft"), (10, REELED), (26, STAND)]),
    "great hit": Motion([(0, STAND), (6, SPUN, "soft"), (15, SPUN), (42, STAND)]),
    "dodge": Motion([(0, STAND), (7, SWERVED, "soft"), (14, SWERVED), (28, STAND)]),
    "fall": Motion([(0, TIRED), (10, TOTTERS, "soft"), (30, TOTTERS.plus(back=(-4, 0, 4))), (SITS_AT, SITS, "fast"),
                    (54, SITS.plus(hips=(0, 0.5, 0))), (60, SITS), (84, SLUMPED), (110, SLUMPED)],
                   life=trembling(8, 34, 1.4)),
}
FINE = (0.05, 150.0, 0.01)
FLAMES = ("crest", "mane", "waveL", "waveR")


def flicker(motion):
    """In every motion her hair goes on burning."""
    life, rounds = motion.life, max(1, round((motion.frames - 1) / 26))

    def all_of_it(v, turn, frame):
        v["burn"] = np.asarray(turn * rounds)
        if life:
            life(v, turn, frame)
    motion.life = all_of_it
    return motion


for _motion in MOTIONS.values():
    flicker(_motion)


def besides(v, turns, moved, sizes):
    out, burn = float(np.clip(v["out"], 0, 1)), float(v["burn"])
    for k, name in enumerate(FLAMES):
        beat = 0.05 * math.sin(burn + 1.7 * k) + 0.03 * math.sin(2 * burn + 2.3 * k)
        long = (1 + beat) * (1 - 0.45 * out)
        wide = (1 - 0.5 * beat) * (1 - 0.35 * out)
        ways = {"crest": (wide, long, wide), "mane": (wide, wide, long)}.get(name, (long, long, wide))
        sizes[name + "1"] = ways
        sizes[name + "2"] = tuple(1 + 1.6 * (w - 1) if out == 0 else w for w in ways)
    low = float(np.clip((-4 - v["hips"][1]) / 8, 0, 1))         # her knees push the coat out, and the ground does
    for s, side in (("L", 1), ("R", -1)):
        turns[f"tail{s}1"] = turned(0, 0, (11 + 90 * low) * side)
    turns["tailB1"] = turned(100 * low, 0, 0)
    sizes["bomb"] = 1.0 if float(v["bomb"]) > 0.5 else 0.004


PLAYER = People(MOTIONS, lambda rig, v: FRAME.stance(rig, v, besides), SPRINGS)
play, world_of, where = PLAYER.play, PLAYER.world_of, PLAYER.where
