# The three disc rooms the Twin Dragon Pagoda's rooms are copies of (gen_rooms.py SHELLS), as
# the dungeon build needs them: which of each room's textures a role takes, which records
# lose their geometry, and where the things the room's collision keeps stand.
#
# Measured from models.py's export of each room and from navmaps of the game's own collision
# on the Thor (docs/twin-dragon-pagoda.md, slice 1 notes). All three share one plan: an
# octagon (walls at apothem 41.8, 47.7 high) whose middle is sunk to y -1 out to apothem 31.6,
# a walkway at y 0 round it, a landing at y 1 before the door in the south-west wall with a
# pillar each side of the door, a dais (y 7) against the east walls, and a corner the
# collision closes in the north-west. Game coordinates: x east, y up, z south.

ROLES = {  # the texture each role takes (256 x 256; scroll and water 128 x 128), all used only by
           # the emptied records
    "028g": {"floor": "h28a030", "walk": "h28a031", "wall": "h28a032", "wood": "h28a033", "ceil": "h28a034", "atlas": "h28a011"},
    "028f": {"floor": "h28a009", "walk": "h28a003", "wall": "h28a001", "wood": "h28a000", "ceil": "h28a002", "atlas": "h28a011",
             "scroll": "h28a006", "water": "h28a013"},
    "028e": {"floor": "h28a009", "walk": "h28a021", "wall": "h28a001", "wood": "h28a000", "ceil": "h28a002", "atlas": "h28a011",
             "scroll": "h28a026", "water": "h28a024"},
}

EMPTY = {  # records whose geometry the dungeon replaces (their collision, keys and effects stay)
    "028g": ("ground", "motscpt", "pchangemot", "doorwall"),
    "028f": ("ground", "pchangemot", "wallmot"),
    "028e": ("ground", "walluv", "wall", "pchangemot"),
}

# The posts the collision keeps on the floor before the dais (x, z, radius).
POSTS = {
    "028g": [(14.2, 23.6, 2.2), (14.9, 11.1, 2.2), (25.5, -4.2, 2.2)],
    "028f": [(16.3, 22.5, 2.2), (18.8, 5.7, 2.2)],
    "028e": [(16.3, 22.5, 2.2), (18.8, 5.7, 2.2)],
}

# The dais's edge at y 7, from the east wall round to the south-east wall (x, z).
DAIS = [(41.8, -3.9), (35.9, -3.2), (29.3, 0.1), (24.2, 5.5), (21.2, 12.4), (20.8, 19.8), (22.9, 26.9),
        (27.1, 32.5), (41.8, 17.3)]

# What stands at each key the shell's rooms use (the trigger boxes' centres, as the wall each
# faces: side by its outward angle in degrees, x = cos, z = sin; along = across that wall).
# The rooms of a shell use a key for different things (a door in one, an altar or a chest in
# another), so each fitting is one that serves its key's uses well enough until each room is
# built for itself (slice 6):
#   gate        a torii before a dark passage (doors, the altars' shrines, chests' alcoves)
#   storehouse  a low iron-bound door (notes, a door, chests)
#   stairdoor   a doorway up on the dais, a stair down from it (x, z where it meets the edge)
#   seal        a great door with a gold hollow and a silver one (the seal doors)
#   niche       a spring basin under a hanging scroll (the spring, notes)
#   lift        the lantern lift's cage on the north-west platform
#   altar       water falling behind a stone altar (the waterfall's hollow, the pearl's altar)
#   panel       the twin dragons carved on the wall
#   crack       a crack down the wall over the dais (the cracked wall)
#   bench       a stone bench and a cold incense burner on the north-west platform
FITTINGS = {
    "028g": [("gate", 315, 5.0), ("storehouse", 270, -8.0)],                      # 4600, 4601
    "028f": [("stairdoor", 45, -0.7, (21.7, 22.7)), ("stairdoor", 0, 0.0, (29.3, 0.1)),  # 4600, 4601
             ("seal", 315, 7.1), ("lift", 225, 0.0), ("niche", 270, -7.0)],      # 4602, 4603, 4604
    "028e": [("gate", 90, 9.0), ("altar", 180, -9.0), ("crack", 45, 1.4),        # 4600, 4601, 4602
             ("panel", 315, 7.1), ("bench", 225, 0.0)],                          # 4603, 4604
}

# The north-west corner the collision closes: 028g's is blocked by a fallen wall (rubble);
# the others have a raised block there (y up to 5.5) from apothem 30 to the wall.
CORNER = {"028g": "rubble", "028f": "platform", "028e": "platform"}
