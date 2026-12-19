# Sky Sanctum

**Sky Sanctum** by bmfrench89: a small new area for *Skies of Arcadia Legends*, first made
for another port and being brought over to Skies Eternal piece by piece. Its home is
https://github.com/bmfrench89/skies-eternal.

It adds three rooms with their own scripts (the Antechamber, the Sanctum Core and the
Aether Pinnacle), the Core's boss, the Pinnacle's Astral Trial, and a way in from the
world map at Sailors' Island. The original's own models (the island, the Pinnacle) and its
on-screen names are not ported.

## Turning it on

The game puts this mod in your scripts folder's `mods/` turned off. Turn it on in the
launcher (Mods, Installed mods). The rooms are built from your own disc as the game runs,
so the mod holds no game data.

## What it adds

- **Route 360.** `files/` names the disc rooms the new rooms are copied from, as
  `.from` files (docs/modding/files.md, "Copies of disc files"): 360a from room 101b,
  360b from room 028f and 360c from room 028g, with their scripts, encounters and effects.
- **The way in**, `events/add/me099.lua`: an addition to the world map's scripts
  (docs/modding/field-scripts.md, "Adding to a disc script"). The original's spire stood
  beside Sailors' Island, so landing there asks whether to land or fly on to the Sky
  Sanctum, which takes you to the Antechamber. It wraps the island's own landing, so it
  appears only where the island can be landed on.
- **The Sanctum Core (360b)** has its own field script, `events/me360b.lua`: the room
  fades in, and the first visit shows a short message. The room's things to look at
  become the Restoration Crystal (HP and MP back), the Boss Altar, the conduit up to the
  Pinnacle (sealed until the Warden falls), a tome and a star chart, and its door leads
  back to the Antechamber. Its flags start at 0xC00, which no disc script uses.
  `names/files.lua` names the rooms the disc lacks, for the scripts' `files.<name>`.
- **The Antechamber (360a)**, `events/me360a.lua`: the lower deck of the copied room. Its
  chest is the Ancient Reliquary (a Sacri Crystal and 1000 gold, once), and its door leads
  on to the Core or out to the world map, where the ship is back beside Sailors' Island. The copied room's upper deck and its other doors
  do nothing.
- **The Aether Warden**, `enemies.lua`: the Boss Altar's battle (story battle row 250,
  with the story battles' enemy 99; no disc script asks for either, so no battle of the
  game changes). 18000 HP. Its Moon Stone weaknesses shift as it weakens: blue and
  silver shield, then red and yellow, then a prism that turns each round
  (docs/modding/enemy-scripts.md, "Phases"). It looks like the enemy whose record it
  borrows. Beating it opens the conduit, and the altar offers a rematch.
- **The Aether Pinnacle (360c)**, `events/me360c.lua`, a Great Silver Shrine side room in
  place of the original's own model: the Aether Monolith (HP and MP back, and the
  Warden's blessing, a Sacri Crystal, once) and the Astral Trial Conduit.
- **The Astral Trial**, story battle row 251 in `enemies.lua`: the Astral Sovereign
  (24000 HP, resisting every Moon Stone until it is down to a quarter) and four Prism
  Cores (Pyro, Aero, Cryo and Volt, 3200 HP each, each casting its own magic). They are
  new enemies, copies of disc ones made with `copy_of`
  (docs/modding/enemy-scripts.md, "New story-battle enemies"), so each looks like the
  enemy it copies. Winning it is remembered, and the conduit then offers it again.

The boss needs the converted enemy scripts (the game converts them on the first run).
Row 250's party slots are the original's (characters 0, 1, 2 and 5). With a save from
the game's start, only the members who had joined (Vyse and Aika) fought.

The mod's text is English. With French, German or Spanish the game plays the European
disc's own scene scripts, so it leaves the Sanctum out for that run: Sailors' Island asks
nothing, and a save made in the Sanctum loads on the world map. The same happens if one
of its rooms' scripts does not compile, and the log names the line
(docs/modding/field-scripts.md, "Field scripts in a mod").
