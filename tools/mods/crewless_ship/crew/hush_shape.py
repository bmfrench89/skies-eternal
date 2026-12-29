"""Mother Hush, the ghost ship's navigator, in clay: an old, tall, still woman with closed eyes and thin lips.

She faces +z, her left is +x, the ground is y = 0; people.py makes her SIZE as large. She floats, so she has no legs:
clay is her head, neck, hands, bodice and arms. Her long dress, veil, cape, wide sleeves, staff and lantern are
made in hush_body.py.
"""

import numpy as np

from people import Frame        # noqa: I001  (it finds the folder of the next)
from sculpt import Clay, ball, block, chain, limb, turn

SHOULDER, ELBOW, WRIST = np.array([3.0, 30.4, -0.7]), np.array([6.2, 26.0, -1.1]), np.array([9.3, 21.7, 0.2])
HIP, KNEE, ANKLE = np.array([1.65, 20.8, 0.0]), np.array([2.15, 12.2, 0.55]), np.array([2.4, 3.3, -0.5])
FRAME = Frame(SHOULDER, ELBOW, WRIST, HIP, KNEE, ANKLE, {
    "pelvis": (0.0, 21.8, 0.0), "belly": (0.0, 23.5, -0.1), "waist": (0.0, 25.3, -0.3), "chest": (0.0, 27.4, -0.5),
    "neck": (0.0, 32.0, -0.8), "head": (0.0, 34.2, -0.3)})
EYE = np.array([1.0, 37.05, 2.3])
LIPS = np.array([0.0, 35.05, 2.75])


def body():
    """The bodice of her dress, high at the throat, her thin arms in it, and her neck."""
    c = Clay(mirrored=True)
    c.add(limb((0, 35.0, -0.3), (0, 31.4, -0.7), 0.78, 1.0), name="skin")
    dress = dict(name="dress")
    c.add(ball((0, 29.2, -0.6), (2.6, 3.0, 1.85)), 0.5, **dress)
    c.add(limb((0.7, 31.0, -0.8), (2.8, 30.5, -0.7), 0.95, 1.15), 0.9, **dress)
    c.add(limb((0, 27.6, -0.45), (0, 24.4, -0.15), 1.95, 1.75, ((0, 0, 1), 0.85)), 1.1, **dress)
    c.add(limb((0, 24.4, -0.15), (0, 21.6, -0.1), 1.8, 2.3, ((0, 0, 1), 0.85)), 0.7, **dress)
    c.add(limb((0, 33.0, -0.6), (0, 31.3, -0.7), 1.05, 1.35), 0.2, name="collar")      # a high collar
    c.add(limb(SHOULDER, ELBOW, 1.15, 0.92), 0.6, name="sleeve")
    c.add(limb(ELBOW, WRIST, 0.82, 0.5), 0.3, name="sleeve")
    return c


def head():
    """Long and calm: a high forehead, closed lids, a narrow straight nose, thin lips and a pointed chin."""
    c = Clay(mirrored=True)
    skin = dict(name="skin")
    c.add(ball((0, 37.6, -0.35), (2.25, 2.65, 2.5)), **skin)
    c.add(ball((0, 36.4, 0.35), (1.95, 2.4, 2.1)), 0.8, **skin)
    c.add(limb((0.25, 34.45, 1.65), (1.5, 35.6, 0.2), 0.5, 0.75), 0.8, **skin)         # a narrow jaw
    c.add(limb((0, 34.85, 1.8), (0, 34.0, 2.65), 0.75, 0.28), 0.6, **skin)             # a pointed chin
    c.add(ball((1.15, 36.25, 1.95), (0.72, 0.6, 0.68)), 0.5, **skin)                   # cheek bones
    c.cut(ball((1.15, 35.35, 2.95), (0.5, 0.7, 0.55)), 0.6, **skin)                    # hollow under them
    c.cut(ball((1.0, 37.05, 2.95), (0.85, 0.6, 0.55)), 0.45, **skin)                   # deep sockets
    c.add(ball((1.0, 37.0, 2.02), (0.56, 0.4, 0.42)), 0.2, name="lid")                 # the closed eyes
    c.add(limb((0.3, 37.85, 2.25), (1.75, 37.8, 1.6), 0.3, 0.22), 0.45, **skin)        # brows
    c.add(chain([(0, 37.3, 2.25), (0, 36.5, 2.85), (0, 35.95, 3.35)], [0.22, 0.28, 0.26]), 0.3, **skin)
    c.add(ball((0.24, 35.98, 3.0), (0.22, 0.2, 0.26)), 0.2, **skin)
    c.add(limb((0.0, 35.25, 2.65), (0.82, 35.3, 2.25), 0.14, 0.07), 0.2, name="lips")
    c.add(limb((0.0, 34.9, 2.6), (0.68, 35.1, 2.25), 0.15, 0.08), 0.2, name="lips")
    c.cut(limb((0.0, 35.08, 2.85), (0.95, 35.18, 2.4), 0.09, 0.05), 0.05, name="mouth")
    return c


# The hands in a space of their own: +y the way the arm goes, +x the thumb's side, the palm looks to -z.
HANDLE = np.array([0.0, 1.5, -0.85])        # where the middle of what the fist holds goes through, along x
FINGERS = ((-0.66, 0.29), (-0.22, 0.32), (0.24, 0.33), (0.68, 0.31))
TIP = np.array([0.72, 4.35, -0.12])         # the tip of the finger that goes to her lips


def palm(c):
    c.add(limb((0, -2.0, 0), (0, 0.4, 0), 0.52, 0.56, ((0, 0, 1), 1.2)), name="skin")
    c.add(block((0, 1.15, 0.02), (0.84, 0.95, 0.36), 0.32), 0.4, name="skin")


def curled(c, x, r):
    c.add(chain([(x, 1.9, 0.08), (x, 2.45, -0.4), (x, 2.4, -1.2), (x, 1.7, -1.65), (x, 1.1, -1.45)],
                [r, r, r * 0.95, r * 0.88, r * 0.78]), 0.08, name="skin")


def thumb(c, path, radii):
    c.add(chain(path, radii), 0.16, name="skin")


def fist():
    c = Clay()
    palm(c)
    for x, r in FINGERS:
        curled(c, x, r)
    thumb(c, [(0.75, 0.4, -0.2), (1.1, 1.0, -0.85), (1.0, 1.7, -1.6), (0.45, 2.05, -1.9)], [0.37, 0.35, 0.3, 0.25])
    return c


def hush():
    """The first finger straight up, the others folded away under the thumb."""
    c = Clay()
    palm(c)
    for x, r in FINGERS[:3]:
        curled(c, x, r)
    c.add(chain([(0.66, 1.8, 0.02), (0.69, 2.95, -0.02), (0.72, 3.75, -0.06), (0.73, 4.35, -0.14)],
                [0.34, 0.30, 0.28, 0.20]), 0.07, name="skin")
    thumb(c, [(0.75, 0.4, -0.2), (1.0, 1.1, -0.9), (0.45, 1.7, -1.6), (-0.1, 1.9, -1.7)], [0.37, 0.33, 0.29, 0.23])
    return c


def open_hand():
    """Long thin fingers, a little curved."""
    c = Clay()
    palm(c)
    c.add(ball((0.45, 0.8, -0.28), (0.42, 0.75, 0.36)), 0.3, name="skin")
    for x, long, out, bow in ((-0.66, 1.65, -0.3, 0.9), (-0.22, 2.1, -0.12, 0.65), (0.24, 2.2, 0.05, 0.5),
                              (0.68, 2.0, 0.25, 0.4)):
        c.add(chain([(x, 1.9, 0.0), (x + out * 0.4, 1.95 + long * 0.45, 0.04 - bow * 0.15),
                     (x + out * 0.8, 1.95 + long * 0.78, -bow * 0.5), (x + out, 1.95 + long, -bow * 0.95)],
                    [0.29, 0.27, 0.25, 0.19]), 0.08, name="skin")
    thumb(c, [(0.65, 0.45, -0.2), (1.25, 1.15, -0.5), (1.6, 1.9, -0.8), (1.62, 2.55, -1.0)], [0.35, 0.31, 0.27, 0.2])
    return c


# piece: (its clay, the box it is in, how fine it is cut, its triangles, how much of the picture it gets)
PIECES = {
    "body": (body, (0.0, 20.0, -3.6), (10.4, 36.0, 3.0), 0.17, 940, 1.0),
    "head": (head, (-3.0, 33.0, -3.4), (3.0, 40.8, 4.2), 0.10, 1100, 2.6),
    "fist": (fist, (-1.5, -2.8, -2.5), (1.8, 3.1, 0.8), 0.11, 280, 0.8),
    "lfist": (fist, (-1.5, -2.8, -2.5), (1.8, 3.1, 0.8), 0.11, 260, 0.6),
    "hush": (hush, (-1.5, -2.8, -2.5), (1.8, 5.0, 0.8), 0.10, 340, 1.0),
    "open": (open_hand, (-1.6, -2.8, -1.7), (2.2, 4.6, 0.8), 0.10, 300, 0.8),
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
        far = np.array([np.linalg.norm(q - (SHOULDER + np.clip((q - SHOULDER) @ line / (line @ line), 0, 1) * line))
                        for q in p])
        arm = (far < 1.7) & (p[:, 0] > 3.4)
        label[arm] = 2
        label[(p[:, 1] > 32.4) & ~arm] = 3
        angle = np.where(arm, round_of(SHOULDER, WRIST, np.array([-1.0, -1.0, -0.4])), angle)
    elif name == "head":
        label = np.where(p[:, 2] + 0.35 * n[:, 2] > 0.2, 0, 1)
    else:
        label = np.where(n[:, 2] + 0.25 * np.clip(-p[:, 2] - 0.7, 0, 2) > 0, 0, 1)
    return label, angle
