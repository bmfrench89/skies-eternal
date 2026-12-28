"""The Twin Dragon Pagoda's random battles, in one table (docs/twin-dragon-pagoda.md, slice 9).

Nothing of the disc is in here. A room's enemies and their formations are a copy of a disc map's file, made on the
player's machine (a `.from` file); which of its formations come, how often, and on what stage is the mod's own
rates file, which rates() writes. gen_rooms.py writes both, and the scenes (floor_one.py and the others) lay the
room's floor in zone 1, the one route that the file fills.
"""
import struct

ROUTES, CHOICES = 8, 32                 # of a rates file (docs/modding/tables.md, encounter_route)
ZONE = 1

# The disc's map whose enemies come, and its formations by number, each with its chance in per cent. A formation's
# level byte is about four times the level of the party it was made for: 134 to 144 in the first map, 141 to 156 in
# the second, 137 to 157 in the third, so 34 to 39.
GUARDS = ("a035b", ((0, 10), (1, 45), (2, 35), (3, 10)))                            # Yafutoma's own warriors
POND = ("a125a", ((0, 20), (2, 25), (11, 25), (12, 10), (13, 10), (15, 10)))        # what lives in water
WIND = ("a123b", ((0, 25), (1, 10), (4, 20), (10, 20), (13, 15), (17, 10)))         # small ones that float and spark
STORM = ("a123b", ((9, 10), (14, 15), (16, 10), (23, 20), (25, 10), (27, 20), (29, 15)))    # and what leads them

# Each room with battles: who comes, the stage, and the rate (docs/game/random-encounters.md: the middle of the
# steps between two battles is near 30 + 2000 / sqrt(rate) frames of walking). Left without: the dock, the shrines
# and altars, the Moon Font, the two hidden rooms, the storeroom, and every room with a puzzle.
ROOMS = {
    "b": (GUARDS, 200, 50),
    "f": (POND, 200, 60),
    "i": (GUARDS, 200, 60),
    "j": (WIND, 200, 60),
    "n": (WIND, 200, 60),
    "p": (WIND, 200, 60),
    "q": (WIND, 200, 60),
    "r": (STORM, 200, 60),
    "s": (STORM, 200, 60),
}


def rates(letter):
    """The room's rates file: route 1 filled, the others empty as the disc writes them (choice n is formation n)."""
    (_, choices), stage, rate = ROOMS[letter]
    assert sum(w for _, w in choices) == 100 and all(0 <= f < CHOICES for f, _ in choices), letter
    chance = dict(choices)
    out = b""
    for route in range(1, ROUTES + 1):
        here = route == ZONE
        out += struct.pack(">HH", stage if here else 0, rate if here else 0)
        for n in range(CHOICES):
            out += struct.pack(">HH", n, chance.get(n, 0) if here else 0)
    return out
