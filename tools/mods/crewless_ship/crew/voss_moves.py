"""How Copper Voss moves: heavy and restless, and the great hand always a little late, so that it pulls him after it.

He faces +z, where the party is, and his left is +x; the spanner is in his right hand, on -x, and the copper hand is
his left. people.py says what the values of a pose are; his besides those:

- `f1`, `f2`, `f3`, `th`: the three fingers and the thumb of the copper hand, 0 straight, 1 closed
- `push`: how far the hand has gone out on its ram at the wrist
- `slit`: how wide the light in his mask is, 0 out
- `cap`: how high the lid of his chimney stands; `valve`: how far the red wheel has turned, in degrees
- `shake`: how much the boiler shakes
- `steam`: how much steam there is, and `spout` where from: 0 the chimney, 1 the copper hand, 2 the valve
- `held` 1 the spanner is in his fist; `fly` 0 to 1 its way to the party and back
- `burst` 1 the gauge has burst
"""

import math

import numpy as np

from voss_body import (BACK, CHIMNEY_TOP, GRIP, PISTONS, PUFFS, VALVE, great,
                       joints)
from voss_shape import ELBOWL, FRAME, WRISTL
from people import SIZE, People, trembling, turned, unit      # noqa: I001  (it finds the folder of the next)
from bones import Motion, Pose, Rig, Spring, about, between

SPRINGS = [Spring("brush", (0.0, 3.0, -0.8), stiff=0.30, slow=0.66, most=16.0),
           Spring("apron2", (0.0, -4.2, 0.0), stiff=0.24, slow=0.68, most=18.0, hangs=0.15),
           Spring("lantern", (0.0, -3.8, 0.0), stiff=0.12, slow=0.80, most=48.0, hangs=0.9)]

NONE = 0.004
MEETS = np.array([0.0, 8.0, 80.0])          # where spanner and fist meet the one he means, in the game's units


def fingers(much, thumb=None):
    return {"f1": much, "f2": much, "f3": much, "th": much if thumb is None else thumb}


STAND = Pose(all=(0, 0, 0), tumble=(0, 0, 0), hips=(0.4, -0.9, 0.0), turn=(3, 8, -3), back=(3, -4, -4),
             head=(6, -4, 3), handR=(-10.4, 21.4, 5.0), poleR=(-1.0, -0.6, -0.5), aimR=(-0.25, 0.2, 1.0),
             upR=(0.3, 0.75, -0.62), handL=(14.8, 16.4, 2.6), poleL=(1.0, 0.35, -0.7), palm=(-0.45, 0.05, -0.9),
             bend=(-0.1, -0.2, 0.25), footL=(1.2, 0, 1.0), footR=(-1.2, 0, -0.8), toeL=(0, 20, 0), toeR=(0, -22, 0),
             loose=0, f1=0.2, f2=0.28, f3=0.36, th=0.2, push=0, slit=1, cap=0, valve=0, shake=0, steam=0,
             spout=0, held=1, fly=0, burst=0)

TIRED = STAND.but(hips=(0.9, -2.8, 0.4), turn=(16, 10, -8), back=(20, 0, -9), head=(2, -2, 8), slit=0.6,
                  handR=(-8.2, 14.6, 7.4), poleR=(-1.0, 0.1, -0.7), aimR=(-0.1, -0.5, 0.9), upR=(0.5, 0.3, 0.3),
                  handL=(14.4, 12.8, 6.2), poleL=(1.0, 0.6, -0.4), palm=(-0.35, -0.15, -0.9), bend=(0.1, -0.1, 0.45),
                  footL=(1.8, 0, 1.8), footR=(-1.6, 0, -1.4), f1=0.45, f2=0.5, f3=0.55, th=0.4)

# --- the spanner is thrown ------------------------------------------------------------------------
THROW_AT, HITS_AT, CATCH_AT = 24, 36, 52
COCKED = STAND.but(hips=(-0.6, -1.6, -0.8), turn=(-2, -30, 3), back=(-6, -24, 6), head=(6, 40, -4),
                   handR=(-13.0, 29.5, -5.0), poleR=(-1.0, -0.3, -0.4), aimR=(-0.4, 0.75, -0.55),
                   upR=(0.0, 0.5, 0.86), handL=(9.5, 21.0, 11.0), poleL=(1.0, -0.2, -0.1),
                   palm=(-0.6, -0.6, -0.4), bend=(-0.2, 0.0, 0.3), footL=(1.6, 0, 3.6), footR=(-1.6, 0, -2.4),
                   slit=0.62, **fingers(0.55))
FLUNG = STAND.but(hips=(0.6, -2.6, 2.2), turn=(14, 26, -3), back=(22, 20, -4), head=(-10, -36, 0), held=0,
                  handR=(-4.6, 22.0, 15.5), poleR=(-1.0, -0.1, -0.2), aimR=(0.1, -0.1, 1.0), upR=(0.2, 1.0, 0.0),
                  handL=(16.0, 17.0, -5.0), poleL=(1.0, 0.3, -0.6), palm=(-0.8, 0.1, -0.5), bend=(0.0, -0.3, -0.4),
                  footL=(1.6, 0, 4.4), footR=(-1.8, 0, -2.8), toeR=(0, -34, 0), slit=0.7, **fingers(0.25))
CAUGHT = STAND.but(hips=(0.1, -2.0, -1.0), turn=(-4, -6, 0), back=(-8, -6, 0), head=(-6, 6, 0),
                   handR=(-11.0, 27.0, 5.0), aimR=(-0.2, 0.7, 0.7), upR=(0.25, 0.6, -0.75),
                   handL=(13.4, 18.0, 6.0), footL=(1.5, 0, 3.0), footR=(-1.6, 0, -2.2), slit=1.2)

# --- overdrive: the arm goes back, the pistons push, and the great fist goes forward ---------------
PUNCH_AT = 40
BACKED = STAND.but(hips=(0.8, -2.8, -2.0), turn=(6, 36, 0), back=(2, 24, -3), head=(8, -50, 0),
                   handL=(15.0, 20.0, -7.5), poleL=(1.0, 0.0, -0.4), palm=(0.0, -1.0, 0.0), bend=(0.0, 0.0, 0.5),
                   handR=(-9.6, 21.0, 10.0), poleR=(-1.0, -0.4, -0.2), aimR=(0.1, 0.2, 1.0), upR=(-0.2, 1.0, 0.0),
                   footL=(1.8, 0, -3.0), footR=(-1.8, 0, 3.4), toeL=(0, 40, 0), toeR=(0, -6, 0), slit=0.55,
                   **fingers(1.0))
PUNCHED = BACKED.but(hips=(-0.4, -3.2, 2.8), turn=(12, -30, 0), back=(16, -28, 2), head=(-6, 52, 0),
                     handL=(3.4, 21.0, 15.5), poleL=(1.0, -0.6, -0.3), bend=(0.0, 0.0, 0.3),
                     handR=(-13.6, 20.0, -5.0), aimR=(-0.4, 0.0, 0.8), footL=(1.0, 0, 4.6), footR=(-1.8, 0, -3.0),
                     toeL=(0, 8, 0), toeR=(0, -36, 0), push=4.2, slit=1.35, f1=1.0, f2=1.0, f3=1.0, th=1.0)
SETTLES = PUNCHED.but(hips=(-0.3, -2.8, 2.0), push=1.2, slit=1.1, handL=(4.4, 19.0, 14.0))

# --- full steam: the hand comes down on the deck --------------------------------------------------
SLAM_AT = 30
HOISTED = STAND.but(hips=(0.0, -0.4, -1.6), turn=(-12, 14, 4), back=(-18, 10, 6), head=(-6, -8, 0),
                    handL=(12.0, 35.0, 0.0), poleL=(1.0, -0.2, -0.6), palm=(0.0, -0.2, 1.0), bend=(0.0, 0.5, -0.3),
                    handR=(-12.6, 22.0, 6.0), aimR=(-0.5, 0.1, 0.9), upR=(0.0, 1.0, -0.2),
                    footL=(1.8, 0, -1.0), footR=(-1.8, 0, 1.0), slit=1.2, **fingers(0.0))
SLAMMED = STAND.but(hips=(0.5, -7.2, 1.0), turn=(30, -8, -2), back=(32, -8, -4), head=(-44, 8, 0),
                    handL=(10.2, 6.8, 14.6), poleL=(1.0, 0.7, -0.2), palm=(0.0, -1.0, 0.0), bend=(0.0, 0.85, 1.6),
                    handR=(-12.0, 13.0, 0.0), poleR=(-1.0, 0.3, -0.6), aimR=(-0.8, -0.3, 0.3), upR=(0.0, 1.0, 0.0),
                    footL=(2.8, 0, 1.6), footR=(-2.8, 0, -2.4), toeL=(0, 30, 0), toeR=(0, -36, 0), slit=1.3,
                    **fingers(0.05))
SPENT = STAND.but(hips=(0.6, -3.2, 0.0), turn=(18, 6, -4), back=(24, 0, -5), head=(30, 8, 4),
                  handL=(11.6, 15.0, 11.0), poleL=(1.0, 0.4, -0.4), palm=(-0.8, -0.2, -0.5), bend=(0.0, -0.4, 0.4),
                  handR=(-8.6, 14.4, 6.8), poleR=(-1.0, 0.0, -0.7), aimR=(-0.1, -0.5, 0.9), upR=(0.5, 0.3, 0.3),
                  slit=0.45, footL=(1.8, 0, 1.4), footR=(-1.8, 0, -1.2), **fingers(0.3))

# --- on guard: the hand before him like a shield, and it cools -------------------------------------
SHIELD = STAND.but(hips=(0.2, -3.0, -0.8), turn=(10, -6, 0), back=(12, -4, 0), head=(6, 0, 0), slit=0.6,
                   handL=(7.4, 11.6, 13.0), poleL=(1.0, 0.1, -0.2), palm=(0.0, 0.0, -1.0), bend=(-0.6, 2.6, 0.2),
                   handR=(-9.8, 17.0, 6.6), poleR=(-1.0, -0.1, -0.6), aimR=(-0.1, 0.0, 1.0), upR=(-0.4, 0.9, 0.0),
                   footL=(2.2, 0, 2.2), footR=(-2.2, 0, -1.8), toeL=(0, 24, 0), toeR=(0, -30, 0), steam=1, spout=1,
                   **fingers(0.12))
BLOWS = SHIELD.but(hips=(0.6, -2.2, 0.2), turn=(8, 8, 0), back=(16, 8, -3), head=(20, 30, -6), slit=0.3,
                   handL=(10.6, 16.0, 11.6), bend=(-1.4, 1.6, -0.4), palm=(-0.4, 0.4, -0.8), **fingers(0.05))
WIPES = SHIELD.but(head=(-4, -10, 4), slit=0.12, handR=(-4.6, 29.6, 10.0), poleR=(-1.0, -0.5, 0.2),
                   aimR=(0.7, 0.7, -0.1), upR=(-0.5, 0.55, -0.66), handL=(10.0, 15.0, 9.0), bend=(0.0, 1.4, 0.3))
WIPED = WIPES.but(handR=(3.4, 29.0, 9.6), head=(-4, 10, -4), aimR=(0.95, 0.35, -0.15))

# --- struck, and his end --------------------------------------------------------------------------
REELED = STAND.but(hips=(-0.4, -1.4, -2.6), turn=(-12, 16, 5), back=(-18, 14, 6), head=(-20, 10, 10), slit=1.35,
                   handL=(16.4, 20.0, -3.0), poleL=(1.0, 0.0, -0.5), bend=(0.2, -0.1, -0.2),
                   handR=(-13.0, 25.0, 3.0), aimR=(-0.7, 0.6, 0.3), toeL=(-10, 24, 0), **fingers(0.0))
SPUN = REELED.but(all=(0, 1.0, -2.4), hips=(-1.0, -1.4, -3.0), turn=(-16, 38, 8), back=(-22, 30, 10),
                  head=(-24, 30, 14), handL=(12.0, 25.0, -9.0), handR=(-8.0, 29.0, 8.0), aimR=(-0.3, 0.9, 0.2),
                  footR=(-1.4, 2.4, -3.2), toeR=(28, -20, 0), slit=0.15)
SWERVED = STAND.but(all=(-8.0, 2.4, -2.4), turn=(8, 24, 14), back=(6, 14, 10), head=(8, -16, -8),
                    handL=(16.0, 20.0, 5.0), bend=(0.2, -0.3, 0.0), handR=(-7.0, 25.0, 7.0), loose=1,
                    toeL=(30, 12, 0), toeR=(34, -10, 0), slit=0.8)

# he drops out of the steam with the copper fist first
LANDS_AT = 20
FALLS_IN = STAND.but(all=(0, 70.0, 0), tumble=(34, 0, 0), turn=(8, -18, 0), back=(10, -14, 0), head=(-30, 20, 0),
                     handL=(7.0, 14.0, 14.0), poleL=(1.0, 0.3, -0.3), palm=(0.0, -0.3, -1.0), bend=(-0.2, -0.3, 0.4),
                     push=3.0, handR=(-12.6, 28.0, -5.0), poleR=(-1.0, -0.2, -0.5), aimR=(-0.5, 0.7, -0.5),
                     upR=(0.0, 0.5, 0.9), loose=1, footL=(0.6, 4.0, -3.0), footR=(-0.6, 2.0, -5.0),
                     toeL=(30, 14, 0), toeR=(34, -14, 0), slit=0, **fingers(1.0))
LANDS = SLAMMED.but(hips=(0.8, -7.8, 0.4), turn=(28, -6, -3), head=(-12, 6, 0), handL=(9.6, 8.6, 14.0),
                    bend=(-0.1, -0.5, 0.6), palm=(0.0, -0.3, -1.0), slit=0, **fingers(1.0))
RISEN = STAND.but(hips=(0.4, -1.4, 0.0), turn=(2, 2, -2), back=(4, -2, -2), head=(14, 22, 0), slit=0,
                  handL=(12.4, 17.6, 11.6), poleL=(1.0, -0.2, -0.3), palm=(-0.5, 0.0, -0.9), bend=(-0.3, 1.2, 0.0),
                  **fingers(0.0))
SHUT = RISEN.but(**fingers(1.0))
LOOKS_UP = SHUT.but(head=(-4, 0, 0), hips=(0.2, -0.4, 0.0), turn=(-4, 4, 0), back=(-10, 0, 0), slit=1.35,
                    handL=(13.6, 27.0, 6.0), bend=(-0.2, 1.6, 0.0), handR=(-13.0, 27.0, 4.0), aimR=(-0.3, 0.8, 0.5))

# the gauge bursts, he taps it, looks at the hand, and sits down
BURST_AT, TAPS_AT, PUFF_GOES, SITS_AT, OUT_AT = 10, (30, 40), 66, 82, 100
SHOWS = TIRED.but(hips=(0.4, -1.8, 0.0), turn=(10, 4, -3), back=(12, -4, -2), head=(24, 26, -6), slit=0.9,
                  handL=(8.6, 14.0, 12.4), poleL=(1.0, -0.1, -0.2), palm=(-0.1, -0.6, -0.8), bend=(-1.3, 0.8, 0.2),
                  handR=(-10.0, 22.0, 7.0), aimR=(0.2, 0.5, 0.8), upR=(0.2, 0.9, -0.4), **fingers(0.35))
STARTLED = SHOWS.but(hips=(-0.6, -1.0, -1.6), back=(-10, 6, 6), head=(-6, 16, 10), slit=1.35,
                     handL=(13.0, 19.0, 10.0), **fingers(0.0))
TAPS = SHOWS.but(handR=(1.0, 22.6, 12.4), poleR=(-1.0, -0.6, 0.0), aimR=(0.9, 0.0, 0.45), upR=(0.35, -0.75, 0.55),
                 back=(14, 6, -2), head=(28, 30, -8))
TAP_UP = TAPS.but(handR=(-1.0, 26.6, 12.0), upR=(0.5, 0.2, 0.84))
LOOKS = SHOWS.but(handL=(11.0, 15.6, 12.0), head=(12, 28, 12), bend=(-0.8, 2.0, 0.0), palm=(-0.2, 0.2, -1.0),
                  handR=(-10.4, 14.0, 5.0), aimR=(-0.3, -0.5, 0.8), upR=(0.4, 0.3, 0.4), slit=0.8, **fingers(0.6))
SITS = STAND.but(hips=(0.0, -10.6, -3.6), turn=(-14, 2, 0), back=(2, 2, -2), head=(2, 0, 4), slit=0.8,
                 handR=(-11.6, 7.0, 2.4), poleR=(-1.0, 0.5, -0.5), aimR=(-0.5, -0.4, 0.8), upR=(0.1, 0.3, 1.0),
                 handL=(17.4, 9.4, -1.6), poleL=(0.6, 0.9, -0.8), palm=(-0.6, -0.7, -0.2), bend=(0.1, 0.0, 0.7),
                 footL=(2.6, 0.8, 7.2), footR=(-2.6, 0.8, 6.4), toeL=(-72, 30, 0), toeR=(-70, -28, 0),
                 **fingers(0.3))
SLUMPED = SITS.but(hips=(0.0, -11.0, -3.8), turn=(-6, 2, 0), back=(26, 4, -6), head=(40, 6, 12), slit=0.0,
                   handR=(-11.2, 4.6, 4.0), handL=(16.6, 8.4, 0.6), **fingers(0.5))


def restless(deep=1.0):
    """He breathes, the great hand sways after him, the boiler hums and the fingers are never quite still."""
    def life(v, turn, frame):
        b, s = math.sin(2 * turn), math.sin(turn)
        v["hips"] = v["hips"] + (0.35 * s, 0.20 * deep * b, 0)
        v["back"] = v["back"] + (-1.5 * deep * b, 1.4 * s, 0.6 * math.sin(turn - 0.4))
        v["head"] = v["head"] + (1.3 * math.sin(2 * turn - 0.9), 4.0 * math.sin(turn - 0.6), 1.5 * s)
        late = math.sin(2 * turn - 1.5)
        v["handL"] = v["handL"] + (0.35 * math.sin(turn - 1.2), 0.55 * deep * late, 0.2 * math.sin(turn - 1.5))
        v["handR"] = v["handR"] + (0.0, 0.3 * math.sin(2 * turn - 0.5), 0.12 * b)
        for k, name in enumerate(("f1", "f2", "f3")):
            v[name] = v[name] + 0.14 * max(0.0, math.sin(2 * turn - 1.0 - 0.9 * k)) ** 3
        v["shake"] = v["shake"] + 0.14
        v["cap"] = v["cap"] + 0.18 * max(0.0, math.sin(4 * turn)) ** 6
    return life


def steaming(first, last, much=1.0, spout=0):
    def life(v, turn, frame):
        on = min(max((frame - first) / 4, 0), 1) * min(max((last - frame) / 6, 0), 1)
        if on > 0:
            v["steam"], v["spout"] = v["steam"] + much * on, np.asarray(spout)
    return life


def shaking(first, last, much):
    """The boiler builds up: it shakes, its lid jumps and the wheel turns."""
    def life(v, turn, frame):
        on = min(max((frame - first) / 6, 0), 1) * min(max((last - frame) / 6, 0), 1)
        v["shake"] = v["shake"] + much * on
        v["cap"] = v["cap"] + 1.5 * on * abs(math.sin(frame * 1.35))
        v["valve"] = v["valve"] + 26 * min(max(frame - first, 0), last - first)
    return life


def shaken_hand(first, last):
    """He shakes the hand that smokes."""
    def life(v, turn, frame):
        on = min(max((frame - first) / 3, 0), 1) * min(max((last - frame) / 4, 0), 1)
        v["handL"] = v["handL"] + (1.6 * on * math.sin(frame * 1.25), 1.0 * on * math.cos(frame * 1.25), 0)
        for k, name in enumerate(("f1", "f2", "f3")):
            v[name] = v[name] + 0.35 * on * math.sin(frame * 1.25 - 1 - k)
    return life


def lives(*all_of):
    def life(v, turn, frame):
        for one in all_of:
            one(v, turn, frame)
    return life


def hums(v, turn, frame):
    v["shake"] = v["shake"] + 0.14


def popped(at, high=2.4):
    """The lid jumps once."""
    def life(v, turn, frame):
        u = (frame - at) / 10
        if 0 < u < 1:
            v["cap"] = v["cap"] + high * 4 * u * (1 - u)
    return life


OVERDRIVE = Motion([(0, STAND), (16, BACKED.but(push=0.0, slit=0.9, f3=0.6, th=0.7)), (24, BACKED),
                    (PUNCH_AT - 4, BACKED.plus(hips=(0.3, -0.4, -0.5), handL=(0.4, 0.3, -1.0), push=-0.6)),
                    (PUNCH_AT + 2, PUNCHED, "fast"), (PUNCH_AT + 8, PUNCHED.plus(hips=(0, -0.3, 0.4), push=-0.6)),
                    (58, SETTLES), (66, SETTLES.plus(head=(4, -6, 0))), (84, STAND)],
                   life=lives(hums, trembling(12, PUNCH_AT - 2, 0.9), steaming(18, PUNCH_AT + 14, 1.0, 2),
                              shaking(10, PUNCH_AT, 0.45), popped(PUNCH_AT)))

MOTIONS = {
    "stand": Motion([(0, STAND), (120, STAND)], loop=True, life=restless()),
    "tired": Motion([(0, TIRED), (64, TIRED)], loop=True,
                    life=lives(restless(1.8), steaming(-9, 99, 0.55, 1))),
    "come": Motion([(0, FALLS_IN), (LANDS_AT - 2, FALLS_IN.but(all=(0, 9, 0), tumble=(24, 0, 0)), "even"),
                    (LANDS_AT, LANDS, "even"), (LANDS_AT + 5, LANDS.plus(hips=(0, -0.9, 0), back=(4, 0, 0))),
                    (32, LANDS.plus(head=(-22, 0, 0))), (48, RISEN), (54, RISEN.but(f1=1.0)),
                    (60, RISEN.but(f1=1.0, f2=1.0)), (66, RISEN.but(f1=1.0, f2=1.0, f3=1.0)), (72, SHUT),
                    (76, SHUT), (80, LOOKS_UP, "soft"), (94, LOOKS_UP.plus(back=(-3, 0, 0))), (116, STAND)],
                   life=lives(hums, popped(LANDS_AT, 3.0), steaming(LANDS_AT, 46, 0.8), popped(80),
                              steaming(80, 100, 1.0))),
    "spanner": Motion([(0, STAND), (14, COCKED), (THROW_AT - 5, COCKED.plus(hips=(0, -0.4, -0.4))),
                       (THROW_AT, FLUNG.but(held=0), "fast"), (THROW_AT + 8, FLUNG.plus(handR=(1.0, -2.0, -0.5))),
                       (CATCH_AT - 8, FLUNG.but(head=(-4, -10, 0), turn=(6, 6, 0), back=(8, 6, 0),
                                                handR=(-10.0, 27.0, 8.0), aimR=(-0.2, 0.8, 0.6),
                                                upR=(0.2, 0.5, 0.85))),
                       (CATCH_AT, CAUGHT.but(handR=(-10.6, 28.0, 7.0), upR=(0.1, 0.9, -0.4)), "even"),
                       (CATCH_AT + 5, CAUGHT, "soft"), (72, STAND)], life=hums),
    "overdrive": OVERDRIVE,
    "full steam": Motion([(0, STAND), (16, HOISTED), (SLAM_AT - 6, HOISTED.plus(back=(-4, 0, 0),
                                                                               handL=(0.5, 1.0, -1.0))),
                          (SLAM_AT, SLAMMED, "fast"), (SLAM_AT + 4, SLAMMED.plus(hips=(0, -0.7, 0))),
                          (SLAM_AT + 9, SLAMMED), (66, SLAMMED.plus(back=(-3, 0, 0), head=(-4, 0, 0))),
                          (82, SPENT), (104, SPENT.plus(head=(6, 0, 0), hips=(0, -0.3, 0))), (122, STAND)],
                         life=lives(hums, trembling(4, SLAM_AT - 2, 0.7), shaking(SLAM_AT, 70, 1.0),
                                    steaming(SLAM_AT, 66, 1.2, 0), steaming(76, 112, 0.9, 1), shaken_hand(84, 102),
                                    trembling(SLAM_AT, 64, 0.8))),
    "guard": Motion([(0, SHIELD), (14, SHIELD.plus(hips=(0, 0.3, 0))), (22, BLOWS), (34, BLOWS.plus(head=(3, 2, 0))),
                     (40, WIPES), (48, WIPED), (60, SHIELD)], loop=True, life=hums),
    "hit": Motion([(0, STAND), (5, REELED.but(handL=(15.0, 15.0, 2.0)), "soft"), (11, REELED), (28, STAND)],
                  life=lives(hums, popped(2, 1.6))),
    "great hit": Motion([(0, STAND), (6, SPUN.but(handL=(16.0, 17.0, 0.0)), "soft"), (12, SPUN),
                         (20, SPUN.plus(hips=(0, -1.2, 0))), (46, STAND)], life=lives(hums, popped(3, 3.0))),
    "dodge": Motion([(0, STAND), (7, SWERVED.but(handL=(13.0, 15.0, 2.0)), "soft"), (13, SWERVED),
                     (30, STAND)], life=hums),
    "fall": Motion([(0, TIRED), (BURST_AT, TIRED.plus(hips=(0, -0.4, 0))), (BURST_AT + 5, STARTLED, "soft"),
                    (24, SHOWS), (TAPS_AT[0] - 3, TAP_UP), (TAPS_AT[0], TAPS, "fast"), (TAPS_AT[0] + 4, TAP_UP),
                    (TAPS_AT[1], TAPS, "fast"), (TAPS_AT[1] + 5, SHOWS), (56, LOOKS),
                    (PUFF_GOES + 4, LOOKS.plus(head=(-2, -8, -10))), (SITS_AT - 6, LOOKS.plus(hips=(0, -1.6, -1.0))),
                    (SITS_AT, SITS, "fast"), (SITS_AT + 6, SITS.plus(hips=(0, 0.9, 0))), (SITS_AT + 11, SITS),
                    (OUT_AT + 10, SLUMPED), (158, SLUMPED)],
                   life=lives(steaming(BURST_AT, 60, 0.9, 1), popped(PUFF_GOES, 3.2), popped(SITS_AT, 1.4),
                              shaking(PUFF_GOES - 10, PUFF_GOES, 0.6))),
}
FINE = (0.07, 190.0, 0.012)


def stamped(motion):
    """In every motion the clock runs, and past the frame the gauge bursts it stays burst."""
    life, ends = motion.life, motion is MOTIONS["fall"]

    def all_of_it(v, turn, frame):
        for name in ("steam", "shake", "cap", "valve", "push", "f1", "f2", "f3", "th"):
            v[name] = np.asarray(v[name], float)
        v["clock"] = frame
        if life:
            life(v, turn, frame)
        if ends and frame >= BURST_AT:
            v["burst"] = 1
    motion.life = all_of_it
    return motion


for _motion in MOTIONS.values():
    stamped(_motion)

def pinned(world, rig, turns, moved, joint, at, turn):
    """Puts a joint at a place and turned a way whatever its parent does."""
    r, p = world[rig.joints[joint][0]]
    step = rig.at[joint] - rig.at[rig.joints[joint][0]]
    moved[joint] = r.T @ (at - p) - step
    turns[joint] = r.T @ turn


def fist_of(values):
    """Where his right fist is in a pose."""
    rig = Rig(joints())
    turns, moved, _ = FRAME.stance(rig, values)
    r, p = rig.world(turns, moved)["handR"]
    return p + r @ (GRIP - rig.at["handR"])


FLIGHT = (fist_of(MOTIONS["spanner"].at(THROW_AT)), fist_of(MOTIONS["spanner"].at(CATCH_AT)), MEETS / SIZE)


def flight(u):
    """Where the thrown spanner is, 0 to 1 of the way out and back: out past his right side, home past his left."""
    start, end, goal = FLIGHT
    home = start if u < 0.5 else end
    far = math.sin(math.pi * u) ** 0.8
    at = home + (goal - home) * far
    return at + (-30.0 * math.sin(2 * math.pi * u), 6.0 * math.sin(2 * math.pi * u) ** 2, 0.0)


def besides(rig, v, turns, moved, sizes):
    frame = float(v["clock"])
    # the fingers of the copper hand
    axis = BACK[:, 0]
    for name in ("f1", "f2", "f3"):
        much = float(np.clip(v[name], 0, 1))
        turns[name + "a"] = about(axis, -(6 + 74 * much))
        turns[name + "b"] = about(axis, -(8 + 88 * much))
    much = float(np.clip(v["th"], 0, 1))
    way = BACK @ unit((0.72, 0.68, -0.14))
    to = BACK @ unit((-0.45, 0.15, -1.0))
    axis = unit(np.cross(way, to))
    turns["tha"] = about(axis, 4 + 48 * much)
    turns["thb"] = about(axis, 6 + 62 * much)
    moved["handL"] = moved["ram"] = unit(WRISTL - ELBOWL) * float(v["push"])
    # the boiler hums, its lid jumps, the wheel turns
    shake = float(v["shake"])
    moved["boiler"] = np.array([0.22 * math.sin(frame * 2.6), 0.18 * math.sin(frame * 3.4), 0.0]) * shake
    turns["boiler"] = turned(1.1 * shake * math.sin(frame * 2.9), 0, 2.2 * shake * math.sin(frame * 2.1))
    cap = float(v["cap"])
    moved["cap"] = np.array([0.0, cap * 0.8, 0.0])
    turns["cap"] = turned(5 * cap, 0, 8 * cap * math.sin(frame * 1.7))
    turns["valve"] = turned(0, float(v["valve"]), 0)
    # the light in the slit
    slit = float(v["slit"])
    sizes["slit"] = (1.0, max(slit, NONE), 1.0) if slit > 0.04 else NONE
    sizes["gauge"] = NONE if float(v["burst"]) > 0.5 else 1.0
    low = float(np.clip((-2 - v["hips"][1]) / 8, 0, 1))         # his thighs push the apron out
    turns["apron1"] = turned(-74 * low, 0, 0)
    seated = float(np.clip((-8 - v["hips"][1]) / 2, 0, 1))      # and sitting it lies flat over them
    turns["apron2"] = turned(-42 * low * (1 - seated) - 4 * seated, 0, 0)
    sizes["spanner"] = 1.0 if float(v["held"]) > 0.5 else NONE
    # the pistons over the elbow look at one another
    world = rig.world(turns, moved)
    for k, (above, below) in enumerate(PISTONS):
        cyl, rod = f"cyl{k + 1}", f"rod{k + 1}"
        (ra, pa), (rb, pb) = world["armL"], world["foreL"]
        a = pa + ra @ (above - rig.at["armL"])
        b = pb + rb @ (below - rig.at["foreL"])
        turns[cyl] = ra.T @ between(ra @ (below - above), b - a) @ ra
        turns[rod] = rb.T @ between(rb @ (above - below), a - b) @ rb
    # steam
    world = rig.world(turns, moved)
    steam, spout = float(v["steam"]), int(round(float(v["spout"])))
    if spout == 1:
        r, p = world["handL"]
        source = p + r @ (great((0, 4.0, 2.0)) - rig.at["handL"])
    else:
        r, p = world["boiler"]
        source = p + r @ ((CHIMNEY_TOP if spout == 0 else VALVE + (0.6, 0.8, -0.6)) - rig.at["boiler"])
    for k in range(PUFFS):
        u = (frame / (26.0 if spout == 1 else 18.0) + k / PUFFS) % 1.0
        drift = np.array([2.2 * math.sin(2.4 * k + 3 * u), (9.0 if spout == 1 else 14.0) * u,
                          1.8 * math.cos(1.7 * k + 2 * u) - (3.0 * u if spout != 1 else -1.0 * u)])
        if spout == 1:
            drift[0] += 3.0 * math.sin(5.1 * k)
        big = min(steam, 1.4) * (0.35 + 1.05 * u) * math.sin(math.pi * min(u * 1.1 + 0.05, 1.0)) ** 0.7
        pinned(world, rig, turns, moved, f"puff{k}", source + drift, np.eye(3))
        sizes[f"puff{k}"] = max(big, NONE) if steam > 0.02 else NONE
    # the spanner in the air
    u = float(v["fly"])
    if 0.0 < u < 1.0:
        sizes["fly"] = 1.5
        pinned(world, rig, turns, moved, "fly", flight(u), turned(12 * math.sin(frame), frame * 74.0, 0))
    else:
        sizes["fly"] = NONE
        pinned(world, rig, turns, moved, "fly", np.array([0.0, 20.0, 0.0]), np.eye(3))


def flies(motion, first, last):
    life = motion.life

    def all_of_it(v, turn, frame):
        life(v, turn, frame)
        v["fly"] = (frame - first) / (last - first) if first < frame < last else 0.0
        v["held"] = 0.0 if first <= frame < last else 1.0
    motion.life = all_of_it


flies(MOTIONS["spanner"], THROW_AT, CATCH_AT)

PLAYER = People(MOTIONS, None, SPRINGS)
PLAYER.stance = lambda rig, v: FRAME.stance(rig, v, lambda *a: besides(rig, *a))
play, world_of, where = PLAYER.play, PLAYER.world_of, PLAYER.where
