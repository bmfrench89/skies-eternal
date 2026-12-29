#!/usr/bin/env python3
"""Builds the fight files of the ghost ship's crew, each a fighter of the mod's own.

    python tools/mods/crewless_ship/build_crew.py --blender <blender, or a python with bpy>
        [--only moll] [--skins FOLDER] [-o build/crew] [--write]

It works as the pagoda's build_guardians.py does, with what makes one of the crew in crew/: <name>_shape.py is the body in
clay, <name>_body.py paints it, dresses it and hangs it on its joints, <name>_moves.py moves it, <name>_lights.py makes its
lights and says from where they are seen. What all of them share is in people.py, and preview.py draws one without the game.

Each hides in a town, too: files/field/<file>.mld is the same body, standing, with a box before it that answers to A
(town_file.py), at the place gen_towns.py says.
"""

import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
for folder in (HERE.parent / "twin_dragon_pagoda", HERE / "crew"):
    if str(folder) not in sys.path:
        sys.path.insert(0, str(folder))
import crew_tags        # noqa: E402
import gen_towns        # noqa: E402
import town_file        # noqa: E402
from build_guardians import Guardian, main      # noqa: E402


class Sailor(Guardian):
    """One of the crew: the model, and the first id of its lights."""
    ALL = {"moll": (310, 5002700)}
    MOD, TAGS, SHAPES = REPO / "assets" / "mods" / "crewless_ship", crew_tags.NAMES, HERE / "crew"

    def files(self, skin):
        out, report = super().files(skin)
        town = gen_towns.CREW.get(self.name)
        if town:
            body = out[f"bchara/mg{self.model}.mld"]
            out[f'field/{town["file"]}.mld'] = town_file.write([
                town_file.Figure(body, gen_towns.FIGURE, town["place"], town["heading"], motions=[0]),
                town_file.Touch(gen_towns.TOUCH, town["place"], (34, 26, 34))])
        return out, report


if __name__ == "__main__":
    main(Sailor, __doc__, "crew")
