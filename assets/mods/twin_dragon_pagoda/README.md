# Twin Dragon Pagoda

**Twin Dragon Pagoda** by bmfrench89: a three-floor dungeon in the upper sky for *Skies of
Arcadia Legends*, above Yafutoma. Made for Skies Eternal; its home is
https://github.com/bmfrench89/skies-eternal. Being built: the plan and what each step adds are in
the fork's `docs/twin-dragon-pagoda.md`.

## Turning it on

The game puts this mod in your scripts folder's `mods/` turned off. Turn it on in the launcher
(Mods, Installed mods). The rooms are built from your own disc as the game runs, so the mod
holds no game data.

## What it adds so far (version 2, the plan's slice 1)

- **The way in**, `events/add/me099.lua`: once the Delphinus can fly above the high clouds,
  landing at Yafutoma asks whether to land or climb to the pagoda. It wraps Yafutoma's own
  landing, so it appears only where Yafutoma can be landed on.
- **Route 362, all 26 rooms**: the dock (362a), the Hall of Lanterns (362b to 362i), the Wind
  Galleries (362j to 362q), the Storm Sanctum (362r to 362y) and the summit (362z). Each is a
  copy of one of three of the Great Silver Shrine's rooms (`files/`, as `.from` files) with a
  script of its own; the room's door and things to look at are the pagoda's doors, altars,
  chests and springs. `mod.txt` names the route Twin Dragon Pagoda for the save list and the
  second screen.
- **A dungeon inside** (version 2): the Shrine rooms' white walls are replaced by the mod's
  own stone-and-timber interiors: flagstone floors, rough masonry, dark posts and beams, a
  coffered ceiling, paper lanterns and braziers, torii before the passages, a twin-dragon
  medallion in each floor, and a fitting at each thing to touch (a seal door with its two
  hollows, the lantern lift's cage, a spring under a scroll, a waterfall behind an altar).
  Each of the three is one patch on the disc's room, shared by every room built on it
  (`files/field/pagoda_028?.mld.patch`, named on the second line of each room's
  `a362?.mld.from`); the patches hold only the mod's own geometry and pictures, made by
  `tools/mods/twin_dragon_pagoda/build_dungeon.py` from Blender and drawn textures. The
  rooms' floors and walls stand where the disc's did, so where you can walk is unchanged.
- **The way up**: each floor's Gold wing (west) and Silver wing (east) end at an altar with a
  dragon scale; a floor's two scales open its Twin Seal Door. The lantern lift joins the
  Great Gate Hall and the Moon Font once the Moon Font is reached, a hole in the second
  floor drops to the Koi Garden, and the Moon Font heals and saves.

The rooms, their lines and the copies are written by `tools/mods/twin_dragon_pagoda/gen_rooms.py`
from one table; edit the table and run it again rather than editing the rooms. Its flags are
0xD00 to 0xD3F (`assets/mods/README.md`).

Still to come: the guardians and the twin dragons (the altars give their scales for now),
the prize, the puzzles, rooms and monsters of its own made in Blender, and an island in the
sky.
