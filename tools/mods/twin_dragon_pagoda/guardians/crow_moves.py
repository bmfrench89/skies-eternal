"""How a crow tengu moves: always on the wing, quick, its head never still.

The values are those of Hayate's poses (hayate_moves.py), with these beside them: `beat` is how strongly its
wings beat, `tail` how far its tail is lifted, `knuckles` the way its left fist looks. It has no foot on the ground
until it falls: its legs hang from its hips.
"""

import math

import numpy as np

from bones import Motion, Player, Pose, Rig, Spring, hand_at_rest, limb_turns, turned, unit
from crow_body import WINGS
from crow_shape import ANKLE, ELBOW, HIP, KNEE, SHOULDER, WRIST

SPRINGS = [
    Spring("scarf1", (0.0, -2.2, -1.7), stiff=0.15, slow=0.76, most=70.0, behind=("chest", -0.6)),
    Spring("scarf2", (0.0, -3.4, -1.6), stiff=0.12, slow=0.78, most=70.0),
    Spring("sash", (0.0, -3.0, 0.6), stiff=0.16, slow=0.74, most=70.0, hangs=0.6),
    Spring("ring", (0.0, -1.0, 0.0), stiff=0.25, slow=0.72, most=30.0, hangs=0.2),
]

BEAT = 12           # how many frames one beat of its wings takes
STAND = Pose(all=(0, 5.0, 0), tumble=(0, 0, 0), hips=(0, 0, 0), turn=(12, 8, 0), back=(2, -6, 0), head=(4, 0, 0),
             handR=(-4.6, 9.4, 3.0), poleR=(-1.0, -0.6, -0.4), staff=(-0.10, 1.0, 0.16), flat=(0.3, 0.0, 1.0),
             handL=(4.4, 8.6, 1.8), poleL=(1.0, -0.2, -0.6), knuckles=(0.2, -0.6, 0.8),
             footL=(0.1, 0.6, -0.3), footR=(-0.1, 0.0, 0.5), toeL=(18, 8, 0), toeR=(30, -8, 0),
             wingL=(0.14, 16, 6, 4, 0), wingR=(0.14, 16, 6, 4, 0), beat=1.0, tail=0)
TIRED = STAND.but(all=(0, 3.4, 0), turn=(24, 6, 3), back=(18, -4, 3), head=(16, 0, 8),
                  handR=(-4.4, 7.6, 3.2), staff=(-0.30, 0.90, 0.40), handL=(3.0, 7.4, 2.0), beat=0.8,
                  wingL=(0.24, 22, -4, 8, -6), wingR=(0.24, 22, -8, 8, -6))
FLYING = STAND.but(all=(0, 5.4, 0), turn=(58, 0, 0), back=(-20, 0, 0), head=(4, 0, 0),
                   handR=(-4.8, 8.6, -1.0), poleR=(-1.0, 0.4, -0.4), staff=(-0.2, 0.3, 1.0), flat=(0, 1.0, 0),
                   handL=(4.6, 8.8, -1.4), poleL=(1.0, 0.4, -0.4), knuckles=(0, 0, 1.0),
                   footL=(0.0, 0.2, -0.8), footR=(0.0, 0.2, -0.8), toeL=(60, 4, 0), toeR=(60, -4, 0),
                   wingL=(0.06, 14, 8, 6, 2), wingR=(0.06, 14, 8, 6, 2), beat=1.3, tail=-24)
WOUND = STAND.but(all=(0, 6.6, -1.0), turn=(-4, -30, 0), back=(-6, -26, 0), head=(6, 0, 0),
                  handR=(-4.4, 14.6, -2.4), poleR=(-1.0, 0.0, 0.0), staff=(-0.2, 0.7, -0.9), flat=(1.0, 0.0, 0.3),
                  handL=(2.4, 11.0, 4.0), knuckles=(0.1, 0.8, 0.6), wingL=(0.05, 24, 20, 0, 4),
                  wingR=(0.05, 24, 20, 0, 4))
STRUCK = STAND.but(all=(0, 3.6, 2.4), turn=(34, 24, 0), back=(18, 22, 0), head=(-6, 0, 0),
                   handR=(1.6, 7.8, 5.4), poleR=(-1.0, 0.0, 0.0), staff=(0.5, -0.3, 1.0), flat=(-1.0, 0.0, 0.4),
                   handL=(4.8, 10.6, -2.0), knuckles=(0.3, 0.6, -0.8), toeL=(46, 6, 0), toeR=(50, -6, 0),
                   wingL=(0.10, 30, 24, 0, 2), wingR=(0.10, 30, 24, 0, 2), tail=20)
DRAWN = STAND.but(all=(0, 7.4, -1.2), turn=(-12, 0, 0), back=(-16, 0, 0), head=(12, 0, 0),
                  handR=(-4.8, 13.6, 0.4), staff=(-0.5, 1.0, -0.2), handL=(4.8, 13.4, 0.4), knuckles=(0.2, 1.0, 0.2),
                  wingL=(0.0, 48, 22, -10, 8), wingR=(0.0, 48, 22, -10, 8), beat=0.0, tail=16)
LOOSED = STAND.but(all=(0, 6.2, 1.6), turn=(24, 0, 0), back=(14, 0, 0), head=(-10, 0, 0),
                   handR=(-4.4, 9.0, 2.6), staff=(-0.6, 0.8, 0.2), handL=(4.4, 9.0, 2.6), knuckles=(0.2, -0.3, 1.0),
                   wingL=(0.02, -44, 4, 34, 8), wingR=(0.02, -44, 4, 34, 8), beat=0.0, tail=-18)
GUARDED = STAND.but(all=(0, 4.4, -0.6), turn=(14, 0, 0), back=(14, 0, 0), head=(4, 0, 0),
                    handR=(-1.6, 11.4, 3.9), staff=(0.75, 0.8, 0.0), flat=(0, 0, 1.0), handL=(2.0, 9.6, 3.9),
                    knuckles=(0.0, 0.8, 0.6), poleL=(1.0, -0.4, 0.0), wingL=(0.30, -46, 6, 44, 0),
                    wingR=(0.30, -46, 6, 44, 0), beat=0.35)
REELED = STAND.but(all=(0, 5.6, -2.8), turn=(-22, 10, 6), back=(-18, 12, 8), head=(-16, 18, 10),
                   handR=(-5.0, 12.8, 1.0), staff=(-0.8, 0.8, 0.4), handL=(5.2, 12.8, 0.6), knuckles=(0.2, 0.9, 0.4),
                   footL=(0.3, 0.8, 1.6), footR=(-0.3, 0.5, 1.8), wingL=(0.10, 6, 30, 10, 6),
                   wingR=(0.10, 26, 34, 0, 6))
TUMBLED = REELED.but(all=(0, 6.2, -4.0), tumble=(-150, 40, 0))
SWERVED = STAND.but(all=(6.8, 7.6, -1.6), turn=(10, -20, -34), back=(4, -8, -10), head=(4, 0, 18),
                    wingL=(0.10, 8, 40, 0, 4), wingR=(0.30, 20, -10, 10, 0))
SAGS = REELED.but(all=(0, 5.0, -1.0), turn=(20, 0, -8), back=(20, 0, -6), head=(30, 10, -14),
                  handR=(-4.2, 6.6, 1.6), staff=(-0.6, -0.7, 0.3), handL=(4.0, 6.4, 1.4), knuckles=(0, -1.0, 0.2),
                  wingL=(0.2, 14, 44, 0, 10), wingR=(0.2, 14, 40, 0, 10), beat=0.0)
LIES = SAGS.but(all=(0, -4.4, 0.6), turn=(82, 0, -4), back=(6, 0, 0), head=(-20, 30, 0),
                handR=(-5.2, 13.2, 1.4), poleR=(-1.0, 0.0, -0.4), staff=(-0.7, 0.05, 0.6), flat=(0, 1, 0),
                handL=(5.0, 12.8, 1.2), poleL=(1.0, 0.0, -0.4), knuckles=(0.2, 0.2, 1.0),
                footL=(0.4, 0.0, -0.6), footR=(-0.4, 0.4, -0.8), toeL=(70, 10, 0), toeR=(70, -10, 0),
                wingL=(0.10, 6, -16, 0, 6), wingR=(0.16, 6, -20, 0, 6), tail=-10)


def alive(rise=0.7, look=1.0):
    """It is held up by its wings, and looks about as a bird does: in jerks."""
    def life(v, turn, frame):
        a = 2 * math.pi * frame / BEAT
        on = float(v["beat"])
        for wing in ("wingL", "wingR"):
            v[wing] = v[wing] + (0.06 * on * (1 - math.cos(a)), -28 * on * math.sin(a), -16 * on * math.cos(a - 0.5),
                                 20 * on * math.sin(a - 0.9), 0)
        v["all"] = v["all"] + (0.5 * rise * math.sin(turn), rise * on * 0.6 * math.cos(a - 1.2)
                               + 0.6 * rise * math.sin(2 * turn), 0)
        v["tail"] = v["tail"] + 7 * on * math.cos(a - 0.8)
        jerk = math.tanh(3 * math.sin(2 * turn + 0.5)) * 9 + math.tanh(4 * math.sin(3 * turn)) * 6
        v["head"] = v["head"] + (0, look * jerk, look * 0.5 * jerk)
        for k, foot in enumerate(("footL", "footR")):
            v[foot] = v[foot] + (0, 0, 0.35 * on * math.sin(a / 2 * 2 + 2 * k))
    return life


ROD_LANDS, DART_LEAVES, FLY_FRAMES, FLY_SPEED = 20, 22, 24, 2.4

MOTIONS = {
    "stand": Motion([(0, STAND), (72, STAND)], loop=True, life=alive()),
    "tired": Motion([(0, TIRED), (72, TIRED)], loop=True, life=alive(1.0, 0.4)),
    "come": Motion([(0, FLYING.but(all=(-24, 92, -58), turn=(86, 20, 0), wingL=(0.7, 30, 0, 0, 0),
                                   wingR=(0.7, 30, 0, 0, 0),
                                   beat=0.0)),
                    (20, FLYING.but(all=(-4, 9, -6), turn=(60, 20, 0), wingL=(0.4, 24, 6, 0, 0),
                                    wingR=(0.4, 24, 6, 0, 0),
                                    beat=0.0), "even"),
                    (28, DRAWN.but(all=(0, 6.0, 1.0), wingL=(0, 6, 24, 20, 8), wingR=(0, 6, 24, 20, 8)), "soft"),
                    (48, STAND)], life=alive()),
    "fly": Motion([(0, FLYING), (FLY_FRAMES, FLYING)], loop=True, life=alive(0.8, 0.2)),
    "strike": Motion([(0, STAND), (11, WOUND), (15, WOUND), (ROD_LANDS, STRUCK, "fast"), (28, STRUCK), (48, STAND)],
                     life=alive(0.5, 0.0)),
    "dart": Motion([(0, STAND), (12, DRAWN), (18, DRAWN.plus(all=(0, 0.4, -0.2))), (DART_LEAVES, LOOSED, "fast"),
                    (34, LOOSED), (56, STAND)], life=alive(0.5, 0.0)),
    "guard": Motion([(0, GUARDED), (48, GUARDED)], loop=True, life=alive(0.4, 0.2)),
    "hit": Motion([(0, STAND), (4, REELED, "soft"), (9, REELED), (24, STAND)], life=alive(0.5, 0.0)),
    "great hit": Motion([(0, STAND), (4, REELED, "soft"), (12, TUMBLED, "even"),
                         (20, REELED.but(tumble=(-360, 0, 0)), "even"), (38, STAND.but(tumble=(-360, 0, 0)))],
                        life=alive(0.5, 0.0)),
    "dodge": Motion([(0, STAND), (6, SWERVED, "soft"), (11, SWERVED), (24, STAND)], life=alive(0.5, 0.0)),
    "fall": Motion([(0, TIRED), (6, REELED, "soft"), (20, SAGS), (30, LIES.plus(all=(0, 0.8, 0)), "fast"), (34, LIES),
                    (60, LIES)], life=alive(0.3, 0.0)),
}

MIDDLE = np.array([0.0, 10.0, 0.0])         # what it tumbles about


def stance(rig: Rig, v):
    """(turns, moved, sizes) of the rig's joints for the values of a pose."""
    whole = turned(*v["tumble"])
    turns = {"base": whole, "pelvis": turned(*v["turn"]), "tail": turned(float(v["tail"]), 0, 0)}
    moved = {"base": v["all"] + MIDDLE - whole @ MIDDLE, "pelvis": v["hips"]}
    for name in ("waist", "chest"):
        turns[name] = turned(*(v["back"] / 2))
    world = rig.world({**turns, "base": np.eye(3)}, {"pelvis": v["hips"]})
    chest, _ = world["chest"]
    turns["head"] = chest.T @ turned(*v["head"])
    pelvis = world["pelvis"]
    for s, side in (("L", 1), ("R", -1)):
        flip = (side, 1, 1)
        start = world["arm" + s][1]
        arm, fore, way = limb_turns(start, v["hand" + s], v["pole" + s],
                                    (SHOULDER * flip, ELBOW * flip, WRIST * flip))
        turns["arm" + s] = chest.T @ arm
        turns["fore" + s] = arm.T @ fore
        if side < 0:                    # the staff goes out on the thumb's side
            thumb = unit(v["staff"])
            y = unit(way - thumb * (way @ thumb))
            hand = np.column_stack([-thumb, y, np.cross(-thumb, y)])
        else:                           # the other fist: where its knuckles look
            y = unit(way + 0.6 * v["knuckles"])
            x = unit(np.array([0.2, 0.9, 0.0]) - y * (np.array([0.2, 0.9, 0.0]) @ y))
            hand = np.column_stack([x, y, np.cross(x, y)])
        turns["hand" + s] = fore.T @ (hand @ hand_at_rest(ELBOW, WRIST, side).T)
        start = world["thigh" + s][1]
        rest = ANKLE * flip + v["foot" + s]
        goal = pelvis[1] + pelvis[0] @ (rest - rig.at["pelvis"])
        ahead = pelvis[0] @ np.array([0.2 * side, 0.12, 1.0])
        thigh, shin, _ = limb_turns(start, goal, ahead, (HIP * flip, KNEE * flip, ANKLE * flip))
        turns["thigh" + s] = pelvis[0].T @ thigh
        turns["shin" + s] = thigh.T @ shin
        turns["foot" + s] = shin.T @ pelvis[0] @ turned(*v["toe" + s])
        turns.update(WINGS.turns(side, *map(float, v["wing" + s])))
    return turns, moved, {}


PLAYER = Player(MOTIONS, stance, SPRINGS)
play, world_of, where = PLAYER.play, PLAYER.world_of, PLAYER.where
