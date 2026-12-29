"""High Ansa, the ghost ship's lookout, in clay: tall and thin, a long nose, long legs, soft boots.

She faces +z, her left is +x, the ground is y = 0; people.py makes her SIZE as large. Clay is what is skin or
drawn tight: her head, her cap with its flaps, her hands, the top of her coat, her breeches, stockings and boots.
Her coat's skirts, cuffs, scarf, feather, bell, lantern and spyglass are made in ansa_body.py.
"""

import numpy as np

from people import Frame        # noqa: I001  (it finds the folder of the next)
from sculpt import Clay, ball, block, chain, limb, turn

SHOULDER, ELBOW, WRIST = np.array([3.0, 30.4, -0.7]), np.array([6.3, 25.9, -1.1]), np.array([9.4, 21.5, 0.2])
HIP, KNEE, ANKLE = np.array([1.65, 20.8, 0.0]), np.array([2.15, 12.2, 0.55]), np.array([2.4, 3.3, -0.5])
FRAME = Frame(SHOULDER, ELBOW, WRIST, HIP, KNEE, ANKLE, {
    "pelvis": (0.0, 21.8, 0.0), "belly": (0.0, 23.5, -0.1), "waist": (0.0, 25.3, -0.3), "chest": (0.0, 27.4, -0.5),
    "neck": (0.0, 32.0, -0.8), "head": (0.0, 34.2, -0.3)})
EYE = np.array([0.98, 37.25, 2.45])


def body():
    c = Clay(mirrored=True)
    c.add(limb((0, 35.2, -0.3), (0, 31.4, -0.7), 0.82, 1.05), name="skin")
    coat = dict(name="coat")
    c.add(ball((0, 29.2, -0.6), (2.75, 3.0, 1.95)), 0.5, **coat)
    c.add(limb((0.7, 31.1, -0.8), (2.9, 30.6, -0.7), 1.0, 1.2), 0.9, **coat)            # square bony shoulders
    c.add(limb((0, 27.6, -0.45), (0, 24.2, -0.15), 2.0, 1.9, ((0, 0, 1), 0.85)), 1.1, **coat)
    c.add(limb((0, 24.2, -0.15), (0, 22.6, -0.1), 1.95, 2.25, ((0, 0, 1), 0.85)), 0.7, **coat)
    c.cut(limb((0, 33.6, 1.5), (0, 30.2, 2.4), 1.0, 0.2), 0.3, name="collar")           # open at her throat
    c.add(limb((0, 34.6, -0.3), (0, 30.8, -0.55), 0.8, 1.0), 0.15, name="skin")
    way = (ELBOW - SHOULDER) / np.linalg.norm(ELBOW - SHOULDER)
    c.add(limb(SHOULDER, ELBOW, 1.28, 1.0), 0.6, **coat)
    on = (WRIST - ELBOW) / np.linalg.norm(WRIST - ELBOW)
    c.add(limb(ELBOW - way * 0.2, ELBOW + on * 2.7, 1.02, 0.98), 0.3, **coat)
    c.add(limb(ELBOW + on * 2.0, WRIST, 0.72, 0.55), 0.15, name="arm")
    pants = dict(name="pants")
    c.add(ball((0, 21.6, -0.1), (2.55, 1.75, 2.0)), 0.6, **pants)
    c.add(ball((1.05, 20.9, -0.7), (1.45, 1.6, 1.45)), 0.7, **pants)
    c.add(limb(HIP + (0.15, 0.2, 0.0), (2.0, 16.8, 0.3), 1.45, 1.55), 0.7, **pants)     # short breeches, baggy
    c.add(limb((1.95, 17.0, 0.3), (2.0, 16.3, 0.35), 1.5, 1.22), 0.2, name="band")
    leg = dict(name="stocking")
    c.add(limb((2.0, 16.4, 0.35), KNEE, 0.98, 0.78), 0.15, **leg)
    c.add(ball(KNEE + (0.02, 0.0, 0.08), (0.95, 0.95, 0.95)), 0.6, **leg)
    c.add(limb(KNEE, (2.3, 8.0, 0.0), 0.82, 0.82), 0.4, **leg)
    boot = dict(name="boot")
    c.add(limb((2.3, 10.4, 0.3), (2.35, 9.4, 0.25), 1.52, 1.3), 0.1, **boot)            # the slouched top
    c.add(limb((2.3, 9.5, 0.2), ANKLE + (0, 0.3, 0), 1.12, 0.84), 0.25, **boot)
    for y, r in ((7.9, 1.2), (6.6, 1.1)):                                               # it lies in folds
        c.add(limb((2.34, y, 0.0), (2.36, y - 0.35, -0.05), r, r - 0.1), 0.35, **boot)
    c.add(ball((2.42, 1.75, -0.8), (1.02, 1.5, 1.15)), 0.5, **boot)
    c.add(limb((2.45, 1.6, -0.3), (2.7, 1.0, 2.5), 1.1, 0.95, ((0, 1, 0), 1.1)), 0.5, **boot)
    c.add(limb((2.7, 1.0, 2.4), (2.95, 1.05, 4.0), 0.85, 0.34), 0.5, **boot)            # a long toe
    c.cut(block((2.6, -2.0, 0.5), (4.0, 2.0, 7.0), 0.0), 0.08, **boot)
    c.cut(block((2.5, 0.2, 0.45), (2.0, 0.42, 0.45), 0.1), 0.1, **boot)
    return c


def head():
    """Long and narrow, high cheekbones, a long pointed nose and a sharp chin."""
    c = Clay(mirrored=True)
    skin = dict(name="skin")
    c.add(ball((0, 37.7, -0.35), (2.3, 2.6, 2.55)), **skin)
    c.add(ball((0, 36.5, 0.45), (1.95, 2.45, 2.1)), 0.8, **skin)
    c.add(limb((0.25, 34.55, 1.7), (1.55, 35.6, 0.2), 0.55, 0.75), 0.8, **skin)         # a narrow jaw
    c.add(limb((0, 35.0, 1.75), (0, 34.1, 2.75), 0.8, 0.32), 0.6, **skin)               # a chin that sticks out
    c.add(ball((1.2, 36.45, 1.95), (0.75, 0.62, 0.7)), 0.5, **skin)
    c.cut(ball((1.0, 35.6, 2.9), (0.6, 0.75, 0.6)), 0.6, **skin)                        # hollow cheeks
    c.cut(ball((0.98, 37.25, 3.0), (0.85, 0.62, 0.55)), 0.45, **skin)
    c.add(limb((0.3, 38.05, 2.3), (1.85, 38.05, 1.55), 0.34, 0.24), 0.45, **skin)       # brows
    c.add(chain([(0, 37.5, 2.2), (0, 36.55, 3.45), (0, 35.85, 4.6), (0, 35.55, 4.95)], [0.27, 0.36, 0.25, 0.10]),
          0.3, **skin)
    c.add(ball((0.27, 36.05, 3.35), (0.26, 0.24, 0.3)), 0.22, **skin)
    c.add(limb((0.0, 35.22, 2.62), (0.85, 35.35, 2.2), 0.15, 0.08), 0.2, name="lips")
    c.add(limb((0.0, 34.82, 2.58), (0.7, 35.05, 2.2), 0.16, 0.08), 0.2, name="lips")
    c.cut(limb((0.0, 35.03, 2.85), (1.0, 35.2, 2.35), 0.1, 0.05), 0.06, name="mouth")
    c.add(ball((2.15, 36.6, -0.2), (0.35, 0.75, 0.5), turn(0, 18, 0)), 0.2, **skin)
    return c


def cap():
    """Close to her head, low over the brow, with a flap over each ear."""
    c = Clay(mirrored=True)
    hat = dict(name="hat")
    c.add(ball((0, 38.75, -0.55), (2.62, 2.3, 2.9)), **hat)
    c.add(limb((0, 38.0, -1.6), (0, 36.0, -1.7), 2.3, 1.55, ((0, 0, 1), 1.1)), 0.9, **hat)
    c.cut(chain([(0, 35.0, 3.3), (0, 37.3, 3.9)], [2.7, 2.35]), 0.2, name="face")
    c.cut(block((0, 35.0, 2.2), (3.2, 3.55, 2.6), 0.35), 0.2, name="face")
    c.add(limb((2.35, 38.0, -0.3), (2.3, 36.3, 0.0), 0.72, 0.78, ((1, 0, 0), 1.7)), 0.35, name="flap")
    c.add(limb((2.3, 36.3, 0.0), (2.38, 34.5, 0.3), 0.78, 0.45, ((1, 0, 0), 1.7)), 0.3, name="flap")
    c.add(ball((0, 41.05, -0.7), (0.45, 0.35, 0.45)), 0.2, name="knob")
    return c


# The hands in a space of their own: +y the way the arm goes, +x the thumb's side, the palm looks to -z.
HANDLE = np.array([0.0, 1.5, -0.9])         # where the middle of what the fist holds goes through, along x
FINGERS = ((-0.72, 0.33), (-0.24, 0.36), (0.26, 0.37), (0.76, 0.35))


def palm(c):
    c.add(limb((0, -1.9, 0), (0, 0.4, 0), 0.66, 0.66, ((0, 0, 1), 1.15)), name="glove")
    c.add(block((0, 1.15, 0.03), (0.92, 0.95, 0.42), 0.36), 0.4, name="glove")


def curled(c, x, r):
    c.add(chain([(x, 1.9, 0.1), (x, 2.45, -0.42), (x, 2.42, -1.28), (x, 1.7, -1.75), (x, 1.05, -1.5)],
                [r, r, r * 0.95, r * 0.88, r * 0.78]), 0.08, name="finger")


def fist():
    c = Clay()
    palm(c)
    for x, r in FINGERS:
        curled(c, x, r)
    c.add(chain([(0.82, 0.4, -0.2), (1.22, 1.0, -0.9), (1.1, 1.72, -1.68), (0.45, 2.05, -2.0)],
                [0.42, 0.40, 0.34, 0.29]), 0.16, name="finger")
    return c


def hand():
    c = Clay()
    palm(c)
    c.add(ball((0.5, 0.8, -0.3), (0.46, 0.8, 0.4)), 0.3, name="glove")
    for x, long, out, bow in ((-0.72, 1.7, -0.34, 0.95), (-0.24, 2.2, -0.14, 0.7), (0.26, 2.3, 0.06, 0.55),
                              (0.76, 2.05, 0.28, 0.45)):
        c.add(chain([(x, 1.9, 0.0), (x + out * 0.4, 1.95 + long * 0.45, 0.05 - bow * 0.15),
                     (x + out * 0.8, 1.95 + long * 0.78, -bow * 0.5), (x + out, 1.95 + long, -bow * 0.95)],
                    [0.34, 0.32, 0.29, 0.22]), 0.08, name="finger")
    c.add(chain([(0.7, 0.45, -0.2), (1.35, 1.15, -0.55), (1.72, 1.95, -0.85), (1.75, 2.6, -1.05)],
                [0.40, 0.36, 0.32, 0.23]), 0.18, name="finger")
    return c


def whistle():
    """The first two fingers out, held together; the others curled under the thumb."""
    c = Clay()
    palm(c)
    for x, r in FINGERS[:2]:
        curled(c, x, r)
    for x in (0.28, 0.74):
        c.add(chain([(x, 1.9, 0.0), (x - 0.02, 3.0, -0.08), (x - 0.06, 4.0, -0.3)], [0.33, 0.31, 0.24]), 0.06,
              name="finger")
    c.add(chain([(0.82, 0.4, -0.2), (1.0, 1.1, -1.0), (0.35, 1.7, -1.85), (-0.35, 1.9, -1.95)],
                [0.42, 0.38, 0.32, 0.26]), 0.16, name="finger")
    return c


# piece: (its clay, the box it is in, how fine it is cut, its triangles, how much of the picture it gets)
PIECES = {
    "body": (body, (0.0, -0.5, -3.6), (10.6, 35.4, 5.2), 0.19, 2100, 1.0),
    "head": (head, (-3.0, 33.0, -3.4), (3.0, 40.8, 5.4), 0.10, 1400, 2.4),
    "cap": (cap, (0.0, 33.6, -4.2), (3.6, 41.8, 3.0), 0.13, 500, 0.9),
    "fist": (fist, (-1.6, -2.8, -2.7), (1.9, 3.1, 0.9), 0.11, 340, 1.0),
    "lfist": (fist, (-1.6, -2.8, -2.7), (1.9, 3.1, 0.9), 0.11, 300, 0.6),
    "hand": (hand, (-1.7, -2.8, -1.8), (2.4, 4.8, 0.9), 0.10, 380, 1.0),
    "whistle": (whistle, (-1.6, -2.8, -2.7), (1.9, 4.6, 0.9), 0.11, 300, 0.6),
}
MIRRORED = ("body", "cap")      # her head is not: one eye is squeezed shut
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
        d = {k: clay.far(p, only=(k,)) for k in ("coat", "arm", "pants", "band", "stocking", "boot", "skin")}
        label = np.where(n[:, 2] > -0.05, 0, 1)
        arm_line = np.array([np.linalg.norm(q - (SHOULDER + np.clip((q - SHOULDER) @ (WRIST - SHOULDER) / (
            (WRIST - SHOULDER) @ (WRIST - SHOULDER)), 0, 1) * (WRIST - SHOULDER))) for q in p])
        arm = (arm_line < 2.0) & (p[:, 0] > 3.6)
        legs = (p[:, 1] < 20.6) & ~arm
        low = legs & (p[:, 1] < 16.4)
        boot = legs & (d["boot"] < d["stocking"]) & (p[:, 1] < 11.5)
        label[arm], label[legs], label[low], label[boot] = 2, 4, 3, 5
        label[(p[:, 1] > 32.6) & ~arm] = 6
        angle = np.where(arm, round_of(SHOULDER, WRIST, np.array([-1.0, -1.0, -0.4])), angle)
        angle = np.where(legs, round_of(HIP, KNEE, np.array([-1.0, 0.0, -0.4])), angle)
        shaft = boot & (p[:, 1] > 2.9)
        angle = np.where(shaft, round_of(KNEE, ANKLE, np.array([0.0, 0.0, -1.0])), angle)
        label[boot & ~shaft] = np.where(p[boot & ~shaft][:, 0] > 2.55, 7, 8)
        label[(n[:, 1] < -0.8) & (p[:, 1] < 0.35)] = 9
    elif name == "head":
        label = np.where(p[:, 2] + 0.35 * n[:, 2] > 0.2, 0, 1)
        label[(label == 1) & (p[:, 0] < 0)] = 2
        nose = (np.abs(p[:, 0]) < 0.75) & (p[:, 2] > 3.0) & (p[:, 1] > 35.2) & (p[:, 1] < 37.6)
        label[nose] = np.where(n[nose, 1] > -0.25, 3, 4)        # it would lie over her mouth in the picture
    elif name == "cap":
        label = np.where(p[:, 2] + 0.4 * n[:, 2] > -0.7, 0, 1)
        label[(p[:, 1] < 37.6) & (p[:, 0] > 1.6) & (p[:, 2] > -1.4)] = 2
    else:
        label = np.where(n[:, 2] + 0.25 * np.clip(-p[:, 2] - 0.7, 0, 2) > 0, 0, 1)
    return label, angle
