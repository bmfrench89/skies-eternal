"""A crow tengu, in clay: the small winged servant of Hayate, as high as a person, half boy and half crow.

It faces +z, its left is +x, and it flies: its claws hang over the ground, which is y = 0. Clay is what is feathered,
bare or drawn tight: its head with the beak, its tunic, its short trousers, its hands. Wings, claws, staff and all it
wears are made in crow_body.py. JOINTS are the points its bones turn about.
"""

import numpy as np

from hayate_shape import fist
from sculpt import Clay, ball, chain, limb, turn

SHOULDER, ELBOW, WRIST = np.array([2.2, 11.7, -0.3]), np.array([4.1, 9.9, -0.5]), np.array([5.8, 8.2, 0.3])
HIP, KNEE, ANKLE = np.array([1.15, 7.0, 0.0]), np.array([1.6, 4.7, 0.6]), np.array([1.6, 2.4, -0.2])
JOINTS = {
    "pelvis": (0.0, 7.4, 0.0), "waist": (0.0, 8.8, -0.1), "chest": (0.0, 10.2, -0.2), "neck": (0.0, 12.2, -0.3),
    "head": (0.0, 13.2, -0.1), "arm": tuple(SHOULDER), "fore": tuple(ELBOW), "hand": tuple(WRIST),
    "thigh": tuple(HIP), "shin": tuple(KNEE), "foot": tuple(ANKLE),
}
EYE = np.array([1.32, 15.85, 1.75])


def body():
    c = Clay(mirrored=True)
    c.add(limb((0, 13.6, -0.2), (0, 11.4, -0.3), 1.3, 1.5), name="down")
    robe = dict(name="robe")
    c.add(ball((0, 10.7, -0.2), (2.15, 1.9, 1.7)), 0.4, **robe)
    c.add(limb((0.5, 11.9, -0.3), (2.1, 11.6, -0.3), 0.9, 0.95), 0.5, **robe)
    c.add(ball((0, 8.6, -0.05), (1.85, 1.7, 1.6)), 0.7, **robe)
    c.add(limb(SHOULDER, ELBOW, 1.0, 0.95), 0.45, name="sleeve")
    c.add(limb(ELBOW, WRIST, 0.72, 0.52), 0.25, name="arm")
    pants = dict(name="pants")
    c.add(ball((0, 7.2, 0.0), (1.9, 1.15, 1.6)), 0.5, **pants)
    c.add(limb(HIP + (0.1, 0.1, 0.05), KNEE + (0.1, 0.7, 0.0), 1.45, 1.55), 0.5, **pants)
    c.add(ball(KNEE + (0.1, 0.05, -0.05), (1.6, 1.0, 1.55)), 0.5, **pants)
    c.add(limb(KNEE + (0, -0.4, 0.0), ANKLE, 0.46, 0.34), 0.15, name="leg")
    return c


def head():
    c = Clay(mirrored=True)
    down = dict(name="down")
    c.add(ball((0, 15.6, -0.1), (2.35, 2.25, 2.5)), **down)
    c.add(ball((0, 14.5, 0.3), (2.05, 1.6, 2.0)), 0.7, **down)
    for x, y, z, tx, ty, tz, r in ((1.6, 14.4, 0.6, 2.9, 13.1, 0.4, 0.62), (1.7, 15.0, -0.5, 3.2, 14.0, -1.4, 0.65),
                                   (1.1, 13.9, 1.0, 1.7, 12.4, 1.5, 0.55), (0.35, 13.7, 1.3, 0.5, 12.1, 2.1, 0.5),
                                   (1.2, 14.4, -1.6, 1.9, 12.9, -2.8, 0.7), (0.4, 15.0, -2.0, 0.6, 13.2, -3.5, 0.7)):
        c.add(limb((x, y, z), (tx, ty, tz), r, 0.12), 0.35, **down)         # the ruff at its throat and nape
    for x, y, z, tx, ty, tz, r in ((0.4, 17.3, -0.4, 0.55, 18.9, -2.4, 0.5), (1.1, 17.0, -0.8, 1.7, 18.1, -3.0, 0.5)):
        c.add(limb((x, y, z), (tx, ty, tz), r, 0.1), 0.35, **down)          # its crest
    c.cut(ball((1.42, 15.75, 2.05), (0.8, 0.66, 0.6)), 0.25, **down)
    c.add(limb((0.35, 16.15, 2.35), (2.45, 17.0, 1.05), 0.46, 0.30), 0.3, **down)       # its brow, drawn down
    c.add(ball((1.3, 15.85, 1.35), (0.82, 0.82, 0.8)), 0.05, name="eye")
    beak = dict(name="beak")
    c.add(chain([(0, 15.55, 1.9), (0, 15.45, 3.2), (0, 15.1, 4.5), (0, 14.35, 5.6)], [0.98, 0.82, 0.55, 0.12]), 0.12,
          **beak)
    c.add(limb((0.55, 15.0, 1.9), (0.0, 14.75, 4.1), 0.45, 0.4), 0.3, **beak)
    c.add(chain([(0, 14.15, 1.8), (0, 13.95, 3.0), (0, 13.75, 4.2)], [0.62, 0.46, 0.12]), 0.12, name="under")
    c.cut(ball((0, 14.42, 3.3), (0.42, 0.20, 1.5), turn(8, 0, 0)), 0.1, name="mouth")
    return c


# piece: (its clay, the box it is in, how fine it is cut, its triangles, how much of the picture it gets)
PIECES = {
    "body": (body, (0.0, 1.6, -2.4), (6.8, 14.4, 2.6), 0.15, 460, 0.9),
    "head": (head, (0.0, 11.6, -4.2), (3.8, 19.4, 6.0), 0.12, 620, 1.7),
    "fist": (fist, (-1.8, -3.2, -2.9), (2.2, 3.2, 1.0), 0.15, 190, 0.75),
}
MIRRORED = ("body", "head")
MARGIN = 0.006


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
        d = {k: clay.far(p, only=(k,)) for k in ("robe", "sleeve", "arm", "pants", "leg", "down")}
        label = np.where(n[:, 2] > -0.05, 0, 1)
        arm = (np.minimum(d["arm"], d["sleeve"]) < np.minimum(d["robe"], d["down"])) & (p[:, 0] > 2.2)
        legs = (np.minimum(d["pants"], d["leg"]) < d["robe"]) & (p[:, 1] < 8.2) & ~arm
        label[arm], label[legs] = 2, 3
        angle = np.where(arm, round_of(SHOULDER, WRIST, np.array([-1.0, -1.0, -0.4])), angle)
        angle = np.where(legs, round_of(HIP, ANKLE, np.array([-1.0, 0.0, -0.4])), angle)
    elif name == "head":
        clay = head()
        d = {k: clay.far(p, only=(k,)) for k in ("down", "eye", "beak", "under")}
        label = np.where(p[:, 2] > -0.3, 0, 1)
        beak = np.minimum(d["beak"], d["under"]) < np.minimum(d["down"], d["eye"])
        label[beak] = np.where(n[beak][:, 1] > -0.2, 2, 3)
    else:
        label = np.where(n[:, 2] + 0.25 * np.clip(-p[:, 2] - 0.7, 0, 2) > 0, 0, 1)
    return label, angle
