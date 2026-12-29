"""How Doc Hale moves: slow, stooped and very courteous, and then all at once very quick.

He faces +z, where the party is, and his left is +x; the syringe is in his right hand, on -x. people.py says what the
values of a pose are; his besides those:

- `hand`: the left one, 0 open, 1 a fist, 2 two fingers out; `darts`: the scalpels it holds; `fling1` to `fling3`:
  how far each has flown, 0 while he still has it; `open` 1 the left front of his coat held open
- `push`: how far the plunger is in, 0 to 1
- `watch` 1 with the watch out between his fingers, `swing` how far it swings, in degrees
- `doff` 1 with his hat in his left hand, turned as `tip` says
- `bag` 1 with the bag in his left hand, turned as `lean` says; `lid` how far it is open
- `hop`: how far a blow has knocked his hat up off his head
- `drops`: how far the syringe has fallen out of his fingers; `roll`: how far his hat has rolled from his head

holding() puts his right hand where the syringe must be, reaching() the left one's fist round a point.
"""

import math

import numpy as np

from hale_body import BAG, GRIP_L, HAND, HAT, HAT_LIES, PINCH, TUBE, joints
from hale_shape import FRAME, HANDLE, WRIST
from people import SIZE, People, breathing, trembling, turned, unit    # noqa: I001  (it finds the folder of the next)
from bones import Motion, Pose, Rig, Spring, between, follow, hand_at_rest, smooth

SPRINGS = [Spring("capeB", (0.0, -4.2, -1.6), stiff=0.20, slow=0.74, most=30.0, hangs=0.25),
           Spring("capeL", (1.8, -3.8, 0.4), stiff=0.24, slow=0.70, most=18.0, hangs=0.2),
           Spring("capeR", (-1.8, -3.8, 0.4), stiff=0.24, slow=0.70, most=18.0, hangs=0.2),
           Spring("fobchain", (0.0, -1.8, 0.4), stiff=0.14, slow=0.82, most=34.0, hangs=0.8),
           Spring("lantern", (0.0, -4.0, 0.0), stiff=0.12, slow=0.80, most=44.0, hangs=0.9),
           Spring("bag", (0.0, -3.4, 0.0), stiff=0.14, slow=0.78, most=30.0, hangs=0.85)]
for _s in ("L", "R", "B"):
    SPRINGS += [Spring("tail" + _s + "1", (0.0, -5.0, 0.0), stiff=0.15, slow=0.77, most=42.0, hangs=0.55),
                Spring("tail" + _s + "2", (0.0, -5.0, 0.0), stiff=0.13, slow=0.79, most=38.0, hangs=0.4)]

RIG = Rig(joints())
LEFT_HOLE = GRIP_L - WRIST              # from the left wrist to the middle of its fist, at rest
BRIM = HAT_LIES @ np.array([3.4, 0.1, 0.9])    # where his fingers take the hat, from its middle
NONE = 0.004
BAG_HELD = 1.3
OPEN = 146.0                            # how far round the left front of his coat is thrown


def holding(pose, at, way, knuckle, **more):
    """His right fist round the syringe at `at`, the needle towards `way`, the arm going on towards `knuckle`."""
    g = unit(way)
    y = unit(np.asarray(knuckle, float) - g * (g @ np.asarray(knuckle, float)))
    z = np.cross(-g, y)
    wrist = np.asarray(at, float) - HAND * (HANDLE[1] * y + HANDLE[2] * z)
    return pose.but(handR=wrist, aimR=y, upR=g, **more)


def world_of_pose(pose):
    turns, moved, _ = FRAME.stance(RIG, pose.values)
    return RIG.world(turns, moved)


def joint_in(pose, joint, point):
    """Where a point of him at rest is in a pose, by the joint it is on."""
    r, p = world_of_pose(pose)[joint]
    return p + r @ (np.asarray(point, float) - RIG.at[joint])


def reaching(pose, point, offset=LEFT_HOLE, **more):
    """His left hand put so that the middle of its fist (or what `offset` names) is at a point."""
    pose = pose.but(handL=point, **more)
    for _ in range(8):
        r, p = world_of_pose(pose)["handL"]
        pose = pose.but(handL=pose.values["handL"] + 0.8 * (np.asarray(point, float) - (p + r @ offset)))
    return pose


STAND = Pose(all=(0, 0, 0), tumble=(0, 0, 0), hips=(0.5, -0.5, 0.0), turn=(0, 14, -2), back=(13, -6, 3),
             head=(-7, 10, -8), handR=(0, 0, 0), poleR=(-1.0, -0.7, -0.5), aimR=(0, 0, 1), upR=(0, 1, 0),
             handL=(2.4, 28.4, 4.6), poleL=(1.0, -0.6, -0.3), palm=(0.0, 0.15, -1.0), bend=(-1.3, 0.1, 0.1),
             footL=(0.5, 0, 1.6), footR=(-0.3, 0, -0.7), toeL=(0, 24, 0), toeR=(0, -24, 0), loose=0,
             hand=0, darts=0, fling1=0, fling2=0, fling3=0, open=0, push=0, watch=0, swing=0, doff=0, tip=(0, 0, 0),
             bag=0, lean=(0, 0, 0), lid=0, drops=0, roll=0, hop=0)
STAND = holding(STAND, (-6.6, 27.4, 4.4), (-0.10, 0.94, 0.32), (0.5, 0.1, 0.85))
TIRED = STAND.but(hips=(0.0, -2.6, -0.6), turn=(12, 8, 0), back=(34, -4, 4), head=(-4, 4, -14),
                  handL=(3.0, 17.6, 5.4), poleL=(1.0, 0.4, -0.5), palm=(-0.2, -0.2, -1.0), bend=(-0.6, -0.6, 0.2),
                  footL=(1.2, 0, 1.6), footR=(-1.2, 0, -1.2), toeL=(0, 4, 0), toeR=(0, -4, 0))
TIRED = holding(TIRED, (-5.4, 17.8, 8.0), (0.05, -0.85, 0.5), (0.3, -0.1, 1.0), poleR=(-1.0, 0.3, -0.5))

# --- three scalpels out of his coat ----------------------------------------------------------------
ASIDE = holding(STAND, (-7.6, 24.0, 0.4), (-0.55, 0.70, -0.45), (0.1, -0.5, 0.9))
BOWS = ASIDE.but(hips=(0.2, -1.8, -2.2), turn=(14, 4, 0), back=(46, -2, 0), head=(-6, 4, -10),
                 handL=(5.4, 24.6, 4.8), poleL=(1.0, -0.2, -0.6), palm=(-1.0, 0.0, 0.0), bend=(-0.2, -0.3, 0.3))
OPENS = ASIDE.but(hips=(0.3, -0.6, 0.0), turn=(2, -14, 0), back=(8, -10, 2), head=(-2, 14, -6), open=1, hand=1,
                  handL=(7.4, 28.6, 4.4), poleL=(1.0, -0.4, -0.6), palm=(-0.3, 0.0, -1.0), bend=(0.6, 0.1, 0.3),
                  footL=(1.0, 0, 2.4))
def _edge_of_coat(pose):
    """Where the edge of the left front of his coat is, thrown open."""
    pivot = RIG.at["flap"]
    edge = np.array((1.6, 28.0, 2.5))
    return joint_in(pose, "chest", pivot + turned(0, OPEN, 0) @ (edge - pivot))


OPENS = reaching(OPENS, _edge_of_coat(OPENS))
PLUCKS = OPENS.but(head=(14, 30, 0), handL=(3.0, 28.2, 4.6), palm=(0.1, -0.1, -1.0), bend=(-0.8, -0.2, -0.1),
                   hand=2)
COCKED = OPENS.but(hips=(0.6, -1.0, -1.0), turn=(-4, 30, 0), back=(2, 20, 2), head=(-4, -20, -6), hand=0,
                   handL=(11.4, 32.6, -3.4), poleL=(1.0, -0.3, -0.4), palm=(-0.2, -0.2, 1.0), bend=(-0.2, 0.9, -0.4),
                   footL=(1.3, 0, 3.6), footR=(-1.3, 0, -2.2))
FLICKED = COCKED.but(hips=(0.0, -2.0, 2.0), turn=(12, -28, 0), back=(22, -16, -2), head=(-16, 26, 6),
                     handL=(2.0, 29.4, 11.0), poleL=(1.0, -0.3, 0.2), palm=(-0.1, -1.0, 0.0), bend=(-0.1, -0.2, 1.0),
                     toeR=(10, -34, 0))
FLICKS = (36, 45, 54)
FLIES = 7                               # frames a scalpel takes to the party
MEETS = np.array([0.0, 8.0, 80.0])      # where a blow meets the one he means, whom he faces, in the game's units

# --- the watch --------------------------------------------------------------------------------------
FOBS = STAND.but(hips=(0.3, -0.9, 0.0), turn=(2, -4, 0), back=(16, -4, 0), head=(18, 18, -4), hand=2,
                 handL=(2.6, 26.4, 4.2), poleL=(1.0, -0.2, -0.6), palm=(-0.1, 0.3, -1.0), bend=(-1.0, -0.3, 0.0))
FOBS = holding(FOBS, (-7.4, 24.0, 2.0), (-0.45, 0.85, 0.25), (0.3, -0.3, 0.9))
# he leans in behind his watch and looks past it at the one he means
DANGLES = FOBS.but(hips=(0.2, -2.2, 0.6), turn=(6, -12, 0), back=(20, -8, 0), head=(-10, 8, 0), watch=1, hand=2,
                   handL=(4.6, 37.6, 9.4), poleL=(1.0, -0.8, -0.2), palm=(0.0, -0.4, -1.0), bend=(-1.2, -0.1, 0.0),
                   footL=(1.0, 0, 3.0), footR=(-0.9, 0, -1.4))
DANGLES = reaching(DANGLES, (5.6, 36.6, 10.4), PINCH - WRIST)
SWINGS = (32, 78)           # the watch swings between these

# --- the operation ----------------------------------------------------------------------------------
# his head on one side, the syringe before his beak, and two taps on its glass
CONSIDERS = STAND.but(hips=(0.3, -0.5, 0.0), turn=(0, 4, 0), back=(8, -2, 0), head=(-4, -14, -24), hand=2,
                      handL=(2.4, 33.0, 8.2), poleL=(1.0, -0.6, -0.2), palm=(-0.3, 0.1, -1.0), bend=(-1.2, 0.5, 0.0))
CONSIDERS = holding(CONSIDERS, (-3.2, 33.4, 8.6), (0.02, 0.99, 0.10), (0.7, 0.0, 0.7), poleR=(-1.0, -0.8, -0.2))
TAPS = CONSIDERS.but(handL=CONSIDERS.values["handL"] + (-1.5, 0.2, 0.2))
DRAWN_BACK = STAND.but(hips=(-0.2, -2.6, -2.6), turn=(-6, -34, 0), back=(2, -18, 0), head=(0, 40, -8),
                       handL=(6.4, 30.0, 9.0), poleL=(1.0, -0.6, 0.0), palm=(0.0, -1.0, 0.2), bend=(0.1, 0.1, 1.0),
                       footL=(1.2, 0, 4.0), footR=(-1.4, 0, -3.0), toeR=(0, -40, 0))
DRAWN_BACK = holding(DRAWN_BACK, (-8.4, 28.6, -7.6), (0.08, 0.10, 1.0), (0.3, 1.0, -0.1), poleR=(-0.6, -0.5, -1.0))
LUNGES = STAND.but(hips=(0.2, -5.6, 4.6), turn=(14, 26, 0), back=(26, 14, 0), head=(-30, -30, 0),
                   handL=(9.0, 29.0, -4.0), poleL=(1.0, -0.2, -0.3), palm=(0.0, -1.0, -0.2), bend=(0.0, 0.3, -1.0),
                   footL=(1.4, 0, 9.0), footR=(-1.2, 0, -4.2), toeL=(0, 14, 0), toeR=(18, -44, 0))
LUNGES = holding(LUNGES, (-3.0, 24.0, 17.6), (0.05, -0.02, 1.0), (0.9, 0.0, 0.5), poleR=(-1.0, -0.6, -0.2))
THRUST_AT = 50

# --- the cold compress ------------------------------------------------------------------------------
BAG_HUNG = joint_in(STAND, "bag", BAG)
TUCKED = holding(STAND, (-7.6, 25.0, 1.6), (-0.40, 0.90, -0.15), (0.3, -0.2, 0.95))
TAKES = reaching(TUCKED.but(hips=(0.6, -1.6, 0.0), turn=(8, 10, -4), back=(22, 6, 8), head=(10, 22, 4), hand=1,
                            poleL=(1.0, 0.2, -0.7), palm=(-1.0, 0.0, 0.0), bend=(0.0, -0.2, 0.8)), BAG_HUNG)
HOLDS = reaching(TUCKED.but(hips=(0.3, -1.0, 0.0), turn=(0, -6, 0), back=(18, -4, 0), head=(28, 2, 0), hand=1,
                            bag=1, poleL=(1.0, -0.5, -0.3), palm=(-0.3, 0.0, -1.0), bend=(-1.0, 0.2, 0.3)),
                 (2.0, 26.6, 11.6))
PEERS = HOLDS.but(hips=(0.3, -1.6, 0.0), back=(28, -4, 0), head=(36, 4, 8), lid=1)
POURS = reaching(HOLDS.but(hips=(0.2, -2.4, 0.8), turn=(8, -16, 0), back=(16, -10, 0), head=(-10, 16, -10), lid=1,
                           lean=(72, 0, 0), footL=(1.2, 0, 3.8), footR=(-1.2, 0, -2.0), toeR=(0, -34, 0)),
                 (3.6, 28.6, 13.6))
SHAKES = (58, 78)

# --- how he comes ------------------------------------------------------------------------------------
WALKS = STAND.but(back=(18, 0, 0), head=(-8, 0, 0))
WALKS = holding(WALKS, (-6.4, 26.6, 4.2), (-0.10, 0.94, 0.32), (0.5, 0.1, 0.85))
_UNDOFFED = STAND.but(hips=(0.3, -0.6, 0.0), turn=(0, 4, 0), back=(8, 0, 0), head=(2, -4, 6), hand=1,
                      poleL=(1.0, -0.6, 0.0), palm=(-1.0, -0.3, 0.0), bend=(-0.9, 0.5, 0.0))
TAKES_HAT = reaching(_UNDOFFED, joint_in(_UNDOFFED, "head", HAT + BRIM))
_HEAD_AT = world_of_pose(_UNDOFFED)["head"][0]
_HEAD_TIP = (2.0, 0.0, 4.0)
LIFTED = reaching(TAKES_HAT.but(doff=1, tip=_HEAD_TIP, head=(4, -6, 4)), (8.6, 43.6, 2.4))
BOWING = reaching(holding(STAND.but(hips=(0.2, -2.6, -2.4), turn=(14, 0, 0), back=(52, 0, 0), head=(-6, 0, 0),
                                    hand=1, doff=1, tip=(20, 0, -74), poleL=(1.0, 0.0, -0.6), palm=(0.0, 0.3, -1.0),
                                    bend=(0.3, -0.2, 0.4), footL=(0.3, 0, 5.0), footR=(-0.3, 0, -3.0)),
                          (-8.2, 22.0, -2.6), (-0.6, 0.6, -0.5), (0.1, -0.6, 0.8)), (13.0, 23.6, 4.0))
# the syringe up high with a flourish
SALUTES = holding(STAND.but(hips=(0.4, -0.4, 0.0), turn=(-2, 20, 0), back=(0, 4, 2), head=(-8, -10, -10),
                            footL=(1.2, 0, 2.4), footR=(-0.8, 0, -1.2)),
                  (-7.4, 40.4, 4.2), (-0.16, 0.95, 0.26), (0.0, 0.9, 0.4), poleR=(-1.0, -0.3, -0.3))

# --- struck, on guard, and at his end ----------------------------------------------------------------
GUARDED = STAND.but(hips=(0.0, -4.0, -0.8), turn=(10, -4, 0), back=(24, 0, 0), head=(-6, 0, 0), hand=0,
                    handL=(2.4, 35.0, 7.4), poleL=(1.0, -0.8, -0.2), palm=(-0.1, -0.1, 1.0), bend=(-0.7, 0.7, 0.0),
                    footL=(1.4, 0, 2.2), footR=(-1.4, 0, -1.8))
GUARDED = holding(GUARDED, (-3.6, 27.4, 8.4), (0.90, 0.42, 0.10), (0.2, -0.1, 1.0), poleR=(-1.0, -0.4, 0.0))
REELED = STAND.but(hips=(0.4, -1.0, -2.8), turn=(-12, 12, 5), back=(-14, 14, 8), head=(-24, 20, 16),
                   handL=(10.6, 32.0, 2.6), poleL=(1.0, -0.4, -0.3), palm=(-0.1, 0.0, 1.0), bend=(0, 0.6, 0),
                   toeL=(-10, 18, 0))
REELED = holding(REELED, (-10.2, 31.4, 3.2), (-0.70, 0.62, 0.35), (-0.6, -0.2, 0.7))
SPUN = REELED.but(all=(0, 1.2, -2.4), hips=(1.2, -1.0, -3.4), turn=(-14, 40, 10), back=(-18, 30, 10),
                  head=(-26, 46, 18), handL=(9.6, 35.0, -5.4), footR=(-1.2, 3.0, -4.0), toeR=(30, -20, 0))
SPUN = holding(SPUN, (-10.4, 36.0, 3.0), (-0.55, 0.82, 0.15), (0.0, -0.3, 1.0))
SWERVED = STAND.but(all=(8.0, 3.0, -2.6), hips=(0, 0, 0), turn=(8, -28, -18), back=(14, -14, -12), head=(-4, 0, 12),
                    handL=(10.0, 30.0, -0.4), palm=(0.0, -0.8, 0.4), bend=(0.4, -0.2, 0.2), loose=1,
                    footL=(0.4, 4.4, -1.0), footR=(-0.2, 1.6, 0.6), toeL=(34, 10, 0), toeR=(40, -10, 0))
SWERVED = holding(SWERVED, (-4.6, 30.0, 7.4), (-0.50, 0.85, 0.15), (0.5, 0.0, 0.9))

# at his end: two fingers on his own wrist, a look at his watch, and no
TOTTERS = REELED.but(hips=(0.4, -1.8, -1.0), turn=(-4, 0, 6), back=(6, 0, 8), head=(0, 8, 16),
                     handL=(8.6, 28.0, 3.0))
TOTTERS = holding(TOTTERS, (-7.6, 23.0, 4.6), (-0.30, -0.60, 0.70), (-0.2, -0.3, 0.9))
_WRIST_UP = STAND.but(hips=(0.3, -1.6, -0.4), turn=(4, -2, 0), back=(20, -2, 0), head=(22, -12, -6), drops=1,
                      handR=(0.6, 29.6, 8.0), poleR=(-1.0, -0.4, -0.2), aimR=(0.9, 0.25, 0.35), upR=(0.0, 1.0, -0.2),
                      hand=2, poleL=(1.0, -0.5, -0.3), palm=(0.0, -1.0, -0.2), bend=(-1.0, -0.4, 0.0))
PULSE = reaching(_WRIST_UP, joint_in(_WRIST_UP, "foreR", (-WRIST[0] + 0.5, WRIST[1] + 0.7, WRIST[2])) +
                 (0.0, 0.9, 0.2), PINCH - WRIST)
READS = PULSE.but(watch=1, head=(16, 18, 4), handL=(6.0, 37.0, 9.2), poleL=(1.0, -0.8, -0.2),
                  palm=(0.0, -0.3, -1.0), bend=(-1.2, -0.1, 0.0),
                  handR=(-7.6, 22.4, 4.0), poleR=(-1.0, -0.4, -0.5), aimR=(0.0, -1.0, 0.3), upR=(0.0, 0.2, 1.0))
KNEELS = READS.but(watch=0, hand=0, hips=(0.0, -9.6, 0.2), turn=(4, 6, 0), back=(16, 0, 3), head=(24, 6, 12),
                   handL=(6.0, 17.0, 3.6), poleL=(1.0, 0.0, -0.6), palm=(-0.3, 0.0, -1.0), bend=(0.0, -0.5, 0.2),
                   handR=(-6.0, 16.6, 4.2), footL=(0.3, -0.7, -9.6), footR=(-0.3, -0.7, -9.0),
                   toeL=(150, 10, 0), toeR=(150, -10, 0))
SAGS = KNEELS.but(hips=(0.0, -10.2, 0.0), back=(32, 0, 4), head=(30, 8, 16))
# over onto his left side, stiff as a felled tree from the knees
LIES = SAGS.but(tumble=(0, 0, -82), all=(3.0, -11.0, 0), back=(14, 0, 6), head=(6, 0, -14),
                handL=(5.4, 22.0, 6.0), handR=(-4.0, 19.0, 6.6), aimR=(0.6, -0.6, 0.5))
LANDS_AT, BOW_AT, KNEELS_AT, FALLS_AT, DOWN_AT = 44, 66, 84, 96, 112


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


def attentive(v, turn, frame):
    """While he stands: he breathes, and his head goes slowly over to one side and the other, like a bird's."""
    breathing(1.0, 0.45)(v, turn, frame)
    cock = math.sin(turn) ** 3
    v["head"] = v["head"] + (2.0 * math.sin(2 * turn), 6.0 * math.sin(turn - 0.7), 9.0 * cock)


# his walk: four long steps, the knee high. (the foot that swings, the frames of its step)
STEPS = (("footL", 2, 13), ("footR", 13, 24), ("footL", 24, 35), ("footR", 35, LANDS_AT))
FROM = -17.0


def walking(v, turn, frame):
    """Up to frame LANDS_AT he comes from behind his place, the foot that stands staying where it is."""
    if frame >= LANDS_AT:
        return
    gone = FROM * (1 - frame / LANDS_AT)
    v["all"] = v["all"] + (0.0, 0.0, gone)
    stand = {"footL": FROM + 2.0, "footR": FROM - 1.0}
    lift = {"footL": 0.0, "footR": 0.0}
    for foot, first, last in STEPS:
        goal = FROM * (1 - last / LANDS_AT) + (5.0 if last < LANDS_AT else 0.0)
        if foot == "footR" and last == LANDS_AT:
            goal = STAND.values["footR"][2]
        if frame >= last:
            stand[foot] = goal
        elif frame > first:
            u = (frame - first) / (last - first)
            stand[foot] += (goal - stand[foot]) * smooth(u)
            lift[foot] = math.sin(math.pi * u)
    if frame >= 35:     # the left one ends where it rests
        stand["footL"] = min(stand["footL"], STAND.values["footL"][2])
    for foot in ("footL", "footR"):
        side = 1 if foot == "footL" else -1
        v[foot] = np.array([STAND.values[foot][0], 3.8 * lift[foot], stand[foot] - gone])
        v["toe" + foot[-1]] = np.array([34.0 * lift[foot], 16.0 * side, 0.0])
    bob = math.sin(math.pi * ((frame - 2) / 11.0 % 1)) if frame > 2 else 0.0
    fade = ramp(frame, 0, 6) * (1 - ramp(frame, LANDS_AT - 6, LANDS_AT))
    v["hips"] = v["hips"] + (0.0, (-2.0 + 1.3 * bob) * fade, 0.0)
    v["head"] = v["head"] + (5.0 * (1 - bob) * fade, 0.0, 0.0)


def tapping(frame):
    """The two taps on the glass."""
    return sum(max(0.0, 1 - abs(frame - at) / 3.0) for at in (22, 29))


def operating(v, turn, frame):
    tap = tapping(frame)
    v["handL"] = v["handL"] + (TAPS.values["handL"] - CONSIDERS.values["handL"]) * tap
    if THRUST_AT + 3 < frame < 70:          # it quivers while he presses it home
        v["handR"] = v["handR"] + (0.14 * math.sin(frame * 2.9), 0.14 * math.cos(frame * 2.3), 0.0)


def mesmerising(v, turn, frame):
    """The watch swings slowly, and his head goes with it."""
    much = smooth(ramp(frame, SWINGS[0] - 4, SWINGS[0] + 8)) * (1 - smooth(ramp(frame, SWINGS[1] - 8, SWINGS[1])))
    way = math.sin((frame - SWINGS[0]) * 2 * math.pi / 28)
    v["swing"] = np.asarray(34.0 * much * way)
    v["head"] = v["head"] + (0.0, 9.0 * much * way, 12.0 * much * -way)
    v["back"] = v["back"] + (0.0, 0.0, 3.0 * much * -way)


def shaking(v, turn, frame):
    """He shakes the frost out of the bag."""
    on = ramp(frame, SHAKES[0], SHAKES[0] + 4) * (1 - ramp(frame, SHAKES[1] - 4, SHAKES[1]))
    beat = math.sin((frame - SHAKES[0]) * 2 * math.pi / 6)
    v["handL"] = v["handL"] + on * np.array([0.3 * beat, 1.1 * beat, 0.9 * beat])
    v["lean"] = v["lean"] + (14.0 * on * beat, 0.0, 0.0)
    v["head"] = v["head"] + (3.0 * on * beat, 0.0, 0.0)


def shaking_head(v, turn, frame):
    """No."""
    on = ramp(frame, 62, 66) * (1 - ramp(frame, 76, 82))
    v["head"] = v["head"] + (0.0, 26.0 * on * math.sin((frame - 62) * 2 * math.pi / 12), 0.0)
    trembling(6, 24, 1.0)(v, turn, frame)


MOTIONS = {
    "stand": Motion([(0, STAND), (120, STAND)], loop=True, life=attentive),
    "tired": Motion([(0, TIRED), (60, TIRED)], loop=True, life=breathing(2.2, 0.25)),
    "come": Motion([(0, WALKS), (LANDS_AT, WALKS), (52, TAKES_HAT), (58, LIFTED), (BOW_AT, BOWING),
                    (74, BOWING.plus(back=(3, 0, 0))), (82, LIFTED), (88, TAKES_HAT), (92, TAKES_HAT.but(hand=0)),
                    (100, SALUTES), (108, SALUTES.plus(head=(0, 0, -6))), (122, STAND)],
                   life=scripted(walking, doff=lambda f: stepped(f, [(52, 1), (89, 0)]),
                                 hand=lambda f: stepped(f, [(48, 1), (90, 0)]))),
    "scalpels": Motion([(0, STAND), (12, BOWS), (16, BOWS), (23, OPENS), (28, PLUCKS), (FLICKS[0] - 4, COCKED),
                        (FLICKS[0], FLICKED, "fast"), (FLICKS[1] - 4, COCKED), (FLICKS[1], FLICKED, "fast"),
                        (FLICKS[2] - 4, COCKED), (FLICKS[2], FLICKED, "fast"), (62, FLICKED.plus(head=(-4, 0, 10))),
                        (80, STAND)],
                       life=scripted(darts=lambda f: stepped(f, [(29, 3), (FLICKS[0] - 1, 2), (FLICKS[1] - 1, 1),
                                                                 (FLICKS[2] - 1, 0)]),
                                     hand=lambda f: stepped(f, [(17, 1), (26, 2), (FLICKS[0] - 4, 0)]),
                                     open=lambda f: smooth(ramp(f, 16, 23)) * (1 - smooth(ramp(f, 58, 68))),
                                     **{f"fling{k + 1}": lambda f, at=at: ramp(f, at - 1, at - 1 + FLIES)
                                        for k, at in enumerate(FLICKS)})),
    "bedside": Motion([(0, STAND), (12, FOBS), (18, FOBS.plus(head=(3, 0, 0))), (30, DANGLES), (78, DANGLES),
                       (88, FOBS), (104, STAND)],
                      life=scripted(mesmerising, watch=lambda f: smooth(ramp(f, 14, 20)) * (f < 87),
                                    hand=lambda f: stepped(f, [(10, 2), (94, 0)]))),
    "operation": Motion([(0, STAND), (16, CONSIDERS), (34, CONSIDERS), (44, DRAWN_BACK),
                         (THRUST_AT - 4, DRAWN_BACK.plus(all=(0, 0, -0.6))), (THRUST_AT + 2, LUNGES, "fast"),
                         (70, LUNGES.plus(hips=(0, -0.4, 0.3))), (94, STAND)],
                        life=scripted(operating, hand=lambda f: stepped(f, [(10, 2), (40, 0)]),
                                      push=lambda f: smooth(ramp(f, THRUST_AT + 1, THRUST_AT + 14))
                                      * (1 - smooth(ramp(f, 72, 88))))),
    "compress": Motion([(0, STAND), (12, TAKES), (16, TAKES), (28, HOLDS),
                        (34, PEERS), (46, PEERS.plus(head=(2, 6, 0))),
                        (SHAKES[0], POURS), (SHAKES[1], POURS), (86, HOLDS), (98, TAKES), (112, STAND)],
                       life=scripted(shaking, bag=lambda f: stepped(f, [(14, 1), (99, 0)]),
                                     hand=lambda f: stepped(f, [(8, 1), (104, 0)]),
                                     lid=lambda f: smooth(ramp(f, 29, 35)) * (1 - smooth(ramp(f, 80, 87))))),
    "guard": Motion([(0, GUARDED), (60, GUARDED)], loop=True, life=breathing(0.6, 0.2)),
    "hit": Motion([(0, STAND), (5, REELED, "soft"), (10, REELED), (28, STAND)],
                  life=scripted(hop=lambda f: 1.4 * math.sin(math.pi * ramp(f, 2, 14)))),
    "great hit": Motion([(0, STAND), (6, SPUN, "soft"), (15, SPUN), (44, STAND)],
                        life=scripted(hop=lambda f: 5.5 * math.sin(math.pi * ramp(f, 3, 30)))),
    "dodge": Motion([(0, STAND), (7, SWERVED, "soft"), (15, SWERVED), (30, STAND)]),
    "fall": Motion([(0, TIRED), (10, TOTTERS, "soft"), (18, TOTTERS.plus(back=(-4, 0, 4))), (32, PULSE),
                    (44, PULSE.plus(head=(3, 0, 0))), (56, READS), (76, READS.plus(head=(4, -6, 0))),
                    (KNEELS_AT, KNEELS, "fast"), (88, KNEELS.plus(hips=(0, 0.6, 0))), (FALLS_AT, SAGS),
                    (DOWN_AT, LIES, "fast"), (DOWN_AT + 4, LIES.plus(tumble=(0, 0, 5), all=(0, 0.8, 0))),
                    (DOWN_AT + 9, LIES), (156, LIES)],
                   life=scripted(shaking_head,
                                 drops=lambda f: ramp(f, 16, 32),
                                 watch=lambda f: smooth(ramp(f, 46, 52)) * (f < KNEELS_AT - 4),
                                 hand=lambda f: stepped(f, [(22, 2), (KNEELS_AT - 4, 0)]),
                                 roll=lambda f: ramp(f, FALLS_AT + 2, FALLS_AT + 44))),
}
FINE = (0.05, 150.0, 0.01)


def pinned(world, rig, turns, moved, joint, at, turn):
    """Puts a joint at a place and turned a way whatever its parent does."""
    r, p = world[rig.joints[joint][0]]
    step = rig.at[joint] - rig.at[rig.joints[joint][0]]
    moved[joint] = r.T @ (at - p) - step
    turns[joint] = r.T @ turn


def _flight(k):
    """Where the scalpel k leaves his fingers, where it arrives, and the turn that points it along the way."""
    world = world_of_pose(FLICKED)
    r, p = world["handL"]
    start = p + r @ (RIG.at[f"dart{k + 1}"] - RIG.at["handL"])
    goal = (MEETS + ((k - 1) * 2.6, (1 - abs(k - 1)) * 2.0 - 1.0, 0.0)) / SIZE
    lean = math.radians(34.0 * (k - 1))
    built = hand_at_rest(FRAME.elbow, FRAME.wrist, 1) @ np.array([math.sin(lean), math.cos(lean), -0.12])
    return start, goal, between(built, goal - start)


FLIGHTS = [_flight(k) for k in range(3)]


def besides(v, turns, moved, sizes):
    """What the pose says of him that the springs may swing on."""
    low = float(np.clip((-3 - v["hips"][1]) / 7, 0, 1))         # his knees push the coat out, and the ground does
    for s, side in (("L", 1), ("R", -1)):
        turns[f"tail{s}1"] = turned(0, 0, (5 + 34 * low) * side)
    turns["tailB1"] = turned(46 * low, 0, 0)
    turns["flap"] = turned(0, OPEN * float(v["open"]), 0)
    moved["plunger"] = TUBE * 2.1 * float(v["push"])
    hand = int(round(float(v["hand"])))
    for k, name in enumerate(("openL", "gripL", "twoL")):
        sizes[name] = 1.0 if k == hand else NONE
    for k in range(3):
        sizes[f"dart{k + 1}"] = 1.0 if float(v["darts"]) > 2 - k + 0.5 else NONE
    for s, side in (("L", -1), ("R", 1)):
        turns["lid" + s] = turned(0, 0, 112 * float(v["lid"]) * side)
    watch = float(v["watch"])
    sizes["watch"] = max(watch, NONE) * 1.15


def after(rig, v, turns, moved, sizes):
    """What goes where a hand is, or falls: put there when the springs have swung."""
    lies = smooth(float(v["tumble"][2]) / -60)     # on the ground his skirts lie along him, not through it
    if lies > 0:
        for name in [f"tail{s}{k}" for s in "LRB" for k in (1, 2)] + ["capeL", "capeR", "capeB"]:
            turns[name] = _slerp(turns[name], np.eye(3), lies)
    for k, (start, goal, way) in enumerate(FLIGHTS):
        u = float(v[f"fling{k + 1}"])
        if 0.0 < u < 1.0:
            sizes[f"dart{k + 1}"] = 2.4
            world = rig.world(turns, moved)
            at = start + (goal - start) * u + (0.0, 2.5 * 4 * u * (1 - u) / SIZE, 0.0)
            pinned(world, rig, turns, moved, f"dart{k + 1}", at, way)
    world = rig.world(turns, moved)
    r, p = world["handL"]
    hole = p + r @ LEFT_HOLE
    # the watch hangs from between his fingers, each length a little behind the one above
    swing = float(v["swing"])
    pinned(world, rig, turns, moved, "watch", p + r @ (PINCH - rig.at["handL"]), turned(0, 0, swing))
    turns["chain"], turns["fob"] = turned(0, 0, 0.22 * swing), turned(0, 0, 0.12 * swing)
    if float(v["bag"]) > 0.5:          # held before him it is turned broad side on, and is a little larger
        sizes["bag"] = BAG_HELD
        pinned(world, rig, turns, moved, "bag", hole, turned(*v["lean"]) @ turned(0, 90, 0))
    head_turn, head_at = world["head"]
    on_head = head_at + head_turn @ (HAT - rig.at["head"])
    hop = float(v["hop"])
    if hop > 0.01:
        pinned(world, rig, turns, moved, "hat", on_head + (0.0, hop, -0.25 * hop), turned(0, 0, 5 * hop) @ head_turn)
    if float(v["doff"]) > 0.5:
        lies = turned(*v["tip"])
        pinned(world, rig, turns, moved, "hat", hole - lies @ BRIM, lies)
    roll = float(v["roll"])
    if roll > 0:            # it comes off as he strikes the ground, hops, and rolls away on its brim in a curve
        u = min(roll / 0.34, 1.0)
        land = np.array([13.0, 3.4, 7.0])
        if roll < 0.34:
            at = on_head * (1 - u) + land * u + (0.0, 5.0 * math.sin(math.pi * u), 0.0)
            lie = _slerp(head_turn, turned(0, 0, -88), smooth(u))
        else:
            w = (roll - 0.34) / 0.66
            gone = 1 - (1 - w) ** 2
            a = 2.2 * gone
            at = land + (7.0 * math.sin(a), 0.0, 7.0 * (1 - math.cos(a)))
            flat = smooth(ramp(w, 0.62, 1.0))
            spin = turned(0, -math.degrees(a), 0) @ turned(560 * gone * (1 - flat), 0, 0) @ turned(0, 0, -88)
            lie = _slerp(spin, turned(0, -math.degrees(a), 6), flat)
            at = at + (0.0, -3.0 * flat + 0.9 * abs(math.sin(w * 16)) * (1 - w), 0.0)
        pinned(world, rig, turns, moved, "hat", at, lie)
    drops = float(v["drops"])
    if drops > 0:           # the syringe slips from his fingers
        hr, hp = world["handR"]
        start, lie = hp + hr @ (rig.at["syr"] - rig.at["handR"]), hr
        u = drops * drops
        end = np.array([-9.0, 1.2, 8.0])
        down = between(TUBE, (0.45, 0.0, 0.9))
        at = start * (1 - u) + end * u
        turn = _slerp(lie, down, min(drops * 1.15, 1.0))
        if drops > 0.999:
            at, turn = end, down
        pinned(world, rig, turns, moved, "syr", at, turn)


def _slerp(a, b, u):
    """Part of the way from one turn to another."""
    from bones import part_of
    return part_of(b @ a.T, u) @ a


class Surgeon(People):
    def frames(self, rig, name):
        m = self.motions[name]
        values = [m.at(f) for f in range(m.frames)]
        frames = [self.stance(rig, v) for v in values]
        follow(rig, frames, self.springs, m.loop)
        for v, (turns, moved, sizes) in zip(values, frames):
            after(rig, v, turns, moved, sizes)
        return frames


PLAYER = Surgeon(MOTIONS, lambda rig, v: FRAME.stance(rig, v, besides), SPRINGS)
play, world_of, where = PLAYER.play, PLAYER.world_of, PLAYER.where
