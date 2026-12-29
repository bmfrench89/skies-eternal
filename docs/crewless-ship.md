# The Crewless Ship

A bounty hunt that ends on a ghost ship. The players' page is in [the mod guide](mods-guide.md#the-crewless-ship); this one
is for whoever works on it.

## The story

The disc has a discovery called The Ghost Ship, "The Crewless Ship": an empty wreck adrift near a sky rift. It never
says what became of the crew. This mod does. Six of them ran, each with one of the ship's six lanterns, and without
its lights the ship is lost.

1. **Old Tallow**, the lamplighter on Sailors' Island, stands by the inn once the Delphinus can fly above the high clouds
   (ship class 10). He has six wanted posters and six empty hooks.
2. The six hide in towns and can be hunted in any order. Each win makes the ones left a level stronger.
3. Tallow hangs up every lantern that is brought to him.
4. When all six burn he sees the ghost ship come: the ship battle, the boarding, and the duel with her captain on deck.
5. She goes home. Tallow was her lamp boy, and overslept on the morning she sailed.

| Pirate | Where | Lantern | What to watch for | Prize |
| --- | --- | --- | --- | --- |
| Cinder Moll, gunner | Maramba's port | red | The Long Fuse: lit one round, burns everyone the next | Fuseproof Coat |
| Mossy Teague, cook | Horteka | green | Yesterday's Stew poisons; a Second Helping heals him | Cast-Iron Apron |
| High Ansa, lookout | Mount Kazai | blue | Eight Bells calls crows, again when they fall | Lookout's Lens |
| Doc Hale, surgeon | Glacia | purple | Bedside Manner puts one to sleep, The Operation follows | Winter Mantle |
| Copper Voss, engineer | Esparanza's harbor | yellow | Three lamps light up on his hand, then Full Steam hits everyone | Storm Goggles |
| Mother Hush, navigator | Shrine Island | silver | Not a Word silences; Quiet Mending heals her | Quiet Veil |
| Captain Blackwick | his deck | all six | His blade and his weak color change every other round; below half his light dims, and the round after Last Light hits everyone | Last Lantern |

**The ship battle** is route 584, a copy of the disc's 573. Every other turn she slips into the fog, and a bell tells where
she has gone: close behind means hold still, far ahead means full speed. Right, and the party is behind her, where her guns
do not reach; wrong, and she is behind the party. Below half her hull she burns in the lanterns' colors, a spell of another
one each time.

**Strength:** level 36 for the first pirate, one more for each lantern won, one more again for the captain, and never
below the party's own level. Each is to be about a quarter above the disc's own bosses of the level. The numbers were set
in the fight model (`tools/mods/twin_dragon_pagoda/fight_model.py`).

## How it is made

| What | With |
| --- | --- |
| Body, clothes, motions and lights of one of them | `crew/<name>_shape.py`, `_body.py`, `_moves.py`, `_lights.py` in `tools/mods/crewless_ship`; what they share is `crew/people.py`, the name tags are `crew/crew_tags.py` |
| A look at it without the game | `crew/preview.py` |
| The skin in Blender, then the mod's files | `build_crew.py --blender BLENDER --only NAME -o DIR --write` |
| The towns: who, where, what they say, the prize | the table `CREW` in `gen_towns.py`, then run it |
| Old Tallow, his board and his lines | `gen_corner.py`, `crew/board.py`, `crew/posters.py`, `build_corner.py` |
| The ship battle, the deck's scenes, the end | `gen_finale.py`, which `gen_towns.py` runs too |
| The ghost ship's pictures and name, and the night she comes in | `ghost_ship.py FIELD --write` |
| The deck, as a room and as a battle stage | `deck.py`, `deck_textures.py`, `build_deck.py --blender BLENDER --write` |
| The fights, the moves, the ship, the prizes | `enemies.lua`, `tables/crew.lua`, `tables/ship.lua`, `tables/prizes.lua` and `ships/r584a.lua` in the mod |
| Scenes: sound, light, cameras, when a blow lands | `effects/bchara/mg<model>0_std.lua` in the mod |

`python tools/mods/test_crewless_ship.py` says whether the files are what the generators make, whether everything a script
asks for is there, and whether every line fits its box. `crewless_fights_tests` plays thousands of rounds of the seven
fights without the game and holds them to what the comments in `enemies.lua` promise. Both are steps of `tools/checks.sh`.

Which enemy ship a ship battle is fought against is not in its script: it is a number in the ship's own model file, which
`ghost_ship.py` sets to 15. Left as it is on the disc, the battle is with record 43, the Blackbeard.

## The numbers it takes

| Kind | Numbers |
| --- | --- |
| Enemies | 25 Moll, 26 Teague, 27 Ansa, 28 her crow, 29 Hale, 30 Voss, 31 Hush, 33 Blackwick, 34 his deckhand |
| Models | 310 to 318 in that order; lights and cameras from 5002700, 100 for each |
| Scenes on the one who is struck | 660 to 690 |
| Enemy moves | 348 to 374 (375 to 404 are free) |
| Story battles | rows 256 to 262 |
| Items | armor 139 to 142, accessories 227 to 229 |
| Rooms and stages | room 363a, battle stage 201 |
| Ship battle | route 584, `enemy_ships` record 15 |
| Flags | 0xC40 to 0xC45 lantern won, 0xC48 to 0xC4D hung, 0xC50 the hunt is on, 0xC51 all six lit, 0xC52 the captain is beaten, 0xC53 been aboard, 0xC58 to 0xC5E a fight was asked for, 0xC7F practice (set by hand: the fights keep to their own level) |

Still free on the disc's lists: armor items 143 to 159, accessories 230 to 239, and `enemy_ships` records 19, 20, 33, 34, 39
and 42. No weapon record, S-move id or ship part is.

## Where it stands

Version 2 has all of it. On the Thor, with the pilot, on copies of the memory card (2026-12-28):

- **At the game's own pace:** the talk and the fight with each of the six, with their moves; the ship battle, the fog and the bell;
  the captain on his deck, the first round of the duel, the end, and Tallow's farewell with his empty hooks.
- **Sped up:** the six lanterns hung up one after another; the finale in one go and at full strength, from Tallow's question
  through the ship battle (won in turn 4) and the boarding to the end of the duel (won in round 16; in version 2, 19);
  resting and saving in the captain's cabin.
- **In the fight model only:** the table below.

Version 3 made the fights shorter. The captain is only met with all six lanterns won, so he is never below level 43, and the
model had not counted that. Rounds for a party that attacks and heals:

| The party's level | A stock boss of that level | The six pirates | The captain in version 2 | The captain now |
| --- | --- | --- | --- | --- |
| 38 | 12 | 10 to 12 | 25 | 19 |
| 41 | 13 | 11 to 13 | 22 | 17 |
| 45 | 14 | 12 to 14 | 22 | 16 |
| 50 | 16 | 12 to 16 | 22 | 17 |

A pirate fought last, with five lanterns won, takes a party of level 38 about 13 to 16.

What changed: boss HP rises more gently above level 36; the captain, Teague, Ansa and Voss have a smaller share of it; and the
ghost ship's guns went from 320 to 300.

The pilot attacks and heals and does nothing cleverer. It loses to most of them when it may not heal, and it won the ship battle with
3,730 of 36,000 HP left, without a repair (1,250 in version 2).

Nobody has played it by hand yet. For whoever does: are the bosses right, is the bell in the fog plain enough, and do the sounds
fit? They were picked by number and nobody has heard them.
