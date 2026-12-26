"""The pictures of the pagoda's dock (dock.py): the summit's and the first two floors', and the ship's plates.

    python3 dock_textures.py OUTDIR [NAME...]
"""

import os
import sys

import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import floor_two_textures as two  # noqa: E402
import summit_textures as summit  # noqa: E402
from dungeon_textures import colour, fbm  # noqa: E402
from gate_hall_textures import grid, smooth  # noqa: E402


def hull(n=256):
    """A ship's side: long narrow plates of pale metal in four rows, with their fine seams and rivets."""
    y, x = grid(n)
    row, up = np.floor(y * 4), (y * 4) % 1.0
    along = (x + 0.37 * row) % 1.0                                      # where on its plate, one to a row
    shade = 0.93 + 0.05 * np.sin(row * 12.9898 + 1.7)
    shade = shade * (0.92 + 0.12 * fbm(n, 4, 4, 9620))
    shade *= 1.0 - 0.34 * smooth(0.045, 0.012, np.minimum(up, 1 - up))
    shade *= 1.0 - 0.24 * smooth(0.0065, 0.002, np.minimum(along, 1 - along))
    shade += 0.12 * smooth(0.030, 0.0, np.abs(up - 0.070))              # light on the lower plate's upper edge
    dots = np.hypot(((along * 28) % 1.0 - 0.5) / 28 * 8, np.minimum(np.abs(up - 0.16), np.abs(up - 0.88)))
    shade += 0.10 * smooth(0.055, 0.020, dots)
    run = smooth(0.55, 0.85, fbm(n, 8, 2, 9621)) * smooth(0.0, 0.8, 1 - up)     # where the rain ran down
    out = colour((0.78, 0.82, 0.88)) * shade[..., None]
    return np.clip(out * (1.0 - run[..., None] * (1.0 - colour((0.86, 0.84, 0.80)))), 0, 1)


def porthole(n=64):
    """A round window in a riveted ring, with lamplight behind it."""
    y, x = np.mgrid[0:n, 0:n] / (n - 1) * 2 - 1
    r, a = np.hypot(x, y), np.arctan2(y, x)
    glass = colour((1.0, 0.80, 0.48)) * (1.10 - 0.45 * r - 0.16 * y)[..., None]
    glass *= (1.0 - 0.75 * smooth(0.07, 0.03, np.abs(x)))[..., None]
    ring = colour((0.46, 0.44, 0.42)) * (0.85 + 0.45 * np.cos(a + 2.2))[..., None]
    rivets = smooth(0.09, 0.05, np.hypot((a * 4 / np.pi % 1.0 - 0.5) * 0.65, r - 0.86))
    ring = ring + 0.22 * rivets[..., None]
    out = np.where((r < 0.72)[..., None], glass, ring)
    out *= (1.0 - 0.7 * smooth(0.06, 0.0, np.abs(r - 0.72)))[..., None]
    return np.clip(out, 0, 1)


PICTURES = {**two.PICTURES, **summit.PICTURES, "hull": hull, "porthole": porthole}
# What the dock's materials (KINDS in dock.py) may ask for: the rest stay undrawn.
WANTED = sorted({"hull", "porthole", "aisle", "boards", "bark", "leaves", "plaster", "shoji", "stone", "gate",
                 "charm",
                 "rope", "beam", "straw", "ashlar", "palepaper", "stormclouds", "bolt", "bronze", "iron", "timber",
                 "sealgold", "sealsilver", *(name for name in summit.court.PICTURES)})


def write(out, names=None):
    os.makedirs(out, exist_ok=True)
    for name in names or WANTED:
        dots = (np.clip(PICTURES[name](), 0, 1) * 255 + 0.5).astype(np.uint8)
        Image.fromarray(dots, "RGBA" if dots.shape[2] == 4 else "RGB").save(os.path.join(out, name + ".png"))


if __name__ == "__main__":
    write(sys.argv[1], sys.argv[2:])
