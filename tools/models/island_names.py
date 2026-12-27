"""What each object of an island's scene is, by its name: the rules island.py reads a scene with,
kept apart so that island_blend.py can use them inside Blender (docs/modding/islands.md)."""

import re

SOLID = re.compile(r"solid(\d*|[._\- ].*)$", re.I)
# Blender puts .001 behind a name that is taken already.
LANDING = re.compile(r"landing[._\- ](\d+)(?:\.\d{3})?$", re.I)
NUMBERLESS = re.compile(r"landing(?:[._\- \d].*)?$", re.I)      # means to be a landing, or it seems so


def role_of(name):
    """"solid", "landing", or None for what is drawn or is only a place for what hangs under it."""
    return "solid" if SOLID.match(name) else "landing" if LANDING.match(name) else None
