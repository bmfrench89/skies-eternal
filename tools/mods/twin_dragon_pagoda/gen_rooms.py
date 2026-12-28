#!/usr/bin/env python3
"""Writes the Twin Dragon Pagoda's rooms (docs/twin-dragon-pagoda.md, slices 1, 3, 5 and 6).

The mod's 26 rooms, route 362 a to z, have scripts and model files of the mod's own; those are made
in Blender (build_rooms.py). This table says what each room is and what each of its things to touch
does; the script writes, under assets/mods/twin_dragon_pagoda:

  events/me362?.lua, text/me362?.lua     each room's script and lines
  files/field/me362?.sct.from            the script file the game loads with a room, which the room's own
                                         script takes the place of: a copy of the player's disc's
  names/files.lua                        the file names the scripts use

Edit the table here and run the script again; don't edit those files by hand.

  python tools/mods/twin_dragon_pagoda/gen_rooms.py

Flags (assets/mods/README.md gives the mod 0xD00 to 0xD3F):
  0xD00  the room has faded in since it loaded (each room clears it as it starts)
  0xD01  the dock's welcome was shown
  0xD02 to 0xD07  the scales: Gold I, Silver I, Gold II, Silver II, Gold III, Silver III
  0xD08 to 0xD0A  Twin Seal Door I, Twin Seal Door II and the Dragon Gate are open
  0xD0B  the lantern lift is awake (the Moon Font was reached)
  0xD0C  the twin dragons fell     0xD0D  the Dragon Pearl was taken
  0xD0E  the way behind the waterfall was found     0xD0F  the way through the cracked wall
  0xD10 to 0xD1F  the chests
  0xD20 to 0xD25  a guardian's battle was asked for (FIGHTS)   0xD26  the twins' battle was
  0xD27 to 0xD2C  a guardian fell (BEATEN): the altar offers the fight until then, also to a save
                  that has the scale already (the mod's versions 1 and 2 gave it without a fight)
  0xD2D to 0xD2F  the way the player comes into a room of OWN, as a number (CAME): the door they go
                  through sets it, and the room clears it as it starts
  0xD30 to 0xD33  the Lantern Corridor's lanterns, in the order of the year: lit (YEAR); with the last
                  the Gold Shrine's doors are free
  0xD34 to 0xD38  the Bell Garden's bells that sound, in the order they stand in the table (BELLS); the
                  last, the middle one, wakes the Tengu Lord
  0xD39  the great drum was beaten, and the wind lies still (DRUM)
  0xD3A to 0xD3C  the Rain Garden's pools that are empty, the lowest first (POOLS)
  0xD3D  a gust, a bolt or a flash of lightning is on its way (BEAT; a room that has them clears it as
                  it starts)
  0xD3E  the word about the pagoda at Yafutoma was said (events/add/me099.lua)
  0xD3F  never set by the mod: a test save sets it, and the guardians keep to their floors' levels
         (enemies.lua, PRACTICE)
"""

import os
import sys

import encounters

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
MOD = os.path.join(ROOT, "assets", "mods", "twin_dragon_pagoda")
DATE = (2026, 12, 20)

# The rooms. `names` says what is at each key. `ways` says where the
# player stands on coming in, by the room they come from: (x, y, z, heading; 0 looks south, 90 east),
# and how far from their feet the camera that follows them begins. The first is for every other way in.
OWN = {
    "a": {
        "names": {4000: "the long stair, north", 4600: "the gangway, south", 4601: "the mooring line",
                  4602: "the round stone, east", 4603: "the old tablet, west"},
        "ways": {
            "sky": ((0, 0, 96, 180), (0, 22, 26)),
            "b": ((0, 0, -34, 0), (0, 22, -26)),
            "z": ((30, 0, -2, 0), (0, 22, -26)),
        },
    },
    "b": {
        "names": {4000: "the great gate, south", 4600: "the gold doors, west", 4601: "the round gate, east",
                  4602: "the seal door, north", 4603: "the lantern lift, east", 4604: "the spring, north-west"},
        "ways": {
            "a": ((0, 0, 52, 180), (0, 23, 27)),
            "c": ((-28, 0, -3, 90), (26, 22, 0)),
            "f": ((118, 1.5, -36, 270), (-26, 22, 6)),
            "i": ((0, 4.5, -60, 0), (0, 21, 27)),
            "y": ((28, 0, 23, 270), (-26, 22, 0)),
        },
    },
    "c": {
        "names": {4000: "the door, east", 4600: "the golden doors, west", 4601: "the storeroom's door, north",
                  4602: "the lantern of spring", 4603: "the lantern of summer", 4604: "the lantern of autumn",
                  4605: "the lantern of winter", 4606: "the poem by the door"},
        "ways": {
            "b": ((36, 0, 0, 270), (25, 22, 0)),
            "d": ((-86, 4.5, 0, 90), (26, 20, 0)),
            "e": ((36, 0, -8, 0), (0, 21, 26)),
        },
    },
    "d": {
        "names": {4000: "the door, east", 4600: "the altar", 4601: "the chest by the drums"},
        "ways": {"c": ((22, 0, 0, 270), (25, 22, 0))},
    },
    "e": {
        "names": {4000: "the door, south", 4600: "the chest under the window", 4601: "the notice by the door"},
        "ways": {"c": ((4, 0, 8, 180), (0, 21, 21))},
    },
    "f": {
        "names": {4000: "the round gate, west", 4600: "the shrine's doors, east", 4601: "the waterfall, north",
                  4602: "the bridge's rail", 4603: "the rocks beside the waterfall", 4604: "the bench"},
        "ways": {
            "b": ((-58, 0, 0, 90), (-27, 22, 0)),
            "g": ((64, 0, 0, 270), (-26, 22, 0)),
            "h": ((0, 0.5, -41, 0), (0, 20, 26)),
            "p": ((4, 0, 50, 0), (0, 22, -26)),
        },
    },
    "g": {
        "names": {4000: "the door, west", 4600: "the altar before the mirror", 4601: "the chest, south-east"},
        "ways": {"f": ((-22, 0, 0, 90), (-22, 22, 0))},
    },
    "h": {
        "names": {4000: "the waterfall from behind", 4600: "the chest behind the little gate",
                  4601: "the crack, west"},
        "ways": {"f": ((0, 0, 24, 180), (0, 20, 24))},
    },
    "i": {
        "names": {4000: "the seal door, south", 4600: "the stair up, north", 4601: "the silver dragon on the wall"},
        "ways": {
            "b": ((0, 0, 24, 180), (0, 23, 23)),
            "j": ((0, 13.5, -30, 0), (0, 20, 26)),
        },
    },
    "j": {
        "names": {4000: "the stair down, south", 4600: "the gold doors, west", 4601: "the silver doors, east",
                  4602: "the wind chimes", 4603: "the rail", 4604: "the model of the pagoda"},
        "ways": {
            "i": ((0, 0, 15, 180), (0, 22, 26)),
            "k": ((-23, 0, 2, 90), (-26, 22, 0)),
            "n": ((22, 0, 2, 270), (26, 22, 0)),
        },
    },
    "k": {
        "names": {4000: "the door, east", 4600: "the drum tower's door, north", 4601: "the rope bridge, west",
                  4602: "the first screen", 4603: "the wind chimes", 4604: "the crows on the rail"},
        "ways": {
            "j": ((11, 0, 24, 270), (26, 22, 0)),
            "l": ((-46, 0, 24, 90), (-26, 22, 0)),
            "m": ((-52, 0, -91, 0), (0, 22, -26)),
        },
    },
    "l": {
        "names": {4000: "the rope bridge, east", 4600: "the seat under the red gate", 4601: "the chest",
                  4602: "a small bell, north-east", 4603: "a great bell, north", 4604: "a great bell, south",
                  4605: "a small bell, south-east", 4606: "the middle bell, north-west"},
        "ways": {"k": ((30, 0, 0, 270), (25, 22, 0))},
    },
    "m": {
        "names": {4000: "the door, south", 4600: "the seal door, east", 4601: "the great drum",
                  4602: "the chest beside the drum", 4603: "the drumsticks", 4604: "the window, west"},
        "ways": {
            "k": ((0, 0, 23, 180), (0, 22, 26)),
            "q": ((23, 0, 0, 270), (26, 22, 0)),
        },
    },
    "n": {
        "names": {4000: "the door, west", 4600: "the shrine's doors, east", 4601: "the ruined hall's door, north",
                  4602: "the tablet", 4603: "the charts of the sky", 4604: "the great scroll"},
        "ways": {
            "j": ((-25, 0, 0, 90), (-26, 22, 0)),
            "o": ((25, 0, 0, 270), (26, 22, 0)),
            "p": ((22, 0, -19, 0), (0, 22, -26)),
        },
    },
    "o": {
        "names": {4000: "the door, west", 4600: "the altar before the screens", 4601: "the chest, south-east"},
        "ways": {"n": ((-24, 0, 0, 90), (-25, 22, 0))},
    },
    "p": {
        "names": {4000: "the door, south", 4600: "the seal door, west", 4601: "the hole in the floor",
                  4602: "the chest under the beams", 4603: "the puddle", 4604: "the broken dragon"},
        "ways": {
            "n": ((16, 0, 17, 180), (0, 22, 26)),
            "q": ((-25, 0, -6, 90), (-26, 22, 0)),
        },
    },
    "q": {
        "names": {4000: "the seal door, west", 4600: "the seal door, east", 4601: "the stair up, north",
                  4602: "the wind chimes", 4603: "the carving under the landing", 4604: "the pale lantern"},
        "ways": {
            "m": ((-35, 0, 16, 90), (-26, 22, 0)),
            "p": ((35, 0, 16, 270), (26, 22, 0)),
            "r": ((0, 13.5, -26.5, 90), (-26, 21, 6)),
        },
    },
    "r": {
        "names": {4000: "the stair down, south", 4600: "the great doors, north",
                  4601: "the basin under the roof's hole"},
        "ways": {
            "q": ((0, 0, 15, 180), (0, 22, 26)),
            "s": ((0, 0, -16, 0), (0, 22, -26)),
        },
    },
    "s": {
        "names": {4000: "the great doors, south", 4600: "the gate with the gold lamps, west",
                  4601: "the gate with the pale lamps, east", 4602: "the Dragon Gate, north",
                  4603: "the sign by the doors", 4604: "the scorched pillar"},
        "ways": {
            "r": ((0, 0, 55, 180), (0, 22, 26)),
            "t": ((-55, 0, 0, 90), (-26, 22, 0)),
            "w": ((55, 0, 0, 270), (26, 22, 0)),
            "y": ((0, 0, -55, 0), (0, 22, -26)),
        },
    },
    "t": {
        "names": {4000: "the door, east", 4600: "the golden doors, west", 4601: "the sign at the bridge"},
        "ways": {
            "s": ((71, 0, 0, 270), (25, 22, 0)),
            "u": ((-69, 0, 0, 90), (-25, 22, 0)),
        },
    },
    "u": {
        "names": {4000: "the golden doors, east", 4600: "the altar before the kirin", 4601: "the chest, south-west",
                  4602: "the cracked wall, north", 4603: "the peeling wall, south", 4604: "the incense"},
        "ways": {
            "t": ((27, 0, 0, 270), (25, 22, 0)),
            "v": ((16, 0, -17, 0), (0, 22, -26)),
        },
    },
    "v": {
        "names": {4000: "the crack, south", 4600: "the chest that hums, north", 4601: "the great bowl"},
        "ways": {"u": ((0, 0, 18, 180), (0, 20, 24))},
    },
    "w": {
        "names": {4000: "the door, west", 4600: "the shrine's doors, east", 4601: "the first pool's edge",
                  4602: "the upper pool's wheel", 4603: "the middle pool's wheel", 4604: "the lowest pool's wheel"},
        "ways": {
            "s": ((-65, 0, 2, 90), (-24, 22, 0)),
            "x": ((65, 0, 2, 270), (24, 22, 0)),
        },
    },
    "x": {
        "names": {4000: "the door, west", 4600: "the altar under the serpent's heads", 4601: "the chest, south-east"},
        "ways": {"w": ((-25, 0, 0, 90), (-25, 22, 0))},
    },
    "y": {
        "names": {4000: "the Dragon Gate, south", 4600: "the lantern lift, east", 4601: "the last stair, north",
                  4602: "the moon's font", 4603: "the lift's winch", 4604: "the opening in the roof"},
        "ways": {
            "s": ((0, 0, 18, 180), (0, 22, 25)),
            "b": ((21, 0, 6, 270), (26, 22, 0)),
            "z": ((-4, 0, -26, 90), (-26, 22, 0)),
        },
    },
    "z": {
        "names": {4000: "the stair down, south", 4600: "the censer in the middle", 4601: "the pearl's altar, north",
                  4602: "the rail, north-west", 4603: "the rail, north-east", 4604: "the puddle, south-west",
                  4605: "the round stone, south-east"},
        "ways": {
            "y": ((0, 0, 46, 180), (0, 22, 26)),
            "a": ((33, 0, 31, 180), (0, 22, 26)),
        },
    },
}
CAME = (0xD2D, 0xD2E, 0xD2F)            # that way's place in the list, its ones, twos and fours

SCALES = {  # flag, name
    "gold1": (0xD02, "Gold Scale I"), "silver1": (0xD03, "Silver Scale I"),
    "gold2": (0xD04, "Gold Scale II"), "silver2": (0xD05, "Silver Scale II"),
    "gold3": (0xD06, "Gold Scale III"), "silver3": (0xD07, "Silver Scale III"),
}
SEALS = {  # flag, name, the two scales
    1: (0xD08, "Twin Seal Door", "gold1", "silver1"),
    2: (0xD09, "Twin Seal Door", "gold2", "silver2"),
    3: (0xD0A, "Dragon Gate", "gold3", "silver3"),
}
LIFT = 0xD0B
# The fights (slice 3, enemies.lua): each altar sets its fight's flag, then asks for story battle
# row 255 on the mod's own stage (build_court.py's); enemies.lua's row function picks the fight by
# the flag. Back from a won battle (var.v15 is 10000) the room clears the flag and gives the prize.
FIGHTS = {"gold1": 0xD20, "silver1": 0xD21, "gold2": 0xD22, "silver2": 0xD23, "gold3": 0xD24, "silver3": 0xD25}
BEATEN = {"gold1": 0xD27, "silver1": 0xD28, "gold2": 0xD29, "silver2": 0xD2A, "gold3": 0xD2B, "silver3": 0xD2C}
TWINS_FIGHT, TWINS_FELL = 0xD26, 0xD0C
PEARL_TAKEN, PEARL_MOVE = 0xD0D, 63     # the move's magic id (tables/dragon_pearl.lua)
STAGE = 200                             # battle/s200.sml and .sst, the Moon Court; the disc has no such stage
BATTLE = f"request_battle(1, 255, {STAGE}, 3)"

YEAR = (0xD30, 0xD31, 0xD32, 0xD33)     # the lanterns lit, in their order; the last frees the doors
BELLS = (0xD34, 0xD35, 0xD36, 0xD37, 0xD38)     # the bells that sound: high, low, low, high, and the middle
DRUM = 0xD39                            # the drum was beaten: the wind lies still

# The things of a room of OWN that come and go, by their keys in its model file (floor_one.py): the
# script shows and hides them (object_shown, docs/modding/field-scripts.md) as it starts, by the
# flags, and as they change. Those of a puzzle are of its own room, so rooms share their keys.
LID_SHUT, LID_OPEN = 5000, 5001         # the chest's lid
ALTAR_SCALE, CHARMS = 5002, 5003        # the scale on the altar; the charms on its chest
LANTERN, DOOR_SEAL, LAMPS = 5010, 5014, 5015    # the first lantern, lit; the doors' rope; the lamps overhead
# Their glows, each an object beside its thing: the builder would split them off under keys nobody knows
LID_GLOW, SCALE_GLOW, LANTERN_GLOW, LAMPS_GLOW = 5101, 5102, 5110, 5115
BELL = 5010                             # the first bell's light; the altar's fires are LAMPS
WINDY, STILL, GUST = 5016, 5017, 5018   # banners that fly, and that hang once DRUM is set; the wind itself
AIRY = {"j", "k", "m"}                  # the rooms with those banners
BEAT = 0xD3D                            # what goes on in a rhythm is under way (rhythm())

# The Outer Gallery's wind (gust): it blows south along the west side, x0 to x1 from the tower's door
# to the corner, and not behind the three standing screens (floor_two.py: K_W, K_IN, SCREENS, SCREEN_X).
# The lull is long enough to run from one screen past the next, but not down the whole gallery.
GUST_X, GUST_Z, GUST_SCREENS, GUST_LEE = (-66, -50, -36), (-112, 8), (-82, -50, -18), 14
GUST_SEEN, GUST_BLOWS, GUST_ENDS = 44, 54, 98   # frames; from 0 the air is still
GUST_PUSH = 1.6                         # units a frame: who runs against it (1.7) all but stands still
FLASH = 5019                            # lightning over the third floor, seen through a roof or behind the clouds
STORMY = {"a", "r", "s", "w", "y", "z"}      # the rooms with it, until the storm breaks (TWINS_FELL)
FLASHES, STORM = ((70, 1), (74, 0), (84, 1), (92, 0)), 210      # the frames it comes and goes; then again
# The Lightning Bridge: a bolt strikes one plate after the other, from the door in the east to the west. Each
# throws the player back to the straw mat before it. A plate hums (WARN) before its bolt (BOLT).
BOLT, WARN = 5005, 5008                 # the first plate's of three
BOLT_X, BOLT_HALF, BOLT_Z = (40, 0, -40), 14, 12                # the plates, and how far a bolt reaches
BOLT_FIRST, BOLT_STEP, BOLT_ENDS = 34, 26, 96                   # frames: the first bolt, the next, all over again
BOLT_WARNS, BOLT_LASTS = 28, 8          # how long a plate hums, and how long its bolt is seen
BOLT_PUSH, BOLT_THROWS = 3.2, 10        # units a frame toward the east, and for how many frames
CRACK, GAP = 5005, 5006                 # the Gold Altar's cracked wall, and what is there once it gave way
POOLS = (0xD3A, 0xD3B, 0xD3C)           # the pools that were emptied, the lowest first; the last frees the beds
POOL_FULL, POOL_HALF, POOL_GATE = 5005, 5008, 5011     # their water, what is left of it for a moment, their gates
POOL_RAIN = 5016                        # the rings of the rain on them
POOL_BED, POOL_LID = 5014, 5015         # their beds' floor; and the full pools' lid, which the camera passes over
TAILS = 5005                            # the twins' tails over the Moon Font's opening
# The summit: the twins on its eaves; its sky, what shines there, and the same two once the storm broke
# (the clear sky lies before the other, so it covers it); the pearl, and its light
TWINS, STORM_SKY, STORM_SHINE, CLEAR_SKY, CLEAR_SHINE, PEARL, PEARL_GLOW = range(5005, 5012)
RAIN, DRIFT = (5020, 5021), 5023        # sheets of rain; the thin clouds that drift before the others

# Items (docs/modding/tables.md: usable items are ids 0x0F0 to 0x13F, in the table's order).
SACRUM, SACRULEN, MAGIC_DEW, GLYPH_SPEED, CHALICE, MOONBERRY = 242, 243, 245, 253, 255, 258
PARANTA, VIDAL, MAGUS = 260, 265, 266

# What a key does:
#   ("door", room, question)            asks, then goes to the room
#   ("seal", n, room, question)         the seal door n (SEALS): opens with its two scales, then a door
#   ("lift", room, question)            a door once the lantern lift is awake
#   ("drop", room, question)            a one-way door
#   ("shut", room, question, flag, line)    a door that says the line until a puzzle's flag is set
#   ("lantern", n, question)            the nth lantern of YEAR: burns if the ones before it do, else
#                                       all go out
#   ("bell", n, question)               the nth bell of BELLS: high, low, low, high, the middle last, or
#                                       all fall silent
#   ("drum", question, line, after)     the great drum: sets DRUM
#   ("hidden", room, question, flag, line)  a door found on the first look (line, then flag)
#   ("leave", question)                 back to the world map
#   ("altar", scale, guardian, line[, flag, asleep])   the guardian's altar: its fight, then the scale;
#                                       with a flag, it only says `asleep` until that is set
#   ("chest", flag, items, gold, line[, scale])  once, items of one kind; with a scale, only once
#                                       it is won. At 99 of the item it stays shut, as the disc's do
#   ("spring", line)                    HP and MP back
#   ("font", line)                      HP and MP back, then the save screen
#   ("twins", line, won, breaks, after)  the summit's dragons: their fight, then the storm breaks
#   ("pearl", line, awake, learned, after)   the Dragon Pearl's altar: Aika's new S-move
#   ("note", line[, after[, flag]])     a line to read; `after` once the twin dragons fell, or the flag is set
# Before the things: the disc room whose script file the game loads with this one (files()).
ROOMS = [
    ("a", "The dock", "028g", {
        4000: ("door", "b", "Climb the long stair to the Great Gate?"),
        4600: ("leave", "Cast off and fly back to the open sky?"),
        4601: ("note", "The Delphinus strains at its mooring lines.\nThe wind up here never rests.",
               "The mooring lines hang slack. The wind has\nlain down to sleep."),
        4602: ("shut", "z", "Step into the light, up to the summit?", TWINS_FELL,
               "A round stone, worn smooth. Two dragons chase\neach other about its rim."),
        4603: ("note", "Cut into the stone: [Gold keeps the west and\nsilver the east. Two scales open each seal.]"),
    }, "A torii of white stone stands at the edge of the\ncloud. Far above, a pagoda: [Twin Dragon Pagoda.]"),
    ("b", "1A Great Gate Hall", "028f", {
        4000: ("door", "a", "Go back down the stair to the dock?"),
        4600: ("door", "c", "West, the Gold wing: the Lantern Corridor."),
        4601: ("door", "f", "East, the Silver wing: the Koi Garden."),
        4602: ("seal", 1, "i", "North, past the Twin Seal Door: the stair hall."),
        4603: ("lift", "y", "Ride the lantern lift up to the Moon Font?"),
        4604: ("spring", "A spring wells up from the stone floor.\nHP and MP are restored."),
    }, None),
    ("c", "1B Lantern Corridor", "028g", {
        4000: ("door", "b", "Back east to the Great Gate Hall?"),
        4600: ("shut", "d", "Go on to the Gold Shrine?", YEAR[-1],
               "A rope with paper charms holds the golden\ndoors. Four stone lanterns stand dark."),
        4601: ("door", "e", "Look into the storeroom?"),
        4602: ("lantern", 0, "A dark lantern, a scroll of plum blossom."),
        4603: ("lantern", 1, "A dark lantern, a scroll of the high sun."),
        4604: ("lantern", 2, "A dark lantern, a scroll of a red leaf."),
        4605: ("lantern", 3, "A dark lantern, a scroll of falling snow."),
        4606: ("note", "A poem: Blossom first, then the high sun.\nThe leaf turns red. Snow closes the year."),
    }, None),
    ("d", "1C Gold Shrine", "028g", {
        4000: ("door", "c", "Back to the Lantern Corridor?"),
        4600: ("altar", "gold1", "Ikazuchi",
               "Ikazuchi, the Thunder Oni, drums on his seat.\nWhen he stops striking, the thunder comes."),
        4601: ("chest", 0xD10, [MAGIC_DEW, MAGIC_DEW], 0, "Beside the great drums: two Magic Dews!", "gold1"),
    }, None),
    ("e", "1D Storeroom", "028g", {
        4000: ("door", "c", "Back to the Lantern Corridor?"),
        4600: ("chest", 0xD11, [SACRUM, SACRUM, SACRUM], 0, "A storeroom chest: three Sacrum Crystals!"),
        4601: ("note", "Lantern oil in sealed jars, and spare wicks.\nSomeone still tends this place."),
    }, None),
    ("f", "1E Koi Garden", "028e", {
        4000: ("door", "b", "Back west to the Great Gate Hall?"),
        4600: ("door", "g", "Go on to the Silver Shrine?"),
        4601: ("hidden", "h", "Step through the waterfall into the hollow?", 0xD0E,
               "Wait... there is a hollow behind the water!"),
        4602: ("note", "Koi of silver and gold circle the pool,\nnever touching."),
        4603: ("note", "The water comes down over bare rock.\nIt sounds hollow where it strikes."),
        4604: ("note", "A worn stone bench. The spray is cool."),
    }, None),
    ("g", "1F Silver Shrine", "028g", {
        4000: ("door", "f", "Back to the Koi Garden?"),
        4600: ("altar", "silver1", "Utsusemi",
               "A tall mirror stands over the seat. In it,\nUtsusemi, the Mirror Maiden, turns to look."),
        4601: ("chest", 0xD12, [MOONBERRY], 0, "Beside the mirror: a Moonberry!", "silver1"),
    }, None),
    ("h", "1G Hidden Grotto", "028g", {
        4000: ("door", "f", "Back out through the waterfall?"),
        4600: ("chest", 0xD13, [MAGUS], 0, "A chest beaded with spray: a Magus Seed!"),
        4601: ("note", "Coins glint in a crack in the rock.\nPilgrims left them long ago."),
    }, None),
    ("i", "1H Stair Hall", "028g", {
        4000: ("door", "b", "Back through the Twin Seal Door?"),
        4600: ("door", "j", "Climb to the second floor, the Wind Galleries?"),
        4601: ("note", "Carved on the wall: two dragons, one gold,\none silver, chasing a single pearl."),
    }, None),
    ("j", "2A Landing", "028f", {
        4000: ("door", "i", "Go back down to the Hall of Lanterns?"),
        4600: ("door", "k", "West, the Gold wing: the Outer Gallery."),
        4601: ("door", "n", "East, the Silver wing: the Hall of Scrolls."),
        4602: ("note", "The wind in the shaft shakes the chimes.\n[Wind Galleries.]",
               "The chimes hang still. Far off, the last\nbeat of the drum dies away.", DRUM),
        4603: ("note", "The shaft drops away past the lanterns of\nthe floor below."),
        4604: ("note", "A model of the pagoda, three roofs high.\nOn the top roof, two dragons."),
    }, None),
    ("k", "2B Outer Gallery", "028f", {
        4000: ("door", "j", "Back to the landing?"),
        4600: ("door", "m", "Go on to the Drum Tower?"),
        4601: ("shut", "l", "Cross the rope bridge down to the Bell Garden?", DRUM,
               "The bridge bucks and twists in the wind.\nNobody could cross it like this."),
        4602: ("note", "A standing screen of gold leaf. Behind it\nthe gusts pass you by.",
               "A standing screen of gold leaf. Its gold is\nworn thin on the windward side.", DRUM),
        4603: ("note", "Wind chimes ring without stopping.\nIn the lulls, a drum hums in the north tower.",
               "The wind chimes hang still.", DRUM),
        4604: ("note", "Crows watch from the rail."),
    }, None),
    ("l", "2C Bell Garden", "028g", {
        4000: ("door", "k", "Climb back up to the Outer Gallery?"),
        4600: ("altar", "gold2", "Hayate",
               "Feathers whirl around the seat. Hayate, the\nTengu Lord, lifts his fan; two crows caw.",
               BELLS[-1], "A seat under a red gate, and a fan of black\nfeathers. Nobody is here. Five bells wait."),
        4601: ("chest", 0xD14, [GLYPH_SPEED], 0, "Beside the seat: a Glyph of Speed!", "gold2"),
        4602: ("bell", 0, "A small bell. Its note is high."),
        4603: ("bell", 1, "A great bell. Its note is low."),
        4604: ("bell", 2, "A great bell. Its note is low."),
        4605: ("bell", 3, "A small bell. Its note is high."),
        4606: ("bell", 4, "A bell between the great and the small."),
    }, None),
    ("m", "2H Drum Tower", "028f", {
        4000: ("door", "k", "Back to the Outer Gallery?"),
        4600: ("seal", 2, "q", "Through the Twin Seal Door to the stair hall?"),
        4601: ("drum", "The great drum. Beat it?",
               "The beat rolls out over the galleries. The\nwind stops to listen, and does not rise again.",
               "The drum still hums. The wind lies quiet."),
        4602: ("chest", 0xD15, [CHALICE], 0, "In the drum's shadow: a Chalice of Blood!"),
        4603: ("note", "Drumsticks as long as oars lie on their rack."),
        4604: ("note", "From here, the whole Gold wing is in view."),
    }, None),
    ("n", "2D Hall of Scrolls", "028f", {
        4000: ("door", "j", "Back to the landing?"),
        4600: ("door", "o", "Go on to the Silver Shrine?"),
        4601: ("door", "p", "Go into the collapsed hall?"),
        4602: ("note", "A tablet: Five bells wake the Tengu Lord.\nHigh, low, low, high, and the middle last."),
        4603: ("note", "Scrolls of sky charts, older than Valua."),
        4604: ("note", "A scroll shows the pearl rising between\ntwo dragons in a storm."),
    }, None),
    ("o", "2E Silver Shrine", "028g", {
        4000: ("door", "n", "Back to the Hall of Scrolls?"),
        4600: ("altar", "silver2", "Shirasagi",
               "Snow falls on the seat through the open roof.\nShirasagi, the Snow Heron, opens its wings."),
        4601: ("chest", 0xD16, [MOONBERRY], 0, "In a chest rimed with frost: a Moonberry!", "silver2"),
    }, None),
    ("p", "2F Collapsed Hall", "028f", {
        4000: ("door", "n", "Back to the Hall of Scrolls?"),
        4600: ("seal", 2, "q", "Through the Twin Seal Door to the stair hall?"),
        4601: ("drop", "f", "A hole in the floor; water glints far below.\nJump down to the Koi Garden?"),
        4602: ("chest", 0xD17, [], 5000, "Under the fallen beams: 5000 gold!"),
        4603: ("note", "The roof gave way long ago.\nRain has worn the floor smooth."),
        4604: ("note", "A broken statue of a silver dragon."),
    }, None),
    ("q", "2G Stair Hall", "028f", {
        4000: ("door", "m", "Back through the seal to the Drum Tower?"),
        4600: ("door", "p", "Back through the seal to the collapsed hall?"),
        4601: ("door", "r", "Climb to the third floor, the Storm Sanctum?"),
        4602: ("note", "Thunder shakes the stairs from above."),
        4603: ("note", "Two painted panels: the gold dragon strikes,\nthe silver dragon mends."),
        4604: ("note", "A lantern burns with a pale blue flame."),
    }, None),
    ("r", "3A Landing", "028g", {
        4000: ("door", "q", "Go back down to the Wind Galleries?"),
        4600: ("door", "s", "Go on into the Hall of a Thousand Pillars?"),
        4601: ("note", "Lightning shows the roof through the cracks.\n[Storm Sanctum.]"),
    }, None),
    ("s", "3B Hall of a Thousand Pillars", "028f", {
        4000: ("door", "r", "Back to the landing?"),
        4600: ("door", "t", "West, the Gold wing: the Lightning Bridge."),
        4601: ("door", "w", "East, the Silver wing: the Rain Garden."),
        4602: ("seal", 3, "y", "North, through the Dragon Gate: the Moon Font."),
        4603: ("note", "A sign: [Gold lamps lead west.\nPale lamps lead east.]"),
        4604: ("note", "A pillar scorched black where lightning struck."),
    }, None),
    ("t", "3C Lightning Bridge", "028g", {
        4000: ("door", "s", "Back to the Hall of a Thousand Pillars?"),
        4600: ("door", "u", "Cross between the flashes to the Gold Altar?"),
        4601: ("note", "A sign: [The bronze hums before each bolt.\nWait on the straw between the plates.]",
               "Raikirin is gone, and so is its lightning.\nThe bronze plates are cold.", BEATEN["gold3"]),
    }, None),
    ("u", "3D Gold Altar", "028e", {
        4000: ("door", "t", "Back over the Lightning Bridge?"),
        4600: ("altar", "gold3", "Raikirin", "Raikirin, Herald of Kinryu, paws the stone;\nits hoofprints smoke."),
        4601: ("chest", 0xD18, [VIDAL], 0, "Behind the altar: a Vidal Seed!", "gold3"),
        4602: ("hidden", "v", "Squeeze through the cracked wall?", 0xD0F,
               "The crack runs deep. A push, and the wall\ngives way. There is a room behind it!", (CRACK, GAP)),
        4603: ("note", "Gold leaf peels from the walls in the damp."),
        4604: ("note", "Incense, long cold."),
    }, None),
    ("v", "3H Echo Chamber", "028g", {
        4000: ("door", "u", "Back to the Gold Altar?"),
        4600: ("chest", 0xD19, [SACRULEN, SACRULEN], 0, "A chest that hums: two Sacrulen Crystals!"),
        4601: ("note", "Every footstep comes back twice:\nonce high, once low."),
    }, None),
    ("w", "3E Rain Garden", "028g", {
        4000: ("door", "s", "Back to the Hall of a Thousand Pillars?"),
        4600: ("door", "x", "Wade on to the Silver Altar?"),
        4601: ("note", "Rain fills three stone pools, and each spills\ninto the one below it.",
               "The pools are empty. Rain runs off along\ntheir beds.", POOLS[-1]),
        4602: ("sluice", 2, "Turn the wheel of the upper pool's gate?",
               "The upper pool runs dry. The way through the\nbeds is free!"),
        4603: ("sluice", 1, "Turn the wheel of the middle pool's gate?",
               "The middle pool runs out through the lowest\none's bed."),
        4604: ("sluice", 0, "Turn the wheel of the lowest pool's gate?",
               "The lowest pool runs out into the gutter\nwith a roar."),
    }, None),
    ("x", "3F Silver Altar", "028g", {
        4000: ("door", "w", "Back to the Rain Garden?"),
        4600: ("altar", "silver3", "Kiri-orochi",
               "Mist coils where Kiri-orochi, Herald of\nGinryu, waits with its shades."),
        4601: ("chest", 0xD1A, [PARANTA], 0, "Behind the altar: a Paranta Seed!", "silver3"),
    }, None),
    ("y", "3G Moon Font", "028f", {
        4000: ("door", "s", "Back through the Dragon Gate?"),
        4600: ("lift", "b", "Ride the lantern lift down to the Great Gate?"),
        4601: ("door", "z", "Climb the last stair to the roof?"),
        4602: ("font", "Moonlight fills the font.\nHP and MP are restored."),
        4603: ("note", "The lantern lift's cage creaks in the wind.\nIt runs all the way down to the gate."),
        4604: ("note", "Above, two great shapes shift on the roof.",
               "Above, the roof is still. Only moonlight moves."),
    }, "The lanterns in the shaft flicker awake:\nthe lift to the Great Gate stirs."),
    ("z", "The Summit", "028e", {
        4000: ("door", "y", "Go back down to the Moon Font?"),
        4600: ("twins", "Kinryu and Ginryu coil on the eaves. As you\nstep near, both open their eyes.",
               "The twin dragons fall. The wind drops, and\nthe rain ends.",
               "The storm breaks, and on its altar the Dragon\nPearl glows.",
               "The eaves are empty. Rain drips where the\ndragons lay."),
        4601: ("pearl", "The Dragon Pearl's altar. It is cold and dark.",
               "The Dragon Pearl glows on its altar. Gold and\nsilver light gathers about it.",
               # true whether she stands there or is away
               "The light goes out to Aika, and stays with her.\nAika learned the S-move [Dragon Pearl]!",
               "The altar is bare. The Pearl's light lives on\nin Aika."),
        4602: ("note", "The wind could carry a person off the roof.",
               "The wind has dropped. The air is clear and cold."),
        4603: ("note", "Far below, the islands of the east."),
        4604: ("note", "In the puddle, a full moon behind storm clouds.",
               "In the puddle, the clouds have parted around\nthe full moon."),
        4605: ("shut", "a", "Step into the light, back to the dock?", TWINS_FELL,
               "A round stone, worn smooth. Two dragons chase\neach other about its rim."),
    }, "Storm and moonlight together. On the eaves,\ntwo dragons. [Dragon's Crown.]"),
]

# The camera at the dock on the first arrival, as (its place, what it looks at): up at the storm, and back
# to where the game's own camera stands behind the player; each way takes so many frames
LOOKS_UP, LOOKS_BACK, LOOKS_FOR = "0, 26, 112, 0, 112, -170", "0, 22, 124, 0, 2.5, 26", 60
FIRST_VISIT = {"a": 0xD01}   # rooms whose entry line shows once (others' each time they load)
ON_ENTER_SETS = {"y": LIFT}  # rooms that set a flag as they load
ENTRY_UNTIL = {"z": TWINS_FELL}  # rooms whose entry line shows until a flag is set


def flag(n):
    return f"flags.f{n:04X}"


def body(line):
    """A line of the mod's text: spaces and line breaks as the game's text has them."""
    assert '"' not in line and "\\" not in line, line
    return line.replace(" ", r"\x7F").replace("\n", r"\\n")


def say_entry(line):
    for part in line.split("\n"):
        # the disc's lines run to 48 characters; [ and ] mark a place name and take no room
        assert len(part.replace("[", "").replace("]", "")) <= 48, part
    return '{ "' + r"\\h(\x81@)" + body(line) + r'\\e" }'


def room_fights(keys):
    """The room's fights: (key, its fight's flag, the flags a win sets)."""
    out = []
    for key in sorted(keys):
        what = keys[key]
        if what[0] == "altar":
            out.append((key, FIGHTS[what[1]], (SCALES[what[1]][0], BEATEN[what[1]])))
        elif what[0] == "twins":
            out.append((key, TWINS_FIGHT, (TWINS_FELL,)))
    return out


def shown(letter, keys):
    """The lines that show a room of OWN as its flags have it, for the script's init()."""
    out = []

    def either(n, unset, once):
        """Hides the objects in `unset` while the flag is not set, and those in `once` after."""
        for value, objects in ((0, unset), (1, once)):
            if objects:
                out.append("  else" if value and unset else f"  if flag({flag(n)}) == {value} then")
                out.extend(f"    object_shown({k}, 0)" for k in objects)
        out.append("  end")

    for key in sorted(keys):
        what = keys[key]
        if what[0] == "chest":
            either(what[1], [LID_OPEN, LID_GLOW], [LID_SHUT])
        elif what[0] == "altar":
            either(SCALES[what[1]][0], [], [ALTAR_SCALE, SCALE_GLOW, CHARMS])
            if len(what) > 4:
                either(what[4], [LAMPS], [])
        elif what[0] == "bell":
            either(BELLS[what[1]], [BELL + what[1]], [])
        elif what[0] == "lantern":
            either(YEAR[what[1]], [LANTERN + what[1], LANTERN_GLOW + what[1]], [])
        elif what[0] == "shut":
            if letter not in AIRY and letter not in "az":
                either(what[3], [LAMPS, LAMPS_GLOW], [DOOR_SEAL])
        elif what[0] == "hidden" and len(what) > 5:
            either(what[3], [what[5][1]], [what[5][0]])
        elif what[0] == "sluice":
            n = what[1]
            either(POOLS[n], [], [POOL_FULL + n, POOL_RAIN + n, POOL_GATE + n])
            out.append(f"  object_shown({POOL_HALF + n}, 0)")
            if n == len(POOLS) - 1:
                out.append(f"  if flag({flag(POOLS[n])}) == 0 then\n    collision_select_entry({POOL_BED}, -1)\n"
                           f"  else\n    collision_select_entry({POOL_LID}, -1)\n  end")
    if letter in AIRY:
        either(DRUM, [STILL], [WINDY])
    if letter == "y":
        either(TWINS_FELL, [], [TAILS])
    if letter == "a":
        either(TWINS_FELL, [CLEAR_SHINE], [STORM_SKY])
    if letter == "z":
        either(TWINS_FELL, [CLEAR_SKY, CLEAR_SHINE, PEARL_GLOW], [TWINS, STORM_SKY, STORM_SHINE, *RAIN, DRIFT])
        either(PEARL_TAKEN, [], [PEARL, PEARL_GLOW])
    rhythms = [GUST] if letter == "k" else [FLASH] if letter in STORMY else []
    if letter == "t":
        rhythms = [first + n for first in (BOLT, WARN) for n in range(len(BOLT_X))]
    out.extend(f"  object_shown({key}, 0)" for key in rhythms)
    if rhythms:
        out.append(f"  clear({flag(BEAT)})")
    return out


def rhythm(s, beats, ends, until):
    """What goes on in a room again and again until a flag is set, for its loop(): (frame, command) pairs,
    and the frame it all begins anew. `later` counts frames, however long a round of loop() takes; BEAT
    says that a turn is under way."""
    s.add(f"  if flag({flag(until)}) == 0 and flag({flag(BEAT)}) == 0 then\n    set({flag(BEAT)})")
    for frame, what in [*beats, (ends, f"clear({flag(BEAT)})")]:
        s.add(f"    go.later({frame}, function() {what} end)")
    s.add("  end")


def flashes(s):
    """The storm over the third floor: two flashes, and dark again."""
    rhythm(s, [(frame, f"object_shown({FLASH}, {on})") for frame, on in FLASHES], STORM, TWINS_FELL)


def looks_up(s):
    """The arrival at the dock: the camera looks up at the storm over the roof, lightning plays in it, the
    line shows, and the camera comes back to where it follows the player from. The script goes on once a
    camera's way is done."""
    s.add("      wait(10)\n      camera_pose_from_live()")
    s.add(f"      camera_path_targets({{{{{LOOKS_UP}, {LOOKS_FOR}}}}})\n      wait(15)")
    last = FLASHES[0][0]
    for frame, on in FLASHES:
        if frame > last:
            s.add(f"      wait({frame - last})")
        s.add(f"      object_shown({FLASH}, {on})")
        last = frame
    s.add("      wait(20)\n      say(text.entry, 1)")
    s.add(f"      camera_path_targets({{{{{LOOKS_BACK}, {LOOKS_FOR}}}}})\n      camera_effect_end(1)")


def storm_breaks(s):
    """The summit once the twins fell: a last flash, and in it the clear sky takes the storm's place."""
    changes = [*((key, 0) for key in RAIN), (FLASH, 1), (CLEAR_SKY, 1), (STORM_SKY, 0), (STORM_SHINE, 0), (DRIFT, 0),
               (FLASH, 0), (CLEAR_SHINE, 1), (PEARL_GLOW, 1)]
    s.add("\n".join(f"        object_shown({key}, {on})" for key, on in changes))


def bolts(s):
    """The Lightning Bridge's bolts, until the kirin that calls them fell."""
    beats = []
    for n, x in enumerate(BOLT_X):
        strikes = BOLT_FIRST + BOLT_STEP * n
        box = (x - BOLT_HALF, -BOLT_Z, x + BOLT_HALF, BOLT_Z)
        beats += [(strikes - BOLT_WARNS, f"object_shown({WARN + n}, 1)"), (strikes, f"object_shown({WARN + n}, 0)"),
                  (strikes, f"object_shown({BOLT + n}, 1)"),
                  (strikes, f"player_push({BOLT_PUSH}, 0, {', '.join(map(str, box))}, {BOLT_THROWS})"),
                  (strikes + BOLT_LASTS, f"object_shown({BOLT + n}, 0)")]
    rhythm(s, sorted(beats, key=lambda b: b[0]), BOLT_ENDS, BEATEN["gold3"])


def gust(s):
    """The Outer Gallery's wind, until the drum stills it."""
    west, screens, east = GUST_X
    north, south = GUST_Z
    boxes = [(west, north, screens, south)]
    boxes += [(screens, a, east, b)
              for a, b in zip([north, *(z + GUST_LEE for z in GUST_SCREENS)], [*GUST_SCREENS, south])]
    pushes = ["player_push(" + ", ".join(str(v) for v in (0, GUST_PUSH, *box, GUST_ENDS - GUST_BLOWS)) + ")"
              for box in boxes]
    rhythm(s, [(GUST_SEEN, f"object_shown({GUST}, 1)"), *((GUST_BLOWS, push) for push in pushes),
               (GUST_ENDS, f"object_shown({GUST}, 0)")], GUST_ENDS, DRUM)


def bell(s, texts, key, n, question):
    """A bell of the five: it goes on sounding if it comes in its turn, else all fall silent."""
    name = f"k{key}"
    texts[name] = ask_entry(question, ["Ring it.", "Leave it."])
    texts["sounds"] = say_entry("The bell still sounds, very softly.")
    texts["silence"] = say_entry("The notes jar against each other, and all\nthe bells fall silent.")
    first, low, low2, fourth, _ = (f"flag({flag(f)})" for f in BELLS)
    s.add(f"  if flag({flag(BELLS[n])}) == 1 then\n    say(text.sounds, 1)\n    goto stay\n  end")
    s.add(f"  ask(2, text.{name}, 1)\n  switch(var.answer, 0, ring, 1, stay)\n  ::ring::")
    s.add(f"  object_shown({BELL + n}, 1)\n  wait(20)")
    silence = "\n".join([*(f"    object_shown({BELL + k}, 0)\n    clear({flag(f)})" for k, f in enumerate(BELLS)),
                         "    say(text.silence, 1)\n    goto stay\n  end"])
    if n in (0, 3):         # a high one: the first of all, or after the other and both low ones
        other = fourth if n == 0 else first
        s.add(f"  if {other} == 1 and {low} == 0 then\n{silence}")
        s.add(f"  if {other} == 1 and {low2} == 0 then\n{silence}")
    elif n in (1, 2):       # a low one: after a high one
        s.add(f"  if {first} == 0 and {fourth} == 0 then\n{silence}")
    else:                   # the middle one: after both high ones, and so after all four
        s.add(f"  if {first} == 0 then\n{silence}\n  if {fourth} == 0 then\n{silence}")
    s.add(f"  set({flag(BELLS[n])})")
    if n == len(BELLS) - 1:
        texts["awake"] = say_entry("Five notes become one. Fires leap up at the\n"
                               "seat, and wings beat in the dark above it!")
        s.add(f"  object_shown({LAMPS}, 1)\n  wait(20)\n  say(text.awake, 1)")
    s.add("  ::stay::")


def sluice(s, texts, key, n, question, line):
    """A wheel that empties a pool into the one below: that has to be empty first, else the gate falls shut."""
    name = f"k{key}"
    texts[name] = ask_entry(question, ["Turn it.", "Leave it."])
    texts[name + "_dry"] = say_entry(line)
    texts["dry"] = say_entry("The gate is up, and the pool is empty.")
    s.add(f"  if flag({flag(POOLS[n])}) == 1 then\n    say(text.dry, 1)\n    goto stay\n  end")
    s.add(f"  ask(2, text.{name}, 1)\n  switch(var.answer, 0, turn, 1, stay)\n  ::turn::\n  wait(15)")
    if n:
        texts["full"] = say_entry("The pool below is full. The water wells back,\nand the gate falls shut.")
        s.add(f"  if flag({flag(POOLS[n - 1])}) == 0 then\n    say(text.full, 1)\n    goto stay\n  end")
    s.add(f"  object_shown({POOL_GATE + n}, 0)\n  object_shown({POOL_RAIN + n}, 0)")
    s.add(f"  object_shown({POOL_FULL + n}, 0)\n  object_shown({POOL_HALF + n}, 1)")
    s.add(f"  wait(25)\n  object_shown({POOL_HALF + n}, 0)\n  set({flag(POOLS[n])})")
    if n == len(POOLS) - 1:
        s.add(f"  collision_select_entry({POOL_LID}, -1)\n  collision_select_entry({POOL_BED}, 0)")
    s.add(f"  say(text.{name}_dry, 1)\n  ::stay::")


def drum(s, texts, key, question, line, after):
    """The great drum, which stills the wind of the galleries for good."""
    name = f"k{key}"
    texts[name] = ask_entry(question, ["Beat it.", "Not yet."])
    texts[name + "_beaten"] = say_entry(line)
    texts[name + "_after"] = say_entry(after)
    s.add(f"  if flag({flag(DRUM)}) == 1 then\n    say(text.{name}_after, 1)\n    goto stay\n  end")
    s.add(f"  ask(2, text.{name}, 1)\n  switch(var.answer, 0, beat, 1, stay)\n  ::beat::")
    s.add(f"  set({flag(DRUM)})\n  wait(20)\n  object_shown({WINDY}, 0)\n  object_shown({STILL}, 1)")
    s.add(f"  say(text.{name}_beaten, 1)\n  ::stay::")


def lantern(s, texts, key, n, question):
    """A lantern of the year: it burns on if the one before it does, else a draught puts all out."""
    name = f"k{key}"
    texts[name] = ask_entry(question, ["Light it.", "Not yet."])
    texts["burns"] = say_entry("The lantern burns with a steady flame.")
    texts["draught"] = say_entry("A cold draught runs down the corridor.\nEvery lantern goes out.")
    s.add(f"  if flag({flag(YEAR[n])}) == 1 then\n    say(text.burns, 1)\n    goto stay\n  end")
    s.add(f"  ask(2, text.{name}, 1)\n  switch(var.answer, 0, light, 1, stay)\n  ::light::")
    s.add(f"  object_shown({LANTERN + n}, 1)\n  object_shown({LANTERN_GLOW + n}, 1)\n  wait(20)")
    if n:
        s.add(f"  if flag({flag(YEAR[n - 1])}) == 0 then")
        for k, f in enumerate(YEAR):
            s.add(f"    object_shown({LANTERN + k}, 0)\n    object_shown({LANTERN_GLOW + k}, 0)")
            s.add(f"    clear({flag(f)})")
        s.add("    say(text.draught, 1)\n    goto stay\n  end")
    s.add(f"  set({flag(YEAR[n])})")
    if n == len(YEAR) - 1:
        texts["year"] = say_entry("The year has turned. The lamps wake, and the\ncharms fall from the golden doors!")
        s.add(f"  object_shown({LAMPS}, 1)\n  object_shown({LAMPS_GLOW}, 1)\n  wait(20)")
        s.add(f"  object_shown({DOOR_SEAL}, 0)\n  say(text.year, 1)")
    s.add("  ::stay::")


def fight(s, name, fight_flag, beaten_flag, refused):
    """Asks text.<name>_ask; Fight sets the fight's flag and asks for the battle (the room checks
    the result as it loads back, in loop()). When it was won before, `refused` is said instead."""
    s.add(f"  if flag({flag(beaten_flag)}) == 1 then\n    say(text.{refused}, 1)\n    goto stay\n  end")
    s.add(f"  say(text.{name}, 1)\n  ask(2, text.{name}_ask, 1)")
    s.add("  switch(var.answer, 0, fight, 1, stay)")
    s.add(f"  ::fight::\n  set({flag(fight_flag)})\n  fade_to_black(30)\n  wait(30)")
    s.add(f"  create_event_object(var.v10)\n  {BATTLE}\n  goto done")
    s.add("  ::stay::")
    touch_end(s)
    s.add("  ::done::")


def ask_entry(question, choices):
    picks = r"\\n".join("[" + body(c) + "]" for c in choices)
    return "{ speaker = [[" + question + ']], "' + picks + r'\\e" }'


class Script:
    def __init__(self):
        self.lines = []

    def add(self, text=""):
        self.lines.extend(text.split("\n") if text else [""])


def touch_start(s):
    s.add("  set(flags.f043F)\n  create_slot_object(var.v10)\n  wait(1)\n  post_type6_tag12(var.v10, 1, none, 1)")


def touch_end(s):
    s.add("  create_event_object(var.v10)\n  clear(flags.f043F)")


def came(room, letter):
    """The flags that say, to a room of OWN, that the player comes from `letter`."""
    ways = list(OWN[room]["ways"]) if room in OWN else []
    number = ways.index(letter) if letter in ways else 0
    return [f for k, f in enumerate(CAME) if number >> k & 1]


def start_lines(letter):
    """Where the player stands as the room starts, and its camera."""
    out = []
    ways = list(OWN[letter]["ways"].values())
    assert len(ways) <= 1 << len(CAME), letter
    for number in [*range(1, len(ways)), 0]:
        if number:
            sums = " and ".join(f"flag({flag(f)}) == {number >> k & 1}" for k, f in enumerate(CAME))
            out.append(f"  {'elseif' if out else 'if'} {sums} then")
        elif out:
            out.append("  else")
        (x, y, z, heading), eye = ways[number]
        room = "  " if len(ways) == 1 else "    "
        out.append(f"{room}route_command_kind1(0, {x}, {y}, {z}, {heading})")
        out.append(f"{room}camera_effect1_vector28({', '.join(map(str, eye))}, 0)")
    if len(ways) > 1:
        out.append("  end")
    if letter in encounters.ROOMS:      # back from a random battle: where it began, as in the disc's scripts
        eye = ways[0][1]
        out = ["  if var.v15 == 10000 then", "    apply_route_snapshot()",
               f"    camera_effect1_vector28({', '.join(map(str, eye))}, 0)", "  else",
               *(f"  {line}" for line in out), "  end"]
    return [*out, *(f"  clear({flag(f)})" for f in CAME)]


def go_or_stay(s, text_name, letter, room):
    s.add(f"  ask(2, text.{text_name}, 1)")
    s.add("  switch(var.answer, 0, go, 1, stay)")
    s.add("  ::go::")
    if room == "sky":
        s.add("  fade_to_black(30)\n  create_event_object(var.v10)\n  clear(flags.f043F)")
        s.add("  warp_request_stage(files.me099a_sct)")
    else:
        s.add("  fade_to_black(30)\n  create_event_object(var.v10)\n  clear(flags.f043F)")
        for f in came(room, letter):
            s.add(f"  set({flag(f)})")
        s.add(f"  warp_request_stage(files.me362{room}_sct)")
    s.add("  goto done")
    s.add("  ::stay::")
    touch_end(s)
    s.add("  ::done::")


def room_files(letter, title, keys, entry):
    s = Script()
    texts = {}
    roles = OWN[letter]["names"]
    s.add(f"-- events/me362{letter}.lua: the Twin Dragon Pagoda's {title} (route 362{letter}, a room of")
    s.add(f"-- the mod's own: files/field/a362{letter}.mld). Written by")
    s.add("-- tools/mods/twin_dragon_pagoda/gen_rooms.py from its table: edit that and run it again.")
    s.add("-- The room's keys and what they are here:")
    s.add("--")
    for key in sorted(keys):
        what = keys[key]
        if what[0] in ("door", "lift", "drop", "hidden"):
            does = f"{what[0]} to 362{what[1]}"
        elif what[0] == "shut":
            does = f"door to 362{what[1]}, once 0x{what[3]:X} is set"
        elif what[0] == "lantern":
            does = f"lantern {what[1] + 1} of {len(YEAR)}"
        elif what[0] == "bell":
            does = f"bell {what[1] + 1} of {len(BELLS)}"
        elif what[0] == "sluice":
            does = f"empties pool {len(POOLS) - what[1]} of {len(POOLS)}"
        elif what[0] == "seal":
            does = f"{SEALS[what[1]][1]} ({what[1]}) to 362{what[2]}"
        elif what[0] == "altar":
            does = f"altar: {what[2]}'s fight, the {SCALES[what[1]][1]}"
        elif what[0] == "chest" and len(what) > 5:
            does = f"chest (once the {SCALES[what[5]][1]} is won)"
        elif what[0] == "twins":
            does = "twins: Kinryu and Ginryu's fight"
        else:
            does = what[0]
        s.add(f"--   {key}  {roles[key]:<24} {does}")
    s.add("--")
    s.add("-- The flags are listed in gen_rooms.py.")
    s.add(f'local text = require "text/me362{letter}"')
    s.add()
    s.add(f"date({DATE[0]}, {DATE[1]}, {DATE[2]}, 0)")
    s.add()
    s.add("function init()\n  set(flags.f043F)\n  fade_layer_level(1)\n  fade_layer_enabled(1)\n  pagoda_music()")
    if letter == "w":           # whoever comes back from the shrine has a way, also in a save of the copies' time
        s.add(f"  if flag({flag(CAME[0])}) == 1 then\n" + "\n".join(f"    set({flag(f)})" for f in POOLS) + "\n  end")
    s.add("\n".join([*start_lines(letter), *shown(letter, keys)]))
    s.add(f"  clear({flag(0xD00)})\n  return\nend")
    s.add()
    s.add(f"function loop()\n  if flag({flag(0xD00)}) == 0 then\n    fn_8020170C(30)\n    set({flag(0xD00)})")
    for key, fight_flag, won_flags in room_fights(keys):
        # var.v15 is 10000 when the room loads back from a battle, as in the disc's scripts; a lost
        # battle ends on the game over screen and never comes back here
        what = keys[key]
        if what[0] == "altar":
            texts[f"k{key}_won"] = say_entry(f"{what[2]} falls!\nYou take the {SCALES[what[1]][1]}!")
        else:
            texts[f"k{key}_won"] = say_entry(what[2])
        s.add(f"    if flag({flag(fight_flag)}) == 1 then\n      clear({flag(fight_flag)})")
        s.add("      if var.v15 == 10000 then")
        for won_flag in won_flags:
            s.add(f"        set({flag(won_flag)})")
        if what[0] == "twins":
            s.add(f"        object_shown({TWINS}, 0)")
        s.add("        wait(15)")
        s.add(f"        say(text.k{key}_won, 1)")
        if what[0] == "altar":
            s.add("\n".join(f"        object_shown({k}, 0)" for k in (ALTAR_SCALE, SCALE_GLOW, CHARMS)))
        elif what[0] == "twins":
            storm_breaks(s)
            texts[f"k{key}_breaks"] = say_entry(what[3])
            s.add(f"        wait(20)\n        say(text.k{key}_breaks, 1)")
        s.add("      end\n    end")
    if entry is not None:
        texts["entry"] = say_entry(entry)
        once = FIRST_VISIT.get(letter)
        sets = ON_ENTER_SETS.get(letter)
        until = ENTRY_UNTIL.get(letter)
        if once is not None:
            s.add(f"    if flag({flag(once)}) == 0 then")
            if letter == "a":
                looks_up(s)
            else:
                s.add("      wait(15)\n      say(text.entry, 1)")
            s.add(f"      set({flag(once)})\n    end")
        elif sets is not None:
            s.add(f"    if flag({flag(sets)}) == 0 then\n      wait(15)\n      say(text.entry, 1)\n"
                  f"      set({flag(sets)})\n    end")
        elif until is not None:
            s.add(f"    if flag({flag(until)}) == 0 then\n      wait(15)\n      say(text.entry, 1)\n    end")
        else:
            s.add("    wait(15)\n    say(text.entry, 1)")
    s.add("    clear(flags.f043F)\n  end")
    if letter == "k":
        gust(s)
    elif letter == "t":
        bolts(s)
    elif letter in STORMY:
        flashes(s)
    s.add("  return\nend")
    s.add()
    s.add("-- The music: the dungeon theme Mt. Kazai's halls play (M0250), and the Great Silver")
    s.add("-- Shrine's sounds (M5280000), as Smugglers' Hollow does.")
    s.add("function pagoda_music()\n  dispatch_prefixed(files.M0250)\n  dispatch_prefixed(files.M5280000)")
    s.add("  release_playback()\n  music_request(2, 0, 30)\n  return\nend")

    for key in sorted(keys):
        what = keys[key]
        kind = what[0]
        name = f"k{key}"
        s.add()
        s.add(f"function M0{key}()")
        touch_start(s)
        if kind == "door":
            texts[name] = ask_entry(what[2], ["Go.", "Stay."])
            go_or_stay(s, name, letter, what[1])
        elif kind == "leave":
            texts[name] = ask_entry(what[1], ["Cast off.", "Stay."])
            go_or_stay(s, name, letter, "sky")
        elif kind == "seal":
            seal_flag, seal_name, first, second = SEALS[what[1]]
            texts[name] = ask_entry(what[3], ["Go.", "Stay."])
            texts[name + "_shut"] = say_entry(
                f"The {seal_name} is sealed. Two hollows in it\nwait for a gold scale and a silver scale.")
            texts[name + "_open"] = say_entry(
                f"The {SCALES[first][1]} and the {SCALES[second][1]}\nfit the hollows. The {seal_name} opens!")
            s.add(f"  if flag({flag(seal_flag)}) == 0 then")
            s.add(f"    if flag({flag(SCALES[first][0])}) == 1 and flag({flag(SCALES[second][0])}) == 1 then")
            s.add(f"      say(text.{name}_open, 1)\n      set({flag(seal_flag)})")
            s.add(f"    else\n      say(text.{name}_shut, 1)\n      goto stay\n    end\n  end")
            go_or_stay(s, name, letter, what[2])
        elif kind == "lift":
            texts[name] = ask_entry(what[2], ["Ride it.", "Stay."])
            texts[name + "_dark"] = say_entry("The lantern lift is dark and still. Something\nabove must wake it.")
            s.add(f"  if flag({flag(LIFT)}) == 0 then\n    say(text.{name}_dark, 1)\n    goto stay\n  end")
            go_or_stay(s, name, letter, what[1])
        elif kind == "drop":
            texts[name] = ask_entry(what[2], ["Jump.", "Stay."])
            go_or_stay(s, name, letter, what[1])
        elif kind == "hidden":
            texts[name] = ask_entry(what[2], ["Go.", "Stay."])
            texts[name + "_found"] = say_entry(what[4])
            s.add(f"  if flag({flag(what[3])}) == 0 then\n    say(text.{name}_found, 1)\n"
                  f"    set({flag(what[3])})" + "".join(f"\n    object_shown({k}, {on})" for on, k in enumerate(
                      what[5] if len(what) > 5 else ())) + "\n  end")
            go_or_stay(s, name, letter, what[1])
        elif kind == "shut":
            texts[name] = ask_entry(what[2], ["Go.", "Stay."])
            texts[name + "_shut"] = say_entry(what[4])
            s.add(f"  if flag({flag(what[3])}) == 0 then\n    say(text.{name}_shut, 1)\n    goto stay\n  end")
            go_or_stay(s, name, letter, what[1])
        elif kind == "lantern":
            lantern(s, texts, key, what[1], what[2])
            touch_end(s)
        elif kind == "bell":
            bell(s, texts, key, what[1], what[2])
            touch_end(s)
        elif kind == "drum":
            drum(s, texts, key, *what[1:])
            touch_end(s)
        elif kind == "sluice":
            sluice(s, texts, key, *what[1:])
            touch_end(s)
        elif kind == "altar":
            scale, guardian, line = what[1:4]
            if len(what) > 4:       # it sleeps until a puzzle's flag is set, but for a save that won already
                texts[name + "_asleep"] = say_entry(what[5])
                s.add(f"  if flag({flag(what[4])}) == 0 and flag({flag(BEATEN[scale])}) == 0 then")
                s.add(f"    say(text.{name}_asleep, 1)\n    goto stay\n  end")
            scale_name = SCALES[scale][1]
            texts[name] = say_entry(line)
            texts[name + "_ask"] = ask_entry(f"Face {guardian} for the {scale_name}?", ["Fight.", "Not yet."])
            texts[name + "_empty"] = say_entry(f"{guardian}'s seat is empty. The scale is yours.")
            fight(s, name, FIGHTS[scale], BEATEN[scale], name + "_empty")
        elif kind == "twins":
            texts[name] = say_entry(what[1])
            texts[name + "_ask"] = ask_entry("Face Kinryu and Ginryu?", ["Fight.", "Not yet."])
            texts[name + "_after"] = say_entry(what[4])
            fight(s, name, TWINS_FIGHT, TWINS_FELL, name + "_after")
        else:
            if kind == "chest":
                chest_flag, items, gold, line = what[1:5]
                scale = what[5] if len(what) > 5 else None
                texts[name] = say_entry(line)
                texts[name + "_empty"] = say_entry("The chest is empty.")
                if scale is not None:
                    texts[name + "_barred"] = say_entry(
                        "Paper charms hold the chest shut, as long\nas the altar's guardian stands.")
                    s.add(f"  if flag({flag(SCALES[scale][0])}) == 0 then\n    say(text.{name}_barred, 1)")
                    s.add(f"  elseif flag({flag(chest_flag)}) == 0 then")
                else:
                    s.add(f"  if flag({flag(chest_flag)}) == 0 then")
                if items:
                    # get_item_count leaves the count in variable 36
                    texts[name + "_full"] = say_entry("You can carry no more of these.\nYou leave the chest shut.")
                    s.add(f"    get_item_count({items[0]})")
                    s.add(f"    if var.v36 >= 99 then\n      say(text.{name}_full, 1)\n      goto shut\n    end")
                for item in items:
                    s.add(f"    add_item({item})")
                if gold:
                    s.add(f"    var.gold = var.gold + {gold}")
                s.add(f"    set({flag(chest_flag)})")
                s.add("\n".join(f"    object_shown({k}, {on})" for k, on in (
                    (LID_SHUT, 0), (LID_OPEN, 1), (LID_GLOW, 1))))
                s.add(f"    say(text.{name}, 1)")
                s.add(f"  else\n    say(text.{name}_empty, 1)\n  end")
                if items:
                    s.add("  ::shut::")
            elif kind in ("spring", "font"):
                texts[name] = say_entry(what[1])
                s.add(f"  party_restore_hp()\n  party_restore_mp()\n  say(text.{name}, 1)")
                if kind == "font":
                    # As a disc save point does (me008b's M04411): the scene's save location,
                    # then the save screen. The save list names the place by the route (place:).
                    s.add("  byte.b44 = 45\n  route_transition_wait()")
            elif kind == "pearl":
                texts[name] = say_entry(what[1])
                texts[name + "_awake"] = say_entry(what[2])
                s.add(f"  if flag({flag(TWINS_FELL)}) == 0 then\n    say(text.{name}, 1)")
                texts[name + "_learned"] = say_entry(what[3])
                texts[name + "_after"] = say_entry(what[4])
                s.add(f"  elseif flag({flag(PEARL_TAKEN)}) == 0 then\n    say(text.{name}_awake, 1)")
                s.add(f"    set({flag(PEARL_TAKEN)})\n    party_learn(party.aika, {PEARL_MOVE})")
                s.add(f"    object_shown({PEARL}, 0)\n    object_shown({PEARL_GLOW}, 0)")
                s.add(f"    say(text.{name}_learned, 1)")
                # Again at every later touch: it teaches nothing twice, and puts right a save
                # that has the flag and not the move.
                s.add(f"  else\n    party_learn(party.aika, {PEARL_MOVE})\n    say(text.{name}_after, 1)\n  end")
            elif len(what) > 2:  # a note that changes
                texts[name] = say_entry(what[1])
                texts[name + "_after"] = say_entry(what[2])
                done = what[3] if len(what) > 3 else TWINS_FELL
                s.add(f"  if flag({flag(done)}) == 0 then\n    say(text.{name}, 1)")
                s.add(f"  else\n    say(text.{name}_after, 1)\n  end")
            else:  # note
                texts[name] = say_entry(what[1])
                s.add(f"  say(text.{name}, 1)")
            touch_end(s)
        s.add("  return\nend")

    script = "\n".join(s.lines) + "\n"
    out = [f"-- text/me362{letter}.lua: the Twin Dragon Pagoda's {title}, the mod's own lines.",
           "-- Written by tools/mods/twin_dragon_pagoda/gen_rooms.py.", "return {"]
    for k, v in texts.items():
        out.append(f"  {k} = {v},")
    out.append("}")
    return script, "\n".join(out) + "\n"


def check():
    letters = [r[0] for r in ROOMS]
    assert letters == [chr(ord("a") + i) for i in range(26)], letters
    flags_used = {}
    leads = {}
    for letter, _, _, keys, _ in ROOMS:
        assert set(keys) <= set(OWN[letter]["names"]), (letter, sorted(keys))
        for key, what in keys.items():
            target = {"door": 1, "lift": 1, "drop": 1, "hidden": 1, "shut": 1, "seal": 2}.get(what[0])
            if target is not None:
                assert what[target] in letters and what[target] != letter, (letter, key)
                leads.setdefault(what[target], set()).add(letter)
            if what[0] == "chest":
                assert what[1] not in flags_used, (letter, key, hex(what[1]))
                assert 0xD10 <= what[1] <= 0xD1F
                assert len(set(what[2])) <= 1, (letter, key)
                flags_used[what[1]] = letter
                if len(what) > 5:  # gated by a scale: that scale's altar is in the same room
                    assert any(w[0] == "altar" and w[1] == what[5] for w in keys.values()), (letter, key)
            if what[0] == "altar":
                assert what[1] in SCALES and what[1] in FIGHTS, (letter, key)
                assert ("altar", what[1]) not in flags_used, (letter, key)
                flags_used[("altar", what[1])] = letter
        # a room's objects have one key each, so there is one chest and one altar in it at most
        assert all([w[0] for w in keys.values()].count(kind) <= 1 for kind in ("chest", "altar")), letter
        for kind, all_ in (("lantern", YEAR), ("bell", BELLS), ("sluice", POOLS)):
            assert sorted(w[1] for w in keys.values() if w[0] == kind) in ([], [*range(len(all_))]), letter
        for key, what in keys.items():
            for line in what[1:]:
                if isinstance(line, str):
                    for part in line.split("\n"):
                        assert len(part) <= 48, (letter, key, part)  # the disc's lines run to 48
    leads["a"].add("sky")
    for letter, room in OWN.items():
        assert set(room["ways"]) == leads[letter], (letter, sorted(leads[letter]))


def files():
    """Every file the table gives: {its path in the mod's folder: its text}."""
    check()
    out = {}
    names = ['  M0250 = "M0250",', '  M5280000 = "M5280000",', '  me099a_sct = "me099a.sct",']
    for letter, title, disc, keys, entry in ROOMS:
        script, text = room_files(letter, title, keys, entry)
        out[f"events/me362{letter}.lua"] = script
        out[f"text/me362{letter}.lua"] = text
        out[f"files/field/me362{letter}.sct.from"] = f"field/me{disc}.sct\n"
        names.append(f'  me362{letter}_sct = "me362{letter}.sct",')
        if letter in encounters.ROOMS:
            assert entry is None, letter    # its line would be said again after each battle
            out[f"files/field/a362{letter}_ep.enp.from"] = f"field/{encounters.ROOMS[letter][0][0]}_ep.enp\n"
    out["names/files.lua"] = (
        "-- The names this mod's scripts pass as files.<name>: its rooms (files/field) and the world\n"
        "-- map, so the scripts compile for a player who never converted the disc. Written by\n"
        "-- tools/mods/twin_dragon_pagoda/gen_rooms.py.\n"
        "return {\n" + "\n".join(names) + "\n}\n")
    return out


def rates_path(letter):
    return os.path.join(MOD, "files", "field", f"a362{letter}.ect")


def main():
    for name, text in files().items():
        path = os.path.join(MOD, *name.split("/"))
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
    for letter in encounters.ROOMS:
        with open(rates_path(letter), "wb") as f:
            f.write(encounters.rates(letter))
    print(f"wrote {len(ROOMS)} rooms under {os.path.relpath(MOD, ROOT)}")


if __name__ == "__main__":
    sys.exit(main())
