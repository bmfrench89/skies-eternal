"""What the six of the crew and their captain have in common: how a person is made of clay, hung on bones, and stands.

It works with the pagoda guardians' tools (tools/mods/twin_dragon_pagoda/guardians: sculpt.py, bones.py, gear.py,
paint.py, trims.py), which this puts on the path. A person is modelled as large as those are, about 36 high, and
`small` makes the finished body SIZE as large, a little more than one of the party (a part with a size would do it
too, but the ways its corners face would be SIZE as long as well, and the battle's lights fainter on them). It faces +z,
its left is +x, the ground is y = 0.

A pose (stance) says where the hands and feet are, and the elbows and knees follow:

- `all` moves the whole person, `tumble` turns it about its middle; `hips` moves its hips, `turn` is how they lean and
  turn, `back` how the back bends on from there, in degrees: forward, to its left, to its right side; `head` is the
  way it looks.
- `handR`, `handL`: where the wrists are; `poleR`, `poleL`: where the elbows point. `aimR` is the way what its right
  fist holds points, and `upR` the way the thumb's side looks. `palm` is the way the open left hand looks, `bend` where its
  fingers go besides on along the arm.
- `footL`, `footR`: how far a foot stands from where it is at rest; `toeL`, `toeR`: how it is turned; with `loose` 1
  the feet hang from the hips instead of standing.
"""

import math
import sys
from pathlib import Path

import numpy as np

GUARDIANS = Path(__file__).resolve().parents[2] / "twin_dragon_pagoda" / "guardians"
for _folder in (GUARDIANS.parent, GUARDIANS):
    if str(_folder) not in sys.path:
        sys.path.insert(0, str(_folder))
from bones import Player, about, hand_at_rest, limb_turns, part_of, turned, unit       # noqa: E402,F401
from gear import along, step_of      # noqa: E402
from pearl_file import preorder     # noqa: E402  (bones.py finds its folder)

SIZE = 0.52
MIDDLE = np.array([0.0, 18.0, 0.0])         # what a person tumbles about
THIRDS, HALF = (0.33, 0.67), (0.5,)


class Frame:
    """Where the joints of a person are, on the side +x."""

    def __init__(self, shoulder, elbow, wrist, hip, knee, ankle, spine):
        self.shoulder, self.elbow, self.wrist, self.hip, self.knee, self.ankle = (
            np.array(p, float) for p in (shoulder, elbow, wrist, hip, knee, ankle))
        self.spine = spine      # {"pelvis", "belly", "waist", "chest", "neck", "head": its place}

    def joints(self):
        """The tree of the body (bones.Rig): its own joints, to which a person adds what it wears."""
        out = {"base": (None, (0.0, 0.0, 0.0), ()), "pelvis": ("base", self.spine["pelvis"], ())}
        for name, parent in (("belly", "pelvis"), ("waist", "belly"), ("chest", "waist"), ("neck", "chest"),
                             ("head", "neck")):
            out[name] = (parent, self.spine[name], HALF)
        for s, side in (("L", 1), ("R", -1)):
            for name, parent, at, shares in (("arm", "chest", self.shoulder, THIRDS), ("fore", "arm", self.elbow, THIRDS),
                                             ("hand", "fore", self.wrist, HALF), ("thigh", "pelvis", self.hip, THIRDS),
                                             ("shin", "thigh", self.knee, THIRDS), ("foot", "shin", self.ankle, HALF)):
                above = parent if parent in ("chest", "pelvis") else parent + s
                out[name + s] = (above, tuple(at * (side, 1, 1)), shares)
        return out

    def steps(self):
        """The parts of the back and the height each is for."""
        names, out = ["pelvis", "belly", "waist", "chest", "neck", "head"], [("pelvis", self.spine["pelvis"][1])]
        for a, b in zip(names, names[1:]):
            low, high = self.spine[a][1], self.spine[b][1]
            out += [(b + "~0.5", high - 0.25 * (high - low)), (b, high + 0.45)]
        return out

    def back_part(self, y):
        return step_of(y, self.steps())

    def arm_part(self, s, q):
        """The part a point of an arm hangs on, by how far along the arm it is; q on the side +x."""
        a, b = along(q, self.shoulder, self.elbow), along(q, self.elbow, self.wrist)
        if a < 0.8:
            return step_of(a, [("chest", -0.4), (f"arm{s}~0.33", -0.16), (f"arm{s}~0.67", 0.08), ("arm" + s, 0.4)])
        return step_of(b, [("arm" + s, -0.3), (f"fore{s}~0.33", -0.1), (f"fore{s}~0.67", 0.12), ("fore" + s, 0.4),
                           (f"hand{s}~0.5", 0.97)])

    def leg_part(self, s, q):
        a, b = along(q, self.hip, self.knee), along(q, self.knee, self.ankle)
        if a < 0.7:
            return "pelvis" if q[0] < 0.35 and a < 0.12 else step_of(
                a, [("pelvis", -0.26), (f"thigh{s}~0.33", -0.06), (f"thigh{s}~0.67", 0.14), ("thigh" + s, 0.4)])
        return step_of(b, [("thigh" + s, -0.42), (f"shin{s}~0.33", -0.16), (f"shin{s}~0.67", 0.10),
                           ("shin" + s, 0.42), (f"foot{s}~0.5", 0.93), ("foot" + s, 1.08)])

    def held(self, p, side, size):
        """A point of a hand's own space (fist() below), where it is at rest."""
        return hand_at_rest(self.elbow, self.wrist, side) @ (np.asarray(p, float) * size) + self.wrist * (side, 1, 1)

    def stance(self, rig, v, more=None):
        """(turns, moved, sizes) of the rig's joints for the values of a pose. more: a function of (the values, turns,
        moved, sizes) that sets what a person has besides a body."""
        whole = turned(*v["tumble"])
        turns = {"base": whole, "pelvis": turned(*v["turn"])}
        moved = {"base": v["all"] + MIDDLE - whole @ MIDDLE, "pelvis": v["hips"]}
        for name in ("belly", "waist", "chest"):
            turns[name] = turned(*(v["back"] / 3))
        world = rig.world({**turns, "base": np.eye(3)}, {"pelvis": v["hips"]})
        chest, _ = world["chest"]
        look = chest.T @ turned(*v["head"])
        turns["neck"] = part_of(look, 0.4)
        turns["head"] = turns["neck"].T @ look
        pelvis = world["pelvis"]
        for s, side in (("L", 1), ("R", -1)):
            flip = (side, 1, 1)
            arm, fore, way = limb_turns(world["arm" + s][1], v["hand" + s], v["pole" + s],
                                        (self.shoulder * flip, self.elbow * flip, self.wrist * flip))
            turns["arm" + s] = chest.T @ arm
            turns["fore" + s] = arm.T @ fore
            if side < 0:
                y = unit(v["aimR"])
                thumb = unit(v["upR"] - y * (v["upR"] @ y))
                hand = np.column_stack([-thumb, y, np.cross(-thumb, y)])
            else:
                y = unit(way + v["bend"])
                z = -unit(v["palm"] - y * (v["palm"] @ y))
                hand = np.column_stack([np.cross(y, z), y, z])
            turns["hand" + s] = fore.T @ (hand @ hand_at_rest(self.elbow, self.wrist, side).T)
            start, loose = world["thigh" + s][1], float(v["loose"])
            rest = self.ankle * flip + v["foot" + s]
            goal = rest * (1 - loose) + (pelvis[1] + pelvis[0] @ (rest - rig.at["pelvis"])) * loose
            yaw = turned(0, v["toe" + s][1], 0)
            ahead = part_of(pelvis[0], loose) @ yaw
            thigh, shin, _ = limb_turns(start, goal, ahead @ np.array([0.12 * side, 0.12, 1.0]),
                                        (self.hip * flip, self.knee * flip, self.ankle * flip))
            turns["thigh" + s] = pelvis[0].T @ thigh
            turns["shin" + s] = thigh.T @ shin
            turns["foot" + s] = shin.T @ part_of(pelvis[0], loose) @ turned(*v["toe" + s])
        sizes = {}
        if more:
            more(v, turns, moved, sizes)
        return turns, moved, sizes


def small(root):
    """A finished body, SIZE as large."""
    for part in preorder([root]):
        part.at = tuple(SIZE * c for c in part.at)
        part.corners = [(tuple(SIZE * c for c in place), normal, colour) for place, normal, colour in part.corners]


class People(Player):
    """The motions of a body that `small` has made SIZE as large. Poses are in the numbers it was modelled in; what this
    gives (the tracks, and where a point of it is) is in the game's."""

    def play(self, rig, name):
        frames = [(turns, {k: SIZE * np.asarray(m, float) for k, m in moved.items()}, *sizes)
                  for turns, moved, *sizes in self.frames(rig, name)]
        return self.motions[name].frames, rig.tracks(frames)

    def where(self, rig, name, joint, points):
        """points: of the body as it was modelled."""
        return SIZE * super().where(rig, name, joint, points)


# --- how a person moves by itself -----------------------------------------------------------------

def breathing(deep, sway=0.4):
    def life(v, turn, frame):
        b = math.sin(turn)
        v["hips"] = v["hips"] + (sway * math.sin(turn), 0.12 * deep * b, 0)
        v["back"] = v["back"] + (-1.8 * deep * b, 1.5 * sway * math.sin(turn), 0)
        v["head"] = v["head"] + (1.2 * math.sin(turn - 0.8), 3.0 * sway * math.sin(turn - 0.6), 0)
        for hand in ("handR", "handL"):
            v[hand] = v[hand] + (0.0, 0.35 * deep * math.sin(turn - 0.5), 0.12 * deep * b)
    return life


def trembling(first, last, much):
    def life(v, turn, frame):
        on = min(max((frame - first) / 5, 0), 1) * min(max((last - frame) / 6, 0), 1) * much
        for k, name in enumerate(("handR", "handL")):
            v[name] = v[name] + (0.2 * on * math.sin(frame * 2.7 + k), 0.24 * on * math.cos(frame * 2.2 + 2 * k), 0)
        v["head"] = v["head"] + (1.2 * on * math.sin(frame * 2.9), 1.4 * on * math.cos(frame * 2.3), 0)
        v["back"] = v["back"] + (0.9 * on * math.cos(frame * 2.6), 0, 0)
    return life


def both(*lives):
    def life(v, turn, frame):
        for one in lives:
            one(v, turn, frame)
    return life
