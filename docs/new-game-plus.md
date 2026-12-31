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

What the bot ([bot.md](bot.md)) has played of New Game+ up to 2026-12-29, on a Mac, with random battles off and
without easy battles unless a line says so. It has reached the end, and has won every battle it met
without easy battles but E26, which the story has you lose. With random battles on
and an ordinary purse it has played sessions 20 to 44 to the ending, with twelve tries lost ("Session 20 with an ordinary purse", below). **The party was rich:** its end-of-story save had about 10 million gold, from the port's gold cheat, so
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
game's 21 items; levels, moves, worn gear and the stock of spare gear still from the rich save, some of it perhaps bought with the cheat's gold. The gold bought 35 of item 241. Neither try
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
that save, over the south, at the first go: 25 random battles won, nobody down, no ship battle met, 19,272 gold. Session
23 (a7ac37cb) went on from there after the part of Horteka's story that 22's route leaves out: 38 random battles won,
E12 in R4, S509 in T5 and E13 in R9 with Vyse and Aika down and Aika back at 1 HP, all at the first try, 39,923 gold.
One restart, from the bot's own save in the ruins, was for a route stuck at a lift. Session 24 (2026-12-28 and 29; the first
try on a7ac37cb, the winning one on b98f7eda with f14c3718's change) needed all three tries. Both losses were to the same
random group in the dungeon, formation 26: five enemies whose plain attacks turn members to stone faster than the bot
cures them. It went into the first weakened and out of healing crystals, so it flew back to Horteka and spent about
20,000 of its own gold; it lost the second nearly at full health. It has beaten that group four times elsewhere, so luck
decides much of it. The winning try won 50 random battles, E39 in R7, E14 in R22, and the ship battles S514 in T3 and
S515 in T4 at the first go; only Vyse fell, once in a random battle and once to the boss. 32,801 gold, levels 43 to 46, flag 0xE4.
Three restarts that aren't counted as losses were the route missing a circling platform. Session 25
followed at the first go: 13 random battles won, E15 and E16 in R7 each, S518 in T2, 39,555 gold, and Vyse alone at level 47, as the
story has it there (flag 0x104). Session 28 (26 and 27 hold nothing to play) went at the first go too, 19 random battles
won, 47,058 gold, flag 0x11E, and so did 29: 12 random battles won, nobody down, Vyse 47 and Gilder 37, 50,225 gold, flag
0x122. Session 30 (2026-12-29) took four tries, all for event battle 17: lost in R6, R3 and R6 without hints, then won in
R12 with nobody down, on 2d9fafb3 and with what the lost fights had shown, older test fights included. Everything else in it went at the
first go: 18 random battles, E40 in R11, E54 in R5, E19 in R9 and E55 in R4. It bought 50 of item 242 for 30,000 of its own gold before E40,
used 16 of them in E17, and ended with 41,609 gold, levels 39 to 49 and flag 0x154. Session 31 (2d9fafb3) stopped at
the two shipbuilders, who want 25,000 and 75,000 gold: the bot had 53,115, after some 51,000 spent on healing. By the area's script (me017a,
entries 3000 and 3001) there is no other way on. So it earned the rest in the sky by their island: 84 random battles, none
lost, 626 gold each on average, since enemies often run off with theirs, in about 42 minutes. That also raised Vyse from 49 to 54, Aika from 48 to 53, Fina from
46 to 50 and Enrique from 35 to 40, so what follows is easier than it would have been. The rest went at the first go, without
hints and with nobody down: 13 other random battles, E59 twice, in R2 and R1, E60 in R5, E61 in R2, E20 in R11 and S519 in T2, 13,300 gold.
Session 34 (32 and 33 hold nothing to play) went at the first go: S520 in T2, S521 in T4 and S522 in T11, no random battle met, 21,900 gold.
Session 35 lost nothing either: 37 random battles, E42 in R8, E21 in R8 (Enrique down once), S524 in T5 and S525 in T4, 52,170 gold, levels 44 to 58, flag
0x17A, with two of item 242 left. One restart, from the bot's own save, was for a route stuck on a ladder, so S525 was won twice.
Session 36 went at the first go with nobody down: 19 random battles, E43 in R5, E35 in R9 and E22 in R16, 81,894 gold, levels 46 to 61, flag 0x17C.
So did session 37: two random battles, E56 in R3, E57 in R4, E58 in R3, E38 in R3, E65 in R2, E23 in R4, S530 in T3 and S531 in T7, 103,693 gold.
And session 38: 22 random battles, nobody down, 112,330 gold, flag 0x19D.
Session 39, too: 22 random battles and E44 in R5, nobody down, 95,904 gold after 80 of item 242 and 28 of item 241 from Nasrad. Three
corrections to its route restarted it (no battle had been lost); one takes out a patrol ship that wasn't where the recording met it, so S579 wasn't played.
Session 40 lost nothing either: 39 random battles, E24 in R8 (Enrique down once), E67 in R2, E68 in R2 and S535, all at the first go, 148,289 gold, levels 54 to
69, flag 0x1D9. Its last dungeon has narrow doors where the bot must stand just so: several restarts from its own save, so E67 was won four times.
Session 41, the same: S537 won three times over, S541, S573, E34 in R3 and 7 random battles, nobody down (S540 ends by itself), and shopping in Valua's Lower City
up to 80 of item 242, 20 each of Sacrulen, Curia and Risan, 12 Riselem and 30 Complete Kits. Session 43 has no battle; Gilder joins. 134,484 gold, levels 45 to 70, flag
0x20D before session 44, the last. (42 holds nothing to play.)
Session 44, to the last dungeon, all at the first go and without hints: E27 in R9, E28 in R11, E66 in R5, E51 in R9, S543, S544 and S545 (the Hydra) in T10
without the special guns of the earlier run, and 15 random battles; Vyse at 72, Gilder at 47, 170,238 gold. **The Banes then won three times** (2026-12-29), the third against
hints and four Thermo Rings, and it wasn't close: at best 1,420 damage to the leader in six rounds. The area script picks the battle by Vyse's level, and from 56 on it is
E166, whose leader (enemy 232) has 22,732 HP; the run that won met E162 (11,621 HP) with Vyse at 36.
The fourth try won, in R22 and at the first go with new moves (2026-12-29, build 371c6404): Fina learned Lunar Light (56, which gives
the whole party all its HP back, fallen or not) and Vyse Pirates' Wrath (38). They took 13 Moonberries: six the bag held and
seven from random battles, most in the sky near (5187, 933), whose enemies carry one in about a hundred. Those battles
also raised Vyse from 72 to 77, and with the party the leader's HP to 23,554. Pirates' Wrath hit the leader 14 times, for about 3,000 each, 770 when they
guarded; they healed 500 in most rounds and fell in R20, their last two helpers in R21 and R22. It was close: the blow over the whole
party took 2,950 to 3,460 each, Fina fell four times and Gilder once, and in R16 only Vyse and Aika stood, with 4,000 HP between them. Lunar Light
in R14 and R17 turned it. 18 other items were used (five of item 243, eight of 242, five of 251).
**From Ramirez to the title** there is no save: after S547 the menu doesn't open again before E53, so the three battles have to be won in
one go. The first try (371c6404) beat Ramirez in R13 (33,684 HP, Fina down once, Pirates' Wrath ten times for 2,330 to 4,430) and lost S547
(Zelos, 240,000 HP) in T18: the four Prototype Cannons, attack 100 each, had taken 110,000, and all 30 Complete Kits, two a turn, and 8
Deluxe Kits were gone. The ship had come in with 13,270 of 36,000 HP, but one kit in the first turn made that good; it was the guns.
The second try (6527ebde, `fit` and `repair` in [bot.md](bot.md)) first put on what the bag had held all along: Moon Cannon, X Cannon, Heavy
Torpedo and 12" Cannon, with Heavy Armor Deck, Spherical Figure and Double Shaft, and three Deluxe Kits took the ship from 36% to full. It won all
three: Ramirez in R7 (Pirates' Wrath five times for about 6,400, Fina down once; hints for him alone), S547 in T7 with
11 kits used and the ship never under 14,010, and E53 (36,636 HP) in R16 without hints: Fina and Gilder down twice each, Lunar Light in
R13, nine raising and healing items, everyone standing at the end with 5,145 to 7,360 HP. The scenes, the credits and the title followed,
110,389 frames (an hour of play) after the save before Ramirez, no crash; played again from that save, it went the same way to the last line of the trace.
In S547 the Moon Cannon did 146,520 of the 240,000 in seven shots, the Moonstone Cannon 44,600 in one, the X Cannon 40,100 in four, the 12" Cannon
8,780, and the torpedo was never fired. In E53 most came from Vyse's S-move 36 (17,627 in ten uses) and Gilder's 48 (10,601 in ten). Before
Ramirez: Vyse 77, Aika 75, Fina 72, Gilder 52, 253,186 gold.
The tries are too few to say how often a player would win.

**The Hydra with better guns** (2026-12-30, 63507e45, the same party again from the end of session 43): two X Cannons (item 409, 11,000 gold each at
Sailors' Island's ship parts counter), item 425, item 414 and three accessories from the bag, 23,200 gold in all with the kits. S543 fell in T1, S544 in T2 and
S545 in T7 with 6 Complete Kits, where the older win had taken 13 kits and ten turns.

**The same stretch on Windows** (2026-12-30, f2f275f0, one party carried through the last sessions): the Hydra fell in T7 with 3 kits,
seven rounds of about 20 battles brought four Moonberries in the last four of them, and the Banes fell at the first try in R30, everyone standing. Ramirez was
beaten in all of four tries. S547 was lost in all four, in T4 to T7, to two hits of about 20,000 in one turn; the bot's
part in that is in the development notes ("A repair ordered ahead of the damage"). With that fixed (c5ad0a8f)
the next try went to the end: Ramirez in R7, S547 in T9 with 11 kits, the last battle in R11, all four standing, then the ending, the credits and the title,
111,200 frames, no crash. On the Mac the fixed bot won S547 at all four shifts tried (0, 97, 163, 229; T7 to T9, the ship never under 8,290). The whole
path on Windows: 626 battles and 27 ship battles won, 4.66 million frames, about 43 hours of play, on several builds; some sessions began from the pack's own
save, so it isn't one unbroken one.

**What won event battle 17** was seeing it coming. Its two enemies (10,914 HP each) have Death Waltz, 2,200 to 2,900 from each of the
four, which fells most of a party that isn't at full health. A harmless Engage by the same enemy came before all 18 seen. A player reads
that by the second time; the bot had never guarded and used one Sacrum Crystal in three tries. Now it learns such a tell
([bot.md](bot.md), `care`): in R5 of the win all four guarded, and the Waltz took 1,100 to 1,300 from each.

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
