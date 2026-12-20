# Sky Sanctum

**Sky Sanctum** by bmfrench89: a small new area for *Skies of Arcadia Legends*, first made
for another port and being brought over to Skies Eternal piece by piece. Its home is
https://github.com/bmfrench89/skies-eternal.

It adds four rooms with their own scripts (the Antechamber, the Sanctum Core, the
Aether Pinnacle and the Six-Moon Ring), the Core's boss, the Pinnacle's Astral Trial, the
Ring's four trials, and a way in from the world map at Sailors' Island. The original's own models (the island, the Pinnacle) and its
on-screen names are not ported.

## Turning it on

The game puts this mod in your scripts folder's `mods/` turned off. Turn it on in the
launcher (Mods, Installed mods). The rooms are built from your own disc as the game runs,
so the mod holds no game data.

## What it adds

- **Route 360.** `files/` names the disc rooms the new rooms are copied from, as
  `.from` files (docs/modding/files.md, "Copies of disc files"): 360a from room 101b,
  360b from room 028f, 360c from room 028g and 360d from room 028e, with their scripts,
  encounters and effects.
- **The way in**, `events/add/me099.lua`: an addition to the world map's scripts
  (docs/modding/field-scripts.md, "Adding to a disc script"). The original's spire stood
  beside Sailors' Island, so landing there asks whether to land or fly on to the Sky
  Sanctum, which takes you to the Antechamber. It wraps the island's own landing, so it
  appears only where the island can be landed on.
- **The Sanctum Core (360b)** has its own field script, `events/me360b.lua`: the room
  fades in, and the first visit shows a short message. The room's things to look at
  become the Restoration Crystal (HP and MP back), the Boss Altar, the conduit up to the
  Pinnacle (sealed until the Warden falls), a tome and a star chart, which offers the
  stair down to the Six-Moon Ring, and its door leads back to the Antechamber. Its flags start at 0xC00, which no disc script uses.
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

- **The Six-Moon Ring's hall**, `files/field/a360d.mld.patch`: the room's walls, floors and
  fittings are all new, made in Blender for this mod (an arcade open to the night sky, a
  lapis floor with the six moons' emblem, the moon font, the victors' dais with the
  champions' stele, the altar's alcove, braziers in the moons' colours, the gate). The
  patch changes the copy of room 028e (docs/modding/files.md, "A copy with a patch") and
  carries only the new models and pictures; `tools/mods/six_moon_ring` builds it. Without
  the patch (another region's disc), the Ring is the copied room as it is.
- **The Six-Moon Ring (360d)**, `events/me360d.lua`: an arena. Its altar starts a trial
  of six rounds, each an echo of a past foe, one for each moon (Diatrima, Vigoro,
  Nirvinus, Jao, Mao and Muraji together, Galcian, Ramirez); after each round you fight
  on or leave, which ends the trial. Four trials, each opened by winning the one before
  it once the story has reached its stage: the Deckhand's from the first visit, the
  Pirate's once Ixa'taka's king is met, the Captain's once the Blue Crystal is won, the
  Legend's after the Rains of Destruction. Each rests you less: the Ring restores the
  party after every round of the Deckhand's, after the second and the fourth of the
  Pirate's, after the third of the Captain's, never in the Legend's.
  The moon font restores HP and MP outside a trial, and the champions' tablet shows the
  trials won. A first win's prize: the Deckhand's Band and 3000 gold, the Pirate's Charm
  and 10000, the Moonlit Medal and 25000, the Six-Moon Crest, the Six-Moon Cutlass and
  50000 (accessories 223 to 226 and weapon 79 of the disc's unused records,
  `tables/six_moon_ring.lua`), and for the Legend's Trial also Vyse's new S-move, Six-Moon
  Tempest; a win after that, Moonberries and gold.
- **Six-Moon Tempest**, magic id 62 (one of the two S-moves the port adds for mods,
  docs/new-moves.md): SP 28, power 45 on every enemy, taught by the field command
  `party_learn`. Its record is `tables/six_moon_tempest.lua`, its action records
  `effects/bchara/ma000_std.lua`, its scene `effects/bchara/ma0000_std.lua` (about 340
  frames: the draw, six moons rising, six blades falling, the moons merging into a full
  moon, a last slash across every enemy) and its hit `effects/bchara/damage_std.lua`, all
  from our own pieces: the 32 models and cameras in `files/beff/d240620000.mlk`, built
  from Blender by `tools/mods/six_moon_tempest/build.py`.
- **The echoes**, story battle rows 247, 248, 249, 252, 253 and 254 in `enemies.lua`,
  copies of the story's bosses with `copy_of`. Their stats are worked out as each battle
  loads, from the trial and the party's level (docs/modding/enemy-scripts.md, "Stats that
  follow the story"), so each trial is as hard at whatever level it is fought, and the
  later trials are harder at the same level and use more of the originals' worst moves
  (instant death from the Pirate's on). Their party slots are the party you have ("A
  battle for the party you have").

The boss needs the converted enemy scripts (the game converts them on the first run).
Row 250's party slots are the original's (characters 0, 1, 2 and 5). With a save from
the game's start, only the members who had joined (Vyse and Aika) fought.

The mod's text is English. With French, German or Spanish the game plays the European
disc's own scene scripts, so it leaves the Sanctum out for that run: Sailors' Island asks
nothing, and a save made in the Sanctum loads on the world map. The same happens if one
of its rooms' scripts does not compile, and the log names the line
(docs/modding/field-scripts.md, "Field scripts in a mod").
