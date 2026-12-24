# Smugglers' Hollow

**Smugglers' Hollow** by bmfrench89: a hidden room beneath Pirate Isle for *Skies of Arcadia
Legends*, with a new sword for Vyse in its chest. Made for Skies Eternal; its home is
https://github.com/bmfrench89/skies-eternal.

## Turning it on

The game puts this mod in your scripts folder's `mods/` turned off. Turn it on in the
launcher (Mods, Installed mods). The room is built from your own disc as the game runs, so
the mod holds no game data.

## What it adds

- **The way in**, `events/add/me099.lua`: an addition to the world map's scripts
  (docs/modding/field-scripts.md, "Adding to a disc script"). Landing at Pirate Isle asks
  whether to land or search the cove beneath it, until the sword has been taken; after
  that the island's own landing plays at once. It wraps the island's own landing, so it
  appears only where the island can be landed on.
- **Route 361.** `files/` names the disc room the hollow is copied from, as `.from` files
  (docs/modding/files.md, "Copies of disc files"): 361a from room 122b, the wrecked hull
  Robinson lives in, with its script's file. `mod.txt` names the route Smugglers' Hollow
  for the save list and the second screen.
- **The hollow (361a)**, `events/me361a.lua`, its own field script: the castaway and his
  things are gone, the music is the Shrine Island dungeon's, and the first visit shows the
  hollow's name. The sailcloth, the dried fish, the bunk, the lamp and a smugglers' ledger
  on the desk have their own lines, and the door leads back to the ship, beside Pirate
  Isle. Its flags are 0xC20 to 0xC24, which no disc script uses (the bundled mods' flag
  ranges are listed in assets/mods/README.md).
- **The Corsair's Fang**, `tables/corsairs_fang.lua`, in the hollow's chest, once: Vyse's
  sword, attack 46, hit 94, Quick +4, 900 gold (it sells for 450). It is weapon 74, the
  first of six unused records on the disc, so no weapon of the game changes. In battle it
  looks like Vyse's first sword, the Cutlass.

To read the ledger, face the desk from its west side; from its south-west corner, A finds
the chest instead.

The copied room's chest shows open by the disc room's own chest flag (0x860). The hollow
lends that flag to its own chest while you are inside and gives it back at the door, so
Robinson's chest and the hollow's each keep their own.

The Fang's description is longer than the short text the six unused records share on the
disc. The fork keeps such a description in the text extension block the languages use
(docs/game-tables.md), so this mod needs a Skies Eternal build from this fork.

The mod's text is English. With French, German or Spanish the game plays the European
disc's own scene scripts, so it leaves the hollow out for that run: Pirate Isle asks
nothing, and a save made in the hollow loads on the world map. The sword's record and
description still change.
