"""Cinder Moll, the ghost ship's gunner, in clay: a sturdy woman in big boots, with a grin.

She faces +z, her left is +x, the ground is y = 0; people.py makes her SIZE as large. Clay is what is skin or
drawn tight: her head, the cap of her hair, her hands, her shirt, her breeches and her boots. The flames of her hair,
her goggles, coat, belts and gun are made in moll_body.py.
"""

import numpy as np

from people import Frame        # noqa: I001  (it finds the folder of the next)
from sculpt import Clay, ball, block, chain, limb, turn

SHOULDER, ELBOW, WRIST = np.array([4.0, 25.7, -0.7]), np.array([7.6, 22.2, -1.1]), np.array([11.0, 18.9, 0.3])
HIP, KNEE, ANKLE = np.array([2.0, 16.4, 0.0]), np.array([2.75, 10.2, 0.6]), np.array([2.9, 3.6, -0.6])
FRAME = Frame(SHOULDER, ELBOW, WRIST, HIP, KNEE, ANKLE, {
    "pelvis": (0.0, 17.2, 0.0), "belly": (0.0, 18.9, -0.1), "waist": (0.0, 20.6, -0.3), "chest": (0.0, 22.6, -0.5),
    "neck": (0.0, 27.0, -0.8), "head": (0.0, 29.0, -0.3)})
EYE = np.array([1.22, 32.05, 2.72])


def body():
    c = Clay(mirrored=True)
    c.add(limb((0, 30.0, -0.3), (0, 26.4, -0.7), 1.2, 1.5), name="skin")
    shirt = dict(name="shirt")
    c.add(ball((0, 24.5, -0.6), (3.6, 3.2, 2.5)), 0.5, **shirt)             # her ribs
    c.add(ball((1.55, 24.4, 1.1), (1.75, 1.6, 1.35), turn(-8, 12, 0)), 0.7, **shirt)
    c.add(limb((0.8, 26.5, -0.8), (3.9, 25.9, -0.7), 1.3, 1.5), 0.8, **shirt)
    c.add(limb((0, 22.6, -0.4), (0, 19.6, -0.1), 2.55, 2.6, ((0, 0, 1), 0.86)), 1.1, **shirt)
    c.cut(limb((0, 28.6, 1.8), (0, 25.6, 2.9), 1.15, 0.3), 0.4, name="collar")          # it is open at her throat
    c.add(limb((0, 30.0, -0.3), (0, 26.0, -0.5), 1.15, 1.55), 0.2, name="skin")
    way = (ELBOW - SHOULDER) / np.linalg.norm(ELBOW - SHOULDER)
    c.add(limb(SHOULDER, ELBOW - way * 0.7, 1.7, 1.85), 0.7, name="sleeve")
    c.add(limb(ELBOW - way * 0.55, ELBOW + way * 0.1, 2.0, 1.9), 0.2, name="sleeve")    # rolled up over the elbow
    on = (WRIST - ELBOW) / np.linalg.norm(WRIST - ELBOW)
    c.add(limb(ELBOW, WRIST, 1.2, 0.85), 0.25, name="arm")
    c.add(ball(ELBOW + on * 1.5, (1.05, 1.7, 1.2), turn(0, 0, 45)), 0.5, name="arm")
    c.add(limb(ELBOW + on * 2.3, WRIST - on * 0.2, 1.62, 1.08), 0.12, name="glove")     # a gunner's cuff
    c.add(limb(ELBOW + on * 2.0, ELBOW + on * 2.4, 1.72, 1.72), 0.1, name="glove")
    pants = dict(name="pants")
    c.add(ball((0, 17.4, -0.1), (3.5, 2.0, 2.75)), 0.8, **pants)
    c.add(ball((1.5, 16.6, -0.9), (1.95, 1.9, 1.9)), 0.8, **pants)
    c.add(limb(HIP + (0.3, 0.2, 0.1), KNEE + (0.2, 1.2, 0.0), 2.35, 2.45), 0.8, **pants)
    c.add(ball(KNEE + (0.2, 0.2, 0.0), (2.5, 1.7, 2.45)), 0.8, **pants)     # they bag over the boot
    for a, deep in ((-50, 0.26), (-5, 0.32), (40, 0.28), (90, 0.28), (140, 0.3), (190, 0.32)):
        b = np.radians(a)
        side = np.array([np.sin(b), 0.0, np.cos(b)])
        c.cut(chain([HIP + (0.4, 0.2, 0.1) + side * 2.6, KNEE + (0.2, 2.2, 0.1) + side * 2.75,
                     KNEE + (0.2, 0.0, 0.0) + side * 2.6], [0.12, deep, 0.16]), 0.45, **pants)
    boot = dict(name="boot")
    c.add(limb((2.85, 9.0, 0.5), ANKLE + (0, 0.4, 0), 1.95, 1.4), 0.2, **boot)
    c.add(limb((2.85, 9.2, 0.45), (2.85, 8.3, 0.4), 2.35, 2.05), 0.12, **boot)           # the turned down top
    c.add(ball((2.9, 6.6, -0.4), (1.7, 1.9, 1.75)), 0.5, **boot)
    c.add(ball((2.9, 1.7, -1.1), (1.35, 1.6, 1.5)), 0.5, **boot)
    c.add(limb((2.95, 1.9, -0.4), (3.25, 1.35, 2.3), 1.5, 1.45, ((0, 1, 0), 1.0)), 0.5, **boot)
    c.add(ball((3.3, 1.35, 2.9), (1.6, 1.35, 1.55)), 0.4, name="toe")       # a cap of brass on the toe
    c.cut(block((3.1, -2.0, 0.0), (5.0, 2.0, 8.0), 0.0), 0.08, **boot)
    c.cut(block((3.0, 0.2, 0.25), (3.0, 0.45, 0.55), 0.1), 0.1, **boot)     # before the heel
    return c


def head():
    c = Clay(mirrored=True)
    skin = dict(name="skin")
    c.add(ball((0, 32.6, -0.2), (2.75, 2.9, 2.95)), **skin)
    c.add(ball((0, 31.2, 0.65), (2.45, 2.55, 2.35)), 0.8, **skin)
    c.add(limb((0.3, 29.05, 1.85), (2.05, 30.6, 0.1), 0.72, 0.9), 0.85, **skin)          # a square jaw
    c.add(ball((0, 28.95, 2.1), (0.8, 0.6, 0.65)), 0.6, **skin)
    c.add(ball((1.45, 30.7, 2.0), (0.98, 0.8, 0.85)), 0.6, **skin)          # cheeks pushed up by the grin
    c.cut(ball((1.2, 32.0, 3.45), (0.95, 0.55, 0.7), turn(0, 12, 0)), 0.5, **skin)
    c.add(limb((0.45, 32.95, 2.75), (2.2, 33.2, 1.85), 0.42, 0.3), 0.5, **skin)
    c.add(limb((0, 32.0, 2.85), (0, 31.05, 3.42), 0.22, 0.42), 0.35, **skin)             # a short round nose
    c.add(ball((0.3, 30.95, 3.15), (0.32, 0.26, 0.3)), 0.2, **skin)
    c.cut(limb((0.95, 30.95, 3.15), (1.75, 29.75, 2.55), 0.10, 0.12), 0.3, **skin)       # the fold beside her mouth
    c.add(limb((0.0, 30.35, 2.86), (1.25, 30.5, 2.32), 0.24, 0.12), 0.25, name="lips")
    c.add(limb((0.0, 29.55, 2.72), (1.05, 29.95, 2.3), 0.27, 0.13), 0.25, name="lips")
    c.cut(limb((0.0, 29.95, 3.05), (1.2, 30.2, 2.6), 0.2, 0.08), 0.08, name="mouth")
    c.add(ball((2.6, 31.3, -0.2), (0.42, 0.9, 0.62), turn(0, 18, 0)), 0.2, **skin)       # an ear
    return c


def cap():
    """Her hair as far as it lies on her head: swept up off her brow and back, in furrows."""
    c = Clay(mirrored=True)
    hair = dict(name="hair")
    c.add(ball((0, 33.5, -0.7), (3.1, 2.75, 3.3)), **hair)
    c.add(limb((0, 32.2, -1.9), (0, 29.4, -2.2), 2.7, 2.0, ((0, 0, 1), 1.15)), 1.0, **hair)
    c.add(limb((2.35, 32.9, -0.9), (2.2, 30.4, -1.6), 0.9, 0.85), 0.6, **hair)
    c.cut(chain([(0, 29.4, 3.6), (0, 33.2, 4.0)], [2.9, 2.3]), 0.25, name="face")
    c.cut(block((0, 28.8, 2.4), (3.5, 4.2, 2.7), 0.4), 0.2, name="face")
    for a in (10, 34, 60):
        b = np.radians(a)
        c.cut(chain([(2.1 * np.sin(b), 35.4 - 0.6 * b, 1.6), (3.2 * np.sin(b), 36.4 - 1.3 * b * b, -0.8),
                     (3.1 * np.sin(b), 34.4 - 1.2 * b * b, -3.6)], [0.12, 0.28, 0.2]), 0.4, **hair)
    return c


# The hands in a space of their own: +y the way the arm goes, +x the thumb's side, the palm looks to -z.
HANDLE = np.array([0.0, 1.5, -0.9])         # where the middle of what the fist holds goes through, along x


def fist():
    c = Clay()
    c.add(limb((0, -2.2, 0), (0, 0.4, 0), 0.86, 0.82, ((0, 0, 1), 1.12)), name="glove")
    c.add(block((0, 1.2, 0.05), (1.1, 0.95, 0.5), 0.42), 0.4, name="glove")
    for x, r in ((-0.84, 0.40), (-0.28, 0.44), (0.3, 0.45), (0.88, 0.43)):
        c.add(chain([(x, 1.95, 0.12), (x, 2.5, -0.45), (x, 2.45, -1.3), (x, 1.72, -1.8), (x, 1.05, -1.55)],
                    [r, r, r * 0.95, r * 0.88, r * 0.78]), 0.09, name="glove")
    c.add(chain([(0.95, 0.4, -0.2), (1.4, 1.0, -0.95), (1.25, 1.75, -1.75), (0.5, 2.1, -2.1)],
                [0.5, 0.48, 0.42, 0.36]), 0.16, name="glove")
    return c


def hand():
    c = Clay()
    c.add(limb((0, -2.2, 0), (0, 0.4, 0), 0.86, 0.78, ((0, 0, 1), 1.12)), name="glove")
    c.add(block((0, 1.2, 0.0), (1.08, 1.05, 0.46), 0.4), 0.45, name="glove")
    c.add(ball((0.55, 0.8, -0.35), (0.55, 0.85, 0.45)), 0.3, name="glove")
    for x, long, out, bow in ((-0.84, 1.45, -0.36, 0.95), (-0.28, 1.85, -0.14, 0.75), (0.30, 1.95, 0.06, 0.6),
                              (0.84, 1.7, 0.30, 0.5)):
        c.add(chain([(x, 2.0, 0.0), (x + out * 0.4, 2.05 + long * 0.45, 0.06 - bow * 0.15),
                     (x + out * 0.8, 2.05 + long * 0.78, -bow * 0.5), (x + out, 2.05 + long, -bow * 0.95)],
                    [0.41, 0.39, 0.36, 0.28]), 0.1, name="glove")
    c.add(chain([(0.8, 0.45, -0.25), (1.5, 1.15, -0.62), (1.85, 1.95, -0.95), (1.85, 2.5, -1.15)],
                [0.48, 0.44, 0.39, 0.3]), 0.2, name="glove")
    return c


# piece: (its clay, the box it is in, how fine it is cut, its triangles, how much of the picture it gets)
PIECES = {
    "body": (body, (0.0, -0.5, -4.6), (12.4, 30.6, 5.2), 0.22, 1750, 1.0),
    "head": (head, (0.0, 27.8, -3.6), (3.6, 36.0, 4.4), 0.115, 850, 2.2),
    "cap": (cap, (0.0, 26.6, -5.6), (4.2, 37.2, 3.4), 0.16, 420, 0.8),
    "fist": (fist, (-1.8, -3.2, -2.9), (2.2, 3.2, 1.0), 0.12, 380, 1.0),
    "hand": (hand, (-1.9, -3.2, -2.0), (2.6, 4.8, 1.0), 0.11, 400, 1.0),
}
MIRRORED = ("body", "head", "cap")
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
        d = {k: clay.far(p, only=(k,)) for k in ("shirt", "sleeve", "arm", "glove", "pants", "boot", "toe", "skin")}
        label = np.where(n[:, 2] > -0.05, 0, 1)
        limb_of = np.minimum(np.minimum(d["arm"], d["sleeve"]), d["glove"])
        arm = (limb_of < np.minimum(d["shirt"], d["skin"])) & (p[:, 0] > 4.4)
        feet = np.minimum(d["boot"], d["toe"])
        legs = (np.minimum(d["pants"], feet) < d["shirt"]) & (p[:, 1] < 18.2) & ~arm
        boot = legs & (feet < d["pants"])
        fore = arm & (np.minimum(d["arm"], d["glove"]) < d["sleeve"])
        label[arm], label[fore], label[legs], label[boot] = 2, 3, 4, 5
        label[(p[:, 1] > 27.2) & (np.hypot(p[:, 0], p[:, 2] + 0.5) < 1.9) & ~arm] = 6
        angle = np.where(arm, round_of(SHOULDER, WRIST, np.array([-1.0, -1.0, -0.4])), angle)
        angle = np.where(legs, round_of(HIP, KNEE, np.array([-1.0, 0.0, -0.4])), angle)
        shaft = boot & (p[:, 1] > 3.2)
        angle = np.where(shaft, round_of(KNEE, ANKLE, np.array([0.0, 0.0, -1.0])), angle)
        label[boot & ~shaft] = np.where(p[boot & ~shaft][:, 0] > 3.05, 7, 8)
        label[(n[:, 1] < -0.8) & (p[:, 1] < 0.35)] = 9
    elif name == "head":
        label = np.where(p[:, 2] + 0.35 * n[:, 2] > 0.1, 0, 1)
    elif name == "cap":
        inside = (p[:, 1] < 33.9) & (n[:, 2] > 0.55) & (p[:, 0] < 2.9)
        label = np.where(p[:, 2] + 0.4 * n[:, 2] > -1.4, 0, 1)
        label[inside] = 2
    else:
        label = np.where(n[:, 2] + 0.25 * np.clip(-p[:, 2] - 0.7, 0, 2) > 0, 0, 1)
    return label, angle
