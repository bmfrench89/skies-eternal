"""Where everything stands in Six-Moon Tempest's scene: the one place the numbers live.

Space is the battle effect's mode 0, as models.md describes it: the origin is Vyse's
position on the ground, +Y is up, +Z is the way he faces, towards the enemies. One unit is
the game's (Vyse is about 18 tall). The cameras (tempest_cameras.py), the preview
(tempest_preview.py) and the README read these; the scene will place its models from the
same numbers. Nothing here has been seen in the game yet: tune it here and rebuild.
"""

import math

FPS = 30                                    # the effect clock

VYSE = (0.0, 0.0, 0.0)                      # his feet
VYSE_HEIGHT = 18.0
CHEST = (0.0, 8.0, 0.0)                     # where the disc's cameras aim at him

ENEMY_Z = 55.0                              # the enemy line's distance ahead
ENEMY_XS = (-20.0, 0.0, 20.0)               # three enemies; the line spans about x -25..25
ENEMY_HEIGHT = 22.0
ENEMY_WIDTH = 12.0

# The six moons' resting spots, moon order (green, red, purple, blue, yellow, silver): an
# arc over the enemies, 30 high at its ends and 38 at the middle.
MOON_XS = (-30.0, -18.0, -6.0, 6.0, 18.0, 30.0)
MOON_Z = ENEMY_Z
MOON_ARC = (30.0, 38.0)                     # height at the ends and at the middle
MOON_HALF = 8.0                             # a moon model's half-size (e5000100)


def moon_height(x):
    return MOON_ARC[0] + (MOON_ARC[1] - MOON_ARC[0]) * (1.0 - (x / MOON_XS[-1]) ** 2)


MOONS = tuple((x, round(moon_height(x), 2), MOON_Z) for x in MOON_XS)

FULL_MOON = (0.0, 45.0, ENEMY_Z)            # the silver full moon (half 24, halo half 38)
FULL_MOON_HALF = 24.0

COLUMN_RADIUS = 4.0                         # the light column (e5000210), standing at Vyse
COLUMN_HEIGHT = 120.0
SIGIL_HALF = 30.0                           # the sigil on the ground under him (e5000200)

# Vyse's dive through the enemy line: start, middle, end of the slash's path.
SLASH = ((-34.0, 22.0, 40.0), (0.0, 10.0, ENEMY_Z), (34.0, 2.0, 70.0))

# The beats, effect-clock frames (docs/new-moves.md part 4). A camera of N frames needs N+1
# keys, since frame 0 is never shown. The finish (290 to 330) goes back to the battle camera.
BEATS = (
    # name, start, end, camera model id
    ("draw", 0, 40, 5000600),
    ("rise", 40, 110, 5000601),
    ("moonfall", 110, 190, 5000602),
    ("convergence", 190, 240, 5000603),
    ("tempest", 240, 290, 5000604),
)

# The preview's stand-in: the camera's field of view is the game's, set in the code (60
# degrees vertical is the ship battle camera's; the effect camera's is not known).
FOV_DEGREES = 60.0
