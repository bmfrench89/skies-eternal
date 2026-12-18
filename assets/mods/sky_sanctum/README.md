# Sky Sanctum

**Sky Sanctum** by bmfrench89: a small new area for *Skies of Arcadia Legends*, first made
for another port and being brought over to Skies Eternal piece by piece. Its home is
https://github.com/bmfrench89/skies-eternal.

This mod is unfinished. Today it adds the Sanctum Core, one room with its own script.

## Turning it on

The game puts this mod in your scripts folder's `mods/` turned off. Turn it on in the
launcher (Mods, Installed mods). The rooms are built from your own disc as the game runs,
so the mod holds no game data.

## What it adds

- **Route 360.** `files/` names the disc rooms the new rooms are copied from, as
  `.from` files (docs/modding/files.md, "Copies of disc files"): 360a from room 101b and
  360b from room 028f, with their scripts, encounters and effects.
- **The Sanctum Core (360b)** has its own field script, `events/me360b.lua`: the room
  fades in, and the first visit shows a short message. Its flags are 0xC00 and 0xC01, which
  no disc script uses.

There is no way in yet but a warp to `ME360B.sct`. Still to come: the rest of the Core, the
outer hall (360a), a boss, and an entry from the world map.
