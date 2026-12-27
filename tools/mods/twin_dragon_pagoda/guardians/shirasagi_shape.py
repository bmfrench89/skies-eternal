"""Shirasagi, the Snow Heron, in clay: a great white heron, two and a half times as high as a person.

She faces +z, her left is +x, and the ground is y = 0. Clay is what is down and flesh: her trunk with the thighs, her
head, and the lower half of her beak, which opens when she sings. Her neck, wings, shanks and plumes are made in
shirasagi_body.py. JOINTS are the points her bones turn about; at rest her neck stands straight, for a corner of the
skin lies where the clay is, and it is her poses that bend it (shirasagi_moves.py).
"""

import numpy as np

from sculpt import Clay, ball, chain, limb, turn

HIP, KNEE, ANKLE = np.array([2.7, 20.5, -0.2]), np.array([2.75, 11.4, -2.5]), np.array([2.8, 1.1, 0.4])
LINKS, NECK_LONG = 8, 18.4                              # her neck: how many bones, and how long it is
NECK, NECK_WAY = np.array([0.0, 30.4, 6.7]), np.array([0.0, 0.995, 0.0998])
HEAD = NECK + NECK_WAY * NECK_LONG
JAW = HEAD + (0.0, 0.1, 2.6)
JOINTS = {
    "pelvis": (0.0, 22.6, -1.5), "chest": (0.0, 25.4, 2.6), "head": tuple(HEAD), "jaw": tuple(JAW),
    "thigh": tuple(HIP), "shin": tuple(KNEE), "foot": tuple(ANKLE),
}
EYE = HEAD + (1.42, 1.22, 3.05)


def body():
    c = Clay(mirrored=True)
    down = dict(name="down")
    c.add(ball((0, 24.0, -0.8), (4.6, 4.9, 8.6), turn(-30, 0, 0)), **down)
    c.add(ball((0, 26.0, 4.4), (4.2, 4.9, 4.2)), 1.8, **down)               # her breast
    c.add(limb((0, 27.0, 5.0), (0, 29.4, 6.2), 3.4, 2.05), 2.2, **down)     # where her neck begins
    c.add(limb((0, 22.4, -5.5), (0, 20.4, -10.8), 3.0, 1.1), 1.6, **down)   # and her tail
    c.add(ball((3.5, 27.2, 1.4), (1.5, 2.0, 2.8), turn(-20, 0, 0)), 1.0, **down)        # the shoulder of a wing
    thigh = dict(name="thigh")
    c.add(ball((2.6, 20.9, -0.1), (2.3, 3.5, 3.3)), 1.0, **thigh)
    c.add(limb((2.7, 20.0, -0.3), KNEE + (0, 2.6, 0.6), 2.1, 0.78), 0.8, **thigh)
    for x, z, r in ((0.5, 0.9, 0.5), (-0.5, 0.7, 0.45), (0.1, -0.9, 0.5)):              # its down ends in tufts
        at = KNEE + (x, 4.4, z + 1.1)
        c.add(limb(at, at + (x * 0.3, -2.6, -0.5 + z * 0.2), r, 0.08), 0.4, **thigh)
    return c


def head():
    c = Clay(mirrored=True)
    down = dict(name="down")
    x, y, z = HEAD
    c.add(ball((x, y + 0.85, z + 1.5), (1.72, 1.72, 3.3), turn(10, 0, 0)), **down)
    c.add(limb((x, y + 0.5, z + 0.1), (x, y - 0.3, z + 0.1), 1.55, 1.45), 1.0, **down)
    c.add(ball((0.62, y + 0.2, z + 2.6), (1.15, 1.0, 1.9)), 0.8, **down)                # her cheek
    c.add(limb((0.0, y + 1.3, z + 3.6), (0.0, y + 1.0, z + 5.0), 1.15, 0.9), 0.9, **down)
    c.cut(ball(EYE + (0.42, -0.02, 0.10), (0.55, 0.66, 1.0)), 0.35, **down)
    c.add(limb((0.70, y + 1.86, z + 4.5), (1.36, y + 2.12, z + 2.0), 0.26, 0.30), 0.5, **down)      # her brow
    c.add(ball(EYE + (-0.22, 0.0, 0.0), (0.68, 0.68, 0.68)), 0.04, name="eye")
    c.add(chain([(0, y + 1.0, z + 3.9), (0, y + 0.9, z + 6.2), (0, y + 0.42, z + 9.6), (0, y - 0.05, z + 12.4)],
                [1.12, 0.80, 0.44, 0.05]), 0.25, name="beak")
    return c


def jaw():
    c = Clay(mirrored=True)
    x, y, z = HEAD
    c.add(chain([(0, y + 0.12, z + 2.4), (0, y + 0.12, z + 5.8), (0, y - 0.12, z + 8.8), (0, y - 0.35, z + 11.4)],
                [0.86, 0.56, 0.33, 0.05]), name="beak")
    return c


# piece: (its clay, the box it is in, how fine it is cut, its triangles, how much of the picture it gets)
PIECES = {
    "body": (body, (0.0, 11.6, -13.0), (6.4, 34.4, 10.8), 0.28, 700, 1.0),
    "head": (head, (0.0, 45.0, 6.0), (3.4, 53.0, 21.4), 0.13, 480, 1.9),
    "jaw": (jaw, (0.0, 47.0, 9.8), (1.4, 50.4, 20.6), 0.10, 90, 1.2),
}
MIRRORED = ("body", "head", "jaw")
MARGIN = 0.006


def seams(name, p, n):
    """For each face, by its middle and its way: which patch it is cut into, and an angle round it that jumps where
    the patch is slit."""
    label, angle = np.zeros(len(p), int), np.zeros(len(p))
    if name == "body":
        clay = body()
        d = {k: clay.far(p, only=(k,)) for k in ("down", "thigh")}
        label = np.where(p[:, 2] + 0.55 * (p[:, 1] - 24) > 1.5, 0, 1)       # her breast, and the rest of her
        leg = (d["thigh"] < d["down"]) & (p[:, 1] < 19.5)
        label[leg] = 2
        way = (KNEE - HIP) / np.linalg.norm(KNEE - HIP)
        back = np.array([-1.0, 0.0, -0.3])
        back = back - way * (back @ way)
        side = np.cross(way, back / np.linalg.norm(back))
        q = p - HIP
        angle = np.where(leg, np.arctan2(-(q @ side), -(q @ back) / np.linalg.norm(back)), angle)
    elif name == "head":
        clay = head()
        d = {k: clay.far(p, only=(k,)) for k in ("down", "eye", "beak")}
        label = np.where(p[:, 2] > HEAD[2] + 0.4, 0, 1)
        beak = d["beak"] < np.minimum(d["down"], d["eye"])
        label[beak] = np.where(n[beak][:, 1] > -0.35, 2, 3)
    else:
        label = np.where(n[:, 1] > 0.25, 0, 1)
    return label, angle
