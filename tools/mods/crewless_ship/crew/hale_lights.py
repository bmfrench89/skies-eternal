"""Doc Hale's light: the cold mist he walks out of, his scalpels, his watch, the great needle and the frost.

As Cinder Moll's (moll_lights.py): each is one model with a motion of its own, a row a frame from the frame
its command starts at, in his own space or, for what falls on another, in that one's. What leaves his hand, his
needle or his bag follows them through the motion it is shown with (hale_moves.where).
"""

import math

import numpy as np

import hale_moves as moves
from hale_body import BAG, BAG_DEEP, BAG_TOP, TIP, WATCH_AT, along_tube, held, joints
from people import unit     # noqa: I001  (it finds the folder of the next)
from bones import Rig, turned
from lights import beam, begun, crescent, dust, flash, motes, plume, sparks, wave
from pearl_file import Part, angles_of
from pearl_flight import smooth
from pearl_pieces import closing, dim, ease_out, hoop, pulse
from twin_lights import bloom, frame_of

WHITE, PALE, FROST = (1.0, 0.98, 1.0), (0.82, 0.80, 1.0), (0.62, 0.74, 1.0)
VIOLET, DEEP, SILVER = (0.64, 0.30, 1.0), (0.30, 0.10, 0.62), (0.80, 0.84, 1.0)
MIST = (0.20, 0.17, 0.30)           # soft, so that many of them over one another do not burn white
MEETS, FLIES = moves.MEETS, moves.FLIES
NEEDLE_AT = along_tube(TIP)
MOUTH = BAG + np.array([0.0, -BAG_TOP + 0.4, 0.0])
# the party's ground, along its line
UNDER = [(-36.0, 77.0), (-12.0, 72.0), (12.0, 76.0), (36.0, 72.0)]


def path_of(motion, joint, at, first, frames):
    """Where a point of him is, a row a frame. The battle draws a fighter a frame ahead of its lights."""
    path = moves.where(Rig(joints()), motion, joint, at)[:, 0]
    return path[np.minimum(np.arange(first + 1, first + 1 + frames), len(path) - 1)]


def upright(root, name, at):
    """A part in which a flat ring stands and faces the party."""
    return root.add(Part(name, at if np.ndim(at) == 1 else (0, 0, 0), angles_of(turned(90, 0, 0))))


def ring(root, name, at, t, begin, reach, slow, colour, sides=20, wide=0.62):
    """A small ring that widens as it faces the party."""
    holder = upright(root, name, at)
    out = reach * ease_out((t - begin) / slow, 2.0) * (t > begin)
    thin = wide + (1 - wide) * closing(begin + slow * 0.4, begin + slow * 1.1, t)
    hoop(holder, name + " r", (0, 0, 0), colour, out, out * thin, sides=sides, around=3)


def glint(root, name, path, t, begin, big, rise=2, fall=10, tints=(WHITE, VIOLET)):
    """A flash that stays where a point of him goes, with four rays."""
    heart = root.add(Part(name))
    bloom(heart, "star", 1.5, tints[0])
    bloom(heart, "glow", 0.8, tints[1])
    size = big * pulse(t, begin, rise, fall)
    heart.track = {"pos": path, "scale": np.repeat(size[:, None], 3, axis=1)}
    for k, (way, much) in enumerate((((1, 0, 0), 1.0), ((0, 1, 0), 0.8))):
        ray = root.add(Part(f"{name} ray{k}", turn=angles_of(frame_of(way, (0.0, 0.0, 1.0)))))
        plume(ray, 1.0, 0.09, tints[1])
        long = 3.2 * size * much
        ray.track = {"pos": path, "scale": np.stack([long, long, long], axis=1)}


def puff(root, name, path, size, colour=MIST):
    """A soft ball of light on a path, as large a row a frame as `size` says."""
    part = root.add(Part(name))
    bloom(part, "glow", 1.0, colour)
    part.track = {"pos": path, "scale": np.repeat(np.asarray(size)[:, None], 3, axis=1)}


# --- how he comes ---------------------------------------------------------------------------------

def arrival(first, last):
    """A shape in cold mist that walks, and the mist falls away from him as he arrives."""
    root, frames, t, rng = begun(first, last, 901)
    lands = moves.LANDS_AT - first
    body = path_of("come", "chest", np.array([0.0, 29.0, 0.0]), first, frames)
    feet = body * (1, 0, 1)
    thick = smooth(0, 6, t) * (1 - smooth(lands - 8, lands + 14, t))
    for k in range(22):                 # it goes with him, up and down his height
        a, high = 2.4 * k, 2.0 + 22.0 * (k / 22)
        sway = np.stack([np.sin(a + t * 0.09) * rng.uniform(1.5, 4.5), high + 1.2 * np.sin(t * 0.13 + k),
                         np.cos(a + t * 0.09) * rng.uniform(1.0, 3.5)], axis=1)
        puff(root, f"shroud{k}", feet + sway, rng.uniform(4.0, 6.5) * thick)
    for k in range(16):                 # and lies on the ground behind him
        begin = k * 2.6
        here = feet[min(int(begin), frames - 1)] + (rng.uniform(-7, 7), 1.6, rng.uniform(-4, 2))
        u = np.clip((t - begin) / 40, 0, 1)
        where = here + np.stack([rng.uniform(-6, 6) * u, 1.5 * u, rng.uniform(-3, 3) * u], axis=1)
        puff(root, f"trail{k}", where, 7.5 * np.sin(math.pi * u) ** 0.8)

    def drifts(k, own, u):
        a, r = 2 * math.pi * own[0] + u, 3 + 8 * own[1]
        return np.stack([np.sin(a) * r, 2 + (6 + 20 * own[2]) * u, np.cos(a) * r - 10 * (1 - u) * own[3]], axis=1)
    motes(root, "ice", t, 16, rng, drifts, (PALE, FROST, WHITE), size=(0.5, 1.1), begins=(0, lands), lasts=(18, 30))
    wave(root, "ground", (0.0, 0.5, 0.0), t, lands, 16, 16, dim(VIOLET, 0.6))
    needle = path_of("come", "syr", NEEDLE_AT, first, frames)
    glint(root, "salute", needle, t, 101 - first, 2.6, 3, 14)
    return [root], frames


# --- three scalpels -------------------------------------------------------------------------------

def flicks(first, last):
    """Each leaves his fingers and flies to the one he means."""
    root, frames, t, rng = begun(first, last, 911)
    hand = path_of("scalpels", "handL", held((0.0, 3.2, -0.8), 1), first, frames)
    for k, at in enumerate(moves.FLICKS):
        begin = at - first - 1
        start = hand[begin]
        goal = MEETS + ((k - 1) * 2.6, (1 - abs(k - 1)) * 2.0 - 1.0, 0.0)
        u = np.clip((t - begin) / FLIES, 0, 1)
        path = start + (goal - start) * u[:, None]
        path[:, 1] += 2.5 * 4 * u * (1 - u)
        on = ((t >= begin) & (t <= begin + FLIES)).astype(float)
        way = unit(goal - start)
        knife = root.add(Part(f"knife{k}", turn=angles_of(frame_of(way))))
        plume(knife, 7.0, 1.2, VIOLET)
        plume(knife, 4.6, 0.45, WHITE)
        knife.track = {"pos": path, "scale": np.repeat(on[:, None], 3, axis=1)}
        streak = root.add(Part(f"streak{k}", turn=angles_of(frame_of(way))))
        plume(streak, 1.0, 0.04, SILVER)
        long = 11.0 * np.minimum(u * 2.5, 1) * on
        streak.track = {"pos": path - way * (0.5 * long + 1.5)[:, None],
                        "scale": np.stack([long, long, long], axis=1)}
        glint(root, f"leaves{k}", np.broadcast_to(start, (frames, 3)), t, begin, 1.6, 1, 7, (WHITE, SILVER))
    return [root], frames


def cut(root, name, t, begin, lean, side):
    """One quick thin cut across the one struck, seen from the front."""
    way = np.array([math.cos(math.radians(lean)), math.sin(math.radians(lean)), 0.0])
    at = np.array([side, 8.0, 3.0])
    blade = root.add(Part(name, turn=angles_of(frame_of(way, (0.0, 0.0, 1.0)))))
    plume(blade, 1.0, 0.075, VIOLET)
    plume(blade, 0.85, 0.028, WHITE)
    u = np.clip((t - begin) / 9, 0, 1)
    long = 17.0 * ease_out(u * 2.8, 2.0) * (u > 0) * (u < 1)
    thick = long * (1 - 0.8 * u)
    blade.track = {"pos": at + way * (6.0 * (u - 0.4))[:, None], "scale": np.stack([long, thick, thick], axis=1)}
    bow = upright(root, name + " bow", at)
    arc = bow.add(Part(name + " arc", turn=angles_of(turned(0, -lean, 0))))
    crescent(arc, 110.0, 0.05, VIOLET, SILVER)
    wide = 6.5 * ease_out(u * 2.2, 2.0) * (u > 0) * (1 - closing(0.35, 1.0, u))
    arc.track = {"scale": np.repeat(wide[:, None], 3, axis=1)}


def cuts(first, last):
    """Where they land, in the space of the one they land on."""
    root, frames, t, rng = begun(first, last, 912)
    for k, (lean, side) in enumerate(((38, -1.0), (142, 1.0), (4, 0.0))):
        begin = 9 * k
        cut(root, f"cut{k}", t, begin, lean, side)
        flash(root, f"mark{k}", (side, 8.0, 2.0), t, begin, 2.4 + 0.6 * k, 1, 7, tints=(WHITE, VIOLET))
        sparks(root, f"spark{k} ", (side, 8.0, 1.0), t, begin, 6, 8, rng, size=(0.7, 1.5), tints=(WHITE, SILVER))
    return [root], frames


# --- bedside manner -------------------------------------------------------------------------------

def ticking(first, last):
    """The watch winks at each end of its swing, and a small soft ring leaves it."""
    root, frames, t, rng = begun(first, last, 921)
    watch = path_of("bedside", "fob", WATCH_AT, first, frames)
    for k, at in enumerate((39, 53, 67)):
        begin = at - first
        here = watch[begin] + (0.0, 0.0, 0.6)
        glint(root, f"tick{k}", watch + (0.0, 0.0, 0.8), t, begin, 0.8, 2, 9, (WHITE, SILVER))
        ring(root, f"ring{k} ", here, t, begin, 4.5, 18, dim(VIOLET, 0.6))

    def rises(k, own, u):
        a, r = 2 * math.pi * own[0] + 2 * u, 2.0 + 3.5 * own[1]
        at = watch[min(int(30 - first + 2.6 * k), frames - 1)]
        return at + np.stack([np.sin(a) * r, 9.0 * u * own[2], np.cos(a) * r * 0.5], axis=1)
    motes(root, "drowse", t, 14, rng, rises, (VIOLET, PALE, DEEP), size=(0.4, 0.9), begins=(28 - first, 70 - first),
          lasts=(18, 26))
    return [root], frames


def mist(first, last):
    """A soft violet mist gathers round that one, with slow bubbles and small rings, in that one's space."""
    root, frames, t, rng = begun(first, last, 922)
    thick = smooth(0, 14, t) * (1 - smooth(frames - 18, frames - 2, t))
    for k in range(20):
        a = 2 * math.pi * k / 20 * 3
        r = rng.uniform(3.5, 8.0)
        turn = a + t * 0.035 * (1 if k % 2 else -1)
        where = np.stack([np.sin(turn) * r, 2.0 + 14.0 * (k / 20) + 0.8 * np.sin(t * 0.09 + k), np.cos(turn) * r],
                         axis=1)
        puff(root, f"mist{k}", where, rng.uniform(4.5, 7.0) * thick)
    for k in range(9):                  # bubbles: rings that rise, sway, and burst
        begin, x, z = rng.uniform(2, frames - 34), rng.uniform(-8, 8), rng.uniform(-3, 6)
        u = np.clip((t - begin) / rng.uniform(26, 34), 0, 1)
        where = np.stack([x + 1.6 * np.sin(u * 7 + k), 2.0 + 19.0 * u, z + 0 * u], axis=1)
        big = rng.uniform(1.5, 2.6) * np.minimum(u * 5, 1) * ((u > 0) & (u < 1))
        holder = upright(root, f"bubble{k}", (0.0, 0.0, 0.0))
        holder.track = {"pos": where}
        hoop(holder, f"bubble{k} r", (0, 0, 0), (PALE, VIOLET)[k % 2], big, np.maximum(big - 1.0, 0),
             sides=14, around=3)
        shine = root.add(Part(f"bubble{k} s"))
        bloom(shine, "star", 1.0, WHITE)
        shine.track = {"pos": where + (-0.4, 0.5, 0.2), "scale": np.repeat((0.45 * big)[:, None], 3, axis=1)}
    for k in range(3):
        ring(root, f"ring{k} ", (0.0, 13.0, 3.0), t, 8 + 14 * k, 5.5, 24, dim(VIOLET, 0.6), 24, 0.75)

    def rises(k, own, u):
        a, r = 2 * math.pi * own[0] + 1.6 * u, 4 + 4 * own[1]
        return np.stack([np.sin(a) * r, 3 + (8 + 10 * own[2]) * u, np.cos(a) * r], axis=1)
    motes(root, "dream", t, 14, rng, rises, (VIOLET, PALE, WHITE), size=(0.4, 1.0), begins=(0, frames - 30),
          lasts=(20, 28))
    return [root], frames


# --- the operation --------------------------------------------------------------------------------

def dosing(first, last):
    """A wink on the glass at each tap, a drop that flies from the needle, and the thrust."""
    root, frames, t, rng = begun(first, last, 931)
    needle = path_of("operation", "syr", NEEDLE_AT, first, frames)
    barrel = path_of("operation", "syr", along_tube(1.0), first, frames)
    for k, at in enumerate((22, 29)):
        glint(root, f"tap{k}", barrel + (0.0, 0.0, 1.0), t, at - first, 0.9, 1, 7)
    begin = 33 - first
    start = needle[begin]
    u = np.clip((t - begin) / 15, 0, 1)
    where = np.stack([start[0] + 3.0 * u, start[1] + 16.0 * u * (1 - u) - start[1] * u * u + 0.6,
                      start[2] + 5.0 * u], axis=1)
    on = ((t >= begin) & (u < 1)).astype(float)
    drop = root.add(Part("drop"))
    bloom(drop, "glow", 1.3, VIOLET)
    bloom(drop, "star", 0.8, WHITE)
    drop.track = {"pos": where, "scale": np.repeat(on[:, None], 3, axis=1)}
    glint(root, "beads", needle, t, begin - 1, 1.1, 2, 8)
    sparks(root, "splash", (start[0] + 3.0, 0.5, start[2] + 5.0), t, begin + 15, 6, 3.0, rng, size=(0.4, 0.9),
           tints=(PALE, VIOLET))
    goes = moves.THRUST_AT + 2 - first
    glint(root, "thrust", needle, t, goes, 3.6, 2, 14)
    ring(root, "bursts ", needle[min(goes, frames - 1)], t, goes, 6.0, 12, PALE)
    beam(root, "squirt", needle, needle[min(goes + 4, frames - 1)] + (0.0, 9.0, 34.0), t, goes + 2, 14, 0.35, VIOLET)
    return [root], frames


SYRINGE = 0.75        # the great needle of light, against the lengths given below


def needle(first, last):
    """A great needle of violet light comes down at a slant on that one, and bursts, in that one's space."""
    root, frames, t, rng = begun(first, last, 932)
    lands = 14
    goal = np.array([0.0, 8.0, 1.5])
    way = unit((-0.62, -0.70, 0.34))            # from over them, slanting across the camera that sees it
    side = unit(np.cross(way, (0.66, 0.18, 0.73)))
    u = np.clip((t - 2) / (lands - 2), 0, 1)
    back = 32.0 * (1 - u ** 2.0) - 4.0 * smooth(lands, lands + 8, t)
    tip = goal - way * back[:, None]
    there = smooth(0, 5, t) * (1 - smooth(lands + 9, lands + 18, t))
    turn = angles_of(frame_of(way))

    def bar(name, lag, off, long, wide, colour, turn):
        part = root.add(Part(name, turn=turn))
        plume(part, 1.0, wide / long, colour)
        long = long * SYRINGE
        part.track = {"pos": tip - way * (lag * SYRINGE) + side * (off * SYRINGE),
                      "scale": np.stack([long * there, long * there, long * there], axis=1)}

    def along(name, lag, long, wide, colour, off=0.0):
        bar(name, lag + long * 0.5, off, long, wide, colour, turn)

    def athwart(name, lag, long, wide, colour):
        bar(name, lag, 0.0, long, wide, colour, angles_of(frame_of(side)))
    for k, off in enumerate((-3.2, 3.2)):                   # the sides of its glass, its ends and its thumb bar
        along(f"glass{k}", 10.0, 17.0, 0.7, PALE, off)
    athwart("front end", 11.0, 6.8, 0.9, WHITE)
    athwart("back end", 26.5, 9.0, 1.0, WHITE)
    athwart("thumb", 33.0, 8.0, 1.2, PALE)
    along("steel", 0.0, 13.0, 0.9, SILVER)                  # the needle
    along("steel heart", 0.0, 12.0, 0.4, WHITE)
    along("barrel", 11.0, 15.0, 6.4, DEEP)                  # the glass behind it, and what is in it
    along("fluid", 11.5, 14.0, 5.4, VIOLET)
    along("rod", 24.0, 9.0, 1.2, SILVER)
    for k, (lag, reach) in enumerate(((12.0, 3.6), (24.5, 3.8), (33.0, 3.4))):       # its brass, as rings of light
        holder = root.add(Part(f"collar{k}", turn=angles_of(frame_of(way) @ np.array([[0, -1, 0], [1, 0, 0],
                                                                                     [0, 0, 1.0]]))))
        holder.track = {"pos": tip - way * (lag * SYRINGE), "scale": np.stack([there, there, there], axis=1)}
        wide = np.full(frames, reach * SYRINGE + 0.4)
        hoop(holder, f"collar{k} r", (0, 0, 0), PALE, wide, wide * 0.72, sides=16, around=3)
    flash(root, "strikes", goal, t, lands, 8.0, 1, 14, tints=(WHITE, VIOLET))
    sparks(root, "spark", goal, t, lands, 18, 17, rng, size=(0.9, 1.9), tints=(WHITE, VIOLET))
    ring(root, "bursts ", goal, t, lands, 15.0, 13, VIOLET, 26)
    ring(root, "again ", goal, t, lands + 4, 10.0, 12, PALE, 22)
    wave(root, "ground", (0.0, 0.5, 0.0), t, lands, 17, 15, dim(VIOLET, 0.8))
    for k in range(10):                 # drops of it, thrown out
        a = 2 * math.pi * (k + rng.uniform(0, 0.5)) / 10
        out = unit((math.sin(a), rng.uniform(0.3, 1.0), math.cos(a)))
        tongue = root.add(Part(f"gout{k}", turn=angles_of(frame_of(out))))
        plume(tongue, 1.0, 0.22, VIOLET if k % 2 else PALE)
        v = np.clip((t - lands) / rng.uniform(10, 15), 0, 1)
        long = rng.uniform(6, 10) * ease_out(v * 2, 2.0) * (v > 0) * (v < 1) * (1 - 0.6 * v)
        tongue.track = {"pos": goal + out * (13.0 * ease_out(v, 1.6))[:, None],
                        "scale": np.stack([long, long, long], axis=1)}
    return [root], frames


# --- cold compress --------------------------------------------------------------------------------

def frost(first, last):
    """Frost pours out of his bag and rolls over the party's ground, with ice and falling snow."""
    root, frames, t, rng = begun(first, last, 941)
    mouth = path_of("compress", "bag", MOUTH, first, frames)
    inside = path_of("compress", "bag", BAG + (0.0, -BAG_DEEP * 0.45, 0.0), first, frames)
    opens = 31 - first
    heart = root.add(Part("inside"))
    bloom(heart, "glow", 1.0, FROST)
    glow = 1.8 * smooth(opens, opens + 6, t) * (1 - smooth(80 - first, 88 - first, t))
    heart.track = {"pos": mouth * 0.7 + inside * 0.3, "scale": np.repeat(glow[:, None], 3, axis=1)}
    for k in range(6):                  # a breath of cold while he peers in
        begin = opens + 3 * k
        u = np.clip((t - begin) / 20, 0, 1)
        where = mouth + np.stack([rng.uniform(-3, 3) * u, 5.0 * u, rng.uniform(-2, 2) * u], axis=1)
        puff(root, f"breath{k}", where, 2.4 * np.sin(math.pi * u) ** 0.8, dim(FROST, 0.3))
    pours = moves.SHAKES[0] - first
    for k in range(34):                 # out of the bag, down, and away over the ground
        begin = pours + 0.55 * k
        start = mouth[min(int(begin), frames - 1)]
        x, z = UNDER[k % 4]
        goal = np.array([x + rng.uniform(-9, 9), rng.uniform(1.5, 5.5), z + rng.uniform(-9, 7)])
        u = np.clip((t - begin) / rng.uniform(16, 22), 0, 1)
        go = u ** 0.9
        where = start + (goal - start) * go[:, None]
        where[:, 1] = start[1] + (goal[1] - start[1]) * np.minimum(go * 2.2, 1) ** 0.7
        stay = 1 - smooth(frames - 20, frames - 3, t)
        big = rng.uniform(10.0, 15.0) * (0.12 + 0.85 * go) * (t > begin) * stay
        puff(root, f"cold{k}", where, big, dim((PALE, FROST, VIOLET)[k % 3], 0.3))
    for k in range(16):                 # ice that shoots up out of the ground where it has passed
        x, z = UNDER[k % 4]
        at = np.array([x + rng.uniform(-9, 9), 0.0, z + rng.uniform(-7, 7)])
        way = unit((rng.uniform(-0.45, 0.45), 1.0, rng.uniform(-0.45, 0.45)))
        spike = root.add(Part(f"spike{k}", turn=angles_of(frame_of(way))))
        plume(spike, 1.0, 0.20, FROST)
        plume(spike, 0.75, 0.07, WHITE)
        begin = pours + 14 + rng.uniform(0, 9)
        long = rng.uniform(8, 14) * ease_out((t - begin) / 5, 2.0) * (t > begin)
        long *= 1 - smooth(frames - 12, frames - 2, t)
        spike.track = {"pos": at + way * (0.45 * long)[:, None], "scale": np.stack([long, long, long], axis=1)}
    for k in range(3):
        wave(root, f"over{k}", (0.0, 0.6, 74.0), t, pours + 15 + 7 * k, 46 - 8 * k, 20, dim(FROST, 0.7), sides=32)

    def snows(k, own, u):
        x, z = UNDER[k % 4]
        return np.stack([x + 22 * (own[0] - 0.5) + 2.5 * np.sin(6 * u + k), 26 + 8 * own[2] - (24 + 6 * own[3]) * u,
                         z + 20 * (own[1] - 0.5) + 2.0 * np.cos(5 * u + k)], axis=1)
    motes(root, "snow", t, 34, rng, snows, (WHITE, PALE, FROST), size=(0.7, 1.5), begins=(pours + 8, pours + 24),
          lasts=(18, 24))

    def crystals(k, own, u):
        x, z = UNDER[k % 4]
        return np.stack([x + 20 * (own[0] - 0.5) + 0 * u, 1 + (7 + 10 * own[2]) * u,
                         z + 16 * (own[1] - 0.5) + 0 * u], axis=1)
    motes(root, "crystal", t, 20, rng, crystals, (WHITE, FROST, VIOLET), size=(1.0, 2.0),
          begins=(pours + 14, pours + 28),
          lasts=(12, 20))
    return [root], frames


# --- his end --------------------------------------------------------------------------------------

def passing(first, last):
    """He folds up, topples, and goes as embers and violet motes."""
    root, frames, t, rng = begun(first, last, 951)
    kneels, down = moves.KNEELS_AT - first, moves.DOWN_AT - first
    watch = path_of("fall", "fob", WATCH_AT, first, frames)
    glint(root, "watch", watch + (0.0, 0.0, 0.8), t, 58 - first, 1.4, 3, 12, (WHITE, SILVER))
    needle = path_of("fall", "syr", along_tube(1.0), first, frames)
    sparks(root, "spill", needle[min(32 - first, frames - 1)], t, 32 - first, 7, 5.0, rng, size=(0.5, 1.1),
           tints=(PALE, VIOLET))
    dust(root, "knees", (0.0, 0.0, 0.0), t, kneels, 8, 11, 4.5, rng)
    dust(root, "dust", (7.0, 0.0, 2.0), t, down, 10, 14, 5.5, rng)
    wave(root, "ground", (5.0, 0.5, 1.0), t, down, 13, 14, dim(VIOLET, 0.7))
    goes = 114 - first

    def away(k, own, u):                # he was one of a ghost ship's crew
        x = -3 + 17 * own[0] + 1.6 * np.sin(u * 5 + k)
        return np.stack([x, 1 + (12 + 24 * own[2]) * u ** 1.2, 1 + 8 * (own[1] - 0.5) + 1.6 * np.cos(u * 4 + k)],
                        axis=1)
    motes(root, "away", t, 30, rng, away, (VIOLET, PALE, DEEP), size=(0.9, 2.0), begins=(goes - 4, goes + 14),
          lasts=(22, 32))
    glow = root.add(Part("glow", (5.0, 3.0, 1.0)))
    bloom(glow, "glow", 13.0, dim(DEEP, 0.7))
    glow.track = {"scale": np.repeat(pulse(t, goes, 8, 30)[:, None], 3, axis=1)}
    return [root], frames


# Each light: what makes it, and the frames of its scene it is shown for.
SHOWN = {
    "arrival": (arrival, 0, 120), "flicks": (flicks, 34, 70), "cuts": (cuts, 0, 34), "ticking": (ticking, 18, 92),
    "mist": (mist, 0, 60), "dosing": (dosing, 18, 76), "needle": (needle, 0, 38), "frost": (frost, 28, 110),
    "passing": (passing, 24, 168),
}

# Each shot: its first and last frame, then (frame, eye, target); between those it glides (shots.py).
SHOTS = {
    # Bedside Manner: near on the swinging watch, the mask behind it
    "the watch": (0, 58, [(0, (13, 18, 34), (0, 14, 1)), (26, (10, 17, 27), (1.8, 16.5, 4)),
                          (58, (6, 17, 27), (1.5, 17, 4))]),
    # and before the one it is meant for, who grows heavy
    "grows heavy": (58, 104, [(58, (15, 13, 36), (0, 9, 0)), (104, (8, 11, 30), (0, 9, 0))]),
    # The Operation: near on needle and beak, then back for the lunge
    "the needle": (0, 56, [(0, (-18, 18, 25), (-1, 16.5, 2)), (30, (-13, 19, 23), (-1, 17.5, 3)),
                           (44, (-30, 15, 20), (0, 13, 3)), (56, (-32, 14, 24), (0, 13, 6))]),
    # and it comes down on them
    "goes in": (56, 94, [(56, (38, 21, 45), (6, 19, -3)), (70, (32, 17, 38), (2, 12, -1)),
                         (94, (26, 13, 32), (0, 9, 0))]),
    # Cold Compress: near on the bag and the mask, then from behind him after the frost
    "looks in": (0, 56, [(0, (15, 17, 37), (1, 14.5, 2)), (34, (14, 22, 27), (1.5, 16, 4)),
                         (56, (16, 20, 29), (1.5, 16, 4))]),
    "rolls over": (56, 112, [(56, (38, 34, -36), (0, 6, 46)), (112, (32, 42, -44), (0, 5, 54))]),
    # his end
    "ends": (0, 170, [(0, (-16, 15, 44), (0, 14.5, 0)), (44, (-9, 16, 37), (0, 15.5, 1)),
                      (84, (-10, 14, 40), (0, 11, 0)), (116, (2, 16, 40), (4, 4, 2)), (170, (4, 20, 40), (4, 8, 2))]),
}
MIDDLE, NEAREST = (0.0, 13.0, 0.0), 22.0       # of him, and how near an eye may come to him
