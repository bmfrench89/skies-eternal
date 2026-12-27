"""How a mist shade moves: it has no coil and no tail, only a neck that sways up out of its pool of mist.

A pose is as Kiri-orochi's (kiri_moves.py): where its head is, how it stands, and how far the line of its neck runs on
at each end. All its numbers are in his size; `size` is the shade's, and the part that everything hangs on has it.
"""

import math

import numpy as np

from bones import Motion, Player, Pose, Spring, turned, unit
from kiri_moves import NECK, laid, trembling
from shade_body import LONG, RINGS, SIZE, WISPS, middle, ring, wisp_way
from shade_shape import HEAD

SPRINGS = [s for k in range(len(WISPS)) for s in (
    Spring(f"wisp{k + 1}", tuple(wisp_way(k) * 6.5), stiff=0.20, slow=0.78, most=44.0),
    Spring(f"wispb{k + 1}", tuple(wisp_way(k) * 6.5), stiff=0.13, slow=0.82, most=60.0))]
# where its neck comes from, under the mist, and which way
FOOT, RISES = np.array([0.0, -14.0, -6.0]), np.array([0.0, 1.0, 0.10])


def neck_line(v):
    way, t = turned(*v["look"])[:, 2], NECK
    side = 16 * t ** 2 * (1 - t) ** 2 * v["side"]
    line = ((2 * t ** 3 - 3 * t ** 2 + 1) * v["head"] - (t ** 3 - 2 * t ** 2 + t) * way * v["bow"][1]
            + (-2 * t ** 3 + 3 * t ** 2) * FOOT - (t ** 3 - t ** 2) * unit(RISES) * v["bow"][0] + side)
    return np.vstack([line, FOOT, FOOT - unit(RISES) * 60.0]) + v["all"]


NOTHING = 0.004


def stance(rig, v):
    look = turned(*v["look"])
    at = laid(neck_line(v), RINGS, LONG)
    ways = [unit(w) for w in at[:-1] - at[1:]]
    fog = max(float(v["fog"]), NOTHING)
    turns = {"head": look, "jaw": turned(float(v["jaw"]), 0, 0), "fog": turned(0, float(v["drift"]), 0)}
    moved, sizes = {"head": at[0] - HEAD}, {"base": (float(v["size"]),) * 3, "fog": (fog, min(fog, 1.0), fog)}
    back = look[:, 1]
    for k, way in enumerate(ways):
        back = unit(back - way * (back @ way))          # no twist: its back is where its head's is
        turns[ring(k)] = np.column_stack([np.cross(back, way), back, way])
        moved[ring(k)] = (at[k] + at[k + 1]) / 2 - middle(k)
        wide = 1 + float(v["torn"]) * (0.10 + 0.9 * k / RINGS)      # it comes apart from below
        if v["torn"] > 0.01:
            sizes[ring(k)] = (wide, wide, 1.0)
    return turns, moved, sizes


# No head higher than 36: the neck fades away two thirds down, and that has to be in the mist.
STAND = Pose(all=(0, 0, 0), head=(0.0, 33.0, 9.0), look=(8, 0, 0), bow=(40, 42), side=(0, 0, 0), jaw=6, fog=1,
             drift=0, torn=0, size=SIZE)
TIRED = STAND.but(head=(2.0, 24.0, 13.0), look=(22, -6, 8), bow=(34, 30), jaw=18, torn=0.15)
DRAWN = STAND.but(head=(0.0, 36.0, 1.0), look=(2, 0, 0), bow=(40, 44), jaw=22)
LUNGED = STAND.but(head=(0.0, 15.0, 32.0), look=(8, 0, 0), bow=(60, 30), jaw=66)
BITTEN = LUNGED.but(head=(0.0, 13.0, 33.0), look=(16, 0, 0), jaw=6)
RISEN = STAND.but(head=(0.0, 36.0, 5.0), look=(-22, 0, 0), bow=(40, 26), jaw=16)
HUSHES = STAND.but(head=(0.0, 30.0, 19.0), look=(12, 0, 0), bow=(46, 30), jaw=40)
GUARDED = STAND.but(head=(0.0, 18.0, 8.0), look=(4, 0, 0), bow=(30, 24), jaw=0, fog=1.2)
REELED = STAND.but(head=(4.0, 32.0, 0.0), look=(-18, 18, 14), bow=(40, 30), jaw=30, torn=0.2)
WHIPPED = STAND.but(head=(-13.0, 27.0, 5.0), look=(-6, 46, 26), bow=(44, 34), jaw=42, torn=0.4)
SWAYED = STAND.but(head=(15.0, 25.0, 6.0), look=(4, -20, -18), bow=(40, 36), jaw=12)
CRIES = STAND.but(head=(1.0, 32.0, 2.0), look=(-56, 4, 6), bow=(40, 20), jaw=60, torn=0.3, fog=1.1)
SINKS = STAND.but(head=(2.0, 12.0, 10.0), look=(6, 8, 14), bow=(24, 20), jaw=24, torn=1.1, fog=1.3)
GONE = SINKS.but(all=(0, -20, 0), torn=1.8, fog=1.4)
BELOW = STAND.but(all=(0, -42, 0), look=(-50, 0, 0), bow=(40, 20), jaw=0, torn=0.8, fog=0.3)


def swaying(wide, deep=1.0):
    def life(v, turn, frame):
        v["drift"] = v["drift"] - 120.0 * turn / (2 * math.pi)
        a, b = math.sin(turn), math.sin(2 * turn + 0.8)
        v["head"] = v["head"] + (4.6 * wide * a, 1.0 * deep * b, 1.6 * deep * math.sin(2 * turn))
        v["look"] = v["look"] + (2.0 * deep * math.sin(2 * turn - 0.6), -4.0 * wide * a, -4.0 * wide * a)
        v["side"] = v["side"] + (-3.0 * wide * math.sin(turn + 0.9), 0, 0)
        v["jaw"] = v["jaw"] + 3.0 * deep * max(math.sin(3 * turn), 0)
    return life


still = swaying(0.0, 0.0)


def shaken(first, last, much):
    tremble = trembling(first, last, much)

    def life(v, turn, frame):
        still(v, turn, frame)
        v["frill"] = 0.0                # the shade has none
        tremble(v, turn, frame)
        del v["frill"]
    return life


IT_RISES = 24                   # how it comes
JAWS_SHUT = 23                  # its bite
HUSH_LEAVES = 30                # Hushing Mist

MOTIONS = {
    "stand": Motion([(0, STAND), (140, STAND)], loop=True, life=swaying(1.0)),
    "tired": Motion([(0, TIRED), (100, TIRED)], loop=True, life=swaying(0.5, 1.6)),
    "come": Motion([(0, BELOW), (6, BELOW), (IT_RISES, RISEN.but(torn=0.2, look=(-44, 0, 0)), "soft"),
                    (40, HUSHES.but(look=(6, 0, 0), jaw=58)), (54, HUSHES.but(jaw=50)), (72, STAND)],
                   life=shaken(36, 58, 1.4)),
    "strike": Motion([(0, STAND), (12, DRAWN), (17, DRAWN.plus(head=(0, 0.6, -1.4))), (JAWS_SHUT - 1, LUNGED, "fast"),
                      (JAWS_SHUT + 1, BITTEN), (30, BITTEN), (54, STAND)], life=still),
    "hush": Motion([(0, STAND), (20, RISEN), (HUSH_LEAVES, HUSHES, "soft"), (54, HUSHES.plus(head=(0, -1, 1))),
                    (74, STAND)], life=shaken(HUSH_LEAVES - 4, 58, 0.8)),
    "guard": Motion([(0, GUARDED), (60, GUARDED)], loop=True, life=swaying(0.3, 0.6)),
    "hit": Motion([(0, STAND), (5, REELED, "soft"), (10, REELED), (26, STAND)], life=still),
    "great hit": Motion([(0, STAND), (6, WHIPPED, "soft"), (14, WHIPPED), (40, STAND)], life=still),
    "dodge": Motion([(0, STAND), (7, SWAYED, "soft"), (14, SWAYED), (30, STAND)], life=still),
    "fall": Motion([(0, TIRED), (14, CRIES, "soft"), (30, CRIES.plus(torn=0.2)), (54, SINKS), (80, GONE), (90, GONE)],
                   life=shaken(10, 40, 1.6)),
}

FINE = (0.06, 170.0, 0.012)
PLAYER = Player(MOTIONS, stance, SPRINGS)
play, world_of, where = PLAYER.play, PLAYER.world_of, PLAYER.where
