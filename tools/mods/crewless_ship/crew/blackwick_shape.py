"""Captain Blackwick of the Long Night in clay: a tall ghost, broad in the shoulders and thin below, half a skull.

He faces +z, his left is +x, the ground is y = 0, and he does not touch it; people.py makes him SIZE as large. Clay
is what is bone or drawn tight: his skull, his lower jaw, his beard, his bony hands, the body of his coat with its
sleeves and turned cuffs, his breeches and his high boots. The skirts of the coat, his hat, lantern and sword are
made in blackwick_body.py.
"""

import numpy as np

from people import Frame        # noqa: I001  (it finds the folder of the next)
from sculpt import Clay, ball, block, chain, limb, turn

SHOULDER, ELBOW, WRIST = np.array([6.6, 37.6, -0.9]), np.array([12.4, 31.6, -1.3]), np.array([17.8, 25.6, 0.2])
HIP, KNEE, ANKLE = np.array([2.6, 23.6, 0.0]), np.array([3.2, 14.6, 0.7]), np.array([3.5, 6.0, -0.4])
FRAME = Frame(SHOULDER, ELBOW, WRIST, HIP, KNEE, ANKLE, {
    "pelvis": (0.0, 24.6, 0.0), "belly": (0.0, 27.0, -0.1), "waist": (0.0, 29.6, -0.4), "chest": (0.0, 32.8, -0.7),
    "neck": (0.0, 39.6, -0.9), "head": (0.0, 42.0, -0.4)})
EYE = np.array([1.62, 45.35, 2.55])
JAW = np.array([0.0, 43.2, 0.2])            # where his lower jaw turns


def body():
    c = Clay(mirrored=True)
    c.add(limb((0, 42.6, -0.7), (0, 38.0, -0.9), 1.15, 1.45), name="bone")
    coat = dict(name="coat")
    c.add(ball((0, 35.4, -0.8), (4.9, 3.9, 3.1)), 0.5, **coat)
    c.add(limb((1.0, 37.9, -1.0), (6.7, 37.7, -0.9), 2.35, 2.55), 1.2, **coat)        # the great shoulders
    c.add(limb((0, 33.4, -0.5), (0, 27.0, -0.4), 3.7, 2.9, ((0, 0, 1), 0.9)), 1.4, **coat)
    c.add(ball((0, 26.4, -0.4), (3.2, 2.2, 2.4)), 0.8, **coat)
    c.cut(limb((0, 41.6, 1.4), (0, 36.6, 3.2), 1.7, 0.3), 0.4, name="shirt")            # open at the throat
    c.add(limb((0, 42.0, -0.7), (0, 37.4, -0.7), 1.1, 1.5), 0.2, name="bone")
    way = (ELBOW - SHOULDER) / np.linalg.norm(ELBOW - SHOULDER)
    on = (WRIST - ELBOW) / np.linalg.norm(WRIST - ELBOW)
    c.add(limb(SHOULDER, ELBOW, 2.3, 1.8), 1.0, **coat)
    c.add(limb(ELBOW - way * 0.3, ELBOW + on * 4.6, 1.8, 1.65), 0.5, **coat)
    c.add(limb(ELBOW + on * 3.6, WRIST - on * 1.2, 1.85, 2.5), 0.25, name="cuff")       # a wide cuff, turned back
    c.add(limb(ELBOW + on * 3.4, ELBOW + on * 4.0, 2.25, 2.25), 0.1, name="cuff")
    c.cut(ball(WRIST - on * 0.35, (1.75, 1.75, 1.75)), 0.15,
          name="cuff")               # it stands open round the wrist
    c.add(limb(WRIST - on * 2.2, WRIST + on * 0.2, 0.82, 0.74), 0.1, name="bone")
    pants = dict(name="pants")
    c.add(ball((0, 23.8, -0.3), (2.9, 2.2, 2.2)), 0.6, **pants)
    c.add(limb(HIP + (-0.1, 0.2, 0.0), KNEE, 1.6, 1.2), 0.6, **pants)
    boot = dict(name="boot")
    c.add(limb((3.15, 15.4, 0.7), ANKLE, 1.65, 1.15), 0.15, **boot)
    c.add(limb((3.1, 17.2, 0.6), (3.18, 15.3, 0.7), 1.95, 1.7), 0.1, name="top")       # turned down above the knee
    c.add(ball((3.2, 10.8, 0.0), (1.55, 2.6, 1.6)), 0.6, **boot)
    c.add(limb((3.5, 6.0, -0.5), (3.75, 3.2, 1.9), 1.3, 0.85), 0.5, **boot)             # the foot hangs, toe down
    c.add(limb((3.5, 6.0, -0.4), (3.45, 2.6, -0.5), 1.15, 0.35), 0.6, **boot)           # and the heel goes to a wisp
    return c


def head():
    c = Clay(mirrored=True)
    bone = dict(name="bone")
    c.add(ball((0, 47.0, -0.6), (3.75, 3.75, 3.7)), **bone)
    c.add(ball((0, 44.9, 0.5), (3.3, 3.5, 3.1)), 0.9, **bone)
    c.add(limb((0.0, 43.4, 1.4), (0.0, 41.9, 1.5), 2.75, 2.1), 0.8, **bone)                # the long face
    c.add(limb((1.0, 43.6, 3.0), (3.15, 44.5, 1.5), 0.8, 0.75), 0.5, **bone)            # cheekbones
    c.add(limb((0.25, 46.95, 3.15), (2.9, 47.1, 1.9), 0.62, 0.55), 0.45, **bone)        # a heavy brow
    c.cut(ball((1.62, 45.3, 3.6), (1.35, 1.18, 1.75), turn(0, 14, -12)), 0.25, name="socket")
    c.cut(ball((4.15, 45.6, 1.7), (0.95, 1.7, 1.5)), 0.5, **bone)                       # hollow temples
    c.cut(ball((3.05, 42.3, 2.7), (0.9, 1.15, 1.25)), 0.5, **bone)                      # and cheeks
    c.cut(limb((0.0, 44.15, 3.95), (0.42, 43.05, 3.85), 0.14, 0.5), 0.12, name="socket")    # the nose is a hole
    c.cut(block((0, 39.0, 2.8), (4.4, 2.1, 3.5), 0.3), 0.2, name="teeth")                 # flat under the upper teeth
    c.add(chain([(0.15, 42.55, 3.95), (1.6, 42.25, 3.75), (3.0, 41.1, 2.7), (3.7, 39.5, 2.2)],
                [0.55, 0.85, 0.55, 0.08]), 0.12, name="beard")                          # the moustache
    return c


def jaw():
    c = Clay(mirrored=True)
    c.add(chain([(2.75, 43.2, 0.2), (2.45, 40.7, 1.1), (1.25, 39.55, 2.5), (0.0, 39.45, 2.85)],
                [0.65, 0.7, 0.8, 0.85]), name="bone")
    return c


def beard():
    """To a point, far down on his chest, in furrows."""
    c = Clay(mirrored=True)
    hair = dict(name="beard")
    c.add(limb((0.0, 38.6, 3.0), (0.0, 34.6, 4.0), 2.3, 2.3, ((0, 0, 1), 1.35)), **hair)
    c.add(limb((2.8, 42.0, 1.2), (1.6, 37.0, 3.2), 0.6, 1.35), 0.7, **hair)
    c.add(limb((0.0, 39.4, 2.6), (1.7, 39.3, 2.5), 0.95, 0.8), 0.5, **hair)
    c.add(limb((0.0, 35.0, 4.0), (0.0, 27.6, 4.7), 2.2, 0.15, ((0, 0, 1), 1.35)), 0.9, **hair)
    for x, low in ((0.75, 30.0), (1.75, 33.4)):
        c.cut(chain([(x, 39.0, 5.3), (x * 1.2, 36.0, 5.75), (x * 0.45, low, 5.6)], [0.1, 0.32, 0.08]), 0.3, **hair)
    return c


# The hands in a space of their own: +y the way the arm goes, +x the thumb's side, the palm looks to -z.
HANDLE = np.array([0.0, 1.6, -0.9])         # where the middle of what the fist holds goes through, along x


def fist():
    """A fist of bones: thin, with knuckles that stand out."""
    c = Clay()
    c.add(limb((0, -1.8, 0), (0, 0.4, 0), 0.72, 0.68, ((0, 0, 1), 1.15)), name="bone")
    c.add(block((0, 1.2, 0.05), (1.05, 1.0, 0.42), 0.38), 0.45, name="bone")
    for x, r in ((-0.86, 0.33), (-0.29, 0.36), (0.3, 0.37), (0.89, 0.35)):
        c.add(chain([(x * 0.35, 0.2, 0.1), (x, 2.05, 0.2), (x, 2.55, -0.45), (x, 2.45, -1.35), (x, 1.7, -1.85),
                     (x, 1.0, -1.55)], [r * 0.6, r * 1.2, r, r * 0.9, r, r * 0.7]), 0.06, name="bone")
        c.add(ball((x, 2.15, 0.15), (r * 1.15, r * 1.1, r * 1.1)), 0.08, name="bone")
    c.add(chain([(0.9, 0.3, -0.2), (1.45, 1.0, -0.95), (1.25, 1.8, -1.8), (0.45, 2.1, -2.15)],
                [0.45, 0.45, 0.34, 0.28]), 0.12, name="bone")
    return c


# piece: (its clay, the box it is in, how fine it is cut, its triangles, how much of the picture it gets)
PIECES = {
    "body": (body, (0.0, 1.0, -6.4), (20.6, 43.4, 5.6), 0.26, 2100, 1.0),
    "head": (head, (0.0, 38.6, -4.8), (4.7, 51.4, 5.4), 0.13, 1000, 2.3),
    "jaw": (jaw, (0.0, 38.0, -0.8), (3.8, 44.4, 4.4), 0.14, 150, 1.4),
    "beard": (beard, (0.0, 26.8, -0.4), (4.8, 43.4, 8.0), 0.16, 460, 1.1),
    "fist": (fist, (-1.8, -3.0, -2.9), (2.3, 3.4, 1.0), 0.12, 420, 1.1),
}
MIRRORED = ("body", "head", "jaw", "beard")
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
        d = {k: clay.far(p, only=(k,)) for k in ("coat", "cuff", "bone", "pants", "boot", "top", "shirt")}
        label = np.where(n[:, 2] > -0.05, 0, 1)
        arm = (p[:, 0] > 7.0) & (p[:, 1] < 39.5) & (p[:, 1] > 20.0)
        legs = (p[:, 1] < 24.0) & ~arm
        boot = legs & (np.minimum(d["boot"], d["top"]) < d["pants"])
        fore = arm & (np.minimum(d["cuff"], d["bone"]) < d["coat"])
        label[arm], label[fore], label[legs], label[boot] = 2, 3, 4, 5
        label[(p[:, 1] > 40.0) & (np.hypot(p[:, 0], p[:, 2] + 0.7) < 2.0) & ~arm] = 6
        angle = np.where(arm, round_of(SHOULDER, WRIST, np.array([-1.0, -1.0, -0.4])), angle)
        angle = np.where(legs, round_of(HIP, KNEE, np.array([-1.0, 0.0, -0.4])), angle)
        angle = np.where(boot, round_of(KNEE, ANKLE, np.array([0.0, 0.0, -1.0])), angle)
    elif name == "head":
        label = np.where(p[:, 2] + 0.35 * n[:, 2] > 0.2, 0, 1)
    elif name == "beard":
        label = np.where(n[:, 2] > -0.1, 0, 1)
    elif name == "jaw":
        label = np.where(n[:, 1] + 0.3 * n[:, 2] > 0, 0, 1)
    else:
        label = np.where(n[:, 2] + 0.25 * np.clip(-p[:, 2] - 0.7, 0, 2) > 0, 0, 1)
    return label, angle
