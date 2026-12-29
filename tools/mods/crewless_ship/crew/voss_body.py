"""Copper Voss: his skin and his mask painted, his brush of red hair, apron, tool belt, boiler, great hand of copper
with its three lamps, spanner and yellow lantern, on his bones.

The lamps: each is one part of its own (lamp1, lamp2, lamp3, from the thumb's side), a bright glass with a glow before
it, hidden until the fight's program shows it. They hang on the joint "gauge" with the dark glasses under them, so
that all of it goes when the gauge bursts at his end.
"""

import math

import numpy as np

import voss_shape as shape
from voss_shape import ELBOW, ELBOWL, FORE, FRAME, HANDLE, SHOULDERL, SLIT, WRIST, WRISTL
from people import HALF, small      # noqa: I001  (it finds the folder of the next)
from bones import Rig, hand_at_rest, unit
from gear import Patches, Things, lay, step_of, wear
from paint import Sheet, mix, noise, opaque, smooth, tone
from pearl_file import Paint, Part
from pearl_textures import Picture, light_at, lights
from trims import across, gold, plain, wood

SKIN, GEAR = 512, 512
AIM = (0.0, 20.0, 2.0)
FIST = 1.2          # his right glove, against its clay
BACK = hand_at_rest(ELBOWL, WRISTL, 1)      # the copper hand's axes at rest: to the thumb, along it, out of its back
BIG = 1.24          # his copper hand against its clay
THICK = np.array([1.18, 1.0, 1.18])      # and his forearm, round
ASKED = {"LAMP": "lamp1"}   # in enemies.lua: the first of the three parts his program shows and hides
LANTERN = np.array([-6.1, 15.4, 3.6])


def great(p):
    """A point of the copper hand's own space, where it is at rest."""
    return BACK @ (np.asarray(p, float) * BIG) + WRISTL


def arm(p):
    """A point of the forearm's own space: the same axes, from the elbow."""
    return BACK @ np.asarray(p, float) + ELBOWL


# Each finger: (where its hinge is in the hand, the way it goes on, its size). The thumb is the last.
def _finger(at, way, size):
    y = unit(way)
    z = unit(np.array([0.0, 0.0, 1.0]) - y * y[2])
    return np.array(at, float), np.column_stack([np.cross(y, z), y, z]), size


FINGERS = [_finger((2.35, 5.7, 0.15), (0.06, 1.0, 0.0), 1.0), _finger((0.0, 5.85, 0.2), (0.0, 1.0, 0.0), 1.1),
           _finger((-2.35, 5.7, 0.15), (-0.06, 1.0, 0.0), 0.97), _finger((3.5, 2.3, -0.9), (0.72, 0.68, -0.14), 0.95)]
BONE = 3.2          # from a finger's hinge to its next
FINGER_JOINTS = ("f1", "f2", "f3", "th")
THUMB_TO = unit((-0.45, 0.15, -1.0))        # in the hand: where the thumb closes to

GAUGE = np.array([0.0, 2.9, 2.35])          # the plate of the gauge, on the back of the hand
LAMPS = [GAUGE + (x, 0.0, 0.35) for x in (2.05, 0.0, -2.05)]

# pistons over the elbow: (where its barrel is fixed above, where its rod is fixed below), before and behind
UPPER, LOWER = unit(ELBOWL - SHOULDERL), unit(WRISTL - ELBOWL)
PISTONS = [(SHOULDERL + UPPER * 2.4 + (0.3, 0.2, z), ELBOWL + LOWER * 3.6 + BACK[:, 0] * z * 0.95 + (0.0, 0.0, 0.0))
           for z in (2.1, -2.1)]

BOILER = np.array([0.0, 22.6, -7.2])
CHIMNEY = np.array([-2.8, 26.5, -7.5])      # where it leaves the boiler; its mouth is CHIMNEY_TOP
CHIMNEY_TOP = np.array([-5.1, 37.4, -8.4])
VALVE = np.array([2.3, 28.4, -6.6])
FIRE_DOOR = BOILER + (0.0, -1.6, -3.55)

SPANNER_HAND = hand_at_rest(ELBOW, WRIST, -1)
SPANNER_WAY = -SPANNER_HAND[:, 0]           # from the fist to the spanner's jaws: the thumb's side
GRIP = FRAME.held(HANDLE, -1, FIST)
FLY_AT = np.array([0.0, 20.0, 9.0])         # where the spanner's copy is built; voss_moves.py throws it
PUFFS = 7
PUFF_AT = np.array([0.0, 44.0, 0.0])


def joints():
    out = FRAME.joints()
    out["slit"] = ("head", (0.0, SLIT, 4.0), ())
    out["brush"] = ("head", (0.0, 34.6, -0.6), HALF)
    for k, (at, turn, size) in enumerate(FINGERS):
        name = FINGER_JOINTS[k]
        out[name + "a"] = ("handL", tuple(great(at)), ())
        out[name + "b"] = (name + "a", tuple(great(at + turn[:, 1] * BONE * size)), ())
    out["ram"] = ("foreL", tuple(WRISTL), ())
    out["gauge"] = ("handL", tuple(great(GAUGE)), ())
    for k, (above, below) in enumerate(PISTONS):
        out[f"cyl{k + 1}"] = ("armL", tuple(above), ())
        out[f"rod{k + 1}"] = ("foreL", tuple(below), ())
    out["boiler"] = ("chest", tuple(BOILER), ())
    out["cap"] = ("boiler", tuple(CHIMNEY_TOP), ())
    out["valve"] = ("boiler", tuple(VALVE), ())
    out["apron1"] = ("pelvis", (0.0, 14.6, 3.4), HALF)
    out["apron2"] = ("apron1", (0.0, 10.8, 3.8), HALF)
    out["lantern"] = ("pelvis", tuple(LANTERN), ())
    out["spanner"] = ("handR", tuple(GRIP), ())
    out["fly"] = ("base", tuple(FLY_AT), ())
    for k in range(PUFFS):
        out[f"puff{k}"] = ("base", tuple(PUFF_AT), ())
    return out


# --- his skin, his suit, his mask and his boots -----------------------------------------------------

STUFFS = ("suit", "sleeve", "arm", "glove", "pants", "boot", "toe", "skin")


def hangs(name, side, p):
    """The parts the corners of a piece hang on."""
    if name == "fist":
        return ["handR" if q[1] > -0.3 else "handR~0.5" if q[1] > -1.3 else "foreR" for q in p]
    if name in ("head", "mask"):
        return ["head"] * len(p)
    out = []
    for q, what in zip(p, nearest(p)):
        s, m = ("L", q) if q[0] > 0 else ("R", q * (-1, 1, 1))
        if what in ("sleeve", "arm", "glove") and m[0] > 5.0:
            out.append(FRAME.arm_part("R", m))
        elif what in ("pants", "boot", "toe") and q[1] < 14.2:
            out.append(FRAME.leg_part(s, m))
        else:
            out.append(FRAME.back_part(q[1]))
    return out


def nearest(p):
    return [STUFFS[k] for k in CLAY.nearest(p, STUFFS)]


def placed(name, side, p, n):
    if name != "fist":
        return p, n
    r = hand_at_rest(ELBOW, WRIST, side)
    return p * FIST @ r.T + WRIST * (side, 1, 1), n @ r.T


FLESH = tone(0.46, 0.19, 0.14), tone(0.87, 0.54, 0.38), tone(1.0, 0.76, 0.56)
MUSTARD = tone(0.34, 0.17, 0.05), tone(0.79, 0.53, 0.09), tone(0.99, 0.82, 0.30)
IRON = tone(0.045, 0.05, 0.075), tone(0.20, 0.21, 0.27), tone(0.50, 0.53, 0.62)
STEEL = tone(0.20, 0.22, 0.28), tone(0.55, 0.59, 0.66), tone(0.93, 0.95, 0.98)
LEATHER = tone(0.10, 0.045, 0.03), tone(0.37, 0.19, 0.10), tone(0.64, 0.41, 0.22)
BOOT = tone(0.05, 0.03, 0.03), tone(0.20, 0.12, 0.09), tone(0.46, 0.32, 0.24)
COPPER = tone(0.25, 0.07, 0.05), tone(0.76, 0.35, 0.16), tone(1.0, 0.72, 0.45)
BRASS = tone(0.34, 0.17, 0.06), tone(0.78, 0.52, 0.20), tone(1.0, 0.88, 0.56)
GREEN = tone(0.20, 0.55, 0.45)
RED_HAIR = tone(0.36, 0.08, 0.03), tone(0.86, 0.30, 0.08), tone(1.0, 0.62, 0.24)
INK = tone(0.07, 0.045, 0.06)


def stuff(spots, table, colours, grain=0.2, size=9.0, up=0.22):
    dark, middle, light = colours
    lit = np.clip(0.08 + 0.80 * spots.open ** 1.25 + up * spots.way[:, 1] + grain * (spots.cloth(table, size) - 0.5),
                  0, 1)
    out = mix(mix(dark, middle, smooth(0.05, 0.6, lit)), light, 0.85 * smooth(0.58, 1.0, lit))
    return out * (0.62 + 0.38 * smooth(0.1, 0.8, spots.near))[:, None]


def grimed(out, spots, table, much, colour=(0.40, 0.33, 0.30)):
    """Oil and soot."""
    blot = smooth(0.55, 0.74, spots.cloth(table, 13.0, 3)) * (0.6 + 0.4 * spots.cloth(table, 3.5, 5)) * much
    return mix(out, out * colour, blot)


def paint_body(spots, table):
    p = spots.at
    near = np.array(nearest(p))
    x, y, z = np.abs(p[:, 0]), p[:, 1], p[:, 2]
    suit = grimed(stuff(spots, table, MUSTARD, 0.3, 10.0), spots, table, 0.55)
    coats = {"suit": suit, "sleeve": suit, "pants": suit, "skin": stuff(spots, table, FLESH, 0.14),
             "arm": grimed(stuff(spots, table, FLESH, 0.14), spots, table, 0.8),
             "glove": stuff(spots, table, LEATHER, 0.3), "boot": stuff(spots, table, BOOT, 0.4),
             "toe": stuff(spots, table, IRON, 0.3, up=0.35)}
    out = np.zeros((len(p), 3))
    for name, coat in coats.items():
        out = np.where((near == name)[:, None], coat, out)
    cloth = np.isin(near, ("suit", "pants", "sleeve"))
    seam = smooth(0.11, 0.04, np.abs(x - 3.4)) * (y < 24.5) * (z < 0) + smooth(0.10, 0.03, x) * (z < 0)
    out = mix(out, out * 0.45, cloth * seam)
    for at, half in (((-4.2, 9.2, 3.0), (1.5, 1.2)), ((3.0, 12.0, -3.0), (1.3, 1.1))):     # patches
        q = np.maximum(np.abs(p[:, 0] - at[0]) / half[0], np.abs(y - at[1]) / half[1])
        on = cloth * (np.abs(z - at[2]) < 2.2)
        out = np.where((on & (q < 1))[:, None], stuff(spots, table, LEATHER, 0.35), out)
        out = mix(out, tone(0.95, 0.85, 0.55), on * smooth(0.09, 0.04, np.abs(q - 0.82))
                  * (np.sin((p[:, 0] + y) * 10) > -0.2))
    boot = near == "boot"
    a = np.arctan2(x - 4.0, z)
    out = mix(out, out * 0.5, boot * smooth(0.16, 0.05, np.abs(y - 4.5 - 0.3 * np.sin(2 * a))))
    strap = boot * smooth(0.45, 0.34, np.abs(y - 5.6))
    out = mix(out, LEATHER[1], strap)
    out = mix(out, BRASS[1], strap * smooth(0.45, 0.36, np.abs(a - 0.2)))
    out = mix(out, stuff(spots, table, LEATHER), boot * smooth(6.7, 6.9, y))
    toe = near == "toe"
    for k in (-0.9, 0.0, 0.9):
        dot = np.hypot((x - 4.5) - k, z - 3.5 + 0.35 * k * k)
        out = mix(out, STEEL[2], toe * smooth(0.22, 0.12, dot) * (y > 2.4))
    return mix(out, tone(0.05, 0.035, 0.03), smooth(0.78, 0.66, y) * np.isin(near, ("boot", "toe")))


def paint_head(spots, table):
    """Ruddy, with a stubble of copper on his chin, and a mouth set hard."""
    out, p = stuff(spots, table, FLESH, 0.12, 8.0), spots.at
    x, y, z = np.abs(p[:, 0]), p[:, 1], p[:, 2]
    inner = spots.clay.far(p, only=("inear",)) < 0.14
    out = mix(out, out * (0.82, 0.48, 0.45), 0.9 * inner * (x > 3.6))
    stub = smooth(30.6, 29.6, y) * smooth(0.6, 1.8, z)
    out = mix(out, RED_HAIR[1] * 0.8, stub * (0.25 + 0.6 * (spots.cloth(table, 1.1, 2) > 0.52)))
    mouth = 29.62 + 0.05 * x * x
    out = mix(out, INK, 0.92 * smooth(0.2, 0.09, np.abs(y - mouth)) * (x < 1.55) * smooth(1.8, 2.4, z))
    teeth = smooth(0.13, 0.07, np.abs(y - mouth + 0.05)) * (x < 1.0) * smooth(2.2, 2.7, z) * (p[:, 0] > -0.2)
    out = mix(out, tone(0.98, 0.92, 0.76), teeth)
    hair = (y > 33.6 - 0.55 * np.clip(-z, 0, 3)) & (z < 1.6)        # cropped close behind the mask
    hair |= (z < -2.2) & (y > 30.4) & (x < 2.6)
    crop = mix(RED_HAIR[0], RED_HAIR[1], spots.cloth(table, 1.3, 4))
    return mix(out, crop, 0.92 * hair * (x < 3.5))


def paint_mask(spots, table):
    """Dark iron: rivets round it, scratches, soot, and the dark of the slit."""
    out, p = stuff(spots, table, IRON, 0.45, 7.0, up=0.3), spots.at
    x, y, z = np.abs(p[:, 0]), p[:, 1], p[:, 2]
    brow = spots.clay.far(p, only=("brow",)) < 0.08
    out = np.where(brow[:, None], stuff(spots, table, BRASS, 0.25, up=0.35), out)
    scratch = smooth(0.09, 0.02, np.abs(((y * 1.7 + p[:, 0] * 0.9) % 3.1) - 1.5)) * (spots.cloth(table, 5.0, 7) > 0.6)
    out = mix(out, IRON[2], 0.7 * scratch)
    out = mix(out, tone(0.42, 0.22, 0.14), 0.55 * smooth(0.6, 0.78, spots.cloth(table, 8.0, 4)) * (y < 31.2))
    inside = (x < 2.95) & (np.abs(y - SLIT) < 0.92) & (z < 4.9) & (z > 1.5)
    out = np.where(inside[:, None], tone(0.11, 0.055, 0.03), out)       # dark when the pane before it is gone
    lip = (x < 3.4) * smooth(0.28, 0.12, np.abs(np.maximum(np.abs(y - SLIT) - 0.95, x - 3.0))) * (z > 2.5)
    out = mix(out, INK, 0.85 * lip * ~brow)
    for k in range(-2, 3):                      # the vents before his mouth
        slot = smooth(0.17, 0.09, np.abs(p[:, 0] - 0.62 * k)) * smooth(0.55, 0.42, np.abs(y - 30.15)) * (z > 2.5)
        out = mix(out, INK, slot * (np.abs(k) > 0))
    for rx, ry in ((0.7, 35.0), (2.2, 34.9), (3.3, 33.9), (3.3, 31.2), (2.9, 29.5), (1.4, 29.0), (0.0, 35.1),
                   (0.0, 31.3)):
        d = np.hypot(x - rx, y - ry) * (1 + 5 * (z < 1.0))
        out = mix(out, INK, 0.8 * smooth(0.36, 0.26, d))
        out = mix(out, BRASS[1], smooth(0.24, 0.16, d))
        out = mix(out, BRASS[2], smooth(0.11, 0.05, np.hypot(x - rx + 0.05, y - ry - 0.08)))
    return out


def paint_fist(spots, table):
    out, y = stuff(spots, table, LEATHER, 0.35), spots.at[:, 1]
    return mix(out, out * 0.5, smooth(0.12, 0.05, np.abs(y - 0.2)))


def copper(spots, table):
    """Beaten copper, rubbed bright where it is touched and green where it is not."""
    out = stuff(spots, table, COPPER, 0.5, 6.0, up=0.25)
    out = mix(out, COPPER[2], 0.35 * smooth(0.64, 0.82, spots.cloth(table, 4.0, 1)) * smooth(0.5, 0.9, spots.open))
    green = smooth(0.50, 0.68, spots.cloth(table, 6.0, 2)) * smooth(0.92, 0.55, spots.near)
    green += 0.55 * smooth(0.66, 0.80, spots.cloth(table, 3.0, 6))
    out = mix(out, GREEN * (0.55 + 0.45 * spots.open)[:, None], np.clip(green, 0, 0.85))
    dent = smooth(0.60, 0.74, spots.cloth(table, 2.2, 8))
    return mix(out, out * 0.72, 0.5 * dent)


def dot(out, d, size=0.34):
    """A rivet, d from its middle."""
    out = mix(out, INK, 0.75 * smooth(size * 1.45, size * 1.15, d))
    out = mix(out, COPPER[2], smooth(size, size * 0.65, d))
    return mix(out, tone(1.0, 0.94, 0.82), smooth(size * 0.45, size * 0.2, d))


def banded(spots, table, names=("band",)):
    """Copper, with its bands and hinges of darker metal."""
    p, out = spots.at, copper(spots, table)
    band = np.min([spots.clay.far(p, only=(n,)) for n in names], axis=0) < 0.09
    iron = stuff(spots, table, IRON, 0.4, 5.0, up=0.3)
    iron = mix(iron, GREEN * 0.8, 0.45 * smooth(0.55, 0.75, spots.cloth(table, 3.0, 9)))
    return np.where(band[:, None], iron, out)


def paint_gaunt(spots, table):
    p, out = spots.at, banded(spots, table)
    x, y, z = p[:, 0], p[:, 1], p[:, 2]
    a = np.arctan2(x, z)
    round_it = ((a / (2 * math.pi) * 9) % 1 - 0.5) * 2 * math.pi * 3.3 / 9
    for height in (1.4, FORE - 0.95):
        out = dot(out, np.hypot(round_it, y - height))
    seam = smooth(0.13, 0.05, np.abs(np.abs(a) - 1.9)) * (y > 2.0) * (y < FORE - 1.7)
    out = mix(out, out * 0.4, seam)
    plate = spots.clay.far(p, only=("plate",)) < 0.1
    for px, py in ((-0.7, 2.1), (0.7, 2.1), (-0.7, 4.4), (0.7, 4.4)):
        out = dot(out, np.where(plate, np.hypot(x - px, y - py), 9.0), 0.26)
    hollow = (np.hypot(x, z) < 2.55) & (y > FORE - 0.8)
    return np.where(hollow[:, None], INK, out)


def paint_palm(spots, table):
    p, out = spots.at, banded(spots, table)
    x, y, z = p[:, 0], p[:, 1], p[:, 2]
    for rx, ry in ((-2.7, 1.2), (2.7, 1.2), (-2.9, 4.6), (2.9, 4.6), (-1.0, 4.8), (1.0, 4.8), (0.0, 1.0)):
        out = dot(out, np.hypot(x - rx, y - ry) + 9 * (z < 0.6), 0.3)
    out = mix(out, out * 0.42, smooth(0.14, 0.06, np.abs(y - 1.6 - 0.1 * x * x * 0.3)) * (z > 0.6))
    pad = spots.clay.far(p, only=("pad",)) < 0.12
    return np.where(pad[:, None], stuff(spots, table, LEATHER, 0.45), out)


def paint_digit(spots, table):
    p, out = spots.at, banded(spots, table)
    for s in (-1, 1):
        d = np.hypot(p[:, 1], p[:, 2]) + 9 * (p[:, 0] * s < 0.5)
        out = dot(out, d, 0.4)
    return out


def paint_nail(spots, table):
    p, out = spots.at, paint_digit(spots, table)
    nail = spots.clay.far(p, only=("nail",)) < 0.1
    tip = stuff(spots, table, IRON, 0.3, 3.0, up=0.4)
    return np.where((nail & (p[:, 1] > 2.5))[:, None], tip, out)


COATS = {"body": paint_body, "head": paint_head, "mask": paint_mask, "fist": paint_fist, "gaunt": paint_gaunt,
         "palm": paint_palm, "digit_a": paint_digit, "digit_b": paint_nail}
CLAY = shape.body()

# --- leather, metals, glass ----------------------------------------------------------------------


def apron_cloth(h, w):
    """Heavy brown leather: burns, scuffs, a pocket and two rows of stitches; x goes round him, y down."""
    y, x = across(h, w)
    grain = noise(h, w, 14, 20, 21)
    out = mix(LEATHER[0] * 1.5, LEATHER[1] * 1.05, np.clip(0.55 + 1.2 * (grain - 0.45), 0, 1))
    out = mix(out, LEATHER[2], 0.6 * smooth(0.60, 0.80, noise(h, w, 8, 8, 22)))
    out = out * (1 + 0.20 * np.sin(x * 21 + 3 * noise(h, w, 3, 4, 23)) * smooth(0.5, 0.85, y))[..., None]
    burn = smooth(0.68, 0.78, noise(h, w, 11, 11, 24))
    out = mix(out, tone(0.09, 0.05, 0.04), burn * smooth(0.2, 0.6, y))
    edge = np.minimum(np.minimum(x, 1 - x) * 1.0, (1 - y) * 0.8)
    stitch = smooth(0.008, 0.003, np.abs(edge - 0.035)) * (np.sin((x + y) * 170) > -0.1)
    out = mix(out, tone(0.98, 0.82, 0.46), stitch)
    out = mix(out, out * 0.55, smooth(0.022, 0.006, edge))
    pocket = np.maximum(np.abs(x - 0.5) / 0.22, np.abs(y - 0.68) / 0.11)
    out = mix(out, out * 1.22, smooth(1.0, 0.96, pocket))
    out = mix(out, out * 0.4, smooth(0.07, 0.02, np.abs(pocket - 1.02)))
    out = mix(out, tone(0.98, 0.82, 0.46), smooth(0.04, 0.015, np.abs(pocket - 0.88)) * (np.sin((x + y) * 150) > 0))
    for px in (0.20, 0.80):
        out = dot(out.reshape(-1, 3), np.hypot(x - px, (y - 0.04) * 1.7).ravel(), 0.035).reshape(h, w, 3)
    return out


def leather(h, w):
    y, x = across(h, w)
    out = mix(LEATHER[0], LEATHER[1], 0.45 + 0.75 * noise(h, w, 8, 24, 31) * np.sin(np.clip(y, 0.04, 0.96)
                                                                                    * math.pi) ** 0.5)
    stitch = smooth(0.05, 0.03, np.abs(np.minimum(y, 1 - y) - 0.14)) * (np.sin(x * 150) > 0)
    return mix(out, tone(0.90, 0.74, 0.46), 0.8 * stitch)


def iron(h, w):
    y, x = across(h, w)
    out = mix(IRON[0], IRON[1] * 1.15, np.sin(np.clip(y, 0, 1) * math.pi) ** 2)
    return mix(out, IRON[2] * 1.2, 0.6 * smooth(0.10, 0.0, np.abs(y - 0.34))) * \
        (0.86 + 0.24 * noise(h, w, 10, 10, 32))[..., None]


def steel(h, w):
    y, x = across(h, w)
    out = mix(STEEL[0], STEEL[1], 0.5 + 0.5 * np.cos((x - 0.3) * 4 * math.pi))
    out = mix(out, STEEL[2], 0.85 * smooth(0.10, 0.02, np.abs(y - 0.32)))
    return out * (0.82 + 0.3 * noise(h, w, 6, 14, 33))[..., None]


def copper_sheet(h, w):
    """Copper for the pipes: y along, x round, a long gleam and green where it sits."""
    y, x = across(h, w)
    round_it = 0.5 + 0.5 * np.cos((x - 0.3) * 2 * math.pi)
    out = mix(COPPER[0], COPPER[1], round_it)
    out = mix(out, COPPER[2], smooth(0.82, 1.0, round_it))
    return mix(out, GREEN, 0.65 * smooth(0.56, 0.74, noise(h, w, 9, 7, 34)))


def boiler_iron(h, w):
    """The boiler's plates: blued iron, two seams of rivets, soot above and rust below."""
    y, x = across(h, w)
    round_it = 0.5 + 0.5 * np.cos((x * 2 - 0.3) * 2 * math.pi)
    out = mix(tone(0.08, 0.10, 0.14), tone(0.30, 0.36, 0.44), round_it)
    out = mix(out, tone(0.62, 0.70, 0.78), smooth(0.90, 1.0, round_it))
    out = mix(out, tone(0.46, 0.22, 0.10), 0.7 * smooth(0.55, 0.75, noise(h, w, 9, 14, 35)) * smooth(0.5, 0.9, y))
    out = mix(out, tone(0.06, 0.055, 0.06), 0.6 * smooth(0.5, 0.72, noise(h, w, 6, 9, 36)) * smooth(0.4, 0.0, y))
    for height in (0.36, 0.64):
        out = mix(out, out * 0.45, smooth(0.014, 0.005, np.abs(y - height)))
        d = np.hypot((((x * 12) % 1) - 0.5) / 12 * 2.6, y - height - 0.045)
        out = mix(out, tone(0.72, 0.76, 0.82), smooth(0.022, 0.012, d))
    return out


def brush(h, w):
    """A tuft of his hair from its root to its tip."""
    y, x = across(h, w)
    out = mix(RED_HAIR[0], RED_HAIR[1], smooth(0.0, 0.45, y))
    out = mix(out, RED_HAIR[2], smooth(0.55, 1.0, y))
    return out * (0.74 + 0.45 * noise(h, w, 2, 22, 12))[..., None]


def lit(h, w):
    """A lamp that burns."""
    y, x = across(h, w)
    q = np.hypot(x - 0.5, y - 0.5) * 2
    out = mix(tone(1.0, 1.0, 0.86), tone(1.0, 0.90, 0.20), smooth(0.05, 0.5, q))
    return mix(out, tone(1.0, 0.64, 0.05), smooth(0.6, 1.0, q))


def dark(h, w):
    """A lamp that does not: brown glass with a gleam."""
    y, x = across(h, w)
    q = np.hypot(x - 0.5, y - 0.5) * 2
    out = mix(tone(0.26, 0.20, 0.08), tone(0.08, 0.06, 0.05), smooth(0.1, 1.0, q))
    slash = np.abs((x - 0.5) + (y - 0.5) * 0.8 + 0.22)
    return mix(out, tone(0.80, 0.82, 0.70), 0.85 * smooth(0.10, 0.05, slash) * smooth(0.85, 0.65, q))


def eyes(h, w):
    """What looks out of the slit: two hot shapes in a yellow light, slanted as a frown."""
    y, x = across(h, w)
    out = mix(tone(1.0, 0.72, 0.06), tone(1.0, 0.90, 0.22), smooth(0.5, 0.1, np.abs(y - 0.5)))
    out = mix(out, tone(0.72, 0.34, 0.02), smooth(0.3, 0.5, np.abs(y - 0.5)))
    for side in (-1, 1):
        u, v = x - 0.5 - 0.215 * side, y - 0.52
        eye = np.hypot(u / 0.125, (v + 0.45 * side * u) / 0.33)
        out = mix(out, tone(1.0, 1.0, 0.84), smooth(1.15, 0.85, eye))
    return out


def glass(h, w):
    """The yellow pane of his lantern, with a flame in the middle."""
    y, x = across(h, w)
    out = mix(tone(0.78, 0.46, 0.02), tone(1.0, 0.86, 0.12), np.sin(np.clip(y, 0, 1) * math.pi))
    q = np.hypot((((x * 4) % 1) - 0.5) / 0.30, (y - 0.55) / 0.34)
    out = mix(out, tone(1.0, 1.0, 0.80), smooth(1.0, 0.3, q))
    return mix(out, tone(0.08, 0.05, 0.06), smooth(0.08, 0.05, np.abs((x * 4) % 1)) + smooth(0.92, 0.95, (x * 4) % 1))


def dial(h, w):
    """The face of the boiler's gauge: its needle far into the red."""
    y, x = across(h, w)
    u, v = x - 0.5, y - 0.5
    q = np.hypot(u, v) * 2
    out = mix(tone(0.96, 0.92, 0.78), tone(0.80, 0.74, 0.60), q)
    a = np.arctan2(u, -v)
    out = mix(out, tone(0.82, 0.12, 0.08), (a > 0.7) * (a < 2.2) * smooth(0.14, 0.10, np.abs(q - 0.72)))
    out = mix(out, INK, smooth(0.09, 0.05, np.abs(q - 0.86)) * (np.cos(a * 14) > 0.6) * (np.abs(a) < 2.4))
    out = mix(out, INK, smooth(0.045, 0.02, np.abs(u * math.cos(1.5) + v * math.sin(1.5)))
              * (u > -0.02) * (q < 0.75))
    return mix(out, INK, smooth(0.16, 0.12, q))


PATCHES = Patches(GEAR, {
    "apron": (0, 0, 256, 256), "boiler": (256, 0, 256, 128), "copper": (256, 128, 64, 128),
    "brush": (320, 128, 64, 128), "leather": (384, 128, 128, 32), "iron": (384, 160, 64, 64),
    "steel": (448, 160, 64, 64), "gold": (384, 224, 64, 64), "wood": (448, 224, 64, 32), "glass": (448, 256, 64, 32),
    "lit": (0, 256, 64, 64), "dark": (64, 256, 64, 64), "dial": (128, 256, 64, 64), "eyes": (192, 256, 128, 32),
    "ink": (192, 288, 32, 32), "red": (224, 288, 32, 32), "ember": (256, 288, 32, 32)})
PAINTS = {"apron": apron_cloth, "boiler": boiler_iron, "copper": copper_sheet, "brush": brush, "leather": leather,
          "iron": iron, "steel": steel, "gold": gold, "wood": wood, "glass": glass, "lit": lit, "dark": dark,
          "dial": dial, "eyes": eyes, "ink": plain(0.05, 0.04, 0.05), "red": plain(0.78, 0.14, 0.08),
          "ember": plain(1.0, 0.66, 0.16)}

# --- what he wears and carries ---------------------------------------------------------------------


def bound(a, y, lift=0.0):
    """The point of his clothes at a height, `a` degrees round from the front to his left."""
    a = math.radians(a)
    way = np.array([math.sin(a), 0.0, math.cos(a)])
    r = np.linspace(0.3, 9.0, 350)
    d = CLAY.far(np.array([0.0, y, -0.4]) + way * r[:, None], only=("suit", "pants", "skin"))
    out = np.nonzero(d > 0)[0]
    return np.array([0.0, y, -0.4]) + way * (r[out[0]] + lift)


def dress(t):
    apron(t)
    belt(t)
    mask_fittings(t)
    hair(t)
    lantern(t)
    boiler(t)
    great_arm(t)
    spanner(t, GRIP, SPANNER_WAY, SPANNER_HAND[:, 1], SPANNER_HAND[:, 2], "spanner")
    fly = FLY_AT - np.array([3.0, 0.0, 0.0])
    spanner(t, fly, np.array([1.0, 0, 0]), np.array([0, 0, 1.0]), np.array([0, 1.0, 0]), "fly")


# the apron: (its height, half its width, how far it stands before him below his belly)
APRON = [(25.0, 3.2, None), (23.0, 3.5, None), (20.8, 3.8, None), (18.6, 4.4, None), (16.4, 5.4, None),
         (14.4, 5.7, 4.4), (12.4, 5.9, 4.6), (10.4, 6.1, 4.8), (8.4, 6.3, 4.9), (6.6, 6.4, 4.9)]


def apron_part(y):
    if y > 15.0:
        return FRAME.back_part(y)
    return step_of(y, [("apron1~0.5", 14.6), ("apron1", 12.6), ("apron2~0.5", 10.8), ("apron2", 8.0)])


def apron(t):
    """A smith's apron from his chest to his shins, on a strap round his neck."""
    n, rows = 11, []
    for y, half, out in APRON:
        row = []
        for k in range(n):
            u = k / (n - 1) * 2 - 1
            if out is None:
                a = math.degrees(math.asin(min(1.0, abs(u) * half / 6.2))) * math.copysign(1, u)
                p = bound(a, y, 0.45)
            else:
                fold = 0.22 * math.sin(k * 2.2) * (14.4 - y) / 8
                p = np.array([u * half, y - 0.35 * u * u, out - 1.5 * u * u + fold])
            row.append(p)
        rows.append(row)
    t.sheet(rows, "apron", lambda i, k: apron_part(APRON[i][0]), "leather",
            ways=[(25.0 - y) / 18.4 for y, _, _ in APRON], thick=0.22, out=[(0, y, -0.4) for y in range(6, 27)])
    top = rows[0]
    for s in (1, -1):
        corner = top[-1] if s > 0 else top[0]
        t.group += 1
        t.cord([corner, (2.9 * s, 26.6, 2.3), (2.6 * s, 28.1, 0.0), (1.2 * s, 28.2, -2.8)], [0.45] * 4, 6,
               "leather", "chest", flat=0.45, smooth=10, side=(0, 0.6, 1))
        t.group += 1
        t.turned(corner + (0, -0.2, 0.05), (0.15 * s, 0.1, 1), [(-0.1, 0.62), (0.2, 0.55), (0.32, 0.02)], 8, "gold",
                 "chest")


def belt(t):
    n = 22
    rings = []
    for up, out in ((-1, -0.12), (-0.9, 0.2), (0.9, 0.2), (1, -0.12)):
        ring = []
        for k in range(n):
            a = 360 * k / n
            p = bound(a, 16.3 + up * 0.85, 0.72 + out)
            ring.append(p)
        rings.append(ring)
    t.group += 1
    t.rings(rings, "leather", "belly", around=3.999)
    front = bound(0, 16.3, 0.95)
    t.group += 1
    t.turned(front, (0, 0, 1), [(-0.1, 1.45), (0.2, 1.55), (0.45, 1.35), (0.45, 0.85), (0.2, 0.75), (0.18, 0.02)], 8,
             "gold", "belly")
    # pliers at his right front, their red grips down
    at = bound(-38, 15.6, 1.35)
    for s in (-1, 1):
        t.group += 1
        t.cord([at + (0.25 * s, 0.9, 0.1), at + (-0.25 * s, -0.3, 0.2), at + (0.65 * s, -2.9, 0.35)],
               [0.3, 0.34, 0.3], 5, "steel", "pelvis", smooth=6)
        t.group += 1
        t.cord([at + (0.2 * s, -1.2, 0.3), at + (0.72 * s, -3.2, 0.4)], [0.48, 0.44], 6, "red", "pelvis")
    t.group += 1
    t.turned(at + (0, -0.1, 0.2), (0, 0, 1), [(-0.1, 0.4), (0.4, 0.36), (0.5, 0.02)], 7, "iron", "pelvis")
    # a coil of copper wire at his left front
    at, way = bound(46, 15.0, 1.5), unit((0.7, 0.05, 0.72))
    u = unit(np.cross((0, 1, 0), way))
    v = np.cross(way, u)
    for k, (r, lean) in enumerate(((1.65, 0.0), (1.5, 0.28), (1.75, -0.22))):
        points = [at + way * lean + (u * math.cos(a) + v * math.sin(a)) * r - (0, 1.0, 0)
                  for a in (2 * math.pi * i / 14 + 0.3 * k for i in range(15))]
        t.group += 1
        t.cord(points, [0.22] * 15, 5, "copper", "pelvis", side=tuple(way))
    t.group += 1
    t.cord([at + (0, 1.3, 0), at + (0.15, 0.3, 0.45), at + (0, 0.0, 0.0)], [0.34] * 3, 5, "leather", "pelvis")
    # a pouch at his right side
    for y, half, patch in ((14.4, (0.9, 1.5, 1.55), "leather"), (15.55, (1.0, 0.55, 1.65), "leather")):
        p = bound(-88, 15.0, 1.3)
        box(t, (p[0], y, p[2]), half, patch, "pelvis")
    p = bound(-88, 15.0, 1.3)
    t.group += 1
    t.turned((p[0] - 1.05, 15.2, p[2]), (-1, 0, 0), [(-0.05, 0.36), (0.15, 0.3), (0.2, 0.02)], 7, "gold", "pelvis")


def box(t, at, half, patch, joint):
    """A board with sharp edges."""
    from trims import slab
    slab(t, at, half, patch, joint, taper=1.05)


def mask_fittings(t):
    """The hinges at its temples, the strap round the back of his head, and a ring in one ear."""
    for s in (1, -1):
        at = np.array((3.55 * s, 33.0, 1.0))
        t.group += 1
        t.turned(at, (s, 0, 0.1), [(-0.4, 1.2), (0.3, 1.15), (0.55, 0.85), (0.6, 0.02)], 10, "gold", "head")
        t.group += 1
        t.turned(at + (0.5 * s, 0, 0.05), (s, 0, 0.1), [(-0.1, 0.45), (0.4, 0.4), (0.5, 0.02)], 6, "iron", "head")
    band = [np.array((math.sin(b) * 3.75, 33.0 + 0.5 * math.cos(b), -0.5 + math.cos(b) * 3.55))
            for b in np.radians(np.linspace(80, 280, 13))]
    t.group += 1
    t.cord(band, [0.5] * 13, 5, "leather", "head", flat=0.4)
    at = np.array((5.05, 30.55, -0.9))
    ring = [at + (0.0, -0.62 + 0.62 * math.cos(a), 0.62 * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 11)]
    t.group += 1
    t.cord(ring, [0.17] * 11, 5, "gold", "head", side=(1, 0, 0))


def hair(t):
    """A short stiff brush of copper red that stands up behind the mask."""
    rng = np.random.default_rng(7)
    rows = [(1.7, 35.0, 2.2, 6), (0.6, 35.3, 2.7, 7), (-0.7, 35.15, 2.9, 7), (-1.9, 34.6, 2.7, 6),
            (-3.0, 33.5, 2.3, 5)]
    for i, (z, y, long, count) in enumerate(rows):
        for k in range(count):
            u = (k + 0.5 * (i % 2)) / max(count - 0.5, 1) * 2 - 1
            x = u * 2.3
            root = np.array((x, y - 1.0 * u * u - 0.55, z))
            way = unit((0.42 * u + rng.uniform(-0.08, 0.08), 1.0, -0.12 - 0.17 * i + rng.uniform(-0.08, 0.08)))
            tall = long * (1.06 - 0.3 * u * u) * rng.uniform(0.88, 1.14)
            t.group += 1
            t.cord([root, root + way * tall * 0.55, root + way * tall + (0, 0, -0.35)], [0.72, 0.5, 0.0], 5,
                   "brush", "brush" if i < 4 else "head", tip=True, around=2.0)


def lantern(t):
    """The ship's yellow lantern, which is not his."""
    x, top, z = LANTERN
    down = (0.0, -1.0, 0.0)
    t.group += 1
    t.cord([(x + 1.3, top + 1.2, z - 1.1), (x + 0.3, top + 0.55, z - 0.1), (x, top - 0.3, z)], [0.17] * 3, 5,
           "iron", "lantern")
    for high, profile, patch, around in (
            (0.3, [(0.0, 0.02), (0.05, 0.4), (0.3, 0.55), (0.75, 1.32), (0.95, 1.38), (1.0, 1.08)], "iron", 2.0),
            (1.3, [(0.0, 0.9), (0.3, 1.08), (1.65, 1.08), (1.95, 0.9)], "glass", 1.0),
            (3.2, [(0.0, 1.05), (0.05, 1.4), (0.45, 1.4), (0.55, 1.12), (0.6, 0.02)], "iron", 2.0)):
        t.group += 1
        t.turned((x, top - high, z), down, profile, 8, patch, "lantern", around=around)
    for k in range(4):
        a = math.pi / 4 + math.pi / 2 * k
        q = np.array([math.sin(a) * 1.18, 0, math.cos(a) * 1.18])
        t.group += 1
        t.cord([np.array((x, top - 1.15, z)) + q, np.array((x, top - 3.35, z)) + q], [0.13, 0.13], 4, "iron",
               "lantern")


def hoop_on(t, at, way, radius, thick, patch, joint, many=16, sides=5):
    """A ring of bar round a way."""
    way = unit(way)
    u = unit(np.cross((0.3, 0.1, 1.0), way))
    v = np.cross(way, u)
    points = [np.asarray(at) + (u * math.cos(a) + v * math.sin(a)) * radius
              for a in np.linspace(0, 2 * math.pi, many + 1)]
    t.group += 1
    t.cord(points, [thick] * len(points), sides, patch, joint, side=tuple(way))


def boiler(t):
    """A little boiler on his back, with its firebox, gauge, valve and crooked chimney."""
    b = BOILER
    t.group += 1
    t.turned(b - (0, 5.0, 0), (0, 1, 0), [(0.0, 0.05), (0.1, 2.4), (0.8, 3.45), (8.8, 3.45), (9.6, 2.7),
                                          (10.2, 1.3), (10.3, 0.05)], 16, "boiler", "boiler", around=2.0)
    for h in (-3.9, -0.4, 3.4):
        t.group += 1
        t.turned(b + (0, h, 0), (0, 1, 0), [(-0.42, 3.42), (-0.3, 3.72), (0.3, 3.72), (0.42, 3.42)], 16, "copper",
                 "boiler")
    # the firebox door at the back, with a fire behind its bars
    t.group += 1
    t.turned(FIRE_DOOR + (0, 0, 0.3), (0, 0, -1), [(-0.2, 1.65), (0.25, 1.62), (0.4, 1.3), (0.3, 1.2)], 10, "iron",
             "boiler")
    t.group += 1
    t.disc(FIRE_DOOR + (0, 0, -0.02), (0, 0, -1), 1.25, 10, "ember", "boiler")
    for x in (-0.65, 0.0, 0.65):
        t.group += 1
        t.cord([FIRE_DOOR + (x, -1.2, -0.12), FIRE_DOOR + (x, 1.2, -0.12)], [0.2, 0.2], 4, "iron", "boiler")
    # the dial on its right side
    way = unit((-1.0, 0.1, -0.35))
    at = b + way * 3.6 + (0, 1.6, 0)
    t.group += 1
    t.turned(at, way, [(-0.4, 1.35), (0.45, 1.35), (0.6, 1.12)], 12, "gold", "boiler")
    t.group += 1
    t.disc(at + way * 0.55, way, 1.12, 12, "dial", "boiler")
    # the chimney, with a kink in it, and its cap
    c, top = CHIMNEY, CHIMNEY_TOP
    t.group += 1
    t.cord([c + (0.2, -0.6, 0.2), c + (-0.5, 2.6, -0.1), c + (-1.6, 4.6, -0.5), top - (0, 2.6, 0), top - (0, 0.2, 0)],
           [1.25, 1.2, 1.15, 1.12, 1.18], 10, "iron", "boiler", smooth=14, around=2.0)
    for h, r in ((top[1] - 0.45, 1.5), (top[1] - 2.7, 1.42), (c[1] + 0.9, 1.6)):
        u = 0.0 if h < top[1] - 3 else 1.0
        at = np.array((top[0], h, top[2])) if u else c + (-0.15, 0.9, 0.0)
        t.group += 1
        t.turned(at - (0, 0.35, 0), (0, 1, 0), [(0.0, r - 0.3), (0.1, r), (0.55, r), (0.65, r - 0.3)], 10, "copper",
                 "boiler")
    t.group += 1
    t.disc(top + (0, 0.05, 0), (0, 1, 0), 1.05, 10, "ink", "boiler")
    t.group += 1
    t.turned(top + (0, 1.0, 0), (0, 1, 0), [(0.0, 0.3), (0.02, 2.05), (0.3, 2.0), (1.1, 0.55), (1.45, 0.5),
                                            (1.55, 0.02)], 12, "copper", "cap")
    for s in (-1, 1):
        t.group += 1
        t.cord([top + (0.85 * s, -0.1, 0), top + (0.95 * s, 1.15, 0)], [0.17, 0.17], 4, "iron", "cap")
    # the valve: a red wheel on a stalk
    v = VALVE
    t.group += 1
    t.cord([b + (1.6, 4.6, 0.3), v - (0, 0.1, 0)], [0.55, 0.45], 7, "copper", "boiler")
    hoop_on(t, v + (0, 0.35, 0), (0, 1, 0), 1.5, 0.3, "red", "valve", 14)
    for k in range(3):
        a = math.pi / 3 * k
        way = np.array((math.cos(a), 0, math.sin(a))) * 1.5
        t.group += 1
        t.cord([v + (0, 0.35, 0) - way, v + (0, 0.35, 0) + way], [0.18, 0.18], 4, "red", "valve")
    t.group += 1
    t.turned(v, (0, 1, 0), [(0.0, 0.42), (0.6, 0.45), (0.85, 0.02)], 8, "gold", "valve")
    # the straps that hold it, over his shoulders, and the hose to his great arm
    for s in (1, -1):
        t.group += 1
        t.cord([(2.7 * s, 25.4, -5.0), (4.0 * s, 28.1, -2.4), (4.3 * s, 27.7, 0.8), (4.6 * s, 24.6, 3.0),
                (5.0 * s, 20.8, 2.4), (5.2 * s, 17.0, 0.6)], [0.55] * 6, 6, "leather",
               lambda i, k: FRAME.back_part(28.0 if i < 8 else 26.0 if i < 11 else 22.0 if i < 14 else 18.0),
               flat=0.42, smooth=18, side=(s * 0.3, 0.4, 1))
    hose = [b + (2.7, 2.6, 0.4), np.array((5.6, 28.6, -6.0)), np.array((8.0, 28.6, -3.6)),
            SHOULDERL + (0.6, 1.4, -1.8)]
    t.group += 1
    t.cord(hose, [0.85] * 4, 8, "copper", lambda i, k: "boiler" if i < 5 else "chest" if i < 10 else "armL",
           smooth=15, around=4.0)


def great_arm(t):
    """His left arm from the shoulder to the elbow, the pistons, the gauge on the hand and the ram in its wrist."""
    s, e = SHOULDERL, ELBOWL
    way = unit(e - s)
    long = float(np.linalg.norm(e - s))
    # the shoulder: a dome of copper plates on an iron ring
    out = unit((0.75, 0.66, -0.05))
    t.group += 1
    t.turned(s - way * 0.3 - out * 0.9, out, [(0.0, 3.0), (0.9, 3.45), (2.1, 3.15), (3.0, 2.25), (3.5, 1.1),
                                             (3.65, 0.05)], 14, "copper", "armL")
    hoop_on(t, s - way * 0.3 - out * 0.05, out, 3.45, 0.42, "iron", "armL", 18, 6)
    for k in range(7):
        a = 2 * math.pi * k / 7
        u = unit(np.cross(out, (0, 0, 1)))
        v = np.cross(out, u)
        p = s - way * 0.3 + out * 1.35 + (u * math.cos(a) + v * math.sin(a)) * 3.0
        t.group += 1
        t.turned(p, unit(p - s), [(-0.1, 0.36), (0.3, 0.3), (0.42, 0.02)], 6, "gold", "armL")
    t.group += 1
    t.turned(s, way, [(0.0, 2.1), (1.6, 1.85), (long - 0.6, 1.7)], 12, "copper",
             "armL", around=1.0)
    for h, r in ((2.5, 2.2), (long - 1.4, 2.05)):
        t.group += 1
        t.turned(s + way * h, way, [(-0.4, r - 0.45), (-0.28, r), (0.28, r), (0.4, r - 0.45)], 12, "iron", "armL")
    # the elbow: a drum on its side, with a boss at each end
    axis = unit(np.cross(way, unit(WRISTL - e)))
    t.group += 1
    t.turned(e - axis * 2.5, axis, [(0.0, 0.05), (0.02, 1.7), (0.6, 2.3), (4.4, 2.3), (4.98, 1.7), (5.0, 0.05)], 14,
             "iron", "foreL")
    for side in (-1, 1):
        t.group += 1
        t.turned(e + axis * side * 2.5, axis * side, [(-0.1, 1.15), (0.5, 0.95), (0.7, 0.02)], 8, "gold", "foreL")
    for k, (above, below) in enumerate(PISTONS):
        line = below - above
        run = float(np.linalg.norm(line))
        d = unit(line)
        t.group += 1
        t.turned(above, d, [(-0.3, 0.05), (-0.25, 0.8), (0.2, 0.9), (run * 0.62, 0.9), (run * 0.66, 0.6)], 9,
                 "copper", f"cyl{k + 1}")
        t.group += 1
        t.turned(below, -d, [(-0.3, 0.05), (-0.25, 0.72), (0.5, 0.56), (run * 0.72, 0.52), (run * 0.74, 0.05)], 8,
                 "steel", f"rod{k + 1}")
        for p, joint in ((above, f"cyl{k + 1}"), (below, f"rod{k + 1}")):
            t.group += 1
            t.turned(p - axis * 0.9, axis, [(0.0, 0.05), (0.02, 0.62), (1.8, 0.62), (1.82, 0.05)], 8, "iron", joint)
    # the ram the hand goes out on
    t.group += 1
    t.turned(great((0, 0.0, 0)), -unit(WRISTL - ELBOWL), [(-0.7, 0.05), (-0.6, 1.5), (FORE - 1.4, 1.45),
                                                          (FORE - 1.2, 0.05)], 10, "steel", "ram")
    gauge(t)


def gauge(t):
    """A plate of iron on the back of the hand with three round lamps in a row, dark now."""
    normal, along_it = BACK[:, 2], BACK[:, 0]
    plate = []
    for h, w, r in ((-0.55, 3.0, 1.15), (0.0, 3.25, 1.35), (0.28, 3.0, 1.2)):
        ring = []
        for k in range(20):
            a = 2 * math.pi * k / 20
            cx = math.copysign(min(abs(math.cos(a)) * 1.5, 1.0), math.cos(a))
            ring.append(great(GAUGE + (cx * w * 0.72 + math.cos(a) * r * 0.75, math.sin(a) * r, h)))
        plate.append(ring)
    t.group += 1
    t.rings(plate, "iron", "handL", around=4.0, tip=great(GAUGE + (0, 0, 0.3)))
    for at in LAMPS:
        t.group += 1
        t.turned(great(at - (0, 0, 0.2)), normal, [(h * BIG, r * BIG) for h, r in (
            (-0.1, 1.04), (0.22, 1.02), (0.36, 0.86), (0.2, 0.76))], 12, "gold", "handL")
        t.group += 1
        t.turned(great(at - (0, 0, 0.05)), normal, [(h * BIG, r * BIG) for h, r in (
            (0.0, 0.8), (0.14, 0.66), (0.23, 0.38), (0.26, 0.02))], 10, "dark", "gauge", up=tuple(along_it))


def spanner(t, grip, way, over, flat, joint):
    """A great open spanner. way: to its jaws; over: across it in its own plane; flat: the way it is thin."""
    way, over = unit(way), unit(over)
    at = lambda s, q=0.0: np.asarray(grip) + way * s + over * q        # noqa: E731
    t.group += 1
    t.cord([at(-3.3), at(-2.0), at(0.0), at(3.5), at(6.6), at(7.6)], [0.85, 0.66, 0.62, 0.72, 0.86, 1.05], 8,
           "steel", joint, flat=0.55, side=tuple(flat), t=(0.0, 1.0))
    for s in (-1.3, 1.35):
        t.group += 1
        t.turned(at(s - 0.2), way, [(0.0, 0.6), (0.08, 0.82), (0.36, 0.82), (0.44, 0.6)], 8, "leather", joint,
                 up=tuple(flat))
    t.group += 1
    t.cord([at(-1.15), at(1.2)], [0.72, 0.72], 8, "red", joint, flat=0.8, side=tuple(flat))
    for side in (1, -1):        # the two jaws, open at the end
        points = [at(7.0, 0.3 * side), at(8.0, 1.75 * side), at(9.6, 2.2 * side), at(11.0, 1.8 * side),
                  at(11.5, 1.05 * side)]
        t.group += 1
        t.cord(points, [1.0, 1.02, 0.95, 0.8, 0.5], 7, "steel", joint, flat=0.55, side=tuple(flat), smooth=10)
    ring = [at(-4.3) + (way * math.cos(a) + over * math.sin(a)) * 1.2 for a in np.linspace(0, 2 * math.pi, 13)]
    t.group += 1
    t.cord(ring, [0.55] * 13, 6, "steel", joint, flat=0.75, side=tuple(flat))


# --- the lights he carries -------------------------------------------------------------------------

def card(rig, part, joint, at, u, v, paint, kind):
    """A square of light on a joint."""
    q = [(*rig.corner(joint, np.asarray(at) + u * a + v * b, (0, 1, 0)), light_at(kind, 0.5 + 0.5 * a, 0.5 + 0.5 * b))
         for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    for f in ((0, 1, 2), (0, 2, 3)):
        part.face(paint, *(q[k] for k in f))


def shine(rig, name, joint, places, light):
    """Soft lights that hang on a joint: places [(where, how large, its colour, which light)]."""
    part = Part(name)
    for at, big, colour, kind in places:
        for u, v in (((1, 0, 0), (0, 1, 0)), ((0, 0, 1), (0, 1, 0)), ((1, 0, 0), (0, 0, 1))):
            card(rig, part, joint, at, np.array(u, float) * big, np.array(v, float) * big, light[colour], kind)
    return part


def lamp(rig, k, light):
    """One lamp alight: a glass over the dark one, and a glow flat before it, so that it hides no other."""
    part = Part(f"lamp{k + 1}")
    part.hidden = True
    at = LAMPS[k]
    t = Things(PATCHES)
    t.group = 1
    dome = ((0.0, 0.9), (0.2, 0.76), (0.32, 0.44), (0.37, 0.02))
    t.turned(great(at), BACK[:, 2], [(h * BIG, r * BIG) for h, r in dome], 12, "lit", "gauge", up=tuple(BACK[:, 0]))
    lay(rig, t, part, Paint("vo_gear"))
    for big, kind in ((1.9, "glow"), (1.65, "star")):
        card(rig, part, "gauge", great(at + (0, 0, 0.5)), BACK[:, 0] * big, BACK[:, 1] * big, light["warm"], kind)
    return part


def slit_glass(rig):
    """The light in the slit of the mask: a bent pane with two eyes in it."""
    part = Part("eyes")
    t = Things(PATCHES)
    rows = [[np.array((x, SLIT + up * 0.76 - 0.02 * x * x, 4.62 - 0.115 * x * x - 0.12 * up * up))
             for x in np.linspace(-2.85, 2.85, 11)] for up in (1, 0, -1)]
    t.sheet(rows, "eyes", "slit", thick=0, out=(0, SLIT, -2))
    lay(rig, t, part, Paint("vo_gear"))
    return part


def coloured(*rgb, much=1.0):
    """The lights' picture in a colour: in a body the corners carry none. Where it is black it is clear, so that it
    hides nothing that is drawn after it."""
    grey = lights().rgba[..., :1].astype(float) / 255
    hot = np.clip(grey - 0.72, 0, 1) / 0.28
    out = np.clip((grey * np.array(rgb) + hot * 0.7) * much, 0, 1)
    alpha = np.where(grey * much > 0.03, 255.0, 0.0)
    return Picture(np.concatenate([out * 255, alpha], axis=2).astype(np.uint8), "rgba8")


def pictures(skin_flat):
    sheet = Sheet(skin_flat, {n: shape.PIECES[n][0]() for n in shape.PIECES}, SKIN)
    table = noise(256, 256, 8, 8, 91)
    coats = {n: COATS[n](spots, table) for n, spots in sheet.spots.items()}
    return {"vo_skin": sheet.picture(coats), "vo_gear": opaque(np.clip(PATCHES.lay(PAINTS), 0, 1), mipmaps=True),
            "vo_warm": coloured(1.0, 0.76, 0.16), "vo_steam": coloured(0.62, 0.64, 0.72, much=0.62)}


def hand_pieces(rig, skin, under, paint):
    """The copper arm's clay: the forearm, the palm, and the two bones for each of three fingers and the thumb."""
    def put(piece, joint, move, turn):
        clay = shape.PIECES[piece][0]()
        p = np.array(skin[piece]["places"])
        q, m = move(p), clay.way(p, 0.12) @ turn.T
        made = {}

        def corner(i, uv):
            key = (i, tuple(uv))
            if key not in made:
                made[key] = (*rig.corner(joint, q[i], m[i]), tuple(uv))
            return made[key]
        for face, flat in zip(skin[piece]["faces"], skin[piece]["uvs"]):
            under.face(paint, *(corner(i, uv) for i, uv in zip(face, flat)))

    put("gaunt", "foreL", lambda p: (p * THICK) @ BACK.T + ELBOWL, BACK)
    put("palm", "handL", lambda p: (p * BIG) @ BACK.T + WRISTL, BACK)
    for name, (at, own, size) in zip(FINGER_JOINTS, FINGERS):
        turn = BACK @ own
        for piece, joint, far in (("digit_a", name + "a", 0.0), ("digit_b", name + "b", BONE)):
            start = great(at + own[:, 1] * far * size)
            put(piece, joint, lambda p, start=start, turn=turn, size=size: p * size * BIG @ turn.T + start, turn)


def build(skin_flat):
    """The rig with all his corners on it, at rest: its root is rig.root."""
    rig = Rig(joints())
    under = Part("skin")
    body = {n: shape.PIECES[n] for n in ("body", "head", "mask", "fist")}
    worn = type("Worn", (), {"PIECES": body, "MIRRORED": shape.MIRRORED})
    paint = Paint("vo_skin", lit=1.0)
    wear(rig, skin_flat, worn, hangs, placed, paint, under, {"fist": (-1,)})
    hand_pieces(rig, skin_flat, under, paint)
    things = Things(PATCHES)
    dress(things)
    lay(rig, things, under, Paint("vo_gear", lit=1.0))
    light = {"warm": Paint("vo_warm", blend="light"), "steam": Paint("vo_steam", blend="light")}
    rig.root.add(under)                 # what he is seen through comes last
    rig.root.add(slit_glass(rig))
    for k in range(3):
        rig.root.add(lamp(rig, k, light))
    rig.root.add(shine(rig, "glow", "slit", [((x, SLIT, 4.9), 1.25, "warm", "glow") for x in (-1.3, 1.3)], light))
    rig.root.add(shine(rig, "lamplight", "lantern", [(LANTERN + (0, -2.3, 0), 2.6, "warm", "glow")], light))
    rig.root.add(shine(rig, "firebox", "boiler", [(FIRE_DOOR + (0, 0, -0.6), 2.2, "warm", "glow")], light))
    steam = Part("steam")
    for k in range(PUFFS):       # three upright squares round it, none of them ever quite edge on to the eye
        for i in range(3):
            a = math.radians(14 + 60 * i + 17 * k)
            card(rig, steam, f"puff{k}", PUFF_AT, np.array((math.cos(a), 0.0, -math.sin(a))) * 2.6,
                 np.array((0.0, 2.6, 0.0)), light["steam"], "glow")
    rig.root.add(steam)
    rig.root.add(Part("aim", np.array(AIM)))
    small(rig.root)
    return rig
