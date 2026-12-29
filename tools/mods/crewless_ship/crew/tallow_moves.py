"""How Tallow moves: bent, leaning on his pole, in no hurry at all.

He faces +z and his left is +x; the pole is in his left hand. people.py says what the values of a pose are; his
besides those: `butt` is where the foot of the pole stands and `way` how the pole points, `low` how far up it his
left hand is, `two` 1 is his right hand on it too, `high` up it; `fist` and `point` say which right hand he has
(none: open), `brow` how far his eyebrows are up, and `puff` how far his moustache lifts as he speaks. A hand on the
pole is worked out from where the pole is (holding), so it cannot leave it.
"""

import math

import numpy as np

from tallow_body import HOOK, POLE, grip
from tallow_shape import ELBOW, FRAME, SHOULDER, WRIST
from people import People, breathing, turned, unit      # noqa: I001  (it finds the folder of the next)
from bones import Motion, Pose, Spring, between, hand_at_rest

# where the hook is when he lights a lamp: (-7, 19.5, 1) in the game's size, the lanterns' hooks being at 19
LAMP = np.array([-13.46, 37.5, 1.92])

SPRINGS = [Spring("tassel1", (-0.4, -2.3, 0.2), stiff=0.14, slow=0.80, most=34.0, hangs=0.3),
           Spring("tassel2", (0.0, -2.4, 0.0), stiff=0.12, slow=0.82, most=50.0, hangs=0.75),
           Spring("can", (0.0, -2.2, 0.2), stiff=0.14, slow=0.80, most=30.0, hangs=0.7),
           Spring("scarf", (0.3, -4.0, 0.2), stiff=0.18, slow=0.72, most=26.0, hangs=0.3)]
for _s, _side in (("L", 1), ("R", -1)):
    SPRINGS += [Spring("must" + _s + "1", (2.1 * _side, -1.9, 0.6), stiff=0.24, slow=0.70, most=16.0),
                Spring("must" + _s + "2", (0.8 * _side, -3.8, -0.4), stiff=0.17, slow=0.76, most=28.0, hangs=0.3)]
for _s in ("L", "R", "B"):
    SPRINGS += [Spring("tail" + _s + "1", (0.0, -3.6, 0.0), stiff=0.20, slow=0.72, most=30.0, hangs=0.35),
                Spring("tail" + _s + "2", (0.0, -3.6, 0.0), stiff=0.17, slow=0.74, most=26.0, hangs=0.25)]


STAND = Pose(all=(0, 0, 0), tumble=(0, 0, 0), hips=(0.7, -0.5, -0.2), turn=(3, 3, -3), back=(17, 2, -6),
             head=(-7, -4, 4),
             handR=(-6.5, 14.3, 0.6), poleR=(-1.0, 0.0, -0.9), aimR=(0.1, -1.0, 0.25), upR=(0.35, 0.1, 1.0),
             handL=(7, 17, 2), poleL=(1.0, -0.5, -0.5), palm=(-1.0, 0.0, 0.0), bend=(0, 0, 0),
             footL=(0.6, 0, 0.9), footR=(-0.5, 0, -0.6), toeL=(0, 16, 0), toeR=(0, -22, 0), loose=0,
             butt=(7.7, 0.0, 3.6), way=(-0.04, 1.0, -0.035), low=17.6, high=22.0, two=0, fist=0, point=0, brow=0,
             puff=0)

# --- what he says ---------------------------------------------------------------------------------
TELLS = STAND.but(handR=(-6.6, 18.6, 4.6), poleR=(-1.0, -0.6, -0.4), aimR=(-0.25, 0.3, 1.0), upR=(-0.9, 0.4, 0.0),
                  head=(-10, -10, 8), back=(13, -4, -4), brow=0.5)
SLY = STAND.but(handR=(-7.0, 19.6, 4.6), poleR=(-0.7, -1.0, -0.1), aimR=(0.05, 1.0, 0.2), upR=(1.0, 0.0, -0.2),
                point=1, head=(2, -15, -9), back=(22, -3, -7), turn=(4, -4, -3), brow=-0.25)
WIDE = STAND.but(handR=(-9.2, 18.0, 3.6), poleR=(-0.8, -0.8, -0.5), aimR=(-0.9, 0.15, 0.55), upR=(0.0, 0.3, 1.0),
                 head=(-13, 8, -6), back=(12, 6, -5), brow=0.8)

# --- there, on the board --------------------------------------------------------------------------
DRAWN = STAND.but(handR=(-5.6, 17.4, 4.2), aimR=(-0.4, 0.2, 1.0), upR=(0.0, 1.0, 0.0), point=1, head=(-4, -24, 0),
                  back=(15, -6, -6), brow=0.4)
POINTS = STAND.but(handR=(-10.8, 22.7, 1.4), poleR=(-0.3, -1.0, -0.4), aimR=(-1.0, 0.33, 0.12), upR=(0.0, 1.0, 0.0),
                   point=1, turn=(3, -12, -2), back=(13, -12, -4), head=(-11, -40, 0), brow=0.7)
BACK = POINTS.but(head=(-7, -2, -8), brow=0.4)

# --- the lamp ---------------------------------------------------------------------------------------
TAKES = STAND.but(butt=(1.2, 0.3, 6.4), way=(-0.1, 1.0, -0.02), low=14.6, high=19.4, two=1, fist=1,
                  hips=(0.0, -0.8, 0.0), turn=(2, -4, 0), back=(10, -4, 0), head=(-2, -6, 0),
                  poleR=(-1.0, -0.6, -0.2), poleL=(1.0, -0.6, -0.2))


def hooked(way, hook, **more):
    """The pose with the pole in both hands, pointing `way`, its hook at a place."""
    way = unit(way)
    return TAKES.but(butt=hook - between((0, 1, 0), way) @ (HOOK - POLE), way=way, **more)


HEFTS = TAKES.but(butt=(3.0, 2.0, 7.4), way=unit((-0.24, 1.0, -0.08)), low=13.0, high=18.2, hips=(0.0, -1.8, 0.0),
                  back=(13, -6, 0), head=(-12, -16, 0), brow=0.4)
UP = hooked((-0.43, 0.89, -0.15), LAMP, low=12.0, high=18.0, hips=(-0.4, -0.5, 0.0), turn=(-2, -10, 3),
            back=(2, -10, 5), head=(-22, -34, 6), brow=0.9)


def sway(deep):
    """Breathing, and a moustache and tassel that are never quite still."""
    breathe = breathing(deep, 0.35)

    def life(v, turn, frame):
        breathe(v, turn, frame)
        v["puff"] = v["puff"] + 0.07 * math.sin(2 * turn)
    return life


def looks(v, turn, frame):
    """Once in his rest he looks up the street and down it."""
    def bump(a, b, c, d):
        up = min(max((frame - a) / (b - a), 0), 1) * min(max((d - frame) / (d - c), 0), 1)
        return up * up * (3 - 2 * up)
    one, two = bump(30, 44, 56, 68), bump(64, 78, 88, 102)
    v["head"] = v["head"] + (-3 * one + 2 * two, -30 * one + 20 * two, 3 * two)
    v["back"] = v["back"] + (0, -4 * one + 3 * two, 0)
    v["brow"] = v["brow"] + 0.7 * one


def speech(v, turn, frame):
    said = max(math.sin(turn * 9), 0) * (0.5 + 0.5 * math.sin(turn * 2 + 1))
    v["puff"] = v["puff"] + 0.9 * said
    v["head"] = v["head"] + (3.2 * said, 0, 1.5 * math.sin(turn * 4))
    v["brow"] = v["brow"] + 0.2 * math.sin(turn * 3)


def lifting(v, turn, frame):
    """He holds it as still as he can, which is nearly still: the hook wanders a fifth of a unit."""
    on = min(max((frame - 36) / 6, 0), 1) * min(max((69 - frame) / 6, 0), 1)
    v["butt"] = v["butt"] + on * np.array([0.14 * math.sin(frame * 0.8), 0.12 * math.sin(frame * 1.7), 0.0])
    v["head"] = v["head"] + (0.8 * on * math.sin(frame * 1.7 - 0.5), 0, 0)
    v["puff"] = v["puff"] + 0.5 * on * max(math.sin(frame * 0.35), 0)


def both(*lives):
    def life(v, turn, frame):
        for one in lives:
            one(v, turn, frame)
    return life


MOTIONS = {
    "stand": Motion([(0, STAND), (120, STAND)], loop=True, life=both(sway(1.0), looks)),
    "talk": Motion([(0, STAND), (13, TELLS), (23, TELLS.plus(handR=(0.4, -0.9, 0.4), head=(5, 0, 0))), (31, TELLS),
                    (43, SLY), (50, SLY.plus(aimR=(-0.45, 0, 0))), (57, SLY.plus(head=(4, 0, 0), handR=(0, 0.6, 0))),
                    (69, WIDE),
                    (77, WIDE.plus(handR=(0.2, 0.8, 0.0))), (90, STAND)], loop=True, life=both(sway(0.7), speech)),
    "point": Motion([(0, STAND), (7, DRAWN), (15, POINTS.plus(handR=(-0.3, 0.6, 0)), "soft"), (19, POINTS),
                     (29, POINTS.plus(head=(3, 0, 0))), (38, BACK), (45, BACK)]),
    "light": Motion([(0, STAND), (16, TAKES), (27, HEFTS), (40, UP, "soft"), (65, UP), (76, HEFTS), (86, TAKES),
                     (100, STAND)], life=lifting),
}


def holding(side, v, up, shoulder):
    """(the wrist, the hand's turn) of a fist that holds the pole `up` of its length from its foot."""
    way = unit(v["way"])
    at = v["butt"] + way * up
    on = at - shoulder                      # the knuckles go round the pole from the shoulder's side
    on = unit(on - way * (on @ way))
    thumb = way * side                      # the thumb's side of the hand's space is up the pole on either hand
    frame = np.column_stack([thumb, on, np.cross(thumb, on)])
    return at - frame @ grip(), frame


def stance(rig, v):
    """His hands go to the pole, and then the body stands as any person's does."""
    v = dict(v)
    two = float(np.clip(v["two"], 0, 1))
    held_by = {}
    for s, side, up, weight in (("L", 1, v["low"], 1.0), ("R", -1, v["high"], two)):
        wrist, frame = holding(side, v, float(up), SHOULDER * (side, 1, 1) + v["hips"] + (0, 0, 1.0))
        v["hand" + s] = v["hand" + s] * (1 - weight) + wrist * weight
        held_by[s] = (frame, weight)

    def besides(v, turns, moved, sizes):
        world = rig.world({**turns, "base": np.eye(3)}, moved)
        for s, side in (("L", 1), ("R", -1)):
            frame, weight = held_by[s]
            if weight < 0.5:
                continue
            fore = world["fore" + s][0]
            turns["hand" + s] = fore.T @ frame @ hand_at_rest(ELBOW, WRIST, side).T
        turns["pole"] = between((0, 1, 0), v["way"])
        moved["pole"] = v["butt"] - POLE
        fist, point = float(v["fist"]) > 0.5, float(v["point"]) > 0.5
        for name, on in (("rfist", fist), ("rpoint", point and not fist), ("ropen", not point and not fist)):
            sizes[name] = 1.0 if on else 0.004
        brow, puff = float(v["brow"]), float(v["puff"])
        for s, side in (("L", 1), ("R", -1)):
            moved["brow" + s] = np.array([0.0, 0.45 * brow, 0.05 * brow])
            turns["brow" + s] = turned(0, 0, -9 * brow * side)
            turns["must" + s + "1"] = turned(-5 * puff, 0, -4 * puff * side)
    return FRAME.stance(rig, v, besides)


PLAYER = People(MOTIONS, stance, SPRINGS)
play, world_of, where = PLAYER.play, PLAYER.world_of, PLAYER.where
