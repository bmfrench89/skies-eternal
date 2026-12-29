"""The ghost ship's deckhand in clay: round shoulders and a bent back, a small head that hangs forward with a lumpy
nose and a long lower lip, a knitted cap pulled down over its eyes, and a mitten of a hand.

It faces +z, its left is +x, the ground is y = 0, and it is modelled as large as it is in the battle, about 15 high.
Clay is its body, head, cap and one hand (made about its wrist, fingers down); arms, trousers, fog, mop and bucket are
made in deckhand_body.py.
"""

import numpy as np

from people import unit        # noqa: F401,I001  (it finds the folder of the next)
from sculpt import Clay, ball, block, chain, limb, turn

HEAD = np.array([0.0, 11.7, 1.15])
CAP_EYES = np.array([0.72, 12.25, 2.95])


def body():
    c = Clay(mirrored=True)
    on = dict(name="jersey")
    c.add(ball((0, 6.4, 0.0), (1.55, 1.15, 1.25)), **on)
    c.add(ball((0, 7.7, 0.25), (1.65, 1.55, 1.45)), 0.7, **on)                        # a small pot of a belly
    c.add(ball((0, 9.3, -0.35), (2.05, 1.6, 1.55), turn(14, 0, 0)), 0.8, **on)        # a bent back
    c.add(limb((0.4, 10.1, -0.25), (2.05, 9.75, -0.1), 0.85, 0.65), 0.7, **on)        # round, sloping shoulders
    c.add(limb((0, 10.0, 0.0), (0, 11.0, 0.7), 0.72, 0.68), 0.45, **on)
    return c


def head():
    c = Clay(mirrored=True)
    on = dict(name="skin")
    c.add(ball(HEAD, (1.55, 1.6, 1.55)), **on)
    c.add(ball((0.55, 11.0, 1.7), (0.95, 0.8, 0.95)), 0.5, **on)                      # jowls
    c.add(ball((0, 11.55, 2.85), (0.56, 0.52, 0.55)), 0.22, **on)                     # a lump of a nose
    c.add(limb((0, 10.3, 2.35), (0.55, 10.45, 2.15), 0.36, 0.22), 0.18, **on)         # the long lower lip
    c.add(limb((0, 9.95, 1.3), (0, 10.3, 2.2), 0.55, 0.38), 0.35, **on)
    c.add(ball((1.6, 11.5, 0.85), (0.3, 0.55, 0.42), turn(0, 0, -20)), 0.15, **on)    # ears that stick out
    return c


def cap():
    """Knitted, pulled down to the nose, its crown flopped over behind."""
    c = Clay()
    on = dict(name="wool")
    c.add(ball((0, 12.55, 1.05), (1.76, 1.42, 1.76), turn(-6, 0, 0)), **on)
    c.add(chain([(0, 13.3, 0.6), (-0.25, 14.0, -0.35), (-0.6, 13.75, -1.35)], [1.15, 0.68, 0.26]), 0.6, **on)
    c.cut(block((0, 10.6, 1.0), (2.8, 1.3, 2.8), 0.1, turn(-5, 0, 0)), 0.1, name="rim")
    brim = [(np.sin(a) * 1.68, 12.02 + 0.12 * np.cos(a), 1.08 + np.cos(a) * 1.68) for a in np.linspace(0, 6.2832, 11)]
    c.add(chain(brim, [0.30] * 11), 0.16, **on)
    return c


def hand():
    c = Clay()
    on = dict(name="skin")
    c.add(limb((0, 0.15, 0), (0, -0.6, 0.05), 0.40, 0.55, ((1, 0, 0), 1.25)), **on)
    c.add(ball((0, -0.95, 0.12), (0.5, 0.6, 0.66)), 0.3, **on)
    c.add(limb((0, -0.45, 0.4), (0, -0.95, 0.85), 0.25, 0.2), 0.14, **on)             # its thumb
    return c


# piece: (its clay, the box it is in, how fine it is cut, its triangles, how much of the picture it gets)
PIECES = {
    "body": (body, (0.0, 4.9, -2.4), (3.2, 11.9, 2.3), 0.09, 420, 1.0),
    "head": (head, (0.0, 9.0, -0.8), (2.3, 13.7, 3.8), 0.075, 380, 1.4),
    "cap": (cap, (-2.4, 11.4, -2.0), (2.4, 14.9, 3.4), 0.08, 460, 1.3),
    "hand": (hand, (-0.9, -1.9, -0.9), (0.9, 0.8, 1.3), 0.06, 130, 0.5),
}
MIRRORED = ("body", "head")
MARGIN = 0.008


def seams(name, p, n):
    """For each face, by its middle and its way: which patch it is cut into, and an angle round it that jumps where
    the patch is slit."""
    angle = np.zeros(len(p))
    if name == "body":
        label = np.where(n[:, 2] > -0.05, 0, 1)
    elif name == "head":
        label = np.where((p[:, 2] > HEAD[2] + 0.2) & (n[:, 2] > -0.3), 0, 1)
    elif name == "cap":
        label = np.where(p[:, 2] + 0.6 * n[:, 2] > 1.0, 0, 1)
    else:
        label = np.where(n[:, 0] > 0, 0, 1)
    return label, angle
