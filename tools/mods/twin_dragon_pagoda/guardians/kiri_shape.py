"""Kiri-orochi, Herald of Ginryu, in clay: the head and the jaw of a great white serpent.

His body is a pipe that is longer than the board is wide, and no clay: kiri_body.py lays rings along it. At rest he
lies straight out behind his head, which looks along +z, the axis of him ROOT high; his left is +x. Horns, fins,
fangs and tongue are made in kiri_body.py too. His head is broad behind, where a viper keeps its venom, and its
numbers are K times larger in the game.
"""

import numpy as np

from sculpt import Clay, ball, chain, limb, turn

ROOT = 20.0
HEAD, K = np.array([0.0, ROOT, 0.0]), 1.42
JAW = HEAD + K * np.array((0.0, -0.55, 1.1))
EYE = HEAD + K * np.array((1.88, 1.06, 4.85))


def head_at(x, y, z):
    return HEAD + K * np.array((x, y, z))


def way(*steps):
    """A row of bars of his head: [(x, y, z, how thick)]."""
    return chain([head_at(*p[:3]) for p in steps], [K * p[3] for p in steps])


def egg(at, radii, turned=None):
    return ball(head_at(*at), K * np.array(radii), turned)


def head():
    """His skull and upper jaw, flat and broad, with brows that overhang his eyes."""
    c = Clay(mirrored=True)
    s = dict(name="skin")
    c.add(egg((0, 0.75, 1.5), (2.5, 1.75, 3.1)), **s)
    c.add(way((0, 0.05, -1.7, 2.0), (0, 0.35, 1.0, 2.0)), 1.0, **s)
    c.add(egg((2.05, -0.05, 1.3), (1.75, 1.35, 2.7), turn(0, 10, 0)), 0.9, **s)          # where his venom is
    c.add(limb(head_at(0, 0.62, 3.2), head_at(0, 0.10, 8.9), 2.05 * K, 1.30 * K, ((0, 1, 0), 1.30)), 0.9, **s)
    c.add(egg((0, 0.10, 9.3), (1.45, 0.95, 1.05)), 0.6, **s)                            # his blunt nose
    c.add(way((0.0, 1.95, 2.4, 0.55), (0.0, 1.55, 5.4, 0.50), (0.0, 1.0, 8.6, 0.42)), 0.7, **s)     # its ridge
    c.add(egg((0.86, 0.72, 9.15), (0.50, 0.46, 0.75), turn(0, 24, 0)), 0.35, **s)       # a nostril
    c.cut(egg((1.10, 0.72, 9.75), (0.28, 0.30, 0.45), turn(0, 30, 0)), 0.2, **s)
    c.add(way((1.10, -0.15, 8.0, 0.80), (1.75, -0.10, 5.2, 0.85), (2.20, 0.0, 3.0, 0.95)), 0.8, **s)    # his cheek
    c.cut(egg((2.45, 1.18, 4.9), (0.72, 0.60, 1.15), turn(0, 14, 0)), 0.45, **s)        # the hollow of his eye
    c.add(way((1.45, 0.62, 6.3, 0.26), (2.06, 0.42, 5.2, 0.32), (2.46, 0.52, 3.7, 0.36)), 0.45, **s)    # a lower lid
    c.add(ball(EYE, 0.86 * K), 0.0, name="eye")
    c.add(way((0.62, 1.42, 7.4, 0.36), (1.48, 1.92, 5.9, 0.52), (2.26, 2.20, 4.2, 0.60), (2.62, 2.20, 2.0, 0.58),
              (2.85, 2.30, 0.2, 0.40), (3.10, 2.70, -1.5, 0.14)), 0.60, **s)            # his brow, drawn out behind
    c.add(way((0.0, -0.55, 9.9, 0.44), (1.05, -0.62, 9.35, 0.46), (1.72, -0.82, 7.0, 0.46), (2.45, -0.80, 4.0, 0.44),
              (3.05, -0.45, 1.6, 0.34)), 0.40, **s)                                     # his upper lip
    c.cut(way((0, -1.35, 2.2, 1.25), (0, -1.05, 5.5, 1.15), (0, -0.95, 8.8, 0.74)), 0.25, name="mouth")
    return c


def jaw():
    c = Clay(mirrored=True)
    s = dict(name="skin")
    c.add(limb(head_at(0, -1.65, 2.2), head_at(0, -1.45, 8.5), 1.75 * K, 1.02 * K, ((0, 1, 0), 1.60)), **s)
    c.add(way((2.45, -0.75, 0.9, 0.85), (1.95, -1.35, 3.6, 0.85)), 0.8, **s)
    c.add(egg((0, -1.55, 8.9), (1.05, 0.62, 0.85)), 0.5, **s)
    c.add(way((0.0, -1.10, 9.55, 0.30), (0.92, -1.10, 9.0, 0.34), (1.55, -1.12, 6.4, 0.36), (2.15, -1.0, 3.4, 0.36)),
          0.35, **s)                                                                    # his lower lip
    c.cut(way((0, -0.75, 2.4, 1.25), (0, -0.80, 5.5, 1.00), (0, -0.85, 8.4, 0.62)), 0.22, name="mouth")
    return c


# piece: (its clay, the box it is in, how fine it is cut, its triangles, how much of the picture it gets)
PIECES = {
    "head": (head, (0.0, 17.2, -5.8), (5.6, 25.4, 15.2), 0.20, 1000, 1.0),
    "jaw": (jaw, (0.0, 15.2, -0.6), (5.0, 20.2, 14.6), 0.19, 300, 0.85),
}
MIRRORED = ("head", "jaw")
MARGIN = 0.006


def seams(name, p, n):
    """For each face, by its middle and its way: which patch it is cut into, and an angle round it that jumps where
    the patch is slit (nowhere here)."""
    q = (p - HEAD) / K
    if name == "head":
        label = np.where((n[:, 1] < -0.25) & (q[:, 1] < -0.15), 1, 0)       # the roof of his mouth
    else:
        label = np.where((n[:, 1] > 0.30) & (q[:, 0] < 1.9), 1, 0)
    return label, np.zeros(len(p))
