"""How the ghost ship's deckhand moves: it bobs on its fog, half asleep, and does what it has always done.

Its poses, in the battle's own units (it faces +z, its left is +x): `all` moves all of it, `tumble` turns it about its
middle; `turn` is how its hips lean, `back` how the back bends on from there, `head` the way it looks, in degrees.
`mop`: where its right hand has the mop, `way` the way the shaft goes to its head. `hand`: where the left wrist is
when it is free; with `grip` 1 it holds the shaft, `along` from the right hand. `poleL`, `poleR`: where the elbows
point. `legs` swings what is left of them, `tail` the fog. `pail` 0 at its belt, 1 upside down on its head. `apart`
0 to 1: it is nothing but fog, and its cap, mop and bucket hang where they were; `thin` 0 to 1: it thins out for
good, and they fall.
"""

import math

import numpy as np

from deckhand_body import ELBOW, GRIP, PAIL, PAIL_DEEP, SHOULDER, WRIST
from people import turned      # noqa: I001  (it finds the folder of the next)
from bones import Motion, Player, Pose, Spring, limb_turns, part_of, unit

SPRINGS = [Spring("tip", (-0.6, -0.4, -1.4), stiff=0.14, slow=0.80, most=40.0),
           Spring("whiskL", (1.2, -1.6, -0.2), stiff=0.20, slow=0.78, most=35.0, hangs=0.4),
           Spring("whiskR", (-1.2, -1.6, -0.2), stiff=0.18, slow=0.80, most=35.0, hangs=0.4),
           Spring("fog1", (0.0, -1.4, -0.5), stiff=0.14, slow=0.76, most=35.0),
           Spring("fog2", (0.0, -1.2, -0.9), stiff=0.12, slow=0.80, most=40.0),
           Spring("fog3", (0.0, -0.8, -1.5), stiff=0.10, slow=0.82, most=45.0),
           Spring("swab", (0.0, -2.2, 0.0), stiff=0.12, slow=0.80, most=75.0, hangs=0.85)]
MIDDLE = np.array([0.0, 7.0, 0.0])
FLOAT = 0.7                             # how far over its modelled place it bobs

# hands and mop are given in its own space, before `all` and `tumble`
STAND = Pose(all=(0, FLOAT, 0), tumble=(0, 0, 0), turn=(4, 0, 0), back=(14, 0, 0), head=(12, 0, -5),
             mop=(-3.3, 7.3, 1.9), way=(0.06, 1.0, 0.16), hand=(2.9, 5.7, 1.0), grip=0, along=-3.0,
             poleL=(1.0, -0.2, -0.8), poleR=(-1.0, -0.4, -0.6), legs=0, tail=0, pail=0, apart=0, thin=0)
# leaning on the mop, its head down on its hands
LEANS = STAND.but(all=(0, FLOAT - 0.6, 0.0), turn=(10, 0, 0), back=(26, 0, 4), head=(28, 0, -16),
                  mop=(-0.5, 8.0, 3.7), way=(0.02, 1.0, -0.14), grip=1, along=-1.3, legs=-8,
                  poleL=(1.0, -0.6, -0.2), poleR=(-1.0, -0.6, -0.2))
# one long swab of the air
REACH = STAND.but(turn=(12, 24, 0), back=(20, 14, 0), head=(16, -10, -5), mop=(-2.6, 7.6, 2.6),
                  way=(-0.75, 0.05, 0.66), grip=1, along=-2.7)
DRAWN = REACH.but(turn=(12, -22, 0), back=(20, -14, 0), head=(18, 12, 4), mop=(-1.2, 7.2, 3.0),
                  way=(0.80, -0.04, 0.60))
# come: over the rail
BELOW = STAND.but(all=(0, -19.0, -2.5), back=(4, 0, 0), head=(-22, 0, 0), hand=(2.4, 14.6, 1.6), grip=0,
                  mop=(-3.0, 8.0, 1.5), way=(0, 1, 0.1))
GRABS = BELOW.but(all=(0, -9.0, -2.5), hand=(2.6, 15.0, 2.0))
SLAPS = BELOW.but(all=(0, -8.0, -2.5), hand=(2.6, 14.0, 2.4), mop=(-2.6, 13.4, 2.6), way=(0.3, 0.55, 0.78))
HEAVES = STAND.but(all=(0, -2.6, -2.0), turn=(30, 0, -14), back=(26, 0, -8), head=(-14, 0, 10),
                   hand=(3.0, 8.6, 2.6), mop=(-3.0, 8.4, 3.0), way=(0.5, 0.4, 0.76), legs=-30, tail=26)
OVER = STAND.but(all=(0, 2.6, -0.3), turn=(16, 0, 8), back=(12, 0, 4), head=(0, 0, -10), legs=34, tail=-30,
                 mop=(-3.5, 8.0, 1.6), hand=(3.8, 8.6, 1.0))
# a salute: the hand to the edge of the cap
SALUTES = STAND.but(all=(0, FLOAT + 0.3, 0), turn=(-2, 0, 0), back=(-2, 0, 0), head=(-6, 0, 0),
                    hand=(2.0, 12.3, 2.5), poleL=(1.0, 0.0, -0.1), mop=(-2.7, 7.3, 1.9), way=(0, 1, 0.02))
# the swing
WINDS = STAND.but(all=(0, FLOAT + 0.7, -0.8), turn=(-8, -48, 0), back=(-6, -26, 0), head=(2, 52, -4),
                  mop=(-3.0, 10.6, -0.6), way=(-0.35, 0.55, -0.76), grip=1, along=-2.4, legs=14, tail=-10)
FLINGS = STAND.but(all=(0, FLOAT - 0.4, 0.8), turn=(22, 30, 0), back=(30, 18, 0), head=(-8, -32, 0),
                   mop=(-0.4, 7.6, 3.6), way=(0.30, -0.12, 0.95), grip=1, along=-2.6, legs=-18, tail=22)
CARRIES = FLINGS.but(turn=(18, 48, 0), back=(26, 24, 0), head=(-4, -50, 6), mop=(1.2, 6.6, 2.8),
                     way=(0.92, -0.30, 0.24))
# the bucket over its head
HIDES = STAND.but(all=(0, FLOAT - 1.2, -0.4), turn=(12, 0, 0), back=(24, 0, 0), head=(12, 0, 0), pail=1,
                  hand=(2.0, 12.6, 1.7), poleL=(1.0, 0.2, 0.2), mop=(-1.8, 6.6, 2.6), way=(0.35, 1.0, 0.1))
REELS = STAND.but(all=(0, FLOAT + 0.5, -2.2), turn=(-20, 8, 8), back=(-16, 0, 6), head=(-24, 16, 14),
                  mop=(-4.6, 8.6, 0.6), way=(-0.55, 0.8, -0.2), hand=(4.6, 8.8, 0.4), legs=30, tail=-22)
BURST = REELS.but(apart=1.0, all=(0, FLOAT + 0.8, -2.4), turn=(0, 0, 0), back=(14, 0, 0), head=(16, 0, -12),
                  mop=(-4.2, 8.0, 0.8), way=(-0.25, 0.96, 0.1), legs=0, tail=0)
SWAYS = STAND.but(all=(4.6, FLOAT + 0.8, -1.0), turn=(8, 0, -30), back=(10, 0, -14), head=(8, 0, 24),
                  mop=(-4.0, 8.4, 1.6), way=(-0.5, 0.86, 0.1), hand=(4.2, 9.2, 0.8), tail=10, legs=10)
# its end: it looks at its mop, salutes, and thins away
LOOKS = STAND.but(back=(12, -8, 0), head=(16, -30, -8), mop=(-1.9, 8.2, 2.9), way=(0.05, 1.0, 0.0),
                  grip=0)
UP = SALUTES.but(head=(-10, 0, 4), mop=(-2.7, 7.3, 1.9))
GONE = UP.but(all=(0, FLOAT + 1.2, 0), thin=1.0, tail=6)


def bobbing(deep=1.0, beats=2):
    def life(v, turn, frame):
        a = turn * beats
        v["all"] = v["all"] + (0.14 * deep * math.sin(turn), 0.32 * deep * math.sin(a), 0)
        v["back"] = v["back"] + (-2.0 * deep * math.sin(a - 0.6), 0, 0)
        v["head"] = v["head"] + (4.0 * deep * math.sin(a - 1.2), 0, 2.0 * deep * math.sin(turn))
        v["legs"] = v["legs"] + 6 * deep * math.sin(a - 1.0)
        v["mop"] = v["mop"] + (0, 0.18 * deep * math.sin(a - 0.9), 0)
    return life


def dozing(v, turn, frame):
    """Its head sinks, and comes up with a start."""
    bobbing(0.7, 1)(v, turn, frame)
    sink = min(max((frame - 24) / 34, 0.0), 1.0) * (frame < 60)
    jerk = math.sin(min(max((frame - 60) / 14, 0.0), 1.0) * math.pi)
    v["head"] = v["head"] + (14 * sink - 16 * jerk, 0, 0)
    v["all"] = v["all"] + (0, -0.35 * sink, 0)


MOTIONS = {
    "stand": Motion([(0, STAND), (40, STAND), (52, REACH), (64, DRAWN), (74, REACH.but(way=(-0.4, 0.3, 0.86))),
                     (96, STAND)], loop=True, life=bobbing()),
    "tired": Motion([(0, LEANS), (96, LEANS)], loop=True, life=dozing),
    "come": Motion([(0, BELOW), (9, GRABS, "soft"), (15, GRABS), (22, SLAPS, "fast"), (30, SLAPS), (42, HEAVES),
                    (50, OVER, "soft"), (56, STAND.plus(all=(0, -0.7, 0))), (62, SALUTES), (72, SALUTES),
                    (84, STAND)], life=bobbing(0.4, 4)),
    "swing": Motion([(0, STAND), (13, WINDS), (18, WINDS.plus(back=(-4, -4, 0))), (23, FLINGS, "fast"),
                     (28, CARRIES, "soft"), (36, CARRIES), (56, STAND)], life=bobbing(0.3, 2)),
    "guard": Motion([(0, HIDES), (56, HIDES)], loop=True, life=bobbing(0.35, 3)),
    "hit": Motion([(0, STAND), (4, REELS, "soft"), (10, REELS), (28, STAND)], life=bobbing(0.3, 2)),
    "great hit": Motion([(0, STAND), (5, REELS, "soft"), (12, BURST, "soft"), (28, BURST.plus(all=(0, 0.6, 0))),
                         (38, REELS, "fast"), (56, STAND)], life=bobbing(0.3, 2)),
    "dodge": Motion([(0, STAND), (7, SWAYS, "soft"), (13, SWAYS), (28, STAND)], life=bobbing(0.3, 2)),
    "fall": Motion([(0, STAND), (6, REELS, "soft"), (18, LOOKS), (30, LOOKS.plus(head=(6, 0, 0))), (40, UP),
                    (48, UP), (72, GONE)], life=bobbing(0.3, 3)),
}
FINE = (0.06, 200.0, 0.012)


def stance(rig, v):
    """(turns, moved, sizes) of the rig's joints for the values of a pose."""
    whole = turned(*v["tumble"])
    hips = turned(*v["turn"])
    moved = {"base": v["all"] + MIDDLE - whole @ MIDDLE}
    turns = {"base": whole, "hips": hips, "chest": turned(*v["back"])}
    world = rig.world({**turns, "base": np.eye(3)}, {})
    chest = world["chest"][0]
    look = chest.T @ turned(*v["head"])
    turns["neck"] = part_of(look, 0.35)
    turns["head"] = turns["neck"].T @ look
    way = unit(v["way"])
    lean = unit(np.cross((0.0, 1.0, 0.0), way)) if abs(way[1]) < 0.999 else np.array([1.0, 0.0, 0.0])
    angle = math.acos(max(min(float(way[1]), 1.0), -1.0))
    k = np.array([[0, -lean[2], lean[1]], [lean[2], 0, -lean[0]], [-lean[1], lean[0], 0]])
    turns["mop"] = np.eye(3) + math.sin(angle) * k + (1 - math.cos(angle)) * k @ k
    moved["mop"] = v["mop"] - GRIP
    grip = float(v["grip"])
    for s, side in (("L", 1), ("R", -1)):
        flip = np.array((side, 1, 1))
        # a hand's middle is about one unit beyond its wrist: the wrist is that far short of the shaft
        goal = v["mop"] + (0.45 * side, 0.55, -0.75)
        if side > 0:
            goal = v["hand"] * (1 - grip) + (v["mop"] + way * float(v["along"]) + (0.75, 0.3, -0.5)) * grip
        arm, fore, _ = limb_turns(world["arm" + s][1], goal, v["pole" + s],
                                  (SHOULDER * flip, ELBOW * flip, WRIST * flip))
        turns["arm" + s] = chest.T @ arm
        turns["fore" + s] = arm.T @ fore
        legs = float(v["legs"])
        turns["thigh" + s] = turned(-legs - 4 * side * math.sin(math.radians(legs)) - 4, 0, -3 * side)
        turns["shin" + s] = turned(0.7 * abs(legs) + 8, 0, 0)
    turns["fog1"] = turned(float(v["tail"]), 0, 0)
    # the bucket: with its hips at the belt, or turned over on top of its head
    pail = float(v["pail"])
    at_belt = world["hips"][1] + world["hips"][0] @ (PAIL - rig.at["hips"])
    head_at, head_turn = world["neck"][1], turned(*v["head"])
    on_head = head_at + head_turn @ np.array((0.0, 1.75, 0.75))     # its rim, down over the cap
    arc = np.array((1.2, 2.4, 1.6)) * math.sin(math.pi * pail)
    moved["pail"] = at_belt * (1 - pail) + on_head * pail + arc - PAIL
    turns["pail"] = turned(0, 0, 180 * pail) if pail < 0.999 else head_turn @ turned(0, 0, 180)
    apart, thin = float(v["apart"]), float(v["thin"])
    sizes = {"pail": 1.0 + 1.25 * pail}                  # it has to go over a head
    # the cap goes with the head; when there is no head it hangs there, or falls
    world = rig.world({**turns, "base": np.eye(3)}, {})
    head_r, head_at = world["head"]
    drop = thin ** 3
    moved["cap"] = head_at - rig.at["cap"] + apart * np.array((0.0, -0.7, 0.2)) - drop * np.array((0.0, 11.0, -0.6))
    turns["cap"] = turned(-8 * apart - 22 * drop, 0, -10 * apart + 14 * drop) @ head_r
    sizes["puff"] = max(apart, 0.004)
    if apart > 0.001 or thin > 0.001:
        gone = max(apart, thin ** 1.5)
        narrow = max(1.0 - gone, 0.02) * (1.0 - 0.55 * thin)
        sizes["hips"] = np.array((narrow, max(1.0 - gone, 0.02) * (1 + 0.35 * thin), narrow))
        moved["mop"] = moved["mop"] - drop * np.array((0.0, 5.0, 0.0))
        turns["mop"] = turned(0, 0, 70 * drop) @ turns["mop"]
        moved["pail"] = moved["pail"] + apart * np.array((0.6, -0.8, 0.2)) - drop * np.array((0.0, 5.0, 0.0))
    return turns, moved, sizes


PLAYER = Player(MOTIONS, stance, SPRINGS)
play, world_of, where = PLAYER.play, PLAYER.world_of, PLAYER.where
