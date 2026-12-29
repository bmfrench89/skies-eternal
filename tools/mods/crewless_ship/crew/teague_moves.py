"""How Mossy Teague moves: planted like a cask, his ladle upright beside him, and everything about him wobbles after.

He faces +z, where the party is, and his left is +x; the ladle is in his right hand, on -x. people.py says what the
values of a pose are (upR is the way the ladle points from his fist); his besides those: `slide` how far the ladle
has slid through the fist, `drop` how far it is from the fist, `spin` how far it has turned there; `held` 1 the pot
is off his head and in his left hand, `tip` how far its mouth is tipped forward (180: as he wears it), `down` 1 it
lies on the deck behind him, `soup` how much is in it; `hot` the glow of the ladle's bowl; `jig` how far his belly
is thrown.
"""

import math

import numpy as np

from teague_body import BOWL, BOWL_AT, GRIP_L, HAND, HANDLE, HAT, HOLD, joints, on_ladle    # noqa: F401
from teague_shape import FRAME
from people import People, breathing, trembling, turned, unit      # noqa: I001  (it finds the folder of the next)
from bones import Motion, Pose, Rig, Spring, about, hand_at_rest

AT = Rig(joints()).at
ALONG = -hand_at_rest(FRAME.elbow, FRAME.wrist, -1)[:, 0]       # the way the ladle's handle points at rest
SEAT = np.array([0.0, 2.9, -6.4])       # where the pot's middle is when he sits on it

SPRINGS = [Spring("gut", (0.0, -1.0, 8.5), stiff=0.24, slow=0.80, most=11.0),
           Spring("lantern", (0.0, -4.2, 0.0), stiff=0.12, slow=0.80, most=48.0, hangs=0.9),
           Spring("apron1", (0.0, -3.0, 0.5), stiff=0.20, slow=0.72, most=30.0),
           Spring("apron2", (0.0, -3.2, 0.0), stiff=0.17, slow=0.74, most=34.0)]
for _name, _x in (("beardM", 0.0), ("beardL", 1.0), ("beardR", -1.0)):
    SPRINGS += [Spring(_name + "1", (_x, -4.2, 2.8), stiff=0.24, slow=0.74, most=15.0),
                Spring(_name + "2", (_x * 0.6, -4.8, 1.2), stiff=0.18, slow=0.77, most=22.0)]

STAND = Pose(all=(0, 0, 0), tumble=(0, 0, 0), hips=(0.0, -0.4, 0.0), turn=(0, 8, 0), back=(-3, -3, 0),
             head=(5, -5, -3),
             handR=(-13.4, 17.8, 4.6), poleR=(-1.0, -0.2, -0.7), aimR=(0.35, -0.1, 1.0), upR=(-0.14, 1.0, 0.10),
             handL=(8.6, 16.6, 7.4), poleL=(1.0, 0.1, -0.4), palm=(-0.7, 0.0, -0.7), bend=(-0.7, -0.2, 0.2),
             footL=(0.9, 0, 0.7), footR=(-0.9, 0, -0.4), toeL=(0, 20, 0), toeR=(0, -22, 0), loose=0,
             slide=0, drop=(0, 0, 0), spin=0, held=0, tip=180, down=0, soup=0, hot=0, jig=0)
TIRED = STAND.but(hips=(0.0, -2.2, 0.2), turn=(10, 4, 3), back=(18, -2, 3), head=(12, 4, 6),
                  handR=(-9.4, 17.0, 9.2), poleR=(-1.0, 0.0, -0.5), aimR=(0.3, 0.2, 1.0), upR=(-0.06, -1.0, 0.20),
                  handL=(7.6, 9.8, 7.6), poleL=(1.0, 0.3, -0.4), palm=(0.0, -0.3, -1.0), bend=(-0.3, -0.6, 0.2),
                  footL=(1.6, 0, 1.0), footR=(-1.6, 0, -0.8))

# --- a ladle of stew, slung -----------------------------------------------------------------------
SCOOPS = STAND.but(hips=(-0.6, -2.6, 0.4), turn=(12, -14, 0), back=(20, -12, -6), head=(12, -6, 0),
                   handR=(-11.4, 17.0, 6.6), poleR=(-1.0, 0.1, -0.7), aimR=(0.2, 0.3, 1.0), upR=(-0.15, -0.90, 0.55),
                   handL=(11.6, 20.0, 1.0), poleL=(1.0, -0.2, -0.8), palm=(-0.3, -0.8, 0.0), bend=(0.2, 0.2, 0.3),
                   footL=(1.5, 0, 2.4), footR=(-1.5, 0, -1.6))
WOUND_UP = SCOOPS.but(hips=(-0.8, -1.0, -1.8), turn=(-6, -34, -2), back=(-14, -20, -4), head=(-4, 30, 0),
                      handR=(-12.4, 27.0, -1.6), poleR=(-1.0, -0.4, -0.6), aimR=(-0.2, 1.0, 0.3),
                      upR=(-0.25, 0.45, -1.0),
                      handL=(8.0, 22.6, 8.6), poleL=(1.0, -0.6, -0.2), palm=(-0.2, -0.9, 0.0), bend=(-0.3, 0.1, 0.5))
SLINGS = SCOOPS.but(hips=(0.4, -1.4, 2.0), turn=(8, 18, 0), back=(12, 16, 2), head=(2, -20, 0),
                    handR=(-7.6, 27.6, 8.2), poleR=(-1.0, -0.2, 0.0), aimR=(0.3, -0.5, 1.0), upR=(0.12, 0.60, 1.0),
                    handL=(11.4, 17.0, -2.6), poleL=(1.0, 0.0, -0.8), palm=(-0.4, -0.6, 0.4), bend=(0.2, -0.3, -0.4),
                    footL=(1.5, 0, 3.0))
FOLLOWED = SLINGS.but(hips=(0.6, -2.0, 2.4), turn=(14, 30, 0), back=(18, 20, 4), head=(6, -38, 0),
                      handR=(-2.6, 20.8, 10.6), aimR=(0.3, 0.3, 1.0), upR=(0.55, -0.20, 1.0))

# --- yesterday's stew: the pot comes off his head -------------------------------------------------
REACHES = STAND.but(hips=(0.0, -0.8, 0.0), turn=(0, 6, 0), back=(0, -2, 0), head=(8, -4, 0),
                    handL=(6.6, 32.0, 0.6), poleL=(1.0, -0.5, -0.2), palm=(-1.0, -0.1, 0.0), bend=(-0.7, 0.4, 0.0),
                    handR=(-13.2, 19.0, 4.6))
LIFTED = REACHES.but(held=1, handL=(7.3, 31.9, 0.8), head=(10, -2, 3))
SHOWS = STAND.but(held=1, tip=0, soup=1, hips=(0.0, -0.9, -0.3), turn=(0, 0, 0), back=(3, 0, 0), head=(20, 12, 4),
                  handL=(7.4, 20.2, 9.6), poleL=(1.0, -0.3, -0.5), palm=(-1.0, 0.0, 0.0), bend=(-0.25, 0.0, 0.7),
                  handR=(-6.6, 27.4, 8.2), poleR=(-1.0, -0.3, -0.4), aimR=(0.6, 0.4, 0.7), upR=(0.62, -0.75, 0.2))
STIRS = SHOWS.but(hips=(0.0, -1.8, -0.2), back=(9, -4, -2), head=(24, 10, 6))
SWUNG_BACK = SHOWS.but(hips=(1.2, -2.4, -1.8), turn=(2, 40, 4), back=(-4, 24, 6), head=(0, -30, 0), tip=-8,
                       handL=(11.8, 19.4, -3.4), poleL=(1.0, 0.0, -0.6), palm=(-0.5, 0.0, 1.0),
                       bend=(0.2, -0.2, -0.3),
                       handR=(-10.8, 22.0, 7.2), aimR=(0.0, 0.3, 1.0), upR=(-0.6, 0.8, 0.2),
                       footL=(1.6, 0, -1.6), footR=(-1.6, 0, 2.2), toeL=(0, 34, 0))
HEAVES = SHOWS.but(hips=(-0.6, -1.6, 2.6), turn=(10, -12, -2), back=(8, -10, -4), head=(-8, 10, 0), tip=96,
                   handL=(12.8, 25.0, 8.8), poleL=(1.0, -0.5, 0.0), palm=(-1.0, 0.2, 0.0), bend=(0.0, 0.2, 0.8),
                   handR=(-12.8, 20.0, -1.0), poleR=(-1.0, 0.0, -0.8), aimR=(0.2, 0.0, 1.0), upR=(-0.6, 0.8, -0.2),
                   footL=(1.6, 0, 2.6), footR=(-1.6, 0, -1.8), toeR=(0, -30, 0))
EMPTIED = HEAVES.but(soup=0, tip=122, hips=(-0.8, -2.0, 2.4), turn=(10, -20, -2), back=(8, -14, -6),
                     handL=(11.6, 28.6, 8.4), bend=(-0.2, 0.4, 0.7))
PUTS_BACK = LIFTED.but(soup=0, hips=(0.0, -0.6, 0.0), head=(8, 0, 0))

# --- the hot ladle --------------------------------------------------------------------------------
RAISED = STAND.but(hips=(0.0, -1.4, -0.6), turn=(-2, 2, 0), back=(-10, 0, 0), head=(-6, 0, 0),
                   handR=(-4.0, 31.4, 5.0), poleR=(-1.0, -0.4, 0.0), aimR=(0.2, 0.2, 1.0), upR=(-0.22, 1.0, -0.20),
                   handL=(1.0, 28.0, 7.4), poleL=(1.0, -0.5, 0.0), palm=(-1.0, 0.0, -0.2), bend=(-0.8, 0.4, -0.1),
                   footL=(1.7, 0, 0.8), footR=(-1.7, 0, -0.6))
CROUCHED = RAISED.but(hips=(0.0, -4.2, -0.8), back=(-2, 0, 0), head=(2, 0, 0), handR=(-4.0, 28.0, 4.6),
                      handL=(1.0, 24.4, 7.2))
LEAPT = RAISED.but(all=(0, 6.5, 0), hips=(0, 0, -0.8), back=(-18, 0, 0), head=(-10, 0, 0), loose=1,
                   upR=(-0.15, 0.75, -0.7), footL=(1.4, 2.6, -1.2), footR=(-1.4, 2.6, -1.8), toeL=(36, 20, 0),
                   toeR=(36, -20, 0))
SMASHED = STAND.but(hips=(0.0, -4.6, 1.2), turn=(14, 0, 0), back=(26, 0, 0), head=(-12, 0, 0),
                    handR=(-4.2, 17.0, 11.4), poleR=(-1.0, 0.3, -0.3), aimR=(0.2, 0.6, 0.6), upR=(0.08, -0.66, 0.75),
                    handL=(1.6, 18.6, 9.4), poleL=(1.0, 0.2, -0.3), palm=(-0.6, 0.0, -0.6), bend=(-0.7, -0.2, 0.3),
                    footL=(2.2, 0, 2.2), footR=(-2.2, 0, -1.4))

# --- his own bowl ---------------------------------------------------------------------------------
SIPS = STAND.but(hips=(0.0, -0.6, -0.4), turn=(-2, 0, 0), back=(-8, -4, -2), head=(-12, -10, -6),
                 handR=(-8.0, 24.6, 9.0), poleR=(-1.0, -0.4, -0.2), aimR=(0.0, 0.3, -1.0), upR=(0.75, 0.47, -0.47),
                 slide=-8.6, handL=(6.4, 16.0, 9.0), palm=(-0.3, 0.0, -1.0), bend=(-1.0, 0.0, 0.1))
GLUGS = SIPS.but(back=(-16, -4, -2), head=(-24, -8, -6), handR=(-8.0, 26.0, 8.6), upR=(0.80, 0.36, -0.46))
WIPES = STAND.but(hips=(0.0, -0.6, 0.0), turn=(0, -4, 0), head=(4, 10, -6), handL=(5.6, 25.4, 8.8),
                  poleL=(1.0, -0.4, 0.0), palm=(0.0, -0.2, -1.0), bend=(-1.0, 0.3, 0.0))
WIPED = WIPES.but(head=(8, -12, 6), handL=(-0.6, 23.0, 10.4), bend=(-1.0, -0.3, -0.1))
PATS = STAND.but(hips=(0.0, -0.2, 0.2), back=(-12, 0, 0), head=(-10, 0, 5), handL=(5.4, 17.8, 10.0),
                 poleL=(1.0, -0.1, -0.3), palm=(-0.2, 0.0, -1.0), bend=(-0.9, -0.2, 0.0))

# --- how he comes ---------------------------------------------------------------------------------
FALLS_IN = STAND.but(all=(0, 90.0, 0), back=(-4, 0, 0), head=(16, 0, 0), loose=1, drop=(0, 36.0, 0),
                     handR=(-13.6, 30.0, 2.0), poleR=(-1.0, -0.3, 0.0), aimR=(0.0, 0.0, 1.0), upR=(-0.5, 1.0, 0.0),
                     handL=(13.6, 30.0, 2.0), poleL=(1.0, -0.3, 0.0), palm=(0.0, -0.2, 1.0), bend=(0.2, 0.4, 0.0),
                     footL=(1.4, 2.2, 1.2), footR=(-1.4, 1.0, -0.6), toeL=(24, 14, 0), toeR=(30, -14, 0))
THUDS = STAND.but(hips=(0, -5.0, 0), turn=(8, 0, 0), back=(16, 0, 0), head=(14, 0, 0), drop=(0, 34.0, 0),
                  handR=(-14.6, 17.0, 5.0), upR=(-0.3, 1.0, 0.1), handL=(14.0, 16.0, 4.0), palm=(0.0, -1.0, 0.0),
                  bend=(0.4, -0.2, 0.2), footL=(2.4, 0, 0.8), footR=(-2.4, 0, -0.6))
BOUNCES = THUDS.but(all=(0, 4.2, 0), hips=(0, -0.4, 0), back=(-4, 0, 0), head=(-10, 0, 0), drop=(0, 24.0, 0), loose=1,
                    handL=(14.0, 24.0, 4.0), footL=(2.0, 0.6, 0.8), footR=(-2.0, 0.6, -0.6))
CATCHES = STAND.but(hips=(0, -1.0, 0), head=(-22, -20, 0), back=(-6, -8, 0), handR=(-13.0, 23.0, 5.6),
                    handL=(12.0, 18.0, 3.0), palm=(0.0, -0.6, 0.4), bend=(0.2, -0.2, 0.2))
CAUGHT = CATCHES.but(hips=(0, -2.6, 0), head=(-4, -16, 0), handR=(-13.2, 19.4, 5.2), drop=(0, 0, 0))
LAUGHS = STAND.but(hips=(0.0, -0.6, 0.4), turn=(-4, 0, 0), back=(-18, 0, 0), head=(-20, 0, 0),
                   handR=(-7.8, 16.6, 10.0), poleR=(-1.0, -0.2, -0.3), aimR=(1.0, -0.1, 0.1), upR=(-0.55, 0.82, 0.12),
                   handL=(5.8, 16.6, 10.2), poleL=(1.0, -0.2, -0.3), palm=(-0.2, 0.1, -1.0), bend=(-0.9, 0.0, 0.1),
                   footL=(1.6, 0, 0.8), footR=(-1.6, 0, -0.6))

# --- struck, on guard, and at his end -------------------------------------------------------------
GUARDED = STAND.but(hips=(0.0, -2.8, -0.8), turn=(8, -6, 0), back=(12, 0, 0), head=(12, 4, 0),
                    handR=(-9.2, 23.6, 9.0), poleR=(-1.0, -0.4, 0.0), aimR=(0.0, 0.0, 1.0), upR=(0.95, 0.35, 0.12),
                    handL=(8.0, 25.4, 8.6), poleL=(1.0, -0.6, 0.0), palm=(0.0, -0.1, 1.0), bend=(-0.6, 0.6, 0.0),
                    footL=(1.8, 0, 1.4), footR=(-1.8, 0, -1.2))
REELED = STAND.but(hips=(0.4, -1.0, -2.2), turn=(-10, 10, 4), back=(-14, 12, 6), head=(-14, 18, 10), jig=-8,
                   handR=(-14.8, 23.0, 3.0), upR=(-0.6, 0.9, 0.0), handL=(12.6, 25.0, 3.6), poleL=(1.0, -0.4, -0.2),
                   palm=(-0.1, 0.0, 1.0), bend=(0, 0.6, 0), toeL=(-10, 20, 0))
SPUN = REELED.but(all=(0, 1.0, -2.4), hips=(1.2, -1.2, -2.8), turn=(-14, 30, 10), back=(-20, 26, 10),
                  head=(-18, 40, 16), jig=-10, handR=(-11.0, 30.0, 4.0), upR=(-0.3, 0.6, -0.8),
                  handL=(12.0, 28.0, -2.0), footR=(-1.2, 2.4, -2.8), toeR=(28, -20, 0))
SWERVED = STAND.but(all=(9.0, 2.2, -1.8), turn=(4, -20, -14), back=(4, -10, -10), head=(4, 0, 8), loose=1,
                    handR=(-9.0, 22.0, 9.0), upR=(-0.5, 0.9, 0.2), handL=(13.0, 24.0, 0.0), palm=(0.0, -0.8, 0.4),
                    toeL=(26, 14, 0), toeR=(32, -14, 0), footL=(0.6, 0.6, 0), footR=(-1.6, 0, 0))
TOTTERS = REELED.but(hips=(0.4, -1.4, -0.8), turn=(-6, 0, 5), back=(-6, 0, 7), head=(-6, 6, 12), jig=0,
                     handR=(-13.0, 16.0, 6.0), upR=(-0.2, 1.0, 0.1), handL=(9.6, 22.0, 6.0), palm=(-1.0, 0, 0))
UNPOTS = LIFTED.but(soup=0, hips=(0.0, -1.0, 0.0), handL=(7.3, 31.3, 2.0), back=(4, 0, 0), head=(14, 0, 0),
                    handR=(-13.0, 16.4, 6.0))
LOOKS = SHOWS.but(soup=0, hips=(0.0, -1.6, -0.4), back=(14, 0, 0), head=(30, 16, 4), tip=-38,
                  handR=(-12.4, 15.0, 7.0), aimR=(0.35, -0.1, 1.0), upR=(-0.14, 1.0, 0.1))
SHAKES = LOOKS.but(tip=132, head=(22, 18, -10), handL=(7.0, 24.0, 9.0), bend=(-0.3, 0.3, 0.7))
SIGHS = LOOKS.but(head=(38, -4, 0), back=(22, 0, 0), hips=(0.0, -2.4, -0.6))
SETS = SIGHS.but(hips=(0.0, -3.0, -2.0), turn=(8, 24, 0), back=(16, 14, 4), head=(20, 34, 0), tip=60,
                 handL=(12.0, 14.0, -5.0), poleL=(1.0, 0.2, -0.3), palm=(-0.4, -0.9, 0.0), bend=(0.0, -0.6, -0.4))
SITS = STAND.but(held=1, down=1, hips=(0.0, -2.4, -5.4), turn=(-6, 0, 0), back=(8, 0, 0), head=(14, 0, 0),
                 handR=(-11.6, 13.0, 4.0), aimR=(0.4, 0.0, 1.0), upR=(-0.12, 1.0, 0.06),
                 handL=(6.6, 11.8, 4.0), poleL=(1.0, 0.0, -0.6), palm=(0.0, -1.0, 0.0), bend=(-0.2, -0.2, 0.7),
                 footL=(1.6, 0, 1.2), footR=(-1.6, 0, 1.0), toeL=(0, 30, 0), toeR=(0, -30, 0))
SLUMPED = SITS.but(hips=(0.0, -2.9, -5.6), turn=(4, 0, 0), back=(24, 0, 3), head=(34, 6, 8),
                   handR=(-11.4, 11.2, 5.6), upR=(-0.28, 1.0, 0.20), handL=(5.0, 9.4, 5.6))

SLUNG_AT, STEW_AT, SMASH_AT = 31, 71, 45
LANDS_AT, CATCH_AT, SITS_AT = 18, 40, 98
POT_OFF, POT_ON = 14, 101


def stirring(first, last):
    """The bowl goes round in the pot, and his whole body with it."""
    pot = np.array([1.3, 19.2, 9.5])

    def life(v, turn, frame):
        on = min(max((frame - first + 4) / 4, 0), 1) * min(max((last + 4 - frame) / 4, 0), 1)
        if on <= 0:
            return
        a = 2 * math.pi * (frame - first) / ((last - first) / 2)
        swing = np.array([math.cos(a), 0.0, math.sin(a)])
        hand = v["handR"] + swing * 1.5 * on
        way = pot + swing * 1.4 - (hand + (1.4, 0, 1.4))        # the handle goes through the fist, ahead of the wrist
        v["handR"] = hand
        v["upR"] = v["upR"] * (1 - on) + unit(way) * on
        v["slide"] = v["slide"] + (np.linalg.norm(way) - BOWL_AT) * on
        v["hips"] = v["hips"] + swing * 0.9 * on
        v["back"] = v["back"] + np.array([2.5 * math.sin(a), 0, -3.5 * math.cos(a)]) * on
        v["head"] = v["head"] + np.array([0, 0, 6 * math.cos(a - 0.8)]) * on
    return life


def shaking(first, last, much):
    """He laughs, or gulps: up and down, and the belly with it."""
    def life(v, turn, frame):
        on = min(max((frame - first) / 4, 0), 1) * min(max((last - frame) / 5, 0), 1) * much
        beat = math.sin(frame * 0.95)
        v["jig"] = v["jig"] + 6.5 * on * beat
        v["hips"] = v["hips"] + (0, 0.45 * on * beat, 0)
        v["back"] = v["back"] + (1.6 * on * beat, 0, 0)
        v["head"] = v["head"] + (-2.6 * on * beat, 0, 1.5 * on * math.sin(frame * 0.47))
        for hand in ("handR", "handL"):
            v[hand] = v[hand] + (0, 0.35 * on * beat, 0.2 * on * beat)
    return life


def puffing(deep, sway):
    breathe = breathing(deep, sway)

    def life(v, turn, frame):
        breathe(v, turn, frame)
        v["jig"] = v["jig"] + 1.6 * deep * math.sin(turn - 1.0)
    return life


def pats(v, turn, frame):
    if 52 <= frame <= 66:
        u = abs(math.sin((frame - 52) * math.pi / 7))
        v["handL"] = v["handL"] + (0.6 * u, 0.3 * u, 2.2 * u)
        v["jig"] = v["jig"] + 5 * (1 - u)


def all_of(*lives):
    def life(v, turn, frame):
        for one in lives:
            one(v, turn, frame)
    return life


MOTIONS = {
    "stand": Motion([(0, STAND), (110, STAND)], loop=True, life=puffing(1.3, 0.6)),
    "tired": Motion([(0, TIRED), (56, TIRED)], loop=True, life=puffing(2.4, 0.2)),
    "come": Motion([(0, FALLS_IN), (LANDS_AT, THUDS.but(drop=(0, 40.0, 0)), "fast"),
                    (LANDS_AT + 3, THUDS.plus(hips=(0, -0.6, 0))), (LANDS_AT + 9, BOUNCES, "soft"),
                    (LANDS_AT + 15, THUDS.but(hips=(0, -3.4, 0), drop=(0, 17.0, 0)), "fast"),
                    (CATCH_AT - 5, CATCHES.but(drop=(0, 12.0, 0), spin=-200)),
                    (CATCH_AT, CAUGHT.but(spin=-360), "even"),
                    (CATCH_AT + 7, STAND.but(spin=-360, head=(8, -24, 0))), (58, LAUGHS.but(spin=-360)),
                    (86, LAUGHS.but(spin=-360)), (106, STAND.but(spin=-360))], life=shaking(56, 92, 1.2)),
    "sling": Motion([(0, STAND), (13, SCOOPS), (17, SCOOPS.plus(handR=(1.2, 0, 1.0), hips=(0, -0.4, 0))),
                     (26, WOUND_UP), (SLUNG_AT, SLINGS, "fast"), (SLUNG_AT + 7, FOLLOWED, "soft"),
                     (50, FOLLOWED.plus(hips=(0, 0.6, -0.4))), (70, STAND)]),
    "stew": Motion([(0, STAND), (11, REACHES), (POT_OFF - 1, REACHES), (POT_OFF, LIFTED.but(held=1), "even"),
                    (19, LIFTED.but(tip=110, soup=0, handL=(10.6, 29.0, 6.0))),
                    (20, SHOWS.but(tip=80, handL=(10.0, 27.0, 7.6)),
                                                                                "even"),
                    (29, SHOWS), (33, STIRS), (55, STIRS), (64, SWUNG_BACK),
                    (68, SWUNG_BACK.plus(hips=(0.3, -0.5, -0.3))),
                    (STEW_AT, HEAVES, "fast"), (STEW_AT + 6, EMPTIED, "soft"), (84, EMPTIED.plus(hips=(0, 0.6, 0))),
                    (POT_ON - 2, PUTS_BACK), (POT_ON - 1, PUTS_BACK), (POT_ON, REACHES, "even"), (116, STAND)],
                   life=stirring(31, 57)),
    "slam": Motion([(0, STAND), (16, RAISED), (30, RAISED.but(hot=1, back=(-13, 0, 0))), (35, CROUCHED.but(hot=1)),
                    (40, LEAPT.but(hot=1), "soft"), (SMASH_AT, SMASHED.but(hot=1), "fast"),
                    (SMASH_AT + 4, SMASHED.but(hot=1, hips=(0, -5.4, 1.2))), (60, SMASHED.but(hot=0.3)),
                    (84, STAND)], life=trembling(16, 36, 1.3)),
    "eats": Motion([(0, STAND), (13, SIPS), (20, GLUGS), (36, GLUGS), (41, SIPS), (46, WIPES), (52, WIPED),
                    (56, PATS), (70, PATS.plus(head=(4, 0, 0))), (86, STAND)],
                   life=all_of(shaking(16, 40, 0.6), pats)),
    "guard": Motion([(0, GUARDED), (60, GUARDED)], loop=True, life=puffing(0.7, 0.2)),
    "hit": Motion([(0, STAND), (5, REELED, "soft"), (10, REELED), (28, STAND)]),
    "great hit": Motion([(0, STAND), (6, SPUN, "soft"), (15, SPUN), (44, STAND)]),
    "dodge": Motion([(0, STAND), (8, SWERVED, "soft"), (15, SWERVED), (30, STAND)]),
    "fall": Motion([(0, TIRED), (10, TOTTERS, "soft"), (22, UNPOTS.but(held=0)), (23, UNPOTS, "even"),
                    (34, LOOKS), (46, LOOKS.plus(head=(2, -10, 0))), (55, SHAKES), (60, SHAKES.but(tip=108)),
                    (65, SHAKES), (74, SIGHS), (84, SETS), (SITS_AT, SITS),
                    (SITS_AT + 7, SITS.plus(hips=(0, 0.7, 0))),
                    (SITS_AT + 13, SITS), (128, SLUMPED), (150, SLUMPED)], life=trembling(4, 20, 1.2)),
}
FINE = (0.05, 150.0, 0.01)


def dripping(motion):
    """In every motion something green goes on dripping from the ladle."""
    life, rounds = motion.life, max(1, round((motion.frames - 1) / 30))

    def all_of_it(v, turn, frame):
        v["drip"] = np.asarray(turn * rounds / (2 * math.pi))
        if life:
            life(v, turn, frame)
    motion.life = all_of_it
    return motion


for _motion in MOTIONS.values():
    dripping(_motion)


def besides(v, turns, moved, sizes):
    hand, _ = rig_world(turns, moved, "handR")
    turns["ladle"] = about(hand.T @ unit(np.cross(hand @ ALONG, (0.0, 1.0, 0.01))), float(v["spin"]))
    moved["ladle"] = ALONG * float(v["slide"]) + hand.T @ v["drop"]
    # the drop: it swells at the lip of the bowl, lets go and falls
    bowl, _ = rig_world(turns, moved, "ladle")
    u = float(v["drip"]) % 1.0
    swell, falls = min(u / 0.55, 1.0), max(u - 0.55, 0.0) / 0.45
    turns["drip"] = bowl.T
    moved["drip"] = bowl.T @ np.array([0.0, -2.3 - 0.5 * swell - 9.0 * falls * falls, 0.0])
    sizes["drip"] = max(swell * (1 - falls ** 3), 0.02)
    sizes["hot"] = max(float(v["hot"]), 0.004)
    held = float(v["held"]) > 0.5
    sizes["hat"] = sizes["pot"] = 1.0
    sizes["hat" if held else "pot"] = 0.004
    sizes["tuft"] = 1.0 if held else 0.004
    sizes["soup"] = max(float(v["soup"]), 0.004)
    # the pot: by its ring in his left hand, upright but for how he tips it, or on the deck under him
    left, place = rig_world(turns, moved, "handL")
    grip = place + left @ (GRIP_L - AT["handL"])
    down, tip = float(np.clip(v["down"], 0, 1)), float(v["tip"])
    lean = turned(tip + (180 - tip) * down, 0, 0)
    middle = (grip - lean @ HOLD) * (1 - down) + SEAT * down
    middle = middle + (0.0, 4.0 * down * (1 - down), 0.0)
    turns["pot"] = left.T @ lean
    moved["pot"] = left.T @ (middle - place) - (AT["pot"] - AT["handL"])
    turns["gut"] = turned(float(v["jig"]), 0, 0)
    # a beard does not go into its own chest when he looks down
    look = turns["neck"] @ turns["head"]
    nod = max(math.degrees(math.asin(np.clip(-look[1, 2], -1, 1))), 0.0)
    for name in ("beardM", "beardL", "beardR"):
        turns[name + "1"] = turned(-0.8 * nod, 0, 0)
    low = float(np.clip((-1.6 - v["hips"][1]) / 3, 0, 1))       # his knees push the apron out
    turns["apron1"] = turned(-34 * low, 0, 0)
    turns["apron2"] = turned(-20 * low, 0, 0)


def rig_world(turns, moved, joint):
    return RIG.world(turns, moved)[joint]


RIG = Rig(joints())


def stance(rig, v):
    over = unit(v["upR"])       # the ladle goes where upR says, and the fist turns to suit it
    aim = v["aimR"] - over * (v["aimR"] @ over)
    if np.linalg.norm(aim) < 0.15:
        aim = np.cross(over, (1.0, 0.0, 0.0))
    v["aimR"] = unit(aim)
    return FRAME.stance(rig, v, besides)


PLAYER = People(MOTIONS, stance, SPRINGS)
play, world_of, where = PLAYER.play, PLAYER.world_of, PLAYER.where
