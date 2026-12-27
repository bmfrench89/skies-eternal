"""How Hayate moves: on clogs, on the wing, and with a fan that makes the wind.

He faces +z, where the party is, and his left is +x; his fan is in his right hand, on -x. A hand is where its wrist
is; `fan` is the way the fan points and `flat` the way its face looks; `palm` is the way his open left hand looks and
`bend` where its fingers go besides on along the arm. `turn` is how his hips lean and turn, `back` how his back bends
on from there, both in degrees: forward, to his left, to his right side; `head` is the way he looks. A foot is how
far it stands from where it is at rest; with `loose` 1 it hangs from his hips instead of standing.

`all` moves all of him, `tumble` turns all of him about his middle. A wing is (how far it is shut, how far back it
is, how far up, how far its outer half comes forward, how far its feathers spread), feathers.py. `blown` 1: his
conch is in his left hand and not at his belt. `gust` turns the wind that shields him, once and again in every
motion, and `calm` 1 lays it: he can fall with both crows still standing.
"""

import math

import numpy as np

from bones import Motion, Player, Pose, Rig, Spring, about, hand_at_rest, limb_turns, part_of, turned, unit
from hayate_body import WINGS
from hayate_shape import ANKLE, ELBOW, HIP, KNEE, SHOULDER, WRIST

SPRINGS = [
    Spring("mane1", (0.0, -4.6, -1.2), stiff=0.18, slow=0.74, most=36.0, hangs=0.35, behind=("chest", -0.4)),
    Spring("mane2", (0.0, -4.6, -0.6), stiff=0.17, slow=0.74, most=30.0, hangs=0.25, behind=("chest", -0.6)),
    Spring("mane3", (0.0, -7.0, -2.6), stiff=0.16, slow=0.74, most=34.0, behind=("waist", -1.0)),
    Spring("beard", (0.0, -5.0, 1.2), stiff=0.20, slow=0.74, most=40.0, hangs=0.3, behind=("chest", 9.0)),
    Spring("sash", (0.0, -6.5, 1.2), stiff=0.14, slow=0.76, most=60.0, hangs=0.6),
    Spring("conch", (0.0, -3.0, 0.4), stiff=0.16, slow=0.72, most=36.0, hangs=0.5),
    Spring("fantail", (0.0, -3.0, 0.0), stiff=0.14, slow=0.76, most=170.0, hangs=1.0),
]
for _s in ("L", "R"):
    SPRINGS += [Spring("lock" + _s, (0.0, -6.5, 1.0), stiff=0.18, slow=0.73, most=40.0, hangs=0.5),
                Spring("sleeve" + _s, (0.0, -4.0, 0.0), stiff=0.18, slow=0.72, most=70.0, hangs=0.7)]

SHUT, HALF, OPEN = (0.90, 26, 0, 6, 0), (0.55, 20, 4, 6, 0), (0.0, 4, 6, 12, 4)
STAND = Pose(all=(0, 0, 0), tumble=(0, 0, 0), hips=(0.4, -0.35, 0.0), turn=(1, 12, -2), back=(-3, -8, 3),
             head=(5, 0, 2),
             handR=(-6.2, 21.6, 6.4), poleR=(-1.0, -0.8, -0.3), fan=(-0.34, 1.0, 0.18), flat=(0.35, 0.0, 1.0),
             handL=(6.7, 19.6, 0.7), poleL=(1.0, 0.0, -0.9), palm=(-1.0, 0.2, 0.2), bend=(-0.5, -0.9, 0.7),
             footL=(1.0, 0, 1.4), footR=(-0.8, 0, -1.0), toeL=(0, 18, 0), toeR=(0, -22, 0), loose=0,
             wingL=(0.80, 24, 0, 6, 0), wingR=(0.80, 24, 0, 6, 0), blown=0, gust=0, calm=0)
TIRED = STAND.but(hips=(0.0, -1.7, 0.4), turn=(12, 6, 2), back=(24, -4, 3), head=(18, -2, 5),
                  handR=(-7.4, 16.4, 5.4), poleR=(-1.0, 0.2, -0.6), fan=(-0.50, -0.62, 0.62), flat=(0.2, 0.6, 0.7),
                  handL=(4.6, 14.9, 4.8), poleL=(1.0, 0.4, -0.3), palm=(0.0, -1.0, 0.0), bend=(-0.2, -0.6, 0.5),
                  wingL=(0.62, 34, -16, 10, -10), wingR=(0.62, 34, -20, 10, -10))

# --- on the wing: he goes over the board without touching it --------------------------------------
FLYING = STAND.but(all=(0, 4.0, 0), hips=(0, 0, 0), turn=(44, 0, 0), back=(-16, 0, 0), head=(2, 0, 0),
                   handR=(-10.4, 19.6, -1.4), poleR=(-1.0, 0.4, -0.6), fan=(-0.40, 0.10, -1.0), flat=(0.0, 1.0, 0.0),
                   handL=(10.0, 19.0, -2.0), poleL=(1.0, 0.4, -0.6), palm=(0.0, -1.0, 0.0), bend=(0, 0, 0),
                   footL=(0.0, 0.8, 0.4), footR=(0.0, -0.4, -0.2), toeL=(40, 6, 0), toeR=(46, -6, 0), loose=1,
                   wingL=(0.06, 14, 12, 8, 2), wingR=(0.06, 14, 12, 8, 2))

# --- the fan across the one beside him ------------------------------------------------------------
WOUND = STAND.but(hips=(-0.6, -1.3, -1.0), turn=(2, -34, 0), back=(0, -30, 3), head=(6, 4, 0),
                  handR=(-9.4, 26.6, -3.8), poleR=(-1.0, -0.4, -0.2), fan=(-0.45, 0.85, -0.55), flat=(0.9, 0.0, 0.5),
                  handL=(5.2, 23.6, 8.0), poleL=(1.0, -0.6, 0.0), palm=(0.1, -0.2, 1.0), bend=(-0.1, 0.8, 0.0),
                  footL=(1.4, 0, 2.6), footR=(-1.4, 0, -2.2), wingL=(0.50, 12, 8, 4, 0), wingR=(0.30, 40, 10, 0, 0))
STRUCK = WOUND.but(hips=(0.8, -1.9, 2.6), turn=(12, 36, 0), back=(14, 30, -4), head=(10, -4, 0),
                   handR=(3.4, 18.2, 9.6), poleR=(-1.0, -0.1, 0.2), fan=(0.95, -0.20, 0.62), flat=(-0.5, 0.1, 0.85),
                   handL=(9.8, 22.8, -3.6), poleL=(1.0, 0.0, -0.8), palm=(0.2, -0.2, -1.0), bend=(0.3, 0.3, -0.4),
                   footL=(1.6, 0, 5.0), footR=(-1.6, 0, -2.6), toeR=(14, -24, 0),
                   wingL=(0.14, 34, 10, 6, 4), wingR=(0.10, -8, 4, 20, 4))

# --- the gale: three sweeps of the fan, each larger, and both wings with the last -----------------
DRAWN = STAND.but(hips=(0.6, -2.4, -0.8), turn=(12, 34, 0), back=(16, 30, 0), head=(10, -8, 0),
                  handR=(3.0, 17.2, 6.2), poleR=(-1.0, -0.2, 0.1), fan=(0.98, -0.18, -0.10), flat=(0.0, 0.3, 1.0),
                  handL=(7.4, 20.8, 4.6), poleL=(1.0, -0.2, -0.4), palm=(-0.3, -0.6, 0.7), bend=(0, 0.4, 0.5),
                  footL=(2.0, 0, 1.6), footR=(-2.2, 0, -1.8), wingL=(0.30, 38, 8, 0, 0), wingR=(0.30, 38, 8, 0, 0))
SWEPT = DRAWN.but(hips=(-0.8, -1.2, 0.6), turn=(4, -30, 0), back=(0, -28, 3), head=(4, 2, 0),
                  handR=(-12.4, 25.4, 3.2), poleR=(-1.0, -0.6, 0.0), fan=(-0.90, 0.62, 0.30), flat=(0.3, 0.0, 1.0),
                  handL=(4.4, 24.2, 7.6), palm=(0.0, -0.3, 1.0), bend=(0, 0.8, 0.0),
                  wingL=(0.10, 4, 10, 14, 4), wingR=(0.10, 40, 14, -6, 4))
BACK = DRAWN.but(hips=(0.8, -1.4, 1.0), turn=(8, 32, 0), back=(6, 30, -3), head=(6, -4, 0),
                 handR=(4.6, 21.4, 8.4), fan=(0.92, 0.36, 0.42), flat=(-0.4, 0.0, 1.0), handL=(11.0, 22.4, 0.4),
                 poleL=(1.0, 0.0, -0.8), palm=(0.0, -0.4, 1.0), bend=(0.3, 0.6, 0.0),
                 wingL=(0.10, 40, 14, -6, 4), wingR=(0.10, 4, 10, 14, 4))
HIGH = STAND.but(all=(0, 1.2, 0), hips=(0, 0.6, -1.4), turn=(-8, 0, 0), back=(-22, 0, 0), head=(-10, 0, 0),
                 handR=(-6.8, 35.4, -1.0), poleR=(-1.0, -0.2, 0.2), fan=(-0.10, 0.75, -0.80), flat=(0.0, 0.75, 0.7),
                 handL=(9.6, 31.4, 2.0), poleL=(1.0, -0.4, 0.0), palm=(0.0, 0.0, 1.0), bend=(0.2, 0.7, 0.0),
                 footL=(1.0, 0.0, 2.4), footR=(-1.0, 0.0, -1.6), toeL=(16, 12, 0), toeR=(22, -14, 0),
                 wingL=(0.0, 46, 26, -14, 8), wingR=(0.0, 46, 26, -14, 8))
LOOSED = STRUCK.but(all=(0, 0, 0), hips=(0.2, -3.0, 3.2), turn=(24, 0, 0), back=(26, -4, 0), head=(4, 0, 0),
                    handR=(-3.8, 16.4, 11.4), poleR=(-1.0, 0.1, 0.0), fan=(0.06, 0.10, 1.0), flat=(0.0, 1.0, -0.1),
                    handL=(9.4, 18.6, 6.4), poleL=(1.0, 0.0, -0.6), palm=(0.0, -0.9, 0.5), bend=(0.1, 0.2, 0.6),
                    footL=(1.8, 0, 5.2), footR=(-1.8, 0, -3.0), toeR=(16, -22, 0),
                    wingL=(0.04, -34, -2, 30, 6), wingR=(0.04, -34, -2, 30, 6))

# --- the conch ------------------------------------------------------------------------------------
REACHED = STAND.but(hips=(0.4, -0.7, 0.2), turn=(4, -8, 0), back=(8, -6, 2), head=(16, 14, 0),
                    handL=(5.6, 17.0, 3.6), poleL=(1.0, 0.2, -0.8), palm=(-0.8, 0.3, -0.5), bend=(0.0, -0.4, 0.3),
                    handR=(-8.0, 18.8, 4.6), fan=(-0.66, 0.70, 0.30), flat=(0.3, 0.0, 1.0))
LIFTED = STAND.but(hips=(0.0, 0.0, 0.2), turn=(-2, -4, 0), back=(-6, -2, 0), head=(-4, 0, 0),
                   handL=(5.6, 26.6, 9.0), poleL=(1.0, -0.9, 0.0), palm=(0.0, 1.0, -0.25), bend=(-1.6, 0.2, 0.3),
                   handR=(-9.0, 21.0, 4.0), fan=(-0.70, 0.74, 0.20), flat=(0.2, 0.0, 1.0), blown=1, wingL=HALF,
                   wingR=HALF)
BLOWS = LIFTED.but(hips=(0.0, 0.3, 0.0), turn=(-3, 0, 0), back=(-9, 0, 0), head=(-12, 0, 0),
                   handL=(3.7, 27.8, 3.2), palm=(0.1, 0.95, -0.25), bend=(-1.3, 0.3, 0.9),
                   handR=(-11.6, 25.6, 1.0), poleR=(-1.0, -0.5, -0.4), fan=(-0.78, 0.70, -0.10), flat=(0.0, 0.0, 1.0),
                   wingL=(0.0, 18, 22, 0, 6), wingR=(0.0, 18, 22, 0, 6))

# --- the scythe: once about himself, and a blade of wind leaves the fan ----------------------------
COILED = DRAWN.but(hips=(0.4, -3.0, 0.0), turn=(14, 46, 0), back=(18, 34, 0), head=(12, 0, 0),
                   wingL=(0.86, 8, 0, 24, 0), wingR=(0.86, 8, 0, 24, 0))
WHIRL = STAND.but(all=(0, 3.4, 0), tumble=(0, -220, 0), hips=(0, 0, 0), turn=(0, 0, 0), back=(-4, 0, 0),
                  head=(2, 0, 0),
                  handR=(-13.4, 25.0, 0.6), poleR=(-0.2, -1.0, -0.2), fan=(-1.0, 0.10, 0.10), flat=(0.0, 0.2, 1.0),
                  handL=(12.6, 24.0, 0.0), poleL=(0.2, -1.0, -0.2), palm=(0, 0, 1.0), bend=(0.2, 0, 0),
                  footL=(-0.6, 0.6, 0.6), footR=(0.6, -0.4, -0.4), toeL=(34, 4, 0), toeR=(40, -4, 0), loose=1,
                  wingL=(0.10, 20, 4, 0, 0), wingR=(0.10, 20, 4, 0, 0))
CUTS = STRUCK.but(tumble=(0, -360, 0), handR=(-1.2, 24.4, 11.6), fan=(0.34, 0.30, 1.0), flat=(-0.9, 0.2, 0.3),
                  hips=(0.4, -1.6, 2.6),
                  handL=(10.6, 24.0, -2.0), wingL=(0.06, 30, 14, 0, 6), wingR=(0.06, 30, 14, 0, 6))

# --- the falling star: he goes up out of sight, and comes down again where he stood ---------------
LOW = STAND.but(hips=(0, -4.2, -0.4), turn=(22, 0, 0), back=(26, 0, 0), head=(2, 0, 0),
                handR=(-9.6, 14.0, 3.4), poleR=(-1.0, 0.2, -0.4), fan=(-0.84, -0.20, 0.30), flat=(0.3, 0.2, 1.0),
                handL=(8.6, 13.4, 4.6), poleL=(1.0, 0.2, -0.4), palm=(0.0, -1.0, 0.1), bend=(0, 0, 0.4),
                footL=(1.6, 0, 1.2), footR=(-1.6, 0, -0.8), wingL=(0.10, 6, 34, 6, 4), wingR=(0.10, 6, 34, 6, 4))
RISES = FLYING.but(all=(0, 26.0, 0), turn=(6, 0, 0), back=(-8, 0, 0), head=(-30, 0, 0),
                   handR=(-4.6, 35.6, 1.0), poleR=(-1.0, 0.0, 0.2), fan=(0.10, 1.0, 0.05), flat=(0.0, 0.0, 1.0),
                   handL=(7.4, 17.4, -1.4), toeL=(56, 4, 0), toeR=(60, -4, 0),
                   wingL=(0.02, 10, -34, 14, -6), wingR=(0.02, 10, -34, 14, -6))
GONE = RISES.but(all=(0, 170.0, 0), wingL=(0.9, 30, 0, 0, 0), wingR=(0.9, 30, 0, 0, 0))
FALLS = STAND.but(all=(0, 120.0, 0), turn=(0, 0, 0), back=(4, 0, 0), head=(20, 0, 0), loose=1,
                  handR=(-9.4, 29.6, 2.0), fan=(-0.4, 1.0, 0.0), flat=(0.0, 0.0, 1.0), handL=(9.4, 29.6, 2.0),
                  poleL=(1.0, -0.3, 0.0),
                  palm=(0.0, -0.2, 1.0), bend=(0.2, 0.4, 0.0), toeL=(20, 6, 0), toeR=(24, -6, 0),
                  wingL=(0.30, 24, 40, 0, 0), wingR=(0.30, 24, 40, 0, 0))
BRAKES = FALLS.but(all=(0, 9.0, 0), wingL=(0.0, 0, 34, 24, 8), wingR=(0.0, 0, 34, 24, 8))
LANDS = LOW.but(hips=(0, -3.0, 0), turn=(12, 0, 0), back=(14, 0, 0), head=(6, 0, 0),
                wingL=(0.06, 8, 24, 10, 4), wingR=(0.06, 8, 24, 10, 4))
SPREAD = STAND.but(hips=(0.0, 0.0, 0.4), turn=(-4, 0, 0), back=(-14, 0, 0), head=(-4, 0, 0),
                   handR=(-11.8, 27.4, 3.4), poleR=(-1.0, -0.6, -0.1), fan=(-0.62, 0.90, 0.10), flat=(0.0, 0.0, 1.0),
                   handL=(11.4, 25.4, 4.0), poleL=(1.0, -0.6, -0.1), palm=(0.0, 0.3, 1.0), bend=(0.2, 0.5, 0.0),
                   footL=(1.4, 0, 1.6), wingL=OPEN, wingR=OPEN)

# --- struck, on guard, and at his end -------------------------------------------------------------
GUARDED = STAND.but(hips=(0.0, -2.2, -0.6), turn=(10, 0, 0), back=(18, 0, 0), head=(6, 0, 0),
                    handR=(-3.6, 22.6, 7.2), fan=(0.20, 1.0, 0.0), flat=(0.0, 0.0, 1.0), handL=(3.4, 21.6, 6.8),
                    poleL=(1.0, -0.6, 0.0),
                    palm=(0.0, 0.0, 1.0), bend=(-0.2, 0.9, 0.0), footL=(1.8, 0, 1.4), footR=(-1.8, 0, -0.8),
                    wingL=(0.62, -58, 4, 44, 0), wingR=(0.62, -58, 4, 44, 0))
REELED = STAND.but(hips=(0.6, -0.8, -2.4), turn=(-10, 14, 4), back=(-16, 16, 6), head=(-14, 22, 8),
                   handR=(-10.6, 25.4, 3.4), fan=(-0.70, 0.60, 0.40), flat=(0.4, 0.0, 1.0), handL=(11.6, 24.6, 2.6),
                   poleL=(1.0, -0.4, -0.2),
                   palm=(-0.1, 0.0, 1.0), bend=(0, 0.6, 0), toeL=(-10, 16, 0), wingL=(0.34, 10, 14, 10, 4),
                   wingR=(0.30, 34, 18, 6, 4))
SPUN = REELED.but(all=(0, 1.0, -2.0), hips=(1.4, -1.0, -3.0), turn=(-14, 36, 10), back=(-22, 32, 10),
                  head=(-18, 46, 14),
                  handR=(-7.0, 29.0, 7.0), handL=(10.4, 27.6, -5.0), footR=(-1.4, 2.2, -3.2), toeR=(28, -20, 0),
                  wingL=(0.10, 44, 30, -10, 8), wingR=(0.06, -14, 26, 20, 8))
SWERVED = STAND.but(all=(8.4, 3.0, -2.6), hips=(0, 0, 0), turn=(6, -30, -16), back=(6, -14, -10), head=(6, 0, 0),
                    handR=(-3.6, 22.6, 7.6), handL=(9.8, 20.0, -2.0), palm=(0.0, -0.8, 0.4), loose=1,
                    toeL=(30, 10, 0), toeR=(36, -10, 0), wingL=(0.10, 0, 36, 10, 4), wingR=(0.40, 30, -10, 10, 0))
TORN = REELED.but(all=(0, 5.0, -2.0), hips=(0, 0, 0), turn=(-14, 0, 6), back=(-26, 0, 6), head=(-34, 6, 10), loose=1,
                  handR=(-11.4, 28.0, 1.0), fan=(-0.80, 0.60, -0.30), flat=(0.4, 0.0, 1.0), handL=(11.4, 28.4, 0.0),
                  bend=(0.2, 0.6, 0),
                  toeL=(34, 8, 0), toeR=(40, -8, 0), wingL=(0.0, 18, 40, -4, 14), wingR=(0.0, 18, 34, -4, 14))
DROPS = TORN.but(all=(0, 1.4, -1.0), turn=(8, 0, 2), back=(6, 0, 2), head=(6, 4, 4), calm=1,
                 wingL=(0.16, 10, 52, 10, 8), wingR=(0.16, 10, 52, 10, 8))
KNEELS = TIRED.but(hips=(0.0, -7.0, 0.6), turn=(8, 0, 0), back=(18, 0, 0), head=(14, 0, 0), calm=1,
                   handR=(-8.2, 12.2, 6.4), fan=(-0.40, -0.40, 0.90), flat=(0.0, 1.0, 0.4), handL=(4.4, 11.6, 6.4),
                   footL=(0.6, 0.6, -2.2), footR=(-0.6, 0.6, -2.2), toeL=(66, 8, 0), toeR=(66, -8, 0),
                   wingL=(0.40, 20, -10, 16, 0), wingR=(0.40, 20, -14, 16, 0))
BOWED = KNEELS.but(hips=(0.0, -7.6, 0.0), turn=(18, 0, 0), back=(42, 0, 0), head=(58, 0, 0),
                   handR=(-7.0, 7.4, 9.6), fan=(0.10, -0.06, 1.0), flat=(0.0, 1.0, 0.0), handL=(5.0, 6.6, 10.0),
                   poleL=(1.0, 0.6, -0.2),
                   wingL=(0.72, 40, -22, 10, -10), wingR=(0.72, 40, -26, 10, -10))


def breathing(deep, sway=0.4, fanning=0.0, stir=1.0):
    def life(v, turn, frame):
        b = math.sin(turn)
        v["hips"] = v["hips"] + (sway * math.sin(turn), 0.12 * deep * b, 0)
        v["back"] = v["back"] + (-1.8 * deep * b, 1.5 * sway * math.sin(turn), 0)
        v["head"] = v["head"] + (1.2 * math.sin(turn - 0.8), 3.0 * sway * math.sin(turn - 0.6), 0)
        for hand in ("handR", "handL"):
            v[hand] = v[hand] + (0.0, 0.4 * deep * math.sin(turn - 0.5), 0.12 * deep * b)
        v["fan"] = v["fan"] + (0.0, 0.0, 0.16 * fanning * math.sin(4 * turn))      # he fans himself
        v["flat"] = v["flat"] + (0.16 * fanning * math.sin(4 * turn - 0.6), 0.0, 0.0)
        for k, wing in enumerate(("wingL", "wingR")):
            v[wing] = v[wing] + (0.02 * stir * math.sin(turn + k), 2.4 * stir * math.sin(turn - 0.4),
                                 1.8 * stir * math.sin(turn - 0.7), 0, 0)
    return life


def beating(first, last, deep, long, rise=0.8):
    """Beats of his wings between two frames, `long` frames each: forward and down, and back with the tips behind."""
    def life(v, turn, frame):
        on = min(max((frame - first) / 6, 0), 1) * min(max((last - frame) / 6, 0), 1) * deep
        a = 2 * math.pi * (frame - first) / long
        for wing in ("wingL", "wingR"):
            v[wing] = v[wing] + (0.05 * on * (1 - math.cos(a)), -26 * on * math.sin(a), -15 * on * math.cos(a - 0.5),
                                 18 * on * math.sin(a - 0.9), 0)
        v["all"] = v["all"] + (0, rise * on * math.cos(a - 1.2), 0)
    return life


def trembling(first, last, much):
    def life(v, turn, frame):
        on = min(max((frame - first) / 5, 0), 1) * min(max((last - frame) / 6, 0), 1) * much
        for k, name in enumerate(("handR", "handL")):
            v[name] = v[name] + (0.2 * on * math.sin(frame * 2.7 + k), 0.24 * on * math.cos(frame * 2.2 + 2 * k), 0)
        v["head"] = v["head"] + (1.2 * on * math.sin(frame * 2.9), 1.4 * on * math.cos(frame * 2.3), 0)
        for k, wing in enumerate(("wingL", "wingR")):
            v[wing] = v[wing] + (0, 2.0 * on * math.sin(frame * 2.1 + k), 2.4 * on * math.cos(frame * 1.7 + k), 0, 0)
    return life


def both(*lives):
    def life(v, turn, frame):
        for one in lives:
            one(v, turn, frame)
    return life


FLY_FRAMES, FLY_SPEED = 20, 2.2             # a beat of his wings, and how far he goes a frame
FAN_LANDS, SWEEPS, CALLS, CUT_LEAVES = 26, (38, 56, 74), 34, 34
LEAPS, HE_LANDS, OPENS = 18, 82, 30

MOTIONS = {
    "stand": Motion([(0, STAND), (120, STAND)], loop=True, life=breathing(1.0, fanning=1.0)),
    "tired": Motion([(0, TIRED), (60, TIRED)], loop=True, life=breathing(2.2, 0.2)),
    "come": Motion([(0, FALLS.but(all=(0, 130, 0), tumble=(0, 720, 0), wingL=SHUT, wingR=SHUT)),
                    (22, FALLS.but(all=(0, 24, 0), tumble=(0, 60, 0), wingL=SHUT, wingR=SHUT), "even"),
                    (OPENS, BRAKES, "soft"), (44, BRAKES.but(all=(0, 5.0, 0))), (52, LANDS, "fast"),
                    (58, LANDS.plus(hips=(0, -0.3, 0))), (76, SPREAD), (94, SPREAD.plus(back=(-2, 0, 0))),
                    (118, STAND)],
                   life=beating(30, 52, 0.7, 11)),
    "fly": Motion([(0, FLYING), (FLY_FRAMES, FLYING)], loop=True, life=beating(-100, 1000, 1.0, FLY_FRAMES)),
    "strike": Motion([(0, STAND), (14, WOUND), (19, WOUND.plus(hips=(0, -0.2, -0.4))), (FAN_LANDS, STRUCK, "fast"),
                      (36, STRUCK.plus(hips=(0, -0.2, 0.2))), (58, STAND)]),
    "gale": Motion([(0, STAND), (18, DRAWN), (28, DRAWN.plus(hips=(0, -0.3, 0))), (SWEEPS[0], SWEPT, "fast"),
                    (44, SWEPT),
                    (SWEEPS[1], BACK, "fast"), (60, BACK), (68, HIGH), (SWEEPS[2] - 4, HIGH),
                    (SWEEPS[2] + 2, LOOSED, "fast"),
                    (96, LOOSED.plus(hips=(0, -0.2, 0))), (120, STAND)], life=trembling(78, 100, 0.8)),
    "call": Motion([(0, STAND), (13, REACHED), (18, REACHED.but(blown=1)), (28, LIFTED), (CALLS, BLOWS), (74, BLOWS),
                    (88, REACHED.but(blown=1)), (90, REACHED), (106, STAND)], life=trembling(CALLS, 78, 1.0)),
    "scythe": Motion([(0, STAND), (14, COILED), (18, COILED), (30, WHIRL, "even"), (CUT_LEAVES, CUTS, "even"),
                      (50, CUTS.plus(hips=(0, -0.2, 0))), (74, STAND.but(tumble=(0, -360, 0)))]),
    "star": Motion([(0, STAND), (12, LOW), (LEAPS, LOW.plus(hips=(0, -0.3, 0))), (24, RISES, "even"),
                    (32, GONE, "fast"),
                    (62, GONE), (64, FALLS, "even"), (72, FALLS.but(all=(0, 26, 0)), "even"), (77, BRAKES, "soft"),
                    (HE_LANDS, LANDS, "fast"), (90, LANDS), (112, STAND)]),
    "guard": Motion([(0, GUARDED), (60, GUARDED)], loop=True, life=breathing(0.6, 0.2, stir=0.6)),
    "hit": Motion([(0, STAND), (5, REELED, "soft"), (10, REELED), (26, STAND)]),
    "great hit": Motion([(0, STAND), (6, SPUN, "soft"), (15, SPUN), (42, STAND)]),
    "dodge": Motion([(0, STAND), (7, SWERVED, "soft"), (14, SWERVED), (28, STAND)]),
    "fall": Motion([(0, TIRED), (14, TORN, "soft"), (38, TORN.plus(all=(0, 1.0, 0)).but(calm=0.8)),
                    (48, DROPS, "fast"),
                    (56, KNEELS, "even"), (66, KNEELS), (84, BOWED), (100, BOWED)],
                   life=both(beating(8, 44, 0.8, 9, 0.5), trembling(10, 46, 1.4))),
}


def shielded(motion):
    """In every motion the wind that shields him goes round him, about once in two seconds."""
    life, rounds = motion.life, max(1, round((motion.frames - 1) / 60))

    def all_of_it(v, turn, frame):
        v["gust"] = np.asarray(math.degrees(turn) * rounds)
        if life:
            life(v, turn, frame)
    motion.life = all_of_it
    return motion


for _motion in MOTIONS.values():
    shielded(_motion)

# His hair, sash, sleeves and wings hang on 50 joints of their own, which swing all the time: kept a little less fine.
FINE = (0.05, 150.0, 0.01)
MIDDLE = np.array([0.0, 20.0, 0.0])         # what he tumbles about


def stance(rig: Rig, v):
    """(turns, moved, sizes) of the rig's joints for the values of a pose."""
    whole = turned(*v["tumble"])
    turns = {"base": whole, "wind": turned(0, float(v["gust"]), 0), "pelvis": turned(*v["turn"])}
    moved = {"base": v["all"] + MIDDLE - whole @ MIDDLE, "pelvis": v["hips"]}
    for name in ("belly", "waist", "chest"):
        turns[name] = turned(*(v["back"] / 3))
    turns["fan"] = np.eye(3)
    world = rig.world({**turns, "base": np.eye(3)}, {"pelvis": v["hips"]})
    chest, _ = world["chest"]
    look = chest.T @ turned(*v["head"])
    turns["neck"] = part_of(look, 0.4)
    turns["head"] = turns["neck"].T @ look
    pelvis = world["pelvis"]
    for s, side in (("L", 1), ("R", -1)):
        flip = (side, 1, 1)
        start = world["arm" + s][1]
        arm, fore, way = limb_turns(start, v["hand" + s], v["pole" + s],
                                    (SHOULDER * flip, ELBOW * flip, WRIST * flip))
        turns["arm" + s] = chest.T @ arm
        turns["fore" + s] = arm.T @ fore
        if side < 0:                    # the fist: the fan goes out on the thumb's side
            thumb = unit(v["fan"])
            y = unit(way - thumb * (way @ thumb))
            hand = np.column_stack([-thumb, y, np.cross(-thumb, y)])
            face = v["flat"] - thumb * (v["flat"] @ thumb)
            twist = math.atan2(np.cross(hand[:, 2], face) @ thumb, hand[:, 2] @ face)
            turns["fan"] = about(-hand_at_rest(ELBOW, WRIST, side)[:, 0], math.degrees(twist))
        else:
            y = unit(way + v["bend"])
            z = -unit(v["palm"] - y * (v["palm"] @ y))
            hand = np.column_stack([np.cross(y, z), y, z])
        turns["hand" + s] = fore.T @ (hand @ hand_at_rest(ELBOW, WRIST, side).T)
        start, loose = world["thigh" + s][1], float(v["loose"])
        rest = ANKLE * flip + v["foot" + s]
        goal = rest * (1 - loose) + (pelvis[1] + pelvis[0] @ (rest - rig.at["pelvis"])) * loose
        yaw = turned(0, v["toe" + s][1], 0)
        ahead = part_of(pelvis[0], loose) @ yaw
        thigh, shin, _ = limb_turns(start, goal, ahead @ np.array([0.12 * side, 0.12, 1.0]),
                                    (HIP * flip, KNEE * flip, ANKLE * flip))
        turns["thigh" + s] = pelvis[0].T @ thigh
        turns["shin" + s] = thigh.T @ shin
        turns["foot" + s] = shin.T @ part_of(pelvis[0], loose) @ turned(*v["toe" + s])
        turns.update(WINGS.turns(side, *map(float, v["wing" + s])))
    blown = float(np.clip(v["blown"], 0, 1)) > 0.5
    wind = 1.0 - 0.996 * float(np.clip(v["calm"], 0, 1))
    return turns, moved, {"horn": 1.0 if blown else 0.004, "conch": 0.004 if blown else 1.0,
                          "wind": (wind, wind * wind, wind)}


PLAYER = Player(MOTIONS, stance, SPRINGS)
play, world_of, where = PLAYER.play, PLAYER.world_of, PLAYER.where
