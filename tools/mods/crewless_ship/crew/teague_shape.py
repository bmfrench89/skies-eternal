"""Mossy Teague, the ghost ship's cook, in clay: a barrel on two short legs, in clogs, with a beard like wet moss.

He faces +z, his left is +x, the ground is y = 0; people.py makes him SIZE as large. Clay is what is skin or drawn
tight: his bald head, the root of his beard, his hands, his shirt, breeches and clogs. The clumps of his beard, his
pot, apron, belt, lantern and ladle are made in teague_body.py.
"""

import numpy as np

from people import Frame        # noqa: I001  (it finds the folder of the next)
from sculpt import Clay, ball, block, chain, limb, turn

SHOULDER, ELBOW, WRIST = np.array([6.3, 23.8, -0.6]), np.array([10.7, 19.6, -1.0]), np.array([14.0, 15.6, 0.8])
HIP, KNEE, ANKLE = np.array([3.0, 10.8, 0.0]), np.array([3.6, 6.9, 0.5]), np.array([3.9, 2.8, -0.4])
FRAME = Frame(SHOULDER, ELBOW, WRIST, HIP, KNEE, ANKLE, {
    "pelvis": (0.0, 11.6, 0.0), "belly": (0.0, 14.4, -0.4), "waist": (0.0, 17.8, -0.7), "chest": (0.0, 21.6, -0.9),
    "neck": (0.0, 26.4, -0.7), "head": (0.0, 28.4, -0.3)})
EYE = np.array([1.15, 31.55, 2.85])


def body():
    c = Clay(mirrored=True)
    skin, shirt = dict(name="skin"), dict(name="shirt")
    c.add(limb((0, 29.4, -0.3), (0, 26.0, -0.7), 2.0, 2.7), **skin)
    c.add(ball((0, 22.2, -0.8), (6.6, 4.9, 4.7)), 0.8, **shirt)                 # his ribs
    c.add(limb((1.5, 24.8, -1.0), (6.4, 23.9, -0.6), 2.5, 2.6), 1.2, **shirt)    # and wide shoulders
    c.add(ball((0, 16.3, 1.0), (7.4, 6.5, 6.7)), 1.6, **shirt)                  # the belly
    c.add(ball((0, 17.4, -1.2), (6.3, 5.6, 4.6)), 1.5, **shirt)
    way = (ELBOW - SHOULDER) / np.linalg.norm(ELBOW - SHOULDER)
    c.add(limb(SHOULDER, ELBOW - way * 0.9, 2.55, 2.25), 0.8, name="sleeve")
    c.add(limb(ELBOW - way * 1.1, ELBOW + way * 0.1, 2.6, 2.5), 0.15, name="sleeve")     # rolled up over the elbow
    on = (WRIST - ELBOW) / np.linalg.norm(WRIST - ELBOW)
    c.add(limb(ELBOW, WRIST, 1.85, 1.2), 0.3, name="arm")
    c.add(ball(ELBOW + on * 1.7, (1.9, 2.5, 2.1), turn(0, 0, 40)), 0.6, name="arm")
    c.add(limb(ELBOW + on * 4.6, WRIST + on * 0.2, 1.5, 1.45), 0.15, name="band")        # a strap round the wrist
    pants = dict(name="pants")
    c.add(ball((0, 11.6, -0.3), (6.0, 3.3, 4.6)), 0.9, **pants)
    c.add(ball((2.6, 10.8, -1.7), (3.2, 2.9, 3.1)), 1.0, **pants)
    c.add(limb(HIP + (0.4, 0.2, 0.0), KNEE, 3.0, 2.45), 0.8, **pants)
    c.add(limb(KNEE, ANKLE + (0, 2.0, 0.1), 2.4, 2.15), 0.5, **pants)
    c.add(limb(ANKLE + (0, 2.2, 0.1), ANKLE + (0, 1.5, 0.05), 2.45, 2.3), 0.15, **pants)  # turned up at the shin
    c.add(limb(ANKLE + (0, 1.6, 0), ANKLE, 1.35, 1.25), 0.2, name="sock")
    boot = dict(name="boot")
    c.add(ball((3.9, 1.7, -0.9), (1.85, 1.6, 1.9)), 0.35, **boot)
    c.add(limb((3.9, 1.75, -0.5), (4.2, 1.6, 2.2), 1.85, 1.75), 0.5, **boot)
    c.add(limb((4.2, 1.5, 2.3), (4.35, 2.2, 3.7), 1.25, 0.45), 0.6, **boot)     # the toe turns up
    c.add(limb((2.3, 2.6, 0.9), (5.6, 2.6, 0.9), 0.35, 0.35), 0.3, **boot)      # the lip of the wood
    c.cut(block((4.0, -2.0, 0.0), (6.0, 2.0, 9.0), 0.0), 0.1, **boot)
    return c


def head():
    c = Clay(mirrored=True)
    skin = dict(name="skin")
    c.add(ball((0, 31.4, -0.3), (3.15, 3.1, 3.15)), **skin)                     # bald: the pot hides it
    c.add(ball((0, 30.0, 0.6), (3.0, 2.6, 2.55)), 0.9, **skin)
    c.add(ball((1.75, 30.3, 1.75), (1.15, 0.95, 1.0)), 0.6, **skin)             # red cheeks
    c.cut(ball((1.15, 31.55, 3.55), (0.85, 0.55, 0.75)), 0.4, **skin)
    c.add(ball((EYE[0], EYE[1], EYE[2] - 0.2), 0.40), 0.08, name="eye")
    c.add(limb((0.35, 32.0, 3.05), (2.3, 32.75, 2.2), 0.50, 0.36), 0.3, name="brow")    # down to the nose: angry
    c.add(ball((0, 30.65, 3.55), (1.05, 0.95, 1.0)), 0.25, name="nose")
    c.add(ball((0.72, 30.4, 3.3), (0.6, 0.55, 0.6)), 0.2, name="nose")
    c.add(ball((3.1, 30.9, -0.4), (0.6, 1.1, 0.8), turn(0, 20, 0)), 0.2, **skin)        # an ear
    return c


def beard():
    """The root of it: round his jaw, and a moustache that droops. The clumps hang from here (teague_body.py)."""
    c = Clay(mirrored=True)
    moss = dict(name="moss")
    c.add(ball((0, 27.9, 2.0), (2.9, 2.0, 1.9)), **moss)
    c.add(limb((3.0, 30.8, 0.2), (2.4, 28.4, 1.6), 0.65, 1.3), 0.8, **moss)
    c.add(limb((2.4, 28.4, 1.6), (0.8, 27.5, 2.9), 1.3, 1.5), 0.8, **moss)
    c.add(chain([(0.25, 29.95, 3.75), (1.5, 29.7, 3.55), (2.6, 29.0, 2.9), (3.25, 27.9, 2.7)],
                [0.72, 0.82, 0.62, 0.22]), 0.25, **moss)
    for at, r in (((1.0, 27.2, 3.4), 0.9), ((2.4, 27.6, 2.6), 0.85), ((0.0, 26.8, 3.2), 1.0),
                  ((2.9, 29.4, 1.5), 0.7)):
        c.add(ball(at, r), 0.35, **moss)
    c.cut(ball((0, 28.95, 4.0), (1.25, 0.55, 1.0)), 0.15, name="mouth")
    return c


# The hands in a space of their own: +y the way the arm goes, +x the thumb's side, the palm looks to -z.
HANDLE = np.array([0.0, 1.5, -0.9])         # where the middle of what the fist holds goes through, along x


def fist():
    c = Clay()
    c.add(limb((0, -1.8, 0), (0, 0.4, 0), 0.94, 0.92, ((0, 0, 1), 1.12)), name="skin")
    c.add(block((0, 1.15, 0.05), (1.2, 1.0, 0.58), 0.48), 0.4, name="skin")
    for x, r in ((-0.90, 0.45), (-0.30, 0.49), (0.32, 0.50), (0.93, 0.47)):
        c.add(chain([(x, 1.95, 0.12), (x, 2.5, -0.45), (x, 2.45, -1.3), (x, 1.72, -1.8), (x, 1.05, -1.55)],
                    [r, r, r * 0.95, r * 0.88, r * 0.8]), 0.09, name="skin")
    c.add(chain([(1.0, 0.4, -0.2), (1.5, 1.0, -0.95), (1.32, 1.75, -1.75), (0.52, 2.1, -2.1)],
                [0.56, 0.53, 0.46, 0.39]), 0.16, name="skin")
    return c


def hand():
    c = Clay()
    c.add(limb((0, -1.8, 0), (0, 0.4, 0), 0.94, 0.88, ((0, 0, 1), 1.12)), name="skin")
    c.add(block((0, 1.2, 0.0), (1.18, 1.1, 0.52), 0.46), 0.45, name="skin")
    c.add(ball((0.6, 0.8, -0.35), (0.6, 0.9, 0.5)), 0.3, name="skin")
    for x, long, out, bow in ((-0.92, 1.35, -0.34, 0.9), (-0.30, 1.7, -0.14, 0.72), (0.33, 1.8, 0.08, 0.6),
                              (0.93, 1.55, 0.30, 0.5)):
        c.add(chain([(x, 2.0, 0.0), (x + out * 0.4, 2.05 + long * 0.45, 0.06 - bow * 0.15),
                     (x + out * 0.8, 2.05 + long * 0.78, -bow * 0.5), (x + out, 2.05 + long, -bow * 0.95)],
                    [0.47, 0.45, 0.42, 0.34]), 0.1, name="skin")
    c.add(chain([(0.85, 0.45, -0.25), (1.6, 1.15, -0.62), (1.95, 1.9, -0.95), (1.95, 2.4, -1.15)],
                [0.55, 0.5, 0.44, 0.36]), 0.2, name="skin")
    return c


# piece: (its clay, the box it is in, how fine it is cut, its triangles, how much of the picture it gets)
PIECES = {
    "body": (body, (0.0, -0.5, -7.4), (17.0, 32.0, 9.0), 0.25, 2500, 1.0),
    "head": (head, (0.0, 27.2, -4.2), (4.4, 35.2, 5.2), 0.12, 1000, 2.0),
    "beard": (beard, (0.0, 25.4, -0.8), (4.4, 32.0, 5.4), 0.13, 700, 1.0),
    "fist": (fist, (-2.0, -3.0, -3.0), (2.4, 3.4, 1.2), 0.12, 380, 1.0),
    "hand": (hand, (-2.1, -3.0, -2.2), (2.9, 4.8, 1.2), 0.11, 400, 1.0),
}
MIRRORED = ("body", "head", "beard")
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
        d = {k: clay.far(p, only=(k,)) for k in ("shirt", "sleeve", "arm", "band", "pants", "sock", "boot", "skin")}
        label = np.where(n[:, 2] > -0.05, 0, 1)
        limb_of = np.minimum(np.minimum(d["arm"], d["sleeve"]), d["band"])
        arm = (limb_of < np.minimum(d["shirt"], d["skin"])) & (p[:, 0] > 6.4)
        legs = (np.minimum(d["pants"], np.minimum(d["sock"], d["boot"])) < d["shirt"]) & (p[:, 1] < 12.4) & ~arm
        boot = legs & (d["boot"] < np.minimum(d["pants"], d["sock"]))
        fore = arm & (np.minimum(d["arm"], d["band"]) < d["sleeve"])
        label[arm], label[fore], label[legs], label[boot] = 2, 3, 4, 5
        label[(p[:, 1] > 26.6) & (np.hypot(p[:, 0], p[:, 2] + 0.5) < 3.0) & ~arm] = 6
        angle = np.where(arm, round_of(SHOULDER, WRIST, np.array([-1.0, -1.0, -0.4])), angle)
        angle = np.where(legs, round_of(HIP, ANKLE, np.array([-1.0, 0.0, -0.4])), angle)
        label[boot] = np.where(n[boot][:, 1] > 0.45, 5, 7)
        label[(n[:, 1] < -0.8) & (p[:, 1] < 0.4)] = 9
    elif name == "head":
        label = np.where(p[:, 2] + 0.35 * n[:, 2] > 0.1, 0, 1)
    elif name == "beard":
        label = np.where(n[:, 2] > -0.1, 0, 1)
    else:
        label = np.where(n[:, 2] + 0.25 * np.clip(-p[:, 2] - 0.7, 0, 2) > 0, 0, 1)
    return label, angle
