"""A mist shade's light: the mist it rises from, its bite, its hush, and what is left of it.

As Kiri-orochi's (kiri_lights.py), and smaller. A shade is SIZE as large as its numbers say (shade_moves.py).
"""

import numpy as np

import shade_moves as moves
from bones import Rig
from kiri_body import MOUTH
from kiri_lights import DEEP, HAZE, MISTS, PALE, puffs, rising, rolling
from lights import WHITE, across, begun, flash, motes, ribbon, wave
from pearl_file import Part
from pearl_flight import smooth
from pearl_pieces import closing, dim, ease_out, hoop, pulse
from shade_body import joints
from twin_lights import bloom, jaws

GLIMMER = (0.40, 0.92, 1.0)     # of its eyes


def mouth(motion, first, last):
    path = moves.where(Rig(joints()), motion, "head", MOUTH)[:, 0]
    return path[np.minimum(np.arange(first, last + 1), len(path) - 1)]


def rises(first, last):
    """The mist gathers on its place, and stands up."""
    root, frames, t, rng = begun(first, last, 621)
    up = moves.IT_RISES - 14
    wave(root, "ring", (0.0, 0.5, 0.0), t, up, 30, 22, HAZE, sides=24)
    puffs(root, "puff", t, 14, rng, rolling((0, 0, 0), 5, 20), (0, up + 8), (20, 32), (7, 11))
    puffs(root, "climbs", t, 10, rng, rising((0, 0, 0), 9, 26), (up, up + 10), (18, 28), (4, 8))
    path = mouth("come", first, last)
    flash(root, "eyes", path + (0, 2.4, -2.0), t, 40, 6.0, 2, 12, tints=(WHITE, GLIMMER))
    return [root], frames


def maw(first, last):
    """Its bite, on the one it means: jaws of mist, which shut ten frames on."""
    return jaws("mist", first, last)


REACHES = np.array([0.0, 11.0, 60.0])   # where the one it means stands: a shade is a row nearer than its master


def hushes(first, last):
    """Hushing Mist: rings of breath that make no sound go out to the one it means."""
    root, frames, t, rng = begun(first, last, 623)
    path, leaves = mouth("hush", first, last), moves.HUSH_LEAVES - first
    start = path[leaves]
    way = REACHES - start
    flash(root, "breath", path, t, leaves - 2, 7.0, 3, 16, tints=(PALE, HAZE))
    for k in range(5):
        u = np.clip((t - leaves - 3 * k) / 13, 0, 1)
        ring = root.add(Part(f"ring{k}", (0, 0, 0), across(way)))
        wide = (1.5 + 7.5 * u) * (u > 0) * (u < 1)
        hoop(ring, "ring", (0, 0, 0), (HAZE, dim(PALE, 0.7))[k % 2], wide, wide * 0.62, sides=20, around=3)
        ring.track = {"pos": start + way * u[:, None]}

    def goes(k, own, u):
        off = np.array([own[0] - 0.5, own[1] - 0.5, 0.0]) * 13
        return start + way * u[:, None] + off * u[:, None]
    puffs(root, "puff", t, 14, rng, goes, (leaves, leaves + 12), (14, 20), (5, 9))
    return [root], frames


def hushed(first, last):
    """What it does to the one it meant, in that one's space: mist closes round that one's voice, and stays shut."""
    root, frames, t, rng = begun(first, last, 624)
    voice = np.array([0.0, 14.0, 0.0])
    for k in range(3):
        u = np.clip((t - 3 * k) / 11, 0, 1)
        wide = (19 - 14.5 * ease_out(u, 1.8)) * (t > 3 * k) * (1 - closing(24 + 2 * k, 32 + 2 * k, t))
        hoop(root, f"ring{k}", tuple(voice + (0, 2.4 * (k - 1), 0)), (HAZE, PALE, DEEP)[k], wide, wide * 0.72,
             sides=24, around=3)
    shut = root.add(Part("shut", tuple(voice)))         # a stroke before and behind, as one crosses out a word
    for z in (5.2, -5.2):
        for s in (1, -1):
            line = [(-4.6 + 9.2 * f, s * (-2.6 + 5.2 * f), z) for f in np.linspace(0, 1, 6)]
            ribbon(shut, line, [0.2, 0.8, 1.0, 1.0, 0.8, 0.2], [dim(PALE, 0.9)] * 6, np.ones(3))
    there = smooth(12, 15, t) * (1 - closing(24, 34, t))
    shut.track = {"scale": np.stack([there * (1.5 - 0.5 * smooth(12, 16, t))] * 3, axis=1)}
    flash(root, "flash", voice, t, 13, 9.0, 1, 10, tints=(WHITE, HAZE))
    puffs(root, "puff", t, 10, rng, rolling((0, 9.0, 0), 4, 11), (0, 12), (18, 26), (5, 8))
    return [root], frames


def gone(first, last):
    """It comes apart, and its eyes go out."""
    root, frames, t, rng = begun(first, last, 625)
    puffs(root, "puff", t, 18, rng, rising((0, 0, 0), 12, 26), (0, 26), (24, 36), (7, 12), MISTS)
    wave(root, "ring", (0.0, 0.5, 0.0), t, 18, 26, 20, HAZE, sides=24)

    def place(k, own, u):
        a, r = 6.28 * own[0], 3 + 8 * own[1]
        return np.stack([np.sin(a + u) * r, 4 + (16 + 18 * own[2]) * u, np.cos(a + u) * r], axis=1)
    motes(root, "mote", t, 12, rng, place, (WHITE, GLIMMER, HAZE), (1.2, 2.4), (22, 34), (8, 28))
    glow = root.add(Part("glow", (0.0, 6.0, 2.0)))
    bloom(glow, "glow", 13.0, dim(HAZE, 0.6))
    glow.track = {"scale": np.repeat(pulse(t, 12, 8, 26)[:, None], 3, axis=1)}
    return [root], frames


SHOWN = {"rises": (rises, 0, 70), "maw": (maw, 0, 26), "hushes": (hushes, 24, 64), "hushed": (hushed, 0, 36),
         "gone": (gone, 26, 92)}
SHOTS = {
    # Hushing Mist: from behind its shoulder, after its breath
    "breathes": (16, 74, [(16, (-36, 34, -30), (3, 16, 32)), (74, (-32, 31, -33), (3, 13, 38))]),
    # its end: its fade needs a camera of the scene's own (docs/modding/models.md, "Its scenes")
    "ends": (0, 104, [(0, (26, 18, 54), (0, 18, 2)), (30, (24, 17, 54), (0, 20, 2)), (104, (18, 22, 52), (0, 9, 2))]),
}
MIDDLE, NEAREST = (0.0, 14.0, 0.0), 34.0
