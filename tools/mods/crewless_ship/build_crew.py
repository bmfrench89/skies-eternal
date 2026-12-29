#!/usr/bin/env python3
"""Builds the fight files of the ghost ship's crew, each a fighter of the mod's own.

    python tools/mods/crewless_ship/build_crew.py --blender <blender, or a python with bpy>
        [--only moll] [--skins FOLDER] [-o build/crew] [--write]

It works as the pagoda's build_guardians.py does, with what makes one of the crew in crew/: <name>_shape.py is the body in
clay, <name>_body.py paints it, dresses it and hangs it on its joints, <name>_moves.py moves it, <name>_lights.py makes its
lights and says from where they are seen. What all of them share is in people.py, and preview.py draws one without the game.

Each hides in a town, too: files/field/<file>.mld is the same body, standing, with a box before it that answers to A
(town_file.py), at the place gen_towns.py says. The captain stands so on his own deck (gen_finale.py).
"""

import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
for folder in (HERE.parent / "twin_dragon_pagoda", HERE / "crew"):
    if str(folder) not in sys.path:
        sys.path.insert(0, str(folder))
import crew_tags        # noqa: E402
import gen_finale       # noqa: E402
import gen_towns        # noqa: E402
import town_file        # noqa: E402
from build_guardians import Guardian, main      # noqa: E402

sys.path.insert(0, str(HERE / "crew"))      # first now: the pagoda's folder has crow_*.py files too


def on_deck(body):
    """The captain as he waits in room 363a: standing, and beaten."""
    return town_file.write([
        town_file.Figure(body, gen_finale.FIGURE, gen_finale.CAPTAIN, gen_finale.CAPTAIN_HEADING,
                         motions=[gen_finale.STAND, gen_finale.SPENT]),
        town_file.Touch(gen_finale.TOUCH, gen_finale.CAPTAIN, (30, 26, 26))])


class Sailor(Guardian):
    """One of the crew: the model, and the first id of its lights."""
    ALL = {"moll": (310, 5002700), "teague": (311, 5002800), "ansa": (312, 5002900), "crow": (313, 5003000),
           "hale": (314, 5003100), "voss": (315, 5003200), "hush": (316, 5003300),
           "blackwick": (317, 5003400), "deckhand": (318, 5003500)}
    MOD, TAGS, SHAPES = REPO / "assets" / "mods" / "crewless_ship", crew_tags.NAMES, HERE / "crew"

    def files(self, skin):
        out, report = super().files(skin)
        town = gen_towns.CREW.get(self.name)
        if town:
            body = out[f"bchara/mg{self.model}.mld"]
            out[f'field/{town["file"]}.mld'] = town_file.write([
                town_file.Figure(body, gen_towns.FIGURE, town["place"], town["heading"], motions=[0]),
                town_file.Touch(gen_towns.TOUCH, town["place"], (34, 26, 34))])
        if self.name == "blackwick":
            out[f"field/{gen_finale.FILE}.mld"] = on_deck(out[f"bchara/mg{self.model}.mld"])
        return out, report


if __name__ == "__main__":
    main(Sailor, __doc__, "crew")
