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

| Level | 1 | 6 | 8 | 20 | 24 | whole | E14 won R24, Fina at 9 HP; S514 won T5; S515 won, the Little Jack down to 1,430 of 11,000 HP |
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

## The story, by the bot

What the bot ([bot.md](bot.md)) has played of New Game+ up to 2026-12-28, on a Mac, with random battles off and
without easy battles unless a line says so. It has reached the end, and has won every battle it met
without easy battles but E26, which the story has you lose. With random battles on
and an ordinary purse it has played sessions 20 to 22, with three tries lost ("Session 20 with an ordinary purse", below). **The party was rich:** its end-of-story save had about 10 million gold, from the port's gold cheat, so
no shopping below was ever a choice between one thing and another. No run crashed; what stopped them were lost battles and the
bot's own routes. The story is cut at the saves of a recorded playthrough (sessions 21 to 44, the last in
Soltis). Up to the end of 21 it was one playthrough from the title, in stretches that each began with the
save the bot had made; after that a session began with the recording's save and the bot's party in it, and
most were played in parts. "Prepared" is with shopping, better gear or healing between the battles, as a player
could do there. E is an event battle, S a ship battle, R and T the round and turn it was won in. The
Moonberries the bag carried over were fed at the end of 24 and before E17, E20, S520 and the Banes in the runs of
2026-12-28; the wins before those runs were without a bought S-move. Lost tries are
those whose traces were kept; there may have been more. Sessions 26, 27, 32, 33 and 42 hold nothing to play: recordings broken
off at once, from the same save as the next one.

| Session | Played | Battles that were close or lost first |
| --- | --- | --- |
| Title to 21 | whole, in one playthrough | E5 lost six times, won R28; E10 lost twice, won R8; S507 won T7 with 150 of the ship's HP left |
| 22 | whole; the flight to Nasrad on 2026-12-28, after four blocked routes | S503 won T2 |
| 23 | whole | S509 lost once, won T4; E13 won R10 |
| 24 | whole | E14 won R24, Fina at 9 HP |
| 25 | whole | E16 won R5 to R11 |
| 28, 29 | whole | no event battles |
| 30 | whole, first with easy battles for E17, then without in one run | E17 (two enemies of 9,658 HP) lost six times, then won R8 with nobody down, with `weather` and a Thermo Ring on Vyse and Aika; E54 won R4, E19 R9, E55 R7 |
| 31 | whole | E20 won R11 with Fina down once, and R9; S519 won |
| 34 | whole, to the open sky where the recording's save ends | no battle lost |
| 35 | whole, from the end of 34 | E42 won R8; S524 won T5; S525 lost twice in T2, met with 20,390 of the ship's 38,000 HP, then won T6 (and T8 in an earlier run); E21 lost once, won R15 with Vyse at 59 HP, and R10 with five falls |
| 36 | whole | E22 lost twice, won R23, and R22 prepared |
| 37 | whole, prepared | S530 (Draco) lost once, won T3; S531 (Bluheim) lost once, won T7 |
| 38, 39 | whole | E44 won R23, Vyse down once |
| 40 | whole | S535 (Yeligar) lost once, won T7; E24 lost once, won R9 |
| 41 | whole | S573 won T2 with 280 HP left; S541 lost twice, won T4. E26 is lost by the story |
| 43 | whole | no event battles |
| 44, to the Banes | whole, prepared, the Banes first with easy battles, then won without | E27 lost seven times, won R17; S545 (the Hydra) lost six times, won T12 with 1,660 HP left; E51 (Galcian) lost twice, won R18 and R23; E162 (the Banes) lost fifteen times, 5,062 of Lord Bane's 11,621 HP left at best, then with a Thermo Ring on all four won R17 and R14 in three tries |
| 44, from Ramirez to the title | whole, prepared, first with easy battles, then without in one run | E52 (Ramirez, 23,856 HP) lost seven times, 5,252 HP left at best, then won R42 with 43 of 67 party heals, fifteen raises and twelve cures used; S547 (Zelos) won T9 twice and T11; E53 (the last battle, 26,255 HP) won R42 and R24 |

**E4 and E5 in a plain game,** for comparison with E5's six losses above (2026-12-28, the same bot, no cheats, the
enemies at the disc's strength): with a stop at Valua's item shop first (1,340 of 1,367 gold on 37 of item 240 and
10 of 241), E4 won R18 with nobody down and E5 won R14, Vyse down since R10 and the boss at 17 HP before the last
blow. Without the shop the bot had lost E5 at every try. One win each says they can be won, not how often.

**The gold that doubled** (session 30, 10 million to 20,015,261 in one run, 215 items to 468) was the test's own
doing, not the mode's. The party is split from session 29 to E17, and the story's script holds the others' gold
(image 0xC7C: 0 in the save after 28, 10,005,444 before E17, 0 after it) and items, and then gives them back.
`ngplus.py tag` wrote the carried gold and bag over the live ones only, so the recording's own came on top. It refuses
such a save now. The gold bought nothing in that stretch; the extra items may have helped in session 30's battles.
Read from the saves on 2026-12-28.

**Session 20 with an ordinary purse** (2026-12-28, b38ec0aa's game): the desert and the temple from Maramba's inn, random
battles on, no hints from earlier tries, 3,442 gold (the bot's own plain game after the Coliseum had that) and that
game's 21 items; levels, moves and worn gear still from the rich save. The gold bought 35 of item 241. Neither try
got through. The first won six random battles and lost the seventh in round 7: Stone Breath turned one member after
another to stone. The three of item 249 were gone, but all three members knew Curia and could pay for it: `care`
healed a stone Vyse at 45% instead of freeing them (`free_stopped` in battle_driver.c now does that first). The second
won fifteen and reached E10, the temple's boss, with nobody down, and lost in round 9: Volcanic Blast, 1,234 to 1,521
from everyone, came in each of the first three rounds (by its program about one time in 25), and the bot landed one
blow. The win of 2026-12-26 met it once in three, on guard, and Vyse's S-move landed five times.

With that change (21101a79) it got through at the second of two more tries. Both won all thirteen of their random battles, with stone
members freed a round or so later, eleven Curia spells and six of item 249 between them. The first lost E10 in round 9 with
the boss at 27%; the second won it in round 7 with nobody down, all three between 586 and 1,287 HP after round 6,
and saved with 7,160 gold. Session 21 followed from that save at the first go: its first ship battle ended by itself in turn
5, the second was won in turn 5, 9,560 gold. Session 22 followed from
that save, over the south, at the first go: 25 random battles won, nobody down, no ship battle met, 19,272 gold. Four
tries say little about how often a player would win.

**What won Ramirez** was a plan made against a model of him: whoever leads only strikes, and the other three raise, heal
the party together and keep the leader strengthened (`weather` in battle_driver.c), with 60 and more of item 242 bought
before the Banes, since no shop has been reached from the save after them. His Silver Eclipse has no colour, so no ring helps.

**What won the Banes** was gear, not play. Everything Lord Bane and his helpers do is red, and the Thermo Ring
(the Mystery Merchant's, 2,080 gold, on Sailors' Island on about half the visits) takes red damage from 10
tenths to 5. His blow (command 293) over the whole party felled two or three at a time without it, and
nobody with it. Reading what colour a lost battle's blows had is worth doing before the third try.

After the credits New Game+ offers nothing: "the End", the opening's scenes and the title, with no question and no
save, so the last save stays the one before Ramirez. The original game has not been compared there.

**The release check of 2.0** (a9edb595, 2026-12-27, that build's own bot): from the title into Shrine Island's
dungeon, 45 minutes on the save's clock and 9 battles won, the first boss at its second try, with orders to
heal. Saves by Save Anywhere and at Pirate Isle's save point load in a new start and go on; saved again at
once, they differ in play time, date, checksum and, in a town, the spot. The beta notice stands on the title
only while the hand is on New Game+.
