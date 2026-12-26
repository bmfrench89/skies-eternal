"""Utsusemi, the Mirror Maiden, in clay: a court lady out of an old tale, twice a person's height, who floats.

She faces +z, her left is +x, the ground is y = 0 and the hem of her robe hangs a little over it. Only what is skin,
hair or drawn tight is clay: her head, the cap of her hair, her hands, her body down to the hips. The robe with its
sleeves and train, the long hair and the mirror are cloth and metal, made in utsusemi_body.py. JOINTS are the points
her bones turn about.
"""

import numpy as np

from sculpt import Clay, ball, block, chain, limb, turn

SHOULDER, ELBOW, WRIST = np.array([3.7, 25.9, -0.5]), np.array([8.6, 23.8, -0.9]), np.array([13.2, 22.4, -0.1])
JOINTS = {
    "pelvis": (0.0, 17.6, -0.2), "waist": (0.0, 20.2, -0.2), "chest": (0.0, 22.8, -0.3), "neck": (0.0, 27.2, -0.7),
    "head": (0.0, 29.7, -0.2), "arm": tuple(SHOULDER), "fore": tuple(ELBOW), "hand": tuple(WRIST),
}
EYE = np.array([1.13, 31.72, 2.75])


def body():
    c = Clay(mirrored=True)
    c.add(limb((0, 30.4, -0.3), (0, 26.4, -0.6), 1.12, 1.35), name="skin")
    robe = dict(name="robe")
    c.add(limb((0.6, 26.3, -0.6), (3.7, 25.7, -0.5), 1.5, 1.45), 0.5, **robe)
    c.add(ball((0, 24.2, -0.3), (3.3, 3.3, 2.35)), 0.9, **robe)
    c.add(ball((0, 23.6, 0.75), (2.5, 2.4, 1.75)), 1.0, **robe)            # bound flat, as a robe is worn
    c.add(ball((0, 20.4, -0.2), (2.65, 2.8, 2.1)), 1.0, **robe)
    c.add(ball((0, 17.8, -0.2), (3.3, 2.4, 2.7)), 1.0, **robe)
    c.cut(ball((0, 28.4, -0.3), (1.75, 2.2, 2.2)), 0.2, name="collar")      # the collar stands off her neck
    c.add(limb((0, 30.4, -0.3), (0, 26.0, -0.6), 1.12, 1.3), 0.15, name="skin")
    return c


def head():
    c = Clay(mirrored=True)
    c.add(ball((0, 32.7, -0.2), (2.7, 2.9, 2.9)), name="skin")
    c.add(ball((0, 31.6, 0.7), (2.35, 2.6, 2.3)), 0.8, name="skin")
    c.add(limb((0.2, 29.75, 1.75), (1.95, 31.0, 0.2), 0.62, 0.8), 0.9, name="skin")     # the jaw
    c.add(ball((0, 29.7, 1.95), (0.62, 0.55, 0.6)), 0.7, name="skin")
    c.add(ball((1.2, 30.95, 1.95), (0.95, 0.85, 0.85)), 0.7, name="skin")   # the cheek
    c.cut(ball((1.15, 31.95, 3.42), (0.95, 0.5, 0.7), turn(0, 14, 0)), 0.6, name="skin")
    c.add(ball((1.1, 31.72, 2.02), (0.95, 0.8, 0.82)), 0.2, name="lid")
    c.add(limb((0, 32.0, 2.85), (0, 31.15, 3.28), 0.2, 0.27), 0.35, name="skin")        # the nose
    c.add(ball((0.18, 31.05, 3.12), (0.22, 0.16, 0.2)), 0.2, name="skin")
    c.add(ball((0.17, 30.5, 2.7), (0.36, 0.13, 0.26), turn(0, 0, -10)), 0.25, name="lips")
    c.add(ball((0, 30.27, 2.68), (0.36, 0.15, 0.26)), 0.22, name="lips")
    return c


def cap():
    """Her hair as far as it lies on her head: a blunt fringe, locks to the jaw, and the rest drawn back."""
    c = Clay(mirrored=True)
    c.add(ball((0, 33.1, -0.4), (3.3, 3.15, 3.7)), name="hair")
    c.add(limb((0, 31.6, -1.6), (0, 28.8, -2.3), 2.7, 1.9, ((0, 0, 1), 1.25)), 0.9, name="hair")
    c.add(limb((2.35, 32.6, -0.7), (2.0, 29.6, -1.7), 1.05, 1.1), 0.7, name="hair")        # over her ear
    c.cut(block((0, 29.6, 3.6), (2.42, 3.05, 3.0), 0.5), 0.12, name="face")
    c.add(limb((2.72, 32.6, 1.25), (2.62, 29.3, 1.45), 0.62, 0.42, ((0, 0, 1), 0.62)), 0.3, name="lock")
    c.cut(block((0, 27.6, 1.6), (6.0, 1.75, 1.6), 0.05), 0.05, name="cut")  # the locks are cut straight
    c.cut(limb((0, 36.6, -1.5), (0, 35.0, 2.9), 0.16, 0.08), 0.5, name="part")
    return c


# A hand in a space of its own: +y the way the arm goes, +x the thumb's side, the palm looks to -z.
def hand():
    c = Clay()
    c.add(limb((0, -3.0, 0), (0, 0.2, 0), 0.72, 0.6, ((0, 0, 1), 1.2)), name="skin")
    c.add(block((0, 1.15, 0.0), (0.88, 1.0, 0.36), 0.33), 0.5, name="skin")
    c.add(ball((0.45, 0.75, -0.25), (0.42, 0.75, 0.32)), 0.3, name="skin")
    for x, long, out, bow in ((-0.68, 1.55, -0.32, 0.75), (-0.24, 2.05, -0.12, 0.55), (0.22, 2.2, 0.04, 0.35),
                              (0.66, 1.9, 0.26, 0.15)):
        c.add(chain([(x, 1.9, 0.0), (x + out * 0.4, 1.95 + long * 0.45, 0.06 - bow * 0.15),
                     (x + out * 0.8, 1.95 + long * 0.78, -bow * 0.5), (x + out, 1.95 + long, -bow)],
                    [0.27, 0.25, 0.21, 0.13]), 0.08, name="skin")
    c.add(chain([(0.62, 0.5, -0.2), (1.2, 1.2, -0.5), (1.45, 1.9, -0.72), (1.42, 2.45, -0.85)],
                [0.33, 0.28, 0.23, 0.14]), 0.2, name="skin")
    return c


# piece: (its clay, the box it is in, how fine it is cut, its triangles, how much of the picture it gets)
PIECES = {
    "body": (body, (0.0, 15.0, -4.0), (5.8, 31.2, 4.0), 0.2, 700, 0.9),
    "head": (head, (0.0, 28.4, -3.6), (3.4, 36.0, 4.0), 0.11, 1000, 2.3),
    "cap": (cap, (0.0, 26.4, -5.2), (4.2, 36.8, 4.4), 0.13, 900, 1.15),
    "hand": (hand, (-1.7, -3.4, -1.6), (2.1, 4.6, 0.9), 0.075, 520, 1.3),
}
MIRRORED = ("body", "head", "cap")
MARGIN = 0.004


def seams(name, p, n):
    """For each face, by its middle and its way: which patch it is cut into, and an angle round it that jumps where
    the patch is slit."""
    label, angle = np.zeros(len(p), int), np.zeros(len(p))
    if name == "body":
        label = np.where(n[:, 2] > -0.1, 0, 1)
        label[(p[:, 1] > 26.2) & (np.hypot(p[:, 0], p[:, 2] + 0.45) < 1.6)] = 2
        label[p[:, 1] < 15.9] = 3
    elif name == "head":
        label = np.where(p[:, 2] + 0.35 * n[:, 2] > 0.2, 0, 1)
    elif name == "cap":
        inside = (p[:, 1] < 33.0) & (n[:, 2] * 0.6 - n[:, 1] * 0.8 > 0.5) & (p[:, 2] > 0.4) & (p[:, 0] < 2.6)
        label = np.where(p[:, 2] + 0.4 * n[:, 2] > -0.6, 0, 1)
        label[inside] = 2
    elif name == "hand":
        label = np.where(n[:, 2] > 0, 0, 1)
    return label, angle
