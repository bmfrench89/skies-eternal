"""How Raikirin moves: he paws the stone, he gallops, and he rears, for his hooves are his thunder.

A pose turns him at his haunches (`turn`), his loin (`back`) and his chest (`ribs`); `neck` is shared out over the
three bones of his neck, and `look` is how his head stands, whatever his body does. A leg is five numbers, `fl`, `fr`,
`hl`, `hr`: where its hoof has gone from where it is at rest, how many degrees the bone over the hoof folds back, and
how many the hoof does. `loose` 1 is for legs that hang from him and do not stand, the fore ones and the hind ones.
`mantle` and `charge` are how much there is of the storm he wears and of the light on his horn, when his program shows
them.
"""

import math

import numpy as np

from bones import Motion, Player, Pose, Rig, Spring, limb_turns, part_of, turned
from raikirin_body import ARCS, SPARKS
from raikirin_shape import LEGS

SPRINGS = [
    Spring("mane1", (0.0, 6.0, -7.0), stiff=0.20, slow=0.76, most=32.0),
    Spring("mane2", (0.0, 5.4, -7.6), stiff=0.18, slow=0.77, most=36.0),
    Spring("mane3", (0.0, 4.6, -8.0), stiff=0.17, slow=0.78, most=40.0),
    Spring("mane4", (0.0, 4.0, -6.0), stiff=0.18, slow=0.77, most=44.0),
    Spring("beard", (0.0, -4.6, 0.6), stiff=0.20, slow=0.76, most=50.0, hangs=0.4),
    Spring("bell", (0.0, -3.0, 0.6), stiff=0.20, slow=0.80, most=60.0, hangs=0.75),
    Spring("tail1", (0.0, 3.4, -6.0), stiff=0.20, slow=0.74, most=40.0),
    Spring("tail2", (0.0, -1.6, -8.0), stiff=0.15, slow=0.78, most=50.0),
    Spring("tail3", (0.0, 1.6, -11.0), stiff=0.12, slow=0.80, most=60.0),
    Spring("cloak2", (0.0, -0.6, -9.0), stiff=0.16, slow=0.76, most=34.0),
    Spring("cloak3", (0.0, 1.0, -12.0), stiff=0.11, slow=0.80, most=52.0),
]
for _s, _x in (("L", 1.0), ("R", -1.0)):
    SPRINGS += [Spring("whisk" + _s, (4.0 * _x, -0.6, -1.6), stiff=0.20, slow=0.78, most=40.0),
                Spring("whiskb" + _s, (0.8 * _x, -5.6, -0.8), stiff=0.14, slow=0.80, most=60.0, hangs=0.3),
                Spring("flap" + _s, (1.6 * _x, -4.4, 0.0), stiff=0.22, slow=0.74, most=26.0),
                Spring("hem" + _s, (2.0 * _x, -7.0, -2.0), stiff=0.15, slow=0.78, most=34.0),
                Spring("hemb" + _s, (2.0 * _x, -7.0, -3.0), stiff=0.13, slow=0.79, most=40.0),
                Spring("firefore" + _s, (1.4 * _x, 1.6, -6.0), stiff=0.22, slow=0.74, most=36.0),
                Spring("firehind" + _s, (1.4 * _x, 1.6, -6.0), stiff=0.22, slow=0.74, most=36.0)]

DOWN = (0, 0, 0, 0, 0)          # a hoof where it is at rest
STAND = Pose(all=(0, 0, 0), tumble=(0, 0, 0), hips=(0, -0.3, 0), turn=(-1, 0, 0), back=(0, 2, 0), ribs=(0, 4, 0),
             neck=(-4, 8, 0), look=(12, 10, 0), jaw=2, ears=(0, 0), tail=(0, 0), fl=(0.2, 0, 1.2, 0, 0),
             fr=(-0.2, 0, -1.0, 0, 0), hl=(0.3, 0, -1.4, 0, 0), hr=(-0.3, 0, 1.6, 0, 0), loose=(0, 0), mantle=1,
             charge=1)
TIRED = STAND.but(hips=(0.6, -2.0, 0), turn=(6, 0, 3), back=(4, 0, 0), ribs=(6, 4, 0), neck=(40, 6, 4),
                  look=(34, 6, 8), jaw=14, ears=(-30, 16), fl=(1.2, 0, 2.2, 0, 0), fr=(-1.0, 0, -0.4, 0, 0),
                  hl=(1.0, 0, -1.8, 0, 0), hr=(-1.0, 0, 0.8, 0, 0), tail=(-24, 0))
LOW = STAND.but(hips=(0, -3.0, -2.4), turn=(8, 0, 0), back=(4, 0, 0), ribs=(4, 0, 0), neck=(26, 0, 0),
                look=(30, 0, 0),
                jaw=0, ears=(-34, 0), fl=(0.6, 0, 2.6, 0, 0), fr=(-0.6, 0, 0.4, 0, 0), hl=(0.8, 0, 0.8, 0, 0),
                hr=(-0.8, 0, -1.2, 0, 0), tail=(20, 0))
REARED = STAND.but(hips=(0, -2.6, -1.0), turn=(-46, 0, 0), back=(-6, 0, 0), ribs=(-6, 0, 0), neck=(24, 0, 0),
                   look=(6, 0, 0), jaw=20, ears=(-20, 10), fl=(0.2, 5.0, 5.2, 78, 30), fr=(-0.2, 3.0, 2.6, 104, 40),
                   hl=(0.9, 0, 2.0, 0, 0), hr=(-0.9, 0, -0.6, 0, 0), loose=(1, 0), tail=(30, 0))
GORES = LOW.but(all=(0, 0, 5.0), hips=(0, -2.2, 2.6), turn=(10, 0, 0), ribs=(6, 0, 0), neck=(48, 0, 0),
                look=(72, 0, 0), fl=(0.8, 0, 6.6, -10, 0), fr=(-0.8, 0, 2.0, 0, 0), hl=(0.8, 0, -1.4, 18, 0),
                hr=(-0.8, 0, -4.0, 22, 10))
TOSSED = STAND.but(all=(0, 0, 4.0), hips=(0, -1.8, 1.0), turn=(-6, 0, 0), ribs=(-6, 0, 0), neck=(-16, 0, 0),
                   look=(-30, 0, 0), jaw=16, ears=(-20, 0), fl=(0.6, 0, 3.4, 0, 0), fr=(-0.6, 0, 1.0, 0, 0),
                   hl=(0.8, 0, -1.0, 8, 0), hr=(-0.8, 0, -3.0, 12, 0), tail=(26, 0))
# After his horn has met someone it goes on, up and to the side; no higher than he stands, or the battle's own view of
# an attack loses his head.
HOOKED = TOSSED.but(hips=(0, -2.6, 1.6), turn=(-2, 5, 0), ribs=(0, 5, 0), neck=(12, 6, 0), look=(12, 14, -16))
CALLS = STAND.but(hips=(0, -3.0, -1.6), turn=(-7, 0, 0), back=(-4, 0, 0), ribs=(-6, 0, 0), neck=(-24, 0, 0),
                  look=(-44, 0, 0), jaw=24, ears=(-40, 10), fl=(0.8, 0, 2.4, 0, 0), fr=(-0.8, 0, 1.0, 0, 0),
                  hl=(0.9, 0, 0.8, 0, 0), hr=(-0.9, 0, -1.2, 0, 0), tail=(34, 0))
HELD = CALLS.but(neck=(-8, 0, 0), look=(-6, 0, 0), jaw=4)
AIMED = LOW.but(hips=(0, -4.2, -3.4), turn=(10, 0, 0), ribs=(2, 0, 0), neck=(30, 0, 0), look=(68, 0, 0),
                fl=(1.6, 0, 5.0, -6, 0), fr=(-1.6, 0, 3.6, -6, 0), hl=(1.4, 0, 0.6, 0, 0), hr=(-1.4, 0, -2.4, 0, 0))
THRUST = AIMED.but(all=(0, 0, 2.0), hips=(0, -2.8, 2.6), turn=(12, 0, 0), neck=(38, 0, 0), look=(78, 0, 0), jaw=16,
                   hl=(1.4, 0, -1.0, 16, 0), hr=(-1.4, 0, -4.0, 22, 8), tail=(-10, 0))
RECOILS = AIMED.but(all=(0, 0, -1.6), hips=(0, -3.6, -3.0), turn=(-3, 0, 0), ribs=(-4, 0, 0), neck=(6, 0, 0),
                    look=(24, 0, 0), jaw=12)
STAMP_L = STAND.but(hips=(0, -2.2, 1.0), turn=(2, 0, -3), back=(4, 0, 0), ribs=(6, 0, -3), neck=(26, 0, 0),
                    look=(30, 4, 0),
                    jaw=10, ears=(-30, 0), fl=(0.4, 0, 4.4, 0, 0), fr=(-0.2, 8.4, 5.6, 82, 40),
                    hl=(0.9, 0, 0.8, 0, 0), hr=(-0.9, 0, -1.6, 0, 0), tail=(26, 0))
STAMP_R = STAMP_L.but(turn=(2, 0, 3), ribs=(6, 0, 3), look=(30, -4, 0), fl=(0.4, 0, 0.6, 0, 0),
                      fr=(-0.4, 0, 4.8, 0, 0))
LIFTED = REARED.but(turn=(-30, 0, 0), neck=(20, 0, 0), look=(14, 0, 0), fl=(0.2, 3.0, 2.0, 100, 40),
                    fr=(-0.2, 7.0, 6.4, 62, 26))
GATHERED = LOW.but(hips=(0, -4.6, -1.0), turn=(4, 0, 0), back=(10, 0, 0), ribs=(8, 0, 0), neck=(30, 0, 0),
                   look=(48, 0, 0), ears=(-44, 0), tail=(-30, 0))
WRAPPED = CALLS.but(hips=(0, -1.0, 0.0), turn=(-3, 0, 0), back=(-2, 0, 0), neck=(-14, 0, 0), look=(0, 0, 0), jaw=18,
                    tail=(40, 0))
RUNS = STAND.but(hips=(0, -1.8, 0), turn=(2, 0, 0), back=(0, 0, 0), ribs=(0, 0, 0), neck=(20, 0, 0), look=(20, 0, 0),
                 jaw=8, ears=(-40, 0), tail=(14, 0))
SPREAD = RUNS.but(fl=(0.2, 6.0, 9.0, 10, 10), fr=(-0.2, 5.0, 7.0, 24, 20), hl=(0.4, 6.0, -8.0, 40, 30),
                  hr=(-0.4, 5.0, -9.6, 44, 30), loose=(1, 1), turn=(6, 0, 0), neck=(16, 0, 0))
GUARDED = LOW.but(hips=(0, -2.6, -1.0), neck=(34, 0, 0), look=(58, 0, 0), ribs=(0, 0, 0))
REELED = STAND.but(hips=(0.4, -3.0, -1.6), turn=(-6, 8, 5), back=(-4, 6, 0), ribs=(-6, 8, 4), neck=(-20, 18, 10),
                   look=(-26, 34, 16), jaw=26, ears=(-40, 20), fl=(1.0, 0, 1.4, 0, 0), fr=(0.6, 4.6, 2.2, 60, 30),
                   hl=(1.0, 0, 0.4, 0, 0), hr=(-1.0, 0, -2.6, 0, 0), tail=(20, 20))
SPUN = REELED.but(all=(0, 0.6, -3.0), hips=(1.4, -2.4, -3.4), turn=(-28, 22, 12), back=(-8, 10, 0), ribs=(-8, 12, 6),
                  neck=(-24, 30, 16), look=(-40, 62, 26), jaw=34, fl=(0.6, 5.0, 3.0, 70, 30),
                  fr=(-0.4, 6.0, 4.2, 60, 20), loose=(1, 0), hl=(1.6, 0, 1.6, 0, 0), hr=(-0.6, 0, -2.0, 0, 0))
LEAPT = SPREAD.but(all=(11.0, 8.0, -3.0), turn=(-4, -24, -12), back=(0, -6, 0), ribs=(0, -8, 0), neck=(8, 16, 0),
                   look=(10, 22, 0), fl=(0.2, 6.0, 4.0, 70, 30), fr=(-0.2, 5.0, 3.0, 84, 34),
                   hl=(0.4, 5.0, -4.0, 30, 20), hr=(-0.4, 4.0, -5.6, 34, 20))
CRIES = REARED.but(turn=(-40, 6, 6), neck=(-6, 8, 6), look=(-46, 14, 10), jaw=34, ears=(-40, 24), tail=(46, 0))
KNEELS = STAND.but(hips=(0, -4.4, -1.0), turn=(24, 0, 2), back=(4, 0, 0), ribs=(4, 0, 0), neck=(18, 0, 4),
                   look=(30, 0, 8), jaw=16, ears=(-40, 24), fl=(0.8, -1.2, 0.4, 88, 40), fr=(-0.8, -1.2, 0.8, 88, 40),
                   hl=(1.2, 0, 2.2, 0, 0), hr=(-1.2, 0, 0.6, 0, 0), tail=(-20, 0), mantle=0.4, charge=0)
LIES = KNEELS.but(hips=(1.0, -14.2, 0.0), turn=(0, 0, 6), back=(0, 10, 0), ribs=(0, 10, 0), neck=(26, 24, 6),
                  look=(20, 50, 6), jaw=4, fl=(1.8, -1.5, 0.4, 92, 60), fr=(-1.8, -1.5, 0.0, 92, 60),
                  hl=(2.2, -1.5, 3.4, -86, -60), hr=(-1.8, -1.5, 3.8, -86, -60), tail=(-46, 20), mantle=0)
BOWED = LIES.but(neck=(62, 30, 10), look=(56, 60, 14), jaw=0)


def eased(frame, first, last, rise=6, fall=6):
    return min(max((frame - first) / rise, 0), 1) * min(max((last - frame) / fall, 0), 1)


def breathing(deep, looks=1.0, paws=0.0):
    """His breath, his tail, an ear that turns; and once in a round he paws the stone, twice."""
    def life(v, turn, frame):
        b = math.sin(3 * turn)
        v["hips"] = v["hips"] + (0.20 * deep * math.sin(turn), 0.20 * deep * b, 0)
        v["ribs"] = v["ribs"] + (-1.0 * deep * b, 0, 0)
        v["neck"] = v["neck"] + (1.6 * deep * math.sin(3 * turn - 0.7), 4 * looks * math.sin(turn), 0)
        jerk = math.tanh(4 * math.sin(turn + 0.5)) * 9 + math.tanh(4 * math.sin(2 * turn + 1.7)) * 4
        v["look"] = v["look"] + (1.4 * deep * math.sin(3 * turn - 1.1), looks * jerk, 1.5 * looks * math.sin(turn))
        v["ears"] = v["ears"] + (10 * looks * max(math.sin(4 * turn + 1.0), 0) ** 6, 0)
        v["tail"] = v["tail"] + (5 * math.sin(2 * turn), 13 * math.sin(2 * turn + 0.6))
        if paws:
            u = (turn / (2 * math.pi) - 0.56) / 0.26
            if 0 < u < 1:
                on, a = math.sin(math.pi * u) ** 0.5 * paws, 2 * math.pi * 2 * u
                lift = max(math.sin(a), 0.0)
                v["fr"] = v["fr"] + (0, 4.6 * on * lift, on * (1.6 - 3.4 * math.cos(a)), 62 * on * lift,
                                     30 * on * lift)
                v["neck"] = v["neck"] + (10 * on, 0, 0)
                v["look"] = v["look"] + (10 * on, 0, 0)
    return life


GAIT = {"hr": 0.00, "hl": 0.14, "fr": 0.42, "fl": 0.56}         # when in a stride each hoof comes down
ON_GROUND, STRIDE, SPEED = 0.34, 20, 2.3        # how long it stays there; a stride's frames; how far he goes in one


def galloping(first, last, soft=5, long=STRIDE, reach=None, high=1.0, start=0.0):
    """Strides between two frames. A hoof on the ground goes back as fast as he goes forward."""
    reach = SPEED * STRIDE * ON_GROUND / 2 if reach is None else reach

    def life(v, turn, frame):
        on = eased(frame, first, last, soft, soft)
        if on <= 0:
            return
        beat = (frame - first) / long + start
        for leg, at in GAIT.items():
            p = (beat - at) % 1.0
            front = leg[0] == "f"
            if p < ON_GROUND:
                s = p / ON_GROUND
                step = (0, 0, reach * (1 - 2 * s), (-8 + 26 * s) if front else (-16 + 40 * s),
                        14 * max(s - 0.6, 0) / 0.4)
            else:
                s = (p - ON_GROUND) / (1 - ON_GROUND)
                u = s * s * (3 - 2 * s)
                up = math.sin(math.pi * s)
                step = (0, high * (7.4 if front else 5.6) * up, reach * (2 * u - 1) + (1.0 if front else 2.0) * up,
                        (18 - 26 * s + 78 * up) if front else (24 - 40 * s + 30 * math.sin(2 * math.pi * s)),
                        14 * (1 - s) + 40 * up)
            v[leg] = v[leg] * (1 - on) + np.array(step) * on
        a = 2 * math.pi * beat
        v["hips"] = v["hips"] + (0, on * (0.9 * math.sin(a - 1.0) - 0.2), 0)
        v["turn"] = v["turn"] + (on * 7.0 * math.sin(a - 0.4), 0, 0)
        v["back"] = v["back"] + (on * 6.0 * math.sin(a + 0.9), 0, 0)
        v["neck"] = v["neck"] + (on * -9.0 * math.sin(a - 0.7), 0, 0)
        v["look"] = v["look"] + (on * 5.0 * math.sin(a - 0.7), 0, 0)
    return life


def trembling(first, last, much):
    def life(v, turn, frame):
        on = eased(frame, first, last) * much
        v["neck"] = v["neck"] + (1.4 * on * math.sin(frame * 2.7), 1.2 * on * math.cos(frame * 2.2), 0)
        v["look"] = v["look"] + (1.8 * on * math.sin(frame * 2.9), 2.0 * on * math.cos(frame * 2.3), 0)
        v["hips"] = v["hips"] + (0.14 * on * math.sin(frame * 2.4), 0, 0)
        v["ears"] = v["ears"] + (6 * on * math.sin(frame * 2.0), 0)
    return life


def both(*lives):
    def life(v, turn, frame):
        for one in lives:
            one(v, turn, frame)
    return life


HE_LANDS, HE_REARS = 24, 46             # how he comes
HORN_LANDS = 25
HORN_CATCHES = 42                       # Gathering Storm: the bolt that stays on his horn
LANCE_LEAVES = 46                       # Heaven's Lance
HOOVES = (34, 56)                       # Twin Hoof
STORM_LANDS = 48                        # Storm Mantle
BOLTS, PASSES, COMES_BACK = 18, 36, 74  # Thunder Gallop: he starts, he is at the party's line, he is back

MOTIONS = {
    "stand": Motion([(0, STAND), (150, STAND)], loop=True, life=breathing(1.0, paws=1.0)),
    "tired": Motion([(0, TIRED), (90, TIRED)], loop=True, life=breathing(1.9, 0.3)),
    "come": Motion([(0, SPREAD.but(all=(20, 96, -76), turn=(26, 0, 0), look=(30, 0, 0))),
                    (HE_LANDS, STAND.but(all=(0, 0, -2), hips=(0, -3.0, 0), turn=(14, 0, 0), neck=(20, 0, 0),
                                         look=(26, 0, 0), fl=(0.4, 0, 3.4, 0, 0), fr=(-0.4, 0, 1.4, 0, 0),
                                         hl=(0.6, 2.0, -3.0, 40, 20), hr=(-0.6, 1.0, -4.4, 44, 20)), "even"),
                    (31, LOW.but(hips=(0, -4.0, 0.6))), (HE_REARS, REARED), (60, REARED.plus(turn=(-3, 0, 0))),
                    (72, LOW), (92, STAND)], life=both(galloping(0, HE_LANDS + 2, 2, 14, 7.0),
                                                       trembling(44, 62, 1.0))),
    "run": Motion([(0, RUNS), (STRIDE, RUNS)], loop=True, life=galloping(-1000, 1000)),
    "strike": Motion([(0, STAND), (14, LOW), (20, LOW.plus(hips=(0, -0.2, -0.4))), (HORN_LANDS, GORES, "fast"),
                      (34, HOOKED, "soft"), (42, HOOKED), (60, STAND)]),
    "storm": Motion([(0, STAND), (16, LOW), (30, CALLS), (HORN_CATCHES, CALLS.plus(look=(-6, 0, 0))), (58, HELD),
                     (76, HELD), (96, STAND)], life=trembling(HORN_CATCHES, 74, 1.2)),
    "lance": Motion([(0, STAND), (12, CALLS), (30, AIMED), (41, AIMED.plus(hips=(0, -0.4, -0.6))),
                     (LANCE_LEAVES, THRUST, "fast"), (54, RECOILS, "soft"), (74, RECOILS.plus(hips=(0, 0.4, 0.6))),
                     (96, STAND)], life=trembling(28, 46, 1.6)),
    "twin": Motion([(0, STAND), (8, LOW), (24, REARED), (HOOVES[0], STAMP_L, "fast"), (38, STAMP_L), (47, LIFTED),
                    (HOOVES[1], STAMP_R, "fast"), (64, STAMP_R), (84, STAND)]),
    "mantle": Motion([(0, STAND), (18, GATHERED), (40, GATHERED.plus(hips=(0, -0.4, 0))), (STORM_LANDS, GATHERED),
                      (62, WRAPPED), (84, WRAPPED.plus(look=(4, 0, 0))), (108, STAND)],
                     life=both(trembling(14, 60, 1.3), trembling(62, 84, 0.8))),
    "gallop": Motion([(0, STAND), (12, LOW), (BOLTS, LOW.plus(hips=(0, -0.6, -0.8))),
                      (24, RUNS.but(all=(0, 0, 12)), "fast"), (44, RUNS.but(all=(0, 0, 118)), "even"),
                      (52, RUNS.but(all=(0, 0, 160)), "even"), (53, SPREAD.but(all=(14, 90, -50))),
                      (62, SPREAD.but(all=(14, 90, -50), turn=(26, 0, 0))),
                      (COMES_BACK, STAND.but(hips=(0, -3.0, 0), turn=(12, 0, 0), neck=(20, 0, 0), look=(26, 0, 0),
                                             fl=(0.4, 0, 3.4, 0, 0), fr=(-0.4, 0, 1.4, 0, 0)), "even"),
                      (81, LOW), (92, TOSSED.but(all=(0, 0, 0))), (112, STAND)], life=galloping(BOLTS, 54, 4, 15)),
    "guard": Motion([(0, GUARDED), (60, GUARDED)], loop=True, life=breathing(0.7, 0.0)),
    "hit": Motion([(0, STAND), (5, REELED, "soft"), (10, REELED), (18, LOW), (28, STAND)]),
    "great hit": Motion([(0, STAND), (6, SPUN, "soft"), (15, SPUN), (28, LOW.but(all=(0, 0, -1.4))), (44, STAND)]),
    "dodge": Motion([(0, STAND), (7, LEAPT, "soft"), (14, LEAPT), (24, LOW), (32, STAND)]),
    "fall": Motion([(0, TIRED), (16, CRIES, "soft"), (36, CRIES), (52, KNEELS), (74, LIES), (92, BOWED),
                    (120, BOWED)],
                   life=trembling(12, 46, 1.6)),
}


def flickering(motion):
    """The lightning on his mantle and on his horn: a piece of it is there for three frames, then another."""
    life = motion.life

    def all_of_it(v, turn, frame):
        now = frame // 3 if frame < motion.frames - 1 or not motion.loop else 0
        v["arcs"] = np.array([float((now * 2 + now // 5) % (ARCS + 1) == k) for k in range(ARCS)])
        v["sparks"] = np.array([float((now + now // 7) % SPARKS == k) for k in range(SPARKS)])
        v["beat"] = np.asarray(1.0 + 0.16 * math.sin(2 * math.pi * round((motion.frames - 1) / 9) * frame
                                                     / (motion.frames - 1)))
        if life:
            life(v, turn, frame)
    motion.life = all_of_it
    return motion


for _motion in MOTIONS.values():
    flickering(_motion)

FINE = (0.05, 150.0, 0.01)
MIDDLE = np.array([0.0, 20.0, 0.0])         # what he tumbles about
NOTHING = 0.004


def leg_turns(out, world, name, side, given, loose, rig):
    """The turns of a leg's four joints: its hoof where `given` says, on the ground or, `loose`, on his own body."""
    limb = name[:4]
    flip = np.array([side, 1.0, 1.0])
    rest = [p * flip for p in LEGS[limb]]
    body, at = world["chest" if limb == "fore" else "pelvis"]
    home = rig.at["chest" if limb == "fore" else "pelvis"]
    start = world[name + "1"][1]
    goal = rest[3] + given[:3]
    goal = goal * (1 - loose) + (at + body @ (goal - home)) * loose
    under = part_of(body, loose)
    shank = under @ turned(float(given[3]), 0, 0)
    knee = goal - shank @ (rest[3] - rest[2])
    pole = under @ np.array([0.12 * side, 0.0, -1.0 if limb == "fore" else 1.0])
    upper, lower, _ = limb_turns(start, knee, pole, rest[:3])
    out[name + "1"] = body.T @ upper
    out[name + "2"] = upper.T @ lower
    out[name + "3"] = lower.T @ shank
    out[name + "4"] = shank.T @ under @ turned(float(given[4]), 0, 0)


def stance(rig: Rig, v):
    """(turns, moved, sizes) of the rig's joints for the values of a pose."""
    whole = turned(*v["tumble"])
    share = turned(*(v["neck"] / 3))
    turns = {"base": whole, "pelvis": turned(*v["turn"]), "loin": turned(*v["back"]), "chest": turned(*v["ribs"]),
             "neck1": share, "neck2": share, "neck3": share, "jaw": turned(float(v["jaw"]), 0, 0),
             "tail1": turned(float(v["tail"][0]), float(v["tail"][1]), 0)}
    for s, side in (("L", 1), ("R", -1)):
        turns["ear" + s] = turned(float(v["ears"][0]), 0, -side * float(v["ears"][1]))
    moved = {"base": v["all"] + MIDDLE - whole @ MIDDLE, "pelvis": v["hips"]}
    world = rig.world({**turns, "base": np.eye(3)}, {"pelvis": v["hips"]})
    turns["head"] = world["neck3"][0].T @ turned(*v["look"])
    for s, side in (("L", 1), ("R", -1)):
        for k, limb in enumerate(("fore", "hind")):
            leg_turns(turns, world, limb + s, side, v[limb[0] + s.lower()], float(v["loose"][k]), rig)
    size = max(float(v["mantle"]), NOTHING)
    light = max(float(v["charge"]), NOTHING)
    sizes = {"cloak": (size,) * 3, "charge": (light * float(v["beat"]),) * 3}
    for k in range(ARCS):
        sizes[f"arc{k + 1}"] = (max(float(v["arcs"][k]), NOTHING),) * 3
    for k in range(SPARKS):
        sizes[f"spark{k + 1}"] = (max(float(v["sparks"][k]), NOTHING),) * 3
    return turns, moved, sizes


PLAYER = Player(MOTIONS, stance, SPRINGS)
play, world_of, where = PLAYER.play, PLAYER.world_of, PLAYER.where
