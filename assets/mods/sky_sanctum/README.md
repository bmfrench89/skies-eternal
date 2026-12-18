# Sky Sanctum

**Sky Sanctum** by bmfrench89: a small new area for *Skies of Arcadia Legends*, first made
for another port and being brought over to Skies Eternal piece by piece. Its home is
https://github.com/bmfrench89/skies-eternal.

This mod is unfinished. Today it adds two rooms with their own scripts, the Antechamber and
the Sanctum Core, and the Core's boss; the way in from the world map is still to come.

## Turning it on

The game puts this mod in your scripts folder's `mods/` turned off. Turn it on in the
launcher (Mods, Installed mods). The rooms are built from your own disc as the game runs,
so the mod holds no game data.

## What it adds

- **Route 360.** `files/` names the disc rooms the new rooms are copied from, as
  `.from` files (docs/modding/files.md, "Copies of disc files"): 360a from room 101b and
  360b from room 028f, with their scripts, encounters and effects.
- **The Sanctum Core (360b)** has its own field script, `events/me360b.lua`: the room
  fades in, and the first visit shows a short message. The room's things to look at
  become the Restoration Crystal (HP and MP back), the Boss Altar, the sealed conduit to
  the Pinnacle, a tome and a star chart, and its door leads back to the Antechamber. Its
  flags start at 0xC00, which no disc script uses. `names/files.lua` names the rooms the
  disc lacks, for the scripts' `files.<name>`.
- **The Antechamber (360a)**, `events/me360a.lua`: the lower deck of the copied room. Its
  chest is the Ancient Reliquary (a Sacri Crystal and 1000 gold, once), and its door leads
  on to the Core or out to the world map. The copied room's upper deck and its other doors
  do nothing.
- **The Aether Warden**, `enemies.lua`: the Boss Altar's battle (story battle row 250,
  with the story battles' enemy 99; no disc script asks for either, so no battle of the
  game changes). 18000 HP. Its Moon Stone weaknesses shift as it weakens: blue and
  silver shield, then red and yellow, then a prism that turns each round
  (docs/modding/enemy-scripts.md, "Phases"). It looks like the enemy whose record it
  borrows. Beating it opens the conduit, and the altar offers a rematch.

The boss needs the converted enemy scripts (the game converts them on the first run).
Row 250's party slots are the original's (characters 0, 1, 2 and 5). With a save from
the game's start, only the members who had joined (Vyse and Aika) fought.

There is no way in yet but a warp to `ME360A.sct` or `ME360B.sct`. Still to come: the
Aether Pinnacle above the Core, and an entry from the world map.
