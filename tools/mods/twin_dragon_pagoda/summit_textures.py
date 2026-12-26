"""The pictures of the pagoda's summit (summit.py): the Moon Court's, those of the third floor's storm, and
the Dragon Pearl's skin.

    python3 summit_textures.py OUTDIR [NAME...]
"""

import os
import sys

import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import floor_three_textures as three  # noqa: E402
import moon_court_textures as court  # noqa: E402
from dungeon_textures import colour, fbm  # noqa: E402


def pearl(n=128):
    """Mother-of-pearl: pale bands that run into each other, from rose to sea green."""
    y, x = np.mgrid[0:n, 0:n] / n
    flow = 0.5 + 0.5 * np.sin(2 * np.pi * (2 * y + 0.8 * fbm(n, 3, 3, 9510) + 0.25 * np.sin(2 * np.pi * x)))
    rose, green, white = (colour(c) for c in ((0.96, 0.80, 0.86), (0.72, 0.92, 0.94), (0.98, 0.97, 0.94)))
    out = rose + (green - rose) * flow[..., None]
    sheen = fbm(n, 5, 3, 9511)[..., None]
    return np.clip(out + (white - out) * sheen, 0, 1)


PICTURES = {**three.PICTURES, **court.PICTURES, "pearl": pearl}
# What the summit's materials (KINDS in summit.py) may ask for: the rest of the third floor's stay undrawn.
WANTED = sorted({*court.PICTURES, "stormclouds", "rain", "ripples", "bolt", "bronze", "rope", "pond", "charm", "beam",
                 "straw", "ashlar", "stone", "palepaper", "pearl"})


def write(out, names=None):
    os.makedirs(out, exist_ok=True)
    for name in names or WANTED:
        dots = (np.clip(PICTURES[name](), 0, 1) * 255 + 0.5).astype(np.uint8)
        Image.fromarray(dots, "RGBA" if dots.shape[2] == 4 else "RGB").save(os.path.join(out, name + ".png"))


if __name__ == "__main__":
    write(sys.argv[1], sys.argv[2:])
