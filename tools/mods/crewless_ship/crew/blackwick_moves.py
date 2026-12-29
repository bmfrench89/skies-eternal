"""How Captain Blackwick moves: slowly, upright and a finger's breadth over the deck, and all at once when he strikes.

He faces +z, where the party is, and his left is +x; the sword is in his right hand, on -x, and the lantern hangs from
his left. people.py says what the values of a pose are; his hands are given by where the middle of the fist is and
where the blade goes (holds, steadies). Besides those:

- `jaw`: how far his jaw hangs, in degrees; `eyes`: how large the lights in his eyes are, 1 as they are
- `drawn`: how much of the sword there is; `loose_sword` 1 it stands by itself with its point at the deck, under
  `plant`, and `sink` is how far it has gone down through the planks
- `hat` 1 the hat is off his head, at `hatat`, leaning `hattilt`
- `gone`: how far he has gone out from below, 0 to 1
"""

import math

import numpy as np

from blackwick_body import BLADE, HAND, HANDLE, PANELS, RING, WIDE, joints
from blackwick_shape import FRAME
from people import People, breathing, trembling, turned, unit      # noqa: I001  (it finds the folder of the next)
from bones import Motion, Pose, Rig, Spring, about, part_of, smooth

SPRINGS = [Spring("beard1", (0.0, -4.8, 0.8), stiff=0.22, slow=0.72, most=16.0),
           Spring("beard2", (0.0, -6.0, 0.3), stiff=0.17, slow=0.76, most=26.0),
           Spring("lantern", (0.0, -6.6, 0.0), stiff=0.10, slow=0.83, most=38.0)]
for _k in range(len(PANELS)):
    SPRINGS += [Spring(f"strip{_k}a", (0.0, -7.0, 0.0), stiff=0.12, slow=0.80, most=26.0, hangs=0.45),
                Spring(f"strip{_k}b", (0.0, -7.0, 0.0), stiff=0.09, slow=0.83, most=34.0, hangs=0.35)]

RIG = Rig(joints())
HAT_AT = RIG.at["hat"]


def fist_in(y, z):
    """From a wrist to the middle of its fist, for the ways its knuckles and the back of it look."""
    return HAND * (HANDLE[1] * y + HANDLE[2] * z)


def holds(pose, at, way, knuckle=(0.0, 0.0, 1.0), **more):
    """His right fist round the sword at `at`, the point towards `way`, the arm going on towards `knuckle`."""
    g = unit(way)
    k = np.asarray(knuckle, float)
    y = unit(k - g * (g @ k))
    z = np.cross(-g, y)
    return pose.but(handR=np.asarray(at, float) - fist_in(y, z), aimR=y, upR=g, **more)


def steadies(pose, at, way, knuckle=(-0.4, 0.0, 1.0), **more):
    """His left fist on the grip too, at `at`; the lantern's ring goes with it."""
    g = unit(way)
    k = np.asarray(knuckle, float)
    y = unit(k - g * (g @ k))
    z = np.cross(g, y)
    return pose.but(handL=np.asarray(at, float) - fist_in(y, z), palm=-z, bend=y * 30, **more)


def both_hands(pose, at, way, knuckle=(0.0, 0.0, 1.0), **more):
    g = unit(way)
    return steadies(holds(pose, at, g, knuckle), np.asarray(at, float) - g * 2.5, g, **more)


NEUTRAL = Pose(all=(0, 0, 0), tumble=(0, 0, 0), hips=(0.0, 0.0, 0.0), turn=(0, -8, 0), back=(2, -4, 0),
               head=(5, 10, -3), handR=(-13, 31, 6), poleR=(-1.0, -0.6, -0.4), aimR=(-0.3, -0.2, 0.9),
               upR=(-0.4, 0.9, 0.1), handL=(15.0, 37.0, 5.0), poleL=(1.0, -0.8, -0.3), palm=(-1.0, 0.0, 0.2),
               bend=(0.0, 0.5, 0.3), footL=(0.3, 0.0, 1.0), footR=(-0.4, 0.5, -0.8), toeL=(14, 8, 0),
               toeR=(20, -12, 0),
               loose=0, jaw=0, eyes=1, drawn=1, loose_sword=0, plant=(-10, 24.4, 10), sink=0, hat=0,
               hatat=(-2.5, 29.5, 8.0), hattilt=(82, 0, 8), gone=0)
STAND = holds(NEUTRAL, (-13.8, 32.0, 7.5), (-0.36, 0.93, 0.08), (-0.72, -0.2, 0.66))
TIRED = holds(NEUTRAL.but(hips=(0.0, -2.0, 0.0), turn=(8, -6, 3), back=(20, -4, 4), head=(18, 6, 8), eyes=0.75,
                          handL=(11.0, 27.0, 7.0), poleL=(1.0, -0.3, -0.6), footL=(0.6, 0, 1.4),
                          footR=(-0.7, 0.4, -1.4)),
              (-11.0, 22.6, 10.0), (0.06, -0.98, 0.18))

# --- one slow heavy swing -------------------------------------------------------------------------
WOUND = holds(STAND.but(turn=(-2, -34, 0), back=(-6, -18, -4), head=(6, 42, 0), hips=(-0.6, -0.4, -1.0),
                        handL=(11.0, 34.0, 11.0), poleL=(1.0, -0.6, 0.0)),
              (-16.0, 41.0, -2.0), (-0.72, 0.42, -0.55), (-0.6, 0.0, 0.3))
SWUNG = holds(STAND.but(turn=(8, 18, 0), back=(14, 14, 3), head=(2, -26, 0), hips=(0.8, -1.8, 1.8),
                        handL=(18.0, 32.0, -3.0), poleL=(1.0, -0.2, -0.7)),
              (-9.0, 31.0, 18.0), (0.12, -0.02, 1.0), (-0.9, 0.0, 0.2))
THROUGH = holds(SWUNG.but(turn=(12, 32, 0), back=(20, 22, 4), head=(0, -44, 0), hips=(1.4, -2.6, 2.0)),
                (1.0, 25.0, 14.0), (0.95, -0.32, -0.08), (0.0, 0.0, 1.0))

# --- the blade is drawn along the lantern, and takes its colour ------------------------------------
FLAT = (1.0, 0.0, 0.03)
OFFERS = holds(STAND.but(turn=(0, 0, 0), back=(8, 0, 0), head=(20, 8, 0), handL=(7.6, 36.0, 4.6),
                         poleL=(1.0, -0.6, -0.4)), (-1.5, 30.0, 12.0), FLAT, (-0.3, 0.0, 1.0))
DRAWS = holds(OFFERS.but(head=(20, -12, 0), turn=(0, -10, 0)), (-13.5, 30.0, 11.0), FLAT, (-0.4, 0.0, 1.0))
RAISED = both_hands(STAND.but(turn=(0, -26, 0), back=(-10, -10, 0), head=(4, 30, 0), hips=(0.0, 0.6, -0.8), jaw=8,
                              eyes=1.25, poleL=(1.0, 0.0, 0.3), poleR=(-1.0, 0.0, 0.3)),
                    (-8.0, 50.5, 5.0), (-0.22, 0.66, -0.72), (0.0, 0.7, 0.7))
CHOPPED = both_hands(STAND.but(turn=(6, 0, 0), back=(24, 0, 0), head=(-10, 0, 0), hips=(0.0, -3.4, 2.0), jaw=16,
                               eyes=1.3, footL=(0.6, 0, 3.4), footR=(-0.8, 0.6, -3.0),
                               poleL=(1.0, -0.6, 0.0), poleR=(-1.0, -0.6, 0.0)),
                     (-1.0, 27.5, 14.5), (0.0, -0.30, 0.95), (0.0, -0.95, -0.3))

# --- All Hands ------------------------------------------------------------------------------------
CALLS = holds(STAND.but(turn=(-4, 0, 0), back=(-14, 0, 0), head=(-30, 0, 0), jaw=42, hips=(0.0, 0.8, -0.6), eyes=1.2,
                        handL=(17.5, 33.0, 4.0), poleL=(1.0, -1.0, -0.2), palm=(0.0, 0.3, 1.0)),
              (-18.0, 31.0, 5.0), (-0.72, 0.68, 0.12), (-0.5, -0.6, 0.6))
DOWN = (0.0, -1.0, 0.03)
LIFTS = holds(STAND.but(turn=(0, -4, 0), back=(2, -2, 0), head=(4, 6, 0), handL=(12.5, 34.0, 6.0)),
              (-9.0, 30.5, 11.5), DOWN, (0.3, 0.0, 1.0))
STRIKES = holds(LIFTS.but(back=(10, -2, 0), head=(12, 6, 0), hips=(0.0, -1.6, 0.4)), (-9.0, 23.8, 11.5), DOWN,
                (0.3, 0.0, 1.0))

# --- the light dims, and then Last Light ----------------------------------------------------------
LIFTED = holds(STAND.but(turn=(0, -2, 0), back=(10, 0, 0), head=(9, 3, 0), handL=(5.5, 41.5, 11.0),
                         poleL=(1.0, -0.8, 0.2), palm=(-0.8, 0.0, -0.5), bend=(-0.5, 0.6, 0.1)),
               (-13.0, 28.0, 6.0), (-0.25, -0.90, 0.36))
GATHERED = holds(STAND.but(turn=(0, 6, 0), back=(22, 6, 0), head=(26, -4, 0), hips=(0.0, -3.0, -0.6), eyes=0.35,
                           handL=(5.0, 31.0, 10.0), poleL=(1.0, -0.2, -0.2), palm=(-1.0, 0.0, -0.3)),
                 (-13.5, 27.0, 2.0), (-0.45, -0.80, -0.40))
THROWN = holds(STAND.but(turn=(-6, -12, 0), back=(-16, -4, -5), head=(-26, -6, 0), hips=(0.0, 1.0, -0.8), jaw=28,
                         eyes=1.5, all=(0, 1.6, 0), handL=(13.0, 52.0, 3.0), poleL=(1.0, -0.2, 0.2),
                         palm=(-1.0, 0.0, 0.2), bend=(0.0, 0.4, 0.0)),
               (-19.0, 29.0, 3.0), (-0.78, -0.52, 0.34), (-0.6, -0.5, 0.6))

# --- on guard, struck -----------------------------------------------------------------------------
GUARDED = holds(STAND.but(turn=(4, -18, 0), back=(10, -6, 0), head=(10, 20, 0), hips=(0.0, -2.2, -0.6),
                          handL=(12.0, 31.0, 0.0), poleL=(1.0, -0.2, -0.8)),
                (-3.5, 31.0, 13.0), (0.52, 0.85, 0.02), (0.3, -0.1, 0.95))
REELED = holds(STAND.but(turn=(-10, 6, 4), back=(-18, 10, 7), head=(-18, 16, 10), hips=(0.6, -0.4, -2.2), jaw=18,
                         eyes=0.6, handL=(17.0, 39.0, 0.0), toeL=(-6, 14, 0)),
               (-18.0, 35.0, 1.0), (-0.70, 0.70, -0.14), (-0.5, 0.0, 0.8))
SPUN = holds(REELED.but(all=(0, 2.0, -3.0), turn=(-14, 30, 10), back=(-24, 26, 10), head=(-24, 34, 14),
                        hips=(1.0, -0.6, -3.0), jaw=30, eyes=0.45, handL=(14.0, 46.0, -5.0),
                        footR=(-1.0, 2.4, -3.0), toeR=(34, -16, 0)),
             (-14.0, 41.0, 7.0), (-0.40, 0.90, 0.16))
SWERVED = holds(STAND.but(all=(10.0, 2.4, -3.0), turn=(8, -34, -14), back=(8, -14, -10), head=(8, 30, 6), loose=1,
                          handL=(14.0, 35.0, -4.0), toeL=(36, 10, 0), toeR=(40, -10, 0)),
                (-8.0, 34.0, 11.0), (-0.45, 0.85, 0.20))

# --- how he comes ---------------------------------------------------------------------------------
BOWED = holds(STAND.but(turn=(0, 0, 0), back=(16, 0, 0), head=(36, 0, 0), drawn=0, handL=(11.0, 28.0, 6.0),
                        poleL=(1.0, -0.3, -0.6), eyes=1),
              (-10.0, 27.0, 5.0), (0.3, -0.9, -0.2))
LAMP_UP = BOWED.but(handL=(14.0, 38.0, 6.5), poleL=(1.0, -0.9, -0.2), head=(32, 4, 0), back=(10, 2, 0))
RAISES = LAMP_UP.but(head=(3, 9, -3), back=(0, -2, 0), turn=(0, -8, 0))
TO_HIP = holds(RAISES.but(turn=(4, 16, 0), back=(8, 12, 0), head=(6, -16, 0), drawn=0),
               (4.0, 27.0, 9.0), (0.55, -0.55, -0.62), (0.6, 0.2, 0.7))
FLOURISH = holds(STAND.but(turn=(-4, -24, 0), back=(-10, -12, -4), head=(-6, 26, -6), hips=(-0.8, 0.8, -0.4),
                           eyes=1.4, jaw=10),
                 (-18.0, 41.0, 6.0), (-0.55, 0.80, 0.24), (-0.6, -0.2, 0.75))

# --- and how he goes ------------------------------------------------------------------------------
PLANTED = holds(TIRED.but(back=(12, -2, 2), head=(20, 0, 4), hips=(0.0, -1.0, 0.0), eyes=0.85), (-10.0, 24.4, 10.0),
                (0.0, -1.0, 0.0), (0.3, 0.0, 1.0))
LOOKS = PLANTED.but(turn=(0, 6, 0), back=(8, 8, 0), head=(19, 30, 7), handL=(13.0, 37.5, 12.0),
                    poleL=(1.0, -0.9, 0.0),
                    palm=(-0.8, 0.0, -0.4), bend=(-0.3, 0.5, 0.1), eyes=1.15)
STRAIGHT = LOOKS.but(turn=(0, 0, 0), back=(-3, 0, 0), head=(0, 2, 0), hips=(0, 0.4, 0), handL=(11.0, 30.0, 8.0),
                     palm=(-1.0, 0.0, 0.2), bend=(0.0, 0.3, 0.2), handR=(-12.0, 29.0, 6.0), aimR=(0.0, -0.6, 0.8),
                     upR=(0.0, 0.8, 0.6), loose_sword=1, footL=(0, 0, 0), footR=(0, 0, 0))
REACHES = STRAIGHT.but(head=(6, -6, 0), handR=(-10.8, 45.5, 3.0), poleR=(-1.0, -0.6, 0.2), aimR=(0.3, 0.3, 0.9),
                       upR=(0.2, 0.9, -0.4))
HOLDS_HAT = STRAIGHT.but(head=(6, 0, 0), handR=(-9.5, 28.8, 9.5), poleR=(-1.0, -0.6, -0.3), aimR=(0.95, 0.1, 0.2),
                         upR=(0.0, 1.0, 0.0), hat=1, sink=1)
LOOKS_UP = HOLDS_HAT.but(head=(-26, 0, 0), back=(-9, 0, 0), all=(0, 1.6, 0), eyes=1.2, handL=(12.0, 31.0, 7.0),
                         toeL=(28, 8, 0), toeR=(30, -12, 0))

CUT_AT, CATCHES_AT, CHOP_AT = 38, 26, 66
CALL_AT, KNOCKS = 14, (50, 64)
DIM_AT, BURST_AT = 20, 50
APPEARS_AT, EYES_AT, LAMP_AT, DRAW_AT = 40, 36, 52, 90
SINKS_AT, HAT_OFF, GOES_AT = 24, 100, 114

MOTIONS = {
    "stand": Motion([(0, STAND), (130, STAND)], loop=True, life=breathing(1.0, 0.4)),
    "tired": Motion([(0, TIRED), (64, TIRED)], loop=True, life=breathing(2.0, 0.25)),
    "come": Motion([(0, BOWED), (44, BOWED), (60, LAMP_UP), (80, RAISES), (84, TO_HIP.but(drawn=0)),
                    (DRAW_AT - 3, TO_HIP.but(drawn=1), "even"), (DRAW_AT + 3, FLOURISH, "fast"),
                    (104, FLOURISH.plus(head=(2, 0, 0))), (122, STAND)]),
    "cut": Motion([(0, STAND), (20, WOUND), (CUT_AT - 8, WOUND.plus(back=(-3, -3, 0))), (CUT_AT + 1, SWUNG, "fast"),
                   (CUT_AT + 7, THROUGH, "soft"), (56, THROUGH.plus(hips=(0, -0.3, 0))), (78, STAND)]),
    "blade": Motion([(0, STAND), (14, OFFERS), (18, OFFERS), (38, DRAWS, "even"), (54, RAISED),
                     (CHOP_AT - 6, RAISED.plus(back=(-4, 0, 0))), (CHOP_AT, CHOPPED, "fast"),
                     (76, CHOPPED.plus(hips=(0, -0.3, 0))), (94, STAND)], life=trembling(44, 60, 0.9)),
    "hands": Motion([(0, STAND), (CALL_AT, CALLS), (34, CALLS.plus(head=(-4, 0, 0))), (KNOCKS[0] - 6, LIFTS),
                     (KNOCKS[0], STRIKES, "fast"), (KNOCKS[0] + 6, LIFTS, "soft"), (KNOCKS[1], STRIKES, "fast"),
                     (82, STRIKES.plus(head=(-6, 0, 0))), (102, STAND)], life=trembling(CALL_AT, 36, 1.0)),
    "dims": Motion([(0, STAND), (DIM_AT, LIFTED.but(eyes=1)), (36, LIFTED.but(eyes=0.18)),
                    (66, LIFTED.but(eyes=0.18, back=(14, 0, 0))), (84, STAND)], life=trembling(30, 68, 0.6)),
    "last": Motion([(0, STAND), (18, GATHERED), (BURST_AT - 8, GATHERED.plus(hips=(0, -0.8, 0), back=(5, 0, 0))),
                    (BURST_AT, THROWN, "fast"), (72, THROWN.plus(turn=(0, 10, 0), back=(-2, 0, 0))),
                    (90, THROWN.plus(turn=(0, 18, 0))), (98, THROWN.plus(back=(14, 0, 0), head=(20, 0, 0)), "fast"),
                    (116, THROWN.plus(back=(10, 0, 0), head=(16, 0, 0))), (140, STAND)], life=trembling(12,
                        BURST_AT - 4, 1.5)),
    "guard": Motion([(0, GUARDED), (60, GUARDED)], loop=True, life=breathing(0.5, 0.2)),
    "hit": Motion([(0, STAND), (5, REELED, "soft"), (10, REELED), (28, STAND)]),
    "great hit": Motion([(0, STAND), (6, SPUN, "soft"), (16, SPUN), (44, STAND)]),
    "dodge": Motion([(0, STAND), (7, SWERVED, "soft"), (15, SWERVED), (30, STAND)]),
    "fall": Motion([(0, TIRED), (SINKS_AT, PLANTED), (32, PLANTED), (48, LOOKS), (66, LOOKS.plus(head=(3, 0, 0))),
                    (80, STRAIGHT), (84, STRAIGHT.but(sink=0)), (HAT_OFF - 6, REACHES.but(sink=0.55)),
                    (HAT_OFF - 2, REACHES.but(sink=0.7)), (HAT_OFF + 12, HOLDS_HAT), (HAT_OFF + 28, LOOKS_UP),
                    (170, LOOKS_UP.plus(all=(0, 1.4, 0)))], life=trembling(8, 26, 0.7)),
}
FINE = (0.06, 160.0, 0.01)
HOVERS = ("stand", "tired", "guard")


def alive(name, motion):
    """In every motion he floats, his flames leap and the torn ends of his coat stir."""
    life, rounds = motion.life, max(1, round((motion.frames - 1) / 32))

    def all_of_it(v, turn, frame):
        v["burn"] = np.asarray(turn * rounds)
        v["sway"] = np.asarray(turn)
        if name in HOVERS:
            v["all"] = v["all"] + (0.0, 0.8 * math.sin(turn), 0.0)
        if life:
            life(v, turn, frame)
    motion.life = all_of_it
    return motion


for _name, _motion in MOTIONS.items():
    alive(_name, _motion)


def placed_in(world, turns, moved, name, turn, at):
    """A joint turned and put somewhere in the world, whatever its parent does."""
    parent = RIG.joints[name][0]
    r, p = world[parent]
    turns[name] = r.T @ turn
    moved[name] = r.T @ (np.asarray(at) - p) - (RIG.at[name] - RIG.at[parent])


DOWNWARD = np.column_stack([(0, -1, 0), (1, 0, 0), (0, 0, 1)]) @ np.column_stack(
    [BLADE, WIDE, np.cross(BLADE, WIDE)]).T     # the sword at rest, stood on its point


def besides(v, turns, moved, sizes):
    jaw, burn, sway = float(v["jaw"]), float(v["burn"]), float(v["sway"])
    there = float(v.get("there", 1.0))
    if there < 1:
        sizes["pelvis"] = (max(0.6 * there + 0.4 * min(3 * there, 1), 0.004), max(there, 0.004),
                           max(0.6 * there + 0.4 * min(3 * there, 1), 0.004))
        # his hips start at the deck, so that he rises out of the fog and does not swell in mid air
        moved["pelvis"] = moved.get("pelvis", np.zeros(3)) - (0.0, 0.9 * (1 - there) * RIG.at["pelvis"][1], 0.0)
    turns["jaw"] = turned(jaw, 0, 0)
    # his beard hangs down, and does not go into his chest as his head bows or his jaw drops
    bow = float(v["head"][0]) + 0.4 * float(v["back"][0])
    turns["beard1"] = turned(-jaw - (0.8 if bow > 0 else 0.6) * bow, 0, 0)
    root = RIG.at["beard1"] - RIG.at["jaw"]     # where it would be, a little lower, if the jaw did not swing it back
    moved["beard1"] = turned(-jaw, 0, 0) @ (root + np.array([0.0, -0.045, 0.02]) * jaw) - root
    low = float(np.clip(-v["hips"][1] / 4, 0, 1))
    for k, (a, b, _) in enumerate(PANELS):
        mid = math.radians((a + b) / 2)
        axis = (-math.cos(mid), 0.0, math.sin(mid))
        flare = 5.0 + 3.0 * math.sin(sway + 1.9 * k) + 14 * low
        turns[f"strip{k}a"] = about(axis, 0.6 * flare)
        turns[f"strip{k}b"] = about(axis, 0.5 * flare + 4 * math.sin(2 * sway + 2.3 * k))
    for k, name in enumerate(("flare1", "flare2")):
        beat = 0.09 * math.sin(3 * burn + 2.1 * k) + 0.05 * math.sin(5 * burn + 1.3 * k)
        sizes[name] = (1 + beat, 1 - 0.4 * beat, 1 + beat)
    eyes = float(v["eyes"]) * (1 + 0.04 * math.sin(3 * burn))
    sizes["eyeL"] = sizes["eyeR"] = eyes
    gone = float(v["gone"])
    world = RIG.world(turns, moved)
    hand, _ = world["handL"]
    turns["lantern"] = hand.T           # it hangs straight down, and its spring lets it lag
    drawn = max(float(v["drawn"]), 0.004)
    sunk = float(np.clip(v["sink"], 0, 1))
    loose = float(np.clip(v["loose_sword"], 0, 1))
    if loose > 0.5:
        placed_in(world, turns, moved, "sword", DOWNWARD, v["plant"] - np.array([0.0, 30.0 * sunk, 0.0]))
        drawn *= 1 - smooth((sunk - 0.55) / 0.45)
    sizes["sword"] = max(drawn, 0.004)
    off = float(np.clip(v["hat"], 0, 1))
    if off > 0:
        r, p = world["head"]
        here = p + r @ (HAT_AT - RIG.at["head"])
        there = turned(*v["hattilt"])
        at = here + (v["hatat"] - here) * off + np.array([0.0, 0.0, 5.0]) * math.sin(math.pi * off)
        placed_in(world, turns, moved, "hat", part_of(there @ r.T, off) @ r, at)
        sizes["hat"] = 1 - 0.24 * off
    if gone > 0:
        for k in range(len(PANELS)):
            sizes[f"strip{k}b"] = max(1 - smooth(gone / 0.45), 0.004)
            sizes[f"strip{k}a"] = max(1 - smooth((gone - 0.3) / 0.45), 0.004)
        for s in "LR":
            sizes["foot" + s] = max(1 - smooth(gone / 0.3), 0.004)
            sizes["shin" + s] = max(1 - smooth((gone - 0.1) / 0.4), 0.004)
            sizes["thigh" + s] = max(1 - smooth((gone - 0.35) / 0.45), 0.004)


def appearing(motion):
    """He is not there until the eyes have looked out of the fog; then he stands up out of it."""
    life = motion.life

    def all_of_it(v, turn, frame):
        life(v, turn, frame)
        v["there"] = np.asarray(smooth((frame - APPEARS_AT) / 12))
    motion.life = all_of_it


appearing(MOTIONS["come"])


def fading(motion):
    life = motion.life

    def all_of_it(v, turn, frame):
        life(v, turn, frame)
        v["gone"] = np.asarray(float(np.clip((frame - GOES_AT) / 40, 0, 1)))
    motion.life = all_of_it


fading(MOTIONS["fall"])
PLAYER = People(MOTIONS, lambda rig, v: FRAME.stance(rig, v, besides), SPRINGS)
play, world_of, where = PLAYER.play, PLAYER.world_of, PLAYER.where
RING_AT = RING
