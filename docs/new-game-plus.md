# New Game+

`--new-game-plus` (launcher: Prototypes, "New Game+"; off by default) adds a third line to the
title menu. It starts the story over with the party of a save from the story's end, against
enemies as strong as that party. A beta in 2.0, with players asked for feedback (Endymion,
2026-12-26): the console never had it. Decision 0061 has
the choices.

The line is open when Continue is. It opens the load screen; the save picked there is read, not
loaded and not changed, and the new game begins as New Game does. Save it into another file to
keep the old one.

## Which save

One made in Soltis, the last stretch of the story. The game makes no save after its ending, and
Soltis has the last save points. The test is story flag 0x232, set in every save read from there
on and in none before (67 saves of one playthrough). Any other save gives the buzzer and "New
Game+ needs a save from Soltis, at the story's end".

A New Game+ finished again can start another; each time round the enemies gain two levels.

## What carries over

| Carries | Starts over |
| --- | --- |
| Level, experience, stats, HP and MP of the six characters | The ship, its cannons, armour and items |
| Spells, magic ranks, S-moves and the Moonberries spent on them | The crew |
| What each of them wears | Key items: Moon Stones and with them the weapons' colours, unspent Moonberries |
| Weapons, armour, accessories and items in the bag | Discoveries, bounties and Vyse's rank |
| Gold | Play time |
| Cupil's form and the Chams he ate | |

A character joins when the story says so, as they were at the end instead of with their starting
gear. The gear they wear is out of the bag until then. The story empties the
armor and accessory slots of whoever it parts from Vyse, and they stay empty until the player fills
them, so a character with an empty slot at the end joins in their first piece for it. The bag may hold better.

The crew stays behind because the story recruits them: who has joined is the story's own flags,
read by the scenes that introduce them and by the base. The same goes for the ship and the key
items, which open the story's gates. Ship battles are therefore as they were.

## The enemies

Every enemy on foot, bosses too, has its HP, attack, defense, magic defense, will and quick
multiplied when a battle begins. Hit, dodge, resistances, actions, drops and gold stay.

1. The story's highest flag gives the level a party has there the first time (`story`, 1 to 33).
2. The enemies' level is the party's average, less 5% of the levels the story still has to go,
   plus two for each finished game; never below `story`.
3. Attack and the defenses are multiplied by what the *party* gained between those two levels, will
   and quick by what the party gained in those. HP takes the first ratio to the power 1.3, so early
   fights last a little longer than they did.

The party's growth, as a multiple of level 1, with straight lines between:

| Level | 1 | 6 | 8 | 20 | 24 | 33 | each one after |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Attack, defenses | 1 | 1.5 | 2.3 | 4.3 | 6.1 | 7.1 | +0.07 |
| Will, quick | 1 | 1.98 | 2.4 | 4.7 | 5.5 | 7.3 | +0.07 |

It was measured on 80 saves from the whole story: each member's stats with the gear worn, added up as
battle does (checked against a battle's own numbers), against the same member's at level 1. The table
is the mean of Vyse's and Aika's attack and defense, within 12% of it at every level they were saved at
(but 19, where Aika is without her gear); one line would miss by up to 34%, since gear, bought in
steps, is most of it. Will and quick are one straight line, (level + 4.1) / 5.1. Following the enemies'
own growth over the story instead made every fight at the start a loss: they grow 11 times where the
party grows 7.

One ratio for everyone in a battle keeps a boss as far above its soldiers as it was.

Experience is worth the same part of a level as it was the first time (Vyse's growth table), but a
battle gives nobody more than a tenth of a level while the whole party stands: the first one of a
plain game is worth three quarters of level 2. Bosses are held to it too.

## In a save

`NGP1`, the count and a byte of carried characters (a bit each) at image +0x2340, bytes the game
never reads or writes. A game begun as New Game+ stays one with the option off. Without the port (in
Dolphin) such a save loads as a plain game with a strong party: the enemies are the
disc's, and characters yet to join do so with their starting gear at the level they carried.

## Code

`src/features/newgameplus`: `new_game_plus.c` (what is taken and given, the enemies),
`new_game_plus_scale.h` (the numbers, checked by `tests/host/new_game_plus_tests.c`) and
`title_line.c` (the title's line: the game's "New Game" and hand drawn again, and a "+" painted by
the port). The log's `skies::ngplus` lines give each enemy before and after.

## Tested

On a Mac, release build, 2026-12-25, from two saves made late in one playthrough (Vyse and Aika at
level 33):

- **Title and load screen.** The line shows, dims with no saves, and the hand moves over all three
  both ways. Without the option the title is the same, pixel for pixel, as the build before it. Both
  late saves are taken; the four earlier ones on the card are refused, and Continue and New Game
  still work after a refusal.
- **What carries over.** Level, stats, HP, gear, bag and gold as in the save after the first battle's
  rewards, no worn piece doubled or lost. The Green and Red Moon Stones are there from the start, as
  in a plain new game.
- **The save.** The save it starts from is untouched. A New Game+ saved into another file and loaded
  without the option still scales its enemies.
- **The opening in one run,** without cheats, from the title through Antonio, saving on the way: the first
  battle (3 rounds), the guards (2), a random one (3) and Antonio (13), with no rest between.

**The battles.** No cheats. "Attacks" is everyone attacking every turn, by the battle driver
([bot.md](bot.md)); "with care" adds Cutlass Fury and Sacres Crystals. "First time" is the same battle in
a plain game.

| Battle | Level | An enemy's HP | Attack | Defense | First time, attacks | New Game+ |
| --- | --- | --- | --- | --- | --- | --- |
| Two soldiers (the first) | 1.3 to 33.4 | 58 to 719 | 43 to 298 | 42 to 291 | Won, 2 rounds | Attacks: won, 3. With care: won, 3 |
| Four guards | 1.9 to 34.4 | 29 to 339 | 36 to 239 | 38 to 252 | Won, 2 | Attacks: won, 2 |
| Antonio | 1.9 to 34.4 | 565 to 6610 | 52 to 345 | 48 to 318 | Lost, 11 (level 1, no healing items) | Attacks: lost, 8, with 1168 HP left. With care: won, 11 |
| Middle (map 116, formation 9), end-of-story party | 20.5 to 35.1 | 576 to 1063 | 205 to 328 | 182 to 292 | Won, 4 | Attacks: won, 3 |
| Late (map 130, formation 9), party as saved | 32 to 34.7 | 809 to 844 | 302 to 312 | 268 to 277 | Won, 7 | Attacks: won, 4 |

An ordinary blow takes 9% of Vyse's HP in the first battle (11% the first time), 6% from a guard (8%), 12%
from Antonio (15%), about 16% in the middle (16%, from map 116's formation 5) and 13% at the end (13%).

What is still off:

- **Middle and late fights aren't longer than the first time.** There the ratio is small (1.6 and
  1.03), so the power has little to work on. Raising it until they were would make the opening's enemies endless.
- The guards are no longer a fight than they were, either: Vyse still beats one in a blow.
- In the same two places, three formations in a row with attacks only and no healing are lost at the
  second in New Game+ (measured with HP at the power 1.2); in the plain game
  the party got through that one with Vyse at 51 and at 35 HP.

The guards' and Antonio's own battles were asked for by the pilot's `fight` from a save made with
`--easy-battles`, the last two from tagged copies of one playthrough's saves.
