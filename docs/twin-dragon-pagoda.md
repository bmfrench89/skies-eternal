# The Twin Dragon Pagoda (plan)

Status (2026-12-28): all nine slices are built. The pilot has played the whole way through on the Thor, and won the
seven fights with real damage (slice 9 has the notes). Nobody has played it by hand yet. The layout and the fights were drawn up
with the user on a design canvas ("Twin Dragon Pagoda dungeon map", private to the user) and approved with
"spec it, slice it and get to it". This page is the plan; the notes under each slice say what the runs found, as
in [new-moves.md](new-moves.md).

A new bundled mod, **Twin Dragon Pagoda** (`assets/mods/twin_dragon_pagoda`, starts off): a
three-floor pagoda on a cloud-wrapped rock in the upper sky, above Yafutoma, reached once the
Delphinus can climb above the high clouds. Each floor splits into a Gold wing and a Silver
wing; a mini-boss at the end of each wing guards a dragon scale, and both scales open that
floor's Twin Seal Door. On the roof wait the twin dragons, Kinryū and Ginryū, as brand-new
models made in Blender. The prize is a new S-move on the last free id, 63.

## The design

### The way up

- **Where:** the upper sky, the layer above the high clouds (ship class bit 0x10 lifts the
  Delphinus's ceiling from about 150 to about 400). No random battles there. Above
  Yafutoma's sky, to fit the pagoda's look.
- **The dock:** the Delphinus moors beside a floating torii. A long stair climbs to the
  Great Gate.

### The floors

Gold wing to the west, Silver wing to the east, on every floor. A door is plain unless the
list says otherwise. Room ids are the plan's; their route letters are in slice 1.

**Floor 1, Hall of Lanterns.** The Twin Seal Door faces the player at once.

| Room | What it is |
| --- | --- |
| 1A Great Gate Hall | Entry from the dock. Healing spring. The lantern lift's lower end (works once 3G is reached). |
| 1B Lantern Corridor (gold) | Light four stone lanterns in order to unlock the door to 1C. |
| 1C Gold Shrine (gold) | Mini-boss Ikazuchi; Gold Scale I. |
| 1D Storeroom | Off 1B. A chest. |
| 1E Koi Garden (silver) | A waterfall from floor 2. The drop from 2F lands here. |
| 1F Silver Shrine (silver) | Mini-boss Utsusemi; Silver Scale I. |
| 1G Hidden Grotto (secret) | Behind 1E's waterfall. A rare chest. |
| 1H Stair Hall | Behind Twin Seal Door I (north of 1A). Stairs up. |

**Floor 2, Wind Galleries.** A ring of balconies around an open atrium, walkable either way;
the seal is at the far side.

| Room | What it is |
| --- | --- |
| 2A Landing | Stairs down. Doors west and east. |
| 2B Outer Gallery (gold) | Gusts push the party (calmed by 2H's drum). Rope bridge down to 2C. |
| 2C Bell Garden (gold) | Ring five bells in the order 2D's tablet gives; that wakes mini-boss Hayate. Gold Scale II. |
| 2H Drum Tower (gold) | A drum that stills 2B's wind. A chest. |
| 2D Hall of Scrolls (silver) | A tablet with the bell order for 2C. |
| 2E Silver Shrine (silver) | Mini-boss Shirasagi; Silver Scale II. |
| 2F Collapsed Hall (silver) | A chest; a hole drops to 1E (one way). |
| Twin Seal Door II | Between 2H and 2F; south of it, 2G. |
| 2G Stair Hall | Stairs up. |

**Floor 3, Storm Sanctum.** The heralds hold the last scales.

| Room | What it is |
| --- | --- |
| 3A Landing | Stairs down. |
| 3B Hall of a Thousand Pillars | A pillar maze; exits west, east and (through the gate) north. |
| 3C Lightning Bridge (gold) | Bolts strike in rhythm; cross between flashes. |
| 3D Gold Altar (gold) | Herald Raikirin; Gold Scale III. |
| 3H Echo Chamber (secret) | Behind a cracked wall in 3D. A rare chest. |
| 3E Rain Garden (silver) | Open the sluices in turn to drain the pools; that unlocks 3F. |
| 3F Silver Altar (silver) | Herald Kiri-orochi; Silver Scale III. |
| Dragon Gate | Needs both Scales III. |
| 3G Moon Font | Heal and save; the lantern lift's upper end; the last stair to the roof. |

**The Summit, Dragon's Crown.** An open round roof under a storm and a full moon. The twins
coil on the eaves to the west and east; the Dragon Pearl's altar at the north wakes after the
fight, with the prize and a warp back to the dock.

Shortcuts: broken seals stay open; the lantern lift joins 1A and 3G once 3G is reached; 2F's
drop leads back to floor 1. Each floor has its own random encounters; the dock has none.

### The scale guardians

Six mini-bosses. Gold wing guardians hit hard, like Kinryū; Silver wing guardians heal and
endure, like Ginryū. Each one teaches a trick the twins use on the roof.

| Scale | Guardian | Moon | What it does | Teaches |
| --- | --- | --- | --- | --- |
| Gold I | Ikazuchi, the Thunder Oni | Yellow | Drum Roll (a turn of drumming that also raises his attack and defence, then Thunderclap on the whole party); Club Smash on the hardest hitter; Thunder Drum at one member; below half HP he winds up every other turn. Weak to green, resists yellow. | Guard through a wind-up. |
| Silver I | Utsusemi, the Mirror Maiden | Silver | Turning Mirror (turns a new moon away each round; it stands in her mirror, and the chips show it too); a beam of that same moon at one member; Glint at the best caster (may silence); Shattered Moon on the whole party, more often below half; Moonlight heals her below half. | Read the mirror; out-damage a healer. |
| Gold II | Hayate, the Tengu Lord | Blue | Two crow tengu at his side; while both stand a whirlwind shields him, and Crow Call brings a fallen one back; Gale Fan on the party (may confuse); Falling Star on the hardest hitter; Wind Scythe on the best caster. Weak to red, resists blue. | Helpers or the leader. |
| Silver II | Shirasagi, the Snow Heron | Purple | Lullaby every third turn (sleep on one; a halo of ice behind her head announces it, and silence stops it); two turns later Frozen Dream, a heavy blow on one who still sleeps, or Frost Wing on the whole party if nobody does; below half she has three Moon Feathers to heal herself with. Weak to red, resists purple. | Bring cures. |
| Gold III | Raikirin, Herald of Kinryū | Yellow | Gathering Storm (his horn catches a bolt and holds it for all to see), then Heaven's Lance through one of them; Twin Hoof (two hits on the one with the fewest HP); Storm Mantle below half, once (hardly takes yellow, very weak to green, hits harder), and with it Thunder Gallop over the whole party. | A fight that changes halfway. |
| Silver III | Kiri-orochi, Herald of Ginryū | Silver | Fights with two mist shades; while all three stand, Breath of Three goes over the whole party. Mist Call brings a fallen shade back two rounds later, or at once when he is alone, one at a time and never two rounds running (mist runs from his jaws in the round before he calls); Mist Balm heals the weakest of them; Crushing Coil on the hardest hitter. A shade's Hushing Mist may silence the best caster. Weak to yellow, resists silver. | Beat the group together. |

Each scales to the party's level, as the Six-Moon Ring's echoes do, and each floor's pair is
a step up from the last. Each gives its scale and opens a chest behind its altar.

### The twin dragons

- **Kinryū (金龍)**, gold, Yellow Moon, the striker: lightning breath on the whole party (a
  wind-up first), a tail sweep that hits one member twice, the heaviest blows, a little slow.
- **Ginryū (銀龍)**, silver, Silver Moon, the keeper: heals its twin, brings it back two
  turns after it falls, casts Eternum on itself, lighter blows and quicker turns.
- **The fight:** both twins; when one falls for good the other rages (Kinryū: Twin Thunder,
  lightning twice a turn; Ginryū: heals itself once in full, then attacks); both down, the
  storm breaks and the Dragon Pearl rises.
- **As built** (slice 7, below): Kinryū's Golden Breath every third round, his Golden Fang and,
  alone, Twin Thunder; Ginryū's Moonlit Balm, one call that brings Kinryū back at 40% of his
  HP, Moonlight Breath and Silver Fang. Eternum and the double tail sweep are left out.
- **Models:** new, made in Blender: serpent bodies, antlers, whiskers, manes and claws,
  gold scales and silver-blue scales, with their own motions (coil and idle, roar, bite,
  breath, hit, fall).

### The prize

The Dragon Pearl: a new S-move on magic id 63 (the second of the two the port added for
mods, [new-moves.md](new-moves.md) part 2), with its own effect scene. Aika learns it, as the
user chose, at the Pearl's altar on the roof once the twins have fallen. The chest planned
beside it is not built.

## What the game gives us

Read from the code on 2026-12-20, by four searches whose key claims were checked by hand;
not yet traced in a run unless said.

**Rooms**

- **A route holds 26 rooms.** A room's name is three digits and a letter a to z
  (`warp_head_name_parse`, field_runtime.c). Sky Sanctum is 360 and Smugglers' Hollow 361;
  the pagoda takes **362**, all 26 letters. Leaving a room sets script variable 15 to
  route × 10 + the letter's index, so 362k and 363a give the same number: the scripts
  tell where the party came from by the mod's own flags, not by variable 15.
- **A room is a copy of a disc room** (`files/field/*.from`, as Sky Sanctum's are) with a
  script of the mod's own (`events/me362x.lua`). The copy keeps its source's doors and
  things to look at (its records); the script decides what each one does. A copy has no
  records its source lacks, so a room's shell needs at least as many doors as the plan's
  room has. A spare door can say it is sealed.
- **Its look can change, or the whole room be new.** A `.mld.patch` made with
  `tools/mods/six_moon_ring` replaces the visuals and textures. The walkable floor is the
  model's GRND and GOBJ chunks (record +0x18, `src/formats/model_data.c`); the game tests
  floors only (faces with both 0x4000 and 0x0800 are not floor, 0x0400 marks a ceiling).
  `tools/models/ground.py` reads and writes them, and `models.py room` makes a room of its
  own from a Blender scene, look, floor and all (slice 5).
  `collision_select_entry(key, n)` switches a record's floor by script (-1 removes it),
  which is enough for bridges, sluices and broken walls.
- **Flags 0xC00 to 0xDFF** are free of disc scripts. The pagoda takes **0xD00 to 0xD3F**
  ([the mods' table](../assets/mods/README.md)).
- **Random battles** in a copied room come from copies of a disc room's `.enp` and `.ect`
  with a binary `.patch` (Sky Sanctum's `a360a_ep.enp.from`); the Lua enemy patches don't
  reach a patched copy.

**Fights**

- **One story-battle row is left.** A story battle is `request_battle(1, row, stage,
  wipe)`, a row of `battle/epevent.evp`'s 256. Sky Sanctum has 247 to 254, so the pagoda
  gets **255**. Rows 0x48 to 0x100 play boss music (bank 0x3C; 0xA7 to 0xB5 get 0x3D), so
  255 has it. The game loads `epevent.evp` for each story battle (slot_state.c) and the
  mods' `event_battles` patches are written as it loads (`events_file`, battle_data.c,
  then `block_loaded`, enemy_hook.c).
- **Seven fights need one row to change.** A row patch is a table today. As a stats
  patch already may be (`write_record`, enemy_tables.c), a row patch that is a function
  of `game` would be called each time the file loads, and the room's script picks the
  fight with a "now fighting" flag.
- **Added enemies** are `copy_of` copies: 32 at most (`ADDITIONS_MAX`, enemy_api.c), Sky
  Sanctum uses 13, so 19 are left. A copy looks like its source
  (`skies_enemy_event_model_kind`, enemy_hook.c) and can only use the moves its source's
  program has; any other move stalls the battle. Its stats may follow the party's level
  (a function of `game`, as the Ring's echoes do).
- **The AI** has what the guardians need: attack, guard, run, magic, move;
  `battle.room_to_summon`, `enemies.count_is`, `self.is_last_enemy`, `self.take_charged`,
  `self.hp_percent`, `self.set_elements`, `target.enemy_least_hp` and the rest
  ([enemy-scripts.md](enemy-scripts.md)). `chance()` takes 11 to 91 only
  (`tools/mods/check_enemy_calls.py`).
- **Nothing comes back from the dead.** `battle_enemy_slot_free_for_summon` (board_ai.c)
  wants an empty slot; a fallen enemy's slot keeps its record, so Kiri-orochi's shades
  and Ginryū's call to its twin need the engine to treat a fallen enemy's slot as free.
- **An enemy acts once a round.** "Two hits a turn" is a move that hits twice.

**Models**

- **An enemy's model is files named by its kind:** `MB%03d`/`MG%03d.MLD`, its scenes and
  motions in `mbNNN.std` and `mbNNN0.std`, effects in `F05000XX.MLK` and the like.
  `tools/models/models.py import` can rebuild a model's tree from Blender, but it writes
  motions only into slots the model already has, and nothing writes a new MB file.
- **The way to a new look:** let an added enemy name a model (`model = K` in its patch,
  returned by `skies_enemy_event_model_kind`) whose files the mod ships as copies with a
  patch. The cheapest new body is a new mesh on an existing skeleton (a bird's for
  Hayate and Shirasagi, a serpent's for the dragons and Kiri-orochi, a humanoid's for
  Ikazuchi and Utsusemi).
- **Effect scenes need a disc file to start from** (`read_disc_file`, mod_effects.c).

**The way in**

- **A landing is a world-map script function.** Yafutoma's is `M04035` (it warps to
  me020a), in the world-map phases i to l and o to q. A mod's `events/add/me099.lua`
  wraps it with `around.M04035`, as Sky Sanctum wraps Sailors' Island's `M04002`, so
  landing there can ask where to go.
- **A real island is engine work.** The 36 landing rows, 29 map-screen places and 89
  discoveries are fixed tables. The port has had islands of mods since version 22 (slice 8,
  [modding/islands.md](modding/islands.md)). Above the high clouds needs ship-class bit 0x10.

## The slices

Each one ends with something to play on the Thor. Built in this order.

### 1. The bones: every room, as copies

The mod with its 26 rooms as plain copies of disc rooms, every door wired as the map
draws it, the seal doors opening for the scales (taken from a test chest at first), the
lantern lift, the one-way drop, the heal and save points, and the way in.

| Letter | Room | Letter | Room |
| --- | --- | --- | --- |
| a | The dock | n | 2D Hall of Scrolls |
| b | 1A Great Gate Hall | o | 2E Silver Shrine |
| c | 1B Lantern Corridor | p | 2F Collapsed Hall |
| d | 1C Gold Shrine | q | 2G Stair Hall |
| e | 1D Storeroom | r | 3A Landing |
| f | 1E Koi Garden | s | 3B Hall of a Thousand Pillars |
| g | 1F Silver Shrine | t | 3C Lightning Bridge |
| h | 1G Hidden Grotto | u | 3D Gold Altar |
| i | 1H Stair Hall | v | 3H Echo Chamber |
| j | 2A Landing | w | 3E Rain Garden |
| k | 2B Outer Gallery | x | 3F Silver Altar |
| l | 2C Bell Garden | y | 3G Moon Font |
| m | 2H Drum Tower | z | The Summit |

- **Shells:** each room's shell has at least the plan room's doors, and looks the part
  where the disc allows (Yafutoma's and Mt. Kazai's rooms first). Two rooms may share a
  shell.
- **The way in (for now):** landing at Yafutoma asks "Yafutoma, or climb to the pagoda?",
  only once the Delphinus can fly above the high clouds. (Gone since version 22: slice 8
  gave it its own island.)
- **Names:** `place: 362 Twin Dragon Pagoda`, so the companion and saves name it.
- **Done when:** on the Thor, the pagoda can be entered from Yafutoma, every door goes
  where the map says, the drop and the lift work, a save made inside loads back inside,
  and leaving puts the ship beside Yafutoma.

**Notes (2026-12-20).** Built and walked on the Thor (dev builds perf76 to perf82):

- **The shells** (gone since version 14, with the tools and the patches the notes below name; git has
  them up to version 13). The 26 rooms were copies of three of the Great Silver Shrine's rooms, 028e,
  028f and 028g, not Yafutoma's or Mt. Kazai's as planned: the three
  share one plan (an octagon with a sunken middle, the door in the south-west, a dais in the
  east) and between them offer the most things to touch (up to six keys), where the rooms
  the plan named come with their own puzzles, exits and treasure. Their white, space-age
  look did not suit a pagoda, so each now carries a dungeon of the mod's own (below).
- **Walked with the autopilot** (scratchpad walks pg1 to pg13, written by a generator from
  the room table): every door on the three floors, the six altars, the chests, the waterfall
  and the cracked wall's hidden ways, Seals I and II and the Dragon Gate, the drop, the lift
  waking, leaving from the dock, and a save at the Moon Font that loads back in 362y with the
  place named "Twin Dragon Pagoda". Then (pgL, pgZ2, yafu4) the lift both ways, the stair
  to the summit and every one of its five keys, and the landing at Yafutoma: the question,
  the dock, casting off back beside Yafutoma, and landing again to choose Yafutoma's own.
- **The landing needed an engine fix.** In the world map's phases i to q (`me099i` to
  `me099q`) the entry `M04034` runs on into Yafutoma's landing, `M04035`, and wrapping
  `M04035` left a `fall_into` the compiler refused, so from phase i on none of the mods'
  world-map additions played (the Sanctum's and Smugglers' Hollow's landings too). Such a
  `fall_into` now calls the wrapper and returns ([modding/field-scripts.md](modding/field-scripts.md)).
  The pagoda ships off, so only a run with it turned on met this.
- **What stops the player.** pgZ stood still short of 028e's 4604 until its stand point
  moved, which looked like the key's box (a 16-unit cube) being solid. It isn't: a probe in
  362f (`navprobe`) finds 8 object volumes and none solid, and a navmap with the boxes
  fitted to the fittings is the same, point for point, as one with the disc's. It is the
  game's floor test: the player's two footprint points, 6.8 ahead and 4 to each side, must
  find floor ([game/field-collision.md](game/field-collision.md)), so walking straight at
  an edge where the floor stops (the north-west platform, the foot of the south wall) stops
  the player about 7 units short of it, as in the disc's rooms. The keys answer A from the
  sunken middle (the probe reached boxes 7 to 9 units ahead), so the boxes stay the disc's.
- **The doors of the rooms on 028g were dead** in the first dungeon patch (2a94b09). The
  dungeon empties 028g's `doorwall` (shells.EMPTY), which shares its model with the door's
  box (goscript 4000), and the model importer wrote the emptied tree to the shared
  reference: the door's box went too, and A at the door did nothing (room t on the Thor).
  No walk had left a 028g room by its door since the dungeon went in. The importer now
  gives a changed tree under a shared reference a reference of its own
  ([modding/models.md](modding/models.md)); with the rebuilt patch room t's door goes to
  s and the dock's to the Great Gate (12-20).
- **What the walks taught.** A key answers from different distances (the 2B book from 13
  units, the 2A wall map only from 9); two stand points the generator chose were inside
  furniture the collision keeps; after a warp the player stands at (0, 0) and the first
  `walkto` in 3D read a wrong position, so a walk enters by the door instead; the save menu
  takes several seconds to open (a press before it is lost) and is left with B, B; at the
  harness's unpaced `--fast` the save menu stays dim and takes no input (a test-harness
  quirk, not a player's).
- **The dungeon look** (asked for by the user: "more of a dungeon than space-like").
  `tools/mods/twin_dragon_pagoda/build_dungeon.py` builds, for each shell, new walls,
  floors, ceiling and fittings in Blender (`dungeon_build.py`), textured with pictures drawn
  from scratch that take the names and sizes of the shell's own textures
  (`dungeon_textures.py`), and puts them in place of the shell's geometry
  (`dungeon_graft.py`; the records it empties are in `shells.py`). The collision stays the
  disc's, so the plan was measured from it: navmaps of the walkable floor taken on the Thor
  in one room of each shell, and the shells' own vertices (the dais's edge, the landing,
  the posts). Every stand point the walks use still works. Each fitting stands at a key:
  a torii before a dark passage, a low iron-bound door, doorways up on the dais with stairs,
  the seal door with a gold and a silver hollow, the lantern lift's cage, a spring under a
  hanging scroll, water falling behind an altar, the twin dragons carved large, a crack in
  the wall, a stone bench. A key serves different things in different rooms of a shell, so
  these are fittings that suit all of a key's uses well enough until slice 6 builds each
  room for itself.
- **One patch a shell.** A `.from` may now name a shared patch on its second line
  ([modding/files.md](modding/files.md), "A copy with a patch"), so the 14 rooms on 028g,
  the 9 on 028f (8 since 362b is the mod's own, slice 5) and the 3 on 028e take three patches
  of about 0.6 MB rather than 26. The
  build is reproducible (the same patch byte for byte), and a check found no run of 32 bytes
  of the disc's file in what any patch adds.
- **Light.** The game draws a room's texture times its vertex colour with no gamma, where
  Blender's preview had brightened it: perf79 showed the first build at half the preview's
  brightness (mean 15 of 255 on the Thor's screen). The previews now render as the game does,
  and the light was raised to the game's own dungeons' level (means 25 to 40 in a survey of
  rooms 103 to 126). perf80 showed all three shells at means 28 to 41.
- **What perf80's screenshots caught.** The lower timber band round the walls was built
  without its face to the room, so only its back showed, flush with the wall, and fought it
  for the same depth (grey chunks along the wall). The braziers' flames, three crossed
  trapezoids, read as cones; they are now flame-shaped fans with three tongues, needing no
  texture alpha. And the atlas (lantern paper, iron, flame and the medallion in one picture)
  is stored as the disc stores it, CI4, sixteen colours for all four pictures: drawn in
  hundreds, the importer's quantiser gave the gold dragon the flame's orange and broke every
  edge into speckle. The atlas is now drawn in sixteen colours chosen together
  (`dungeon_textures.ATLAS_PALETTE`), which the stored palette keeps. The other textures
  are CMPR and keep their shading. Leaving room j by its door shows no effect but the
  game's fade.

### 2. The engine: one row for many fights, and the fallen come back

- An `event_battles` row may be a function of `game` (enemy_tables.c, enemy_api.c), with
  unit tests. An error in it costs that battle's row, not the session's patches.
- In a story battle whose row a mod wrote with `summons_fill_fallen = true`, a summon may
  fill a fallen enemy's slot (`battle_enemy_slot_free_for_summon`, `battle_summon_enemy`);
  the disc's battles, and the rows other mods change, stay as they are.
- **Done when:** the tests pass, and on the Thor two test fights on row 255 picked by
  flag each start their own enemies, and a test enemy calls back a fallen helper.

**Notes (2026-12-20).** Built and run on the Thor (dev builds perf77, then perf78 with the
option):

- `row_from_function` in enemy_tables.c calls a row's function with `game` each time
  epevent.evp is written; a table is written, `nil` leaves the row, and an error or another
  value leaves the row with a log line (`epevent.evp: rows [N]: its function: ...`). The
  unit test `test_event_row_functions` covers a flag function, `nil`, an error, a number, a
  plain table, a second load with the flags clear, and a bad `summons_fill_fallen`.
- The first build let any row a mod wrote refill fallen slots. Hard Mode and Maeson
  rewrite about 90 and 220 of the disc's rows, so their summoners would have started
  calling back their fallen too; the refill became the row's option before it was
  committed.
- On the Thor a test mod's row 255, a function of flag 0xD20 set by an altar in 362d,
  started Daikokuya (193) with a one-HP Bodyguard first and the other after him (the
  function's layout, not row 137's), with no row errors. Daikokuya's test `own_ai` calls a
  Bodyguard whenever there is room: the first call took the empty slot 7, and once the
  front Bodyguard fell (round 5) the next took its slot 4 (`story battle 255: enemy 248
  takes the slot of the one that fell (slot 4)`), ahead of the empty slots. The same row
  with `summons_fill_fallen = false` left the fallen Bodyguard's slot empty: the call
  took an empty slot, and no refill line was logged.
- Two fights picked by two flags on the Thor are left to slice 3, whose seven fights are
  exactly that; the unit test already picks by flag.

### 3. The seven fights, with borrowed looks

The six guardians and the twins as `copy_of` copies of disc enemies whose programs have
the moves the plan needs, with the AI the plan gives them, scaled to the party's level,
each fight chosen by its flag on row 255. The scales and the chests behind the altars.
**Done when:** each fight is won on the Thor at the level the floor expects, with test
cheats and by playing.

**Notes (2026-12-21).** Built (mod version 3); the Thor runs are next:

- **The fighters** (`enemies.lua`) are copies under ids 49 to 58, after the Six-Moon
  Ring's 41 to 48. A copy looks like its source and can only use its source's program
  moves, so the sources were picked by their moves first and their looks second:

  | Fight | Flag | Id | Source | How the plan's moves came out |
  | --- | --- | --- | --- | --- |
  | Ikazuchi | 0xD20 | 49 | 131, the prison warden | Drum Roll was a guarded turn, then Electres down a line of the party; Club Smash was Tackle on the hardest hitter. Since version 16 a body and moves of his own (slice 7) |
  | Utsusemi | 0xD21 | 50 | 223, Fira | Turning Mirror sets a resisted Moon Stone as each round begins; Moonlight is Sacrum below half, every third round at most; Glint was Sylenis; the rest Noxus, Drilnos and, below half, Pyrulen. Since version 17 a body and moves of her own (slice 7) |
  | Hayate | 0xD22 | 51 (crows 52, from 248) | 193, Daikokuya | his Bodyguard call brings a crow; shielded in a round that begins with both crows standing; Gale Fan was Golden Flurry; never two moves in a row. Since version 18 bodies and moves of their own, his and the crows' (slice 7) |
  | Shirasagi | 0xD23 | 53 | 137, Diatrima | Lullaby is Ring of Sleep (every third round), Frost Wing is Feather Slash, plus Circle of Panic; Moon Feather is a guard below half (Diatrima has no heal). Since version 19 a body and moves of her own (slice 7) |
  | Raikirin | 0xD24 | 54 | 128, Antonio | Heaven's Lance is Assess Damage, then Thunder of Fury; the Storm Mantle is new ratings below half. Since version 20 a body and moves of his own (slice 7) |
  | Kiri-orochi | 0xD25 | 55 (shades 56, from 100) | 147, Muraji | Call Allies brings a shade two rounds after a fall, at once when alone, never two rounds in a row; Mist Balm is Sacres on itself below half, else on a shade below half; Wevlum. Since version 21 bodies and moves of their own, his and the shades' (slice 7) |
  | Kinryū, Ginryū | 0xD26 | 57, 58 | 150, Horsid, for both | Blast Breath and Terrible Bite; Ginryū quicker and lighter; the last one rages. Since version 15 bodies and moves of their own (slice 7) |

- **Left for slice 7:** Ginryū's heals and calling Kinryū back. Horsid's program has
  neither, and no story enemy with both looks like a dragon. Twin Thunder too. All three are in
  since version 15, and Raikirin's Twin Hoof since version 20.
- **A new row option, `summon_instead`** (enemy_tables.c, enemy_hook.c, command_actions.c,
  with a unit test on row 248): `summon_instead = { [248] = 52 }` makes a summon of enemy
  248 in that story battle bring enemy 52 instead, so a copy's borrowed call (Daikokuya's
  Bodyguard, Muraji's Call Allies) brings the mod's own helper. The log says `story battle
  255: a summon of enemy 248 brings enemy 52 (summon_instead)`. Only ids the battle file
  holds are taken; at most 8 pairs a row.
- **Stats** follow the party as the Ring's echoes do: the party's level and one more for each
  floor climbed, never below the floor's own (36, 38, 40, then 42 on the summit), on the
  Ring's boss HP curve.
- **The altars** (`gen_rooms.py`): a guardian's altar asks "Face Ikazuchi for the Gold
  Scale I?", sets the fight's flag and asks for `request_battle(1, 255, 76, 3)` on a
  Yafutoma stage (76, me020a's; since version 7 the mod's own, 200: slice 5). Coming back
  with `var.v15` 10000 and the flag set, the room
  clears the flag and gives the scale; a fight flag is cleared on any other load too, so a
  stale one can't pick the wrong fight. The chest behind an altar waits for its scale. On
  the summit the twins' win sets 0xD0C; the Pearl's altar glows after it (taking the Pearl
  sets 0xD0D and teaches Aika move 63: slice 4), and the summit's entry line stops.

**Review (2026-12-24).** The Thor was away, so the seven fights and their rooms were read
against the battle's own code before anyone plays them (mod version 4; 5 with the live
battles' part). Nothing in this section has been seen on a device. What was wrong, and is
changed:

- **The chips were a round late.** The game asks an enemy what it will do after the party has
  given its orders, so a rating set in `own_ai` changed under blows already chosen: the
  dark chip on the second screen was the one stone Utsusemi would not turn away. A new
  function, `round_begins`, runs before the party chooses
  ([modding/enemy-scripts.md](modding/enemy-scripts.md), "Phases"). Utsusemi's mirror,
  Hayate's shield and Raikirin's mantle are set there.
- **What one battle left behind.** A script's variables outlive the battle, and the enemies
  are not asked in a round the party opens with a crew special, so a second try could begin
  in the middle of the first one's rhythm. `round_begins` forgets the last battle.
- **A boss that only called.** Alone, Hayate and Kiri-orochi called a helper every round,
  and each helper paid its experience and gold every time it fell. Now neither calls two
  rounds in a row, the helpers pay nothing and their masters pay for them.
- **One Eternum felled either dragon.** Horsid, their source, has a death rating, and the
  game fells whoever has one, whatever its HP. No guardian and no dragon has one now. The
  Aether Warden and the Astral Sovereign of the Sky Sanctum had the same hole and lost it
  too (Sky Sanctum 17).
- **Smaller ones:** a silenced Ikazuchi spent every other round on a spell that failed; a
  reading that sleep stopped still gave Raikirin his lance; Kiri-orochi healed shades that
  were not hurt; the summit's two readings and Ikazuchi's hint said the wrong thing.
- **Under live battles** (`--live-battles`, a prototype, off by default) an enemy can be asked more
  than once between two bells, and a move it chose can come after the bell. Hayate and Kiri-orochi
  could then call two rounds running, one drum roll give two thunderclaps, and a reading two
  lances or none. Their rules now hold there too. In classic battles every choice is the same
  as before.
- **In the engine, for story battles with added or called enemies:** the boss music starts for
  a copy as for its source; an enemy called into a fallen one's slot no longer acts on the
  fallen one's order; the summon that also dismisses the others obeys `summon_instead`.
- **In the rooms:** an altar offers its fight until its guardian is beaten (0xD27 to 0xD2C), so
  a save of version 1 or 2, which got the scales for the asking, can still meet all six; and
  a chest stays shut when the party holds 99 of what is in it, as the item would be lost.

**The numbers.** The fights were played a few thousand times in a small model of the battle
(`tools/mods/twin_dragon_pagoda/fight_model.py`): the game's rules for damage, hits, guards and
poison, the mod's own scripts, and a plain party (3,668 HP a member at level 38, as the test
save's; attack and defences guessed; one member heals or raises when needed, nobody guards). It gave the Six-Moon Ring's six fights 6 to 11
rounds each; the autopilot's on the Thor took 4 to 12. It said that the twins, a lone boss's
strength each, could hardly be beaten, that Ikazuchi's announced blow was his weakest, and
that Utsusemi and Kiri-orochi hardly hurt. After the changes, at each floor's own level:

| Fight | Level | Rounds | The party's HP lost a round |
| --- | --- | --- | --- |
| Ikazuchi | 36 | 8 | 12% (the same with his own moves, version 16) |
| Utsusemi, until version 16 | 36 | 5 to 6 | 8% |
| Utsusemi, version 17 (slice 7) | 36 | 7 | 10% |
| Hayate, two crows | 38 | 13 | 13% (version 18, with his own moves: 14 rounds, 12%) |
| Shirasagi | 38 | 11 | 6% (version 19, with her own moves: 11 rounds, 8%; when each sleeper is woken at once 10 rounds, 10%, and nobody falls) |
| Raikirin | 40 | 13 | 12% (version 20, with his own moves: 13 rounds, 10 to 11%, and half as many of the party fall) |
| Kiri-orochi, two shades | 40 | 15 | 6% (version 21, with their own moves: 13 rounds, 11%; 31 rounds for a party that only ever strikes the shades) |
| The twins, until version 14 | 42 | 19 | 19% (won 7 times in 10; with a second member raising, nearly always) |
| The twins, version 15 (slice 7) | 42 | 21 | 18% (won 9 times in 10 when Ginryū falls first; 26 rounds when Kinryū does, for he comes back) |

A real party plays better than this one (S-moves, crew specials, guarding the round after a
drum roll), so read the table as one fight against another, and set the leanings in
`enemies.lua` again after the first played run (done in slice 9: they stay).

**How it is held offline:** `tests/scripting/pagoda_fights_tests.c` plays each fight thousands of
rounds on a stand-in battle, classic and live, and checks the rules above;
`tests/scripting/mod_rooms_tests.c` compiles every bundled mod's rooms as the game does (one
that fails turns its whole mod off); `tools/mods/test_pagoda_rooms.py` walks all 26 rooms from
the dock to the summit. All three are in `tools/checks.sh`.

**For the first run on the Thor:** the chips at the first order against Utsusemi and Hayate; a
second try after a lost fight; a fight opened with the crew special; that a called helper
waits a round; the boss music; Ikazuchi silenced; and "I quit." after a lost battle, which on
Android closes the game (the port cannot restart itself there).

### 4. The prize

S-move 63, the Dragon Pearl, with its own scene ([new-moves.md](new-moves.md), part 5),
learned at the Pearl's altar after the twins fall. **Done when:** it is learned in a test win
and cast in a battle on the Thor.

**Notes (2026-12-26).** Built (mod version 7), not played yet:

- **The move.** Aika's: 28 SP, every enemy, power 300 to start with. Its scene is 310 frames, a
  little over ten seconds. A sigil opens under her and the pearl wakes in it; a gold and a silver
  dragon rise, wind round the pearl, sweep through the enemies twice and close into a ring; the
  pearl falls, and the hit lands with a white flash. The mod holds the table record, three
  effect patches and one archive of its own models and cameras, which
  `tools/mods/dragon_pearl/build.py` makes from nothing. `SCENE.md` beside it goes through the
  commands.
- **The altar** is cold until the twins have fallen (0xD0C); then the pearl glows. The first touch
  sets 0xD0D, teaches the move and says so. Every later touch shows the bare altar and teaches
  it again, which changes nothing, or puts right a save that has the flag and not the move. The
  move goes into Aika's own record, whether she is in the party or not.
- **How it is held offline:** `tests/effects/mod_moves_tests.c` holds the table, the patches, the
  scenes and the archive against each other and asks that the disc's own moves stay as they
  are; `tests/formats/mod_models_tests.c` takes the archive through the port's readers; and
  `tools/mods/test_pagoda_rooms.py` touches the altar before the fight, after it, and with a
  save that had already taken the pearl.

**For the first run on the Thor:** the altar before and after the twins, and again after a save
and a load; the move in Aika's list, also when she knows all her others; her motion (the record
names 64, a guess: `effects/bchara/ma001_std.lua` says where to look for another); the first
hit, which should land with the pearl, 8.4 seconds in; the sounds, which nobody has heard with
this scene; the arena as it goes and comes back; the damage beside her other S-moves, to set
the power; the frame time while both dragons are in the picture; the move on one of the
disc's own stages and against a large enemy; and Six-Moon Tempest once more, with both mods on.

### 5. Room tools

A GRND and GOBJ reader and writer, a mover for records (a door, a thing to look at), and
a builder that turns a Blender scene into a room's model patch, grown from
`tools/mods/six_moon_ring`. **Done when:** 362b is a new L-shaped hall in Blender with its
own walkable floor and its door moved, entered and walked on the Thor.

**Notes (2026-12-25).** All built. Nothing in this section has been seen on a device or run
with the disc: it was drawn with the port's own renderer in a test program, from the places
the game's cameras go to.

- **The tools.** The floor reader and writer and the record mover came first
  ([modding/models.md](modding/models.md), "The walkable floor"). `models.py room` turns a
  Blender scene into a whole room ([modding/rooms.md](modding/rooms.md)), and `models.py stage`
  into the place a battle is fought in ([modding/stages.md](modding/stages.md)). Neither file
  holds anything from the disc, so the mod ships them as they are, not as patches.
- **The Great Gate Hall** (362b, version 6) is the first room made so, by `build_rooms.py b`: an
  L-shaped hall of red columns from the great gate to the seal door, the last two with a gold
  and a silver dragon round them, and an east wing that ends at a round window over the pond.
  Its six things to touch stand where they are seen, and the walk check gets to all of them.
  The camera follows. The rooms that lead into it set a flag (0xD2D to 0xD2F), so the player
  comes in at the door they came through. It was the first that is no copy.
- **The Moon Court** (battle stage 200, version 7), made by `build_court.py`, is where the seven
  fights are fought now: an eight-sided court on the pagoda's roof, the twin dragons chasing
  the pearl in its floor, the Blue Moon between the last two columns, and a sea of clouds with
  islands and drifting lanterns below. The battle's camera goes as far as 150 units out, so the
  rail, the columns and their beams stand 160 out, in four pieces that step aside for it. The
  game's code has no rules of its own for a stage of that number, and the music goes by the
  story battle's row. The start-up log says whether the disc had such a stage.
- **A change in the engine:** the game fades a wall, or the whole stage, by its materials, and
  what these tools write has its light as colours at the corners, which that passes by. In a
  stage numbered 150 or more, a mod's, the port now fades the corners as well (`corner_fade.h`).
  The disc's stages are drawn as before.
- **How they are held offline:** `tools/models/test_room.py` and `test_stage.py` for the tools,
  `tests/formats/mod_models_tests.c` for the files (the port's own readers and converters take
  every model file a bundled mod ships), `tests/host/corner_fade_tests.c` for the fade, and
  `tools/mods/test_pagoda_rooms.py` walks the rooms and asks that the fights' stage is there.

**For the first run on the Thor:** in the hall, every door both ways, the corner into the east
wing and what the camera does there, and the frame time against a copied room's. In a fight,
the log's line `battle/s200.sml added (the disc has no such file)`, the columns as the camera
goes behind them, the light on the fighters against the floor's, a spell that darkens the
stage, and a second try after a lost fight.

### 6. The rooms, floor by floor

Each room built in Blender on its shell, with the puzzles (lanterns, bells, gusts and the
drum, bolts, sluices, the cracked wall and the waterfall) as flags and
`collision_select_entry`. Floor 1, then 2, then 3, then the summit. **Done when:** each
floor plays through on the Thor with its puzzles.

**Notes on floor 1 (2026-12-26, version 10).** All seven rooms are built, so the first floor has no
copy left. Nothing here has been seen on a device or run with the disc: the
rooms were walked in the port's own field code by a test program with no disc.

- **The Lantern Corridor** (362c), its puzzle: four alcoves, each with a stone lantern under a
  picture of a season, and a poem by the door that gives their order. Blossom, sun, leaf, snow. A
  lantern lit out of turn brings a draught that puts all of them out. With the fourth, the paper
  lanterns along the ceiling light up, the charmed rope falls from the gold doors, and they open.
  The flags are 0xD30 to 0xD33; the last one is the open door.
- **The Gold Shrine** (362d) has the oni's great drums in a ring over the altar, and **the Silver
  Shrine** (362g) the maiden's mirror under the moon, with someone in it. The scale lies on the
  altar and paper charms hold the chest until its guardian is beaten; then both are gone.
- **The Koi Garden** (362f) is outdoors, by night: a pond with koi, a red bridge, raked gravel. The
  stepping stones lead to the waterfall, and through it to **the Hidden Grotto** (362h). The
  waterfall is seen from the bridge, and the rocks beside it only say that it sounds hollow. A fall
  from the second floor ends on the gravel.
- **The Storeroom** (362e) keeps the festival dragon, drums and crates, and **the Stair Hall**
  (362i) the great stair to the second floor.
- **A chest shows whether it is open.** A room's script shows or hides an object by its key with a
  new command of the port, `object_shown`
  ([modding/field-scripts.md](modding/field-scripts.md)), so a room's state is its flags, and
  is the same when it loads again after a fight. `collision_select_entry` was not needed yet: no
  floor changes on this floor.
- **How the rooms are made:** `build_rooms.py` makes any of them from nothing. The pieces they
  share (columns, lanterns, doors, chests, the dragons) are in `parts.py`, the seven scenes in
  `floor_one.py`, their pictures in `floor_one_textures.py`.
- **How they are held offline:** `tools/mods/test_pagoda_rooms.py` plays the puzzle in all 24
  orders, checks that each room shows what its flags say, both at once and when it loads again,
  that a script names only objects its room has, and that everything to touch can be walked to from every
  way in. That last check moved the touch boxes of the Great Gate Hall and these rooms a little further
  over the floor: from one or two places the seal door could not be reached.

- **What the camera goes through.** A test walk to 28 places in each room wrote down where the
  camera was in each frame, and a script asked what is drawn within 2 units of it. The Stair Hall's
  and the storeroom's lanterns hung in its way and are higher now, and the garden's cherry stands
  outside the wall and blossoms over it. It still brushes a column or a dragon's coil for a moment.

**For the first run on the Thor:** the lantern puzzle, both wrong and right, and a fight or a save
between two lanterns; the scale and the charms after Ikazuchi and Utsusemi; the way through the
waterfall and back, and the fall from 2F; the camera in the corridor's west end and in the grotto; and
the frame time in the Koi Garden, the heaviest room.

**Notes on floor 2 (2026-12-26, version 11).** Its eight rooms are built too; the ten above it are
still copies. As before, all of it was walked in the port's own field code without a disc, and
nothing has been seen on a device.

- **The Landing** (362j) opens on the shaft, with the lanterns of the first floor below. A model of
  the pagoda stands on a table. Its banners fly in the wind of the gallery next door.
- **The Outer Gallery** (362k) runs round a corner of the tower, open to the clouds, and the wind
  blows down its long side toward whoever comes in. It blows for 44 frames in 98, can be seen 10
  frames before, and pushes 1.6 units a frame, against a run of 1.7: running into it holds your
  place, standing in it carries you back to the corner. Behind each of three gold screens the air is
  still, and a lull is long enough to run from one screen past the next, but not down the whole
  gallery. The rope bridge bucks until the wind is gone.
- **The Drum Tower** (362m) is a turret with a drum taller than a door. One beat stills the wind for
  good (0xD39): the banners of all three rooms hang, the gusts end and the bridge can be crossed.
- **The Bell Garden** (362l), its puzzle: five bells on a terrace among the clouds, two small, two
  great and one between them. The tablet in the Hall of Scrolls gives the order: high, low, low,
  high, and the middle last. Either of a pair may come first. A wrong bell silences all of them. With the
  fifth, fires leap up at the seat and Hayate comes; before that the seat is empty. The flags are
  0xD34 to 0xD38. A save that already has his scale is not asked for the bells.
- **The Hall of Scrolls** (362n) has the tablet on a stone tortoise, shelves of scrolls, a table of
  sky charts and a sphere whose rings turn. **The Silver Shrine** (362o) has a hole in its roof, snow
  falling through it, and the heron on the screen behind the seat.
- **The Collapsed Hall** (362p) is a ruin: a broken roof with the moon in it, fallen beams, a silver
  dragon in pieces, and the hole down to the Koi Garden, with the pond's light far below. **The Stair
  Hall** (362q) has two flights that meet at a landing, over a pair of painted panels.
- **A wind is a command of the port:** `player_push`
  ([modding/field-scripts.md](modding/field-scripts.md)) moves the player over the floor for a number of
  frames, slides them along an edge and never takes them off it. The first try pushed once a round of
  `loop()`. A round takes a frame for most of its commands, so the wind crawled and its strength hung on
  the length of the script. Now `later` starts it and the command counts its own frames.
- **The koi of the first floor** all turned about the middle of the garden, because the place an
  object turns about was set in the scene and never used. Each circles in its own part of the pond now.
- **How it is held offline:** `test_pagoda_rooms.py` rings the bells in all 120 orders (4 are right), beats
  the drum, runs the wind's script frame by frame against the screens, and does for these rooms all it
  did for the first floor's. A walk to 28 places in each room checked the camera: columns, lanterns and
  bell frames that stood in its way are lower, higher or gone.

**For the first run on the Thor:** whether the wind is fair (its numbers are `GUST_*` in
`gen_rooms.py`); the bells right and wrong; the drum, then the gallery, landing and tower without
wind; the bridge both ways; the jump from the hole; and the frame time in the Bell Garden and the Stair
Hall, this floor's heaviest rooms.

**Notes on floor 3 (2026-12-26, version 12).** Its eight rooms are built; the dock and the summit are
the last two copies. As before, all of it was walked in the port's own field code without a disc, and
nothing has been seen on a device.

- **The Landing** (362r) is black slate under a hole in the roof that the rain falls through. **The Hall of
  a Thousand Pillars** (362s) is a maze: ropes, screens and fallen trunks bar the lines between its
  pillars, and past the ropes the pillars go on into the dark. Lanterns mark the way to each gate.
- **The Lightning Bridge** (362t), its first puzzle: three bronze plates between straw mats, over the
  clouds. A round is 96 frames, and the bolts come from the east door westward, 26 frames apart. A plate hums and
  glows for 28 frames before its bolt; the bolt throws whoever stands there back onto the mat they came
  from. A run over a plate takes about 21 frames. When Raikirin has fallen the plates are cold.
- **The Gold Altar** (362u) has burning hoofprints that lead round its floor, the kirin on the screen,
  and leaf that peels from the walls. The crack in the south wall opens at a push, and stays a hole
  from then on. **The Echo Chamber** (362v) behind it is round, with crystals, and rings run over
  its floor from the middle.
- **The Rain Garden** (362w), its second puzzle: three pools that spill one into the next, and a wheel
  at each. A pool can only be drained into an empty one, so the order is lowest, middle, upper. With the
  last one the beds are floor and lead to the shrine. The flags are 0xD3A to 0xD3C. Who comes from the
  shrine finds the pools empty, so nobody is shut in, and neither is a save from the time of the copies.
- **The Silver Altar** (362x) lies in mist, with a serpent of nine coils on its screen. **The Moon Font**
  (362y) has a round opening in its roof with the moon in it. The tails of the two dragons hang over its
  rim until the twins have fallen.
- **Lightning over the floor** lights the sky in the rooms with an open roof: two short, soft flashes,
  and then 188 frames of dark, until the storm breaks. A test keeps it to that.
- **A floor that comes and goes** is a command of the game's own: `collision_select_entry(key, -1)` takes the
  floor of a `ground` object away and `0` gives it back. The full pools carry a lid nobody can step on.
  Without it the camera, which passes over barred floor and not over a hole, would run into the edge.
- **What a script hides has to be hidden whole.** The builder gives the see-through part of a `wall` object
  an object of its own, and the scripts of the first two floors hid the rest alone: the glow of an unlit lantern,
  of a closed chest and of a scale already won stayed. Each glow is now an object with a key, the builder names the key
  of what it splits off, and `build_rooms.py` refuses such a room.
- **A fault of Blender:** cutting the edges of two faces that share two or more edges, such as a sheet
  with a back on the same corners, hung or crashed it (about one in seven of the shapes tried). The builder
  gives such faces corners of their own first (`part` in `room_blend.py`); 23,000 tries went through.
- **How it is held offline:** `test_pagoda_rooms.py` turns the wheels in all six orders (one is right), walks
  the garden with the pools full and empty from both sides, runs the bolts' script frame by frame against
  the mats, and does for these rooms all it did for the others.

**For the first run on the Thor:** whether the bridge is fair (`BOLT_*` in `gen_rooms.py`) and its bolts are soft
enough for the eye; the wheels right and wrong, then through the beds to the shrine and back; the maze
with the camera; the crack in the wall; the lit and unlit lanterns of the first floor; and the frame time in the Hall of a
Thousand Pillars and the Rain Garden, this floor's heaviest rooms.

**Notes on the summit (2026-12-26, version 13).** The last room above the dock is built. It was played
through offline like the others, with the fight's end given by hand.

- **One place, twice.** The summit is the court the twins are fought in (`moon_court.py`) at the size of a
  person, with a stair, an altar, a censer, puddles and lanterns. `summit.py` draws the arena's
  own parts to its scale, so the two cannot drift apart.
- **The twins lie there**, gold in the west and silver in the east, over a rail their weight has
  broken, and a rope with charms keeps the player off. The censer still calls them.
- **The storm breaks in the room.** Rain, clouds and the twins are objects of their own, and so are the clear
  sky, the moonlight on the stones and the pearl's glow. After the fight the rain stops, one flash
  covers the change of the sky, and the pearl lights up. Once Aika has the move it is gone.
- **A round stone** in the south-east leads back to the dock after the twins, so nobody walks down
  three floors.
- **What the camera does at an edge.** On this floor, laid in rows like the others, the camera once sat on
  the player's head. Where the floor ends beside it, the game takes that edge's line, however far away the edge
  is, and draws the camera in to where the line crosses its view of the player. The steps of a slanting side
  give such lines everywhere. The floor's sides are straight lines now (`Room.ground`).
- **The ways in** to the second and third floor were about 10 units from the door, where the camera has 5 to
  9 units behind the player and looks down on a head that fills the picture. They are 14 from the camera
  now, and a test asks for 10 at least.
- The patches of the shells 028e and 028f are gone from the mod with their last room.

**For the first run on the Thor:** the walk up from the Moon Font, the fight and what follows it: the rain, the
flash, the sky and the pearl; both readings of the pearl's altar; the stone back to the dock; the
frame time in the rain; and the camera at every door of the second and third floor.

**Notes on the dock (2026-12-26, version 14).** With it all 26 rooms are the mod's own, and slice 6 is built.

- **Out of doors** (`dock.py`): the ship on her lines in the south, a pier, the torii, a round terrace on a
  floating rock, and the long stair up to the pagoda in the north. The sky, the sea of clouds and the
  islands are the Moon Court's, turned so that the moon stands beside the roof.
- **The arrival.** The game's camera looks down at the player, so nobody would see the storm over the roof. On the
  first arrival the script looks up at it for a few seconds, with the game's own commands:
  `camera_pose_from_live()` takes the camera over from where it is, `camera_path_targets({{x, y, z, tx, ty, tz,
  frames}})` moves it to a place and to look at another, and the script goes on when it is there, and
  `camera_effect_end(1)` gives it back to the player. A second path leads back first, so nothing jumps.
- **The storm** stands there until the twins have fallen, as the rain on the third floor does. After that the
  mooring lines hang slack, and a round stone lights up that leads to the summit, as the one up there leads
  down.
- **Straight sides.** `Room.shape` (`kit.py`) lays a level floor of parts with straight sides, the walkable and the
  barred, for the dock and the summit. The barred floor reaches far past the pier's ropes, so the
  camera never meets an edge beside it.
- **The rock may not hide the stair.** The first rock was steeper than the stair and swallowed its upper half,
  which only a walk up to it in the film showed.
- The copied rooms' model files, the last patch and the tools that made them are gone. The three script files of the
  disc that the rooms' `.sct.from` files name stay: the game loads one with each room.

**For the first run on the Thor:** the arrival, that the camera comes back to the player and the player can walk;
the four doors (the stair, the gangway, and the stone both ways after the twins); the tablet and the
mooring line; and the frame time on the pier, looking north and looking at the ship.

### 7. New monsters

`model = K` for added enemies; first a test (a new mesh on an existing skeleton,
imported, then fought as a copy); then the twin dragons, then the six guardians.
**Done when:** each fight shows its own model on the Thor.

**Notes on the twins (2026-12-26, version 15).** Kinryū and Ginryū have bodies, motions, moves, lights and
cameras of their own, made without a file of the disc. What an enemy's files must hold is written down in
[modding/models.md](modding/models.md), "A new enemy's model".

- **The planned test on a disc skeleton was skipped.** It needs the disc, which was not at hand. In its place the
  port's own battle code ran without the disc: the arena, the two dragons, two stand-ins for the party, and every
  action of the fight, filmed. A made-up story battle file went through the game's own loading with the
  mod on, so the records, the squares, the call and the fall are the mod's as the game reads them.
- **The bodies** (`twins.py`) are the Dragon Pearl's two dragons, one skin over 46 parts, with legs, a chest and a
  ground to stand on. Twelve motions each (`twin_poses.py`): standing, badly hurt, coming down, flying, biting,
  calling, breathing, guarding, struck, struck hard, falling, dodging.
- **The files**: `build_twins.py` writes all four and stops when a scene asks for something they do not hold.
  The same bytes come out each time.
- **The moves** are the first of the free enemy moves, 309 to 315 (`tables/twin_dragons.lua`): Golden Breath, Golden
  Fang, Moonlight Breath, Silver Fang, Moonlit Balm, Call of the Twin, Twin Thunder.
- **The fight** (`enemies.lua`). Kinryū breathes on the whole party every third round and otherwise bites the
  healthiest. Ginryū heals the weaker of the two when one is at half its HP or below, never two turns running,
  and otherwise bites the weakest. When Kinryū falls first, Ginryū strikes, then guards (the warning), then
  calls him back, once in a fight, at 40% of his HP (`summons_hp`, a new option of an event row). When Ginryū
  falls first, nobody calls: Kinryū throws Twin Thunder every other turn. So the order matters, and both ways
  can be won.
- **What the game wanted that nobody had written down:** a name tag in the model file, or neither name nor health
  shows; a bit of the enemy's `flags`, or no blow at it ever misses; a camera in the scene of its fall, or it
  does not fade.
- **The numbers** come from the model of slice 3, not from a fight.
- **How it is held offline:** `mod_fighters_tests` reads all files of every fighter together, `pagoda_fights_tests`
  plays the new rules, `mod_effects_tests` the new files a mod can add, and `tests/tables` the free moves. Each
  was run against faults put in on purpose.

**For the first run on the Thor:** the frame time with both dragons in view and during the breaths; that both names
and health lines show; the size of the two beside the party; the cameras of each move, above all when a member
stands at the edge; a bite at every member; the fall of each; the call, and that Kinryū comes back at less
than half; a second try after a lost fight; the sounds, which nobody has heard yet; and how hard it is.

**Notes on Ikazuchi (version 16).** The first guardian with a body of his own: a red oni in a tiger skin, seven
drums in a ring on his back and a studded club, about two and a half times as tall as Vyse. Fourteen motions, four
moves (316 to 319, `tables/guardians.lua`), and his own lights, cameras, scenes and name tag.

- **How he was made.** The dragons are tubes with things on them; an oni is not. So his body is modelled in clay, as
  shapes that melt into one another, by a script, and Blender thins the clay to a skin the game can draw. The
  tools are in `tools/mods/twin_dragon_pagoda/guardians/`, the way they work in
  [modding/models.md](modding/models.md), "A body made of clay", and the other five will be made with them.
- **Drum Roll is a move now, not a guard.** The first one raises his attack and defence by a quarter, for the rest
  of the fight; another does not add to it. While he drums he no longer guards, so that round is the best one to
  strike him in, and the next one is the time to guard.
- **Thunderclap** falls on the whole party in the round after, or not at all when sleep or confusion stopped either
  of the two. Whoever guards takes half. The rule is the one Raikirin's lance already had, so both share it
  (`bell` and `wound_up` in `enemies.lua`), and it holds in live battles too.
- **Silence** stops his drums, Thunder Drum among them; his club is left.
- **More room for moves.** The free enemy moves past the disc's went from 16 to 48 (309 to 356), as six guardians
  would not have fitted.
- **Seen offline**, in the port's own battle code: the entrance, each move, the walk, a hit, a blocked blow, a dodge,
  a blow struck back, the tired stance and the fall.

**For his first run on the Thor:** the frame time during Thunderclap; the four moves' cameras from each of his
places; that the second Drum Roll shows no wrong number; the sounds; and whether the wind-up is plain enough
that a player guards.

**Notes on Utsusemi (version 17).** The second guardian: a floating court lady in layers of silver robes with hair
down to the hem, and a great round mirror behind her. She steps out of the mirror when the fight begins,
and at its end it takes her back. Eleven motions, nine moves (320 to 328), and her own lights, cameras, scenes and
name tag.

- **The mirror tells what she turns away.** It holds six moons, one of each colour, and shows the one whose stone
  she resists in that round. Until now only the second screen's chips told. The moon turns as the round begins,
  before the party chooses. For it a script can show and hide a part of its enemy's model now: `self.show_part`
  ([modding/enemy-scripts.md](modding/enemy-scripts.md), "Phases").
- **What she turns away she gives back.** Her beam has the colour of the moon in the mirror.
- **Glint** strikes the best caster and may silence. **Shattered Moon** falls on the whole party, about twice as often
  below half her HP. **Moonlight** heals her by 1,000, below half and every third round at most.
- **She cannot be waited out** any more: the party loses about a tenth of its HP a round, and it takes about seven.
- **How it is held offline:** the fight's rules in `pagoda_fights_tests`, among them that exactly one moon is shown in
  each round and that it is the stone the ratings turn away; the six parts in `mod_fighters_tests`.
- **Seen offline**, in the port's own battle code: the arrival, each move, the moon changing between rounds, a hit, a
  dodge and the fall.

**For her first run on the Thor:** that the moon in the mirror and the chips say the same; that it is large enough
to be read on the small screen; the frame time during Shattered Moon; the cameras of each move; whether Glint silences
as often as it should (three in ten, less for a member with much magic defence); and the sounds.

**Notes on Hayate (version 18).** The third guardian: a red-faced tengu with a long nose, dark blue
wings, a white mane, a mountain priest's coat, clogs with one tooth and a fan of feathers. With him the first two
**helpers** with a body of their own, the crow tengu, in the same coat and with a ringed staff. He has fourteen
motions and four moves, the crows eleven and one (329 to 333), and both have their own lights, cameras, scenes and
name tags.

- **The wind shows the shield.** A round that begins with both crows standing finds him in the middle of a
  whirlwind, and then little harms him. When a crow falls it is gone at the next round. It is a part of his model that
  his script shows, as the moons in Utsusemi's mirror are; when he falls inside it, it dies down in that motion.
- **Crow Call.** He blows his conch and a crow comes down; the camera goes to it wherever it lands. The call is a move
  of the mod's own now, so the row no longer turns Daikokuya's Bodyguard into a crow (`summon_instead`).
- **Gale Fan**, three sweeps, falls on the whole party and may confuse (one in five, at a magic defence of 300).
  **Falling Star** is for the hardest hitter: he leaps out of sight and comes down on that one. **Wind Scythe** is
  for the best caster. He still makes no move two rounds running, so there is always a round between two calls.
- **The crows** strike with their staffs, throw **Feather Dart**, guard now and then, and stay where they are
  while others act. They stand one square further out than before.
- **Two things a body can get wrong**, both found here: a part that is seen through hides what is drawn after it, so
  it has to be the last of the tree, with clear texels where it is empty; and a fall needs a camera of its own for
  the whole of its fade. `mod_fighters_tests` checks both ([modding/models.md](modding/models.md)).
- **Seen offline**, in the port's own battle code: the arrival of the three, each move, a crow called to a square
  nobody chose, the wind round him and gone, a hit, a dodge, a great blow, and both falls.

**For his first run on the Thor:** the frame time with the three of them in view, above all during Gale Fan with the
wind round him; that the wind goes at the next round when a crow falls; the camera on a crow that is called; whether a
crow in the foreground hides much; how often Gale Fan confuses; and the sounds.

**Notes on Shirasagi (version 19).** The fourth guardian, and the first beast: a white heron over twice as high as a
person, with a long neck that bends anywhere, violet tips to her wings and tail, a silver crescent on her brow, a
black crest, a red cord with a bell, and three long moon feathers standing from her back. She has fourteen motions and
four moves (334 to 337), and her own lights, cameras, scenes and name tag.

- **Her fight goes by threes, and each step can be read.** A halo of ice crystals stands behind her head when a round
  begins in which she will sing. **Lullaby** puts one of the party to sleep, about three times in four at that floor's
  magic defence, and does no harm. In the next round she leaves the sleeper alone: that is the time for a cure. In the
  third **Frozen Dream** falls on one who still sleeps, about three times as hard as anything else she does; when nobody
  sleeps it is **Frost Wing** on the whole party.
- **Silence stops the song**, and the halo goes out with it. How readily silence takes hold of her is in her own
  stats, for the enemy she is copied from (Diatrima) may well shrug it off.
- **Three Moon Feathers.** Below half her HP she plucks one in each second round and heals 1,000. The feathers on her
  back can be counted: each one she has used is gone at the next round, and after the third there is no more healing.
- **What her program needed from the port:** `party.count_with_status` and `target.random_party_with_status`, for
  every mod ([modding/enemy-scripts.md](modding/enemy-scripts.md), "Phases"). The disc's programs can only aim at one
  who does *not* have a status.
- **A neck of eight joints** (`shirasagi_moves.py`, `neck_turns`): a pose says where the head is and how it looks, and
  the bends of the neck are found from that, as knees are from the feet.
- **Seen offline**, in the port's own battle code: her arrival, each move, a hit, a dodge, a great blow, her guard and
  her fall. The game's own code also asked her program for twelve turns in a row with one member or another asleep, and
  every choice and every target was the right one.

**For her first run on the Thor:** the frame time during Frost Wing; that the halo can be seen on the small screen
before the party chooses; how often the Lullaby lands, and whether a cure in the round after it saves the sleeper from
Frozen Dream; whether silence takes hold of her; that a plucked feather is gone in the next round; and the sounds.

**Notes on Raikirin (version 20).** The fifth guardian, the herald of the gold dragon: a kirin about as tall as Shirasagi, a
scaled deer's body with a dragon's head, a horn like a bolt of lightning between two antlers, a mane and a tail of blue
fire, and Kinryū's three golden drops on his saddle cloth. He has fifteen motions, five moves (338 to 342), and his own
lights, cameras, scenes and name tag.

- **The bolt on his horn is the warning.** In **Gathering Storm** the sky strikes his horn, and the light stays there
  through the next round's orders. In that round it leaves him as **Heaven's Lance**, straight through one of the
  party, for three quarters of a member's HP. So: heal who is low, or guard. If sleep or confusion keeps him from
  either of the two, the light goes out and nothing comes.
- **Halfway the fight changes.** Below half his HP he spends one round on the **Storm Mantle**: the storm strikes him
  and lies down on his back, a cloud with lightning in it. From the next round on yellow all but passes him by, green
  cuts deep, his attack and defence are up by a quarter, the storm gathers more than twice as often, and **Thunder Gallop** goes
  over the whole party. A mantle that he was kept from is tried again.
- **Twin Hoof really hits twice.** A move of this game lands once, whatever it shows. The first hoof makes the one it
  falls on start back (`colision_box`), the second one is the blow with the number
  ([modding/models.md](modding/models.md), "Its scenes").
- **What his scenes needed from the port:** a way to show or hide a part of the one who acts at a frame of a scene. The
  mantle comes with the strike and the light leaves his horn with the lance, where `self.show_part` could only have
  done so at the next round. It is one bit of `set_command`, for moves past the disc's only
  ([modding/models.md](modding/models.md), "Parts that come and go").
- **Seen offline**, in the port's own battle code: his arrival, each move, a hit, a dodge, a great blow, his guard and
  his fall, with the mantle and the light and without. And six rounds in a row that his own program chose below half
  his HP: the mantle first, a gallop, an attack, the storm, and the lance in the round after it.
- **Left as it is:** while a fallen fighter fades, the thin clouds of the arena's sky are not drawn behind it. It is the
  same for every guardian, and lasts a little over a second.

**For his first run on the Thor:** the frame time in Thunder Gallop and as the Storm Mantle comes; that the light on
his horn can be seen on the small screen while the party chooses; the chips once he wears the mantle; that the first
hoof makes its target start back and only the second takes HP; and the sounds.

**Notes on Kiri-orochi and the mist shades (version 21).** The sixth and last guardian, the herald of the silver dragon: a
white serpent as thick as a barrel that lies in his coil and stands up out of it to twice a member's height, with slate
clouds on his scales, a red mask, fins for ears, Ginryū's crescent on a rope of straw round his neck, and mist that never
leaves the ground under him. His two shades are his own head and neck made of mist: one can see through them. He has
thirteen motions and four moves (343 to 346), a shade ten motions and one move (347), and both have their own lights,
cameras, scenes and name tags.

- **The mist at his jaws is the warning.** When it runs from his mouth as a round begins, he uses **Mist Call** in that
  round: it falls to the ground, runs over it, and the fallen shade stands up out of it. He calls
  in the third round that begins with a shade missing, and at once when both are gone. One call brings one shade, and he
  never calls two rounds running. So with both shades down there is one round in which he stands alone.
- **While all three stand they breathe together.** **Breath of Three** is a move he only has with both shades beside him:
  the three heads draw breath and the whole party feels it. **Crushing Coil**, a serpent of mist round the hardest
  hitter, and his bite he has at any time.
- **Mist Balm heals who needs it**, himself at half his HP or less, else the shade with the fewest, 1,000 HP, and never
  two rounds running. A shade has a quarter of his HP, so one that was left at half is nearly whole again.
- **The shades** strike the one with the fewest HP, and their **Hushing Mist** may silence the best caster for a while.
  They pay nothing when they fall, for he brings them back.
- **What the staged fight found:** the balm first borrowed the light that Ginryū's balm has, and the battle ended with an
  error: that light is in her archive, and hers is not in memory in this fight. He has one of his own now, and
  `mod_fighters_tests` looks at every light that a called scene shows ([modding/models.md](modding/models.md), "Its
  scenes").
- **A called one comes back to its own place.** The game puts whoever is summoned on any free square, and in a longer
  fight that he played by his own program a shade stood up in the middle of his coils, which are wider than his two
  squares. In a fight whose fallen can be called back (`summons_fill_fallen`) the new one now stands where that slot's
  fighter began the battle, unless somebody is there. Hayate's crows and Kinryū come back the same way
  ([modding/enemy-scripts.md](modding/enemy-scripts.md)).
- **Seen offline**, in the port's own battle code: the three of them arriving, each move, a shade called back, the balm on
  him and on a shade, hits, a dodge, a guard, and the fall of each.
- **The row's `summon_instead` is gone from this fight**, as Mist Call brings the shade itself. The option stays in the
  port for other mods.

**For their first run on the Thor:** the frame time with all three on the board, and in Breath of Three, for there is much
to see through; that the mist at his jaws can be seen on the small screen while the party chooses; that a shade comes back
in its own place; whether the fight is too long for a party that leaves him for last; how often Hushing Mist
silences; and the sounds.

### 8. A real island

The pagoda's rock in the upper sky above Yafutoma, with its own landing and a solid
shape, drawn by an engine task on route 99; a name on the map screen if it fits.
**Done when:** the Delphinus flies up to it and lands, and the Yafutoma question is gone.

**Notes (version 22).** Built, and flown to offline:

- **What is there:** the small rock with the pier and the torii, the long stair, and the great rock with the pagoda on
  it, over a bank of clouds, with four little rocks and their pines adrift beside it. It is the dock's view (362a) from
  outside: the same torii, stair and gate, at half the dock's size. `isle.py` makes it from nothing:
  12,451 triangles, 22 pictures, 183 KB of texture memory.
- **Where:** 320 to the south of Yafutoma's landing (key 4035) at height 240, so nothing about the map had to be known.
  The pier looks north, to Yafutoma. From the harbor one sees the clouds and the rock's underside high up.
- **How one gets there:** through the clouds at 150 with the Delphinus (ship classes 10 and up), then to the pier's end.
  "Twin Dragon Pagoda" comes up, and A goes to the dock. Casting off from the dock puts the ship back where she lay.
  Yafutoma's landing asks nothing any more. The first time such a ship lands there, one line says that a pagoda rides the
  clouds south of the harbor (flag 0xD3E).
- **Islands of mods are a part of the port now** ([modding/islands.md](modding/islands.md)): a mod's `islands.lua`
  (`mod_islands.c`), a task beside the map's 42 cells for each (`island_tasks.c`), and `models.py island` for the model.
  The game's own code draws them, wraps them round the map's edge, shows the name and pushes the ship out.
- **Solid:** 29 balls. The first seven left a gap beside the stair, and the ship flew into it; now she was flown at the
  middle from eight sides at three heights, and stopped or was turned away each time.
- **Seen offline,** in the port's own world-map code with a stand-in sky, ship and Yafutoma: the climb, the name, the
  landing and the dock, casting off, the line at Yafutoma (once), the island coming and going with its cell, one across
  the map's edge, and a second one of the page's own recipe.
- **No name on the map screen:** its 29 places are a table in the program.

**For its first run on the Thor, and one question for the disc:** `disc_facts.py` (below) prints what the disc has near
the rock, which might stand in it, and which side of it the map's light falls on. If something is in the way, or the
pagoda's front is in the shade, two numbers in `islands.lua` move or turn it. Then: the frame time beside
Yafutoma, how large the pagoda looks beside the real Delphinus, whether her wings touch the pier when the name comes up,
the sky above the clouds behind it, and the day and night option on it.

### 9. Polish

The random battles on each floor, the companion's notes, balance from full playthroughs,
and the mod's README.

**Notes (version 24).** The random battles are in, and the whole way through has been played on the Thor.

- **Random battles** come in nine rooms: the gate hall (362b), the Koi Garden (f), and i, j, n, p, q, r and s.
  There are none on the dock, at the shrines and altars, at the Moon Font, in the hidden rooms, in the storeroom,
  and in the rooms with a puzzle. `encounters.py` holds all of it in one table: which disc map lends its enemies, which of its
  formations come and how often, and the stage. The enemies are copies made on the player's machine
  (`a362b_ep.enp.from` and the like). The rates files are the mod's own.
- **They are fought on the Moon Court** (stage 200). Stage 67, tried first, is a steel deck in daylight.
- **How it was played:** on the AYN Thor on 2026-12-28, by the pilot ([routes.md](routes.md)) on copies of the memory
  card, sped up and with `--easy-battles`. The 131 steps of the way were played in ten pieces, each warped to its
  first room: every door, note, chest, puzzle, seal and lift, the seven fights, the Dragon Pearl, and the way back to the dock.
  All of it works. What the pilot cannot tell is how it feels to a hand on the stick, and how it sounds.

What the runs found, all of it mended:

- **Two ways for a battle to stand still for ever**, both in the game's own code. They want a fighter with little time between two
  things, and the guardians' helpers have it. (1) A turn that ends puts everyone back to standing. Whoever was in the middle of a dodge
  just then stayed marked as busy, and their next attack never began (a mist shade of Kiri-orochi's). (2) A fighter who has
  just fallen low goes over into the hurt stance. When their move was asked for in the frame in which that ends, the end was
  taken for the move's (Hayate's Falling Star). Both are marked `skies:` in `character_draw.c`
  (`battle_character_start_queued_action`, `stance_ends_under_action`). `--trace-events` now says what a
  battle waits for when one turn takes too long ([routes.md](routes.md), `stands`).
- **Places too narrow to turn round in.** A player's feet go 6.8 ahead of the middle. On the stones before the waterfall one could stand
  and not turn to it. The stones are three rows now, and the bridge over the pond, the landing in the stair hall and the way to the
  chest in Kiri-orochi's altar are wider. `test_no_way_is_a_squeeze` looks at every spot of every room.

**Notes (version 25).** The fights were played with real damage, on the Thor on 2026-12-28.

- **The party:** level 38, on a copy of a memory card, with crystals to heal and to raise. The pilot's new policy `mend`
  ([bot.md](bot.md)) attacks, heals and raises, and picks Moon Stones; it uses no spell and no S-move.
- **All seven fights were won,** each played once with the code of this version:

| Fight | Rounds | The model, same party level |
| --- | --- | --- |
| Ikazuchi | 8 | 10 |
| Utsusemi | 13 | 8 |
| Hayate, two crows | 11 | 14 |
| Shirasagi | 10 | 11 |
| Raikirin | 13 | 12 |
| Kiri-orochi, two shades | 19 | 13 |
| The twins | 34 (Kinryu fell first, and was called back) | 21 |

  A party that only attacks and never heals lost every one of them that it finished. The leanings in `enemies.lua` stay as they are.
- **A third way for a battle to stand still for ever.** Hushing Mist (Kiri-orochi) and Glint (Utsusemi) use effect 0x47, which
  the disc's own table has nothing for. They showed a number and took no HP, and when that number was enough to
  knock their target out, the battle waited for a fall that never came. The port fills the effect in now
  ([modding/models.md](modding/models.md)): both hurt, and can silence.
- **The random battles** of four tables, every formation in rooms b, f, j and r, took the same party 1 to 3 rounds each.
- **The Dragon Pearl** was learned at the altar and cast in a battle. Its scene played, and it struck every enemy.
- **The island:** the Delphinus flew up to the pier, landed, cast off, went round the rock and landed at Yafutoma.
- **The second screen** names the room, and shows which of the floor's scales are held and whether its seal is open (`note:` lines in
  `mod.txt`, [companion.md](companion.md)).
- **Frame rates,** at the game's own pace with `--fps 60`: rooms a, b, f, l, q, s and z gave 59.8 pictures a second, and
  no picture took longer than 33 ms. Kiri-orochi's fight ran at about 59. The fights with Hayate and with the twins ran at 57 to
  59.8, but each fell once to 30 for about 10 seconds: when too many ticks come late, `--fps` stops drawing the pictures in
  between for a while. With Hayate it is when the first crow falls. The other rooms and fights were not timed.
- **Sky Sanctum and Smugglers' Hollow** were played on the same card. The Aether Warden was beaten three times (15 to 23 rounds),
  and so were all six rounds of the Ring. **The Astral Trial was lost,** after a very long fight, by the party that only attacks
  and heals; nothing hung. Its strength has not been changed. In the Hollow everything there is to examine answered.
- **A test card must have a story that can happen.** On the first card the world map's script stood still after leaving
  the Sanctum, and the ship could land nowhere. The card had story flags 0x140 and 0x209 without 0x7A and 0x17B,
  which no played save has. The disc's script for the two village ships then took three of its branches at once, and their
  requests waited for each other. With the missing flags set, the same route landed.

**Notes (version 26).** The guardians rise with the party, so levels alone never make a fight easier: at level 50 the twins are at 53.
Flag 0xD3F, which the mod never sets, holds every fighter at its floor's own level (36, 38, 40 and 42). It is for a test save, where a
fight is to be tried with levels to spare. Any other save plays as before.

**Notes (version 27).** The owner found the twins too tough, and they were. They are now measured against the game's own story bosses.
Around their level those are Galcian (level 38, 21,761 HP, defences 340) and Ramirez (level 40, 24,001 HP, defences 404). A lone boss on
the same line at level 42, in the fight model with a party that attacks and heals, is the stock boss of this table:

| Level 42, `heal` | Rounds | The party's HP lost a round |
| --- | --- | --- |
| A stock boss: 23,750 HP, defences 385 | 14 | 12% |
| The twins until version 26, Ginryū or Kinryū first | 21 or 25 | 18% or 14% |
| The twins now, Ginryū or Kinryū first | 17 or 19 | 18% or 13% |

That is about a quarter above the stock boss on both counts. An attack does twice the attacker's attack less the target's defence, so
defence was most of it. What changed:

- Defence and magic defence at level 42: Kinryū 461 and 419 to 398 and 360, Ginryū 419 and 482 to 360 and 398.
- The rating of their own colour from 4 to 7, as low as a story boss goes, and of the other's from 12 to 13.
- Moonlit Balm from 1,200 HP to 800. It gave back about what a party deals in a round.

Their HP and what they deal stay. The other six fights last 7 to 14 rounds in the model, so they keep their numbers.

On the Thor, from the level 50 test save (the twins held at 42), on 2.0: a party that attacks and heals won in 18 rounds and nobody
fell; until version 26 it took 22 and Fina fell. A party that only attacks still loses (round 11), and so does the pilot's `cover`, which
gives each spell and S-move once, whether it suits or not, and hardly heals (round 19).

## Open questions

Slices 3 to 8 were built without the disc at hand, on the port's code and on what earlier runs
had noted. What they had to learn from it, one command prints (it needs numpy):
`python tools/mods/twin_dragon_pagoda/disc_facts.py <the disc's files folder>`. **It was run on
2026-12-27, all nine parts, and nothing has to move:**

- **Stage 200 is free,** so the arena keeps its number.
- **Aika has a motion 64,** and her own records use it for another move. Whether it suits the Dragon
  Pearl has to be seen, and the pearl's first power is well above that of her strongest move
  ([new-moves.md](new-moves.md), open questions).
- **The borrowed creatures fit the arena.** The widest reaches about a fifth of the way from the
  middle to the rail.
- **Nothing of the disc's stands in the pagoda's rock.** The nearest is Yafutoma, north of it and
  clear of it. A storm's box lies over the same spot, with its top below the rock's foot.
- **The pagoda's front is on the lit side** in every map, and its back is in the shade.
