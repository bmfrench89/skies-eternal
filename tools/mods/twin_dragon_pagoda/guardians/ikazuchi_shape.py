"""Ikazuchi, the Thunder Oni, in clay: a stout red oni about twice a person's height.

He stands on (0, 0, 0) and faces +z, his left is +x, one unit is the game's (a person is about 17 high).
His arms hang out from him, which keeps the clay of an arm out of the clay of his side. JOINTS are the
points his bones turn about; ikazuchi_body.py puts the skin of these shapes on them.
"""

import numpy as np

from sculpt import Clay, ball, block, chain, limb, turn

SHOULDER, ELBOW, WRIST = np.array([7.7, 22.4, -0.6]), np.array([12.1, 17.4, -0.8]), np.array([15.7, 12.9, 0.9])
HIP, KNEE, ANKLE = np.array([3.5, 11.0, -0.2]), np.array([4.9, 6.3, 0.9]), np.array([5.2, 2.2, -0.5])
JOINTS = {
    "pelvis": (0.0, 11.6, -0.2), "belly": (0.0, 13.8, -0.8), "waist": (0.0, 16.6, -1.2), "chest": (0.0, 19.4, -1.3),
    "neck": (0.0, 24.4, -0.4), "head": (0.0, 26.6, 0.9), "jaw": (0.0, 27.6, 1.6),
    "arm": tuple(SHOULDER), "fore": tuple(ELBOW), "hand": tuple(WRIST),
    "thigh": tuple(HIP), "shin": tuple(KNEE), "foot": tuple(ANKLE), "toes": (5.4, 0.8, 2.4),
}


def body():
    c = Clay(mirrored=True)
    t = dict(name="torso")
    c.add(ball((0, 11.6, -0.4), (5.0, 3.6, 4.0)), **t)
    c.add(ball((0, 15.2, 1.1), (5.9, 4.9, 5.5)), 2.0, **t)                  # the belly
    c.add(ball((0, 20.6, -0.8), (6.6, 4.9, 4.7)), 1.6, **t)                 # the ribs
    c.add(ball((0, 23.0, -2.2), (5.4, 3.0, 3.2)), 1.5, **t)
    c.add(limb((0.6, 25.6, -1.0), (6.0, 23.8, -1.0), 2.0, 1.7), 1.2, **t)   # from the neck to the shoulder
    c.add(limb((5.0, 20.6, -2.4), (3.8, 15.6, -1.9), 2.4, 2.0), 2.4, **t)   # the broad muscle of the back
    c.add(ball((2.9, 21.4, 2.9), (3.3, 2.3, 1.7), turn(-14, 18, -8)), 0.45, **t)    # the breast
    c.add(limb((0, 23.8, -0.6), (0, 27.6, 1.2), 2.8, 2.6), 0.9, **t)
    c.add(limb((0.5, 24.0, 1.9), (5.6, 24.6, 0.7), 0.5, 0.4), 0.7, **t)     # the collar bone
    for y, x, z in ((18.6, 5.2, 2.2), (17.2, 5.6, 1.7)):                    # two folds of his flank
        c.add(limb((x - 1.1, y, z + 1.2), (x - 0.1, y + 0.5, z - 2.6), 1.0, 0.8), 1.0, **t)
    c.cut(ball((0, 14.6, 6.75), (0.42, 0.55, 0.7)), 0.35, **t)              # the navel
    c.cut(limb((0, 19.3, 4.4), (0, 23.0, 2.8), 0.3, 0.35), 0.6, **t)        # the line down his breast
    c.cut(limb((0, 14.5, -5.7), (0, 23.0, -6.1), 0.5, 0.4), 1.6, **t)       # and down his back
    a = dict(name="arm")
    way = (ELBOW - SHOULDER) / np.linalg.norm(ELBOW - SHOULDER)
    c.add(ball(SHOULDER + (0.5, 0.2, 0.1), (3.0, 3.1, 2.9)), 0.55, **a)
    c.add(limb(SHOULDER + way * 1.5, ELBOW, 2.1, 1.7), 0.8, **a)
    c.add(ball(SHOULDER + way * 3.7 + (0.1, 0.2, 1.0), (1.55, 2.5, 1.4), turn(0, 0, 41)), 0.5, **a)
    c.add(ball(SHOULDER + way * 3.9 + (0.2, -0.2, -1.0), (1.6, 2.7, 1.4), turn(0, 0, 41)), 0.6, **a)
    along = (WRIST - ELBOW) / np.linalg.norm(WRIST - ELBOW)
    c.add(limb(ELBOW, WRIST, 1.9, 1.5), 0.6, **a)
    c.add(ball(ELBOW + along * 1.9 + (0.5, 0.4, 0.1), (1.7, 2.8, 1.95), turn(-20, 0, 38)), 0.6, **a)
    c.add(ball(ELBOW + along * 1.8 + (-0.5, -0.4, 0.2), (1.6, 2.6, 1.75), turn(-20, 0, 38)), 0.6, **a)
    c.add(ball(ELBOW + (0.1, 0.1, -1.0), (1.0, 1.0, 0.9)), 0.6, **a)
    leg = dict(name="leg")
    c.add(limb(HIP + (0.1, -0.2, 0.2), KNEE, 3.3, 2.2), 0.9, **leg)
    c.add(ball((5.1, 9.0, 1.3), (2.0, 3.0, 1.8), turn(-8, 0, 14)), 0.7, **leg)
    c.add(ball(KNEE + (0.05, 0.1, 1.1), (1.5, 1.5, 1.1)), 0.45, **leg)
    c.add(limb(KNEE, ANKLE, 2.0, 1.45), 0.6, **leg)
    c.add(ball((5.3, 4.9, -0.9), (1.75, 2.2, 1.6), turn(8, 0, 0)), 0.6, **leg)
    c.add(ball((5.2, 1.3, -1.1), (1.5, 1.3, 1.5)), 0.7, **leg)              # the heel
    c.add(limb((5.2, 1.5, -0.4), (5.4, 1.05, 2.6), 1.5, 1.25, ((0, 1, 0), 1.15)), 0.8, **leg)
    for x, z, r in ((3.95, 3.75, 1.0), (5.5, 4.2, 1.05), (6.95, 3.6, 0.92)):
        c.add(limb((5.3 + (x - 5.3) * 0.55, 1.0, 2.0), (x, 0.85, z), r * 0.95, r), 0.28, **leg)
    c.cut(block((5.0, -2.0, 0.0), (9.0, 2.0, 9.0), 0.0), 0.15, **leg)       # flat on the ground
    return c


def head():
    """The head without the jaw: down to the upper lip, with the roof of the mouth under it."""
    c = Clay(mirrored=True)
    c.add(ball((0, 30.2, 1.0), (4.0, 3.7, 4.0)), name="skin")
    c.add(ball((0, 28.6, 2.0), (3.7, 2.7, 3.5)), 1.2, name="skin")
    c.add(ball((2.35, 28.2, 3.9), (1.6, 1.35, 1.3)), 0.6, name="skin")      # the cheek
    c.cut(ball((1.85, 29.7, 5.45), (1.35, 0.95, 1.0), turn(0, 0, 14)), 0.5, name="skin")
    c.add(ball((1.75, 29.6, 4.05), 1.18), 0.0, name="eye")
    c.add(limb((0.5, 30.45, 5.2), (3.3, 31.7, 3.7), 0.85, 0.75), 0.9, name="skin")      # the brow, drawn down
    c.add(ball((0, 30.9, 4.95), (0.75, 0.9, 0.55)), 0.5, name="skin")
    c.add(limb((0, 30.2, 5.0), (0, 28.8, 6.0), 0.62, 0.95), 0.35, name="skin")
    c.add(ball((0, 28.55, 6.05), (1.05, 0.9, 1.0)), 0.3, name="skin")
    c.add(ball((1.05, 28.3, 5.55), (0.85, 0.7, 0.8)), 0.3, name="skin")
    c.cut(ball((0.62, 27.75, 6.2), (0.4, 0.38, 0.45)), 0.2, name="skin")
    c.add(limb((0.55, 27.6, 5.35), (2.9, 26.85, 3.7), 0.78, 0.75), 0.4, name="skin")        # the upper lip
    c.add(limb((3.7, 29.6, 0.9), (6.3, 31.6, -0.6), 1.05, 0.2, ((0.35, 0.0, 1.0), 1.9)), 0.4, name="skin")  # the ear
    c.cut(limb((4.3, 29.9, 1.7), (5.7, 31.1, 0.6), 0.5, 0.15), 0.3, name="skin")
    c.cut(ball((0, 26.1, 3.4), (2.75, 1.25, 2.55)), 0.2, name="mouth")
    return c


def jaw():
    c = Clay(mirrored=True)
    c.add(ball((0, 25.3, 3.4), (2.9, 1.5, 2.5)), name="skin")
    c.add(limb((2.75, 28.0, 0.9), (2.6, 25.5, 3.2), 0.9, 1.3), 0.9, name="skin")
    c.add(ball((0, 25.0, 5.2), (1.7, 1.05, 1.1)), 0.7, name="skin")
    c.add(limb((0.0, 26.35, 5.75), (1.5, 26.35, 5.25), 0.55, 0.55), 0.3, name="skin")       # the lower lip
    c.add(limb((1.5, 26.35, 5.25), (3.0, 26.7, 3.3), 0.55, 0.5), 0.3, name="skin")
    c.cut(ball((0, 26.9, 3.2), (2.3, 1.05, 2.0)), 0.2, name="mouth")
    return c


# The hands in a space of their own: +y the way the arm goes, +x the thumb's side, the palm looks to -z.
HANDLE = np.array([0.0, 2.35, -1.25])       # where the middle of what the fist holds goes through, along x


def fist():
    c = Clay()
    c.add(limb((0, -0.4, 0), (0, 0.8, 0), 1.3, 1.45, ((0, 0, 1), 1.15)), name="skin")
    c.add(block((0, 1.9, 0.0), (1.85, 1.5, 0.95), 0.8), 0.6, name="skin")
    for x in (-1.25, 0.05, 1.35):
        c.add(chain([(x, 2.9, 0.15), (x, 3.75, -0.75), (x, 3.65, -2.0), (x, 2.7, -2.65), (x, 1.75, -2.35)],
                    [0.78, 0.78, 0.74, 0.68, 0.6]), 0.16, name="skin")
    c.add(chain([(1.5, 0.7, -0.3), (2.1, 1.6, -1.4), (1.9, 2.6, -2.6), (0.7, 3.1, -3.2)], [0.85, 0.8, 0.72, 0.62]),
          0.25, name="skin")
    return c


def claw():
    c = Clay()
    c.add(limb((0, -0.4, 0), (0, 0.8, 0), 1.3, 1.45, ((0, 0, 1), 1.15)), name="skin")
    c.add(block((0, 1.9, 0.0), (1.85, 1.55, 0.95), 0.8), 0.6, name="skin")
    c.add(ball((0.9, 1.0, -0.7), (1.0, 1.2, 0.7)), 0.5, name="skin")
    for x, out in ((-1.25, -0.75), (0.05, 0.0), (1.35, 0.7)):
        c.add(chain([(x, 2.9, 0.1), (x + out * 0.7, 4.6, 0.0), (x + out * 1.2, 5.9, -0.9),
                     (x + out * 1.3, 6.6, -2.1)],
                    [0.8, 0.8, 0.7, 0.55]), 0.18, name="skin")
    c.add(chain([(1.4, 0.8, -0.3), (2.6, 1.8, -1.0), (3.2, 3.1, -1.9), (3.1, 4.1, -2.7)], [0.88, 0.85, 0.72, 0.55]),
          0.25, name="skin")
    return c


# piece: (its clay, the box it is in, how fine it is cut, its triangles, how much of the picture it gets)
PIECES = {
    "body": (body, (0.0, -0.4, -7.5), (19.0, 28.6, 8.5), 0.36, 2300, 1.0),
    "head": (head, (0.0, 25.2, -4.0), (7.4, 34.8, 8.2), 0.19, 1150, 1.9),
    "jaw": (jaw, (0.0, 23.0, -0.4), (5.4, 29.4, 7.4), 0.19, 360, 1.7),
    "fist": (fist, (-2.6, -2.2, -4.4), (3.4, 5.4, 2.2), 0.2, 480, 1.3),
    "claw": (claw, (-3.8, -2.2, -3.6), (4.4, 7.8, 2.2), 0.2, 560, 1.3),
}
MIRRORED = ("body", "head", "jaw")
MARGIN = 0.004


def seams(name, p, n):
    """For each face, by its middle and its way: which patch it is cut into, and an angle round it that jumps where
    the patch is slit."""
    label, angle = np.zeros(len(p), int), np.zeros(len(p))

    def round_of(a, b, back):
        """The angle round the line from a to b, with the jump on the side `back`."""
        way = (b - a) / np.linalg.norm(b - a)
        back = back - way * (back @ way)
        back = back / np.linalg.norm(back)
        side = np.cross(way, back)
        q = p - a
        return np.arctan2(-(q @ side), -(q @ back))
    if name == "body":
        clay = body()
        d = {k: clay.far(p, only=(k,)) for k in ("torso", "arm", "leg")}
        arm = (d["arm"] < d["torso"]) & (p[:, 0] > 5.5)
        leg = (d["leg"] < d["torso"]) & (p[:, 1] < 11.0) & ~arm
        upper = (p - ELBOW) @ (WRIST - ELBOW) < 0
        label[arm], label[leg], label[p[:, 1] > 25.8] = 1, 2, 4
        angle = np.where(arm, np.where(upper, round_of(SHOULDER, ELBOW, np.array([-1.0, -1.0, -0.4])),
                                       round_of(ELBOW, WRIST, np.array([-1.0, -1.0, -0.4]))), angle)
        angle = np.where(leg, round_of(HIP, ANKLE, np.array([-1.0, 0.0, -0.2])), angle)
        sole = (n[:, 1] < -0.75) & (p[:, 1] < 0.7)
        label[sole] = 3
    elif name in ("fist", "claw"):
        label = np.where(n[:, 2] + 0.25 * np.clip(-p[:, 2] - 1.0, 0, 2) > 0, 0, 1)
    elif name == "head":
        label = np.where((p[:, 1] < 27.4) & (n[:, 1] < -0.2) & (p[:, 2] < 5.6), 1, 0)       # the roof of the mouth
        label[(p[:, 0] > 4.15) & (n[:, 2] < 0.0)] = 2       # the back of the ear
    elif name == "jaw":
        label = np.where((n[:, 1] > 0.45) & (p[:, 1] > 25.4) & (p[:, 2] < 5.6), 1, 0)
    return label, angle
