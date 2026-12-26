"""Bones for a fighter made of clay: a tree of joints, poses that say where its hands and feet are, and
motions made of poses.

The model format gives every corner to one part and has no weights, so a joint that must bend smoothly has
parts between its bones that take a share of the bend each (`shares`), and the skin's corners go from one
to the next across the joint. At rest no part is turned: a corner lies where the clay is, from its joint.

A pose is a set of named values (hands, feet, turns); a motion goes from pose to pose. What hangs and
swings by itself (hair, cloth, a ring of drums) is not posed: it follows on springs.
"""

import math
import sys
from pathlib import Path

import numpy as np

PEARL = Path(__file__).resolve().parents[2] / "dragon_pearl"
if str(PEARL) not in sys.path:
    sys.path.insert(0, str(PEARL))
from pearl_file import Part, angles_of      # noqa: E402

DEGREE = 65536 / 360


def unit(v):
    v = np.asarray(v, float)
    return v / max(np.linalg.norm(v), 1e-9)


def about(way, degrees):
    """A turn about a way."""
    x, y, z = unit(way)
    a = math.radians(degrees)
    k = np.array([[0, -z, y], [z, 0, -x], [-y, x, 0]])
    return np.eye(3) + math.sin(a) * k + (1 - math.cos(a)) * k @ k


def turned(x=0.0, y=0.0, z=0.0):
    """How far a part of a body leans: x forward, y to its left, z to its right side, in degrees."""
    return about((0, 1, 0), y) @ about((1, 0, 0), x) @ about((0, 0, 1), z)


def between(a, b):
    """The shortest turn that takes one way to another."""
    a, b = unit(a), unit(b)
    axis = np.cross(a, b)
    s, c = np.linalg.norm(axis), float(a @ b)
    if s < 1e-7:
        return np.eye(3) if c > 0 else about(np.cross(a, (0.3, 1, 0.2)), 180)
    return about(axis, math.degrees(math.atan2(s, c)))


def part_of(m, share):
    """A share of a turn."""
    c = np.clip((np.trace(m) - 1) / 2, -1, 1)
    a = math.acos(c)
    if a < 1e-6:
        return np.eye(3)
    axis = np.array([m[2, 1] - m[1, 2], m[0, 2] - m[2, 0], m[1, 0] - m[0, 1]])
    if np.linalg.norm(axis) < 1e-6:
        return m
    return about(axis, math.degrees(a) * share)


def smooth(t):
    t = min(max(t, 0.0), 1.0)
    return t * t * (3 - 2 * t)


class Rig:
    """The tree of parts. joints: {name: (its parent, where it is at rest, the shares of its turn that parts
    between it and its parent take)}, a parent before its children."""

    def __init__(self, joints):
        self.joints, self.parts, self.at, self.shares = joints, {}, {}, {}
        for name, (parent, place, shares) in joints.items():
            place = np.array(place, float)
            under = self.at[parent] if parent else np.zeros(3)
            self.shares[name] = [(s, f"{name}~{s}") for s in shares]
            for _, half in self.shares[name]:
                self.parts[half] = self.parts[parent].add(Part(half, place - under))
                self.at[half] = place
            self.at[name] = place
            made = Part(name, place - under)
            self.parts[name] = self.parts[parent].add(made) if parent else made
        self.root = self.parts[next(iter(joints))]

    def corner(self, name, place, normal):
        return self.parts[name], self.parts[name].corner(np.asarray(place) - self.at[name], normal)

    def world(self, turns, moved, sizes=None):
        """{joint: (its turn, its place)} from the turns on their parents. With sizes, {joint: how large it and
        what hangs on it is}, a turn has the size in it."""
        out = {}
        for name, (parent, _, _) in self.joints.items():
            r, p = out[parent] if parent else (np.eye(3), np.zeros(3))
            step = self.at[name] - (self.at[parent] if parent else 0)
            turn = turns.get(name, np.eye(3))
            if sizes and name in sizes:
                turn = turn * np.asarray(sizes[name])
            out[name] = (r @ turn, p + r @ (step + moved.get(name, 0)))
        return out

    def tracks(self, frames, still=()):
        """{part: {channel: a row a frame}} from [(turns, moved)] or [(turns, moved, sizes)], a frame each."""
        count, out = len(frames), {}
        for name in self.joints:
            if name in still:
                continue
            for share, part in [(1.0, name), *self.shares[name]]:
                rows, near = np.zeros((count, 3)), None
                for f, (turns, *_) in enumerate(frames):
                    m = turns.get(name, np.eye(3))
                    near = angles_of(m if share == 1.0 else part_of(m, share), near)
                    rows[f] = near
                got = {"ang": rows}
                if any(name in frame[1] for frame in frames):
                    step = np.array(self.parts[part].at)
                    got["pos"] = np.array([step + frame[1].get(name, 0) for frame in frames])
                if share == 1.0 and any(name in frame[2] for frame in frames if len(frame) > 2):
                    got["scale"] = np.array([np.broadcast_to(frame[2].get(name, 1.0), 3) for frame in frames])
                out[self.parts[part]] = got
        return out


def reach(start, goal, long, pole):
    """Two bones from `start` to `goal`: (where the joint between them is, where the end comes to)."""
    a, b = long
    way = goal - start
    far = np.linalg.norm(way)
    d = min(max(far, abs(a - b) + 0.05), (a + b) * 0.9985)
    way = unit(way)
    x = (a * a - b * b + d * d) / (2 * d)
    side = unit(pole - way * (pole @ way))
    return start + way * x + side * math.sqrt(max(a * a - x * x, 0.0)), start + way * d


def share_of(before, joint, shares, t):
    """The part that takes the share nearest to t: 0 the bone before the joint, 1 the one after."""
    steps = [(0.0, before), *((s, f"{joint}~{s}") for s in shares), (1.0, joint)]
    return min(steps, key=lambda q: abs(q[0] - t))[1]


def hand_at_rest(elbow, wrist, side):
    """How a hand of the clay stands at rest: its +y goes on with the arm, its thumb looks ahead."""
    way = unit((wrist - elbow) * (side, 1, 1))
    thumb = unit(np.array([0.0, 0.0, 1.0]) - way * way[2])
    if side < 0:
        thumb = -thumb          # the other hand's thumb is on its -x
    return np.column_stack([thumb, way, np.cross(thumb, way)])


def frame3(way, normal):
    way = unit(way)
    normal = unit(normal - way * (normal @ way))
    return np.column_stack([way, normal, np.cross(way, normal)])


def limb_turns(start, goal, pole, joints):
    """The world turns of two bones that take their end to a place: joints are their three at rest."""
    a, b, c = joints
    long = np.linalg.norm(b - a), np.linalg.norm(c - b)
    middle, end = reach(start, goal, long, unit(pole))
    n0, n1 = np.cross(b - a, c - b), np.cross(middle - start, end - middle)
    first = frame3(middle - start, n1) @ frame3(b - a, n0).T
    second = frame3(end - middle, n1) @ frame3(c - b, n0).T
    return first, second, unit(end - middle)


class Pose:
    """Named values. `but` is the same pose with some of them given anew."""

    def __init__(self, **values):
        self.values = {k: np.asarray(v, float) for k, v in values.items()}

    def but(self, **values):
        new = Pose()
        new.values = {**self.values, **{k: np.asarray(v, float) for k, v in values.items()}}
        return new

    def plus(self, **values):
        """The same with something added to some of its values."""
        return self.but(**{k: self.values[k] + np.asarray(v, float) for k, v in values.items()})


class Motion:
    """keys: [(frame, pose)], the first at 0, or [(frame, pose, how)]: how it comes to that pose, "smooth" (slow at
    both ends), "fast" (it speeds up into it: a blow) or "soft" (it slows into it). life: a function of (values,
    turn, frame) that moves the values on: `turn` goes round once in the motion, so what it adds in
    a loop comes back."""

    def __init__(self, keys, loop=False, life=None):
        self.keys = [(k[0], k[1], k[2] if len(k) > 2 else "smooth") for k in keys]
        self.loop, self.life = loop, life
        self.frames = keys[-1][0] + 1

    def at(self, frame):
        out = None
        for (f0, a, _), (f1, b, how) in zip(self.keys, self.keys[1:]):
            if frame <= f1:
                t = (frame - f0) / (f1 - f0)
                t = {"smooth": smooth(t), "fast": t * t, "soft": 1 - (1 - t) ** 2, "even": t}[how]
                out = {k: a.values[k] * (1 - t) + b.values[k] * t for k in a.values}
                break
        if self.life:
            self.life(out, 2 * math.pi * frame / (self.frames - 1), frame)
        return out


class Spring:
    """What hangs from a joint: `tip` is where its end is from there at rest, `stiff` how hard it goes back,
    `slow` how soon it is still, `heavy` how much it is drawn down, `most` how far it may turn. `hangs`, 0 to 1:
    how much it goes back to straight down instead of to where it is at rest. A turn the pose gives the joint
    is where it rests. `behind`: a joint and how far; its tip comes no further forward on that joint than that
    much from where it rests, so that hair lies on a back and not in it."""

    def __init__(self, joint, tip, stiff=0.16, slow=0.72, heavy=0.0, most=50.0, hangs=0.0, behind=None):
        self.joint, self.tip, self.stiff, self.slow = joint, np.array(tip, float), stiff, slow
        self.heavy, self.most, self.hangs, self.behind = heavy, most, hangs, behind


def follow(rig, frames, springs, loop):
    """The springs' turns put into the frames [(turns, moved)], a joint's before its children's. A loop is run
    through until it comes back, and its last frame is its first."""
    state = {}
    count = len(frames) - 1 if loop else len(frames)
    rests = [{s.joint: frame[0].get(s.joint, np.eye(3)) for s in springs} for frame in frames]
    for _ in range(3 if loop else 1):
        for (turns, moved, *_), rest in zip(frames[:count], rests):
            for s in springs:
                turns[s.joint] = np.eye(3)
            world = rig.world(turns, moved)
            for s in springs:
                r, p = world[rig.joints[s.joint][0]]
                root = p + r @ (rig.at[s.joint] - rig.at[rig.joints[s.joint][0]])
                tip0 = rest[s.joint] @ s.tip
                goal = root + r @ tip0
                if s.hangs:
                    long = np.linalg.norm(s.tip)
                    goal = root + unit(goal - root + (np.array([0, -long, 0]) - goal + root) * s.hangs) * long
                if s.joint not in state:
                    state[s.joint] = [goal.copy(), np.zeros(3)]
                tip, speed = state[s.joint]
                speed += (goal - tip) * s.stiff
                speed[1] -= s.heavy
                speed *= s.slow
                tip += speed
                turn = between(tip0, r.T @ (tip - root))
                angle = math.degrees(math.acos(np.clip((np.trace(turn) - 1) / 2, -1, 1)))
                if angle > s.most:
                    turn = part_of(turn, s.most / angle)
                    tip[:] = root + r @ turn @ tip0
                if s.behind:
                    (r2, p2), rests_at = world[s.behind[0]], rig.at[s.joint] + s.tip - rig.at[s.behind[0]]
                    too_far = (r2.T @ (tip - p2))[2] - rests_at[2] - s.behind[1]
                    if too_far > 0:
                        tip -= r2[:, 2] * too_far
                        turn = between(tip0, r.T @ (tip - root))
                turns[s.joint] = turn @ rest[s.joint]
                world[s.joint] = (r @ turns[s.joint], root)
    if loop:
        for s in springs:
            frames[-1][0][s.joint] = frames[0][0][s.joint]
    return frames


class Player:
    """A fighter's motions on its rig. stance: a function (rig, the values of a pose) that gives the turns and the
    moves of its joints; the springs swing after them."""

    def __init__(self, motions, stance, springs):
        self.motions, self.stance, self.springs = motions, stance, springs

    def frames(self, rig, name):
        m = self.motions[name]
        frames = [self.stance(rig, m.at(f)) for f in range(m.frames)]
        return follow(rig, frames, self.springs, m.loop)

    def play(self, rig, name):
        """(frames, tracks) of a motion on the rig."""
        return self.motions[name].frames, rig.tracks(self.frames(rig, name))

    def world_of(self, rig, name):
        """The rig's joints through a motion, springs and all: [{joint: (its turn, its place)}], a frame each."""
        return [rig.world(*f) for f in self.frames(rig, name)]

    def where(self, rig, name, joint, points):
        """(frames, points, 3): where points of the fighter at rest are in each frame of a motion."""
        points = np.atleast_2d(points)
        return np.array([w[joint][1] + (points - rig.at[joint]) @ w[joint][0].T for w in self.world_of(rig, name)])
