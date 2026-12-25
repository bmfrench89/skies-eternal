"""What each object of a room's scene is, by its name and its custom properties: the rules
room.py reads a scene with, kept apart so that room_blend.py can use them inside Blender
(docs/modding/rooms.md)."""

import re

ROOM_KIND = "ground"        # its task draws the model and keeps the floor where the model is
TOUCH_KIND = "goscript"     # no handler of its own: the field script's entry of its key runs

WALK = re.compile(r"walk(\d*|[._\- ].*)$", re.I)
# Blender puts .001 behind a name that is taken already.
TOUCH = re.compile(rf"(?:touch|{TOUCH_KIND})[._\- ](\d+)(?:\.\d{{3}})?$", re.I)
START = re.compile(r"start([._\- ].*)?$", re.I)
BARRED = re.compile(r"(wall|ceiling)(\.\d+)?$", re.I)     # materials of a floor the player cannot stand on


def part(name, properties):
    """("thing", kind, key as its name gives it or None), ("walk",), ("start",) or None for
    an object that is part of whatever it hangs under."""
    touch = TOUCH.match(name)
    if properties.get("kind") or touch:
        return "thing", str(properties.get("kind") or TOUCH_KIND), int(touch.group(1)) if touch else None
    if WALK.match(name) or properties.get("walk"):
        return ("walk",)
    if START.match(name):
        return ("start",)
    return None


def floor_holds(material, properties):
    """Whether the player can stand on the faces of a floor that have this material."""
    flags = properties.get("ground_flags")
    return not BARRED.match(material) if flags is None else int(flags) % 10 == 0
