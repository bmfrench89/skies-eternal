"""How the ship's crow moves: held up by slow flaps, its head never still, and very sure of itself.

Its poses, in the battle's own units (it faces +z, its left is +x): `all` moves all of it, `tumble` turns it about its
middle; `turn` is how its body leans, `head` the way it looks, `jaw` how far its beak is open, in degrees. `wingL`,
`wingR`: (fold 0 open to 1 shut, sweep back, lift up, cup, fan); `tilt` leans the wings' plane forward, so that they
lie flatter. `legs` swings them forward and `reach` thrusts them out from under it, `tail` lifts it. `beat` is
how strongly its wings beat; `loose` how far the feather it drops has fallen, 0 none.
"""

import math

import numpy as np

from crow_body import LOOSE, WINGS
from people import turned      # noqa: I001  (it finds the folder of the next)
from bones import Motion, Player, Pose, Spring

SPRINGS = [Spring("odd", (0.9, 2.6, -1.0), stiff=0.20, slow=0.80, most=40.0),
           Spring("tieL", (1.0, -1.8, 0.3), stiff=0.18, slow=0.76, most=45.0, hangs=0.3),
           Spring("tieR", (-0.8, -1.5, 0.3), stiff=0.16, slow=0.78, most=45.0, hangs=0.3),
           Spring("bell", (0.0, -0.8, 0.0), stiff=0.16, slow=0.80, most=55.0, hangs=0.85)]
MIDDLE = np.array([0.0, 4.5, 0.0])          # what it tumbles about
BEAT = 14                                   # frames for one beat of its wings
HIGH = 8.5                                  # how far over the ground its claws are when it hovers

STAND = Pose(all=(0, HIGH, 0), tumble=(0, 0, 0), turn=(4, 6, 0), head=(2, 8, -8), jaw=0, tilt=26,
             wingL=(0.04, 0, -6, 6, 0), wingR=(0.04, 0, -6, 6, 0), legs=12, reach=0, tail=0,
             beat=1.0, loose=0)
TIRED = STAND.but(all=(0, 5.0, 0), turn=(14, 4, 4), head=(20, 4, -4), jaw=16, wingL=(0.16, 4, -16, 8, -6),
                  wingR=(0.20, 4, -20, 8, -6), legs=2, tail=-14, beat=0.75)
FLYING = STAND.but(all=(0, HIGH + 0.5, 0), turn=(40, 0, 0), head=(6, 0, 0), tilt=34, legs=-55, tail=14, beat=1.25,
                   wingL=(0.03, 8, -2, 8, 0), wingR=(0.03, 8, -2, 8, 0))
# come: out of the sky
STOOPS = FLYING.but(all=(2.0, 40.0, -30.0), turn=(78, 0, 0), head=(30, 0, 0), tilt=60, beat=0.0, legs=-70,
                    wingL=(0.62, 30, 10, 0, -10), wingR=(0.62, 30, 10, 0, -10))
BRAKES = STAND.but(all=(0, HIGH + 0.8, 0.6), turn=(-30, 0, 0), head=(14, 0, 0), jaw=34, tilt=4, legs=62, reach=0.6,
                   beat=0.0, tail=30, wingL=(0.0, -20, 34, 24, 12), wingR=(0.0, -20, 34, 24, 12))
# the strike
REARS = STAND.but(all=(0, HIGH + 3.4, -3.0), turn=(-26, 0, 0), head=(14, 0, 0), jaw=28, tilt=8, legs=20, beat=0.0,
                  tail=24, wingL=(0.0, 10, 52, -4, 12), wingR=(0.0, 10, 52, -4, 12))
RAKES = STAND.but(all=(0, HIGH - 2.0, 4.0), turn=(-14, 0, 0), head=(34, 0, 0), jaw=42, tilt=48, legs=86, reach=1.0,
                  beat=0.0, tail=34, wingL=(0.06, 40, 20, -10, 8), wingR=(0.06, 40, 20, -10, 8))
PECKS = RAKES.but(all=(0, HIGH - 2.5, 4.6), turn=(20, 0, 0), head=(46, 0, 0), jaw=0, legs=60, reach=0.7,
                  wingL=(0.04, 24, -30, 16, 4), wingR=(0.04, 24, -30, 16, 4))
# on guard, struck, and its end
GUARDED = STAND.but(all=(0, HIGH - 0.6, -0.8), turn=(12, 0, 0), head=(22, 0, 0), tilt=-8, legs=30, beat=0.3,
                    wingL=(0.28, -52, -6, 50, 0), wingR=(0.28, -52, -6, 50, 0))
REELED = STAND.but(all=(0, HIGH + 0.8, -3.2), turn=(-34, 10, 12), head=(-24, 22, 18), jaw=40, legs=50, tail=28,
                   wingL=(0.08, 6, 36, 10, 14), wingR=(0.22, 20, -26, 0, 10))
TUMBLED = REELED.but(all=(0, HIGH + 1.6, -4.5), tumble=(-180, 30, 0))
SWERVED = STAND.but(all=(6.5, HIGH + 2.4, -1.5), turn=(6, -18, -34), head=(4, 0, 16), wingL=(0.06, 8, 36, 4, 6),
                    wingR=(0.34, 20, -12, 10, 0))
SAGS = REELED.but(all=(0, HIGH - 2.0, -2.0), turn=(10, 0, -16), head=(34, 14, -18), jaw=20, beat=0.0, legs=30,
                  wingL=(0.14, 0, 46, 0, 10), wingR=(0.14, 0, 40, 0, 10))
DROPS = SAGS.but(all=(0, 2.0, -1.0), tumble=(150, 40, 10), wingL=(0.10, -10, 56, -10, 12),
                 wingR=(0.30, 10, 30, 0, 8))
LIES = SAGS.but(all=(0, -0.6, -0.4), tumble=(0, 0, 0), turn=(46, 14, 30), head=(28, 38, 40), jaw=22, tilt=50,
                legs=-40, tail=-6, wingL=(0.08, -16, -22, 0, 10), wingR=(0.44, 6, 24, 6, 0))


def alive(rise=0.7, look=1.0):
    """Its wings hold it up, and it looks about as a bird does: in jerks."""
    def life(v, turn, frame):
        a = 2 * math.pi * frame / BEAT
        on = float(v["beat"])
        for wing in ("wingL", "wingR"):
            v[wing] = v[wing] + (0.05 * on * (1 - math.cos(a)), -12 * on * math.sin(a - 0.3), 46 * on * math.sin(a),
                                 22 * on * math.cos(a - 0.4), 6 * on * math.cos(a))
        v["all"] = v["all"] + (0.35 * rise * math.sin(turn), -0.75 * rise * on * math.sin(a - 0.5)
                               + 0.4 * rise * math.sin(2 * turn), 0)
        v["tail"] = v["tail"] + 9 * on * math.sin(a - 1.2)
        v["legs"] = v["legs"] + 7 * on * math.sin(a - 1.6)
        jerk = math.tanh(5 * math.sin(2 * turn + 0.5)) * 10 + math.tanh(6 * math.sin(3 * turn)) * 7
        v["head"] = v["head"] + (look * 3 * on * math.sin(a - 0.8), look * jerk, look * 0.9 * jerk)
    return life


def cawing(life, *opens):
    """The beak snaps open and shut for a moment at each of these frames."""
    def all_of_it(v, turn, frame):
        life(v, turn, frame)
        for at in opens:
            if at <= frame < at + 8:
                v["jaw"] = v["jaw"] + 30 * math.sin((frame - at) / 8 * math.pi)
    return all_of_it


def panting(v, turn, frame):
    alive(0.9, 0.3)(v, turn, frame)
    v["jaw"] = v["jaw"] + 10 * math.sin(turn * 7)
    v["head"] = v["head"] + (3 * math.sin(turn * 7), 0, 0)
    v["loose"] = np.asarray(min(max((frame - 14) / 56, 0.0), 1.0) % 1.0)


STRIKES_AT, LIES_AT = 20, 32        # its claws rake; it lies (crow_lights.py)
# (a beat is BEAT frames, so a motion whose length is a multiple of it ends as `stand` begins)

MOTIONS = {
    "stand": Motion([(0, STAND), (84, STAND)], loop=True, life=cawing(alive(), 52)),
    "tired": Motion([(0, TIRED), (84, TIRED)], loop=True, life=panting),
    "come": Motion([(0, STOOPS), (22, BRAKES.but(all=(0, HIGH + 3.5, -2.5)), "even"), (30, BRAKES, "soft"),
                    (42, STAND.plus(all=(0, -0.8, 0))), (56, STAND)], life=cawing(alive(), 34, 44)),
    "fly": Motion([(0, FLYING), (28, FLYING)], loop=True, life=alive(0.8, 0.2)),
    "strike": Motion([(0, STAND), (11, REARS), (14, REARS), (STRIKES_AT, RAKES, "fast"), (25, PECKS, "fast"),
                      (30, PECKS.plus(head=(-12, 0, 0))), (56, STAND)], life=alive(0.4, 0.0)),
    "guard": Motion([(0, GUARDED), (56, GUARDED)], loop=True, life=alive(0.4, 0.2)),
    "hit": Motion([(0, STAND), (4, REELED, "soft"), (9, REELED), (28, STAND)], life=alive(0.5, 0.0)),
    "great hit": Motion([(0, STAND), (4, REELED, "soft"), (12, TUMBLED, "even"),
                         (20, REELED.but(tumble=(-360, 0, 0)), "even"), (42, STAND.but(tumble=(-360, 0, 0)))],
                        life=alive(0.5, 0.0)),
    "dodge": Motion([(0, STAND), (6, SWERVED, "soft"), (11, SWERVED), (28, STAND)], life=alive(0.5, 0.0)),
    "fall": Motion([(0, TIRED), (6, REELED, "soft"), (14, SAGS), (23, DROPS, "fast"),
                    (LIES_AT, LIES.but(tumble=(360, 0, 0)), "fast"),
                    (35, LIES.but(all=(0, 1.0, -0.4), tumble=(360, 0, 0))),
                    (39, LIES.but(tumble=(360, 0, 0))), (60, LIES.but(tumble=(360, 0, 0)))], life=alive(0.2, 0.0)),
}
FINE = (0.08, 220.0, 0.012)


def stance(rig, v):
    """(turns, moved, sizes) of the rig's joints for the values of a pose."""
    whole = turned(*v["tumble"])
    body = turned(*v["turn"])
    turns = {"base": whole, "body": body, "tail": turned(float(v["tail"]), 0, 0),
             "jaw": turned(float(v["jaw"]), 0, 0)}
    moved = {"base": v["all"] + MIDDLE - whole @ MIDDLE}
    head = body.T @ turned(*v["head"])
    turns["head"] = head
    legs = float(v["legs"])
    for s, side in (("L", 1), ("R", -1)):
        turns["leg" + s] = turned(-legs - 3 * side, 0, 0)
        turns["foot" + s] = turned(0.45 * legs, 0, 0)
        moved["leg" + s] = float(v["reach"]) * np.array((0.3 * side, -0.7, 1.7))
        wing = WINGS.turns(side, *map(float, v["wing" + s]))
        wing["wing1" + s] = turned(float(v["tilt"]), 0, 0) @ wing["wing1" + s]
        turns.update(wing)
    loose = float(v["loose"])
    sizes = {"loose": 1.0 if 0.0 < loose < 1.0 else 0.004}
    swing = math.sin(loose * 4 * math.pi)
    at = np.array([3.0 + 1.8 * swing, 7.0 - 6.0 * loose, -1.0 + 0.6 * loose])
    moved["loose"] = whole.T @ (at - moved["base"]) - np.array(LOOSE)
    turns["loose"] = whole.T @ turned(30 * swing, 25 * loose, 70 + 45 * swing)
    return turns, moved, sizes


PLAYER = Player(MOTIONS, stance, SPRINGS)
play, world_of, where = PLAYER.play, PLAYER.world_of, PLAYER.where
