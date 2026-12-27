"""Hayate, the Tengu Lord, in clay: a lean mountain priest with a red face and a long nose, on clogs of one tooth.

He faces +z, his left is +x, the ground is y = 0 and the soles of his feet are on the clogs, at SOLE. Only what is
skin, hair or drawn tight is clay: his head, the cap of his mane, his hands, his jacket, the baggy trousers, his
shins and his socks. Sleeves, clogs, wings, fan and all he wears are cloth, wood and feathers, made in
hayate_body.py. JOINTS are the points his bones turn about.
"""

import numpy as np

from sculpt import Clay, ball, block, chain, limb, turn

SHOULDER, ELBOW, WRIST = np.array([4.5, 26.5, -0.7]), np.array([8.4, 22.9, -1.1]), np.array([12.0, 19.4, 0.3])
HIP, KNEE, ANKLE = np.array([1.9, 16.8, 0.0]), np.array([3.0, 10.7, 0.8]), np.array([3.2, 5.2, -0.6])
SOLE = 3.4
JOINTS = {
    "pelvis": (0.0, 17.4, 0.0), "belly": (0.0, 19.2, -0.1), "waist": (0.0, 21.0, -0.3), "chest": (0.0, 23.0, -0.5),
    "neck": (0.0, 27.5, -0.8), "head": (0.0, 29.6, -0.3), "arm": tuple(SHOULDER), "fore": tuple(ELBOW),
    "hand": tuple(WRIST), "thigh": tuple(HIP), "shin": tuple(KNEE), "foot": tuple(ANKLE),
}
EYE = np.array([1.24, 32.42, 2.72])


def body():
    c = Clay(mirrored=True)
    c.add(limb((0, 30.6, -0.3), (0, 26.6, -0.7), 1.45, 1.75), name="skin")
    robe = dict(name="robe")
    c.add(ball((0, 25.0, -0.6), (4.2, 3.4, 2.75)), 0.6, **robe)             # his ribs
    c.add(ball((1.7, 25.2, 1.0), (2.1, 1.75, 1.25), turn(-6, 14, -6)), 0.7, **robe)     # his breast
    c.add(limb((0.8, 27.3, -0.8), (4.4, 26.6, -0.7), 1.45, 1.65), 0.8, **robe)
    c.add(limb((0, 23.4, -0.4), (0, 19.8, -0.1), 2.85, 2.6, ((0, 0, 1), 0.86)), 1.1, **robe)
    c.add(ball((0, 18.4, -0.1), (3.1, 1.9, 2.45)), 0.9, **robe)
    c.cut(limb((0, 28.9, 1.9), (0, 25.9, 2.9), 1.25, 0.35), 0.45, name="collar")         # it opens at his throat
    c.add(limb((0, 30.6, -0.3), (0, 26.4, -0.5), 1.4, 1.7), 0.2, name="skin")
    way = (ELBOW - SHOULDER) / np.linalg.norm(ELBOW - SHOULDER)
    c.add(limb(SHOULDER, ELBOW, 1.75, 1.5), 0.7, name="sleeve")
    along = (WRIST - ELBOW) / np.linalg.norm(WRIST - ELBOW)
    c.add(limb(ELBOW, WRIST, 1.2, 0.8), 0.4, name="arm")
    c.add(ball(ELBOW + along * 1.6 + way * 0.1, (1.1, 1.9, 1.25), turn(0, 0, 45)), 0.6, name="arm")
    pants = dict(name="pants")
    c.add(ball((0, 17.0, 0.0), (3.2, 1.9, 2.6)), 0.8, **pants)
    c.add(limb(HIP + (0.35, 0.2, 0.1), KNEE + (0.35, 1.2, 0.0), 2.55, 2.95), 0.9, **pants)
    c.add(ball(KNEE + (0.35, -0.5, -0.2), (2.95, 2.1, 2.9)), 1.0, **pants)  # it bags over the band at his shin
    c.add(ball((3.25, 9.0, 0.5), (2.35, 1.15, 2.3)), 0.6, **pants)
    for a, deep in ((-62, 0.34), (-20, 0.42), (22, 0.40), (64, 0.34), (118, 0.34), (165, 0.40), (212, 0.34)):
        b = np.radians(a)                                                   # pleats, from the hip down
        side = np.array([np.sin(b), 0.0, np.cos(b)])
        c.cut(chain([HIP + (0.4, 0.4, 0.1) + side * 2.75, KNEE + (0.35, 2.4, 0.1) + side * 3.15,
                     KNEE + (0.35, -1.1, -0.1) + side * 2.95], [0.16, deep, 0.2]), 0.5, **pants)
    leg = dict(name="leg")
    c.add(limb((3.15, 9.4, 0.5), ANKLE, 1.5, 0.98), 0.25, **leg)
    c.add(ball((3.2, 7.6, -0.2), (1.35, 1.7, 1.35)), 0.5, **leg)
    c.add(ball((3.2, 4.3, -0.95), (0.95, 0.95, 1.05)), 0.5, **leg)          # his heel
    c.add(limb((3.2, 4.6, -0.3), (3.4, 4.15, 1.9), 1.05, 0.88, ((0, 1, 0), 1.2)), 0.5, **leg)
    c.add(limb((2.8, 4.0, 1.6), (2.75, 3.95, 3.0), 0.62, 0.58), 0.3, **leg)         # the great toe, by itself
    c.add(limb((3.75, 4.0, 1.5), (3.9, 3.95, 2.7), 0.8, 0.7), 0.3, **leg)
    c.cut(limb((3.18, 4.9, 3.6), (3.16, 4.3, 1.9), 0.14, 0.08), 0.15, **leg)
    c.cut(block((3.3, SOLE - 2.0, 0.0), (4.0, 2.0, 6.0), 0.0), 0.1, **leg)          # flat on the clog
    return c


def head():
    c = Clay(mirrored=True)
    skin = dict(name="skin")
    c.add(ball((0, 32.7, -0.1), (2.75, 2.95, 3.0)), **skin)
    c.add(ball((0, 31.2, 0.7), (2.35, 2.5, 2.35)), 0.8, **skin)
    c.add(limb((0.35, 28.75, 2.0), (2.15, 30.6, -0.1), 0.72, 0.95), 0.7, **skin)            # the jaw
    c.add(ball((0, 28.55, 2.45), (0.95, 0.72, 0.75)), 0.55, **skin)
    c.add(ball((1.72, 31.15, 1.95), (1.05, 0.72, 0.95), turn(0, 0, 18)), 0.5, **skin)       # the cheek bone
    c.cut(ball((1.75, 29.75, 2.55), (0.75, 0.95, 0.65), turn(0, 0, -10)), 0.6, **skin)      # and hollow under it
    c.cut(ball((1.28, 32.42, 3.35), (1.0, 0.52, 0.75), turn(0, 0, 12)), 0.4, **skin)
    c.add(ball((1.2, 32.4, 2.05), (0.95, 0.85, 0.85)), 0.08, name="eye")
    c.add(limb((0.42, 32.85, 3.18), (2.5, 34.05, 1.55), 0.55, 0.26), 0.55, **skin)           # the brow, drawn down
    c.add(ball((0, 33.15, 2.85), (0.62, 0.75, 0.5)), 0.4, **skin)
    c.add(chain([(0, 32.6, 2.75), (0, 32.15, 3.5), (0, 31.8, 4.5), (0, 31.68, 5.6), (0, 31.6, 6.6), (0, 31.36, 7.5),
                 (0, 30.92, 8.2)], [0.55, 0.78, 0.94, 0.86, 0.74, 0.58, 0.36]), 0.4, **skin)     # the nose
    c.add(ball((0.62, 31.0, 3.15), (0.5, 0.42, 0.62)), 0.3, **skin)
    c.cut(ball((0.55, 30.68, 3.55), (0.24, 0.2, 0.32)), 0.15, **skin)
    c.cut(limb((1.05, 31.0, 3.3), (1.85, 29.5, 2.5), 0.14, 0.2), 0.4, **skin)               # the fold to his mouth
    c.add(limb((0.0, 30.0, 2.95), (1.4, 29.5, 2.3), 0.36, 0.26), 0.4, **skin)               # his lips, drawn down
    c.add(limb((0.0, 29.35, 2.88), (1.1, 29.1, 2.35), 0.32, 0.24), 0.35, **skin)
    c.cut(limb((-0.2, 29.7, 3.4), (1.6, 29.2, 2.6), 0.12, 0.1), 0.1, name="mouth")
    c.add(limb((2.5, 31.9, -0.2), (4.35, 33.9, -1.5), 0.78, 0.12, ((0.4, 0.0, 1.0), 2.2)), 0.35, **skin)     # an ear
    c.cut(limb((2.95, 32.2, 0.35), (3.85, 33.3, -0.5), 0.34, 0.1), 0.2, **skin)
    return c


def cap():
    """His mane as far as it lies on his head: swept back off his forehead, down over his nape."""
    c = Clay(mirrored=True)
    hair = dict(name="hair")
    c.add(ball((0, 33.6, -0.75), (3.05, 2.75, 3.3)), **hair)
    c.add(limb((0, 32.4, -2.0), (0, 28.6, -2.6), 2.75, 2.2, ((0, 0, 1), 1.15)), 1.0, **hair)
    c.add(limb((2.3, 33.0, -0.9), (2.1, 29.6, -1.7), 0.85, 0.9), 0.6, **hair)
    c.cut(chain([(0, 30.0, 3.4), (0, 33.6, 3.9)], [2.6, 2.05]), 0.25, name="face")
    c.cut(block((0, 29.0, 2.3), (3.4, 4.4, 2.6), 0.4), 0.2, name="face")
    for x, y, z, tx, ty, tz, r in ((0.55, 35.1, 1.5, 1.0, 36.9, -1.2, 0.62), (1.55, 34.7, 1.25, 2.5, 36.3, -1.6, 0.6),
                                   (2.4, 33.9, 0.6, 3.75, 34.9, -2.2, 0.6), (0.7, 35.9, -0.8, 1.2, 37.0, -4.0, 0.7),
                                   (2.2, 34.8, -1.4, 3.3, 35.2, -4.2, 0.7), (2.6, 32.4, -1.3, 3.5, 32.4, -3.8, 0.65)):
        c.add(limb((x, y, z), (tx, ty, tz), r, 0.1), 0.3, **hair)           # tufts that the wind has set
    for a in (14, 40, 68):              # furrows from his forehead to his nape
        b = np.radians(a)
        c.cut(chain([(2.1 * np.sin(b), 35.6 - 0.6 * b, 1.6), (3.2 * np.sin(b), 36.55 - 1.3 * b * b, -0.8),
                     (3.1 * np.sin(b), 34.6 - 1.2 * b * b, -3.6)], [0.12, 0.24, 0.2]), 0.4, **hair)
    return c


# The hands in a space of their own: +y the way the arm goes, +x the thumb's side, the palm looks to -z.
HANDLE = np.array([0.0, 1.55, -0.95])       # where the middle of what the fist holds goes through, along x


def fist():
    c = Clay()
    c.add(limb((0, -2.2, 0), (0, 0.4, 0), 0.82, 0.82, ((0, 0, 1), 1.15)), name="skin")
    c.add(block((0, 1.25, 0.05), (1.12, 0.98, 0.5), 0.42), 0.4, name="skin")
    for x, r in ((-0.86, 0.40), (-0.28, 0.45), (0.32, 0.46), (0.92, 0.44)):
        c.add(chain([(x, 2.0, 0.12), (x, 2.55, -0.45), (x, 2.5, -1.35), (x, 1.75, -1.85), (x, 1.05, -1.6)],
                    [r, r, r * 0.95, r * 0.86, r * 0.76]), 0.09, name="skin")
    c.add(chain([(0.95, 0.4, -0.2), (1.45, 1.05, -0.95), (1.3, 1.8, -1.8), (0.5, 2.15, -2.2)],
                [0.5, 0.48, 0.42, 0.36]), 0.16, name="skin")
    return c


def hand():
    """Open, with claws: the hand that makes his signs and holds his conch."""
    c = Clay()
    c.add(limb((0, -2.2, 0), (0, 0.4, 0), 0.82, 0.76, ((0, 0, 1), 1.15)), name="skin")
    c.add(block((0, 1.25, 0.0), (1.1, 1.05, 0.46), 0.4), 0.45, name="skin")
    c.add(ball((0.55, 0.8, -0.35), (0.55, 0.85, 0.45)), 0.3, name="skin")
    for x, long, out, bow in ((-0.86, 1.9, -0.42, 0.95), (-0.29, 2.45, -0.16, 0.75), (0.30, 2.6, 0.06, 0.6),
                              (0.86, 2.3, 0.34, 0.5)):
        c.add(chain([(x, 2.05, 0.0), (x + out * 0.4, 2.1 + long * 0.42, 0.08 - bow * 0.15),
                     (x + out * 0.8, 2.1 + long * 0.74, -bow * 0.5), (x + out, 2.1 + long, -bow * 1.1)],
                    [0.40, 0.37, 0.31, 0.10]), 0.1, name="skin")
    c.add(chain([(0.8, 0.45, -0.25), (1.55, 1.2, -0.65), (1.95, 2.1, -1.0), (1.95, 2.9, -1.3)],
                [0.48, 0.42, 0.34, 0.12]), 0.2, name="skin")
    return c


# piece: (its clay, the box it is in, how fine it is cut, its triangles, how much of the picture it gets)
PIECES = {
    "body": (body, (0.0, 3.2, -4.4), (13.4, 31.2, 4.6), 0.23, 1500, 1.0),
    "head": (head, (0.0, 27.4, -3.6), (4.8, 36.2, 9.6), 0.13, 900, 2.1),
    "cap": (cap, (0.0, 26.0, -5.6), (4.2, 38.0, 3.4), 0.16, 420, 0.9),
    "fist": (fist, (-1.8, -3.2, -2.9), (2.2, 3.2, 1.0), 0.12, 400, 1.2),
    "hand": (hand, (-1.9, -3.2, -2.0), (2.6, 5.0, 1.0), 0.1, 420, 1.2),
}
MIRRORED = ("body", "head", "cap")
MARGIN = 0.004


def seams(name, p, n):
    """For each face, by its middle and its way: which patch it is cut into, and an angle round it that jumps where
    the patch is slit."""
    label, angle = np.zeros(len(p), int), np.zeros(len(p))

    def round_of(a, b, back):
        way = (b - a) / np.linalg.norm(b - a)
        back = back - way * (back @ way)
        side = np.cross(way, back / np.linalg.norm(back))
        q = p - a
        return np.arctan2(-(q @ side), -(q @ back) / np.linalg.norm(back))
    if name == "body":
        clay = body()
        d = {k: clay.far(p, only=(k,)) for k in ("robe", "sleeve", "arm", "pants", "leg", "skin")}
        label = np.where(n[:, 2] > -0.05, 0, 1)
        arm = (np.minimum(d["arm"], d["sleeve"]) < np.minimum(d["robe"], d["skin"])) & (p[:, 0] > 4.6)
        pants = (np.minimum(d["pants"], d["leg"]) < d["robe"]) & (p[:, 1] < 18.6) & ~arm
        leg = pants & (d["leg"] < d["pants"])
        label[arm], label[pants], label[leg] = 2, 3, 4
        label[(p[:, 1] > 27.6) & (np.hypot(p[:, 0], p[:, 2] + 0.5) < 2.0) & ~arm] = 5
        angle = np.where(arm, round_of(SHOULDER, WRIST, np.array([-1.0, -1.0, -0.4])), angle)
        angle = np.where(pants, round_of(HIP, KNEE, np.array([-1.0, 0.0, -0.4])), angle)
        angle = np.where(leg, round_of(KNEE, ANKLE, np.array([0.0, 0.0, -1.0])), angle)
        label[(n[:, 1] < -0.8) & (p[:, 1] < SOLE + 0.3)] = 6
    elif name == "head":
        label = np.where(p[:, 2] + 0.35 * n[:, 2] > 0.0, 0, 1)
        nose = (p[:, 2] > 3.75) & (np.hypot(p[:, 0], p[:, 1] - 31.6) < 1.4)
        label[nose] = 2
        label[(p[:, 0] > 3.0) & (n[:, 2] < 0.0)] = 3        # the back of the ear
    elif name == "cap":
        inside = (p[:, 1] < 34.2) & (n[:, 2] > 0.55) & (p[:, 0] < 2.9)
        label = np.where(p[:, 2] + 0.4 * n[:, 2] > -1.4, 0, 1)
        label[inside] = 2
    else:
        label = np.where(n[:, 2] + 0.25 * np.clip(-p[:, 2] - 0.7, 0, 2) > 0, 0, 1)
    return label, angle
