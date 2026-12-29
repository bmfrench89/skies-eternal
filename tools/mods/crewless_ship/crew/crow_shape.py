"""The ship's crow in clay: a stout body, a large head, big eyes and a heavy beak with a chip out of one side.

It faces +z, its left is +x, and the ground is y = 0, where its claws are as it is modelled: its motions lift it into
the air. It is modelled as large as it is in the battle. Clay is its body, its head and the two halves of its beak;
wings, tail, legs, neckerchief and bell are made in crow_body.py.
"""

import numpy as np

from people import unit        # noqa: F401,I001  (it finds the folder of the next)
from sculpt import Clay, ball, block, chain, limb, turn

EYE = np.array([1.34, 7.35, 2.35])


def body():
    c = Clay(mirrored=True)
    down = dict(name="down")
    c.add(ball((0, 3.75, -0.25), (2.15, 2.05, 2.45), turn(-28, 0, 0)), **down)
    c.add(ball((0, 4.25, 0.75), (1.85, 1.85, 1.6)), 0.8, **down)                       # a puffed chest
    c.add(limb((0, 4.9, 0.3), (0, 6.0, 0.8), 1.45, 1.35), 0.6, **down)
    c.add(limb((0, 2.9, -1.6), (0, 2.45, -2.9), 1.15, 0.55, ((0, 1, 0), 1.3)), 0.8, **down)     # the root of its tail
    c.add(ball((0.95, 2.45, -0.1), (0.72, 0.9, 0.85)), 0.5, **down)                    # feathered thighs
    return c


def head():
    c = Clay(mirrored=True)
    down = dict(name="down")
    c.add(ball((0, 7.15, 0.85), (2.1, 1.95, 2.0)), **down)
    c.add(ball((0.75, 6.45, 1.45), (1.25, 1.0, 1.2)), 0.6, **down)                     # fat cheeks
    for a, b, r in (((1.6, 6.2, 0.8), (2.4, 5.6, 0.2), 0.45), ((1.3, 6.6, -0.5), (2.0, 6.1, -1.7), 0.45),
                    ((0.4, 8.3, -0.6), (0.6, 8.3, -1.9), 0.5)):
        c.add(limb(a, b, r, 0.08), 0.3, **down)                                        # scruffy tufts
    c.cut(ball(EYE + (0.0, 0.0, 0.5), (0.82, 0.82, 0.62)), 0.2, **down)
    c.add(ball(EYE, (0.76, 0.76, 0.62)), 0.02, name="eye")
    c.add(limb((0.45, 8.20, 2.55), (2.0, 8.22, 1.65), 0.22, 0.16), 0.22, **down)      # the ridges over its eyes
    return c


def beak():
    """The upper half: deep at the root and hooked at the tip; a piece is broken out of its left edge."""
    c = Clay()
    c.add(chain([(0, 6.75, 2.3), (0, 6.72, 3.8), (0, 6.42, 5.2), (0, 5.88, 6.0)], [0.92, 0.68, 0.38, 0.10]),
          name="horn")
    c.add(limb((-0.5, 6.45, 2.4), (0.0, 6.35, 4.6), 0.45, 0.30), 0.25, name="horn")
    c.add(limb((0.5, 6.45, 2.4), (0.0, 6.35, 4.6), 0.45, 0.30), 0.25, name="horn")
    c.cut(block((0, 5.35, 3.9), (1.6, 0.8, 1.75), 0.1), 0.08, name="edge")             # flat below, where it shuts
    c.cut(block((0.6, 6.08, 4.35), (0.55, 0.5, 0.40), 0.03, turn(42, 0, 24)), 0.02, name="chip")
    return c


def jaw():
    c = Clay()
    c.add(chain([(0, 5.85, 2.15), (0, 5.80, 3.7), (0, 5.9, 5.1)], [0.60, 0.42, 0.12]), name="horn")
    c.cut(block((0, 6.75, 3.9), (1.2, 0.72, 2.2), 0.1), 0.06, name="edge")
    return c


# piece: (its clay, the box it is in, how fine it is cut, its triangles, how much of the picture it gets)
PIECES = {
    "body": (body, (0.0, 0.9, -3.8), (2.8, 7.6, 2.9), 0.11, 270, 1.0),
    "head": (head, (-3.0, 4.8, -2.4), (3.0, 9.6, 3.4), 0.085, 760, 1.9),
    "beak": (beak, (-1.3, 4.9, 1.2), (1.3, 8.0, 6.4), 0.07, 190, 0.9),
    "jaw": (jaw, (-1.0, 5.0, 1.3), (1.0, 6.6, 5.5), 0.07, 70, 0.4),
}
MIRRORED = ("body",)                # not the head: one eye is half shut, one brow is up
MARGIN = 0.008


def seams(name, p, n):
    """For each face, by its middle and its way: which patch it is cut into, and an angle round it that jumps where
    the patch is slit."""
    angle = np.zeros(len(p))
    if name == "body":
        label = np.where(n[:, 2] > -0.1, 0, 1)
    elif name == "head":
        label = np.where(p[:, 2] + 0.5 * n[:, 2] > 0.9, 0, 1)
    elif name == "beak":
        label = np.where(n[:, 1] < -0.6, 2, np.where(p[:, 0] > 0, 0, 1))
    else:
        label = np.where(n[:, 1] > 0.3, 0, 1)
    return label, angle
