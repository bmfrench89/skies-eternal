"""Tallow, the old lamplighter, in clay: small, thin and bent, with a big round nose and big ears.

He faces +z, his left is +x, the ground is y = 0; people.py makes him SIZE as large. Clay is his head, his coat down
to the waist with its sleeves, his baggy trousers, his boots and his hands. His moustache, brows, spectacles, cap,
scarf, the skirt of his coat, his can and his pole are made in tallow_body.py.
"""

import numpy as np

from people import Frame        # noqa: I001  (it finds the folder of the next)
from sculpt import Clay, ball, block, chain, limb, turn

SHOULDER, ELBOW, WRIST = np.array([3.1, 20.7, -0.7]), np.array([5.5, 17.4, -1.0]), np.array([7.9, 14.2, 0.2])
HIP, KNEE, ANKLE = np.array([1.6, 12.4, -0.2]), np.array([2.0, 7.6, 0.5]), np.array([2.2, 2.7, -0.4])
FRAME = Frame(SHOULDER, ELBOW, WRIST, HIP, KNEE, ANKLE, {
    "pelvis": (0.0, 13.2, -0.4), "belly": (0.0, 14.8, -0.5), "waist": (0.0, 16.4, -0.8), "chest": (0.0, 18.2, -1.0),
    "neck": (0.0, 21.7, -0.5), "head": (0.0, 23.2, 0.4)})
EYE = np.array([1.12, 26.45, 3.3])
NOSE = np.array([0.0, 25.15, 4.05])


def body():
    c = Clay(mirrored=True)
    coat = dict(name="coat")
    c.add(ball((0, 19.1, -0.7), (2.7, 2.9, 2.25)), **coat)                 # his thin chest
    c.add(ball((0, 20.2, -1.7), (2.55, 2.2, 1.75)), 0.9, **coat)           # and the hump of his back
    c.add(limb((0.6, 21.4, -0.9), (3.0, 20.9, -0.8), 1.15, 1.2), 0.8, **coat)
    c.add(limb((0, 18.0, -0.8), (0, 14.4, -0.4), 2.25, 2.35, ((0, 0, 1), 1.1)), 1.0, **coat)
    c.add(limb((0, 21.2, -0.6), (0, 23.6, 0.4), 1.05, 0.95), 0.2, name="skin")
    way = (ELBOW - SHOULDER) / np.linalg.norm(ELBOW - SHOULDER)
    on = (WRIST - ELBOW) / np.linalg.norm(WRIST - ELBOW)
    c.add(limb(SHOULDER, ELBOW, 1.25, 0.98), 0.6, name="sleeve")
    c.add(limb(ELBOW - way * 0.2, WRIST - on * 0.5, 0.98, 1.0), 0.25, name="sleeve")
    c.add(limb(WRIST - on * 1.3, WRIST - on * 0.1, 1.2, 1.3), 0.08, name="cuff")     # a wide turned back cuff
    pants = dict(name="pants")
    c.add(ball((0, 13.0, -0.4), (2.55, 1.7, 2.0)), 0.6, **pants)
    c.add(limb(HIP, KNEE, 1.35, 1.55), 0.6, **pants)
    c.add(ball(KNEE + (0.1, -0.5, 0.0), (1.75, 1.9, 1.75)), 0.7, **pants)   # baggy, and gathered into the boot
    boot = dict(name="boot")
    c.add(limb((2.2, 5.4, 0.1), ANKLE, 1.3, 1.05), 0.12, **boot)
    c.add(limb((2.2, 5.6, 0.1), (2.2, 4.9, 0.1), 1.65, 1.45), 0.1, **boot)          # the slack top
    c.add(ball((2.2, 1.6, -0.7), (1.2, 1.45, 1.35)), 0.5, **boot)
    c.add(limb((2.3, 1.55, -0.1), (2.65, 1.2, 2.3), 1.3, 1.35, ((0, 1, 0), 1.05)), 0.5, **boot)
    c.cut(block((2.4, -2.0, 0.0), (5.0, 2.0, 8.0), 0.0), 0.08, **boot)
    return c


def head():
    c = Clay(mirrored=True)
    skin = dict(name="skin")
    c.add(ball((0, 26.6, 0.7), (2.7, 2.8, 2.7)), **skin)
    c.add(ball((0, 25.0, 1.5), (2.15, 2.1, 2.05)), 0.8, **skin)
    c.add(ball((0, 23.55, 2.6), (0.85, 0.75, 0.8)), 0.8, **skin)            # a small sharp chin
    c.add(ball((1.45, 25.2, 2.65), (0.85, 0.72, 0.75)), 0.5, **skin)        # apple cheeks
    c.cut(ball((1.1, 26.4, 4.0), (0.95, 0.65, 0.65)), 0.4, **skin)
    c.add(limb((0.35, 27.2, 3.2), (2.0, 27.15, 2.5), 0.38, 0.3), 0.45, **skin)
    c.add(limb((0, 26.5, 3.1), NOSE, 0.45, 0.6), 0.3, name="nose")
    c.add(ball(NOSE, (1.05, 1.0, 1.0)), 0.15, name="nose")                   # a great round nose
    c.add(ball((0.72, 24.9, 3.6), (0.55, 0.5, 0.55)), 0.2, name="nose")
    c.add(ball((2.85, 25.7, 0.5), (0.45, 1.15, 0.85), turn(0, 26, -8)), 0.15, **skin)      # ears that stand out
    c.cut(ball((3.3, 25.75, 0.75), (0.25, 0.65, 0.45), turn(0, 26, -8)), 0.15, **skin)
    hair = dict(name="hair")
    c.add(ball((1.9, 25.8, -0.5), (1.15, 1.5, 1.5)), 0.25, **hair)         # white tufts behind his ears
    c.add(limb((0, 25.4, -1.3), (1.8, 24.8, -0.7), 1.15, 0.8), 0.45, **hair)
    c.add(limb((2.35, 25.0, -0.5), (3.0, 23.9, -0.7), 0.6, 0.12), 0.25, **hair)
    c.add(limb((0.9, 24.7, -1.5), (1.3, 23.3, -1.9), 0.65, 0.12), 0.25, **hair)
    return c


# The hands in a space of their own: +y the way the arm goes, +x the thumb's side, the palm looks to -z.
HANDLE = np.array([0.0, 1.35, -0.8])        # where the middle of what the fist holds goes through, along x


def _wrist(c):
    c.add(limb((0, -1.6, 0), (0, 0.4, 0), 0.62, 0.62, ((0, 0, 1), 1.12)), name="skin")
    c.add(block((0, 1.05, 0.05), (0.98, 0.9, 0.46), 0.4), 0.4, name="skin")


def fist():
    c = Clay()
    _wrist(c)
    for x in (-0.66, 0.0, 0.66):
        c.add(chain([(x, 1.75, 0.1), (x, 2.25, -0.45), (x, 2.1, -1.3), (x, 1.15, -1.55)], [0.42, 0.43, 0.4, 0.34]),
              0.1, name="skin")
    c.add(chain([(0.85, 0.4, -0.2), (1.25, 1.05, -1.0), (0.85, 1.7, -1.7)], [0.48, 0.45, 0.36]), 0.18, name="skin")
    return c


def hand():
    c = Clay()
    _wrist(c)
    for x, long, out in ((-0.68, 1.5, -0.28), (0.0, 1.85, 0.0), (0.68, 1.65, 0.24)):
        c.add(chain([(x, 1.8, 0.0), (x + out * 0.5, 1.9 + long * 0.55, -0.1), (x + out, 1.8 + long, -0.55)],
                    [0.42, 0.38, 0.3]), 0.1, name="skin")
    c.add(chain([(0.7, 0.4, -0.2), (1.45, 1.2, -0.55), (1.65, 2.05, -0.85)], [0.46, 0.4, 0.3]), 0.2, name="skin")
    return c


def point():
    c = Clay()
    _wrist(c)
    c.add(chain([(0.55, 1.7, 0.05), (0.6, 3.0, 0.05), (0.62, 4.0, 0.05)], [0.48, 0.4, 0.34]), 0.12, name="skin")
    for x in (-0.66, -0.05):
        c.add(chain([(x, 1.65, 0.05), (x, 2.0, -0.55), (x, 1.5, -1.05)], [0.43, 0.42, 0.36]), 0.1, name="skin")
    c.add(chain([(0.9, 0.5, -0.3), (1.05, 1.35, -0.85), (0.3, 1.9, -1.0)], [0.48, 0.42, 0.34]), 0.14, name="skin")
    return c


# piece: (its clay, the box it is in, how fine it is cut, its triangles, how much of the picture it gets)
PIECES = {
    "body": (body, (0.0, -0.5, -4.2), (9.6, 24.8, 4.6), 0.2, 440, 1.0),
    "head": (head, (0.0, 22.2, -3.0), (4.4, 30.0, 5.8), 0.13, 380, 2.3),
    "fist": (fist, (-1.6, -2.6, -2.5), (2.0, 3.0, 0.9), 0.12, 140, 0.9),
    "hand": (hand, (-1.7, -2.6, -1.6), (2.4, 4.4, 0.9), 0.12, 160, 0.9),
    "point": (point, (-1.6, -2.6, -2.0), (2.0, 4.8, 0.9), 0.12, 150, 0.9),
}
MIRRORED = ("body", "head")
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
        d = {k: clay.far(p, only=(k,)) for k in ("coat", "skin", "sleeve", "cuff", "pants", "boot")}
        label = np.where(n[:, 2] > -0.05, 0, 1)
        arm = (np.minimum(d["sleeve"], d["cuff"]) < np.minimum(d["coat"], d["skin"])) & (p[:, 0] > 3.4)
        legs = (np.minimum(d["pants"], d["boot"]) < d["coat"]) & (p[:, 1] < 14.2) & ~arm
        boot = legs & (d["boot"] < d["pants"])
        label[arm], label[legs], label[boot] = 2, 3, 4
        angle = np.where(arm, round_of(SHOULDER, WRIST, np.array([-1.0, -1.0, -0.4])), angle)
        angle = np.where(legs, round_of(HIP, KNEE, np.array([-1.0, 0.0, -0.4])), angle)
        shaft = boot & (p[:, 1] > 2.6)
        angle = np.where(shaft, round_of(KNEE, ANKLE, np.array([0.0, 0.0, -1.0])), angle)
        label[boot & ~shaft] = np.where(p[boot & ~shaft][:, 0] > 2.4, 5, 6)
        label[(n[:, 1] < -0.8) & (p[:, 1] < 0.35)] = 7
    elif name == "head":
        label = np.where(p[:, 2] + 0.35 * n[:, 2] > 1.0, 0, 1)
    else:
        label = np.where(n[:, 2] + 0.25 * np.clip(-p[:, 2] - 0.7, 0, 2) > 0, 0, 1)
    return label, angle
