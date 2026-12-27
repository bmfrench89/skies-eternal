"""Raikirin, Herald of Kinryu, in clay: a thunder kirin, a stag's body with a dragon's head, his withers half as high
again as a person.

He stands on four legs and faces +z, his left is +x, and the ground is y = 0. Clay is his trunk with the neck and the
upper legs, his lower legs down to the hooves, his head and his jaw; horns, mane, tail, flames and harness are made in
raikirin_body.py. JOINTS are the points his bones turn about. A leg has three bones over its hoof: a stag's knee bends
forward before and his hock back behind, so LEGS names the three joints of each and where its hoof hangs.
"""

import numpy as np

from sculpt import Clay, ball, block, chain, limb, turn

SHOULDER, ELBOW = np.array([3.3, 21.6, 7.6]), np.array([3.9, 15.6, 4.7])
KNEE, FETLOCK = np.array([3.8, 9.0, 6.5]), np.array([3.7, 2.9, 6.1])
HIP, STIFLE = np.array([3.0, 21.6, -9.6]), np.array([4.1, 15.0, -6.2])
HOCK, HEEL = np.array([3.8, 9.8, -12.6]), np.array([3.7, 2.9, -11.4])
LEGS = {"fore": (SHOULDER, ELBOW, KNEE, FETLOCK), "hind": (HIP, STIFLE, HOCK, HEEL)}
NECK = np.array([(0.0, 25.2, 8.0), (0.0, 29.6, 11.8), (0.0, 33.8, 13.4)])       # its three joints
HEAD, K = np.array([0.0, 37.6, 14.2]), 1.18              # and how much larger than its numbers his head is
JAW = HEAD + K * np.array((0.0, -0.9, 1.5))
JOINTS = {
    "pelvis": (0.0, 21.8, -8.6), "loin": (0.0, 21.8, -3.6), "chest": (0.0, 21.8, 2.4),
    "neck1": tuple(NECK[0]), "neck2": tuple(NECK[1]), "neck3": tuple(NECK[2]), "head": tuple(HEAD),
    "jaw": tuple(JAW),
}
EYE = HEAD + K * np.array((1.46, 2.10, 4.30))


def body():
    c = Clay(mirrored=True)
    t = dict(name="trunk")
    c.add(ball((0, 21.0, 4.2), (4.3, 5.7, 5.6)), **t)                       # his deep chest
    c.add(ball((0, 21.2, -1.6), (3.9, 4.6, 6.6), turn(4, 0, 0)), 2.0, **t)
    c.add(ball((0, 21.9, -8.4), (3.6, 3.9, 4.8)), 2.0, **t)
    c.add(ball((0, 25.4, 3.4), (1.7, 1.8, 4.2), turn(8, 0, 0)), 1.8, **t)   # the withers
    c.add(ball((0, 21.8, 9.4), (2.7, 3.6, 2.3), turn(-16, 0, 0)), 1.4, **t)         # his breast
    c.add(limb((0, 23.2, -11.4), (0, 24.0, -14.4), 1.9, 1.05), 1.4, **t)    # where his tail begins
    n = dict(name="neck")
    line = [np.array((0, 23.6, 6.4)), *(NECK[1:] + (0, 0, -0.2)), HEAD + (0, 0.8, 0.4)]
    for a, b, ra, rb in zip(line, line[1:], (4.4, 2.9, 2.35), (2.9, 2.35, 2.25)):
        c.add(limb(a, b, ra, rb, ((1, 0, 0), 1.25)), 1.8, **n)
    c.add(limb((0, 26.6, 11.4), (0, 35.4, 15.6), 1.5, 0.9), 1.1, **n)       # his throat, plate over plate
    a = dict(name="arm")
    c.add(ball((3.0, 22.0, 5.6), (1.7, 4.7, 3.1), turn(-24, 0, -6)), 1.0, **a)      # his shoulder
    c.add(limb(SHOULDER + (0, -0.6, 0), ELBOW, 2.3, 1.55), 0.9, **a)
    c.add(ball(ELBOW + (0.0, 1.0, -1.0), (1.2, 2.2, 1.4)), 0.8, **a)
    h = dict(name="thigh")
    c.add(ball((2.6, 21.4, -9.6), (2.4, 4.4, 4.3), turn(14, 0, 0)), 1.0, **h)       # his haunch
    c.add(limb(HIP + (0.4, -1.6, 0.6), STIFLE, 3.1, 1.8), 0.9, **h)
    return c


def hoof(c, at):
    """A cloven hoof under the joint `at`, flat on the ground."""
    h = dict(name="hoof")
    c.add(ball(at, (0.98, 1.0, 1.05)), 0.45, name="leg")
    c.add(limb(at, at + (0, -1.3, 0.9), 0.82, 0.95), 0.4, name="leg")
    for x in (-0.62, 0.62):
        c.add(limb(at + (x * 0.8, -1.2, 0.75), at + (x * 1.15, -2.7, 1.75), 0.72, 1.12), 0.12, **h)
    c.add(limb(at + (0, -0.5, -0.8), at + (0, -1.2, -1.35), 0.42, 0.25), 0.25, **h)         # the dewclaw
    c.cut(block(at + (0, -2.9 - 2.0, 0), (6.0, 2.0, 6.0), 0.0), 0.08, **h)


def fore():
    c = Clay()
    leg = dict(name="leg")
    c.add(ball(ELBOW, (1.8, 1.9, 1.9)), **leg)
    c.add(limb(ELBOW + (0, 0.2, 0), KNEE, 1.75, 0.98), 0.4, **leg)
    c.add(ball(ELBOW + (0.1, -1.6, 0.5), (1.6, 2.4, 1.6), turn(-12, 0, 0)), 0.6, **leg)
    c.add(ball(KNEE + (0, 0.05, 0.25), (1.08, 1.25, 1.10)), 0.5, **leg)
    c.add(limb(KNEE, FETLOCK, 0.88, 0.72), 0.4, **leg)
    c.add(limb(KNEE + (0, -0.8, -0.7), FETLOCK + (0, 0.7, -0.6), 0.42, 0.38), 0.3, **leg)   # the sinew behind
    hoof(c, FETLOCK)
    return c


def hind():
    c = Clay()
    leg = dict(name="leg")
    c.add(ball(STIFLE, (2.05, 2.2, 2.2)), **leg)
    c.add(limb(STIFLE + (0, 0.2, 0), HOCK, 2.05, 0.98), 0.4, **leg)
    c.add(ball(STIFLE + (0.05, -1.5, -1.7), (1.7, 2.7, 1.9), turn(42, 0, 0)), 0.7, **leg)
    c.add(ball(HOCK + (0, 0.5, -0.55), (0.92, 1.15, 0.95)), 0.5, **leg)
    c.add(limb(STIFLE + (0, -1.5, -3.6), HOCK + (0, 0.9, -0.9), 0.8, 0.5), 0.6, **leg)
    c.add(limb(HOCK, HEEL, 0.92, 0.75), 0.4, **leg)
    c.add(limb(HOCK + (0, -0.5, -0.75), HEEL + (0, 0.7, -0.6), 0.45, 0.38), 0.3, **leg)
    hoof(c, HEEL)
    return c


def head_at(x, y, z):
    return HEAD + K * np.array((x, y, z))


def way(*steps):
    """A row of bars of his head: [(x, y, z, how thick)]."""
    return chain([head_at(*p[:3]) for p in steps], [K * p[3] for p in steps])


def egg(at, radii, turned=None):
    return ball(head_at(*at), K * np.array(radii), turned)


def head():
    """His skull and upper jaw: a long dragon's snout, broad at the nose."""
    c = Clay(mirrored=True)
    s = dict(name="skin")
    c.add(egg((0, 1.5, 1.3), (2.25, 2.2, 2.9)), **s)
    c.add(way((0, 0.6, -0.5, 1.9), (0, 0.2, 1.4, 2.0)), 1.0, **s)
    c.add(limb(head_at(0, 1.2, 3.0), head_at(0, 0.45, 8.6), 1.85 * K, 1.28 * K, ((0, 1, 0), 1.12)), 0.9, **s)
    c.add(egg((1.50, 0.1, 2.2), (1.0, 1.65, 2.1), turn(12, 0, 0)), 0.8, **s)            # his cheek
    c.add(way((0.35, 2.4, 3.8, 0.60), (0.52, 1.65, 8.0, 0.58)), 0.7, **s)               # the bridge of his nose
    c.add(egg((0.0, 1.0, 9.2), (1.40, 0.95, 0.95)), 0.6, **s)
    c.add(egg((0.98, 1.25, 9.0), (0.70, 0.70, 0.95), turn(0, 20, 0)), 0.4, **s)         # a nostril
    c.cut(egg((1.14, 1.20, 9.90), (0.36, 0.38, 0.55), turn(0, 25, 0)), 0.25, **s)
    c.cut(egg((1.95, 2.08, 4.6), (0.62, 0.62, 1.10), turn(0, 18, 0)), 0.6, **s)
    c.add(way((1.15, 1.42, 5.5, 0.30), (1.82, 1.32, 4.5, 0.36), (1.98, 1.62, 3.3, 0.34)), 0.35, **s)    # a lid
    c.add(ball(EYE, 0.80 * K), 0.0, name="eye")
    c.add(way((0.62, 2.62, 6.0, 0.42), (1.45, 3.02, 4.9, 0.62), (2.18, 3.02, 3.0, 0.62), (2.45, 3.55, 1.2, 0.36),
              (2.65, 4.15, 0.0, 0.12)), 0.45, **s)                                      # his brow
    c.add(way((0.0, -0.25, 9.5, 0.48), (1.12, -0.35, 8.9, 0.52), (1.60, -0.62, 6.4, 0.50), (1.92, -0.35, 3.4, 0.42)),
          0.4, **s)                                                                     # his upper lip
    c.add(way((0, 3.2, 2.8, 0.9), (0, 2.9, -0.6, 0.7)), 0.9, **s)                       # where his horn stands
    c.cut(way((0, -0.9, 3.0, 1.15), (0, -0.75, 8.4, 0.72)), 0.2, name="mouth")
    return c


def jaw():
    c = Clay(mirrored=True)
    s = dict(name="skin")
    c.add(limb(head_at(0, -1.55, 2.6), head_at(0, -1.55, 8.2), 1.32 * K, 0.85 * K, ((0, 1, 0), 1.25)), **s)
    c.add(way((1.62, -0.35, 1.4, 0.80), (1.22, -1.4, 3.6, 0.92)), 0.8, **s)
    c.add(egg((0, -1.75, 8.6), (0.85, 0.72, 0.75)), 0.5, **s)
    c.add(way((0.0, -1.05, 9.1, 0.34), (0.78, -1.05, 8.5, 0.36), (1.22, -1.0, 5.6, 0.38), (1.50, -0.75, 3.4, 0.36)),
          0.35, **s)                                                                    # his lower lip
    c.cut(way((0, -0.65, 3.0, 0.98), (0, -0.75, 8.0, 0.50)), 0.2, name="mouth")
    return c


# piece: (its clay, the box it is in, how fine it is cut, its triangles, how much of the picture it gets)
PIECES = {
    "body": (body, (0.0, 12.4, -16.2), (6.8, 41.6, 17.6), 0.34, 1500, 1.0),
    "head": (head, (0.0, 34.6, 10.4), (4.2, 43.4, 27.2), 0.19, 900, 1.9),
    "jaw": (jaw, (0.0, 33.8, 14.4), (3.4, 38.6, 26.2), 0.17, 260, 1.5),
    "fore": (fore, (1.2, -0.3, 1.9), (6.4, 18.2, 10.4), 0.19, 460, 1.1),
    "hind": (hind, (1.2, -0.3, -15.4), (6.8, 18.2, -3.2), 0.20, 500, 1.1),
}
MIRRORED = ("body", "head", "jaw")
MARGIN = 0.005


def round_of(p, a, b, back):
    """The angle of points round the line from a to b, with the jump on the side `back`."""
    way = (b - a) / np.linalg.norm(b - a)
    back = back - way * (back @ way)
    back = back / np.linalg.norm(back)
    side = np.cross(way, back)
    q = p - a
    return np.arctan2(-(q @ side), -(q @ back))


def seams(name, p, n):
    """For each face, by its middle and its way: which patch it is cut into, and an angle round it that jumps where
    the patch is slit."""
    label, angle = np.zeros(len(p), int), np.zeros(len(p))
    if name == "body":
        clay = body()
        d = {k: clay.far(p, only=(k,)) for k in ("trunk", "neck", "arm", "thigh")}
        up = (p - NECK[0]) @ (NECK[2] - NECK[0]) > 6.0
        label = np.where(p[:, 2] > -2.4, 0, 1)
        label[up] = 2
        low = p[:, 1] < 18.6
        label[(d["arm"] < d["trunk"]) & low & (p[:, 2] > -2)] = 3
        label[(d["thigh"] < d["trunk"]) & low & (p[:, 2] < -2)] = 4
        angle = np.where(label == 3, round_of(p, SHOULDER, ELBOW, np.array([-1.0, 0, -0.3])), angle)
        angle = np.where(label == 4, round_of(p, HIP, STIFLE, np.array([-1.0, 0, -0.3])), angle)
    elif name in LEGS:
        a, b, c, d = LEGS[name]
        inside = np.array([-1.0, 0.0, -0.2])
        upper = p[:, 1] > c[1]
        angle = np.where(upper, round_of(p, b, c, inside), round_of(p, c, d, inside))
        label = np.where(p[:, 1] < d[1] - 0.9, 2, np.where(upper, 0, 1))
        label[(n[:, 1] < -0.75) & (p[:, 1] < 0.5)] = 3
    elif name == "head":
        label = np.where((n[:, 1] < -0.25) & (p[:, 1] < HEAD[1] - 0.24), 1, 0)       # the roof of his mouth
    else:
        label = np.where((n[:, 1] > 0.35) & (p[:, 0] < 1.2), 1, 0)
    return label, angle
