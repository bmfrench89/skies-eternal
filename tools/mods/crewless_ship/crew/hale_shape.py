"""Doc Hale, the ghost ship's surgeon, in clay: tall and thin as a heron, his face a long-beaked mask of leather.

He faces +z, his left is +x, the ground is y = 0; people.py makes him SIZE as large. Clay is what is drawn tight: the
mask with its hood, the top of his coat and waistcoat, his long gloves, narrow trousers and shoes. His hat, the glass
of his eyes, the coat's skirts, cape and collar, the syringe, bag, watch and lantern are made in hale_body.py.
"""

import numpy as np

from people import Frame        # noqa: I001  (it finds the folder of the next)
from sculpt import Clay, ball, block, chain, limb, turn

SHOULDER, ELBOW, WRIST = np.array([3.0, 31.6, -0.7]), np.array([6.5, 26.9, -1.1]), np.array([9.8, 22.4, 0.2])
HIP, KNEE, ANKLE = np.array([1.5, 22.0, 0.0]), np.array([1.9, 12.6, 0.5]), np.array([2.1, 3.0, -0.5])
FRAME = Frame(SHOULDER, ELBOW, WRIST, HIP, KNEE, ANKLE, {
    "pelvis": (0.0, 23.0, 0.0), "belly": (0.0, 24.7, -0.1), "waist": (0.0, 26.5, -0.3), "chest": (0.0, 28.6, -0.6),
    "neck": (0.0, 33.2, -0.8), "head": (0.0, 35.8, -0.4)})
EYE = np.array([1.22, 38.45, 2.02])        # the middle of a glass of his mask, on the side +x
# the beak, from between the eyes to its tip, and how thick it is there
BEAK = [(0, 37.45, 1.6), (0, 37.05, 3.9), (0, 36.1, 6.2), (0, 34.7, 8.0), (0, 33.1, 9.0)]
BEAK_THICK = [1.38, 1.02, 0.70, 0.42, 0.12]


def body():
    c = Clay(mirrored=True)
    c.add(limb((0, 36.0, -0.5), (0, 32.4, -0.7), 0.95, 1.05), name="hood")
    coat = dict(name="coat")
    c.add(ball((0, 30.0, -0.7), (2.55, 3.1, 1.9)), 0.5, **coat)
    c.add(limb((0.6, 32.2, -0.9), (2.8, 31.8, -0.8), 0.95, 1.1), 0.9, **coat)          # narrow sloping shoulders
    c.add(limb((0, 28.6, -0.55), (0, 25.4, -0.15), 1.8, 1.6, ((0, 0, 1), 0.85)), 1.1, **coat)
    c.add(limb((0, 25.4, -0.15), (0, 23.6, -0.1), 1.62, 2.0, ((0, 0, 1), 0.85)), 0.7, **coat)
    way = (ELBOW - SHOULDER) / np.linalg.norm(ELBOW - SHOULDER)
    c.add(limb(SHOULDER, ELBOW, 1.12, 0.82), 0.6, **coat)
    on = (WRIST - ELBOW) / np.linalg.norm(WRIST - ELBOW)
    c.add(limb(ELBOW - way * 0.2, ELBOW + on * 2.2, 0.84, 0.80), 0.3, **coat)
    c.add(limb(ELBOW + on * 1.7, ELBOW + on * 2.3, 1.02, 0.92), 0.1, name="glove")     # the long glove's top
    c.add(limb(ELBOW + on * 2.0, WRIST, 0.80, 0.55), 0.15, name="glove")
    pants = dict(name="pants")
    c.add(ball((0, 22.8, -0.15), (2.2, 1.6, 1.7)), 0.6, **pants)
    c.add(limb(HIP + (0.1, 0.2, 0.0), KNEE, 1.15, 0.78), 0.6, **pants)
    c.add(ball(KNEE + (0.0, 0.0, 0.1), (0.9, 1.0, 0.95)), 0.5, **pants)
    c.add(limb(KNEE, ANKLE + (0, 0.9, 0), 0.82, 0.72), 0.3, **pants)
    c.cut(chain([(2.05, 11.6, 1.6), (2.25, 4.0, 0.55)], [0.10, 0.10]), 0.35, name="crease")
    c.add(limb(ANKLE + (0, 1.2, 0), ANKLE + (0, -0.3, 0), 0.62, 0.66), 0.1, name="sock")
    shoe = dict(name="shoe")
    c.add(ball((2.15, 1.55, -0.7), (0.98, 1.25, 1.1)), 0.3, **shoe)
    c.add(limb((2.2, 1.35, -0.3), (2.5, 0.95, 2.6), 0.98, 0.90, ((0, 1, 0), 1.2)), 0.4, **shoe)
    c.add(limb((2.5, 0.95, 2.5), (2.75, 0.85, 4.0), 0.82, 0.42, ((0, 1, 0), 1.2)), 0.4, **shoe)
    c.cut(block((2.4, -2.0, 0.6), (4.0, 2.0, 7.0), 0.0), 0.08, **shoe)
    c.cut(block((2.3, 0.2, 0.45), (2.0, 0.42, 0.45), 0.1), 0.1, **shoe)
    return c


def head():
    """A doctor's mask of pale leather: a round hood over the skull, heavy brows over the glasses, a long beak."""
    c = Clay(mirrored=True)
    mask = dict(name="mask")
    c.add(ball((0, 38.45, -0.55), (2.35, 2.75, 2.6)), **mask)
    c.add(ball((0, 36.9, 0.35), (1.85, 2.05, 1.9)), 0.8, **mask)
    c.add(limb((0, 36.8, -0.6), (0, 34.6, -0.6), 1.75, 1.25), 0.6, **mask)
    squash = ((1, 0, 0), 1.15)
    for a, b, ra, rb in zip(BEAK, BEAK[1:], BEAK_THICK, BEAK_THICK[1:]):
        c.add(limb(a, b, ra, rb, squash), 0.25, name="beak")
    c.add(limb((0.15, 39.45, 2.0), (1.85, 39.5, 1.05), 0.42, 0.30), 0.45, **mask)     # brows that frown a little
    c.cut(ball(EYE + (0.05, 0.0, 0.55), (0.95, 0.95, 0.65), turn(0, 24, 0)), 0.2, **mask)
    c.add(ball((1.35, 36.6, 1.25), (0.75, 0.65, 0.75)), 0.5, **mask)                  # where the straps draw
    return c


# The hands in a space of their own: +y the way the arm goes, +x the thumb's side, the palm looks to -z.
HANDLE = np.array([0.0, 1.5, -0.9])         # where the middle of what the fist holds goes through, along x
FINGERS = ((-0.70, 0.30), (-0.23, 0.32), (0.25, 0.33), (0.72, 0.31))


def palm(c):
    c.add(limb((0, -1.9, 0), (0, 0.4, 0), 0.62, 0.60, ((0, 0, 1), 1.15)), name="glove")
    c.add(block((0, 1.15, 0.03), (0.86, 0.95, 0.38), 0.33), 0.4, name="glove")


def curled(c, x, r):
    c.add(chain([(x, 1.9, 0.1), (x, 2.45, -0.42), (x, 2.42, -1.28), (x, 1.7, -1.75), (x, 1.05, -1.5)],
                [r, r, r * 0.95, r * 0.88, r * 0.78]), 0.08, name="finger")


def fist():
    c = Clay()
    palm(c)
    for x, r in FINGERS:
        curled(c, x, r)
    c.add(chain([(0.78, 0.4, -0.2), (1.18, 1.0, -0.9), (1.06, 1.72, -1.68), (0.45, 2.05, -1.98)],
                [0.38, 0.36, 0.31, 0.26]), 0.16, name="finger")
    return c


def hand():
    """Open, with long thin fingers."""
    c = Clay()
    palm(c)
    c.add(ball((0.48, 0.8, -0.28), (0.42, 0.75, 0.36)), 0.3, name="glove")
    for x, long, out, bow in ((-0.70, 2.0, -0.34, 0.95), (-0.23, 2.65, -0.14, 0.7), (0.25, 2.75, 0.06, 0.55),
                              (0.72, 2.45, 0.28, 0.45)):
        c.add(chain([(x, 1.9, 0.0), (x + out * 0.4, 1.95 + long * 0.45, 0.05 - bow * 0.15),
                     (x + out * 0.8, 1.95 + long * 0.78, -bow * 0.5), (x + out, 1.95 + long, -bow * 0.95)],
                    [0.30, 0.28, 0.25, 0.19]), 0.07, name="finger")
    c.add(chain([(0.66, 0.45, -0.2), (1.3, 1.15, -0.55), (1.68, 2.05, -0.85), (1.72, 2.85, -1.05)],
                [0.36, 0.32, 0.28, 0.20]), 0.18, name="finger")
    return c


def two():
    """The first two fingers out, held together; the others curled under the thumb."""
    c = Clay()
    palm(c)
    for x, r in FINGERS[:2]:
        curled(c, x, r)
    for x in (0.26, 0.70):
        c.add(chain([(x, 1.9, 0.0), (x - 0.02, 3.3, -0.1), (x - 0.08, 4.6, -0.4)], [0.30, 0.28, 0.20]), 0.05,
              name="finger")
    c.add(chain([(0.78, 0.4, -0.2), (0.96, 1.1, -1.0), (0.35, 1.7, -1.8), (-0.35, 1.9, -1.9)],
                [0.38, 0.34, 0.29, 0.23]), 0.16, name="finger")
    return c


# piece: (its clay, the box it is in, how fine it is cut, its triangles, how much of the picture it gets)
PIECES = {
    "body": (body, (0.0, -0.5, -3.4), (10.8, 36.6, 5.2), 0.18, 2200, 1.0),
    "head": (head, (0.0, 32.4, -3.6), (3.0, 41.6, 9.6), 0.10, 1100, 2.2),
    "fist": (fist, (-1.6, -2.8, -2.6), (1.8, 3.1, 0.9), 0.11, 340, 1.0),
    "lfist": (fist, (-1.6, -2.8, -2.6), (1.8, 3.1, 0.9), 0.11, 300, 0.6),
    "hand": (hand, (-1.6, -2.8, -1.7), (2.3, 5.1, 0.9), 0.10, 420, 1.0),
    "two": (two, (-1.6, -2.8, -2.6), (1.8, 5.1, 0.9), 0.11, 300, 0.6),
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
        label = np.where(n[:, 2] > -0.05, 0, 1)
        line = WRIST - SHOULDER
        t = np.clip((p - SHOULDER) @ line / (line @ line), 0, 1)
        arm = (np.linalg.norm(p - SHOULDER - t[:, None] * line, axis=1) < 1.7) & (p[:, 0] > 3.4)
        legs = (p[:, 1] < 21.8) & ~arm
        shoe = legs & (p[:, 1] < 3.0)
        label[arm], label[legs] = 2, 4
        label[(p[:, 1] > 33.4) & ~arm] = 6
        angle = np.where(arm, round_of(SHOULDER, WRIST, np.array([-1.0, -1.0, -0.4])), angle)
        angle = np.where(legs, round_of(HIP, KNEE, np.array([-1.0, 0.0, -0.4])), angle)
        label[shoe] = np.where(p[shoe][:, 0] > 2.3, 7, 8)
        angle[shoe] = 0
        label[(n[:, 1] < -0.8) & (p[:, 1] < 0.35)] = 9
    elif name == "head":
        beak = (p[:, 2] > 2.6) & (p[:, 1] < 38.4)
        label = np.where(p[:, 2] + 0.35 * n[:, 2] > 0.0, 0, 1)
        label[beak] = np.where(n[beak, 1] > -0.25, 3, 4)
    else:
        label = np.where(n[:, 2] + 0.25 * np.clip(-p[:, 2] - 0.7, 0, 2) > 0, 0, 1)
    return label, angle
