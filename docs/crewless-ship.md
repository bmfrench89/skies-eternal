# The Crewless Ship: the plan

A bounty hunt that ends in a ghost ship. **One of the six pirates is built, Cinder Moll** ([where it stands](#where-it-stands)).
The owner has seen a mock-up and liked it, and asked for the finale to go on from the ship battle to a boarding scene and
a duel with the captain.

## The idea

The disc has a discovery called The Ghost Ship, "The Crewless Ship": an empty wreck adrift near a sky rift. It never
says what became of the crew. This mod does. Six of them ran, each with one of the ship's six lanterns, and without
its lights the ship is lost.

1. An old lamplighter on Sailors' Island has six wanted posters and six empty hooks. Opens once the Delphinus is the
   party's.
2. The six can be hunted in any order. Each win makes the ones left a little stronger (`stats` as a function).
3. Each lantern goes back on the wall, and each pirate leaves a prize to wear.
4. With all six lit the ghost ship comes: the ship battle, the boarding scene, the duel on deck.

| Pirate | Where | Lantern, weak to | Signature move | Prize |
| --- | --- | --- | --- | --- |
| Cinder Moll, gunner | Maramba | red, blue | Long Fuse: lit one turn, burns everyone the next | Fuseproof Coat (Aika, armor) |
| Mossy Teague, cook | Horteka | green, purple | Yesterday's Stew: poisons everyone, heals him | Cast-Iron Apron (Drachma, armor) |
| High Ansa, lookout | Mount Kazai | blue, yellow | Eight Bells: calls two crows, again when they fall | Lookout's Lens (Gilder, accessory) |
| Doc Hale, surgeon | Glacia | purple, red | Bedside Manner: sleep, then a hard blow at the sleeper | Winter Mantle (Enrique, armor) |
| Copper Voss, engineer | Esparanza | yellow, green | Overdrive: hits harder the longer it lasts | Stormglass Goggles (Vyse, accessory) |
| Mother Hush, navigator | Shrine Island | silver, silver | Not a Word: silences one, mends herself | Quiet Veil (Fina, armor) |

**The finale: Captain Blackwick and the Long Night.**

- **Ship battle:** first he guards and focuses, then cannon fire in every round, and below half hull a spell of another
  colour each turn.
- **Boarding:** the ship falls silent, the Delphinus ropes on, the party steps onto a foggy deck with empty hooks, and
  the lanterns light themselves.
- **Duel:** Lantern Blade (his weak colour changes with the blade's, as the Aether Warden's does), All Hands (two
  deckhands), Last Light (charges a turn, then hits everyone). Prize: the Last Lantern, an accessory for anyone.

Levels, a first guess: 36 for the first bounty, 41 for the sixth, 43 for the captain, each about 25% above a stock boss of
that level.

## What there is room for

- Enemies: 14 more in `battle/epevent` (32 for mods, 18 taken). Needed: six pirates, the crows, the captain, the deckhands.
- Enemy moves: 309 to 404 are for mods (the fork's room was 48, and is 96 now). The pagoda has 309 to 347, Moll 348 to 350,
  and 351 to 404 are free.
- Armor records 59 to 79 and accessory records 67 to 79 are unused. **No** weapon record, S-move id or ship part is left.
- Story-battle rows: 247 to 255 are all taken by the bundled mods, so the fork has 64 more, 256 to 319
  ([enemy-scripts.md](modding/enemy-scripts.md), "Story battles of your own"). This mod takes 256 to 263.
- Flags: a range of its own between 0xC00 and 0xDFF, clear of [the table](../assets/mods/README.md). Routes from 363, models from 310.
- Ship battles: routes 500 to 599 with many numbers free. `enemy_ships` records 15, 19, 20, 33, 34, 39 and 42 are cut ships.

## Test first

1. ~~**A ship battle against a new ship**, started from the world map, that leads on to a room of ours when it is won.~~
   It works (below).
2. ~~**People and lanterns in the disc's own towns.**~~ They work too: the town's script asks for a file of the mod's own
   ([rooms.md](modding/rooms.md), "People in a disc town").

## Where it stands

2026-12-28, all on the Thor, on copies of a save:

- **The ghost ship can be fought.** A test mod made battle route 584 from the disc's 573 (`.from` and `.patch`), with the
  galleon repainted grey and torn, and wrote `enemy_ships` record 15. It was started from the world map, won in two turns with
  plain attacks, and led on to one of our rooms. Still to do: the name in its menu is a picture and says "The Blackbeard",
  and it must be much harder.
- **There is room for the battles.** Rows 256 and 319 were fought.
- **A person can stand in a disc town.** A stand-in for Cinder Moll in Maramba's port was seen, spoken to and fought (row 256).
- **Cinder Moll is built from start to finish** and was played through, on a level 50 save. She stands in the port while
  the hunt is on (flag 0xC50), asks for a fight, fights on a deck among Nasr's cliffs (stage 110), and is there again when
  it is won, to say her last words, go, and leave the lantern and the Fuseproof Coat. Without cheats the pilot's plain
  party (attacks and healing only) beat her in 34 rounds, with three of its members down on the way. At level 36 the fight
  model gives 9 rounds, and a win every time for a party with one healer.
- **Not yet:** nothing in the game sets 0xC50. The lamplighter who does comes next, then the other five.

## How a pirate is made

| What | With |
| --- | --- |
| Body, clothes, motions, lights | `crew/<name>_shape.py`, `_body.py`, `_moves.py`, `_lights.py` in `tools/mods/crewless_ship`; what they share is `crew/people.py`, the name tags are `crew/crew_tags.py` |
| A look at it without the game | `crew/preview.py` |
| The skin in Blender, then the mod's files | `twin_dragon_pagoda/guardians/sculpt_blender.py`, `build_crew.py --skins DIR -o DIR --write` |
| The town: who, where, what they say, the prize | the table `CREW` in `gen_towns.py`, then run it |
| The fight, the moves, the prize's numbers | `enemies.lua`, `tables/crew.lua`, `tables/prizes.lua` in the mod |
| Scenes: sound, light, cameras, when a blow lands | `effects/bchara/mg<model>0_std.lua` in the mod |

Numbers: enemies 25 to 31, 33 and 34 (Moll 25); models from 310; lights and cameras 5002700 and up, 100 for each; scenes on the
one who is struck from 660; armor items from 139.
