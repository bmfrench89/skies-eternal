"""How Mother Hush moves: she floats, slowly and very still, a finger at her lips, and everything she wears drifts
after her as if it were under water.

She faces +z, where the party is, and her left is +x; the staff is in her right hand, on -x. people.py says what the
values of a pose are; hers besides those:

- `hush` 1 the finger at her lips: where her left hand is is then worked out from where her head is
- `two` 1 her left hand on the staff above her right one
- `lhand`: the left hand, 0 open, 1 a fist, 2 the first finger up
- `part`: how far the veil is drawn open; `spread`: how far her dress lies out; `open`: how far the rings stand out
- `spin`: how many degrees the astrolabe's rings have turned (more than the turning they do by themselves), `needle`
  the same of the compass needle
- `mouth` and `smile` 1: they are there; `shrink`: how much of her body is gone into her dress
- `free` 1 the veil is by itself, its crown at the height `veilh`, and `pool` how flat it lies
- `gone` 1 she is not there at all
"""

import math

import numpy as np

from hush_body import AHEAD, BIG, CHAINS, GRIP, HAND, OUT, TIP_AT, TUBE, joints
from hush_shape import FRAME, HANDLE, LIPS
from people import People, turned, unit      # noqa: I001  (it finds the folder of the next)
from bones import Motion, Pose, Spring, about, hand_at_rest, part_of

SPRINGS = [Spring("lantern", (0.0, -3.0, 0.0), stiff=0.09, slow=0.83, most=60.0, hangs=0.95),
           Spring("compass", (0.0, -2.0, 0.0), stiff=0.10, slow=0.80, most=26.0, hangs=0.6),
           Spring("hangL", (0.0, -3.0, -0.4), stiff=0.08, slow=0.83, most=70.0, hangs=0.9),
           Spring("hangR", (0.0, -3.0, -0.4), stiff=0.08, slow=0.83, most=70.0, hangs=0.9)]
for _name, _links in (("vfl", 1), ("vl", 2), ("vb", 2), ("vr", 2), ("vfr", 1)):
    for _k in range(_links):
        SPRINGS.append(Spring(f"{_name}{_k + 1}", (0.0, -2.6, 0.0), stiff=0.085 - 0.012 * _k, slow=0.83,
                              most=20.0 + 8 * _k, hangs=0.25))
for _c in range(CHAINS):
    for _k, _long in enumerate((6.0, 7.0, 6.5)):
        SPRINGS.append(Spring(f"sk{_c}{_k + 1}", (0.0, -_long, 0.0), stiff=0.085 - 0.014 * _k, slow=0.84,
                              most=13.0 + 5 * _k))

STAND = Pose(all=(0, 0, 0), tumble=(0, 0, 0), hips=(0.2, 0.0, 0.0), turn=(0, 8, 0), back=(2, -4, 0), head=(8, -6, 2),
             handR=(-7.8, 24.0, 3.0), poleR=(-1.0, -0.4, -0.7), aimR=(0.35, 0.05, 1.0), upR=(-0.05, 1.0, 0.02),
             handL=(8.0, 21.0, 1.0), poleL=(0.9, -1.0, 0.1), palm=(-1.0, 0.0, 0.1), bend=(0.0, -0.5, 0.3),
             footL=(0, 0, 0), footR=(0, 0, 0), toeL=(0, 0, 0), toeR=(0, 0, 0), loose=0,
             hush=1, two=0, lhand=2, part=0, spread=0, open=0, spin=0, needle=0, mouth=0, smile=0, shrink=0, free=0,
             veilh=34.2, pool=0, gone=0)
TIRED = STAND.but(hips=(0.4, -2.4, 0.4), turn=(10, 6, 2), back=(20, -4, 4), head=(20, -10, 9),
                  handR=(-6.2, 22.0, 6.6), poleR=(-1.0, 0.0, -0.6), upR=(0.08, 1.0, -0.20), aimR=(0.35, 0.2, 1.0))

# --- three stars ----------------------------------------------------------------------------------
GATHERS = STAND.but(hips=(0.1, 0.9, -0.6), turn=(-4, -10, 0), back=(-9, -12, 0), head=(-8, 6, 0),
                    handR=(-7.6, 30.5, 2.0), poleR=(-1.0, -0.5, -0.4), aimR=(0.3, 0.55, 1.0), upR=(-0.06, 1.0, -0.36))
TIPS = STAND.but(hips=(0.0, -0.4, 1.2), turn=(5, 8, 0), back=(12, 8, 0), head=(2, 2, -3),
                 handR=(-6.4, 29.0, 6.6), poleR=(-1.0, -0.7, 0.1), aimR=(0.25, -0.45, 1.0), upR=(0.05, 0.62, 0.78),
                 spin=540)

# --- not a word -----------------------------------------------------------------------------------
LEANS = STAND.but(hips=(0.0, -1.2, 2.8), turn=(11, 2, 0), back=(25, -2, 0), head=(-18, -2, -5),
                  handR=(-8.6, 23.0, 1.4), upR=(-0.10, 1.0, -0.16), spin=190, needle=150)
SNAPS = LEANS.plus(head=(6, 0, 0), back=(2, 0, 0))

# --- quiet mending --------------------------------------------------------------------------------
MENDS = STAND.but(hips=(0.0, -0.5, 0.0), turn=(0, 0, 0), back=(9, 0, 0), head=(27, 0, 0), hush=0, two=1, lhand=1,
                  handR=(-2.4, 23.2, 6.6), poleR=(-1.0, -0.6, -0.3), aimR=(1.0, 0.05, 0.4), upR=(0.0, 1.0, 0.02),
                  poleL=(1.0, -0.7, -0.2))

# --- dead reckoning -------------------------------------------------------------------------------
BOWS = STAND.but(hips=(0.0, -2.2, 0.0), back=(14, -4, 0), head=(20, -4, 0), handR=(-5.4, 22.4, 6.4),
                 upR=(0.02, 1.0, 0.10))
LIFTS = STAND.but(hips=(0.0, 2.6, -0.4), turn=(-3, 6, 0), back=(-11, -4, 0), head=(-19, -4, 2),
                  handR=(-7.4, 36.6, 3.2), poleR=(-1.0, -0.4, -0.3), aimR=(0.2, 0.55, 1.0), upR=(-0.10, 1.0, -0.26),
                  open=1, spin=720)
BRINGS = STAND.but(hips=(0.0, -1.8, 1.0), turn=(6, 4, 0), back=(14, 0, 0), head=(6, -4, 0),
                   handR=(-7.2, 25.0, 6.8), aimR=(0.3, -0.35, 1.0), upR=(0.0, 0.88, 0.48), open=1, spin=1080)

# --- struck, on guard, and at her end -------------------------------------------------------------
GUARDED = STAND.but(hips=(0.0, -1.6, -1.0), turn=(8, 0, 0), back=(10, -8, 0), head=(16, -8, 0),
                    handR=(-3.6, 26.0, 8.0), poleR=(-1.0, -0.8, 0.0), aimR=(1.0, 0.0, 0.3), upR=(-0.12, 1.0, 0.05))
REELED = STAND.but(hips=(0.4, 0.2, -2.4), turn=(-10, 12, 4), back=(-18, 10, 6), head=(-16, 14, 9), hush=0, lhand=0,
                   handL=(10.4, 27.0, 3.6), palm=(-0.2, 0.0, 1.0), bend=(0.2, 0.6, 0.0),
                   handR=(-9.6, 26.0, 2.6), upR=(-0.26, 1.0, -0.20))
SPUN = REELED.but(all=(0, 1.2, -3.4), hips=(1.0, 0.0, -3.0), turn=(-12, 36, 10), back=(-22, 24, 10),
                  head=(-18, 34, 14), handL=(9.4, 31.0, -3.0), handR=(-8.0, 29.0, 6.0), upR=(-0.45, 1.0, 0.12))
SWERVED = STAND.but(all=(9.0, 1.6, -2.4), turn=(6, -18, -14), back=(4, -10, -10), head=(8, 4, 6))

COMES = STAND.but(all=(0, 0.0, -24.0), head=(16, -6, 0), hush=0, lhand=0, handL=(6.6, 22.0, 2.6),
                  palm=(-1.0, 0.0, 0.0), bend=(0.0, -0.8, 0.3))
DRIFTS = COMES.but(all=(0, 0.5, 0.0), back=(8, -4, 0))
PARTS = STAND.but(head=(-2, -2, -2), back=(-2, -6, 0), hush=0, lhand=0, part=1, handL=(5.0, 35.0, 3.8),
                  poleL=(1.0, -0.9, 0.0), palm=(-0.8, 0.0, 0.5), bend=(-0.3, 1.0, 0.1))

# her end: she takes the finger from her lips, would speak, thinks better of it, smiles, and is gone
LOOKS = TIRED.but(hips=(0.3, -0.8, 0.4), back=(6, -2, 0), head=(2, 0, 0), hush=1, spin=130, needle=130)
LOWERS = LOOKS.but(hush=0, lhand=0, head=(-4, 0, 0), handL=(7.4, 23.0, 5.0), palm=(-0.6, 0.5, 0.2),
                   bend=(-0.3, -0.5, 0.8))
SPEAKS = LOWERS.but(hips=(0.2, -0.4, 1.0), back=(8, -2, 0), head=(-12, 0, -3), handL=(7.6, 26.0, 7.0),
                    palm=(-0.3, 0.9, 0.2), bend=(-0.2, -0.2, 0.9))
QUIET = SPEAKS.but(back=(5, -2, 0), head=(-4, 0, 0), handL=(6.8, 23.0, 5.2))
SMILES = QUIET.but(head=(2, 0, -13), back=(2, -2, 0))
SUNK = SMILES.but(hips=(0.0, -23.2, 0.0), turn=(0, 8, 0), back=(10, 0, 0), head=(20, 0, -8), spread=1, shrink=1)

STARS_AT, LANDS_AT = (30, 39, 48), 12            # when the stars leave her staff, and how long they fly
CLOSES_AT, SNAPS_AT = 46, 68                     # the ring round the one she means, and when it shuts
MEETS = np.array([0.0, 13.0, 80.0])              # the head of one of the party, whom she faces
LIFTED_AT, BEAMS_AT = 34, 80
APPEARS_AT, OPENS_AT = 24, 78
STOPS_AT, LIPS_AT, SINKS_AT = 14, 44, 90

MOTIONS = {
    "stand": Motion([(0, STAND), (120, STAND)], loop=True),
    "tired": Motion([(0, TIRED), (64, TIRED)], loop=True),
    "come": Motion([(0, COMES.but(gone=1)), (APPEARS_AT - 1, COMES.but(gone=1)), (APPEARS_AT, COMES, "even"),
                    (64, DRIFTS, "soft"), (76, PARTS), (92, PARTS.plus(head=(4, 0, 0))),
                    (104, STAND.but(part=0.2)), (114, STAND)]),
    "stars": Motion([(0, STAND), (16, GATHERS), (22, GATHERS.plus(handR=(0, 0.6, -0.3))), (STARS_AT[0], TIPS),
                     (STARS_AT[0] + 4, TIPS.plus(handR=(0, 0.6, -0.5))), (STARS_AT[1], TIPS.plus(spin=(120))),
                     (STARS_AT[1] + 4, TIPS.plus(handR=(0, 0.6, -0.5), spin=(160))),
                     (STARS_AT[2], TIPS.plus(spin=(240))), (56, TIPS.plus(head=(3, 0, 0), spin=(280))),
                     (72, STAND.but(spin=720))]),
    "word": Motion([(0, STAND), (36, LEANS), (SNAPS_AT - 2, LEANS), (SNAPS_AT, SNAPS, "fast"),
                    (76, SNAPS), (95, STAND.but(spin=360, needle=360))]),
    "mending": Motion([(0, STAND), (16, MENDS), (30, MENDS.plus(head=(4, 0, 0), spin=(360))),
                       (58, MENDS.plus(head=(6, 0, 0), spin=(1440))), (80, STAND.but(spin=1800))]),
    "reckoning": Motion([(0, STAND), (15, BOWS), (LIFTED_AT, LIFTS, "soft"),
                         (70, LIFTS.plus(hips=(0, 0.8, 0), spin=(900))), (74, LIFTS.plus(handR=(0, 1.2, -0.8),
                                                                                           spin=(980))),
                         (BEAMS_AT, BRINGS.plus(spin=(720)), "fast"), (92, BRINGS.plus(spin=(900))),
                         (112, STAND.but(spin=2160))]),
    "guard": Motion([(0, GUARDED), (60, GUARDED)], loop=True),
    "hit": Motion([(0, STAND), (6, REELED, "soft"), (12, REELED), (30, STAND)]),
    "great hit": Motion([(0, STAND), (7, SPUN, "soft"), (18, SPUN), (46, STAND)]),
    "dodge": Motion([(0, STAND), (9, SWERVED, "soft"), (17, SWERVED), (34, STAND)]),
    "fall": Motion([(0, TIRED), (STOPS_AT, LOOKS, "soft"), (24, LOOKS), (38, LOWERS), (LIPS_AT, SPEAKS),
                    (54, SPEAKS.plus(head=(-2, 0, 0), mouth=1)), (58, QUIET.but(mouth=1, head=(-6, 0, 0))),
                    (63, QUIET.plus(head=(2, 17, 0))), (68, QUIET.plus(head=(3, -16, 0))),
                    (73, QUIET.plus(head=(4, 9, 0))), (78, SMILES.but(smile=1)), (SINKS_AT, SMILES.but(smile=1)),
                    (98, SMILES.but(smile=1, hips=(0, -3.0, 0), spread=0.2, shrink=0.1, free=1, veilh=31.5)),
                    (110, SUNK.but(smile=1, free=1, veilh=25.0, hips=(0, -13.0, 0), spread=0.6)),
                    (118, SUNK.but(smile=1, free=1, veilh=21.0, pool=0.15, hips=(0, -20.0, 0), spread=0.9)),
                    (126, SUNK.but(free=1, veilh=12.0, pool=0.45)),
                    (138, SUNK.but(free=1, veilh=2.2, pool=1), "soft"), (160, SUNK.but(free=1, veilh=2.0, pool=1))]),
}
FINE = (0.05, 150.0, 0.01)
ALONE = ("word", "fall")        # in these the rings and the needle turn only as the poses say, and can stop


def alive(name, motion):
    """In every motion she floats, breathes and sways, and the rings and the needle turn."""
    rounds = max(1, round((motion.frames - 1) / 120))
    bob = 1.5 if name == "tired" else 1.0

    def life(v, turn, frame):
        deep = turn * max(1, round((motion.frames - 1) / 60))
        if name not in ALONE:
            v["spin"] = v["spin"] + math.degrees(turn) * rounds
            v["needle"] = v["needle"] + math.degrees(turn) * rounds
        if motion.loop:
            v["hips"] = v["hips"] + (0.35 * math.sin(turn), 0.55 * bob * math.sin(deep), 0.0)
            v["back"] = v["back"] + (-1.6 * bob * math.sin(deep - 0.4), 0, 1.4 * math.sin(turn))
            v["head"] = v["head"] + (1.4 * math.sin(deep - 1.0), 3.5 * math.sin(turn - 0.7), 0)
            v["handR"] = v["handR"] + (0, 0.35 * math.sin(deep - 0.9), 0)
    motion.life = life


for _name, _motion in MOTIONS.items():
    alive(_name, _motion)

REST_L = hand_at_rest(FRAME.elbow, FRAME.wrist, 1)


def hand_turn(y, palm):
    """How a left hand stands whose fingers go along y and whose palm looks as near `palm` as it can."""
    y = unit(y)
    z = -unit(np.asarray(palm, float) - y * (np.asarray(palm, float) @ y))
    return np.column_stack([np.cross(y, z), y, z])


def at_lips(rig, world):
    """(where her left wrist is, how the hand stands) with the finger laid on her lips."""
    r, p = world["head"]
    stands = r @ hand_turn((-0.06, 1.0, -0.04), (-1.0, 0.0, -0.45))
    tip = p + r @ ((LIPS + (0.10, 0.22, 0.42) - rig.at["head"]) * BIG)
    return tip - stands @ TIP_AT, stands


def on_staff(rig, world):
    """(wrist, how it stands) with the left hand on the staff above the right one."""
    r, p = world["handR"]
    grip = p + r @ (GRIP - rig.at["handR"])
    way = unit(r @ TUBE)
    y = unit(np.array((-1.0, 0.1, 0.45)) - way * (np.array((-1.0, 0.1, 0.45)) @ way))
    stands = np.column_stack([way, y, np.cross(way, y)])
    return grip + way * 3.7 - stands @ (HANDLE * HAND), stands


class Legless:
    """Her rig as people.py's stance wants it: it asks where the thighs are, and she has none."""

    def __init__(self, rig):
        self.rig, self.at = rig, rig.at

    def world(self, *a):
        out = self.rig.world(*a)
        for s in ("L", "R"):
            out["thigh" + s] = out["pelvis"]
        return out


def stance(rig, v):
    turns, moved, sizes = FRAME.stance(Legless(rig), v)
    world = rig.world(turns, moved)
    for weight, goal in ((float(v["two"]), on_staff), (float(v["hush"]), at_lips)):
        if weight <= 0.001:
            continue
        weight = min(weight, 1.0)
        wrist, stands = goal(rig, world)
        now = world["handL"][0] @ REST_L
        now_at = world["handL"][1]
        # it goes out before her on the way, so as not to pass through her veil
        arc = np.array((1.2, -0.6, 2.6)) * math.sin(math.pi * weight) * (goal is at_lips)
        aim = now_at * (1 - weight) + wrist * weight + arc
        base, place = world["base"]     # a pose's hands are in her own space, before all of her is moved
        turns, moved, sizes = FRAME.stance(Legless(rig), {**v, "handL": base.T @ (aim - place)})
        world = rig.world(turns, moved)
        hand = now @ part_of(now.T @ stands, weight)
        turns["handL"] = world["foreL"][0].T @ hand @ REST_L.T
        world = rig.world(turns, moved)
    besides(rig, v, world, turns, moved, sizes)
    return turns, moved, sizes


def besides(rig, v, world, turns, moved, sizes):
    base, place = world["base"]
    free, pool = float(np.clip(v["free"], 0, 1)), float(np.clip(v["pool"], 0, 1))
    # the veil goes with her head, her neck and her chest, or by itself
    for name, of in (("veil", "head"), ("veilmid", "neck"), ("drape", "chest")):
        r, p = world[of]
        under = FRAME.spine["head"][1] - rig.at[name][1]
        goal = np.array([0.0, float(v["veilh"]) - under * (1 - pool), -0.3 + 0.8 * pool])
        own = base.T @ r
        turns[name] = own @ part_of(own.T @ turned(0, 0, 0), free)
        moved[name] = (base.T @ (p - place)) * (1 - free) + goal * free - rig.at[name]
        wide, tall = (BIG, BIG) if name == "veil" else (1.0 + 0.04 * (name == "veilmid"), 1.0)
        wide *= 1 + 0.45 * pool * (name == "veil")
        sizes[name] = (wide, tall * (1 - 0.80 * pool), wide)
    sizes["head"] = BIG
    part = float(v["part"])
    turns["flapL"] = turned(0, 52 * part, 0)
    turns["flapR"] = turned(0, -10 * part, 0)
    spread = float(np.clip(v["spread"], 0, 1))
    for c in range(CHAINS):
        a = 2 * math.pi * c / CHAINS
        way = np.cross((0.0, -1.0, 0.0), (math.sin(a), 0.0, math.cos(a)))
        fold = 1.0 + 0.04 * math.sin(3 * c)
        ripple = 5.0 if c % 2 else -5.0       # flat on the ground it lies in folds
        for k, flat in enumerate((72.0 * fold, 9.0 + ripple, -1.0 - 2 * ripple)):
            turns[f"sk{c}{k + 1}"] = about(way, flat * spread)
        sizes[f"sk{c}1"] = (1.0, 1.0 - 0.32 * spread * fold, 1.0)
        moved[f"sk{c}1"] = np.array((0.0, 4.2 * spread, 0.0))     # it stays on the floor as her hips go under it
    out = float(v["open"])
    spin = float(v["spin"])
    turns["ring1"] = about(TUBE, spin) @ about(AHEAD, 8 + 20 * out)
    turns["ring2"] = about(OUT, -2 * spin + 25)
    turns["ring3"] = about(AHEAD, 3 * spin + 50)
    sizes["ring1"] = 1 + 0.95 * out
    sizes["ring2"] = 1 - 0.06 * out
    sizes["ring3"] = 1 - 0.10 * out
    moved["astro"] = TUBE * 4.0 * out
    turns["needle"] = about((0, 0, 1), float(v["needle"]))
    there = lambda on: 1.0 if on else 0.004      # noqa: E731
    sizes["mouth"] = there(float(v["mouth"]) > 0.5)
    sizes["smile"] = there(float(v["smile"]) > 0.5)
    hand = int(round(float(v["lhand"])))
    for k, name in enumerate(("openL", "gripL", "hushL")):
        sizes[name] = there(hand == k)
    shrink = float(np.clip(v["shrink"], 0, 1))
    if shrink > 0:                                  # she sinks into her dress and is not in it
        sizes["belly"] = max(1 - shrink, 0.004)
    if float(v["gone"]) > 0.5:
        sizes["base"] = 0.004


PLAYER = People(MOTIONS, stance, SPRINGS)
play, world_of, where = PLAYER.play, PLAYER.world_of, PLAYER.where
