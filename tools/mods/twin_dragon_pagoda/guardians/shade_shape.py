"""A mist shade of Kiri-orochi, in clay: his own head and jaw once more, with fewer triangles, for a serpent that is
three fifths as large and made of mist. Its neck, which fades away downward, is made in shade_body.py."""

import kiri_shape
from kiri_shape import EYE, HEAD, JAW, K, ROOT, head_at, seams      # noqa: F401  (for the shade's other files)

PIECES = {
    "head": (kiri_shape.head, *kiri_shape.PIECES["head"][1:3], 0.24, 620, 1.0),
    "jaw": (kiri_shape.jaw, *kiri_shape.PIECES["jaw"][1:3], 0.22, 180, 0.85),
}
MIRRORED = ("head", "jaw")
MARGIN = 0.008
