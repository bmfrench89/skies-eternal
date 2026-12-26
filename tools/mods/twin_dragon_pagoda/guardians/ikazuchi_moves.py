"""How Ikazuchi moves: poses that say where his hands, his feet and his club are, and motions made of them.

He faces +z, where the party is, and his left is +x; his club is in his right hand, on -x. A hand is where its
wrist is, `club` the way the club points, `palm` the way his open left palm looks. `turn` is how his hips
lean and turn, `back` how his back bends on from there, both in degrees: forward, to his left, to his right side.
`head` is the way he looks, whatever his back does. A foot is how far it stands from where it is at rest.
"""

import math

import numpy as np

from bones import Motion, Pose, Rig, Spring, about, follow, part_of, reach, turned, unit
from ikazuchi_body import rest_hand
from ikazuchi_shape import ANKLE, ELBOW, HIP, KNEE, SHOULDER, WRIST

SPRINGS = [
    Spring("ring", (0.0, 11.0, -1.0), stiff=0.30, slow=0.66, most=16.0),
    Spring("maneL", (6.0, 2.0, -2.0), stiff=0.20, slow=0.74, most=26.0),
    Spring("maneR", (-6.0, 2.0, -2.0), stiff=0.20, slow=0.74, most=26.0),
    Spring("maneB", (0.0, 3.0, -7.0), stiff=0.20, slow=0.74, most=26.0),
    Spring("beard", (0.0, -4.0, 2.0), stiff=0.24, slow=0.72, most=30.0),
    Spring("flapF", (0.0, -6.0, 1.0), stiff=0.12, slow=0.76, heavy=0.10, most=62.0),
    Spring("flapB", (0.0, -6.0, -1.0), stiff=0.12, slow=0.76, heavy=0.10, most=62.0),
    Spring("tails", (0.8, -5.0, 1.0), stiff=0.12, slow=0.76, heavy=0.10, most=62.0),
]

STAND = Pose(hips=(0.3, -0.9, 0.0), turn=(4, 8, 0), back=(10, -4, 0), head=(6, 0, 0), jaw=3,
             handR=(-9.4, 16.6, 5.4), poleR=(-1.0, -0.6, -0.5), club=(-0.42, 0.78, -0.46),
             handL=(13.0, 11.6, 4.6), poleL=(1.0, -0.1, -0.8), palm=(-0.6, -0.5, 0.2), bend=(0, 0, 0.3),
             footL=(1.2, 0, 1.6), footR=(-1.6, 0, -1.2), toeL=(0, 14, 0), toeR=(0, -26, 0))
TIRED = STAND.but(hips=(0.0, -1.9, 0.6), turn=(14, 0, 0), back=(26, -6, 3), head=(18, -4, 5), jaw=15,
                  handR=(-9.6, 11.6, 8.4), poleR=(-1.0, 0.1, -0.6), club=(-0.28, -0.50, 0.82),
                  handL=(7.6, 10.8, 6.0), poleL=(1.0, 0.3, -0.2), palm=(-0.2, -1.0, 0.0), bend=(-0.2, -0.5, 0.4))

# --- the club -------------------------------------------------------------------------------------
WOUND = STAND.but(hips=(-0.8, -1.6, -2.0), turn=(-4, -30, 0), back=(-6, -30, 4), head=(6, 4, 0), jaw=10,
                  handR=(-10.0, 27.0, -4.0), poleR=(-1.0, -0.2, -0.3), club=(-0.35, 0.70, -0.80),
                  handL=(7.5, 20.0, 9.5), poleL=(1.0, -0.6, 0.0), palm=(0.1, 0.0, 1.0), bend=(0, 0.7, 0),
                  footL=(1.2, 0, 2.6), footR=(-1.6, 0, -2.4))
OVER = WOUND.but(hips=(0.0, -0.6, 1.0), turn=(8, 0, 0), back=(4, 2, 0), jaw=22, handR=(-5.0, 31.0, 6.0),
                 club=(-0.10, 1.0, 0.15), handL=(12.0, 16.0, 3.0), palm=(-0.4, -0.8, 0.2), bend=(0, 0, 0))
STRUCK = OVER.but(hips=(0.6, -2.6, 3.4), turn=(20, 24, 0), back=(26, 22, -4), head=(16, 4, 0), jaw=26,
                  handR=(-1.6, 11.4, 14.6), poleR=(-1.0, 0.3, -0.2), club=(0.10, -0.36, 0.93),
                  handL=(13.0, 14.0, -4.0), poleL=(0.8, 0.2, -1.0), palm=(-0.4, -0.2, -0.8), bend=(0.3, 0, -0.6),
                  footL=(1.6, 0, 5.4), footR=(-1.8, 0.0, -3.0), toeR=(16, -26, 0))

# --- up on the drums' beat: the stamps of a wrestler before his bout ------------------------------
SQUAT = STAND.but(hips=(0.0, -3.4, 0.0), turn=(8, 0, 0), back=(14, 0, 0), head=(8, 0, 0), jaw=4,
                  handR=(-11.4, 13.0, 7.0), club=(-0.62, 0.72, 0.30), handL=(11.8, 12.4, 7.0), palm=(-0.7, -0.6, 0.0),
                  footL=(3.6, 0, 0.6), footR=(-3.6, 0, 0.6), toeL=(0, 34, 0), toeR=(0, -34, 0))
LEFT_UP = SQUAT.but(hips=(-3.6, -1.2, 0.0), turn=(2, 0, 22), back=(4, 0, 6), head=(2, 0, 8), jaw=10,
                    handL=(14.0, 24.0, 5.0), palm=(-0.3, 0.0, 1.0), bend=(0, 0.8, 0), handR=(-14.6, 15.0, 5.0),
                    club=(-0.72, 0.62, 0.30), footL=(7.6, 7.4, 2.4), toeL=(-16, 40, 34))
RIGHT_UP = SQUAT.but(hips=(3.6, -1.2, 0.0), turn=(2, 0, -22), back=(4, 0, -6), head=(2, 0, -8), jaw=10,
                     handL=(14.6, 15.0, 5.0), palm=(-0.4, -0.5, 0.7), handR=(-13.0, 25.0, 4.0),
                     club=(-0.45, 0.86, 0.22), footR=(-7.6, 7.4, 2.4), toeR=(-16, -40, -34))
CALLING = SQUAT.but(hips=(0.0, -2.0, -0.4), turn=(-6, 0, 0), back=(-20, 0, 0), head=(-34, 0, 0), jaw=34,
                    handR=(-13.4, 27.4, 3.0), poleR=(-0.8, -0.9, -0.2), club=(-0.44, 0.88, 0.14),
                    handL=(13.4, 27.4, 3.0), poleL=(0.8, -0.9, -0.2), palm=(-0.8, 0.3, 0.4), bend=(0.2, 0.8, 0))

# --- thunder: the club up to the sky, and down ----------------------------------------------------
RAISED = STAND.but(hips=(0.0, 0.3, -0.6), turn=(-6, -8, 0), back=(-14, -8, 0), head=(-26, 0, 0), jaw=24,
                   handR=(-8.8, 34.0, 2.6), poleR=(-1.0, -0.2, 0.3), club=(0.10, 1.0, 0.06),
                   handL=(12.6, 14.0, 6.0), palm=(0.0, 0.2, 1.0), bend=(0.1, 0.2, 0.3), footL=(1.6, 0, 2.6))
SLAM = STRUCK.but(hips=(0.4, -4.0, 4.0), turn=(30, 12, 0), back=(34, 10, 0), head=(10, 0, 0), jaw=36,
                  handR=(-2.4, 6.8, 14.2), club=(0.05, -0.24, 0.97), footL=(2.6, 0, 6.4), footR=(-2.6, 0, -4.2))
LEAPT = OVER.but(hips=(0.0, 13.0, 1.0), turn=(-4, 0, 0), back=(-20, 0, 0), head=(16, 0, 0), jaw=30,
                 handR=(-4.0, 47.0, -2.0), club=(0.0, 0.62, -0.78), handL=(3.6, 46.0, 0.0), poleL=(1.0, -0.2, 0.3),
                 palm=(-1.0, 0.0, 0.0), bend=(0, 0, 0), footL=(1.0, 14.0, -2.0), footR=(-1.0, 16.5, -4.0),
                 toeL=(34, 10, 0), toeR=(44, -10, 0))
CROUCH = SQUAT.but(hips=(0.0, -4.6, -0.6), turn=(18, 0, 0), back=(26, 0, 0), head=(12, 0, 0),
                   handR=(-9.0, 9.0, 9.0), club=(-0.55, 0.60, 0.58), handL=(9.4, 7.4, 9.0), palm=(-0.2, -1.0, 0.1))

# --- a drum struck with the open hand -------------------------------------------------------------
REACHED = STAND.but(hips=(0.4, -1.0, 1.0), turn=(6, -22, 0), back=(8, -26, 0), head=(6, 0, 0), jaw=8,
                    handL=(5.0, 19.0, 14.6), poleL=(1.0, -0.8, 0.0), palm=(-0.4, 0.0, -1.0), bend=(-0.4, 0.8, 0.2),
                    footL=(1.2, 0, 3.0))
SLAPPED = STAND.but(hips=(-0.4, -1.6, -1.0), turn=(-4, 26, 0), back=(-10, 24, 4), head=(4, 6, 0), jaw=26,
                    handL=(13.4, 28.4, -4.6), poleL=(1.0, -0.5, 0.3), palm=(0.0, 0.1, -1.0), bend=(0.1, 0.5, -0.4),
                    footL=(1.2, 0, 2.0))
POINTED = STAND.but(hips=(0.4, -1.8, 2.4), turn=(12, -18, 0), back=(14, -18, 0), head=(8, 0, 0), jaw=30,
                    handL=(7.0, 21.0, 14.0), poleL=(1.0, -0.4, 0.0), palm=(0.0, -0.8, 0.5), bend=(0, 0.3, 0.4),
                    footL=(1.4, 0, 4.4))

# --- struck, and at his end -----------------------------------------------------------------------
GUARDED = STAND.but(hips=(0.0, -2.6, -0.8), turn=(6, 0, 0), back=(16, 0, 0), head=(10, 0, 0), jaw=0,
                    handR=(-9.6, 18.4, 9.4), poleR=(-1.0, -0.8, 0.0), club=(1.0, 0.10, 0.08),
                    handL=(8.6, 18.6, 7.6), poleL=(1.0, -0.8, 0.0), palm=(0.0, 0.1, 1.0), bend=(-0.3, 0.9, 0.0),
                    footL=(2.4, 0, 1.6), footR=(-2.4, 0, -0.6))
REELED = STAND.but(hips=(0.6, -1.0, -2.6), turn=(-10, 14, 4), back=(-18, 18, 6), head=(-14, 24, 6), jaw=24,
                   handR=(-12.8, 19.0, 3.0), club=(-0.66, 0.66, -0.36), handL=(14.6, 19.6, 1.0),
                   palm=(-0.2, 0.0, 1.0), bend=(0, 0.6, 0), toeL=(-8, 14, 0))
SPUN = REELED.but(hips=(1.4, -1.8, -4.2), turn=(-14, 30, 8), back=(-22, 36, 10), head=(-18, 50, 14), jaw=32,
                  handR=(-9.0, 23.0, 8.0), club=(-0.80, 0.55, 0.10), handL=(12.0, 24.0, -6.0),
                  footR=(-1.6, 2.4, -3.6), toeR=(24, -20, 0))
SWERVED = STAND.but(hips=(7.0, -2.0, -2.4), turn=(6, -14, -12), back=(8, -10, -10), head=(6, 0, 0), jaw=6,
                    handR=(-3.4, 15.4, 6.4), handL=(18.0, 15.0, 2.0), footL=(8.6, 0, -0.8), footR=(3.0, 1.0, -2.6))
LAST_CRY = RAISED.but(hips=(0.0, -1.0, -2.0), back=(-26, 0, 0), head=(-44, 8, 0), jaw=42, handR=(-13.0, 27.0, 1.0),
                      club=(-0.55, 0.80, -0.25), handL=(14.0, 25.0, 1.0), palm=(-0.3, 0.2, 1.0), bend=(0, 0.6, 0))
KNEELS = TIRED.but(hips=(0.0, -4.7, 1.6), turn=(6, 0, 0), back=(20, 0, 0), head=(14, 0, 0), jaw=20,
                   handR=(-10.0, 9.8, 8.0), club=(-0.24, -0.38, 0.90), handL=(9.4, 10.4, 6.0),
                   footL=(0.4, 0.2, -2.4), footR=(-0.4, 0.2, -2.4), toeL=(152, 8, 0), toeR=(152, -8, 0))
SINKING = LAST_CRY.but(hips=(0.0, -2.4, -0.4), back=(-6, 0, 0), head=(-10, 4, 0), handR=(-12.0, 18.0, 5.0),
                       club=(-0.6, 0.35, 0.40), handL=(12.4, 17.0, 4.0), footL=(0.8, 4.6, -1.6),
                       footR=(-0.8, 4.6, -1.6), toeL=(70, 10, 0), toeR=(70, -10, 0))
BOWED = KNEELS.but(hips=(0.0, -5.6, 0.2), turn=(20, 0, 0), back=(52, 0, 0), head=(74, 0, 0), jaw=6,
                   handR=(-9.4, 5.2, 12.4), poleR=(-1.0, 0.5, -0.3), club=(0.10, -0.16, 0.98),
                   handL=(7.4, 4.6, 13.4), poleL=(1.0, 0.5, -0.3), palm=(0, -1, 0), bend=(0, 0.6, 0.8))


def breathing(deep, sway=0.4):
    def life(v, turn, frame):
        b = math.sin(turn)
        v["hips"] = v["hips"] + (sway * math.sin(turn), 0.22 * deep * b, 0)
        v["back"] = v["back"] + (-2.2 * deep * b, 1.5 * sway * math.sin(turn), 0)
        for hand in ("handR", "handL"):
            v[hand] = v[hand] + (0.0, 0.55 * deep * math.sin(turn - 0.5), 0.15 * deep * b)
        v["jaw"] = v["jaw"] + 1.6 * deep * (1 + b)
    return life


def trembling(first, last, much):
    """His arms and his head shake between two frames."""
    def life(v, turn, frame):
        on = min(max((frame - first) / 5, 0), 1) * min(max((last - frame) / 6, 0), 1) * much
        for k, name in enumerate(("handR", "handL")):
            v[name] = v[name] + (0.35 * on * math.sin(frame * 2.7 + k), 0.4 * on * math.cos(frame * 2.2 + 2 * k), 0)
        v["head"] = v["head"] + (1.6 * on * math.sin(frame * 2.9), 1.8 * on * math.cos(frame * 2.3), 0)
        v["back"] = v["back"] + (0.8 * on * math.sin(frame * 2.5), 0, 0)
    return life


WALK_FRAMES, WALK_SPEED = 24, 1.25          # a stride of both feet, and how far he goes a frame


def striding(v, turn, frame):
    """Heavy steps: a foot on the ground goes back as fast as he goes on."""
    half = WALK_FRAMES / 2
    long = WALK_SPEED * half
    for side, foot, toe, out in ((1, "footL", "toeL", 0.0), (-1, "footR", "toeR", half)):
        t = ((frame + out) % WALK_FRAMES) / half
        if t < 1:                       # on the ground
            z, y, pitch = long * (0.5 - t), 0.0, 14 * max(0.0, t - 0.7) / 0.3
        else:
            s = t - 1
            z, y = long * (s * s * (3 - 2 * s) - 0.5), 3.4 * math.sin(math.pi * s)
            pitch = 24 * math.sin(math.pi * min(s * 1.6, 1)) - 10 * s
        v[foot] = np.array([0.7 * side, y, z])
        v[toe] = np.array([pitch, 10 * side, 0])
    v["hips"] = v["hips"] + (0.8 * math.sin(turn), 0.55 * math.cos(2 * turn), 0)
    v["turn"] = v["turn"] + (0, 9 * math.cos(turn), 3 * math.sin(turn))
    v["back"] = v["back"] + (2 * math.cos(2 * turn), -14 * math.cos(turn), -3 * math.sin(turn))
    v["handL"] = v["handL"] + (0, 1.0 * math.cos(turn) ** 2, -5.0 * math.cos(turn))
    v["handR"] = v["handR"] + (0, 0.5 * math.cos(2 * turn), 1.0 * math.cos(turn))


CLUB_LANDS, SMASH_LANDS, CLAP_LANDS, SLAP_LANDS, STAMPS = 30, 46, 62, 24, (32, 52)

MOTIONS = {
    "stand": Motion([(0, STAND), (96, STAND)], loop=True, life=breathing(1.0)),
    "tired": Motion([(0, TIRED), (60, TIRED)], loop=True, life=breathing(2.0, 0.2)),
    "come": Motion([(0, LEAPT.plus(hips=(0, 92, 0), handR=(0, 92, 0), handL=(0, 92, 0), footL=(0, 92, 0),
                                   footR=(0, 92, 0))),
                    (24, STAND.but(hips=(0, 0.4, 0), handR=(-13, 27, 2), handL=(13, 27, 2)), "even"),
                    (29, CROUCH, "soft"), (44, CROUCH), (62, CALLING), (92, CALLING), (116, STAND)],
                   life=trembling(58, 96, 1.0)),
    "walk": Motion([(0, STAND.but(hips=(0, -1.4, 1.0), turn=(10, 0, 0), back=(12, 0, 0))),
                    (WALK_FRAMES, STAND.but(hips=(0, -1.4, 1.0), turn=(10, 0, 0), back=(12, 0, 0)))], loop=True,
                   life=striding),
    "club": Motion([(0, STAND), (15, WOUND), (21, WOUND.plus(hips=(0, -0.3, -0.4))), (26, OVER, "fast"),
                    (CLUB_LANDS, STRUCK, "even"), (38, STRUCK.plus(hips=(0, -0.3, 0.2)), "soft"), (60, STAND)]),
    "smash": Motion([(0, STAND), (14, CROUCH), (20, CROUCH), (34, LEAPT, "soft"), (39, LEAPT.plus(hips=(0, 0.6, 0))),
                     (SMASH_LANDS, SLAM, "fast"), (62, SLAM.plus(hips=(0, -0.2, 0))), (88, STAND)]),
    "roll": Motion([(0, STAND), (12, SQUAT), (24, LEFT_UP), (STAMPS[0], SQUAT, "fast"), (44, RIGHT_UP),
                    (STAMPS[1], SQUAT, "fast"), (66, CALLING), (100, CALLING), (120, STAND)],
                   life=trembling(62, 102, 1.0)),
    "clap": Motion([(0, STAND), (22, RAISED), (52, RAISED.plus(hips=(0, 0.3, 0))), (CLAP_LANDS, SLAM, "fast"),
                    (90, SLAM.plus(hips=(0, -0.2, 0))), (122, STAND)], life=trembling(26, 56, 1.3)),
    "slap": Motion([(0, STAND), (14, REACHED), (SLAP_LANDS, SLAPPED, "fast"), (32, SLAPPED), (40, POINTED),
                    (56, POINTED), (76, STAND)]),
    "guard": Motion([(0, GUARDED), (60, GUARDED)], loop=True, life=breathing(0.6, 0.2)),
    "hit": Motion([(0, STAND), (5, REELED, "soft"), (10, REELED), (26, STAND)]),
    "great hit": Motion([(0, STAND), (6, SPUN, "soft"), (16, SPUN), (42, STAND)]),
    "dodge": Motion([(0, STAND), (6, SWERVED, "soft"), (14, SWERVED), (26, STAND)]),
    "fall": Motion([(0, TIRED), (16, LAST_CRY), (36, LAST_CRY.plus(hips=(0, 0.4, 0))), (44, SINKING, "fast"),
                    (51, KNEELS, "even"), (62, KNEELS), (80, BOWED), (96, BOWED)], life=trembling(12, 38, 1.6)),
}


def frame3(way, normal):
    way = unit(way)
    normal = unit(normal - way * (normal @ way))
    return np.column_stack([way, normal, np.cross(way, normal)])


def limb_turns(start, goal, pole, joints, upper):
    """The world turns of two bones that take their end to a place: joints are their three at rest."""
    a, b, c = joints
    long = np.linalg.norm(b - a), np.linalg.norm(c - b)
    middle, end = reach(start, goal, long, unit(pole))
    n0, n1 = np.cross(b - a, c - b), np.cross(middle - start, end - middle)
    first = frame3(middle - start, n1) @ frame3(b - a, n0).T
    second = frame3(end - middle, n1) @ frame3(c - b, n0).T
    return first, second, unit(end - middle)


def stance(rig: Rig, v):
    """(turns, moved) of the rig's joints for the values of a pose."""
    turns, moved = {"pelvis": turned(*v["turn"])}, {"pelvis": v["hips"]}
    for name in ("belly", "waist", "chest"):
        turns[name] = turned(*(v["back"] / 3))
    world = rig.world(turns, moved)
    chest, _ = world["chest"]
    look = chest.T @ turned(*v["head"])
    turns["neck"] = part_of(look, 0.4)
    turns["head"] = turns["neck"].T @ look
    turns["jaw"] = about((1, 0, 0), float(np.clip(v["jaw"], 0, 45)))
    for s, side in (("L", 1), ("R", -1)):
        flip = (side, 1, 1)
        start = world["arm" + s][1]
        arm, fore, way = limb_turns(start, v["hand" + s], v["pole" + s],
                                    (SHOULDER * flip, ELBOW * flip, WRIST * flip), "")
        turns["arm" + s] = chest.T @ arm
        turns["fore" + s] = arm.T @ fore
        if side < 0:                    # the fist: the club goes out on the thumb's side, the arm goes on into it
            thumb = unit(v["club"])
            y = unit(way - thumb * (way @ thumb))
            hand = np.column_stack([-thumb, y, np.cross(-thumb, y)])
        else:
            y = unit(way + v["bend"])
            z = -unit(v["palm"] - y * (v["palm"] @ y))
            hand = np.column_stack([np.cross(y, z), y, z])
        turns["hand" + s] = fore.T @ (hand @ rest_hand(side).T)
        start = world["thigh" + s][1]
        yaw = turned(0, v["toe" + s][1], 0)
        goal = ANKLE * flip + v["foot" + s]
        thigh, shin, _ = limb_turns(start, goal, yaw @ np.array([0.12 * side, 0.12, 1.0]),
                                    (HIP * flip, KNEE * flip, ANKLE * flip), "")
        turns["thigh" + s] = world["pelvis"][0].T @ thigh
        turns["shin" + s] = thigh.T @ shin
        turns["foot" + s] = shin.T @ turned(*v["toe" + s])
    return turns, moved


def play(rig, name):
    """(frames, tracks) of a motion on the rig."""
    m = MOTIONS[name]
    frames = [stance(rig, m.at(f)) for f in range(m.frames)]
    follow(rig, frames, SPRINGS, m.loop)
    return m.frames, rig.tracks(frames)


def world_of(rig, name):
    """The rig's joints through a motion, springs and all: [{joint: (its turn, its place)}], a frame each."""
    m = MOTIONS[name]
    frames = [stance(rig, m.at(f)) for f in range(m.frames)]
    follow(rig, frames, SPRINGS, m.loop)
    return [rig.world(*f) for f in frames]


def where(rig, name, joint, points):
    """(frames, points, 3): where points of him at rest are in each frame of a motion."""
    points = np.atleast_2d(points)
    return np.array([w[joint][1] + (points - rig.at[joint]) @ w[joint][0].T for w in world_of(rig, name)])
