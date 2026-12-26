"""Where and when everything happens in the Dragon Pearl's scene: the one place the numbers live.

Space is the battle effect's mode 0, as the Six-Moon Tempest's: the origin is Aika's place on
the ground, +Y is up, +Z is the way she faces, towards the enemies. One unit is the game's
(Aika is about 18 tall). Time is the effect clock, 30 frames a second.
"""

FPS = 30

AIKA_HEIGHT = 18.0
ENEMY_Z = 55.0                      # the enemy line's distance ahead
ENEMY_XS = (-20.0, 0.0, 20.0)       # three stand-ins; the line spans about x -30 to 30
ENEMY_HEIGHT, ENEMY_WIDTH = 22.0, 12.0

HIGH = (0.0, 40.0, ENEMY_Z)         # where the pearl hangs over the enemies
WAKE = (0.0, 26.0, 4.0)             # where it wakes to, over her head
LAND = (0.0, 4.0, ENEMY_Z)          # where it strikes

MOVE_ID = 63
ARCHIVE_NAME = "d240630000.mlk"     # the numbered name, which the battle reads before D2406300.MLK

# The beats: name, first frame, last frame, the camera's model id.
BEATS = (
    ("sigil", 0, 44, 5001600),
    ("flight", 44, 78, 5001601),
    ("coil", 78, 112, 5001602),
    ("gold sweep", 112, 146, 5001603),
    ("silver sweep", 146, 183, 5001604),
    ("ring", 183, 240, 5001605),
    ("fall", 240, 280, 5001606),
)
FINISH = 310                        # the scales have fallen; the battle's own camera is back from 280
DROP, STRIKE = 240, 252             # the pearl falls; it lands: the flash, the burst, the first hit
OUT = 41                            # the frame before gold's nose is out of the sigil: the dragons' row 0
SWALLOW = 7.5                       # how far a frame the light draws the dragons' bodies in
GONE = 265                          # it has taken all of them
FOV_DEGREES = 60.0                  # the effect camera's angle of view, up and down

# What the scene shows: model id -> (what, the frame its command starts at, the frame it finishes,
# frames of fade in, frames of fade out after the finish). A model's motion begins with its
# command, a row a frame. The scene's Lua file says the same (build.py checks it).
PIECES = {
    5001400: ("night", 4, 278, 16, 20),
    5001200: ("sigil", 2, 280, 0, 0),
    5001300: ("pearl", 10, 254, 0, 0),
    5001100: ("gold dragon", OUT, GONE, 0, 0),
    5001101: ("silver dragon", OUT, GONE, 0, 0),
    5001240: ("marks", 112, 238, 0, 0),
    5001310: ("burst", 250, 281, 0, 0),
    5001230: ("gold scales", 252, 309, 0, 0),
    5001231: ("silver scales", 252, 309, 0, 0),
}
# In the hit scene, on each enemy that is struck; its clock starts with the hit.
STRIKE_PIECES = {5001320: ("strike", 0, 20, 0, 0)}
