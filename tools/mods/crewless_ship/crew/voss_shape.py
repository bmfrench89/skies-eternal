"""Copper Voss, the ghost ship's engineer, in clay: all shoulders, no neck, a welder's mask and a hand of copper.

He faces +z, his left is +x, the ground is y = 0; people.py makes him SIZE as large. Clay is his head and ears, the
mask, his boiler suit, right arm and boots, his right fist, and the copper of his left arm: the gauntlet of the
forearm, the palm, and the two bones of a finger (the same two for all three fingers and the thumb). Apron, belt,
boiler, gauge, pipes and spanner are made in voss_body.py.

His left arm is not as long or as thick as his right, so Voss (below) is a Frame whose arm on +x has joints of its
own.
"""

import numpy as np

from people import THIRDS, HALF, Frame        # noqa: I001  (it finds the folder of the next)
from bones import hand_at_rest, limb_turns, unit
from sculpt import Clay, ball, block, chain, limb, turn

SHOULDER, ELBOW, WRIST = np.array([5.9, 25.0, -0.6]), np.array([9.7, 21.2, -1.0]), np.array([12.6, 17.6, 0.4])
SHOULDERL, ELBOWL, WRISTL = np.array([6.9, 25.4, -0.7]), np.array([11.6, 21.6, -1.0]), np.array([14.2, 16.0, 0.4])
HIP, KNEE, ANKLE = np.array([2.9, 13.4, 0.0]), np.array([3.8, 8.4, 0.7]), np.array([4.1, 3.4, -0.5])
FORE = float(np.linalg.norm(WRISTL - ELBOWL))       # how long the copper forearm is


class Voss(Frame):
    """A person whose left arm is another arm."""

    def joints(self):
        out = super().joints()
        out["armL"] = ("chest", tuple(SHOULDERL), THIRDS)
        out["foreL"] = ("armL", tuple(ELBOWL), THIRDS)
        out["handL"] = ("foreL", tuple(WRISTL), HALF)
        return out

    def stance(self, rig, v, more=None):
        def great_arm(v, turns, moved, sizes):
            world = rig.world({**turns, "base": np.eye(3)}, {"pelvis": v["hips"]})
            chest = world["chest"][0]
            arm, fore, way = limb_turns(world["armL"][1], v["handL"], v["poleL"], (SHOULDERL, ELBOWL, WRISTL))
            turns["armL"], turns["foreL"] = chest.T @ arm, arm.T @ fore
            y = unit(way + v["bend"])
            z = -unit(v["palm"] - y * (v["palm"] @ y))
            hand = np.column_stack([np.cross(y, z), y, z])
            turns["handL"] = fore.T @ (hand @ hand_at_rest(ELBOWL, WRISTL, 1).T)
            if more:
                more(v, turns, moved, sizes)
        return super().stance(rig, v, great_arm)


FRAME = Voss(SHOULDER, ELBOW, WRIST, HIP, KNEE, ANKLE, {
    "pelvis": (0.0, 14.4, 0.0), "belly": (0.0, 16.8, -0.1), "waist": (0.0, 19.4, -0.3), "chest": (0.0, 22.2, -0.5),
    "neck": (0.0, 26.8, -0.4), "head": (0.0, 28.2, 0.0)})
SLIT = 32.7         # how high the slit of the mask is


def body():
    c = Clay()
    suit = dict(name="suit")
    for s in (1, -1):
        c.add(limb((0.5 * s, 25.4, -0.7), (5.3 * s, 25.0, -0.7), 2.5, 2.35), 1.2, **suit)      # the yoke of his back
        c.add(ball((2.4 * s, 23.6, 0.7), (3.2, 2.9, 2.7), turn(-6, 10 * s, 0)), 1.0, **suit)
    c.add(ball((0, 22.6, -0.7), (5.5, 4.5, 3.6)), 1.2, **suit)
    c.add(limb((0, 20.6, -0.3), (0, 16.0, -0.1), 4.3, 4.1, ((0, 0, 1), 0.84)), 1.3, **suit)
    c.add(ball((0, 14.3, -0.2), (4.7, 2.5, 3.4)), 1.0, **suit)
    c.add(limb((0, 29.0, -0.4), (0, 26.0, -0.5), 1.9, 2.5), 0.4, name="skin")
    c.add(limb((0, 27.6, -0.5), (0, 26.6, -0.6), 3.0, 3.2, ((0, 0, 1), 0.9)), 0.15, **suit)        # a thick collar
    c.cut(limb((0, 28.4, 2.4), (0, 24.6, 3.9), 1.2, 0.25), 0.35, name="collar")
    # the right arm, on -x
    r = np.array([-1.0, 1.0, 1.0])
    way = unit(ELBOW - SHOULDER)
    on = unit(WRIST - ELBOW)
    c.add(ball((SHOULDER + (-0.2, -0.2, 0)) * r, (2.7, 2.6, 2.6)), 0.9, name="sleeve")
    c.add(limb(SHOULDER * r, (ELBOW - way * 0.6) * r, 2.45, 2.0), 0.6, name="sleeve")
    c.add(limb((ELBOW - way * 0.9) * r, (ELBOW + way * 0.1) * r, 2.45, 2.35), 0.15, name="sleeve")   # rolled up
    c.add(limb(ELBOW * r, WRIST * r, 1.55, 1.15), 0.25, name="arm")
    c.add(ball((ELBOW + on * 1.3) * r, (1.6, 1.8, 1.6), turn(0, 0, -40)), 0.5, name="arm")
    c.add(limb((ELBOW + on * 2.7) * r, (WRIST - on * 0.2) * r, 1.75, 1.45), 0.1, name="glove")
    c.add(limb((ELBOW + on * 2.45) * r, (ELBOW + on * 2.8) * r, 1.92, 1.92), 0.08, name="glove")
    for s in (1, -1):
        m = np.array([s, 1.0, 1.0])
        pants = dict(name="pants")
        c.add(ball((2.1 * s, 13.4, -0.8), (2.6, 2.3, 2.5)), 0.8, **pants)
        c.add(limb((HIP + (0.0, 0.3, 0.0)) * m, (KNEE + (0.0, 0.6, 0.0)) * m, 2.75, 2.45), 0.6, **pants)
        c.add(ball((KNEE + (0.1, -0.1, 0.0)) * m, (2.65, 1.7, 2.6)), 0.7, **pants)      # they bag over the boot
        for a, deep in ((-60, 0.2), (0, 0.3), (60, 0.24), (130, 0.26), (200, 0.3)):
            b = np.radians(a)
            side = np.array([np.sin(b) * s, 0.0, np.cos(b)])
            c.cut(chain([HIP * m + side * 3.0, KNEE * m + (0, 1.6, 0) + side * 2.9,
                         KNEE * m + side * 2.75], [0.12, deep, 0.14]), 0.45, **pants)
        boot = dict(name="boot")
        c.add(limb((3.95 * s, 7.4, 0.4), (ANKLE + (0, 0.4, 0)) * m, 2.3, 1.9), 0.2, **boot)
        c.add(limb((3.95 * s, 7.7, 0.4), (3.95 * s, 6.8, 0.35), 2.75, 2.55), 0.12, **boot)
        c.add(ball((4.1 * s, 2.2, -0.9), (2.0, 2.0, 2.1)), 0.6, **boot)
        c.add(limb((4.15 * s, 2.2, -0.2), (4.45 * s, 1.75, 2.5), 2.05, 2.0, ((0, 1, 0), 0.95)), 0.5, **boot)
        c.add(ball((4.5 * s, 1.75, 3.1), (2.25, 1.85, 2.2)), 0.3, name="toe")           # a cap of steel
        c.cut(block((4.3 * s, -2.0, 0.4), (3.5, 2.0, 7.0), 0.0), 0.08, **boot)
        c.cut(block((4.2 * s, 0.2, 0.5), (3.2, 0.5, 0.55), 0.1), 0.1, **boot)
    return c


def head():
    """His skull, his chin under the mask and his big ears; what the mask covers is plain."""
    c = Clay(mirrored=True)
    skin = dict(name="skin")
    c.add(ball((0, 31.8, -0.5), (3.55, 3.55, 3.35)), **skin)
    c.add(ball((0, 30.0, 0.6), (3.2, 2.2, 2.9)), 0.9, **skin)
    c.add(limb((0, 28.9, 2.5), (2.3, 29.5, 1.3), 1.05, 1.0), 0.7, **skin)          # a chin like a shovel
    c.cut(limb((0.0, 29.55, 3.75), (1.6, 29.75, 2.9), 0.22, 0.12), 0.12, name="mouth")
    c.add(ball((3.9, 31.7, -0.9), (0.62, 1.95, 1.45), turn(-12, -28, -14)), 0.25, **skin)    # an ear that sticks out
    c.add(ball((4.45, 32.1, -1.15), (0.55, 1.75, 1.35), turn(-12, -28, -14)), 0.2, **skin)
    c.cut(ball((4.9, 32.1, -0.55), (0.55, 1.15, 0.8), turn(-12, -28, -14)), 0.18, name="inear")
    return c


def mask():
    """A welder's mask: a bent plate with one wide slit."""
    c = Clay(mirrored=True)
    iron = dict(name="mask")
    c.add(limb((0, 30.6, 1.3), (0, 34.0, 1.1), 3.55, 3.7), **iron)
    c.add(limb((0, 33.0, 4.35), (0, 29.7, 4.1), 0.85, 0.5), 1.1, **iron)            # a keel down the middle
    c.cut(block((0, 32.0, -2.8), (7.0, 7.0, 3.9), 0.3), 0.15, **iron)               # only the front of it
    c.cut(block((0, 39.9, 2.0), (7.0, 3.9, 7.0), 0.2), 0.35, **iron)
    c.cut(block((0, 25.6, 2.0), (7.0, 3.0, 7.0), 0.2), 0.35, **iron)
    c.cut(block((0, SLIT, 5.0), (2.9, 0.82, 2.2), 0.55), 0.14, name="slit")
    c.add(chain([(0, SLIT + 1.45, 4.85), (1.8, SLIT + 1.5, 4.35), (3.3, SLIT + 1.1, 3.1)], [0.55, 0.55, 0.42]), 0.25,
          name="brow")
    c.add(chain([(0, SLIT - 1.35, 4.7), (1.9, SLIT - 1.3, 4.2), (3.3, SLIT - 0.9, 3.1)], [0.36, 0.36, 0.3]), 0.2,
          name="brow")
    return c


# The right fist in a space of its own: +y the way the arm goes, +x the thumb's side, the palm looks to -z.
HANDLE = np.array([0.0, 1.55, -0.95])       # where the middle of what the fist holds goes through, along x


def fist():
    c = Clay()
    c.add(limb((0, -2.0, 0), (0, 0.4, 0), 1.0, 0.95, ((0, 0, 1), 1.12)), name="glove")
    c.add(block((0, 1.2, 0.05), (1.25, 1.0, 0.6), 0.45), 0.4, name="glove")
    for x, r in ((-0.92, 0.44), (-0.3, 0.49), (0.33, 0.5), (0.96, 0.47)):
        c.add(chain([(x, 2.0, 0.12), (x, 2.6, -0.45), (x, 2.55, -1.35), (x, 1.8, -1.9), (x, 1.05, -1.65)],
                    [r, r, r * 0.95, r * 0.88, r * 0.78]), 0.09, name="glove")
    c.add(chain([(1.05, 0.4, -0.2), (1.55, 1.0, -1.0), (1.4, 1.8, -1.85), (0.55, 2.2, -2.2)],
                [0.55, 0.52, 0.46, 0.4]), 0.16, name="glove")
    return c


# The copper arm. The forearm's space: +y from the elbow to the wrist. The hand's: as the fist's, its back to +z.
def gaunt():
    """The forearm: a drum that widens to the wrist, in two rings and a lip."""
    c = Clay()
    cop = dict(name="copper")
    c.add(limb((0, 0.6, 0), (0, FORE - 0.6, 0), 1.9, 2.85), **cop)
    c.add(limb((0, 1.0, 0), (0, 1.8, 0), 2.5, 2.6), 0.1, name="band")
    c.add(limb((0, FORE - 1.6, 0), (0, FORE - 0.3, 0), 3.35, 3.45), 0.12, name="band")
    c.cut(block((0, FORE + 3.0, 0), (6.0, 2.9, 6.0), 0.1), 0.15, **cop)
    c.cut(limb((0, FORE - 0.5, 0), (0, FORE + 2.0, 0), 2.4, 2.4), 0.15, name="band")        # the hollow of the cuff
    c.add(block((0, FORE * 0.5, 2.25), (1.15, 1.7, 0.55), 0.3), 0.2, name="plate")
    return c


def palm():
    c = Clay()
    cop = dict(name="copper")
    c.add(limb((0, -0.9, 0), (0, 1.0, 0), 1.9, 2.0), name="band")
    c.add(block((0, 3.1, 0.1), (3.5, 2.55, 1.75), 1.2), 0.6, **cop)
    c.add(ball((0, 3.0, 0.9), (3.0, 2.7, 1.45)), 0.7, **cop)                            # its back swells
    c.add(ball((2.5, 2.0, -0.6), (1.6, 1.9, 1.35)), 0.5, **cop)                         # the root of the thumb
    for x in (-2.35, 0.0, 2.35):
        c.add(limb((x - 0.55, 5.5, 0.15), (x + 0.55, 5.5, 0.15), 1.0, 1.0), 0.15, name="band")   # a hinge each
    c.cut(ball((0, 3.4, -2.9), (2.5, 2.3, 1.6)), 0.4, name="pad")
    return c


def digit_a():
    """The first bone of a finger, from its hinge at nothing to the next at y = 3.2."""
    c = Clay()
    c.add(limb((-0.55, 0, 0), (0.55, 0, 0), 0.78, 0.78), name="band")
    c.add(block((0, 1.65, 0), (1.04, 1.45, 0.98), 0.7), 0.25, name="copper")
    c.add(limb((0, 2.5, 0), (0, 3.0, 0), 1.12, 1.12), 0.08, name="band")
    return c


def digit_b():
    """The last bone: it ends in a blunt claw that hooks to the palm's side."""
    c = Clay()
    c.add(limb((-0.6, 0, 0), (0.6, 0, 0), 0.72, 0.72), name="band")
    c.add(limb((0, 0.3, 0), (0, 2.3, -0.1), 1.05, 0.92), 0.3, name="copper")
    c.add(limb((0, 2.2, -0.1), (0, 3.5, -0.75), 0.9, 0.42), 0.2, name="nail")
    return c


# piece: (its clay, the box it is in, how fine it is cut, its triangles, how much of the picture it gets)
PIECES = {
    "body": (body, (-13.5, -0.5, -6.0), (8.5, 30.5, 6.4), 0.26, 2000, 1.0),
    "head": (head, (0.0, 27.0, -4.8), (6.0, 36.2, 4.6), 0.14, 560, 1.2),
    "mask": (mask, (0.0, 27.8, -0.4), (4.8, 36.8, 6.0), 0.13, 580, 2.0),
    "fist": (fist, (-2.2, -3.4, -3.2), (2.4, 3.6, 1.2), 0.13, 360, 1.0),
    "gaunt": (gaunt, (-4.0, -1.6, -4.0), (4.0, FORE + 0.6, 4.0), 0.17, 460, 1.1),
    "palm": (palm, (-4.4, -3.2, -2.8), (4.8, 7.2, 3.2), 0.17, 560, 1.3),
    "digit_a": (digit_a, (-1.7, -1.1, -1.4), (1.7, 4.4, 1.4), 0.13, 170, 1.0),
    "digit_b": (digit_b, (-1.7, -1.1, -1.8), (1.7, 4.3, 1.4), 0.13, 170, 1.0),
}
MIRRORED = ("head", "mask")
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
        d = {k: clay.far(p, only=(k,)) for k in ("suit", "sleeve", "arm", "glove", "pants", "boot", "toe", "skin")}
        label = np.where(n[:, 2] > -0.05, 0, 1)
        r = np.array([-1.0, 1.0, 1.0])
        arm = (np.minimum(np.minimum(d["arm"], d["sleeve"]), d["glove"]) < np.minimum(d["suit"], d["skin"])) \
            & (p[:, 0] < -5.6)
        feet = np.minimum(d["boot"], d["toe"])
        legs = (np.minimum(d["pants"], feet) < d["suit"]) & (p[:, 1] < 15.5) & ~arm
        boot = legs & (feet < d["pants"])
        fore = arm & (np.minimum(d["arm"], d["glove"]) < d["sleeve"])
        label[arm], label[fore] = 2, 3
        label[legs] = np.where(p[legs][:, 0] > 0, 4, 10)
        label[boot] = np.where(p[boot][:, 0] > 0, 5, 11)
        angle = np.where(arm, round_of(SHOULDER * r, WRIST * r, np.array([1.0, -1.0, -0.4])), angle)
        for s in (1, -1):
            m = np.array([s, 1.0, 1.0])
            mine = legs & (p[:, 0] * s > 0)
            angle = np.where(mine, round_of(HIP * m, KNEE * m, np.array([-s, 0.0, -0.4])), angle)
            shaft = mine & boot & (p[:, 1] > 3.2)
            angle = np.where(shaft, round_of(KNEE * m, ANKLE * m, np.array([0.0, 0.0, -1.0])), angle)
        shaft = boot & (p[:, 1] > 3.2)
        low = boot & ~shaft
        label[low] = np.where(np.abs(p[low][:, 0]) > 4.3, 7, 8) + np.where(p[low][:, 0] > 0, 0, 5)
        label[(n[:, 1] < -0.8) & (p[:, 1] < 0.35)] = 9
    elif name == "head":
        label = np.where(p[:, 2] + 0.35 * n[:, 2] > -0.4, 0, 1)
        label[p[:, 0] > 3.6] = 2
    elif name == "mask":
        label = np.where(n[:, 2] > -0.1, 0, 1)
    elif name == "fist":
        label = np.where(n[:, 2] + 0.25 * np.clip(-p[:, 2] - 0.7, 0, 2) > 0, 0, 1)
    else:
        label = np.where(n[:, 2] > 0, 0, 1)
    return label, angle
