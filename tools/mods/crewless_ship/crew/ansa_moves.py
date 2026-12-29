"""How High Ansa moves: slow and craning while she looks, and very quick when she has seen what she wants.

She faces +z, where the party is, and her left is +x; the spyglass is in her right hand, on -x. people.py says what
the values of a pose are; hers besides those:

- `ext` 1 the spyglass drawn out, 0 shut; `slide`: how far it has slid through her fist towards the great lens, so
  that the fist is nearer the eye's end
- `hand`: the left one, 0 open, 1 a fist, 2 two fingers out; `darts`: the feathers it holds; `bell` 1 with the bell
  in it instead of on her hip, and `ring` how far the bell swings, in degrees
- `fling1` to `fling3`: how far each feather has flown to the one she means, 0 while she still has it
- `rope` 1 while there is a rope, and `rise` how far it has gone up; `fly`: how far the crow has passed over, 0 none;
  `drop`: how far the feather has fallen from her cap

holding() puts her right hand where the spyglass must be, and at_eye() puts the eyepiece to her eye.
"""

import math

import numpy as np

from ansa_body import (BIRD, EYEPIECE, GRIP_L, HAND, LENS, ROPE, TUBE, DRAWN, joints)
from ansa_shape import EYE, FRAME, HANDLE, WRIST
from people import SIZE, People, breathing, trembling, turned, unit    # noqa: I001  (it finds the folder of the next)
from bones import Motion, Pose, Rig, Spring, between, hand_at_rest, smooth

SPRINGS = [Spring("feather1", (0.8, 3.6, -1.0), stiff=0.20, slow=0.76, most=18.0),
           Spring("feather2", (0.5, 3.5, -2.5), stiff=0.14, slow=0.80, most=34.0),
           Spring("short1", (-0.8, -3.0, -1.4), stiff=0.14, slow=0.78, most=36.0, hangs=0.3),
           Spring("short2", (-0.6, -3.3, -0.6), stiff=0.12, slow=0.80, most=40.0, hangs=0.3),
           Spring("lantern", (0.0, -4.0, 0.0), stiff=0.12, slow=0.80, most=46.0, hangs=0.9),
           Spring("bell", (0.0, -2.4, 0.0), stiff=0.14, slow=0.78, most=40.0, hangs=0.9)]
_SCARF = ((1.8, -1.1, -2.5), (2.1, -2.1, -2.1), (2.4, -1.5, -2.1), (2.5, -0.8, -2.3), (2.1, -1.8, -2.4),
          (2.0, -1.5, -2.0))
for _k, _tip in enumerate(_SCARF):
    SPRINGS.append(Spring(f"scarf{_k + 1}", _tip, stiff=0.16 - 0.012 * _k, slow=0.76 + 0.012 * _k, most=34.0,
                          behind=("chest", 3.5)))
for _s in ("L", "R", "B"):
    SPRINGS += [Spring("tail" + _s + "1", (0.0, -3.0, 0.0), stiff=0.17, slow=0.74, most=40.0, hangs=0.55),
                Spring("tail" + _s + "2", (0.0, -3.0, 0.0), stiff=0.15, slow=0.76, most=36.0, hangs=0.4)]

RIG = Rig(joints())
LEFT_HOLE = GRIP_L - WRIST              # from the left wrist to the middle of its fist, at rest


def holding(pose, at, way, knuckle, **more):
    """Her right fist round the spyglass at `at`, the great lens towards `way`, the arm going on towards `knuckle`."""
    g = unit(way)
    y = unit(np.asarray(knuckle, float) - g * (g @ np.asarray(knuckle, float)))
    z = np.cross(-g, y)
    wrist = np.asarray(at, float) - HAND * (HANDLE[1] * y + HANDLE[2] * z)
    return pose.but(handR=wrist, aimR=y, upR=g, **more)


def head_of(pose):
    """(turn, place) of her head in a pose."""
    turns, moved, _ = FRAME.stance(RIG, pose.values)
    return RIG.world(turns, moved)["head"]


def at_eye(pose, knuckle=(0.7, 0.7, 0.0), slide=5.2, **more):
    """The spyglass at her right eye, the way her head looks."""
    r, p = head_of(pose)
    eye = p + r @ (EYE * (-1, 1, 1) + (0, 0, 1.0) - RIG.at["head"])
    way = r[:, 2]
    return holding(pose, eye - way * (EYEPIECE + slide), way, knuckle, slide=slide, ext=1, **more)


STAND = Pose(all=(0, 0, 0), tumble=(0, 0, 0), hips=(0.7, -0.45, 0.0), turn=(-2, 12, -5), back=(5, -8, 7),
             head=(6, 4, 7), handR=(0, 0, 0), poleR=(-1.0, -0.7, -0.5), aimR=(0, 0, 1), upR=(0, 1, 0),
             handL=(5.6, 24.6, 0.8), poleL=(1.0, 0.1, -0.9), palm=(-1.0, 0.1, 0.1), bend=(-0.8, -0.5, 0.5),
             footL=(1.2, 0, 2.0), footR=(-0.9, 0, -0.9), toeL=(0, 24, 0), toeR=(0, -24, 0), loose=0,
             ext=1, slide=2.0, hand=0, darts=0, fling1=0, fling2=0, fling3=0, bell=0, ring=0, rope=0, rise=0, fly=0,
             drop=0)
STAND = holding(STAND, (-7.3, 26.8, 3.4), (-0.20, 0.93, 0.30), (0.45, 0.1, 0.9))
TIRED = STAND.but(hips=(0.0, -2.8, -0.4), turn=(14, 6, 0), back=(30, -4, 3), head=(8, -6, 8),
                  handL=(3.4, 16.2, 6.2), poleL=(1.0, 0.4, -0.3), palm=(-0.2, -0.4, -1.0), bend=(-0.6, -0.4, 0.2),
                  footL=(1.6, 0, 1.6), footR=(-1.5, 0, -1.2), toeL=(0, -6, 0), toeR=(0, 6, 0))
TIRED = holding(TIRED, (-5.8, 17.0, 7.6), (-0.06, -1.0, 0.10), (0.3, 0.0, 1.0), slide=8.6, poleR=(-1.0, 0.3, -0.5))

# --- three feathers, one after another ------------------------------------------------------------
ASIDE = holding(STAND, (-7.6, 23.4, 0.6), (-0.45, 0.55, -0.70), (0.1, -0.5, 0.9), slide=3.0)
PLUCKS = ASIDE.but(hips=(0.3, -0.5, 0.0), turn=(0, -4, -2), back=(2, -4, 0), head=(14, 16, 14),
                   handL=(5.0, 38.6, 3.0), poleL=(1.0, -0.6, 0.1), palm=(-0.7, 0.0, -0.7), bend=(-0.7, 0.6, -0.1))
FANNED = ASIDE.but(hips=(0.4, -0.4, -0.2), turn=(-2, -10, -4), back=(-2, -10, 6), head=(6, 12, 12),
                   handL=(7.4, 31.6, 5.6), poleL=(1.0, -0.8, -0.1), palm=(-0.2, -0.1, 1.0), bend=(-0.2, 0.9, 0.0),
                   footL=(1.3, 0, 3.0), footR=(-1.2, 0, -1.8))
COCKED = FANNED.but(hips=(0.5, -0.8, -1.2), turn=(-6, 24, -2), back=(-8, 18, 4), head=(8, -4, 6),
                    handL=(7.6, 35.8, -2.2), poleL=(1.0, -0.2, -0.3), palm=(-0.2, -0.2, 1.0), bend=(0.0, 0.9, -0.5))
FLICKED = FANNED.but(hips=(0.0, -1.5, 1.8), turn=(12, -30, -2), back=(14, -18, 0), head=(6, 2, 4),
                     handL=(1.4, 30.6, 10.2), poleL=(1.0, -0.3, 0.2), palm=(-0.1, -1.0, 0.0), bend=(-0.1, -0.3, 1.0),
                     footL=(1.3, 0, 4.4), footR=(-1.4, 0, -2.4), toeR=(10, -34, 0))
FLICKS = (31, 40, 49)
FLIES = 7                               # frames a feather takes to the party
MEETS = np.array([0.0, 8.0, 80.0])      # where a blow meets the one she means, whom she faces, in the game's units

# --- eight bells ----------------------------------------------------------------------------------
TUCKED = holding(STAND, (-6.8, 24.4, 2.0), (-0.35, 0.90, -0.25), (0.3, -0.2, 0.95), slide=2.0)
UNHOOKS = TUCKED.but(hips=(0.5, -1.4, 0.0), turn=(6, 8, -6), back=(12, 6, 8), head=(20, 26, 8), hand=1,
                     handL=(5.2, 23.6, 3.2), poleL=(1.0, 0.2, -0.6), palm=(-1.0, 0.0, 0.0), bend=(0.0, -0.1, 1.2))
HOISTS = TUCKED.but(hips=(0.3, 0.1, 0.0), turn=(-4, -4, -3), back=(-8, -4, 2), head=(-12, 14, 4), hand=1, bell=1,
                    handL=(8.6, 40.6, 3.6), poleL=(1.0, -0.5, -0.2), palm=(-1.0, 0.0, 0.0), bend=(0.0, 0.1, 1.6),
                    footL=(2.0, 0, 1.6), footR=(-1.8, 0, -1.0))
PUTS_BACK = UNHOOKS.but(head=(10, 12, 4), bell=1)
WHISTLES = TUCKED.but(hips=(0.2, -0.3, 0.4), turn=(4, -6, -2), back=(8, -4, 0), head=(-4, 0, 6), hand=2,
                      handL=(1.5, 32.6, 6.2), poleL=(1.0, -0.6, 0.0), palm=(0.0, 0.3, -1.0), bend=(-0.7, 0.9, -0.3))
CALLS_UP = TUCKED.but(hips=(0.0, 0.2, -0.8), turn=(-8, 0, -4), back=(-14, 0, 4), head=(-28, 8, 4), hand=0,
                      handL=(7.0, 43.0, 4.6), poleL=(1.0, -0.4, -0.3), palm=(-0.2, -0.3, 1.0), bend=(0.1, 0.5, 0.0),
                      footL=(2.0, 0, 2.2), footR=(-1.6, 0, -1.4))
BELL_IN_HAND, BELL_BACK = 12, 66
STROKES = (28, 36, 44, 52)
CALLS_AT = 90

# --- sunglint --------------------------------------------------------------------------------------
PEERS = STAND.but(hips=(0.2, -1.2, 0.6), turn=(8, -18, 0), back=(10, -8, 0), head=(3, 0, 3),
                  handL=(5.4, 24.8, 0.4), footL=(1.4, 0, 3.8), footR=(-1.4, 0, -2.2), toeR=(0, -34, 0),
                  poleR=(-1.0, -0.6, -0.1))
LOOKS = at_eye(PEERS)
SWEEPS = at_eye(PEERS.but(turn=(8, -4, 0), back=(10, 4, 0), head=(2, 17, 3)))
BACK_AT = at_eye(PEERS.but(turn=(8, -30, 0), back=(10, -14, 0), head=(4, -15, 3)))
FOUND = at_eye(PEERS.but(hips=(0.1, -2.2, 1.4), turn=(14, -18, 0), back=(18, -8, 0), head=(5, 0, 2)))
TO_SUN = holding(PEERS.but(hips=(0.2, -0.4, -0.4), turn=(-6, -16, -3), back=(-10, -8, 0), head=(-18, -12, 6)),
                 (-6.8, 35.4, 7.0), (-0.34, 0.78, 0.52), (0.4, 0.3, 0.8), slide=4.0, poleR=(-1.0, -0.6, -0.2))
BURNS = holding(PEERS.but(hips=(0.1, -2.4, 1.2), turn=(10, -26, 0), back=(14, -10, 0), head=(12, 0, -3)),
                (-4.4, 31.0, 9.2), (0.06, -0.20, 1.0), (0.8, 0.5, 0.1), slide=2.0, poleR=(-1.0, -0.5, -0.3))
FLASH_AT, BEAM_AT = 50, 58

# --- struck, on guard, and her end ----------------------------------------------------------------
GUARDED = STAND.but(hips=(0.0, -3.2, -0.6), turn=(12, -6, 0), back=(18, 0, 0), head=(2, 0, 0),
                    handL=(3.4, 33.0, 6.8), poleL=(1.0, -0.8, -0.2), palm=(-0.2, -0.1, 1.0), bend=(-0.3, 0.8, 0.0),
                    footL=(1.8, 0, 2.0), footR=(-1.8, 0, -1.6))
GUARDED = holding(GUARDED, (-3.6, 27.0, 7.6), (0.88, 0.46, 0.08), (0.2, -0.1, 1.0), slide=1.0,
                  poleR=(-1.0, -0.4, 0.0))
REELED = STAND.but(hips=(0.4, -1.0, -2.6), turn=(-12, 12, 5), back=(-22, 14, 8), head=(-18, 20, 14),
                   handL=(10.4, 31.0, 2.8), poleL=(1.0, -0.4, -0.3), palm=(-0.1, 0.0, 1.0), bend=(0, 0.6, 0),
                   toeL=(-10, 18, 0))
REELED = holding(REELED, (-10.0, 30.4, 3.0), (-0.75, 0.55, 0.35), (-0.6, -0.2, 0.7))
SPUN = REELED.but(all=(0, 1.2, -2.4), hips=(1.2, -1.0, -3.2), turn=(-14, 38, 10), back=(-24, 30, 10),
                  head=(-20, 48, 16), handL=(9.4, 34.2, -5.4), footR=(-1.2, 3.0, -4.0), toeR=(30, -20, 0))
SPUN = holding(SPUN, (-7.0, 36.0, 6.0), (-0.40, 0.90, 0.15), (0.0, -0.3, 1.0))
SWERVED = STAND.but(all=(8.0, 3.6, -2.6), hips=(0, 0, 0), turn=(8, -28, -18), back=(10, -14, -12), head=(6, 0, 12),
                    handL=(10.6, 28.0, -0.8), palm=(0.0, -0.8, 0.4), loose=1, footL=(0.6, 4.0, -1.0),
                    footR=(-0.4, 1.6, 0.6), toeL=(34, 10, 0), toeR=(40, -10, 0))
SWERVED = holding(SWERVED, (-4.6, 29.0, 7.0), (-0.50, 0.85, 0.15), (0.5, 0.0, 0.9))

# down the rope, and onto her toes
SLIDES = STAND.but(all=(0, 46.0, 0), hips=(0, 0, 0), turn=(4, -8, 0), back=(2, -6, 4), head=(14, 8, 6), loose=1,
                   hand=1, rope=1, ext=0, handL=(6.6, 38.6, 5.6), poleL=(1.0, -0.4, -0.2), palm=(-1.0, 0.0, 0.0),
                   bend=(0.0, -0.1, 1.6), footL=(0.1, 5.4, 2.4), footR=(-0.2, 2.4, -0.4), toeL=(38, 10, 0),
                   toeR=(46, -8, 0))
SLIDES = holding(SLIDES, (-7.0, 27.0, 2.6), (-0.50, 0.80, 0.30), (0.3, 0.0, 0.9), slide=0.0)
ON_TOES = SLIDES.but(all=(0, 0.6, 0), hips=(0, -3.6, 0), turn=(12, -6, 0), back=(16, -4, 0), head=(-2, 6, 4), loose=0,
                     handL=(3.8, 31.0, 4.8), footL=(0.8, 0.6, 2.0), footR=(-0.7, 0.6, -0.6), toeL=(24, 20, 0),
                     toeR=(24, -20, 0))
LETS_GO = STAND.but(hips=(0.2, -0.8, 0), head=(2, -4, 4), ext=0, slide=0.0, rope=1, rise=8,
                    handL=(8.6, 28.0, 2.4), palm=(-0.4, 0.2, 1.0), bend=(0.0, 0.4, 0.0))
LETS_GO = holding(LETS_GO, (-7.8, 29.0, 3.2), (-0.60, 0.70, 0.20), (0.3, -0.3, 0.9))
DRAWS_BACK = holding(LETS_GO.but(rise=30, back=(0, 12, 0), head=(4, 14, 0)), (-6.0, 29.0, -0.6),
                     (-0.20, 0.60, -0.75), (0.0, -0.2, 1.0), ext=0, slide=0.0)
SNAPS = holding(STAND.but(hips=(0.1, -1.6, 0.6), turn=(6, -20, 0), back=(8, -10, 0), head=(2, 0, -4),
                          footL=(1.4, 0, 3.6), footR=(-1.3, 0, -2.0), rise=90), (-8.0, 29.6, 8.0),
                (-0.55, 0.35, 0.76), (0.4, -0.3, 0.8), ext=1, slide=1.0)
SCANS = at_eye(PEERS.but(rise=100, turn=(6, -6, 0), head=(3, 16, 4)))
SCANS_BACK = at_eye(PEERS.but(rise=100, turn=(8, -28, 0), back=(12, -12, 0), head=(6, -16, -2)))
SMILES = STAND.but(rise=100, hips=(0.6, -0.3, 0.0), back=(-4, -8, 6), head=(-4, 4, 12))

# her end
TOTTERS = REELED.but(hips=(0.4, -1.4, -1.0), turn=(-4, 0, 6), back=(-8, 0, 8), head=(-6, 8, 16),
                     handL=(8.6, 27.0, 3.0))
TOTTERS = holding(TOTTERS, (-7.6, 22.0, 4.6), (-0.30, -0.80, 0.50), (-0.2, -0.3, 0.9), slide=6.0, ext=0.7)
GAZES = STAND.but(hips=(0.2, -1.2, -0.6), turn=(-6, 8, 0), back=(-12, 6, 0), head=(-34, 24, 4), ext=0.5,
                  handL=(8.2, 41.0, 7.6), poleL=(1.0, -0.6, -0.2), palm=(-0.3, 0.8, 0.3), bend=(0.2, 0.3, 0.6))
GAZES = holding(GAZES, (-7.0, 21.0, 3.0), (-0.25, -0.70, 0.66), (-0.2, -0.3, 0.9), slide=5.0)
KNEELS = STAND.but(hips=(0.0, -10.6, 0.0), turn=(0, 6, 0), back=(2, 2, 2), head=(-16, 16, 6), ext=0.3,
                   handL=(6.4, 17.0, 4.6), poleL=(1.0, 0.0, -0.6), palm=(0.0, 1.0, 0.2), bend=(0.0, -0.4, 0.5),
                   footL=(0.3, -0.7, -8.8), footR=(-0.3, -0.7, -8.2), toeL=(150, 10, 0), toeR=(150, -10, 0))
KNEELS = holding(KNEELS, (-6.2, 13.0, 4.4), (-0.20, -0.75, 0.62), (-0.1, -0.5, 0.8), slide=4.0)
BOWED = KNEELS.but(hips=(0.0, -11.2, -0.4), turn=(10, 6, 0), back=(22, 2, 3), head=(36, 4, 10), ext=0,
                   handL=(3.6, 12.4, 6.6), palm=(0.0, 1.0, 0.0), bend=(-0.3, -0.5, 0.4))
BOWED = holding(BOWED, (-4.8, 10.4, 5.6), (-0.10, -0.70, 0.70), (0.2, -0.7, 0.7), slide=1.0)

LANDS_AT, SNAPS_AT, KNEELS_AT, DROPS_AT = 22, 50, 70, 16


def stepped(frame, steps, start=0):
    """A value that jumps: start, then what each (frame, value) says from that frame on."""
    for at, value in steps:
        if frame >= at:
            start = value
    return start


def ramp(frame, first, last):
    return min(max((frame - first) / (last - first), 0.0), 1.0)


def scripted(life=None, **values):
    """A life that sets some values by the frame, on top of another."""
    def all_of_it(v, turn, frame):
        for name, of in values.items():
            v[name] = np.asarray(of(frame), float)
        if life:
            life(v, turn, frame)
    return all_of_it


def looking_about(v, turn, frame):
    """While she stands: her head goes round to see, and she bobs on her long legs."""
    breathing(1.1, 0.5)(v, turn, frame)
    v["head"] = v["head"] + (2.0 * math.sin(2 * turn), 9.0 * math.sin(turn), 0)


MOTIONS = {
    "stand": Motion([(0, STAND), (120, STAND)], loop=True, life=looking_about),
    "tired": Motion([(0, TIRED), (60, TIRED)], loop=True, life=breathing(2.2, 0.25)),
    "come": Motion([(0, SLIDES), (LANDS_AT - 4, SLIDES.but(all=(0, 9.0, 0)), "even"), (LANDS_AT, ON_TOES, "even"),
                    (LANDS_AT + 5, ON_TOES.plus(hips=(0, -0.6, 0))), (34, LETS_GO), (44, DRAWS_BACK),
                    (SNAPS_AT, SNAPS, "soft"), (58, SNAPS), (68, SCANS), (80, SCANS_BACK), (86, SCANS_BACK),
                    (98, SMILES), (116, STAND.but(rise=100))],
                   life=scripted(hand=lambda f: stepped(f, [(30, 0)], 1), rope=lambda f: stepped(f, [(46, 0)], 1),
                                 ext=lambda f: stepped(f, [(46, 1.12), (SNAPS_AT + 2, 0.94), (SNAPS_AT + 4, 1)],
                                                       0) if f >= 46 else 0)),
    "darts": Motion([(0, STAND), (12, PLUCKS), (16, PLUCKS.plus(head=(0, 0, 3))), (22, FANNED),
                     (FLICKS[0] - 4, COCKED),
                     (FLICKS[0], FLICKED, "fast"), (FLICKS[1] - 4, COCKED), (FLICKS[1], FLICKED, "fast"),
                     (FLICKS[2] - 4, COCKED), (FLICKS[2], FLICKED, "fast"), (56, FLICKED.plus(head=(-3, 0, 8))),
                     (74, STAND)],
                    life=scripted(darts=lambda f: stepped(f, [(13, 3), (FLICKS[0] - 1, 2), (FLICKS[1] - 1, 1),
                                                              (FLICKS[2] - 1, 0)]),
                                  **{f"fling{k + 1}": lambda f, at=at: ramp(f, at - 1, at - 1 + FLIES)
                                     for k, at in enumerate(FLICKS)})),
    "bells": Motion([(0, STAND), (10, UNHOOKS), (14, UNHOOKS.but(bell=1)), (24, HOISTS), (56, HOISTS),
                     (64, PUTS_BACK),
                     (68, UNHOOKS.but(hand=2)), (76, WHISTLES), (84, WHISTLES.plus(back=(2, 0, 0))),
                     (CALLS_AT, CALLS_UP, "soft"), (106, CALLS_UP.plus(back=(-3, 0, 0))), (128, STAND)],
                    life=scripted(
                        bell=lambda f: stepped(f, [(BELL_IN_HAND, 1), (BELL_BACK, 0)]),
                        hand=lambda f: stepped(f, [(8, 1), (BELL_BACK + 2, 2), (CALLS_AT - 2, 0), (118, 0)]),
                        ring=lambda f: 40 * math.sin((f - 24) * math.pi / 8) * ramp(f, 22,
                                                                                    27) * (1 - ramp(f, 54, 60)),
                        fly=lambda f: ramp(f, CALLS_AT - 4, CALLS_AT + 26) % 1.0)),
    "sunglint": Motion([(0, STAND), (16, LOOKS), (26, SWEEPS), (34, BACK_AT), (40, FOUND), (42, FOUND),
                        (FLASH_AT, TO_SUN), (FLASH_AT + 3, TO_SUN.plus(head=(0, 0, 3))), (BEAM_AT, BURNS, "fast"),
                        (74, BURNS.plus(hips=(0, -0.2, 0))), (92, STAND)]),
    "guard": Motion([(0, GUARDED), (60, GUARDED)], loop=True, life=breathing(0.6, 0.2)),
    "hit": Motion([(0, STAND), (5, REELED, "soft"), (10, REELED), (28, STAND)]),
    "great hit": Motion([(0, STAND), (6, SPUN, "soft"), (15, SPUN), (44, STAND)]),
    "dodge": Motion([(0, STAND), (7, SWERVED, "soft"), (15, SWERVED), (30, STAND)]),
    "fall": Motion([(0, TIRED), (12, TOTTERS, "soft"), (22, TOTTERS.plus(back=(-4, 0, 4))), (40, GAZES),
                    (54, GAZES.plus(head=(-2, -30, 0))), (KNEELS_AT, KNEELS), (76, KNEELS.plus(hips=(0, 0.3, 0))),
                    (100, BOWED), (150, BOWED)],
                   life=scripted(trembling(8, 30, 1.0), drop=lambda f: ramp(f, DROPS_AT, DROPS_AT + 46),
                                 fly=lambda f: ramp(f, 30, 66) % 1.0)),
}
FINE = (0.05, 150.0, 0.01)


def blown(motion):
    """In every motion the wind goes on in her scarf."""
    life, rounds = motion.life, max(1, round((motion.frames - 1) / 40))

    def all_of_it(v, turn, frame):
        v["wind"] = np.asarray(turn * rounds)
        if life:
            life(v, turn, frame)
    motion.life = all_of_it
    return motion


for _motion in MOTIONS.values():
    blown(_motion)


def pinned(world, rig, turns, moved, joint, at, turn):
    """Puts a joint at a place and turned a way whatever its parent does."""
    r, p = world[rig.joints[joint][0]]
    step = rig.at[joint] - rig.at[rig.joints[joint][0]]
    moved[joint] = r.T @ (at - p) - step
    turns[joint] = r.T @ turn


def _rope_place():
    turns, moved, _ = FRAME.stance(RIG, SLIDES.values)
    r, p = RIG.world(turns, moved)["handL"]
    hole = p + r @ LEFT_HOLE
    return np.array([hole[0], ROPE[1], hole[2]])


def _flight(k):
    """Where the feather k leaves her fingers, where it arrives, and the turn that points it along the way."""
    turns, moved, _ = FRAME.stance(RIG, FLICKED.values)
    world = RIG.world(turns, moved)
    r, p = world["handL"]
    start = p + r @ (RIG.at[f"dart{k + 1}"] - RIG.at["handL"])
    goal = (MEETS + ((k - 1) * 2.6, (1 - abs(k - 1)) * 2.0 - 1.0, 0.0)) / SIZE
    lean = math.radians(32.0 * (k - 1))
    built = hand_at_rest(FRAME.elbow, FRAME.wrist, 1) @ np.array([math.sin(lean), math.cos(lean), -0.12])
    return start, goal, between(built, goal - start)


ROPE_AT = _rope_place()
FLIGHTS = [_flight(k) for k in range(3)]
NONE = 0.004


def besides(rig, v, turns, moved, sizes):
    wind = float(v["wind"])
    for k in range(6):
        much = 2.4 + 0.9 * k
        turns[f"scarf{k + 1}"] = turned(much * math.sin(wind * 2 - 1.1 * k), much * 0.8 * math.sin(wind - 0.9 * k), 0)
    for k in range(2):
        turns[f"short{k + 1}"] = turned(5 * math.sin(wind * 2 - k - 2), 0, 4 * math.sin(wind - k))
    turns["feather1"] = turned(2.5 * math.sin(wind * 2), 0, 3 * math.sin(wind))
    turns["feather2"] = turned(4 * math.sin(wind * 2 - 1), 0, 5 * math.sin(wind - 1))
    low = float(np.clip((-3 - v["hips"][1]) / 7, 0, 1))         # her knees push the coat out, and the ground does
    for s, side in (("L", 1), ("R", -1)):
        turns[f"tail{s}1"] = turned(0, 0, (4 + 40 * low) * side)
    turns["tailB1"] = turned(52 * low, 0, 0)
    # the spyglass
    moved["glass"] = TUBE * float(v["slide"])
    for name, deep in zip(("glass2", "glass3"), DRAWN):
        moved[name] = TUBE * deep * (1 - float(v["ext"]))
    # what her left hand is and holds
    hand, bell = int(round(float(v["hand"]))), float(v["bell"]) > 0.5
    for k, name in enumerate(("openL", "gripL", "whistL")):
        sizes[name] = 1.0 if k == hand else NONE
    for k in range(3):
        sizes[f"dart{k + 1}"] = 1.0 if float(v["darts"]) > 2 - k + 0.5 else NONE
    flying = []
    for k, (start, goal, way) in enumerate(FLIGHTS):
        u = float(v[f"fling{k + 1}"])
        if 0.0 < u < 1.0:
            sizes[f"dart{k + 1}"] = 2.2
            flying.append((k, start + (goal - start) * u + (0.0, 2.5 * 4 * u * (1 - u) / SIZE, 0.0), way))
    sizes["hbell"], sizes["bell"] = (1.0, NONE) if bell else (NONE, 1.0)
    world = rig.world(turns, moved)
    swing = float(v["ring"])
    turns["hbell"] = world["handL"][0].T @ turned(0, 0, swing) if bell else np.eye(3)
    turns["hclap"] = turned(0, 0, -0.9 * swing)
    for k, at, way in flying:
        pinned(world, rig, turns, moved, f"dart{k + 1}", at, way)
    # the rope stays where it hangs while she comes down it
    sizes["rope"] = 1.0 if float(v["rope"]) > 0.5 else NONE
    pinned(world, rig, turns, moved, "rope", ROPE_AT + (0.0, float(v["rise"]), 0.0), np.eye(3))
    # the crow
    fly = float(v["fly"])
    sizes["bird"] = 1.0 if 0.0 < fly < 1.0 else NONE
    at = np.array([-34.0 + 68 * fly, BIRD[1] - 4 + 6 * fly + 3 * math.sin(fly * math.pi), -10.0 + 8 * fly])
    pinned(world, rig, turns, moved, "bird", at, turned(0, 90, 0) @ turned(0, 0, -12 * math.sin(fly * 4)))
    flap = 38 * math.sin(fly * 38)
    turns["wingL"], turns["wingR"] = turned(0, 0, flap), turned(0, 0, -flap)
    # the feather leaves her cap, sways down and lies before her
    drop = float(v["drop"])
    if drop > 0:
        r, p = world["head"]
        start = p + r @ (rig.at["feather1"] - rig.at["head"])
        end = np.array([9.0, 0.7, 7.0])
        u = smooth(drop)
        at = start * (1 - u) + end * u
        swayed = math.sin(drop * 3.3 * math.pi) * math.sin(drop * math.pi)
        at = at + (3.4 * swayed, 3.0 * math.sin(min(drop * 3, 1) * math.pi), 0.0)
        lies = turned(80, 40, -20)
        lean = turned(0, 0, 55 * swayed) @ turned(80 * u, 40 * u, -20 * u) if drop < 0.96 else lies
        pinned(world, rig, turns, moved, "feather1", at, lean)


PLAYER = People(MOTIONS, lambda rig, v: FRAME.stance(rig, v, lambda *a: besides(rig, *a)), SPRINGS)
play, world_of, where = PLAYER.play, PLAYER.world_of, PLAYER.where
