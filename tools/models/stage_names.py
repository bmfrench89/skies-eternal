"""What each object of a battle stage's scene is, by its name and its custom properties, and
where the camera sees it from: the rules stage.py reads a scene with, kept apart so that
stage_blend.py can use them inside Blender (docs/modding/stages.md)."""

import math
import re

COURT = "court"             # the piece of what is of no other
BLOCKED = re.compile(r"blocked(\d*|[._\- ].*)$", re.I)
LIGHT = re.compile(r"light(\.\d+)?$", re.I)
SAYS = ("side", "plane", "sky", "turn", "bob", "scroll")        # the properties that say what a piece does
A_LAMP = "it is a lamp, and lamps are for a bake. The light on the fighters is an empty (Single Arrow) named light"
# (how far out, how high) the camera goes (battle_camera.c). As the battle begins it goes round at 110, or starts
# over the middle. The one that shows the whole fight stands twice as far from the middle of the fighters as the
# farthest of them does, and as high as that, until the player turns it, and lowers it, to 20 at the least. The
# rest is close to whoever acts, down to the floor.
FIGHT, LOWEST = (105.0, 120.0, 135.0, 150.0), 20.0
RINGS = ((0.0, 80.0), (110.0, 80.0), *((far, up) for far in FIGHT for up in (far, LOWEST)),
         *((far, up) for far in (30.0, 70.0, 110.0) for up in (3.0, 14.0, 32.0, 55.0)))
WAYS = 16


def piece_of(name, properties, above):
    """The piece an object belongs to: the one it names, or one of its own when it says what
    a piece does, or else that of what it hangs under."""
    if "piece" in properties:
        return str(properties["piece"])
    return name if any(what in properties for what in SAYS) else above


def number(value):
    """The one number a property holds, whatever Blender keeps it as, or None: stage.py then says
    what is wrong with it."""
    try:
        value = float(value if isinstance(value, (int, float, str)) else value[0])
    except (TypeError, ValueError, LookupError):
        return None
    return value if math.isfinite(value) else None


def around(ring, ways, turned=0.0):
    """Places (x, height, z) of the camera round the stage's middle, `ways` of them."""
    far, up = ring
    turns = [turned + 2 * math.pi * k / ways for k in range(ways if far else 1)]
    return [(far * math.sin(a), up, far * math.cos(a)) for a in turns]


def places():
    """Where the camera may be, all of it."""
    return [place for n, ring in enumerate(RINGS) for place in around(ring, WAYS, 0.2 * n)]
