"""The pictures of the pagoda's rock on the world map (isle.py): the dock's, and a white swell of cloud.

    python3 isle_textures.py OUTDIR [NAME...]
"""

import math
import os
import sys

import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dock_textures as dock  # noqa: E402
from dungeon_textures import colour, fbm  # noqa: E402
from moon_court_textures import heap, shrink  # noqa: E402


def puff(n=128):
    """The folds of a white cloud, tiling: small heaps on large ones, a little blue between them."""
    size = n * 2
    rng = np.random.default_rng(4362)
    out = np.zeros((size, size, 3)) + colour((0.84, 0.89, 0.97))
    balls = []
    for _ in range(26):
        cy, cx, wide = *rng.random(2), rng.uniform(0.08, 0.20)
        for k in range(16):
            t = k / 15
            q, a = wide * math.sqrt(rng.random()) * (1.2 - 0.4 * t), rng.uniform(0, 2 * math.pi)
            y, x = 0.7 * q * math.sin(a) - 0.2 * wide * t, q * math.cos(a)
            balls.append((t + rng.uniform(0, 0.3), cy + y, cx + x, wide * (0.66 - 0.36 * t) * rng.uniform(0.75, 1.2),
                          float(np.clip(0.6 - 0.45 * y / wide, 0, 1))))
    heap(out, [b[1:] for b in sorted(balls)], (0.82, 0.87, 0.96), (1.0, 1.0, 1.0), (-0.8, -0.2, 0.5), 0.5)
    return shrink(out * (0.94 + 0.10 * fbm(size, 5, 4, 4363))[..., None], n, n)


PICTURES = {**dock.PICTURES, "puff": puff}
# What the materials of isle.py (KINDS) ask for.
WANTED = sorted({"puff", "flags", "curb", "ashlar", "lacquer", "gilt", "timber", "rooftile", "plaster", "shoji",
                 "gate", "sealgold", "sealsilver", "lantern", "paper", "crag", "stone", "boards", "bark", "leaves",
                 "rope", "iron", "banner", "band"})


def write(out, names=None):
    os.makedirs(out, exist_ok=True)
    for name in names or WANTED:
        dots = (np.clip(PICTURES[name](), 0, 1) * 255 + 0.5).astype(np.uint8)
        Image.fromarray(dots, "RGBA" if dots.shape[2] == 4 else "RGB").save(os.path.join(out, name + ".png"))


if __name__ == "__main__":
    write(sys.argv[1], sys.argv[2:])
